#include "NewsBasic.h"
#include "NetworkState.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <sstream>
#include <fstream>
using namespace NewsBasic;
int main(){
  const std::string xml=R"RSS(<?xml version="1.0"?><rss><channel><title>Non stampare</title><item><title>Vecchia notizia</title><pubDate>Fri, 27 Nov 2026 09:00:00 +0100</pubDate><guid>OLD</guid></item><item><title><![CDATA[È una notizia “nuova”: perché?]]></title><pubDate>Fri, 27 Nov 2026 08:15:00 GMT</pubDate><description><![CDATA[<p>L’Italia &amp; l&#8217;Europa: 20 &euro;.</p><p>Una seconda frase &quot;citata&quot; con accenti: più, già, così.</p>]]></description><guid isPermaLink="false">ID-NEW</guid></item></channel></rss>)RSS";
  for(size_t size:{1u,7u,19u,1024u}){
    Feed f; for(size_t p=0;p<xml.size();p+=size)f.push(xml.data()+p,std::min(size,xml.size()-p));
    assert(f.items==2);assert(f.latest.id=="ID-NEW");
    assert(f.latest.title=="E' UNA NOTIZIA 'NUOVA': PERCHE'?");
    assert(f.latest.description.find("L'ITALIA & L'EUROPA: 20 EUR.")!=std::string::npos);
    assert(pubEpoch("Fri, 27 Nov 2026 09:15:00 +0100")==f.latest.epoch);
    assert(pubEpoch("Fri, 30 Feb 2026 09:15:00 +0100")==0);
    assert(identity(f.latest)==identity(parseItem("<item><title>Modificato</title><guid>ID-NEW</guid></item>")));
    auto bas=program(f.latest);assert(bas.find("CHAIN \"NEWS\"\n")!=std::string::npos);
    assert(bas.find("CSIZE 2")!=std::string::npos);
    assert(bas.find("LPRINT\n")!=std::string::npos);
    assert(bas.find("LPRINT\n")<bas.find("CSIZE 2"));
    assert(bas.find("L'ITALIA")==std::string::npos);
    if(size==7) {std::cout<<bas;std::ofstream("esempio_news.bas")<<bas;}
    assert(bas.find("LPRINT \"VEN 27 NOV 2026 08:15:00\"\n")!=std::string::npos);
    std::istringstream lines(bas);std::string line;size_t width=0;while(std::getline(lines,line)){
      if(line.find("CSIZE 1")!=std::string::npos)width=36;
      if(line.find("CSIZE 2")!=std::string::npos)width=18;
      auto p=line.find("LPRINT \"");if(p!=std::string::npos){assert(line.back()=='"');assert(line.size()-(p+8)-1<=width);assert(line.find('"',p+8)==line.size()-1);}
    }
    auto r=SharpBasic1500::misuraImmagine(bas.c_str());assert(r.ok());
    std::vector<uint8_t> img(r.lunghezza);r=SharpBasic1500::creaImmagine(bas.c_str(),img.data(),img.size());assert(r.ok());
    size_t bits=0;std::vector<uint8_t> buf((SharpCassette1500::contaBit(img.size())+7)/8);
    assert(SharpCassette1500::creaTrama(img.data(),img.size(),"NEWS",buf.data(),buf.size(),bits));assert(bits==SharpCassette1500::contaBit(img.size()));
    if(size==7){std::cout<<"IMG "<<img.size()<<" byte, trama "<<bits<<" bit, durata "<<SharpCassette1500::durataMicrosecondi(img.size())/1e6<<" s\n";std::ofstream o("esempio_news.img",std::ios::binary);o.write((char*)img.data(),img.size());}
  }
  News n; n.title=std::string(2000,'A');n.description=std::string(5000,'B');n.date="TEST";
  auto bas=program(n,1200); auto r=SharpBasic1500::misuraImmagine(bas.c_str());assert(r.ok()&&r.lunghezza<=4096);
  assert(program(n,0).find("BBBB")==std::string::npos);
  // Tutte le combinazioni delle tre opzioni, con conversione IMG e trama.
  for(unsigned cs:{1u,2u})for(unsigned color=0;color<4;++color)for(size_t desc:{0u,700u,1200u}) {
    News sample;sample.title="TITOLO LUNGO DELLA NOTIZIA DA STAMPARE";
    sample.description=std::string(5000,'B');sample.date="FRI, 27 NOV 2026 08:15:00 GMT";
    auto b=program(sample,desc,color,cs);
    assert(b.find("CSIZE "+std::to_string(cs)+"\n")!=std::string::npos);
    assert(b.find("COLOR "+std::to_string(color)+"\n")!=std::string::npos);
    assert((b.find("BBBB")!=std::string::npos)==(desc!=0));
    assert(b.find("LPRINT \""+std::string(18,'-')+"\"\n")!=std::string::npos);
    assert(b.find("LPRINT \"IL FATTO QUOTIDIANO\"\n")!=std::string::npos);
    assert(b.find("LPRINT \"VEN 27 NOV 2026 08:15:00\"\n")!=std::string::npos);
    auto separator=b.find("LPRINT \""+std::string(18,'-')+"\"\n");
    assert(separator==b.rfind("LPRINT \""+std::string(18,'-')+"\"\n"));
    assert(separator>b.find("LPRINT \"TITOLO"));
    std::istringstream ss(b);std::string l;size_t width=0;
    while(std::getline(ss,l)) {
      if(l.find("CSIZE 1")!=std::string::npos)width=36;
      if(l.find("CSIZE 2")!=std::string::npos)width=18;
      auto p=l.find("LPRINT \"");if(p!=std::string::npos)assert(l.size()-p-9<=width);
    }
    auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok()&&m.lunghezza<=4096);
    std::vector<uint8_t> im(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),im.data(),im.size()).ok());
    size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(im.size())+7)/8);
    assert(SharpCassette1500::creaTrama(im.data(),im.size(),"NEWS",frame.data(),frame.size(),bits));
    assert(bits==SharpCassette1500::contaBit(im.size()));
  }
  News dated;dated.title="TITOLO DI PROVA";
  for(const char* zone:{"+0000","GMT","UTC","+0100","-0500"}) {
    dated.date=std::string("FRI, 27 NOV 2026 14:01:50 ")+zone;
    auto b=program(dated);
    std::string expected="VEN 27 NOV 2026 14:01:50";
    if(std::string(zone)=="+0100"||std::string(zone)=="-0500")expected+=std::string(" ")+zone;
    assert(b.find("LPRINT \""+expected+"\"\n")!=std::string::npos);
  }
  dated.date="MON, 18 MAY 2026 12:00:00 +0000";
  assert(program(dated).find("LUN 18 MAG 2026 12:00:00")!=std::string::npos);
  auto two=batchProgram({dated,dated},2,0,0,2,true);
  assert(two.find("CSIZE 1")!=two.rfind("CSIZE 1"));
  assert(two.find("CSIZE 2")!=two.rfind("CSIZE 2"));
  std::cout<<"Intestazione piccola, titolo normale, date italiane e fusi non nulli verificati.\n";
  unsigned c=0;for(unsigned i=0;i<12;++i){assert(c==i%4);c=nextColor(c,true);}
  for(unsigned i=0;i<4;++i){assert(nextColor(i,false)==i);assert(nextColor(i,true)==(i+1)%4);}
  std::cout<<"24 combinazioni stampa verificate; rotazione 0-1-2-3-0 e colore fisso OK.\n";
  Feed big;std::string oversized="<item><description>"+std::string(97000,'X')+"</description></item>"+xml;big.push(oversized.data(),oversized.size());assert(big.latest.id=="ID-NEW");
  std::cout<<"Test superati. IMG massima di prova: "<<r.lunghezza<<" byte.\n";
  // Feed non ordinato, 25 item e duplicati; conserva solo i 20 piu' recenti.
  Feed many(20);std::string xmlMany;
  for(int j=24;j>=0;--j){char date[80];snprintf(date,sizeof date,"Fri, 27 Nov 2026 10:%02d:00 GMT",j);
    xmlMany+="<item><title>NOTIZIA "+std::to_string(j)+"</title><guid>ID-"+std::to_string(j)+"</guid><pubDate>"+date+"</pubDate></item>";}
  many.push(xmlMany.data(),xmlMany.size());many.push(xmlMany.data(),xmlMany.size());
  assert(many.newest.size()==20 && many.newest.front().id=="ID-24" && many.newest.back().id=="ID-5");
  Feed reverse(20);for(int j=0;j<25;++j){char date[80];snprintf(date,sizeof date,"Fri, 27 Nov 2026 10:%02d:00 GMT",j);std::string item="<item><title>TITOLO</title><guid>ID-"+std::to_string(j)+"</guid><pubDate>"+date+"</pubDate></item>";reverse.push(item.data(),item.size());}assert(reverse.newest.front().id=="ID-24"&&reverse.newest.back().id=="ID-5");
  Tracker t;t.baseline(many.newest,many.newest.front().epoch);assert(t.collect(many.newest).empty());
  auto newest=many.newest;for(int i=0;i<20;++i){newest[i].id="NEW-"+std::to_string(i);newest[i].epoch=many.newest.front().epoch+20-i;}
  auto queue=t.collect(newest);assert(queue.size()==20&&queue.front().id=="NEW-19"&&queue.back().id=="NEW-0");assert(t.collect(newest).empty());
  // Anche con identica pubDate, GUID diversi non sono persi.
  News same=newest.front();same.id="SAME-DATE";assert(t.collect({same}).size()==1);assert(t.collect({same}).empty());
  Tracker fallback;fallback.baseline({},many.newest.front().epoch+1);assert(fallback.collect(many.newest).empty());assert(fallback.collect(newest).size()==20);
  std::tm local{};local.tm_year=126;local.tm_mon=10;local.tm_mday=30;local.tm_wday=1;local.tm_hour=20;local.tm_min=33;local.tm_sec=32;
  auto header=startupProgram(local,0,2);assert(header.find("LPRINT \"--- NEWS ---\"")!=std::string::npos);assert(header.find("LUN 30/11/2026")!=std::string::npos);assert(header.find("20:33:32")!=std::string::npos);assert(header.find("PRINT \"NEWS DEL FATTO QUOTIDIANO\"")!=std::string::npos);assert(SharpBasic1500::misuraImmagine(header.c_str()).ok());std::ofstream("esempio_avvio.bas")<<header;
  // 20 titoli e descrizioni lunghe: divisione in gruppi, ogni IMG <=4096, un solo CHAIN.
  for(unsigned cs:{1u,2u})for(size_t desc:{0u,1200u})for(bool cycle:{false,true}){
    auto remaining=queue;unsigned color=0,total=0,batches=0;
    for(auto& q:remaining){q.title=std::string(300,'A');q.description=std::string(1200,'B');}
    while(!remaining.empty()){
      size_t count=0;std::string best;
      for(size_t k=1;k<=remaining.size();++k){auto b=batchProgram(remaining,k,desc,color,cs,cycle);auto m=SharpBasic1500::misuraImmagine(b.c_str());if(!m.ok()||m.lunghezza>4096)break;count=k;best=b;}
      assert(count>0);auto m=SharpBasic1500::misuraImmagine(best.c_str());assert(m.ok()&&m.lunghezza<=4096);std::vector<uint8_t> im(m.lunghezza);assert(SharpBasic1500::creaImmagine(best.c_str(),im.data(),im.size()).ok());
      size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(im.size())+7)/8);assert(SharpCassette1500::creaTrama(im.data(),im.size(),"NEWS",frame.data(),frame.size(),bits));assert(bits==SharpCassette1500::contaBit(im.size()));
      assert(best.find("CHAIN")==best.rfind("CHAIN"));size_t pos=0;for(size_t k=0;k<count;++k){auto p=best.find("COLOR "+std::to_string(color)+"\n",pos);assert(p!=std::string::npos);pos=p+1;color=nextColor(color,cycle);}
      total+=count;++batches;remaining.erase(remaining.begin(),remaining.begin()+count);
    }
    assert(total==20);std::cout<<"20 notizie, CSIZE "<<cs<<", descrizione "<<desc<<", rotazione "<<cycle<<": "<<batches<<" gruppi OK.\n";
  }
  std::cout<<"Avvio, top 20, deduplica e ordine cronologico verificati.\n";
  using namespace NetworkState;
  Monitor mon;
  assert(mon.update(true,true).empty());
  assert(mon.update(false,false)==std::vector<Event>{Event::InternetDown});
  assert(mon.update(false,false).empty());
  assert((mon.update(true,false)==std::vector<Event>{Event::InternetUp,Event::FeedDown}));
  assert(mon.update(true,false).empty());
  assert(mon.update(false,false)==std::vector<Event>{Event::InternetDown});
  assert((mon.update(true,true)==std::vector<Event>{Event::InternetUp,Event::FeedUp}));
  assert(mon.update(true,true).empty());
  Monitor bootOffline;
  assert(bootOffline.update(false,false)==std::vector<Event>{Event::InternetDown});
  assert(bootOffline.update(true,true)==std::vector<Event>{Event::InternetUp});
  Monitor bootFeedDown;
  assert(bootFeedDown.update(true,false)==std::vector<Event>{Event::FeedDown});
  assert(bootFeedDown.update(true,true)==std::vector<Event>{Event::FeedUp});
  std::vector<News> alerts;
  for(auto e:{Event::InternetDown,Event::InternetUp,Event::FeedDown,Event::FeedUp}) {
    News a;a.status=true;a.title=message(e);a.date=localDate(&local);alerts.push_back(a);
    assert(a.title.size()<=18);assert(a.date=="LUN 30/11/2026 20:33:32");
  }
  auto statusBatch=batchProgram(alerts,alerts.size(),700,1,2,true);
  assert(statusBatch.find("LPRINT \"LUN 30/11/2026 20:33:32\"")!=std::string::npos);
  assert(statusBatch.find("LPRINT \"IL FATTO QUOTIDIANO\"")==std::string::npos);
  size_t colorPos=0;unsigned col=1;
  for(auto& a:alerts){auto pos=statusBatch.find("COLOR "+std::to_string(col)+"\n",colorPos);assert(pos!=std::string::npos);assert(statusBatch.find("LPRINT \""+a.title+"\"",pos)!=std::string::npos);colorPos=pos+1;col=nextColor(col,true);}
  assert(batchProgram(alerts,1,0,0,2,false).find("COLOR 1")!=std::string::npos);
  auto offlineHeader=startupProgram(nullptr,0,2,{alerts.front()},true);
  assert(offlineHeader.find("DATA/ORA NON DISP.")!=std::string::npos);
  assert(offlineHeader.find("COLOR 1")!=std::string::npos);
  for(const auto& b:{statusBatch,offlineHeader,header,batchProgram({alerts[0],dated},2,0,0,2,true)}){
    auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok()&&m.lunghezza<=4096);
    std::vector<uint8_t> im(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),im.data(),im.size()).ok());
    size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(im.size())+7)/8);
    assert(SharpCassette1500::creaTrama(im.data(),im.size(),"NEWS",frame.data(),frame.size(),bits));
  }
  std::ofstream("esempio_avvisi.bas")<<statusBatch;
  std::cout<<"Stati rete: assenza/ripristino, deduplica, guasti sovrapposti, avvio offline, colori, 18 colonne, LCD, IMG e trama OK.\n";
}
