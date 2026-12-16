#include "NewsBasic.h"
#include "MeteoGazzata.h"
#include "SharpBasic1500.h"
#include "SharpCassette1500.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
using namespace NewsBasic;
static size_t checkImage(const std::string& b){
 auto m=SharpBasic1500::misuraImmagine(b.c_str());assert(m.ok()&&m.lunghezza<=4096);
 std::vector<uint8_t> img(m.lunghezza);assert(SharpBasic1500::creaImmagine(b.c_str(),img.data(),img.size()).ok());
 size_t bits=0;std::vector<uint8_t> frame((SharpCassette1500::contaBit(img.size())+7)/8);assert(SharpCassette1500::creaTrama(img.data(),img.size(),"NEWS",frame.data(),frame.size(),bits));return m.lunghezza;
}
static std::string rows(const std::string& b,bool omitSpaces=false){
 std::istringstream in(b);std::string line,out;while(std::getline(in,line)){
  auto p=line.find("LPRINT \"");if(p==std::string::npos)continue;auto row=line.substr(p+8,line.size()-p-9);
  if(row=="IL FATTO QUOTIDIANO"||row=="THE NEW YORK TIMES - WORLD"||row.find_first_not_of('-')==std::string::npos)continue;
  if(!out.empty())out+=' ';
  out+=row;
 }
 if(omitSpaces)out.erase(std::remove(out.begin(),out.end(),' '),out.end());
 return out;
}
int main(){
 assert(plain(u8"   Uno  ř   due  \t tre  ")=="UNO DUE TRE");
 assert(plain(u8"ř  Una   notizia  ř  ")=="UNA NOTIZIA");
 assert(plain(u8"Città  e  libertà")=="CITTA' E LIBERTA'");
 std::string raw="  ",want;
 for(int i=0;i<60;++i){std::string word="PAROLA"+std::to_string(i);raw+=word+u8"   ř  ";if(i)want+=' ';want+=word;}
 assert(want.size()>300&&want.size()<=600);assert(plain(raw)==want);
 for(unsigned cs:{1u,2u}){
  News n;n.title=plain(raw);n.annotation.keywords={"PAROLA7","PAROLA30","PAROLA59"};
  auto b=program(n,0,0,cs);assert(rows(b)==want);assert(b.find("PAROLA59")!=std::string::npos);checkImage(b);
  if(cs==1)assert(b.find("GOSUB 30010")==std::string::npos);else assert(b.find("GOSUB 30010")!=std::string::npos);
  n.annotation.keywords.clear();assert(rows(program(n,0,0,cs))==want);
  n.title=std::string(600,'A');assert(rows(program(n,0,0,cs),true)==n.title);checkImage(program(n,0,0,cs));
  n.english=true;n.italianTitle=std::string(600,'B');checkImage(program(n,0,0,cs));
 }
 News n;n.english=true;n.title="UNO DUE";n.italianTitle="TRE QUATTRO";n.annotation.people={{"TRE","TRE","NOTA"}};
 auto b=program(n);assert(b.find("LPRINT \"UNO DUE\"\n")!=std::string::npos);auto pos=b.find("LPRINT \"UNO DUE\"\n");auto cs=b.find("CSIZE 2",pos);assert(b.find("LPRINT\n",pos)<cs);pos=b.find("LPRINT \"TRE: NOTA\"\n");assert(b.find("LPRINT\n",pos)<b.find("CSIZE 2",pos));
 // Fixture HTML riproduce etichette/unita' della tabella, valori simulati.
 std::string html=u8"<table><tr><td>Temperatura</td><td>3.8 &deg;C</td><td>MIN -5.9 °C</td><td>MAX 10.5 °C</td></tr><tr><td>Umidità</td><td>80 %</td><td>MIN 65 %</td><td>MAX 91 %</td></tr><tr><td>Vento</td><td>Attuale 1.6 Km/h</td><td>Raffica 10min 1.6 Km/h</td><td>Raffica MAX 11.3 Km/h</td></tr><tr><td>Pioggia</td><td>Giornaliera 0.0 mm</td><td>Intensità 0.0 mm/h</td><td>Intensità MAX 0.0 mm/h</td></tr><tr><td>Pressione</td><td>1029.7 hPa</td></tr><tr><td>Punto di rugiada</td><td>0.7 °C</td></tr><tr><td>Indici</td><td>Temperatura percepita 3.2 °C</td></tr></table>";
 auto w=MeteoGazzata::parseRows(html);for(auto& x:w)std::cout<<x<<"\n";assert(w.size()==10);assert(w.front()=="TEMPERATURA 3.8 C");assert(w.back()=="PERCEPITA 3.2 C");assert(MeteoGazzata::parseRows("<html>Errore</html>").empty());
 auto z=html;auto h=z.find("80 %");z.replace(h,4,"--");auto partial=MeteoGazzata::parseRows(z);assert(partial.size()==9);for(auto& row:partial)assert(row.find("UMIDITA'")==std::string::npos);
 setenv("TZ","CET-1CEST,M3.5.0,M10.5.0/3",1);tzset();std::tm local{};local.tm_year=126;local.tm_mon=11;local.tm_mday=5;local.tm_hour=17;local.tm_min=40;local.tm_isdst=-1;auto now=mktime(&local);std::time_t measured=0;std::string date;
 auto page="<span>aggiornato alle <b>17:30</b> del <b>05-12-2026</b></span>";
 assert(MeteoGazzata::parseTimestamp(page,now,measured,date));assert(date=="05/12/2026 ORE 17:30");assert(!MeteoGazzata::parseTimestamp(page,now+3600,measured,date));assert(!MeteoGazzata::parseTimestamp("errore",now,measured,date));
 b=weatherProgram(date,w,0);assert(b.find("GOSUB 30010")!=std::string::npos);assert(b.find("METEO GAZZATA")!=std::string::npos);assert(b.find("CHAIN \"NEWS\"")!=std::string::npos);std::cout<<"Meteo IMG: "<<checkImage(b)<<" byte. Titoli 600, spazi, parole, CSIZE e dati mancanti/scaduti OK.\n";
}
