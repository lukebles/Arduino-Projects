#pragma once
#include <string>
#include <vector>
#include <ctime>
namespace MeteoGazzata {
// Impostazioni meteo separate: non occorre sostituire Config.h.
static constexpr bool ENABLED = true;
static constexpr unsigned INTERVAL_MIN = 48;
static constexpr char STATION_URL[] = "https://www.reggioemiliameteo.it/stazione-meteo-gazzata.php";
static constexpr char TABLE_URL[] = "https://www.reggioemiliameteo.it/stazioni/tab-live/stazioni-meteo-tab-live-20.html";
static_assert(INTERVAL_MIN > 0 && INTERVAL_MIN <= 1440, "Intervallo meteo non valido");
// Timestamp della pagina principale (ora locale italiana, TZ gia' configurato).
bool parseTimestamp(const std::string& html, std::time_t now, std::time_t& measured, std::string& label, bool requireFresh=true);
// Ricerca dell'orario durante lo streaming: finestre sovrapposte, max 2048 byte.
class TimestampScanner {
 public:
  void reset(std::time_t now);
  void push(const char* data, size_t len);
  void finish();
  bool found() const { return valid; }
  bool fresh() const { return current; }
  std::time_t measured=0;
  std::string label;
 private:
  char window[2048];
  size_t used=0;
  std::time_t reference=0;
  bool valid=false, current=false;
  void scan();
};
// Tabella giornaliera della sola stazione di Gazzata. Valori mancanti omessi.
std::vector<std::string> parseRows(const std::string& html);
}
