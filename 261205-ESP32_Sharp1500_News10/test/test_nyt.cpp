#include "NewsBasic.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace NewsBasic;
static void check(const std::string& b){
  auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok()&&m.lunghezza<=4096);
  std::vector<uint8_t> img(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),img.data(),img.size()).ok());
  size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(img.size())+7)/8);
  assert(SharpCassette1500::creaTrama(img.data(),img.size(),"NEWS",frame.data(),frame.size(),bits));
  assert(bits==SharpCassette1500::contaBit(img.size()));
  assert(b.find("CHAIN")==b.rfind("CHAIN"));
}
int main(){
  // Fixture sintetica: struttura RSS 2.0 con namespace e GUID stile NYT.
  const std::string xml=R"XML(<?xml version="1.0"?><rss version="2.0" xmlns:media="http://search.yahoo.com/mrss/"><channel><title>World</title><item><title>Jane Doe Visits Rome &amp; Meets Officials</title><link>https://example.invalid/story</link><guid isPermaLink="true">https://example.invalid/story</guid><pubDate>Sat, 05 Dec 2026 12:00:00 +0000</pubDate><description>English description.</description><media:content url="https://example.invalid/image"/></item></channel></rss>)XML";
  Feed feed;for(size_t i=0;i<xml.size();i+=7)feed.push(xml.data()+i,std::min(size_t(7),xml.size()-i));
  assert(feed.newest.size()==1);auto n=feed.newest.front();n.english=true;
  assert(n.originalTitle=="Jane Doe Visits Rome & Meets Officials"&&n.id=="https://example.invalid/story"&&n.epoch>0);
  // I tracker non condividono GUID: la baseline e i duplicati sono indipendenti.
  Tracker fatto,nyt;fatto.baseline({n},0);nyt.baseline({},0);
  assert(fatto.collect({n}).empty());assert(nyt.collect({n}).size()==1);assert(nyt.collect({n}).empty());
  // Una notizia NYT soltanto per ciclo, nessun NYT quando il Fatto ha arretrati
  // o non ha risposto. Le notizie secondarie rimanenti non vengono cancellate.
  News primary;primary.id="FATTO";News alert;alert.status=true;
  std::vector<News> waiting{n,n,n},queue{primary};
  assert(!secondaryAllowed(true,queue)&&!takeSecondary(waiting,queue)&&waiting.size()==3);
  queue.clear();assert(!secondaryAllowed(false,queue));
  queue.push_back(alert);assert(secondaryAllowed(true,queue));
  assert(takeSecondary(waiting,queue)&&waiting.size()==2&&queue.back().english);
  assert(!takeSecondary(waiting,queue)&&waiting.size()==2);
  queue.clear();assert(takeSecondary(waiting,queue)&&waiting.size()==1);
  PersonCache cache;cache.remember({"Jane Doe","Jane Doe","Persona fittizia per il test"});
  n.annotation.people=cache.lookup(n.title);assert(n.annotation.people.size()==1);
  // Senza risposta IA: originale piccolo, note note, nessuna sottolineatura.
  auto offline=program(n,700,0,2);check(offline);
  assert(offline.find("THE NEW YORK TIMES - WORLD")!=std::string::npos);
  assert(offline.find("GRAPH\n")==std::string::npos);
  assert(offline.find("JANE DOE: PERSONA FITTIZIA")!=std::string::npos);
  assert(offline.find("ENGLISH DESCRIPTION")==std::string::npos);
  assert(offline.find("CSIZE 2")>offline.find("LPRINT \"JANE DOE VISITS ROME & MEETS"));
  assert(!applyTranslation(n,"",{},cache));assert(n.italianTitle.empty());
  assert(!applyTranslation(n,std::string(1201,'a'),{},cache));assert(n.italianTitle.empty());
  Annotation answer;answer.keywords={"visita","Roma","funzionari","Visits","inesistente"};
  answer.people={{"Jane Doe","Jane Doe","Persona fittizia per il test"},{"Officials","Officials","Non e' un nome presente"}};
  assert(applyTranslation(n,"Jane Doe visita Roma e incontra funzionari",answer,cache));
  assert(n.italianTitle=="JANE DOE VISITA ROMA E INCONTRA FUNZIONARI");
  assert(n.annotation.keywords.size()==3&&n.annotation.people.size()==1&&cache.entries().size()==1);
  for(unsigned cs:{1u,2u}){
    auto b=program(n,700,0,cs);check(b);
    auto en=b.find("LPRINT \"JANE DOE VISITS ROME & MEETS");auto graph=b.find("GRAPH\n");
    assert(en!=std::string::npos&&graph>en);
    assert(b.find("LPRINT \"OFFICIALS\"")<graph);
    assert(b.find("JANE DOE: PERSONA FITTIZIA")>graph);
    assert(b.find("NEWS RSS - NYT")!=std::string::npos);
    if(cs==2)assert(b.find("CSIZE 2")>en&&b.find("CSIZE 2")<graph);
    std::ofstream("esempio_nyt_csize"+std::to_string(cs)+".bas")<<b;
  }
  // Le note apprese da una testata sono accessibili nell'altra.
  auto it=parseItem("<item><title>Jane Doe arriva in Italia</title></item>");
  assert(cache.lookup(it.title).size()==1);
  auto unknown=parseItem("<item><title>Unknown person makes a statement</title></item>");unknown.english=true;
  unknown.annotation.people=cache.lookup(unknown.title);assert(unknown.annotation.people.empty());
  assert(program(unknown).find("GRAPH\n")==std::string::npos);
  std::ofstream("esempio_nyt_offline.bas")<<offline;
  // Un lungo titolo bilingue senza annotazioni rientra sempre nel limite.
  News longNews;longNews.english=true;longNews.title=std::string(300,'A');longNews.italianTitle=std::string(300,'B');check(program(longNews));
  std::cout<<"NYT: parsing RSS sintetico, tracker indipendenti, priorita e una sola notizia NYT per ciclo, traduzione validata, sottolineature solo IT, cache condivisa, fallback EN, CSIZE 1/2, IMG e trama OK.\n";
}
