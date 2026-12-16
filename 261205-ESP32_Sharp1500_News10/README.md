# ESP32 Sharp News 10 (v1.10) — Fatto Quotidiano, NYT World e meteo Gazzata

## Revisione impaginazione e taglio carta

Questa revisione parte dal progetto News10 fornito dall'utente, comprensivo della correzione di acquisizione meteo e della rimozione degli spazi ai margini delle righe. Non cambia la configurazione, il protocollo audio, l'IA o la pianificazione delle fonti.

- Ogni separatore e' una riga di 18 trattini in `CSIZE 2`, anche per il meteo, gli avvisi di rete e quando `PRINT_CSIZE=1`. Nessun `LF 1` aggiuntivo dopo i separatori intermedi. Si conserva la normale interlinea del testo piccolo e il salto intero dopo i blocchi piccoli.
- Un unico `LF 1` in `CSIZE 2` segue immediatamente il separatore finale, prima delle istruzioni LCD e di `CHAIN "NEWS"`, per consentire il taglio della carta quando lo Sharp torna in ascolto. Se il limite BASIC richiede piu' trasmissioni, ogni trasmissione termina con il proprio CHAIN e il proprio avanzamento finale.
- Temperatura, umidita' e pressione sono le prime misure e vengono stampate in `CSIZE 2`, una riga per misura. Intestazione, data e altre misure restano in `CSIZE 1`. Per rispettare le 18 colonne si elimina, se necessario, lo spazio prima dell'unita' o l'unita' stessa (C, %, hPa implicite); per valori insolitamente lunghi si riduce la precisione decimale solo quanto necessario. Il valore acquisito dal parser e la diagnostica seriale restano invariati.
- Test aggiuntivo `test/test_print_layout.cpp`: verifica dimensioni, larghezze, assenza di spazi ai margini, numero di separatori, unico LF finale, posizionamento di CHAIN, misure parziali, avvio e stampa ordinaria, conversione IMG e trama audio. Esempio di listato: `test/esempio_stampa_meteo.bas` (dati sintetici).


## Novità News10 — rassegna iniziale

Conservare il proprio `Config.h` dalla versione News9 (crearlo copiando `Config esempio.h` solo per una nuova installazione). Aggiungere una sola volta le tre impostazioni seguenti, senza alterare Wi-Fi, chiave API e altre preferenze:

```cpp
static constexpr bool STARTUP_FATTO = true;
static constexpr bool STARTUP_NYT = true;
static constexpr bool STARTUP_METEO = true;
```

Ogni opzione è indipendente; `false` disattiva solo la stampa iniziale della relativa fonte, non i controlli periodici. `NYT_ENABLED` e `MeteoGazzata::ENABLED` rimangono gli interruttori generali delle rispettive fonti.

- All'accensione, dopo la connessione e l'attesa NTP (massimo `STARTUP_WAIT_MS` prima delle richieste HTTP), si recuperano i due feed da Internet. Si seleziona il primo item della lista ordinata per data RSS di ogni fonte abilitata. Il NYT è indipendente dal Fatto **solo in questa fase**. Gli altri item presenti nella fotografia iniziale sono ignorati come prima. Le notizie selezionate sono già incluse nella fotografia dei due tracker, quindi non vengono stampate nuovamente nei successivi controlli della sessione.
- Si acquisisce il meteo Gazzata dalle due pagine web configurate in `MeteoGazzata.h`, senza IA. Misure mancanti o non valide sono omesse. Si legge prima la tabella e poi, se disponibile, l'orario: i dati accertati come piu' vecchi di 30 minuti sono scartati; se l'orario o la freschezza non sono verificabili, si stampa con l'apposito avviso. Se l'acquisizione iniziale fallisce, si ritenta dopo 5 minuti. Se una fonte fallisce, le altre possono essere stampate ugualmente.
- La stampa iniziale contiene, nell'ordine: intestazione e diagnostica, ultima notizia Fatto, ultima notizia NYT (originale piccolo, traduzione italiana se disponibile), dati meteo con tre misure principali grandi e le altre piccole. Analisi IA, cache e regole di stampa sono le medesime del funzionamento ordinario. La rassegna può richiedere più tempo per le richieste HTTP/IA.
- Si tenta un unico programma BASIC con un solo `CHAIN "NEWS"`. Se supera `MAX_IMG` (4096 byte di default), si invia il prefisso che entra in memoria e si conserva il resto in coda, rispettando la pausa `CHECK_MS` fra gli invii. Se occorre un blocco meteo separato, si rilegge la stazione prima di inviarlo. Il controllo ordinario RSS riprende dopo il completamento della rassegna e la normale pausa di sicurezza. L'audio non offre una conferma di ricezione o stampa dal CE-150.
- Il meteo resta programmato ogni 48 minuti (`MeteoGazzata.h`); con stampa iniziale attiva il timer parte dal tentativo iniziale (o dal nuovo tentativo se serve un blocco separato). `M` accoda una lettura manuale. L'intervallo RSS resta 5 minuti di default. La priorità ordinaria del Fatto, il fallback NYT e la cache LittleFS da 100 persone restano invariati.
- Sono incluse tutte le correzioni dell'aggiornamento News9 meteo: titoli fino a 600 caratteri normalizzati (troncamento esplicito oltre il limite), spazi compressi senza eliminazione delle parole durante la suddivisione, interlinea ridotta solo in CSIZE 2, salto intero dopo i blocchi piccoli. I caratteri non rappresentabili possono essere sostituiti da spazi o traslitterati come prima. Per la stampa non si superano i 4096 byte; in caso di una singola notizia troppo grande vengono ridotte le annotazioni e l'eventuale descrizione opzionale secondo la procedura già esistente.

### Compilazione e test News10

Aprire `261205-ESP32_Sharp1500_News10.ino` nella cartella omonima. Arduino ESP32 core 3.1 o successivo della serie 3.x, ArduinoJson 7, partizione **Huge APP (3MB No OTA/1MB SPIFFS)**. Conservare il filesystem evitando la cancellazione completa della flash. Nessuna credenziale reale nello ZIP; `.gitignore` protegge `Config.h` non ancora tracciato.

Da `test/` su macOS o Linux:

```sh
for t in test_news test_annotations test_nyt test_meteo_spaces test_startup test_print_layout; do
  g++ -std=c++11 -Wall -Wextra -pedantic -I.. "$t.cpp" ../NewsBasic.cpp ../NewsAnnotations.cpp ../SharpBasic1500.cpp ../SharpCassette1500.cpp ../MeteoGazzata.cpp -o "/tmp/$t" && "/tmp/$t" || break
done
```

Le sei suite sono state eseguite con esito positivo (vedi `test/risultati.txt`). `test/esempio_avvio_completo.bas` è un esempio sintetico della rassegna, non una lettura reale. I test coprono la selezione, i tracker, le combinazioni di stampa, il parser meteo simulato, i limiti BASIC e la trama audio. Non sostituiscono la compilazione dello sketch per ESP32, la verifica delle chiamate HTTP/IA, dei timer sul dispositivo, del filesystem e la prova fisica del CE-150. L'intervallo tra invii è mantenuto prudenzialmente a 5 minuti, anche se la stampa potrebbe finire prima.

---

## Novità News9 del 5 dicembre 2026 (storico; prevale News10)

- Il Fatto Quotidiano resta la fonte primaria. Solo dopo un controllo del Fatto riuscito, senza titoli nuovi e senza notizie principali in coda, si invia al massimo **una** notizia del New York Times – World. Se il Fatto non risponde non si presume che non abbia notizie: si conserva la diagnostica precedente e non si preleva dal NYT. Gli avvisi di rete non impediscono una notizia secondaria quando il Fatto risponde.
- Alla partenza entrambi i feed vengono fotografati; in News10 si stampa opzionalmente solo l'ultimo item di ciascuna fonte; due tracker indipendenti evitano duplicati durante la sessione. Gli arretrati NYT (massimo 20 per lettura, o `MAX_NEWS` se inferiore) rimangono in RAM, in ordine cronologico, e si svuotano uno per volta nei cicli liberi. Si rilegge NYT quando la sua coda è vuota. Come per News8, dopo un riavvio le code si perdono; se un articolo esce dal feed prima che venga letto non può essere recuperato. In caso di molte notizie del Fatto, il NYT può attendere a lungo.
- Una sola chiamata Responses API per titolo: per NYT traduzione fedele EN→IT, parole chiave e persone; per il Fatto titolo invariato. Si cerca nella cache condivisa prima della richiesta usando il titolo originale e, se presente, anche sulla traduzione. Le parole chiave e le nuove note devono corrispondere al titolo italiano. L'originale inglese viene stampato in `CSIZE 1`, senza sottolineature; la traduzione usa `PRINT_CSIZE` (default 2) e le sottolineature grafiche. Le note sono sempre piccole. Con l'aggiornamento meteo integrato in News10, ogni titolo stampato è limitato a 600 caratteri normalizzati; `PRINT_DESCRIPTION` riguarda solo il Fatto.
- Se l'IA non risponde, manca la chiave o la traduzione è vuota/non valida, si stampa solo l'originale inglese in piccolo e le eventuali note già note; nessuna sottolineatura, nessuna traduzione inventata. La cache FIFO permanente rimane `/news_people.json`, stesso formato di News8. La traduzione è generata dall'IA: la sua fedeltà linguistica non è garantita da una verifica indipendente.
- Comando seriale `Y`: prova bilingue fittizia senza API; `T` resta la prova italiana. `?` indica anche la coda NYT. Per il NYT il display LCD riporta `NEWS RSS - NYT`, il nome cassette resta `NEWS`.

### Aggiornamento da News8

Conservare il proprio `Config.h` locale e aggiungere queste due impostazioni (non inserire password nel repository):

```cpp
static constexpr bool NYT_ENABLED = true;
static constexpr char NYT_RSS_URL[] = "https://rss.nytimes.com/services/xml/rss/nyt/World.xml";
```

Con `NYT_ENABLED = false` torna il comportamento con una sola fonte. Usare lo stesso schema già selezionato **Huge APP (3MB No OTA/1MB SPIFFS)** e non cancellare tutta la flash, per conservare la cache LittleFS. Non occorrono nuove librerie rispetto a News8. Non è stato eseguito un collaudo con il feed NYT reale, l'API o l'ESP32: i test locali C++ usano XML e risposte simulate.

### Test bilingue

```sh
cd test
g++ -std=c++11 -Wall -Wextra -pedantic -I.. test_nyt.cpp ../NewsBasic.cpp ../NewsAnnotations.cpp ../SharpBasic1500.cpp ../SharpCassette1500.cpp -o /tmp/test_sharp_nyt
/tmp/test_sharp_nyt
```

I listati di prova sono `test/esempio_nyt_csize1.bas`, `test/esempio_nyt_csize2.bas` e `test/esempio_nyt_offline.bas`. I risultati delle tre suite C++ sono in `test/risultati.txt`.

## Documentazione News8 (funzionalità mantenute)

Questa versione estende News7 con l'analisi dei titoli secondo `rss_monitor_latex_aiX.py`. Il feed, l'intervallo, la gestione degli avvisi di rete, l'esclusione delle notizie già presenti al boot, la rotazione delle penne e il protocollo CHAIN/NEWS rimangono quelli del firmware precedente. L'IA riceve il titolo originale UTF-8 (ma il plotter continua a stampare in ASCII maiuscolo).

### Installazione e sicurezza

1. Aprire lo sketch `.ino` con Arduino IDE, selezionando la propria scheda ESP32 e Arduino-ESP32 3.1 o successivo della serie 3.x, come per News7.
2. Dal Gestore librerie installare **ArduinoJson, versione 7.x (Benoit Blanchon)**. LittleFS è già incluso nel core Arduino-ESP32.
3. Copiare `Config esempio.h` in `Config.h`, oppure integrare in un proprio `Config.h` preesistente le nuove impostazioni IA alla fine del file di esempio. Inserire SSID, password e chiave API solo nel `Config.h` locale. Lo ZIP contiene esclusivamente credenziali vuote o segnaposto. `.gitignore` esclude tutte le combinazioni maiuscole/minuscole di `config.h`; se il file era già tracciato, usare `git rm --cached Config.h` (adattare il percorso) prima del commit. Non inserire mai le credenziali nel file di esempio.
4. `OPENAI_MODEL` riprende il valore dello script Python (`gpt-6-luna`): se il modello non è disponibile per il proprio account API, impostare un modello compatibile con Responses API e Structured Outputs. Le chiamate API possono avere un costo. Il programma non scrive chiavi o password nei log IA.
5. Caricare il firmware e avviare lo Sharp con `10 CHAIN "NEWS"`, quindi `RUN`, come in precedenza. Impostare il monitor seriale a 115200 baud.

La connessione OpenAI verifica il certificato TLS (radici pubbliche GTS/GlobalSign/ISRG in `OpenAIRoots.h`) e non usa `setInsecure()`. È necessaria un'ora NTP valida. Se la catena del server cambia, aggiornare le CA senza disattivare la verifica. La preesistente connessione RSS e le sonde di rete sono invariate e non ricevono la chiave OpenAI.

### Elaborazione e cache

- Per ogni nuova notizia, si cerca prima nel dizionario locale di **100 coppie nome/descrizione**. I nomi completi e le forme effettivamente apprese (cognomi, pseudonimi) possono essere riutilizzati. Non si aggiungono automaticamente cognomi ricavati da nomi completi. Forme ambigue già presenti per persone diverse non sono recuperate senza un nome più preciso. Un omonimo non ancora noto resta comunque un possibile errore: non è un sistema di identificazione certa.
- Il dizionario è FIFO: alla 101ª nuova voce si elimina la più vecchia. Una voce identica non viene reinserita. Una descrizione aggiornata sostituisce la precedente per quella forma del nome.
- Si chiama ancora l'IA per le parole chiave e per riconoscere persone nuove; si passano alla richiesta i personaggi già noti, chiedendo di non rigenerare la loro descrizione, salvo correzioni. Non è possibile stabilire in modo affidabile che un titolo non contenga altri personaggi senza analizzarlo.
- Il titolo del Fatto rimane invariato. Si accettano massimo 3 parole chiave realmente presenti nel titolo e note di massimo 10 parole/150 byte. I nomi citati devono essere presenti nel titolo; il nome completo può essere aggiunto dalla IA quando identificabile. Limite prudenziale di 12 note per titolo; se il programma BASIC non entra in `MAX_IMG`, si riducono le annotazioni, mantenendo la stampa del titolo.
- Le note vengono stampate senza numerini, dopo titolo ed eventuale descrizione RSS, in `CSIZE 1` (36 colonne), con formato `NOME COGNOME: DESCRIZIONE`. Parole chiave e nomi sono sottolineati con segmenti grafici, anche quando il nome va a capo.
- Se l'API fallisce (es. HTTP 429 per quota o rate limit), si stampa il titolo e le sole note recuperate dal dizionario; non si stampa alcun avviso di errore sulla carta. I messaggi di errore sono solo seriali. Si ritentano le richieste su notizie successive dopo una pausa: 15 minuti per 429, un'ora per 401/403/404, `CHECK_MS` per altri errori. Non si richiede nuovamente l'analisi delle notizie già preparate.
- `AI_ENABLED = false` disattiva le chiamate ma consente di riusare le note locali. `AI_WEB_SEARCH = false` di default, come nella chiamata effettiva del Python che non abilita lo strumento web: impostarlo a `true` per abilitare la ricerca, se supportata dal modello (costi aggiuntivi). Nessuna garanzia di esattezza delle descrizioni.

### Persistenza

La cache viene salvata in LittleFS (`/news_people.json`) solo quando cambia. Viene scritto un file temporaneo, poi rinominato. Al riavvio è ricaricata, se il filesystem è disponibile. `AI_CACHE_FORMAT_ON_FAIL = false` evita formattazioni automatiche: se il filesystem non è inizializzato, si usa la RAM (la cache si perde al reset). Per inizializzare una partizione *vuota o sacrificabile*, impostare temporaneamente `AI_CACHE_FORMAT_ON_FAIL = true`, compilare e avviare; poi rimettere `false` e ricaricare il firmware senza cancellare la flash. **La formattazione cancella il contenuto della partizione LittleFS**. Se la scheda non ha una partizione filesystem adeguata, selezionare uno schema di partizionamento che ne preveda una. Il comando `?` sul monitor seriale mostra il numero di voci.

### Collaudo della sottolineatura sul CE-150

Il comando seriale `T` stampa un titolo fittizio (`MARIO ROSSI: NUOVO TEST DEL PLOTTER`) con due parole chiave e una nota; non usa l'API. Per ogni riga con annotazioni, il BASIC passa a `GRAPH`, usa `SORGN` per fissare l'origine, traccia i segmenti `LINE`, ritorna a `(0,0)` e passa a `TEXT` prima di stampare la riga. Passo ipotizzato: 6 unità grafiche per carattere in CSIZE 1, 12 in CSIZE 2. La posizione verticale è regolabile con `AI_UNDERLINE_OFFSET` (default -1, moltiplicato per CSIZE): valori negativi spostano il segmento verso il basso. **La posizione fisica e il ritorno GRAPH/TEXT devono essere collaudati sul plotter reale**. In caso di difficoltà, `AI_UNDERLINE = false` disabilita solo i segmenti e mantiene le note. Il BASIC dimostrativo è in `test/esempio_ia_csize1.bas` e `test/esempio_ia_csize2.bas`.

### Test della versione 8

Da `test/` su macOS o Linux:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic -I.. test_news.cpp ../NewsBasic.cpp ../NewsAnnotations.cpp ../SharpBasic1500.cpp ../SharpCassette1500.cpp -o /tmp/test_sharp_news
/tmp/test_sharp_news
g++ -std=c++11 -Wall -Wextra -pedantic -I.. test_annotations.cpp ../NewsBasic.cpp ../NewsAnnotations.cpp ../SharpBasic1500.cpp ../SharpCassette1500.cpp -o /tmp/test_sharp_annotations
/tmp/test_sharp_annotations
```

Entrambe le suite sono state eseguite con esito positivo (vedi `test/risultati.txt`). Testano la logica C++ portabile e la conversione in immagine BASIC/trama cassette, non l'esecuzione BASIC sullo Sharp. Non sono stati eseguiti compilazione Arduino-ESP32, chiamate OpenAI reali, test LittleFS su ESP32 o stampa fisica, non essendo disponibili qui scheda, toolchain Arduino e plotter.

Riferimenti: [Sharp PC-1500A Instruction Manual, §§ C.4 e C.6](https://manualzz.com/doc/60417614/sharp-pc-1500a-instruction-manual); [OpenAI – Structured model outputs](https://developers.openai.com/api/docs/guides/structured-outputs).

---

## Documentazione ereditata da News7 (per la parte non modificata; le novità News10 prevalgono)

# Sharp PC-1500A — telescrivente RSS con ESP32

Firmware sperimentale v1.7, per ESP32-WROOM-32 e CE-150. All'avvio sincronizza l'ora italiana via NTP, rileva le notizie gia' presenti nel feed del Fatto Quotidiano senza stamparle, e invia l'intestazione di avvio (piu' eventuali avvisi di guasto). Dopo 5 minuti recupera fino a 20 notizie nuove e le stampa in ordine cronologico, attraverso un programma BASIC con `CHAIN "NEWS"` finale. Se il gruppo eccede la memoria configurata, lo suddivide in piu' invii distanziati di 5 minuti. Nessun REMOTE, server web o portale di configurazione.

## Derivazione dei due progetti

* `ESP32_FabGL_RSS_NoConfigPortal`: stesso URL RSS e impostazioni HTTP di base. Il portale Wi-Fi è stato rimosso nella v1.2; connessione diretta in modalità station. FabGL e Bounce2 non sono necessari. Parser RSS nuovo, indipendente dal display.
* `261122-pc1500_ciao`: `SharpBasic1500.h/.cpp` e `SharpCassette1500.h/.cpp` copiati byte per byte, compresi timing RMT (circa 1270/2540 Hz), protocollo, checksum e attribuzioni. Schema audio originale incluso.
* `NewsBasic.h/.cpp` contiene parsing, normalizzazione, identificazione notizie e generazione del listato BASIC. `Config.h` contiene le opzioni e lo sketch gestisce il ciclo operativo.

## 1. Compilazione

Arduino IDE: scheda **ESP32 Dev Module**, pacchetto **esp32 by Espressif Systems 3.1 o successivo della serie 3.x**, come nel progetto audio originale; non usare il core 2.0.4 dell'esempio FabGL. Nessuna libreria aggiuntiva. Aprire `ESP32_Sharp1500_News.ino` nella cartella omonima con tutti i file `.cpp` e `.h` adiacenti. Monitor seriale a 115200 baud. La compilazione Arduino e la prova sul dispositivo reale restano da eseguire.

## 2. Collegamenti

Lasciare esattamente il circuito audio già funzionante: GPIO25 -> R1 1 kΩ -> trimmer 10 kΩ verso GND -> cursore -> condensatore non polarizzato 1 µF -> punta jack EAR; massa audio comune. Vedere `schema_collegamenti.png`.

Non occorre alcun collegamento aggiuntivo. GPIO27 e GPIO33 rimangono liberi. Il LED blu integrato è configurato sul GPIO2, attivo HIGH; modificare `LED_PIN` e `LED_ACTIVE_HIGH` se la scheda è diversa.

## 3. Configurazione Wi-Fi

Prima di compilare, modificare `Config.h`:

```cpp
static constexpr char WIFI_SSID[] = "INSERISCI_SSID";
static constexpr char WIFI_PASSWORD[] = "INSERISCI_PASSWORD";
```

Usare una rete a 2,4 GHz. All'accensione l'ESP32 si collega direttamente alla rete impostata, senza access point o server web. Il LED blu si accende quando ottiene un indirizzo IP e si spegne se perde la connessione. In caso di connessione fallita, riprova ogni 30 secondi oltre alla riconnessione automatica Wi-Fi. Le credenziali sono incluse nel firmware compilato; non condividere il sorgente configurato o il binario con altri. La deduplica della v1.4 e' in RAM per la sessione corrente; eventuali vecchie preferenze NVS non vengono lette o cancellate.

Il feed primario è `https://www.ilfattoquotidiano.it/feed/`; News9 aggiunge il NYT World come fonte secondaria configurabile. Il collegamento HTTPS al feed usa `setInsecure()` come l'esempio originale: non verifica il certificato del server; per impiego più sicuro sostituire con una CA verificata.

## 4. Prova di CHAIN e prima stampa

**Salvare prima i programmi presenti nello Sharp. CHAIN sovrascrive il BASIC in memoria.** Collegare la stampante alla sua alimentazione, caricare carta e penne. Selezionare PRO e digitare `NEW` (solo dopo avere salvato). Inserire:

```basic
10 CHAIN "NEWS"
```

Passare a RUN, digitare `RUN` e ENTER sullo Sharp **prima di accendere l'ESP32**: dopo la sincronizzazione NTP oppure dopo circa 30 secondi se non disponibile, l'ESP trasmette l'intestazione di avvio (e gli eventuali avvisi). Lo Sharp deve essere già in attesa di `CHAIN`.

Per il collaudo senza Internet, impostare temporaneamente `WIFI_SSID` a `""`, compilare e avviare l'ESP; inviare `T` dal monitor seriale quando lo Sharp è già in attesa. Il seriale mostra il listato generato. Osservare la stampa e il ritorno in `CHAIN`. Dopo 5 minuti dalla fine della trasmissione audio, inviare `T` una seconda volta senza toccare la tastiera Sharp. I comandi `T` e `F` sono ignorati durante l'intervallo di attesa. Per passare alle notizie ripristinare SSID e password, ricompilare, predisporre lo Sharp in CHAIN e avviare l'ESP.

Il comando `CHAIN "NEWS"` carica ed esegue direttamente il programma successivo. Non usare CLOAD, salvo caricamento manuale di prova: CLOAD richiede RUN. Il nome cassette è sempre NEWS. Il codice non scrive BASIC sulla flash del PC-1500A: lo carica nella memoria programma.

## 5. Ciclo e protezioni

* All'avvio si attende fino a `STARTUP_WAIT_MS` (30 s) la connessione e una data NTP valida, prima del controllo HTTP (che puo' aggiungere tempo). L'ora italiana usa `TIME_ZONE`. Se l'orologio non e' sincronizzato, si stampa `DATA/ORA NON DISP.` senza inventare la data. Dopo la sincronizzazione l'orologio continua a funzionare anche offline.
* Si fotografa il feed iniziale (massimo 20 item), senza stampare notizie preesistenti. Se RSS fallisce all'avvio, si usa la data/ora di avvio come soglia per escludere notizie datate anteriori. Gli item senza data valida sono identificati tramite GUID/link; se non erano nella fotografia iniziale, possono essere trattati come nuovi.
* Si stampa il messaggio di avvio, oltre a un eventuale avviso di guasto, ad esempio (30 novembre 2026 e' lunedi'):

```
--- NEWS ---
LUN 30/11/2026
20:33:32
```

* Cinque minuti dopo la fine dell'audio dell'intestazione si interroga il feed. Il parser seleziona i `MAX_NEWS` item piu' recenti per pubDate (massimo 20; non puo' recuperare item assenti dal feed). Si scartano gli ID gia' visti e gli item con data anteriore all'avvio. Gli ID della sessione (ultimi 512) sono tenuti in RAM: un riavvio ricrea la fotografia di partenza, non recupera le notizie uscite a dispositivo spento.
* Le nuove notizie vengono ordinate dalla piu' vecchia alla piu' recente e inserite in un unico programma BASIC, fin dove il limite `MAX_IMG` consente. `CHAIN "NEWS"` compare solo alla fine. Se il gruppo supera il limite, si conservano le rimanenti in RAM e si invia il gruppo successivo dopo altri 5 minuti. Il monitor di rete verifica comunque lo stato ogni cinque minuti, anche durante lo svuotamento della coda; nuove notizie RSS sono accodate quando i gruppi precedenti sono esauriti. Se non ci sono notizie ne' variazioni di stato, si riprova dopo 5 minuti senza trasmettere nulla.
* Non si anticipa l'intervallo dopo un invio neppure a seguito di una riconnessione Wi-Fi o dei comandi `T`/`F`. `F` puo' anticipare solo un controllo successivo senza audio in corso o periodo di attesa.
* La ricezione e la stampa sono presunte, non confermate. Se lo Sharp e' occupato, in errore o spento durante l'audio, il programma puo' andare perso. I 5 minuti non garantiscono che un gruppo molto lungo abbia finito di stampare; aumentare `CHECK_MS` se necessario. `MAX_IMG=4096` e' un limite prudente, non una misura della memoria libera effettiva del PC-1500A.
* `R` ripristina un errore software recuperabile preservando la coda; per errore RMT occorre riavviare. Riavviare solo quando lo Sharp e' nuovamente in CHAIN; i gruppi non ancora inviati in RAM vengono persi.

## 6. Formato stampa e personalizzazione

Per ogni notizia: `TEXT`, `COLOR` a rotazione, `CSIZE 1` per le due righe di intestazione e data, poi una riga vuota in CSIZE 1 se il titolo e' normale (evita sovrapposizione) e `PRINT_CSIZE` per il titolo e l'eventuale descrizione. Nessun separatore prima del titolo; separatore dopo ogni notizia in `CSIZE 2` e un solo `LF 1` dopo il separatore finale del blocco. Giorno e mese in italiano, virgola dopo il giorno rimossa. L'ora RSS resta quella originale (UTC quando il feed riporta +0000/GMT/UTC, non ora italiana); gli indicatori UTC equivalenti sono omessi, gli offset diversi da zero restano visibili. L'ordinamento e la deduplica non cambiano. L'intestazione di avvio NEWS resta invariata.

Esempio (notizia fittizia):

```
IL FATTO QUOTIDIANO
VEN 27 NOV 2026 14:01:50

TITOLO DELLA
NOTIZIA
------------------
```

Prime due righe in 36 colonne, successive in 18 colonne per default.

Opzioni in `Config.h`:

```cpp
static constexpr bool CYCLE_COLORS = true;
static constexpr unsigned PRINT_COLOR = 0;
static constexpr bool PRINT_DESCRIPTION = false;
static constexpr unsigned MAX_DESCRIPTION = 700;
static constexpr unsigned PRINT_CSIZE = 2;
```

* `CYCLE_COLORS`: true ruota le quattro penne 0, 1, 2, 3, 0... (partendo da `PRINT_COLOR`); false usa sempre `PRINT_COLOR`. Tutte le righe della stessa notizia usano la stessa penna. Il ciclo avanza per ogni notizia contenuta in un invio audio riuscito, anche per il test T, non a ogni controllo RSS. Gli avvisi di rete consumano un colore come una notizia. L'intestazione non consuma un colore salvo in presenza di avvisi iniziali, cosi' l'avviso usa un colore diverso. Con rotazione disattivata gli avvisi usano la penna successiva a PRINT_COLOR. Dopo un riavvio riparte dal colore configurato. La corrispondenza tra numero e colore fisico dipende dalle penne montate.
* `PRINT_DESCRIPTION`: true aggiunge la descrizione RSS; false stampa solo il titolo come contenuto della notizia. `MAX_DESCRIPTION` limita la descrizione (massimo 1200; 0 la esclude).
* `PRINT_CSIZE`: titolo e descrizione (e intestazione di avvio): 2 = normale, 18 colonne; 1 = piccolo, 36 colonne. Intestazione e data delle singole notizie sempre piccole.

Le lettere accentate diventano, per esempio, E', A', PIU'; virgolette doppie diventano apostrofi, HTML rimosso, testo maiuscolo. Non si apre la pagina articolo né si aggirano abbonamenti. La descrizione non coincide necessariamente con tutto il testo dell'articolo. Titolo limitato a 600 caratteri in News10. Il feed è analizzato in streaming, con limiti di 48 KB per item e 2 MB per risposta: item troppo grandi vengono saltati. Se non si ottiene un item valido si controlla la connettivita' Internet per classificare il guasto.

`MAX_NEWS` imposta il massimo numero di notizie nuove per controllo (1-20). `TIME_ZONE` e `NTP_SERVER` impostano il fuso e la sincronizzazione oraria. `CHECK_MS` imposta i 5 minuti. `RSS_URL` è l'indirizzo del feed. `LED_PIN` e `LED_ACTIVE_HIGH` configurano il LED blu. `WIFI_RETRY_MS` imposta l’intervallo dei tentativi di riconnessione.

Monitor seriale: `T` test (anche senza Internet, con SSID vuoto); `F` controllo anticipato fuori dal periodo di attesa; `?` stato; `R` recupero da errore non RMT. Nessun comando web di stampa è necessario.

## 6a. Avvisi Internet e feed (v1.6)

Il controllo avviene all'avvio e poi ogni `CHECK_MS` (5 minuti, sempre almeno 5 minuti dalla fine dell'audio), anche con Wi-Fi scollegato. La riconnessione Wi-Fi continua a essere tentata ogni 30 secondi. Un feed RSS valido dimostra che Internet funziona; solo se il feed fallisce, l'ESP tenta una sonda HTTP (atteso 204) e due sonde HTTPS indipendenti (`INTERNET_PROBE_1` e `INTERNET_PROBE_2`, qualsiasi risposta HTTP valida). Una risposta HTTPS del server RSS, anche di errore, dimostra raggiungibilità del servizio. Se nessuna verifica riesce, si considera Internet non disponibile per l'ESP. È una diagnosi pratica, non una prova assoluta di assenza di Internet: DNS, firewall o blocchi delle sonde possono alterarla. Le sonde non sono altri feed RSS. Anche per le sonde HTTPS si mantiene `setInsecure()`.

Gli stati iniziali positivi non generano avvisi. Ogni cambio da disponibile a non disponibile e viceversa genera un avviso una sola volta; durante un guasto Internet non si cambia lo stato noto del feed. Esempio: Internet cade, torna ma il feed non risponde, poi il feed torna: quattro avvisi distinti, senza ripetizioni durante il guasto. Se Internet torna e il feed e' funzionante, si stampa solo il ripristino Internet (salvo se il feed era gia' noto come guasto).

Ogni avviso stampa data/ora italiana della rilevazione in CSIZE 1 e, dopo una riga vuota piccola, un testo in `PRINT_CSIZE` (massimo 18 caratteri per riga nella dimensione normale):

```
VEN 27/11/2026 19:25:00

INTERNET ASSENTE
```

Altri messaggi: `INTERNET ATTIVA`, `IL FATTO NON RAGG.`, `IL FATTO RAGG.`. Gli avvisi usano il ciclo dei colori, non hanno intestazione del giornale e terminano con il separatore grande come le notizie. Si possono inviare insieme alle notizie nello stesso BASIC, con priorita' agli avvisi.

Se l'ESP si avvia offline e non conosce l'ora, il messaggio di avvio e l'avviso riportano `DATA/ORA NON DISP.`; al ripristino si tenta nuovamente NTP. Se al primo avvio mancavano sia RSS sia data, dopo il ripristino si ricostruisce la soglia d'avvio dall'ora e dal tempo trascorso; se manca ancora l'ora, si usa il primo feed valido come fotografia iniziale, senza ristamparne lo storico.

LCD: `NEWS DEL FATTO QUOTIDIANO` tramite `CLS`, `WAIT 128`, `PRINT`, `WAIT 0` all'avvio e prima di `CHAIN` in ogni programma. La dicitura letterale richiesta ha 27 caratteri, oltre i 26 del display; il nome cassette resta `NEWS` (limite 16 caratteri) per compatibilita'. Il testo viene mostrato per circa due secondi, senza intervento dell'utente; la ROM potrebbe sovrascriverlo durante CHAIN. Verificare sullo Sharp reale.

## 7. Verifiche svolte e ancora necessarie

`test/test_news.cpp` è una prova C++ per computer, non parte dello sketch. Eseguire su Linux/macOS, dalla cartella `test`:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic -I.. test_news.cpp ../NewsBasic.cpp ../NewsAnnotations.cpp ../SharpBasic1500.cpp ../SharpCassette1500.cpp -o /tmp/test_sharp_news
/tmp/test_sharp_news
```

Verifica parsing di XML con item non ordinati, suddivisione in blocchi da 1/7/19/1024 byte, confronto di date con offset orari, caratteri accentati ed entità, limiti 18/36 colonne, rotazione colori e colore fisso, titolo o descrizione opzionale, ID stabile, programma con CHAIN, conversione IMG, trama cassette, dimensioni massime e salto di item troppo grande. Risultato in `test/risultati.txt` (rieseguito per la v1.6). Test v1.5: dimensioni miste, assenza del separatore iniziale, giorni e mesi italiani, rimozione dei soli indicatori UTC e conservazione degli offset non nulli. Aggiunti test di top 20, deduplica, ordine cronologico, date uguali con ID diversi, intestazione NTP (data simulata) e suddivisione di 20 notizie lunghe in gruppi IMG entro 4096 byte con trama cassette valida. `test/esempio_avvio.bas` contiene il listato di esempio della stampa iniziale. `test/esempio_news.bas` e `.img` sono prodotti dal test (notizia fittizia). Il codice audio e il tokenizer sono quelli dei progetti forniti; non è stata eseguita una compilazione per ESP32 né una prova di stampa. Il feed e le sonde non sono stati collaudati dal firmware ESP32 reale. Verificare prima con il test locale, poi con il feed.

Fonte per BASIC: Sharp PC-1500A Instruction Manual, pag. 113 (CHAIN), pag. 120 (CSIZE), pag. 121-123 (COLOR, LF, LPRINT): https://www.manualslib.com/manual/1217901/Sharp-Pc-1500a.html?page=115 . Attribuzione codec Pocket Tools in ATTRIBUZIONE.md.

Test v1.6 aggiuntivi: transizioni Internet/RSS, avvio offline, guasti sovrapposti, assenza duplicati, recupero, colori, limiti 18 colonne, riga vuota, messaggio LCD e conversione IMG/trama cassette degli avvisi. `test/esempio_avvisi.bas` e' un listato dimostrativo.

## v1.7 – Diagnostica connessione e NTP

- Ripristinato `WiFi.setSleep(false)` dal progetto FabGL originale (opzione `WIFI_DISABLE_SLEEP`).
- NTP indipendente dall'esito RSS e delle sonde, con tre server e nuovo tentativo ogni 60 secondi se l'ora è ancora sconosciuta.
- Una risposta HTTPS valida, anche 403 o 503, è prova di raggiungibilità del servizio, non di RSS valido. La sonda HTTP in chiaro richiede 204. Come prima, HTTPS non verifica il certificato.
- Monitor seriale a 115200 baud: IP, gateway, DNS1/2, RSSI, heap, esiti DNS in caso di guasto, codici HTTP ed errori testuali, numero di byte e item RSS, esito NTP, riepilogo. `?` mostra lo stato e i parametri Wi-Fi. Il controllo RSS resta ogni 5 minuti e `F` non anticipa l'attesa dopo l'audio.
- I valori dei flag del riepilogo Esito sono 0 (no) e 1 (sì); nello stato `?`, Internet e RSS valgono 0 (sconosciuto), 1 (disponibile), 2 (non disponibile).
- Se il LED è acceso ma non ci sono ora/notizie, confrontare con hotspot del telefono e inviare il log dall'accensione fino al primo controllo successivo. Non inviare password Wi-Fi.
- Librerie BASIC/cassette, parser RSS e formattazione invariati. Test C++ su host rieseguiti; compilazione Arduino, richieste di rete dal dispositivo e stampa reale non verificate.
