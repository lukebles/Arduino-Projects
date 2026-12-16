#pragma once
#include <string>
#include <vector>
#include <cstddef>
namespace NewsBasic {
struct Person { std::string name, fullName, description; };
struct Annotation { std::vector<std::string> keywords; std::vector<Person> people; };
// Posizioni sul testo normalizzato per la stampante, non sui byte UTF-8.
struct Span { size_t start, end; };
bool literalSpan(const std::string& title, const std::string& value, Span& result);
bool validPerson(const Person& p);
class PersonCache {
 public:
  explicit PersonCache(size_t capacity=100): capacity(capacity) {}
  bool remember(const Person& p);
  std::vector<Person> lookup(const std::string& title) const;
  const std::vector<Person>& entries() const { return data; }
 private:
  size_t capacity;
  std::vector<Person> data; // FIFO, dal piu' vecchio al piu' nuovo
};
void mergeAnnotation(const std::string& title, Annotation& dest, const Annotation& incoming, PersonCache& cache);
}
