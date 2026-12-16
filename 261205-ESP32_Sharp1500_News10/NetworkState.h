#pragma once
#include <vector>
namespace NetworkState {
enum class Status { Unknown, Up, Down };
enum class Event { InternetDown, InternetUp, FeedDown, FeedUp };
// Feed non verificabile senza Internet: conserva il suo ultimo stato noto.
struct Monitor {
  Status internet=Status::Unknown, feed=Status::Unknown;
  std::vector<Event> update(bool internetOK, bool feedOK) {
    std::vector<Event> events;
    if(internetOK) {
      if(internet==Status::Down)events.push_back(Event::InternetUp);
      internet=Status::Up;
      if(feedOK) {
        if(feed==Status::Down)events.push_back(Event::FeedUp);
        feed=Status::Up;
      } else {
        if(feed!=Status::Down)events.push_back(Event::FeedDown);
        feed=Status::Down;
      }
    } else {
      if(internet!=Status::Down)events.push_back(Event::InternetDown);
      internet=Status::Down;
    }
    return events;
  }
};
inline const char* message(Event e) {
  switch(e) {
    case Event::InternetDown: return "INTERNET ASSENTE";
    case Event::InternetUp: return "INTERNET ATTIVA";
    case Event::FeedDown: return "IL FATTO NON RAGG.";
    case Event::FeedUp: return "IL FATTO RAGG.";
  }
  return "";
}
}
