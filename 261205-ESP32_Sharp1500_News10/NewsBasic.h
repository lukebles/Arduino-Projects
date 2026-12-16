#pragma once
#include <string>
#include <vector>
#include <ctime>
#include <stdint.h>
#include <stddef.h>
#include "NewsAnnotations.h"
namespace NewsBasic {
// Limite per ciascun titolo normalizzato (italiano o inglese).
static constexpr size_t MAX_PRINT_TITLE = 600;
struct News {
  std::string title, description, date, id;
  std::string originalTitle; // UTF-8, per la IA
  bool english = false; // fonte secondaria: titolo originale in inglese
  std::string italianTitle; // traduzione normalizzata per CE-150; vuota se non disponibile
  Annotation annotation;
  bool annotated = false;
  int64_t epoch = 0;
  bool status = false; // avviso di rete, non item RSS
};
std::string plain(const std::string& raw);
// Valida la traduzione, poi applica le annotazioni solo sul testo italiano.
bool applyTranslation(News& n, const std::string& translation, const Annotation& incoming, PersonCache& cache);
std::string originalText(const std::string& raw);
void setUnderline(bool enabled, int offset);
void setLineCompactSteps(unsigned steps);
std::string weatherProgram(const std::string& date,const std::vector<std::string>& rows,unsigned color);
int64_t pubEpoch(const std::string& raw);
News parseItem(const std::string& item);
std::string identity(const News& n);
std::string program(const News& n, size_t maxDescription = 0, unsigned color = 0, unsigned csize = 2);
std::string batchProgram(const std::vector<News>& news, size_t count, size_t maxDescription, unsigned color, unsigned csize, bool cycle);
std::string localDate(const std::tm* local);
std::string startupProgram(const std::tm& local, unsigned color, unsigned csize);
std::string startupProgram(const std::tm* local, unsigned color, unsigned csize, const std::vector<News>& alerts, bool cycle);
// I vettori RSS sono ordinati dal piu' recente; le fonti sono indipendenti all'avvio.
std::vector<News> selectStartupNews(const std::vector<News>& primary,const std::vector<News>& secondary,bool printPrimary,bool printSecondary);
std::string startupBatchProgram(const std::tm* local,unsigned color,unsigned csize,
    const std::vector<News>& alerts,bool cycle,const std::vector<News>& news,size_t count,
    size_t maxDescription,const std::string& weatherDate,const std::vector<std::string>& weatherRows);
// ID della sessione: nessuna ristampa del feed gia' presente all'avvio.
class Tracker {
 public:
  void baseline(const std::vector<News>& news, int64_t startupEpoch);
  std::vector<News> collect(const std::vector<News>& news);
 private:
  std::vector<std::string> seen;
  int64_t floor = 0;
  void remember(const News& n);
};
// Una fonte secondaria e' ammessa solo dopo un controllo primario riuscito,
// con la coda priva di notizie (gli avvisi di rete non contano).
bool secondaryAllowed(bool primaryOK, const std::vector<News>& queued);
bool takeSecondary(std::vector<News>& waiting, std::vector<News>& queued);
unsigned nextColor(unsigned color, bool cycle);
class Feed {
 public:
  void push(const char* data, size_t len);
  explicit Feed(size_t limit = 20, bool keepDescription = true) : limit(limit), keepDescription(keepDescription) {}
  News latest;
  std::vector<News> newest; // dal piu' recente al meno recente

  size_t items = 0;
 private:
  size_t limit;
  bool keepDescription;
  enum class Field { None, Title, Description, Date, Guid, Link };
  Field active = Field::None;
  std::string tail, raw, link;
  News pending;
  bool inside = false, opening = false, cdata = false, truncated = false;
  char quote = 0;
  void finishField();
  void finishItem();
};
}
