#include "MeteoGazzata.h"
#include "NewsBasic.h"
#include <cctype>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
namespace MeteoGazzata {
using std::string;
static bool word(char c){return std::isalnum(static_cast<unsigned char>(c))!=0 || c=='_';}
static size_t findWord(const string& s,const string& label,size_t start=0){
  for(size_t p=s.find(label,start);p!=string::npos;p=s.find(label,p+1)){
    size_t e=p+label.size();
    if((p==0||!word(s[p-1]))&&(e==s.size()||!word(s[e])))return p;
  }
  return string::npos;
}
static void skip(const string& s,size_t& p){while(p<s.size()&&(s[p]==' '||s[p]==':'))++p;}
// Numero con unita' obbligatoria; non attraversa altre etichette o valori mancanti.
static string value(const string& s,const string& label,const string& unit,double low,double high){
  size_t p=findWord(s,label);if(p==string::npos)return {};
  p+=label.size();skip(s,p);size_t start=p;
  if(p<s.size()&&(s[p]=='-'||s[p]=='+'))++p;
  size_t digits=p;while(p<s.size()&&std::isdigit((unsigned char)s[p]))++p;
  if(p==digits)return {};
  if(p<s.size()&&(s[p]=='.'||s[p]==',')){
    ++p;size_t d=p;while(p<s.size()&&std::isdigit((unsigned char)s[p]))++p;
    if(p==d)return {};
  }
  string number=s.substr(start,p-start);if(number.size()>12)return {};
  skip(s,p);
  if(s.compare(p,unit.size(),unit)!=0)return {};
  size_t end=p+unit.size();if(end<s.size()&&(word(s[end])||s[end]=='/'))return {};
  for(char& c:number)if(c==',')c='.';
  double n=std::strtod(number.c_str(),nullptr);
  if(!std::isfinite(n)||n<low||n>high)return {};
  return number;
}
static string section(const string& s,const string& start,const string& end){
  size_t a=findWord(s,start);if(a==string::npos)return {};
  size_t b=end.empty()?string::npos:findWord(s,end,a+start.size());
  return s.substr(a,b==string::npos?string::npos:b-a);
}
std::vector<string> parseRows(const string& html){
  string s=NewsBasic::plain(html);
  // Alcune pagine usano l'entita' HTML del simbolo di grado.
  for(const char* x:{"&DEG;","&ORDM;","&ORDM"}){
    size_t p;while((p=s.find(x))!=string::npos)s.replace(p,string(x).size()," ");
  }
  auto t=section(s,"TEMPERATURA","UMIDITA'");
  auto u=section(s,"UMIDITA'","VENTO");
  // Fallback per HTML che non espone l'accento.
  if(u.empty()){t=section(s,"TEMPERATURA","UMIDITA");u=section(s,"UMIDITA","VENTO");}
  auto v=section(s,"VENTO","PIOGGIA"),r=section(s,"PIOGGIA","PRESSIONE"),p=section(s,"PRESSIONE","PUNTO DI RUGIADA"),d=section(s,"PUNTO DI RUGIADA","INDICI"),i=section(s,"INDICI","");
  string temp=value(t,"TEMPERATURA","C",-60,65),hum=value(u,"UMIDITA'","%",0,100);
  if(hum.empty())hum=value(u,"UMIDITA","%",0,100);
  string press=value(p,"PRESSIONE","HPA",850,1100);
  // Almeno una misura principale e la struttura della tabella, per non stampare pagine di errore.
  if(t.empty()||u.empty()||p.empty()||(temp.empty()&&hum.empty()&&press.empty()))return {};
  std::vector<string> rows;
  auto add=[&](const string& name,const string& x,const string& unit){if(!x.empty())rows.push_back(name+" "+x+" "+unit);};
  add("TEMPERATURA",temp,"C");
  add("UMIDITA'",hum,"%");
  add("PRESSIONE",press,"HPA");
  string lo=value(t,"MIN","C",-60,65),hi=value(t,"MAX","C",-60,65);
  if(!lo.empty()&&!hi.empty()&&std::strtod(lo.c_str(),nullptr)<=std::strtod(hi.c_str(),nullptr))rows.push_back("MIN/MAX "+lo+" / "+hi+" C");
  add("VENTO",value(v,"ATTUALE","KM/H",0,300),"KM/H");
  add("RAFFICA MAX",value(v,"RAFFICA MAX","KM/H",0,300),"KM/H");
  add("PIOGGIA",value(r,"GIORNALIERA","MM",0,1000),"MM");
  add("INTENSITA'",value(r,"INTENSITA'","MM/H",0,1000),"MM/H");
  add("PUNTO RUGIADA",value(d,"PUNTO DI RUGIADA","C",-80,65),"C");
  add("PERCEPITA",value(i,"TEMPERATURA PERCEPITA","C",-80,80),"C");
  return rows;
}
bool parseTimestamp(const string& html,std::time_t now,std::time_t& measured,string& label,bool requireFresh){
  // Normalizza solo il frammento vicino alla data, non l'intera pagina:
  // la pagina principale contiene menu, script e grafici non necessari.
  const string marker="aggiornato", key="AGGIORNATO ALLE ";
  if(requireFresh&&now<1577836800)return false;
  int h=0,m=0,d=0,mo=0,y=0;bool found=false;
  auto it=html.begin();
  while(it!=html.end()){
    it=std::search(it,html.end(),marker.begin(),marker.end(),[](char a,char b){return std::tolower((unsigned char)a)==b;});
    if(it==html.end())break;
    string s=NewsBasic::plain(html.substr(size_t(it-html.begin()),1024));
    size_t p=s.find(key);
    if(p!=string::npos && std::sscanf(s.c_str()+p+key.size(),"%d:%d DEL %d-%d-%d",&h,&m,&d,&mo,&y)==5){found=true;break;}
    ++it;
  }
  if(!found||h<0||h>23||m<0||m>59||d<1||d>31||mo<1||mo>12||y<2020||y>2100)return false;
  // Prova entrambi i lati del cambio d'ora e accetta solo un orario plausibile.
  for(int dst:{-1,0,1}){
    std::tm tm{};tm.tm_year=y-1900;tm.tm_mon=mo-1;tm.tm_mday=d;tm.tm_hour=h;tm.tm_min=m;tm.tm_isdst=dst;
    std::time_t t=std::mktime(&tm);
    if(t<0||tm.tm_year!=y-1900||tm.tm_mon!=mo-1||tm.tm_mday!=d||tm.tm_hour!=h||tm.tm_min!=m)continue;
    double age=std::difftime(now,t);if(requireFresh&&(age < -300 || age > 1800))continue;
    measured=t;char b[40];std::snprintf(b,sizeof b,"%02d/%02d/%04d ORE %02d:%02d",d,mo,y,h,m);label=b;return true;
  }
  return false;
}
void TimestampScanner::reset(std::time_t now){
  reference=now;used=0;valid=false;current=false;measured=0;label.clear();
}
void TimestampScanner::scan(){
  if(valid||!used)return;
  // Non allocare nemmeno una stringa se non compare il marcatore.
  const char key[]="aggiornato";
  const auto hit=std::search(window,window+used,key,key+sizeof(key)-1,
      [](char a,char b){return std::tolower((unsigned char)a)==b;});
  if(hit==window+used)return;
  const string fragment(window,used);
  current=parseTimestamp(fragment,reference,measured,label,true);
  valid=current||parseTimestamp(fragment,reference,measured,label,false);
}
void TimestampScanner::push(const char* data,size_t len){
  while(len&&!valid){
    const size_t n=std::min(len,sizeof(window)-used);
    std::memcpy(window+used,data,n);used+=n;data+=n;len-=n;
    if(used==sizeof(window)){
      scan();
      // Mantieni 1024 byte affinche' anche una data a cavallo dei blocchi sia letta.
      if(!valid){used=sizeof(window)/2;std::memmove(window,window+used,used);}
    }
  }
}
void TimestampScanner::finish(){scan();}

}
