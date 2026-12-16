#include "NewsBasic.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace NewsBasic;
static void checkImage(const std::string& b){
  auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok());assert(m.lunghezza<=4096);
  std::vector<uint8_t> img(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),img.data(),img.size()).ok());
  size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(img.size())+7)/8);
  assert(SharpCassette1500::creaTrama(img.data(),img.size(),"NEWS",frame.data(),frame.size(),bits));
  assert(bits==SharpCassette1500::contaBit(img.size()));
}
int main(){
  auto n=parseItem("<item><title>Mattarella: la libertà di stampa è fondamentale</title><guid>1</guid></item>");
  assert(n.originalTitle=="Mattarella: la libertà di stampa è fondamentale");
  assert(n.title=="MATTARELLA: LA LIBERTA' DI STAMPA E' FONDAMENTALE");
  PersonCache cache;
  Annotation answer;answer.keywords={"libertà","stampa","inesistente","la libertà","fondamentale","stampa"};
  answer.people={{"Mattarella","Sergio Mattarella","Presidente della Repubblica italiana"},{"Mario Rossi","Mario Rossi","Nome non presente"},{"stampa","Stampa","uno due tre quattro cinque sei sette otto nove dieci undici"}};
  mergeAnnotation(n.title,n.annotation,answer,cache);
  assert(n.annotation.keywords.size()==3&&n.annotation.people.size()==1&&cache.entries().size()==1);
  assert(cache.lookup("MATTARELLAX NON E' MATTARELLA2").empty());
  auto offline=parseItem("<item><title>Sergio Mattarella incontra i giornalisti</title></item>");
  offline.annotation.people=cache.lookup(offline.title);
  assert(offline.annotation.people.size()==1&&offline.annotation.keywords.empty());
  assert(offline.annotation.people[0].fullName=="Sergio Mattarella");
  // Un nuovo titolo senza nomi noti e senza risposta API non stampa note.
  auto unknown=parseItem("<item><title>Nuova notizia senza nomi</title></item>");
  unknown.annotation.people=cache.lookup(unknown.title);assert(unknown.annotation.people.empty());
  assert(program(unknown).find("GRAPH\n")==std::string::npos);
  for(unsigned cs:{1u,2u}){
    auto b=program(n,0,0,cs);checkImage(b);
    assert(b.find("GRAPH\n")!=std::string::npos&&b.find("SORGN\n")!=std::string::npos);
    assert(b.find("GLCURSOR (0,0)\n")!=std::string::npos);
    assert(b.find("LPRINT \"SERGIO MATTARELLA: PRESIDENTE DELLA\"\n")!=std::string::npos);
    assert(b.find("LPRINT \"REPUBBLICA ITALIANA\"\n")!=std::string::npos);
    auto b2=program(offline,0,1,cs);checkImage(b2);
    assert(b2.find("SERGIO MATTARELLA: PRESIDENTE DELLA")!=std::string::npos);
    std::ofstream out(std::string("esempio_ia_csize")+std::to_string(cs)+".bas");out<<b;
  }
  auto wrap=parseItem("<item><title>Incontro con Alessandro Testalunghissimo per la stampa</title></item>");
  Annotation a;a.people={{"Alessandro Testalunghissimo","Alessandro Testalunghissimo","Persona fittizia"}};mergeAnnotation(wrap.title,wrap.annotation,a,cache);
  auto b=program(wrap);checkImage(b);assert(b.find("LINE (0,-2)-(116,-2),0")!=std::string::npos);
  // FIFO: massimo 100, scarta la voce piu' vecchia, non duplica.
  PersonCache many;for(int i=0;i<101;++i){auto name="Persona "+std::to_string(i);assert(many.remember({name,name,"Descrizione"}));}
  assert(many.entries().size()==100);assert(many.lookup("PERSONA 0").empty());assert(many.lookup("PERSONA 100").size()==1);
  assert(!many.remember({"Persona 100","Persona 100","Descrizione"}));
  // Alias omonimo: non indovinare offline, ma il nome completo e' ancora utilizzabile.
  PersonCache ambiguous;ambiguous.remember({"Rossi","Mario Rossi","Medico"});ambiguous.remember({"Rossi","Luca Rossi","Ingegnere"});
  assert(ambiguous.lookup("ROSSI PARLA").empty());assert(ambiguous.lookup("MARIO ROSSI PARLA").size()==1);
  setUnderline(false,-1);assert(program(n).find("GRAPH\n")==std::string::npos);assert(program(n).find("SERGIO MATTARELLA")!=std::string::npos);setUnderline(true,-1);
  std::cout<<"Annotazioni: UTF-8, parole letterali, 10 parole, note CSIZE 1, sottolineatura su due larghezze e a capo, IMG/trama, cache FIFO 100, duplicati, omonimi e fallback offline OK.\n";
}
