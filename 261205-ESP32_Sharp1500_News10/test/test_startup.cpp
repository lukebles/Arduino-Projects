#include "NewsBasic.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace NewsBasic;
static size_t checkImage(const std::string& b){
  auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok()&&m.lunghezza<=4096);
  std::vector<uint8_t> img(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),img.data(),img.size()).ok());
  size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(img.size())+7)/8);
  assert(SharpCassette1500::creaTrama(img.data(),img.size(),"NEWS",frame.data(),frame.size(),bits));
  assert(b.find("CHAIN")==b.rfind("CHAIN"));return m.lunghezza;
}
int main(){
  auto f=parseItem("<item><title>NUOVO TITOLO ITALIANO</title><guid>f2</guid><pubDate>Sat, 05 Dec 2026 16:00:00 GMT</pubDate></item>");
  auto older=f;older.id="f1";older.epoch-=60;older.title="VECCHIA NOTIZIA";
  auto y=parseItem("<item><title>Sample international headline</title><guid>y2</guid><pubDate>Sat, 05 Dec 2026 15:00:00 GMT</pubDate></item>");
  auto yold=y;yold.id="y1";yold.epoch-=60;yold.title="OLD HEADLINE";
  const std::vector<News> primary{f,older},secondary{y,yold};
  for(bool a:{false,true})for(bool b:{false,true}){
    auto selected=selectStartupNews(primary,secondary,a,b);
    assert(selected.size()==size_t(a)+size_t(b));
    if(a)assert(selected.front().id=="f2"&&!selected.front().english);
    if(b)assert(selected.back().id=="y2"&&selected.back().english);
  }
  assert(selectStartupNews({},secondary,true,true).front().english);
  assert(!selectStartupNews(primary,{},true,true).front().english);
  assert(selectStartupNews({},{},true,true).empty());
  Tracker t1,t2;t1.baseline(primary,f.epoch+10);t2.baseline(secondary,f.epoch+10);
  assert(t1.collect(primary).empty()&&t2.collect(secondary).empty());
  auto fresh=f;fresh.id="f3";fresh.epoch+=20;assert(t1.collect({fresh,f,older}).size()==1);assert(t1.collect({fresh,f,older}).empty());
  auto n=selectStartupNews(primary,secondary,true,true);n[0].annotation.keywords={"TITOLO"};n[1].italianTitle="TITOLO INTERNAZIONALE";n[1].annotation.keywords={"TITOLO"};
  std::tm local{};local.tm_year=126;local.tm_mon=11;local.tm_mday=5;local.tm_wday=6;local.tm_hour=18;
  std::vector<std::string> rows{"TEMPERATURA 8.2 C","UMIDITA' 80 %"};
  const std::string date="05/12/2026 ORE 18:00";
  for(unsigned cs:{1u,2u})for(bool cycle:{false,true})for(bool meteo:{false,true}){
    auto b=startupBatchProgram(&local,0,cs,{},cycle,n,2,0,date,meteo?rows:std::vector<std::string>{});
    checkImage(b);
    auto h=b.find("--- NEWS ---"),a=b.find("IL FATTO QUOTIDIANO",h),z=b.find("THE NEW YORK TIMES - WORLD",a),en=b.find("SAMPLE INTERNATIONAL",z),it=b.find("TITOLO",en),w=b.find("METEO GAZZATA",it);
    assert(h<a&&a<z&&z<en&&en<it);assert((w!=std::string::npos)==meteo);if(meteo)assert(it<w);
    assert(b.find("VECCHIA NOTIZIA")==std::string::npos&&b.find("OLD HEADLINE")==std::string::npos);
    if(cs==2&&cycle&&meteo){std::ofstream("esempio_avvio_completo.bas")<<b;std::cout<<"Rassegna completa: "<<checkImage(b)<<" byte.\n";}
  }
  // Titoli lunghi: riprodurre la scelta del prefisso del firmware e verificare ogni blocco.
  n[0].title=std::string(600,'A');n[0].description=std::string(1200,'D');n[1].title=std::string(600,'B');n[1].italianTitle=std::string(600,'C');
  n[0].annotation={};n[1].annotation={};
  auto tooBig=startupBatchProgram(&local,0,2,{},true,n,2,1200,date,rows);
  auto m=SharpBasic1500::misuraImmagine(tooBig.c_str());assert(m.ok()&&m.lunghezza>4096);
  auto first=startupBatchProgram(&local,0,2,{},true,n,1,1200,"",{});checkImage(first);
  checkImage(program(n[1],1200,1,2));checkImage(weatherProgram(date,rows,2));
  auto offline=startupBatchProgram(nullptr,0,2,{},true,{},0,0,"",{});checkImage(offline);assert(offline.find("DATA/ORA NON DISP.")!=std::string::npos&&offline.find("METEO GAZZATA")==std::string::npos);
  assert(offline==startupProgram(nullptr,0,2,{},true));
  std::cout<<"Avvio: opzioni indipendenti, ultima per fonte, feed mancanti, ordine, deduplica, meteo opzionale, separazione per limite IMG e trama OK.\n";
}
