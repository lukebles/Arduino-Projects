/*
  I programmi risiedono esclusivamente in LittleFS (cartella data/).
  Consultare README.md per i programmi che richiedono memoria macchina.

  ESP32-WROOM-32 -> CE-150 -> PC-1500 / PC-1500A. Versione 5.0.
  Access point aperto: sharp-pc-1500. Pagina: http://192.168.4.1/
  Uscita audio GPIO 25, tramite il circuito di accoppiamento alla presa EAR.
  Il pulsante fisico e il collegamento a GPIO 27 sono eliminati.
  Arduino-ESP32 >= 3.1. Nessuna libreria aggiuntiva da installare.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
static bool fsReady = false;
static String selectedSource, selectedName;
#include <esp_arduino_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include "PaginaWeb.h"

#if ESP_ARDUINO_VERSION_MAJOR < 3 || (ESP_ARDUINO_VERSION_MAJOR == 3 && ESP_ARDUINO_VERSION_MINOR < 1)
#error "Installare esp32 by Espressif Systems versione 3.1 o successiva."
#endif

static constexpr uint8_t AUDIO_PIN = 25;
static constexpr size_t MAX_IMG = 16384;
static const char AP_SSID[] = "sharp-pc-1500";
static const IPAddress AP_IP(192, 168, 4, 1);
static const IPAddress AP_MASK(255, 255, 255, 0);

enum class Fase : uint8_t { Avvio, Pronto, Preparazione, Invio, Completato, Errore };
struct Stato {
  Fase fase = Fase::Avvio;
  bool disponibile = false;
  uint32_t id = 0;
  uint32_t inizioMs = 0;
  uint32_t durataMs = 0;
  size_t programma = 0;
  size_t byteImg = 0;
  size_t righe = 0;
  char messaggio[192] = "Avvio del dispositivo...";
};

static WebServer server(80);
static SharpCassette1500::Uscita audio;
static TaskHandle_t lavoratore = nullptr;
static portMUX_TYPE mutexStato = portMUX_INITIALIZER_UNLOCKED;
static Stato stato;
static bool webAvviato = false;

// Dichiarazioni esplicite anche per il preprocessore degli sketch Arduino.
static Stato leggiStato();
static bool occupato(Fase fase);
static const char *nomeFase(Fase fase);
static void impostaFase(Fase fase, const char *messaggio, bool fatale = false);
static void erroreBasic(const SharpBasic1500::Risultato &r);
static bool prenotaInvio(size_t indice);
static bool validName(const String &n);
static String pathFor(const String &n);
static void inviaCatalogo();
static void eseguiInvio();
static void taskInvio(void *arg);
static String escapeJson(const char *testo);
static void rispondiStato(int codice);
static void paginaPrincipale();
static void richiestaInvio();
static void nonTrovato();
void setup();
void loop();

static Stato leggiStato() {
  portENTER_CRITICAL(&mutexStato);
  const Stato copia = stato;
  portEXIT_CRITICAL(&mutexStato);
  return copia;
}

static bool occupato(Fase fase) {
  return fase == Fase::Preparazione || fase == Fase::Invio;
}

static const char *nomeFase(Fase fase) {
  switch (fase) {
    case Fase::Avvio: return "avvio";
    case Fase::Pronto: return "pronto";
    case Fase::Preparazione: return "preparazione";
    case Fase::Invio: return "invio";
    case Fase::Completato: return "completato";
    case Fase::Errore: return "errore";
  }
  return "errore";
}

static void impostaFase(Fase fase, const char *messaggio, bool fatale) {
  char testo[sizeof(stato.messaggio)] = {};
  snprintf(testo, sizeof(testo), "%s", messaggio);
  const uint32_t adesso = millis();
  portENTER_CRITICAL(&mutexStato);
  stato.fase = fase;
  if (fase == Fase::Invio) stato.inizioMs = adesso;
  if (fatale) stato.disponibile = false;
  memcpy(stato.messaggio, testo, sizeof(testo));
  portEXIT_CRITICAL(&mutexStato);
  Serial.println(testo);
}

static void erroreBasic(const SharpBasic1500::Risultato &r) {
  char testo[192];
  snprintf(testo, sizeof(testo), "%s. Riga testo %u, numero BASIC %u, colonna %u.",
           SharpBasic1500::descriviErrore(r.errore), unsigned(r.rigaTesto),
           unsigned(r.numeroRiga), unsigned(r.colonna));
  impostaFase(Fase::Errore, testo);
}

static bool prenotaInvio(size_t indice) {
  static const char messaggio[] = "Preparazione del programma...";
  portENTER_CRITICAL(&mutexStato);
  const bool accettato = stato.disponibile && !occupato(stato.fase) && lavoratore;
  if (accettato) {
    stato.fase = Fase::Preparazione;
    ++stato.id;
    stato.programma = indice;
    stato.inizioMs = 0;
    stato.byteImg = stato.righe = stato.durataMs = 0;
    memcpy(stato.messaggio, messaggio, sizeof(messaggio));
  }
  portEXIT_CRITICAL(&mutexStato);
  return accettato;
}

static void eseguiInvio() {
  const Stato s = leggiStato();
  if (s.fase != Fase::Preparazione) return;
  const auto misura = SharpBasic1500::misuraImmagine(selectedSource.c_str());
  if (!misura.ok()) { erroreBasic(misura); return; }
  if (misura.lunghezza > MAX_IMG) {
    impostaFase(Fase::Errore, "Il programma supera il limite di 16384 byte.");
    return;
  }
  auto *img = static_cast<uint8_t *>(malloc(misura.lunghezza));
  if (!img) {
    impostaFase(Fase::Errore, "RAM insufficiente per il programma. Puoi riprovare.");
    return;
  }
  // Rimangono disattivate le estensioni ROM, come nella versione verificata.
  const auto r = SharpBasic1500::creaImmagine(selectedSource.c_str(), img, misura.lunghezza);
  if (!r.ok()) { free(img); erroreBasic(r); return; }
  const uint32_t durata = uint32_t((SharpCassette1500::durataMicrosecondi(r.lunghezza) + 999) / 1000);
  portENTER_CRITICAL(&mutexStato);
  stato.byteImg = r.lunghezza;
  stato.righe = r.righe;
  stato.durataMs = durata;
  portEXIT_CRITICAL(&mutexStato);
  impostaFase(Fase::Invio, "Invio in corso. Attendi la fine del caricamento sullo Sharp.");
  const esp_err_t e = audio.invia(img, r.lunghezza, selectedName.c_str());
  free(img);
  if (e == ESP_OK) {
    impostaFase(Fase::Completato, "Invio terminato. Controlla lo Sharp, poi digita RUN e premi ENTER.");
  } else if (e == ESP_ERR_NO_MEM) {
    impostaFase(Fase::Errore, "RAM insufficiente per il segnale. Puoi riprovare.");
  } else {
    char testo[192];
    snprintf(testo, sizeof(testo), "Errore uscita audio: %s. Riavvia il dispositivo.", esp_err_to_name(e));
    impostaFase(Fase::Errore, testo, true);
  }
}

static void taskInvio(void *arg) {
  (void)arg;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    eseguiInvio();
  }
}

static String escapeJson(const char *testo) {
  String risultato;
  for (const uint8_t *p = reinterpret_cast<const uint8_t *>(testo); *p; ++p) {
    if (*p == '"' || *p == '\\') { risultato += '\\'; risultato += char(*p); }
    else if (*p < 32) {
      char codice[7];
      snprintf(codice, sizeof(codice), "\\u%04x", unsigned(*p));
      risultato += codice;
    } else risultato += char(*p);
  }
  return risultato;
}

static void rispondiStato(int codice) {
  const Stato s = leggiStato();
  const uint32_t trascorsi = s.fase == Fase::Invio ? millis() - s.inizioMs :
                             s.fase == Fase::Completato ? s.durataMs : 0;
  uint32_t percentuale = 0;
  if (s.fase == Fase::Completato) percentuale = 100;
  else if (s.fase == Fase::Invio && s.durataMs) {
    percentuale = uint32_t(uint64_t(trascorsi) * 100 / s.durataMs);
    if (percentuale > 99) percentuale = 99; // Fine confermata solo da RMT.
  }
  String json;
  json.reserve(640);
  json += "{\"id\":"; json += String(static_cast<unsigned long>(s.id));
  json += ",\"fase\":\""; json += nomeFase(s.fase);
  json += "\",\"disponibile\":"; json += s.disponibile ? "true" : "false";
  json += ",\"occupato\":"; json += occupato(s.fase) ? "true" : "false";
  json += ",\"nome\":\""; json += escapeJson(selectedName.c_str());
  json += "\",\"byteImg\":"; json += String(static_cast<unsigned long>(s.byteImg));
  json += ",\"righe\":"; json += String(static_cast<unsigned long>(s.righe));
  json += ",\"durataMs\":"; json += String(static_cast<unsigned long>(s.durataMs));
  json += ",\"trascorsiMs\":"; json += String(static_cast<unsigned long>(trascorsi));
  json += ",\"percentuale\":"; json += String(static_cast<unsigned long>(percentuale));
  json += ",\"messaggio\":\""; json += escapeJson(s.messaggio); json += "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(codice, "application/json; charset=utf-8", json);
}

static void paginaPrincipale() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", PAGINA_WEB);
}

static bool validName(const String &n) {
  if (!n.length() || n.length()>16) return false;
  for (size_t i=0;i<n.length();++i) if (!isalnum((unsigned char)n[i]) && n[i]!='-' && n[i]!='_') return false;
  return true;
}
static String pathFor(const String &n) { return "/"+n+".bas"; }
static void inviaCatalogo() {
  // Catalogo in sola lettura: nessun comando web di scrittura/formattazione.
  String json="[";
  if (fsReady) {
    File root=LittleFS.open("/");
    if (!root || !root.isDirectory()) {
      Serial.println("LittleFS: impossibile aprire la radice.");
      server.send(500,"application/json","{\"errore\":\"Elenco programmi non disponibile.\"}");
      return;
    }
    for (File f=root.openNextFile();f;f=root.openNextFile()) {
      String n=f.name(); if(n.startsWith("/")) n.remove(0,1);
      if(f.isDirectory() || !n.endsWith(".bas")) continue;
      n.remove(n.length()-4); if(!validName(n)) continue;
      if(json.length()>1) json+=',';
      json+="{\"nome\":\""+n+"\",\"titolo\":\""+n+"\"}";
    }
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200,"application/json",json+"]");
}
static void richiestaInvio() {
  if (!leggiStato().disponibile) { rispondiStato(503); return; }
  if (occupato(leggiStato().fase)) { rispondiStato(409); return; }
  String n=server.arg("programma"), source;
  if(validName(n)) {
    if(fsReady && LittleFS.exists(pathFor(n))) { File f=LittleFS.open(pathFor(n),"r"); if(f && f.size()<=65536) source=f.readString(); }
  }
  if(!source.length()) {server.send(400,"application/json","{\"messaggio\":\"Programma non disponibile.\"}");return;}
  selectedSource=source; selectedName=n;
  if (!prenotaInvio(0)) { rispondiStato(409); return; }
  rispondiStato(202); xTaskNotifyGive(lavoratore);
}
static void nonTrovato() {
  server.send(404, "text/plain; charset=utf-8", "Pagina non trovata.");
}

void setup() {
  Serial.begin(115200);
  fsReady=LittleFS.begin(false);
  Serial.println("PC1500 5.0");
  if (fsReady) {
    Serial.printf("LittleFS: %lu / %lu byte utilizzati.\n", (unsigned long)LittleFS.usedBytes(), (unsigned long)LittleFS.totalBytes());
  } else {
    Serial.println("LittleFS: mount fallito. Caricare la cartella data con Arduino IDE; nessuna formattazione automatica.");
  }
  if (!WiFi.mode(WIFI_AP) || !WiFi.softAPConfig(AP_IP, AP_IP, AP_MASK) ||
      !WiFi.softAP(AP_SSID, nullptr)) {
    Serial.println("Impossibile avviare l'access point. Riavvia il dispositivo.");
    return;
  }
  {
    const esp_err_t e = fsReady ? audio.begin(AUDIO_PIN) : ESP_FAIL;
    if (!fsReady) {
      impostaFase(Fase::Errore, "Programmi non disponibili. Verifica il caricamento da Arduino IDE e riavvia.", true);
    } else if (e != ESP_OK) {
      impostaFase(Fase::Errore, "Inizializzazione audio fallita. Riavvia il dispositivo.", true);
    } else if (xTaskCreate(taskInvio, "SharpUpload", 8192, nullptr, 1, &lavoratore) != pdPASS) {
      impostaFase(Fase::Errore, "RAM insufficiente per avviare l'invio. Riavvia il dispositivo.", true);
    } else {
      portENTER_CRITICAL(&mutexStato);
      stato.disponibile = true;
      portEXIT_CRITICAL(&mutexStato);
      impostaFase(Fase::Pronto, "Metti lo Sharp in RUN, digita CLOAD e premi ENTER. Poi avvia l'upload.");
    }
  }
  // La pagina resta disponibile anche per mostrare un errore del programma/audio.
  server.on("/", HTTP_GET, paginaPrincipale);
  server.on("/api/stato", HTTP_GET, []() { rispondiStato(200); });
  server.on("/api/programmi", HTTP_GET, inviaCatalogo);
  server.on("/api/invia", HTTP_POST, richiestaInvio);
  server.onNotFound(nonTrovato);
  server.begin();
  webAvviato = true;
  Serial.printf("Rete aperta: %s\nPagina: http://%s/\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void loop() {
  if (webAvviato) server.handleClient();
  delay(2); // Il task audio lavora separatamente; il web server rimane reattivo.
}
