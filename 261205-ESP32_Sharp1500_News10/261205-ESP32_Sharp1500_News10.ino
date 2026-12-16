/* ESP32 -> RSS del Fatto / NYT World -> BASIC -> cassette CE-150 -> CHAIN -> stampa.
   Riutilizza i codec originali (Arduino-ESP32 >= 3.1) e una connessione Wi-Fi diretta.
   Richiede ArduinoJson 7 per le annotazioni IA; non usa FabGL. */
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <time.h>
#include <esp_arduino_version.h>
#include <esp_err.h>
#include <vector>
#include <utility>
#include <cstdlib>
#include "Config.h"
#include "NewsBasic.h"
#include "NewsAI.h"
#include "MeteoGazzata.h"
#include "NetworkState.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#if ESP_ARDUINO_VERSION_MAJOR < 3 || (ESP_ARDUINO_VERSION_MAJOR == 3 && ESP_ARDUINO_VERSION_MINOR < 1)
#error "Richiesto Arduino-ESP32 3.1 o successivo della serie 3.x"
#endif
static SharpCassette1500::Uscita audio;
static bool audioOK=false, fault=false;
static bool wasConnected=false, startupDone=false, ntpStarted=false, testPending=false;
static bool waitingAfterSend=false;
static uint32_t lastCheck=0, lastSend=0, lastWifiAttempt=0, bootMillis=0, baselineMillis=0;
static bool baselinePending=false;
static uint32_t lastMeteo=0;
static bool meteoRequested=false;
static time_t lastMeteoPrinted=0;
// Eventuali blocchi iniziali che non entrano nella prima immagine BASIC.
static bool startupRemainder=false;
static bool startupWeatherPending=false;
// Se il meteo manca al boot, riprova ogni 5 min fino al primo invio.
static bool startupWeatherRetry=false;
static constexpr uint32_t METEO_STARTUP_RETRY_MS=5UL*60UL*1000UL;
static constexpr uint32_t METEO_MS=MeteoGazzata::INTERVAL_MIN*60UL*1000UL;
static uint32_t lastNtpAttempt=0;
static bool clockWasValid=false;
static unsigned wifiFailures=0;
static constexpr uint32_t WIFI_CONNECT_GRACE_MS=60000;
static constexpr uint32_t WIFI_RETRY_FAST_MS=15000;
static bool wifiReady(){return WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0);}

static NetworkState::Monitor network;

static void wifiLED(bool connected) {
  digitalWrite(LED_PIN, connected == LED_ACTIVE_HIGH ? HIGH : LOW);
}
static void wifiEvent(WiFiEvent_t event) {
  if(event==ARDUINO_EVENT_WIFI_STA_GOT_IP)wifiLED(true);
  else if(event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED ||
          event==ARDUINO_EVENT_WIFI_STA_LOST_IP ||
          event==ARDUINO_EVENT_WIFI_STA_STOP)wifiLED(false);
}
static void startWifi() {
  WiFi.persistent(false);
  WiFi.onEvent(wifiEvent);
  if(WIFI_SSID[0]=='\0') {WiFi.mode(WIFI_OFF);Serial.println("Wi-Fi disabilitato: SSID vuoto (test locale)");return;}
  WiFi.mode(WIFI_STA);
  if(WIFI_DISABLE_SLEEP)WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  Serial.printf("Connessione Wi-Fi a %s...\n",WIFI_SSID);
  WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  lastWifiAttempt=millis();
}
static void retryWifi(bool connected) {
  if(connected){wifiFailures=0;return;}
  if(WIFI_SSID[0]=='\0')return;
  const uint32_t interval=WIFI_RETRY_MS<WIFI_RETRY_FAST_MS?WIFI_RETRY_MS:WIFI_RETRY_FAST_MS;
  if(uint32_t(millis()-lastWifiAttempt)<interval)return;
  lastWifiAttempt=millis();++wifiFailures;
  Serial.printf("[WIFI] Tentativo %u; status=%d\n",wifiFailures,int(WiFi.status()));
  if(wifiFailures%3==0){
    Serial.println("[WIFI] Riavvio della sola interfaccia radio (credenziali conservate).");
    WiFi.disconnect(true,false);delay(250);
    WiFi.mode(WIFI_STA);
    if(WIFI_DISABLE_SLEEP)WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  }else if(!WiFi.reconnect()){
    WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  }
  lastWifiAttempt=millis();
}

// Diagnostica e sincronizzazione indipendenti dallo stato HTTP/RSS.
static void logWifi() {
  Serial.printf("WiFi status=%d IP=%s gateway=%s DNS1=%s DNS2=%s RSSI=%d dBm heap=%u\n",
      int(WiFi.status()),WiFi.localIP().toString().c_str(),WiFi.gatewayIP().toString().c_str(),
      WiFi.dnsIP(0).toString().c_str(),WiFi.dnsIP(1).toString().c_str(),
      int(WiFi.RSSI()),unsigned(ESP.getFreeHeap()));
}
static void logDns(const char* host) {
  if(!wifiReady())return;
  IPAddress ip;
  if(WiFi.hostByName(host,ip)==1)Serial.printf("DNS %s -> %s\n",host,ip.toString().c_str());
  else Serial.printf("DNS FALLITO: %s\n",host);
}
static void serviceClock(bool connected) {
  struct tm local{};
  time_t now=time(nullptr);
  bool valid=localtime_r(&now,&local)!=nullptr && local.tm_year>116;
  if(valid && !clockWasValid)Serial.printf("NTP: ora disponibile %s\n",NewsBasic::localDate(&local).c_str());
  clockWasValid=valid;
  if(!connected)return;
  if(!ntpStarted || (!valid && uint32_t(millis()-lastNtpAttempt)>=NTP_RETRY_MS)) {
    lastNtpAttempt=millis();ntpStarted=true;
    Serial.printf("NTP: richiesta a %s / %s / %s\n",NTP_SERVER,NTP_SERVER_2,NTP_SERVER_3);
    configTzTime(TIME_ZONE,NTP_SERVER,NTP_SERVER_2,NTP_SERVER_3);
  }
}
static void logHttp(const char* label, int code) {
  if(code<0)Serial.printf("%s: %d (%s)\n",label,code,HTTPClient::errorToString(code).c_str());
  else Serial.printf("%s: HTTP %d\n",label,code);
}

// Intervallo minimo dopo la fine dell'audio, anche se il Wi-Fi si riconnette.
static bool coolingDown() {
  return waitingAfterSend && uint32_t(millis()-lastSend)<CHECK_MS;
}
static std::vector<NewsBasic::News> queued;
static NewsBasic::Tracker tracker;
static NewsBasic::Tracker nytTracker;
static std::vector<NewsBasic::News> nytWaiting;
static bool nytBaselinePending=false;
static unsigned currentColor=PRINT_COLOR;

// HTTPClient decodifica il transfer encoding (anche chunked) e ci scrive il corpo.
// Il parser mantiene in RAM solo un item XML alla volta, non il feed intero.
class RssSink : public Stream {
 public:
  NewsBasic::Feed feed{MAX_NEWS,PRINT_DESCRIPTION};
  size_t total=0;
  bool tooLarge=false, lowMemory=false;
  int available() override {return 0;}
  int read() override {return -1;}
  int peek() override {return -1;}
  void flush() override {}
  size_t write(uint8_t c) override {return write(&c,1);}
  size_t write(const uint8_t* b,size_t n) override {
    if(total+n>2UL*1024*1024){tooLarge=true;return 0;}
    if(ESP.getFreeHeap()<32768 || ESP.getMaxAllocHeap()<12288){
      if(!lowMemory)Serial.printf("[RSS] Memoria insufficiente durante il download: heap=%u, blocco massimo=%u, byte=%u\n",unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxAllocHeap()),unsigned(total));
      lowMemory=true;return 0;
    }
    feed.push(reinterpret_cast<const char*>(b),n);total+=n;return n;
  }
};
static bool fetchLatest(const char* url,std::vector<NewsBasic::News>& result, bool& httpResponse) {
  httpResponse=false;result.clear();
  if(!wifiReady())return false;
  WiFiClientSecure client;
  // Come nel progetto RSS fornito: HTTPS senza verifica certificato.
  // Non usare per dati sensibili. Per produzione sostituire con CA valida.
  client.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setConnectTimeout(10000);http.setTimeout(15000);http.useHTTP10(true);
  if(!http.begin(client,url)){Serial.println("http.begin fallito");return false;}
  http.setUserAgent("ESP32/Arduino");
  http.addHeader("Accept","application/rss+xml,application/xml,text/xml;q=0.9,*/*;q=0.8");
  http.addHeader("Accept-Encoding","identity");
  http.addHeader("Connection","close");
  Serial.printf("RSS GET %s\n",url);
  int code=http.GET();
  logHttp("RSS",code);
  httpResponse=code>=100 && code<=599;
  if(code!=HTTP_CODE_OK){http.end();return false;}
  Serial.printf("[RSS] Prima della lettura: heap=%u, blocco massimo=%u\n",unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxAllocHeap()));
  RssSink sink;
  int got=http.writeToStream(&sink);http.end();
  if(got<0)logHttp("Lettura RSS",got);
  Serial.printf("RSS corpo: %u byte, item=%u, heap=%u\n",unsigned(sink.total),unsigned(sink.feed.items),unsigned(ESP.getFreeHeap()));
  if(got<0||sink.tooLarge||sink.lowMemory||sink.feed.latest.title.empty()){
    Serial.printf("RSS non valido/incompleto: %d, item=%u\n",got,unsigned(sink.feed.items));return false;
  }
  result=std::move(sink.feed.newest);
  Serial.printf("RSS: %u item, %u byte\n",unsigned(sink.feed.items),unsigned(sink.total));
  return true;
}
// Lettura meteo senza IA. Due richieste separate, con limiti di RAM e tempo.
class MeteoSink : public Stream {
 public:
  String body;
  const size_t limit;
  bool overflow=false,lowMemory=false;
  size_t total=0;
  MeteoGazzata::TimestampScanner* scanner;
  explicit MeteoSink(size_t maxBytes,MeteoGazzata::TimestampScanner* scan=nullptr):limit(maxBytes),scanner(scan){}
  int available() override{return 0;}
  int read() override{return -1;}
  int peek() override{return -1;}
  void flush() override{}
  size_t write(uint8_t c) override{return write(&c,1);}
  size_t write(const uint8_t* b,size_t n) override{
    if(n>limit-total){overflow=true;return 0;}
    if(ESP.getFreeHeap()<24000 || ESP.getMaxAllocHeap()<8192){lowMemory=true;return 0;}
    if(scanner)scanner->push(reinterpret_cast<const char*>(b),n);
    else if(!body.concat(reinterpret_cast<const char*>(b),unsigned(n))){overflow=true;return 0;}
    total+=n;return n;
  }
};
static bool fetchMeteoHtml(const char* url,size_t limit,std::string& result,MeteoGazzata::TimestampScanner* scanner){
  result.clear();
  Serial.printf("[METEO] GET %s; heap=%u\n",url,unsigned(ESP.getFreeHeap()));
  if(!wifiReady()){Serial.println("[METEO] Wi-Fi non connesso.");return false;}
  WiFiClientSecure client;
  // Come i feed RSS pubblici: nessuna chiave o credenziale viene inviata.
  client.setInsecure();
  HTTPClient http;http.setConnectTimeout(10000);http.setTimeout(15000);http.useHTTP10(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if(!http.begin(client,url)){Serial.println("[METEO] HTTP begin fallito.");return false;}
  http.setUserAgent("Mozilla/5.0 (compatible; ESP32-Meteo/1.1)");http.addHeader("Accept","text/html,*/*;q=0.8");
  http.addHeader("Referer",MeteoGazzata::STATION_URL);
  http.addHeader("Accept-Encoding","identity");http.addHeader("Connection","close");
  http.addHeader("Cache-Control","no-cache");http.addHeader("Pragma","no-cache");
  int code=http.GET();logHttp("[METEO]",code);
  if(code!=HTTP_CODE_OK){http.end();return false;}
  if(http.getSize()>0&&size_t(http.getSize())>limit){
    Serial.printf("[METEO] Pagina troppo grande: %d byte, limite %u.\n",http.getSize(),unsigned(limit));http.end();return false;
  }
  MeteoSink sink(limit,scanner);int got=http.writeToStream(&sink);http.end();client.stop();
  Serial.printf("[METEO] Corpo: %u byte, esito=%d, overflow=%d, memoria bassa=%d, heap=%u, blocco massimo=%u\n",unsigned(sink.total),got,sink.overflow,sink.lowMemory,unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxAllocHeap()));
  if(got<0||sink.overflow||sink.lowMemory||!sink.total)return false;
  if(scanner){scanner->finish();return scanner->found();}
  // Evita la copia se manca un blocco contiguo sufficiente per std::string.
  if(ESP.getMaxAllocHeap()<sink.body.length()+4096U || ESP.getFreeHeap()<sink.body.length()+24000U){
    Serial.println("[METEO] Memoria insufficiente per la tabella: riprova al prossimo ciclo.");return false;
  }
  result.assign(sink.body.c_str(),sink.body.length());return true;
}
// Una risposta HTTP valida dal server HTTPS dimostra raggiungibilita' del
// servizio, anche quando il feed non e' valido o il server risponde 403/503.
// La sonda HTTP in chiaro richiede invece 204 per non confondere un captive portal.
static bool probeInternet(const char* url, bool secure) {
  if(!wifiReady())return false;
  WiFiClientSecure tls;tls.setInsecure();
  WiFiClient plain;
  HTTPClient http;http.setConnectTimeout(5000);http.setTimeout(5000);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  bool begun=secure?http.begin(tls,url):http.begin(plain,url);
  if(!begun){Serial.printf("Sonda begin fallito: %s\n",url);return false;}
  int code=http.GET();http.end();
  logHttp(url,code);
  return secure?(code>=100 && code<=599):(code==204);
}
static bool checkNetwork(std::vector<NewsBasic::News>& result,std::vector<NewsBasic::News>& alerts) {
  Serial.println("\n--- CONTROLLO RETE / RSS ---");
  logWifi();
  bool connected=wifiReady();
  serviceClock(connected);
  bool httpResponse=false;
  bool feedOK=fetchLatest(RSS_URL,result,httpResponse);
  bool internetOK=feedOK || httpResponse;
  if(!internetOK && connected){
    logDns("www.ilfattoquotidiano.it");
    logDns(NTP_SERVER);
    internetOK=probeInternet(INTERNET_PROBE_HTTP,false)||
       probeInternet(INTERNET_PROBE_1,true)||probeInternet(INTERNET_PROBE_2,true);
  }
  struct tm local{};
  bool clockOK=getLocalTime(&local,20);
  Serial.printf("Esito: WiFi=%d Internet=%d RSS=%d NTP=%d\n",connected,internetOK,feedOK,clockOK);
  std::string date=NewsBasic::localDate(clockOK?&local:nullptr);
  for(auto event:network.update(internetOK,feedOK)) {
    NewsBasic::News n;n.status=true;n.title=NetworkState::message(event);n.date=date;
    Serial.printf("Stato: %s %s\n",date.c_str(),n.title.c_str());
    alerts.push_back(std::move(n));
  }
  return feedOK;
}
// L'audio non fornisce alcuna conferma di ricezione/stampa.
static bool sendProgram(const std::string& bas) {
  auto m=SharpBasic1500::misuraImmagine(bas.c_str());
  if(!m.ok()||m.lunghezza>MAX_IMG){
    Serial.printf("BASIC non valido: %s (%u byte, riga %u)\n",SharpBasic1500::descriviErrore(m.errore),unsigned(m.lunghezza),unsigned(m.numeroRiga));fault=true;return false;
  }
  std::vector<uint8_t> img(m.lunghezza);
  auto r=SharpBasic1500::creaImmagine(bas.c_str(),img.data(),img.size());
  if(!r.ok()){Serial.println(SharpBasic1500::descriviErrore(r.errore));fault=true;return false;}
  Serial.printf("\nInvio NEWS: %u righe, %u byte, audio %.1f s\n",unsigned(r.righe),unsigned(r.lunghezza),double(SharpCassette1500::durataMicrosecondi(r.lunghezza))/1e6);
  Serial.println(bas.c_str());
  esp_err_t e=audio.invia(img.data(),img.size(),"NEWS");
  if(e!=ESP_OK){Serial.printf("Errore RMT %s: riavviare ESP e CHAIN\n",esp_err_to_name(e));fault=true;audioOK=false;return false;}
  lastSend=millis();waitingAfterSend=true;lastCheck=lastSend;
  Serial.println("Audio terminato: ricezione/stampa NON confermate. Attesa 5 minuti.");
  return true;
}
static void sendPending() {
  if(queued.empty()||fault||!audioOK||coolingDown())return;
  const size_t description=PRINT_DESCRIPTION?MAX_DESCRIPTION:0;
  size_t count=0;
  std::string best;
  // Massimo prefisso cronologico che entra nella RAM BASIC configurata.
  for(size_t n=1;n<=queued.size();++n){
    if(!testPending)NewsAI::annotate(queued[n-1]);
    auto bas=NewsBasic::batchProgram(queued,n,description,currentColor,PRINT_CSIZE,CYCLE_COLORS);
    auto m=SharpBasic1500::misuraImmagine(bas.c_str());
    if(!m.ok()||m.lunghezza>MAX_IMG)break;
    count=n;best=std::move(bas);
  }
  if(!count&&!queued.front().status){
    // Mantiene la stampa anche se l'arricchimento supera la RAM dello Sharp.
    auto compact=queued.front();
    for(;;){
      auto bas=NewsBasic::program(compact,description,currentColor,PRINT_CSIZE);
      auto m=SharpBasic1500::misuraImmagine(bas.c_str());
      if(m.ok()&&m.lunghezza<=MAX_IMG){best=std::move(bas);count=1;break;}
      if(!compact.annotation.people.empty())compact.annotation.people.pop_back();
      else if(!compact.annotation.keywords.empty())compact.annotation.keywords.pop_back();
      else if(description&&!compact.description.empty())compact.description.clear();
      else break;
    }
    if(count)Serial.println("[NEWS] Annotazioni o descrizione opzionale ridotte per rispettare MAX_IMG; titolo conservato.");
  }
  if(!count){Serial.println("Una sola notizia supera MAX_IMG o BASIC non valido");fault=true;return;}
  Serial.printf("Notizie in questo invio: %u; restanti: %u\n",unsigned(count),unsigned(queued.size()-count));
  if(!sendProgram(best))return;
  for(size_t i=0;i<count;++i)currentColor=NewsBasic::nextColor(currentColor,CYCLE_COLORS);
  queued.erase(queued.begin(),queued.begin()+count);
  testPending=false;
}
// Acquisizione comune alla rassegna iniziale e al timer periodico.
static bool readMeteo(bool force,std::time_t& measured,std::string& date,std::vector<std::string>& rows){
  Serial.println("[METEO] Lettura diretta tabella Gazzata (stream-fix)...");
  measured=0;date.clear();rows.clear();
  // Prima acquisisci le misure: la pagina grande e' solo una fonte opzionale dell'orario.
  {
    std::string html;
    if(!fetchMeteoHtml(MeteoGazzata::TABLE_URL,24UL*1024,html,nullptr)){
      Serial.println("[METEO] Tabella non disponibile; nessuna stampa.");return false;
    }
    rows=MeteoGazzata::parseRows(html);
    if(rows.empty()){
      Serial.printf("[METEO] Nessuna misura valida. Inizio HTML ricevuto: %.400s\n",html.c_str());
      return false;
    }
    Serial.printf("[METEO] %u righe valide.\n",unsigned(rows.size()));
    for(const auto& row:rows)Serial.printf("[METEO] %s\n",row.c_str());
  }
  {
    // La pagina principale e' facoltativa. Non conservarla mai integralmente.
    static MeteoGazzata::TimestampScanner scanner;
    const time_t now=time(nullptr);
    scanner.reset(now);
    std::string unused;
    Serial.println("[METEO] Ricerca orario in streaming (finestra max 2048 byte).");
    if(fetchMeteoHtml(MeteoGazzata::STATION_URL,256UL*1024,unused,&scanner)){
      measured=scanner.measured;date=scanner.label;
      if(scanner.fresh()){
        Serial.printf("[METEO] Misura: %s; eta' %.0f s\n",date.c_str(),difftime(now,measured));
      }else if(now>=1577836800 && difftime(now,measured)>1800){
        Serial.printf("[METEO] Dati del sito troppo vecchi: %s. Nessuna stampa.\n",date.c_str());return false;
      }else{
        rows.insert(rows.begin(),"FRESCHEZZA NON VERIFICATA");
        Serial.printf("[METEO] Ora sito: %s; freschezza non verificabile.\n",date.c_str());
      }
    }
  }
  if(date.empty()){
    date="ORA MISURA NON VERIFICATA";
    measured=0;
    Serial.println("[METEO] Orario indisponibile: stampa delle misure online con avviso.");
  }
  if(!force&&measured!=0&&measured==lastMeteoPrinted){Serial.println("[METEO] Misura gia' stampata.");return false;}
  return true;
}
// Indipendente dal timer RSS. Le code di notizie non vengono modificate.
static bool serviceMeteo(bool startupRequest){
  if(!MeteoGazzata::ENABLED||!startupDone||fault||!audioOK||coolingDown())return false;
  const bool retry=startupWeatherRetry||startupRequest;
  const bool due=uint32_t(millis()-lastMeteo)>=(retry?METEO_STARTUP_RETRY_MS:METEO_MS);
  if(!due&&!meteoRequested&&!startupRequest)return false;
  const bool manual=meteoRequested;meteoRequested=false;
  if(due||startupRequest||retry)lastMeteo=millis();
  std::time_t measured=0;std::string date;std::vector<std::string> rows;
  if(!readMeteo(manual||retry,measured,date,rows)){
    if(retry){startupWeatherRetry=true;lastMeteo=millis();Serial.println("[METEO] Avvio: nuovo tentativo tra 5 minuti.");}
    return false;
  }
  auto bas=NewsBasic::weatherProgram(date,rows,currentColor);
  auto m=SharpBasic1500::misuraImmagine(bas.c_str());
  if(!m.ok()||m.lunghezza>MAX_IMG){
    Serial.println("[METEO] BASIC troppo grande/non valido; nessuna stampa.");
    if(retry){startupWeatherRetry=true;lastMeteo=millis();}return false;
  }
  const uint32_t rssCheck=lastCheck;
  if(!sendProgram(bas)){if(retry)startupWeatherRetry=true;return false;}
  lastCheck=rssCheck; // non azzerare il timer delle notizie per il meteo
  if(retry)lastMeteo=millis(); // dal primo invio torna all'intervallo normale
  startupWeatherRetry=false;
  lastMeteoPrinted=measured;
  currentColor=NewsBasic::nextColor(currentColor,CYCLE_COLORS);
  return true;
}
static void startup() {
  struct tm local{};
  bool clockOK=getLocalTime(&local,20);
  // Dopo un reset software l'RTC puo' essere ancora valido anche senza Wi-Fi.
  // Attendere davvero l'IP prima di iniziare RSS/NYT/meteo.
  const uint32_t elapsed=uint32_t(millis()-bootMillis);
  if(!wifiReady() && elapsed<WIFI_CONNECT_GRACE_MS)return;
  if(!clockOK && elapsed<STARTUP_WAIT_MS)return;
  std::vector<NewsBasic::News> initial, alerts;
  bool baselineOK=checkNetwork(initial,alerts);
  baselineMillis=millis();
  clockOK=getLocalTime(&local,20);
  int64_t epoch=clockOK?static_cast<int64_t>(time(nullptr)):0;
  std::vector<NewsBasic::News> initialNYT;
  bool nytOK=false,nytResponse=false;
  if(NYT_ENABLED)nytOK=fetchLatest(NYT_RSS_URL,initialNYT,nytResponse);
  tracker.baseline(initial,epoch);
  // Se al boot mancano sia feed sia orologio, recupera la soglia quando NTP torna.
  baselinePending=!baselineOK&&!clockOK;
  if(NYT_ENABLED){
    nytTracker.baseline(initialNYT,epoch);
    nytBaselinePending=!nytOK&&!clockOK;
    Serial.printf("Avvio NYT: %u notizie nella fotografia iniziale%s\n",unsigned(initialNYT.size()),nytOK?"":" (RSS non disponibile)");
  }
  Serial.printf("Avvio Fatto: %u notizie nella fotografia iniziale%s\n",unsigned(initial.size()),baselineOK?"":" (RSS non disponibile)");
  // La fotografia contiene anche le notizie stampate ora: nessun duplicato al primo ciclo.
  auto first=NewsBasic::selectStartupNews(initial,initialNYT,STARTUP_FATTO&&baselineOK,STARTUP_NYT&&NYT_ENABLED&&nytOK);
  // Le fotografie iniziali non servono piu': i tracker e first hanno gia' i dati necessari.
  std::vector<NewsBasic::News>().swap(initial);
  std::vector<NewsBasic::News>().swap(initialNYT);
  Serial.printf("[AVVIO] Notizie iniziali selezionate: %u; heap=%u, blocco massimo=%u\n",unsigned(first.size()),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxAllocHeap()));
  for(auto& n:first)NewsAI::annotate(n);
  std::time_t measured=0;std::string weatherDate;std::vector<std::string> weatherRows;
  bool weatherOK=false;
  if(STARTUP_METEO&&MeteoGazzata::ENABLED){
    lastMeteo=millis();
    weatherOK=readMeteo(true,measured,weatherDate,weatherRows);
    if(!weatherOK){
      weatherRows.clear();startupWeatherRetry=true;lastMeteo=millis();
      Serial.println("[METEO] Avvio: dati non disponibili, nuovo tentativo tra 5 minuti.");
    }else startupWeatherRetry=false;
  }
  const size_t description=PRINT_DESCRIPTION?MAX_DESCRIPTION:0;
  auto build=[&](size_t count,bool meteo){
    return NewsBasic::startupBatchProgram(clockOK?&local:nullptr,PRINT_COLOR,PRINT_CSIZE,alerts,CYCLE_COLORS,
       first,count,description,weatherDate,meteo?weatherRows:std::vector<std::string>{});
  };
  auto fits=[](const std::string& bas){auto m=SharpBasic1500::misuraImmagine(bas.c_str());return m.ok()&&m.lunghezza<=MAX_IMG;};
  size_t count=0;std::string best=build(0,false);
  for(size_t i=1;i<=first.size();++i){auto candidate=build(i,false);if(!fits(candidate))break;best=std::move(candidate);count=i;}
  bool weatherIncluded=false;
  if(weatherOK&&count==first.size()){
    auto candidate=build(count,true);
    if(fits(candidate)){best=std::move(candidate);weatherIncluded=true;}
  }
  if(sendProgram(best)){
    startupDone=true;
    if(!alerts.empty())currentColor=NewsBasic::nextColor(currentColor,CYCLE_COLORS);
    for(size_t i=0;i<alerts.size()+count+(weatherIncluded?1:0);++i)currentColor=NewsBasic::nextColor(currentColor,CYCLE_COLORS);
    queued.insert(queued.end(),first.begin()+count,first.end());
    if(weatherIncluded){lastMeteoPrinted=measured;lastMeteo=millis();startupWeatherRetry=false;}
    startupWeatherPending=weatherOK&&!weatherIncluded;
    if(startupWeatherPending)Serial.println("[METEO] Dati validi: invio separato per limite BASIC.");
    startupRemainder=!queued.empty()||startupWeatherPending;
    Serial.printf("[AVVIO] Notizie inviate=%u, in attesa=%u, meteo inviato=%d, meteo in attesa=%d\n",unsigned(count),unsigned(queued.size()),weatherIncluded,startupWeatherPending);
  }else network=NetworkState::Monitor{}; // eventuale riprova dopo R
}
static void enqueueSecondary(){
  if(!NYT_ENABLED||!NewsBasic::secondaryAllowed(true,queued))return;
  if(nytWaiting.empty()){
    std::vector<NewsBasic::News> result;bool response=false;
    if(!fetchLatest(NYT_RSS_URL,result,response)){
      Serial.println("[NYT] Feed non disponibile; nessuna notizia secondaria.");return;
    }
    if(nytBaselinePending){
      struct tm local{};
      if(getLocalTime(&local,20)){
        int64_t start=static_cast<int64_t>(time(nullptr))-uint32_t(millis()-baselineMillis)/1000;
        nytTracker.baseline({},start);
      }else nytTracker.baseline(result,0);
      nytBaselinePending=false;
    }
    nytWaiting=nytTracker.collect(result);
  }
  if(NewsBasic::takeSecondary(nytWaiting,queued)){
    Serial.printf("[NYT] Una notizia accodata; %u in attesa.\n",unsigned(nytWaiting.size()));
  }
}
static void serialCommands() {
  while(Serial.available()){
    char c=Serial.read();
    if(c=='T'||c=='t'||c=='Y'||c=='y'){
      if(coolingDown()||fault||startupRemainder||!queued.empty()||(!startupDone&&WIFI_SSID[0])){Serial.println("Attesa, avvio o errore; test ignorato");continue;}
      NewsBasic::News sample;sample.title="PROVA STAMPA AUTOMATICA";
      sample.description="QUESTO E' UN TEST DEL COLLEGAMENTO ESP32 E SHARP PC-1500A.";
      sample.title="MARIO ROSSI: NUOVO TEST DEL PLOTTER";
      sample.annotation.keywords={"TEST","PLOTTER"};sample.annotation.people={{"MARIO ROSSI","MARIO ROSSI","PERSONAGGIO FITTIZIO PER IL COLLAUDO"}};
      if(c=='Y'||c=='y'){
        sample.english=true;
        sample.originalTitle="Mario Rossi tests the new plotter";
        sample.title=NewsBasic::plain(sample.originalTitle);
        sample.italianTitle="MARIO ROSSI PROVA IL NUOVO PLOTTER";
        sample.annotation.keywords={"PROVA","PLOTTER"};
      }
      sample.date="TEST LOCALE - NON E' UNA NOTIZIA";queued.push_back(sample);testPending=true;
    } else if(c=='M'||c=='m'){
      if(!MeteoGazzata::ENABLED||!WIFI_SSID[0])Serial.println("[METEO] Disabilitato o Wi-Fi non configurato.");
      else {meteoRequested=true;Serial.println("[METEO] Richiesta manuale accodata.");}
    } else if(c=='F'||c=='f'){
      // Non anticipa mai il primo controllo o i cinque minuti dopo l'audio.
      if(startupDone&&!startupRemainder&&queued.empty()&&!fault&&!coolingDown())lastCheck=millis()-CHECK_MS;
      else Serial.println("F ignorato: attesa, avvio o errore");
    } else if(c=='R'||c=='r'){
      if(fault&&audioOK){fault=false;Serial.println("Ripristino: la coda viene conservata; verificare CHAIN");}
      else Serial.println("R: nessun errore recuperabile (per errore RMT riavviare)");
    } else if(c=='?'){
      logWifi();
      Serial.printf("[AVVIO] Fatto=%d NYT=%d Meteo=%d completamento=%d\n",STARTUP_FATTO,STARTUP_NYT,STARTUP_METEO,startupRemainder);
      Serial.printf("[METEO] Abilitato=%d; intervallo=%u min; richiesta=%d; riprova avvio=%d\n",MeteoGazzata::ENABLED,MeteoGazzata::INTERVAL_MIN,meteoRequested,startupWeatherRetry);
      Serial.printf("[AI] Cache: %u/100\n",NewsAI::cacheSize());
      Serial.printf("[NYT] Abilitato=%d; coda secondaria=%u\n",NYT_ENABLED,unsigned(nytWaiting.size()));
      Serial.printf("WiFi=%d Internet=%d RSS=%d avvio=%d attesa=%d coda=%u fault=%d\n",WiFi.status()==WL_CONNECTED,int(network.internet),int(network.feed),startupDone,coolingDown(),unsigned(queued.size()),fault);
    }
  }
}
void setup(){
  Serial.begin(115200);delay(200);bootMillis=millis();lastMeteo=bootMillis;
  Serial.println("ESP32 Sharp News v1.10 meteo-stream-fix - Fatto / NYT World, IA e Meteo Gazzata");
  NewsBasic::setUnderline(AI_UNDERLINE,AI_UNDERLINE_OFFSET);
  NewsAI::begin();
  setenv("TZ",TIME_ZONE,1);tzset();
  pinMode(LED_PIN,OUTPUT);wifiLED(false);
  esp_err_t e=audio.begin(AUDIO_PIN);audioOK=e==ESP_OK;
  if(!audioOK){fault=true;Serial.printf("Audio init: %s\n",esp_err_to_name(e));}
  startWifi();
  Serial.println("Pronto. Sullo Sharp: 10 CHAIN \"NEWS\" -> RUN. T=test, Y=test bilingue, F=fetch, M=meteo, R=recupero, ?=stato");
  Serial.printf("Stampa: CSIZE %u, descrizione %s, colore %u (%s), max %u notizie\n",PRINT_CSIZE,PRINT_DESCRIPTION?"SI":"NO",currentColor,CYCLE_COLORS?"rotazione":"fisso",MAX_NEWS);
}
void loop(){
  serialCommands();
  bool connected=wifiReady();
  retryWifi(connected);
  if(connected&&!wasConnected){
    Serial.println("[WIFI] Indirizzo IP acquisito.");logWifi();ntpStarted=false;
    if(startupDone && !coolingDown())lastCheck=millis()-CHECK_MS;
  }
  if(!connected&&wasConnected)Serial.println("Wi-Fi disconnesso");
  wasConnected=connected;
  serviceClock(connected);
  if(fault||coolingDown()){delay(20);return;}
  waitingAfterSend=false;
  if(!startupDone){
    if(WIFI_SSID[0])startup();
    else if(testPending)sendPending(); // collaudo con SSID vuoto
    delay(20);return;
  }
  // Prima termina la rassegna iniziale. Il normale controllo RSS riparte
  // dopo l'ultimo invio iniziale, mantenendo la pausa CHAIN di CHECK_MS.
  if(startupRemainder){
    if(!queued.empty()){sendPending();delay(20);return;}
    if(startupWeatherPending){
      startupWeatherPending=false;
      // Rileggi online per non stampare una misura ormai vecchia.
      if(serviceMeteo(true))lastCheck=lastSend;
    }
    startupRemainder=false;
    delay(20);return;
  }
  if(testPending){sendPending();delay(20);return;}
  // Controlla gli stati anche quando il Wi-Fi non e' connesso o c'e' una coda.
  if(uint32_t(millis()-lastCheck)>=CHECK_MS){
    std::vector<NewsBasic::News> result, alerts;
    bool feedOK=checkNetwork(result,alerts);
    // Priorita' agli avvisi appena rilevati, nello stesso BASIC delle notizie.
    queued.insert(queued.begin(),alerts.begin(),alerts.end());
    if(feedOK){
      if(baselinePending){
        struct tm local{};
        if(getLocalTime(&local,20)){
          int64_t start=static_cast<int64_t>(time(nullptr))-uint32_t(millis()-baselineMillis)/1000;
          tracker.baseline({},start);
        }else tracker.baseline(result,0); // senza data non ristampare lo storico
        baselinePending=false;
      }
      // Mantieni la politica precedente: svuota i gruppi RSS gia' accodati
      // prima di acquisirne altri. Il monitor di rete resta attivo ogni 5 min.
      bool pendingNews=false;for(const auto& n:queued)if(!n.status){pendingNews=true;break;}
      if(!pendingNews){
        auto fresh=tracker.collect(result);
        Serial.printf("Nuove notizie: %u\n",unsigned(fresh.size()));
        queued.insert(queued.end(),fresh.begin(),fresh.end());
        // Solo dopo un controllo riuscito del Fatto, senza notizie nuove
        // e senza arretrati principali. Una sola notizia NYT per ciclo.
        if(NewsBasic::secondaryAllowed(feedOK,queued))enqueueSecondary();
      }
    }
    lastCheck=millis();
  }
  if(serviceMeteo(false)){delay(20);return;}
  if(!queued.empty())sendPending();
  delay(20);
}
