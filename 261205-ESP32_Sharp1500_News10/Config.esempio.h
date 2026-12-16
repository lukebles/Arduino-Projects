#pragma once
// ESP32-WROOM-32 classico. Modifica qui solo le impostazioni del progetto.
static constexpr int AUDIO_PIN = 25;       // circuito audio gia' collaudato
// Inserire le credenziali della propria rete Wi-Fi (2,4 GHz).
static constexpr char WIFI_SSID[] = "";
static constexpr char WIFI_PASSWORD[] = "";
static constexpr int LED_PIN = 2;           // LED blu integrato (tipico ESP32 Dev Module)
static constexpr bool LED_ACTIVE_HIGH = true; // false se LED attivo a livello LOW
static constexpr unsigned long WIFI_RETRY_MS = 30UL * 1000UL;
static constexpr unsigned long CHECK_MS = 5UL * 60UL * 1000UL;
// Stampa: titolo soltanto (false) oppure titolo + descrizione RSS (true).
static constexpr bool PRINT_DESCRIPTION = false;
static constexpr unsigned MAX_DESCRIPTION = 700; // massimo 1200 caratteri
// Colore: true = ruota le penne 0,1,2,3; false = penna fissa.
static constexpr bool CYCLE_COLORS = true;
static constexpr unsigned PRINT_COLOR = 0; // penna fissa o prima penna del ciclo
// Titolo e descrizione: 2 = normale (18 colonne); 1 = piccolo (36 colonne).
// Intestazione e data di ogni notizia sempre in CSIZE 1.
static constexpr unsigned PRINT_CSIZE = 2;
static_assert(PRINT_COLOR <= 3, "PRINT_COLOR deve essere tra 0 e 3");
static_assert(PRINT_CSIZE == 1 || PRINT_CSIZE == 2, "PRINT_CSIZE deve essere 1 o 2");
// Numero massimo di notizie nuove recuperate per controllo (ultime per data RSS).
static constexpr unsigned MAX_NEWS = 20;
static_assert(MAX_NEWS >= 1 && MAX_NEWS <= 20, "MAX_NEWS deve essere tra 1 e 20");
// Ora italiana, con cambio automatico ora legale/solare.
static constexpr char TIME_ZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";
static constexpr char NTP_SERVER[] = "pool.ntp.org";
static constexpr char NTP_SERVER_2[] = "time.google.com";
static constexpr char NTP_SERVER_3[] = "time.cloudflare.com";
static constexpr unsigned long NTP_RETRY_MS = 60UL * 1000UL;
// Come nel progetto FabGL originale: disabilita il risparmio Wi-Fi.
static constexpr bool WIFI_DISABLE_SLEEP = true;
static constexpr unsigned MAX_IMG = 4096;   // limite prudente per il PC-1500A
static constexpr char RSS_URL[] = "https://www.ilfattoquotidiano.it/feed/";
// Fonte secondaria: una notizia per ciclo senza nuove notizie del Fatto.
static constexpr bool NYT_ENABLED = true;
static constexpr char NYT_RSS_URL[] = "https://rss.nytimes.com/services/xml/rss/nyt/World.xml";

// Rassegna iniziale: una sola notizia per fonte e una lettura meteo.
static constexpr bool STARTUP_FATTO = true;
static constexpr bool STARTUP_NYT = true;
static constexpr bool STARTUP_METEO = true;

// Tempo massimo per attendere Wi-Fi/NTP al primo avvio, anche offline.
static constexpr unsigned long STARTUP_WAIT_MS = 30UL * 1000UL;
// Solo diagnostica: due sonde HTTPS e una HTTP.
static constexpr char INTERNET_PROBE_1[] = "https://connectivitycheck.gstatic.com/generate_204";
static constexpr char INTERNET_PROBE_2[] = "https://cp.cloudflare.com/generate_204";

static constexpr char INTERNET_PROBE_HTTP[] = "http://connectivitycheck.gstatic.com/generate_204";

// Annotazioni OpenAI, impostare la chiave soltanto nel proprio Config.h locale.
static constexpr bool AI_ENABLED = true;
static constexpr char OPENAI_API_KEY[] = "INSERISCI_LA_TUA_CHIAVE_API";
static constexpr char OPENAI_MODEL[] = "gpt-6-luna"; // come nello script Python
static constexpr unsigned AI_TIMEOUT_MS = 30000;
static constexpr bool AI_WEB_SEARCH = false; // true: ricerca web a pagamento, se supportata dal modello
static constexpr bool AI_CACHE_FORMAT_ON_FAIL = false; // true SOLO per inizializzare LittleFS vuoto, puo' cancellare dati
static constexpr bool AI_UNDERLINE = true;
static constexpr int AI_UNDERLINE_OFFSET = -1; // unita' grafiche per CSIZE, tarare sul plotter
