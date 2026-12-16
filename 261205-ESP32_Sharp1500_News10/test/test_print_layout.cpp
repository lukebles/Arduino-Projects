#include "NewsBasic.h"
#include "MeteoGazzata.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include <cassert>
#include <sstream>
#include <iostream>
#include <fstream>
using namespace NewsBasic;
struct Row { unsigned size; std::string text; };
static std::vector<Row> verify(const std::string& b, size_t expectedSeparators){
  std::istringstream in(b);std::string line,previous;unsigned cs=0,lf=0,sep=0,chain=0;bool afterLF=false;
  std::vector<Row> out;
  while(std::getline(in,line)){
    const auto p=line.find(' ');assert(p!=std::string::npos);auto op=line.substr(p+1);
    if(op=="CSIZE 1")cs=1;
    if(op=="CSIZE 2")cs=2;
    if(op.compare(0,8,"LPRINT \"")==0){
      assert(!afterLF);auto text=op.substr(8,op.size()-9);assert(cs&&text.size()<=36/cs);assert(!text.empty()&&text.front()!=' '&&text.back()!=' ');
      out.push_back({cs,text});
      if(text.find_first_not_of('-')==std::string::npos){assert(cs==2&&text.size()==18);++sep;}
    }
    if(op=="LPRINT")assert(!afterLF);
    if(op.compare(0,3,"LF ")==0){assert(op=="LF 1"&&cs==2&&previous=="LPRINT \"------------------\"");++lf;afterLF=true;}
    if(op=="CHAIN \"NEWS\""){assert(afterLF);++chain;}
    previous=op;
  }
  assert(lf==1&&chain==1&&sep==expectedSeparators);
  assert(out.back().text=="------------------");
  auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok()&&m.lunghezza<=4096);
  std::vector<uint8_t> im(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),im.data(),im.size()).ok());
  size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(im.size())+7)/8);
  assert(SharpCassette1500::creaTrama(im.data(),im.size(),"NEWS",frame.data(),frame.size(),bits));
  return out;
}
static void checkWeather(const std::vector<Row>& r){
  size_t p=0;while(p<r.size()&&r[p].text!="METEO GAZZATA")++p;
  assert(p+6<r.size());assert(r[p].size==1&&r[p+1].size==1);
  assert(r[p+2].size==2&&r[p+2].text=="TEMPERATURA -12.3C");
  assert(r[p+3].size==2&&r[p+3].text=="UMIDITA' 80 %");
  assert(r[p+4].size==2&&r[p+4].text=="PRESSIONE 1029.7");
  assert(r[p+5].size==1&&r[p+5].text=="VENTO 1.6 KM/H");
  assert(r[p+6].size==1&&r[p+6].text=="MIN/MAX -14 / 0 C");
}
int main(){
  News a;a.title="  NOTIZIA   ITALIANA  ";a.annotation.keywords={"ITALIANA"};
  News b;b.english=true;b.title="SAMPLE HEADLINE";b.italianTitle="NOTIZIA INTERNAZIONALE";
  b.annotation.people={{"NOTIZIA","PERSONA DI PROVA","NOTA"}};
  News alert;alert.status=true;alert.title="RETE RIPRISTINATA";
  const std::string date="05/12/2026 ORE 18:00";
  const std::vector<std::string> rows={"TEMPERATURA -12.3 C","UMIDITA' 80 %","PRESSIONE 1029.7 HPA","VENTO 1.6 KM/H","MIN/MAX -14 / 0 C"};
  checkWeather(verify(weatherProgram(date,rows,0),1));
  for(unsigned cs:{1u,2u}){
    verify(program(a,0,0,cs),1);verify(batchProgram({a,b},2,0,0,cs,true),2);
    verify(batchProgram({a,alert},2,0,0,cs,true),2);
    auto bas=startupBatchProgram(nullptr,0,cs,{},true,{a,b},2,0,date,rows);
    checkWeather(verify(bas,3));
    if(cs==2)std::ofstream("esempio_stampa_meteo.bas")<<bas;
    verify(startupProgram(nullptr,0,cs,{},true),1);
    verify(startupBatchProgram(nullptr,0,cs,{alert},true,{a,b},2,0,date,rows),4);
    verify(program(alert,0,0,cs),1);
  }
  auto partial=verify(weatherProgram(date,{"PRESSIONE 1029.7 HPA"},0),1);assert(partial[2].size==2&&partial[2].text=="PRESSIONE 1029.7");
  auto precise=verify(weatherProgram(date,{"TEMPERATURA -12.345678 C"},0),1);assert(precise[2].size==2&&precise[2].text=="TEMPERATURA -12.35");
  std::cout<<"Layout: un solo LF 1 dopo l'ultimo separatore e prima di CHAIN, separatori tutti CSIZE 2, tre misure grandi su righe singole, misure secondarie piccole, notizie miste, avvisi, avvio senza fonti, misure parziali, precisione e IMG/trama OK.\n";
}
