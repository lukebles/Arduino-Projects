#include "NewsBasic.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <utility>
namespace NewsBasic {
using std::string;
static string trim(string s) {
  size_t a=s.find_first_not_of(" \t\r\n"), b=s.find_last_not_of(" \t\r\n");
  return a==string::npos ? string() : s.substr(a,b-a+1);
}
// Normalizzazione finale, prima di calcolare le colonne e le sottolineature.
static string compactSpaces(const string& s) {
  string out; bool space=false;
  for(unsigned char c:s) {
    if(std::isspace(c)){space=!out.empty();continue;}
    if(space){out+=' ';space=false;} out+=char(c);
  }
  return out;
}
static string field(const string& s, const string& tag) {
  string open="<"+tag, close="</"+tag+">";
  size_t p=0;
  while ((p=s.find(open,p))!=string::npos) {
    size_t i=p+open.size();
    if(i<s.size() && (s[i]=='>' || std::isspace((unsigned char)s[i]))) {
      size_t a=s.find('>',i), b=a==string::npos?string::npos:s.find(close,a+1);
      if(b==string::npos) return "";
      string v=trim(s.substr(a+1,b-a-1));
      if(v.compare(0,9,"<![CDATA[")==0 && v.size()>=12 && v.compare(v.size()-3,3,"]]>")==0)
        v=v.substr(9,v.size()-12);
      return trim(v);
    }
    p=i;
  }
  return "";
}
static string mapChar(unsigned c) {
  if(c>=32 && c<=126) {
    // Virgolette doppie mai nel BASIC generato; ASCII sicuro per la CE-150.
    if(c=='"' || c=='`') return "'";
    if(c>='a' && c<='z') c-=32;
    return string(1,char(c));
  }
  switch(c) {
    case 9: case 10: case 11: case 12: case 13: case 160: case 0xb0: case 0xba: case 0x202f: return " ";
    case 0xc0: case 0xc1: case 0xc2: case 0xc3: case 0xc4: case 0xe0: case 0xe1: case 0xe2: case 0xe3: case 0xe4: return "A'";
    case 0xc8: case 0xc9: case 0xca: case 0xcb: case 0xe8: case 0xe9: case 0xea: case 0xeb: return "E'";
    case 0xcc: case 0xcd: case 0xce: case 0xcf: case 0xec: case 0xed: case 0xee: case 0xef: return "I'";
    case 0xd2: case 0xd3: case 0xd4: case 0xd5: case 0xd6: case 0xf2: case 0xf3: case 0xf4: case 0xf5: case 0xf6: return "O'";
    case 0xd9: case 0xda: case 0xdb: case 0xdc: case 0xf9: case 0xfa: case 0xfb: case 0xfc: return "U'";
    case 0xc7: case 0xe7: return "C";
    case 0xd1: case 0xf1: return "N";
    case 0xdf: return "SS";
    case 0x2018: case 0x2019: case 0x201c: case 0x201d: case 0xab: case 0xbb: return "'";
    case 0x2010: case 0x2011: case 0x2013: case 0x2014: case 0x2212: return "-";
    case 0x2026: return "...";
    case 0x20ac: return " EUR ";
    default: return " ";
  }
}
static unsigned entity(const string& e) {
  if(e.size()>1 && e[0]=='#') {
    const char* a=e.c_str()+1; int base=10;
    if(*a=='x'||*a=='X'){++a;base=16;}
    char* end=nullptr; unsigned long n=strtoul(a,&end,base);
    if(end!=a && *end==0 && n<=0x10ffff) return unsigned(n);
  }
  static const struct {const char* s; unsigned c;} names[]={
    {"deg",176},{"ordm",186},{"amp",38},{"lt",60},{"gt",62},{"quot",34},{"apos",39},{"nbsp",160},
    {"agrave",224},{"egrave",232},{"eacute",233},{"igrave",236},{"ograve",242},{"ugrave",249},
    {"Agrave",192},{"Egrave",200},{"Eacute",201},{"Igrave",204},{"Ograve",210},{"Ugrave",217},
    {"ldquo",0x201c},{"rdquo",0x201d},{"lsquo",0x2018},{"rsquo",0x2019},{"ndash",0x2013},{"mdash",0x2014},{"hellip",0x2026},{"euro",0x20ac},{"laquo",0xab},{"raquo",0xbb}
  };
  for(const auto& n:names) if(e==n.s) return n.c;
  return 0;
}
// Decodifica entita' XML esterne prima di rimuovere i tag HTML.
static string xmlUnescape(const string& s) {
  string out;
  for(size_t i=0;i<s.size();++i) {
    if(s[i]=='&') {
      size_t e=s.find(';',i+1);
      if(e!=string::npos && e-i<=12) {
        string name=s.substr(i+1,e-i-1);
        if(name=="amp"||name=="lt"||name=="gt"||name=="quot"||name=="apos") {
          out+=char(entity(name)); i=e; continue;
        }
      }
    }
    out+=s[i];
  }
  return out;
}
static string utf8(unsigned c) {
  if(c==9||c==10||c==11||c==12||c==13||c==160||c==0x202f||(c>=0x2000&&c<=0x200a)||c==0x3000)return " ";
  if(c<32||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return " ";
  string r;
  if(c<128)r+=char(c);
  else if(c<2048){r+=char(0xc0|(c>>6));r+=char(0x80|(c&63));}
  else if(c<65536){r+=char(0xe0|(c>>12));r+=char(0x80|((c>>6)&63));r+=char(0x80|(c&63));}
  else {r+=char(0xf0|(c>>18));r+=char(0x80|((c>>12)&63));r+=char(0x80|((c>>6)&63));r+=char(0x80|(c&63));}
  return r;
}
static string clean(const string& raw,bool original) {
  string s=xmlUnescape(raw), out;
  for(size_t i=0;i<s.size();) {
    unsigned c=(unsigned char)s[i++];
    if(c=='<' && i<s.size() && (std::isalpha((unsigned char)s[i])||s[i]=='/'||s[i]=='!')) {
      size_t e=s.find('>',i); if(e!=string::npos){i=e+1;out+=' ';continue;}
    }
    if(c=='&') {
      size_t e=s.find(';',i);
      if(e!=string::npos && e-i<=18) {
        unsigned n=entity(s.substr(i,e-i));
        if(n){c=n;i=e+1;}
      }
    } else if(c>=128) {
      unsigned count= c>=0xf0 && c<=0xf4 ? 3 : c>=0xe0 && c<=0xef ? 2 : c>=0xc2 && c<=0xdf ? 1 : 0;
      if(!count || i+count>s.size()) c=0;
      else {
        c &= (1u<<(6-count))-1;
        while(count--){ unsigned b=(unsigned char)s[i]; if((b&0xc0)!=0x80){c=0;break;} ++i; c=(c<<6)|(b&63); }
      }
    }
    out+=original?utf8(c):mapChar(c);
  }
  string compact;
  for(char c:out) {
    if(c==' ' && (compact.empty()||compact.back()==' '))continue;
    if((c=='.'||c==','||c==';'||c==':'||c=='!'||c=='?') && !compact.empty()&&compact.back()==' ')compact.pop_back();
    compact+=c;
  }
  return compactSpaces(compact);
}
string plain(const string& raw){return clean(raw,false);}
string originalText(const string& raw){return clean(raw,true);}
// RFC 822/2822 pubDate con offset orario; nessuna dipendenza da NTP/TZ.
int64_t pubEpoch(const string& raw) {
  string s=trim(raw); size_t comma=s.find(','); if(comma!=string::npos) s=trim(s.substr(comma+1));
  int d=0,y=0,h=0,m=0,sec=0; char mon[8]={},tz[8]={};
  if(sscanf(s.c_str(),"%d %7s %d %d:%d:%d %7s",&d,mon,&y,&h,&m,&sec,tz)!=7) return 0;
  const string months="JanFebMarAprMayJunJulAugSepOctNovDec";
  size_t j=months.find(mon); if(j==string::npos||j%3||string(mon).size()!=3||y<1970||y>2100||d<1||d>31||h<0||h>23||m<0||m>59||sec<0||sec>60)return 0;
  int mo=int(j/3), offset=0;
  if(tz[0]=='+'||tz[0]=='-') {
    if(string(tz).size()!=5) return 0;
    for(int k=1;k<5;++k) if(!std::isdigit((unsigned char)tz[k]))return 0;
    int a=(tz[1]-'0')*10+tz[2]-'0', b=(tz[3]-'0')*10+tz[4]-'0';
    if(a>23||b>59)return 0;
    offset=(a*60+b)*(tz[0]=='-'?-1:1);
  } else if(string(tz)!="GMT"&&string(tz)!="UTC"&&string(tz)!="UT"&&string(tz)!="Z") return 0;
  auto leap=[](int a){return a%4==0&&(a%100!=0||a%400==0);};
  const int md[]={31,28,31,30,31,30,31,31,30,31,30,31};
  if(d>md[mo]+(mo==1&&leap(y)))return 0;
  int64_t days=0; for(int a=1970;a<y;++a)days+=365+leap(a);
  for(int a=0;a<mo;++a)days+=md[a]+(a==1&&leap(y));
  return (days+d-1)*86400+h*3600+m*60+sec-offset*60;
}
News parseItem(const string& item) {
  News n; n.originalTitle=originalText(field(item,"title")); n.title=plain(field(item,"title")); n.description=plain(field(item,"description"));
  string d=field(item,"pubDate"); n.epoch=pubEpoch(d); n.date=plain(d);
  n.id=xmlUnescape(field(item,"guid")); if(n.id.empty())n.id=xmlUnescape(field(item,"link"));
  if(n.id.empty()&&!n.title.empty())n.id=n.title+"|"+n.date;
  return n;
}
string identity(const News& n) {
  uint64_t h=14695981039346656037ULL; for(unsigned char c:n.id){h^=c;h*=1099511628211ULL;}
  char b[17]; snprintf(b,sizeof b,"%016llx",(unsigned long long)h); return b;
}
// Il feed puo' contenere content:encoded di centinaia di KB. Non conservarlo:
// raccogli solo i campi usati, con limiti indipendenti e senza allocare l'item.
void Feed::finishField() {
  string value=trim(std::move(raw)); raw.clear();
  if(value.compare(0,9,"<![CDATA[")==0) {
    value.erase(0,9);
    if(value.size()>=3&&value.compare(value.size()-3,3,"]]>")==0)value.resize(value.size()-3);
  }
  switch(active) {
    case Field::Title:
      pending.originalTitle=originalText(value);pending.title=plain(value);break;
    case Field::Description:
      if(keepDescription)pending.description=plain(value);break;
    case Field::Date:
      pending.epoch=pubEpoch(value);pending.date=plain(value);break;
    case Field::Guid: if(!truncated)pending.id=xmlUnescape(value);break;
    case Field::Link: if(!truncated)link=xmlUnescape(value);break;
    default: break;
  }
  // Il limite di stampa preesistente (600) resta gestito dall'impaginatore.
  active=Field::None;opening=false;quote=0;truncated=false;
}
void Feed::finishItem() {
  ++items;
  if(pending.id.empty())pending.id=std::move(link);
  if(pending.id.empty()&&!pending.title.empty())pending.id=pending.title+"|"+pending.date;
  if(!pending.title.empty()) {
    if(latest.title.empty()||pending.epoch>latest.epoch)latest=pending;
    if(std::none_of(newest.begin(),newest.end(),[&](const News& a){return a.id==pending.id;})) {
      auto pos=std::find_if(newest.begin(),newest.end(),[&](const News& a){return a.epoch<pending.epoch;});
      newest.insert(pos,std::move(pending));
      if(newest.size()>limit)newest.pop_back();
    }
  }
  pending=News{};link.clear();inside=false;active=Field::None;opening=false;cdata=false;raw.clear();
}
void Feed::push(const char* data,size_t len) {
  auto ends=[&](const char* text,size_t n){return tail.size()>=n&&tail.compare(tail.size()-n,n,text)==0;};
  for(size_t i=0;i<len;++i) {
    char c=data[i];tail+=c;if(tail.size()>18)tail.erase(0,1);
    // Durante gli attributi di apertura non interpretare '>' fra virgolette.
    if(opening){
      if(quote){if(c==quote)quote=0;}
      else if(c=='\''||c=='"')quote=c;
      else if(c=='>'){opening=false;raw.clear();tail.clear();}
      continue;
    }
    if(active!=Field::None){
      size_t cap=active==Field::Date?160:active==Field::Guid||active==Field::Link?2048:4096;
      if(active==Field::Description&&!keepDescription)cap=0;
      if(raw.size()<cap)raw+=c;else truncated=true;
    }
    if(cdata){if(ends("]]>",3))cdata=false;continue;}
    if(ends("<![CDATA[",9)){cdata=true;continue;}
    if(active!=Field::None){
      const char* close=active==Field::Title?"</title>":active==Field::Description?"</description>":active==Field::Date?"</pubDate>":active==Field::Guid?"</guid>":"</link>";
      size_t n=std::char_traits<char>::length(close);
      if(ends(close,n)){
        if(!truncated&&raw.size()>=n)raw.resize(raw.size()-n);
        finishField();tail.clear();
      }
      continue;
    }
    const bool boundary=c=='>'||std::isspace((unsigned char)c);
    auto opens=[&](const char* text,size_t n){return boundary&&tail.size()>=n+1&&tail.compare(tail.size()-n-1,n,text)==0;};
    if(!inside){
      if(opens("<item",5)){inside=true;pending=News{};link.clear();}
      continue;
    }
    if(ends("</item>",7)){finishItem();tail.clear();continue;}
    if(opens("<title",6))active=Field::Title;
    else if(opens("<description",12))active=Field::Description;
    else if(opens("<pubDate",8))active=Field::Date;
    else if(opens("<guid",5))active=Field::Guid;
    else if(opens("<link",5))active=Field::Link;
    if(active!=Field::None){raw.clear();truncated=false;opening=c!='>';quote=0;tail.clear();}
  }
}
bool applyTranslation(News& n,const string& translation,const Annotation& incoming,PersonCache& cache) {
  if(!n.english||translation.empty()||translation.size()>1200)return false;
  string translated=plain(translation);
  if(translated.empty())return false;
  n.italianTitle=std::move(translated);
  // Ricerca anche sulla traduzione: le parole chiave e le note nuove devono
  // corrispondere al testo italiano, mai al testo inglese.
  n.annotation.people=cache.lookup(n.italianTitle);
  if(n.annotation.people.size()>12)n.annotation.people.resize(12);
  n.annotation.keywords.clear();
  mergeAnnotation(n.italianTitle,n.annotation,incoming,cache);
  return true;
}
static string limit(string s,size_t max) {
  s=compactSpaces(s);
  if(s.size()<=max)return s;
  if(max<4)return s.substr(0,max);
  size_t p=s.rfind(' ',max-3);if(p==string::npos||p==0)p=max-3;
  return trim(s.substr(0,p))+"...";
}
bool secondaryAllowed(bool primaryOK,const std::vector<News>& queued){
  return primaryOK&&std::none_of(queued.begin(),queued.end(),[](const News& n){return !n.status;});
}
bool takeSecondary(std::vector<News>& waiting,std::vector<News>& queued){
  if(waiting.empty()||!secondaryAllowed(true,queued))return false;
  waiting.front().english=true;queued.push_back(std::move(waiting.front()));waiting.erase(waiting.begin());return true;
}
std::vector<News> selectStartupNews(const std::vector<News>& primary,const std::vector<News>& secondary,bool printPrimary,bool printSecondary){
  std::vector<News> result;
  if(printPrimary&&!primary.empty()){result.push_back(primary.front());result.back().english=false;}
  if(printSecondary&&!secondary.empty()){result.push_back(secondary.front());result.back().english=true;}
  return result;
}
unsigned nextColor(unsigned color,bool cycle) { return (color+(cycle?1u:0u))%4u; }
// Il tracker usa la data di avvio come soglia solo per item datati.
// La fotografia iniziale esclude anche quelli privi di pubDate.
void Tracker::remember(const News& n) {
  string id=identity(n);
  if(std::find(seen.begin(),seen.end(),id)==seen.end()) {
    seen.push_back(id);
    if(seen.size()>512)seen.erase(seen.begin());
  }
}
void Tracker::baseline(const std::vector<News>& news,int64_t startupEpoch) {
  seen.clear();floor=startupEpoch;
  for(const auto& n:news)remember(n);
}
std::vector<News> Tracker::collect(const std::vector<News>& news) {
  std::vector<News> out;
  for(const auto& n:news) {
    if(n.id.empty())continue;
    string id=identity(n);
    if(std::find(seen.begin(),seen.end(),id)!=seen.end())continue;
    if(n.epoch>0 && n.epoch<floor){remember(n);continue;}
    out.push_back(n);remember(n);
  }
  std::reverse(out.begin(),out.end()); // vecchie -> nuove, anche in caso di date uguali
  return out;
}
// Formato della sola stampa: conserva l'ora RSS, traduce giorno e mese,
// omette soltanto gli offset UTC (zero). Ordinamento e ID restano invariati.
static string printDate(const string& raw) {
  string s=trim(raw);
  static const char* en[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
  static const char* it[]={"DOM","LUN","MAR","MER","GIO","VEN","SAB"};
  if(s.size()>3 && (s[3]==',' || s[3]==' ')) {
    for(unsigned i=0;i<7;++i)if(s.compare(0,3,en[i])==0){
      s=string(it[i])+" "+trim(s.substr(4));break;
    }
  }
  // Mesi inglesi diversi dall'italiano, solo nella posizione del mese.
  size_t dayStart=s.find(' ');
  if(dayStart!=string::npos && dayStart+1<s.size() && std::isdigit((unsigned char)s[dayStart+1])) {
    size_t month=s.find(' ',dayStart+1);
    if(month!=string::npos && month+4<s.size() && s[month+4]==' ') {
      static const char* em[]={"JAN","MAY","JUN","JUL","AUG","SEP","OCT","DEC"};
      static const char* im[]={"GEN","MAG","GIU","LUG","AGO","SET","OTT","DIC"};
      for(unsigned i=0;i<8;++i)if(s.compare(month+1,3,em[i])==0){s.replace(month+1,3,im[i]);break;}
    }
  }
  size_t last=s.rfind(' ');
  if(last!=string::npos && s.find(':')!=string::npos) {
    string zone=s.substr(last+1);
    if(zone=="+0000"||zone=="GMT"||zone=="UTC"||zone=="UT"||zone=="Z")s.erase(last);
  }
  return s;
}
static bool underlineEnabled=true;
static int underlineOffset=-1; // unita' grafiche per CSIZE, rispetto all'origine GRAPH
void setUnderline(bool enabled,int offset){underlineEnabled=enabled;underlineOffset=std::max(-12,std::min(12,offset));}
// CE-150: recupera 2 passi grafici (0,4 mm) per CSIZE, circa meta
// dello spazio bianco tra righe. Taratura da verificare sul plotter.
// Impostare 0 per ripristinare l’interlinea standard, 3 per ridurla ancora.
static unsigned compactSteps=2;
void setLineCompactSteps(unsigned steps){compactSteps=std::min(steps,3u);}
class Listing {
 public:
  size_t columns=0;
  unsigned line=10; string bas;
  bool previousRow=false, useNormal=false, lastSeparator=false;
  explicit Listing(unsigned csize) {add("TEXT");size(csize);}
  void size(unsigned csize) {
    size_t width=csize==1?36:18;
    if(columns==width)return;
    columns=width;previousRow=false;add("CSIZE "+std::to_string(csize==1?1:2));
  }
  void add(const string& s){
    if(s.compare(0,3,"LF ")==0||s.compare(0,6,"COLOR ")==0)previousRow=false;
    bas+=std::to_string(line)+" "+s+"\n";line+=10;
  }
  void prepareRow(){
    if(previousRow&&compactSteps&&columns==18){useNormal=true;add("GOSUB 30010");}
  }
  void emitRow(string s){
    for(char& c:s)if(c=='"'||(unsigned char)c<32||(unsigned char)c>126)c='\'';
    s=trim(s);
    add("LPRINT \""+s+"\"");previousRow=true;
    lastSeparator=(columns==18&&s==string(18,'-'));
  }
  void text(string s){
    s=compactSpaces(s);
    if(s.empty()){add("LPRINT");previousRow=false;lastSeparator=false;return;}
    do {size_t p=std::min(columns,s.size()); if(p<s.size()){size_t w=s.rfind(' ',p);if(w!=string::npos&&w>0)p=w;}
      prepareRow();emitRow(trim(s.substr(0,p)));s=trim(s.substr(p));
    }while(!s.empty());
  }
  void markedText(const string& raw,const Annotation& annotation){
    // Normalizzare prima della ricerca: gli indici corrispondono alla stampa.
    const string s=compactSpaces(raw);
    std::vector<Span> marks;
    if(underlineEnabled){
      Span span;
      for(const auto& w:annotation.keywords)if(literalSpan(s,w,span))marks.push_back(span);
      for(const auto& p:annotation.people)if(literalSpan(s,p.name,span))marks.push_back(span);
    }
    if(marks.empty()){text(s);return;}
    size_t pos=0; const int cs=columns==36?1:2;
    while(pos<s.size()) {
      size_t end=std::min(pos+columns,s.size());
      if(end<s.size()){size_t w=s.rfind(' ',end);if(w!=string::npos&&w>pos)end=w;}
      size_t visible=end;while(visible>pos&&s[visible-1]==' ')--visible;
      std::vector<bool> ink(visible-pos,false);
      for(const auto& m:marks)for(size_t i=std::max(pos,m.start);i<std::min(visible,m.end);++i)ink[i-pos]=true;
      prepareRow();
      if(std::find(ink.begin(),ink.end(),true)!=ink.end()) {
        // GRAPH porta la penna a sinistra. Origine locale per ogni riga.
        add("GRAPH");add("SORGN");
        const int pitch=6*cs, y=underlineOffset*cs;
        for(size_t i=0;i<ink.size();) {
          if(!ink[i]){++i;continue;}
          size_t j=i+1;while(j<ink.size()&&ink[j])++j;
          add("LINE ("+std::to_string(i*pitch)+","+std::to_string(y)+")-("+
            std::to_string(j*pitch-2*cs)+","+std::to_string(y)+"),0");i=j;
        }
        add("GLCURSOR (0,0)");add("TEXT");
      }
      emitRow(s.substr(pos,visible-pos));
      pos=end;while(pos<s.size()&&s[pos]==' ')++pos;
    }
  }
  void display(bool international=false){
    // Nome cassette invariato (max 16 caratteri); LCD max 26 caratteri.
    add("CLS");add("WAIT 128");add(international?"PRINT \"NEWS RSS - NYT\"":"PRINT \"NEWS DEL FATTO QUOTIDIANO\"");add("WAIT 0");
  }
  void separator(){
    // Sempre 18 trattini grandi; nessun avanzamento extra tra gli articoli.
    size(2);text(string(18,'-'));
  }
  string finish(bool international=false){
    // Un solo avanzamento per il taglio, immediatamente dopo l'ultimo separatore.
    if(!lastSeparator)separator();
    add("LF 1");display(international);add("CHAIN \"NEWS\"");
    // Le routine condivise evitano di ripetere quattro comandi per riga.
    if(useNormal)bas+="30010 GRAPH:SORGN:GLCURSOR (0,"+std::to_string(2*compactSteps)+"):TEXT:RETURN\n";
    return bas;
  }

};
static void appendNews(Listing& b,const News& n,size_t maxDescription,unsigned color,unsigned csize,bool cycle) {
  // In modalita' colore fisso, gli avvisi usano comunque una penna diversa.
  b.add("COLOR "+std::to_string((n.status&&!cycle?color+1:color)%4));
  b.size(1);
  if(n.status) {
    b.text(n.date.empty()?"DATA/ORA NON DISP.":n.date);
    // Una riga di avanzamento piccolo prima del carattere normale.
    b.text("");
    b.size(csize);b.text(n.title);
    b.separator();return;
  }
  b.text(n.english?"THE NEW YORK TIMES - WORLD":"IL FATTO QUOTIDIANO");
  if(!n.date.empty())b.text(limit(printDate(n.date),64));
  if(n.english){
    b.text("");b.text(limit(n.title,MAX_PRINT_TITLE)); // sempre CSIZE 1, mai sottolineato
    if(!n.italianTitle.empty()){
      b.text("");b.size(csize);b.markedText(limit(n.italianTitle,MAX_PRINT_TITLE),n.annotation);
    }else if(n.annotation.people.empty())b.text("");
  }else{
    b.text("");
    b.size(csize);b.markedText(limit(n.title,MAX_PRINT_TITLE),n.annotation);
    if(maxDescription&&!n.description.empty()&&n.description!=n.title){b.text("");b.text(limit(n.description,std::min(maxDescription,size_t(1200))));}
  }
  if(!n.annotation.people.empty()) {
    b.size(1);b.text("");
    for(const auto& p:n.annotation.people)if(validPerson(p))b.text(plain(p.fullName)+": "+plain(p.description));
    b.text(""); // salto intero in CSIZE 1 dopo le note
  }
  b.separator();
}
string batchProgram(const std::vector<News>& news,size_t count,size_t maxDescription,unsigned color,unsigned csize,bool cycle) {
  Listing b(1);
  for(size_t i=0;i<std::min(count,news.size());++i){
    appendNews(b,news[i],maxDescription,color,csize,cycle);
    color=nextColor(color,cycle);
  }
  bool international=false;
  for(size_t i=0;i<std::min(count,news.size());++i)if(news[i].english)international=true;
  return b.finish(international);
}
string program(const News& n,size_t maxDescription,unsigned color,unsigned csize) {
  return batchProgram(std::vector<News>{n},1,maxDescription,color,csize,false);
}
// Le tre misure principali devono entrare in una sola riga di 18 colonne.
// Conserva il valore esatto quando possibile, accorcia prima la spaziatura
// e, se necessario, omette l'unita' (C, %, HPA sono implicite nelle etichette).
static bool primaryWeatherRow(const string& row,string& result){
  const string s=compactSpaces(row);
  for(const char* label:{"TEMPERATURA", "UMIDITA'", "UMIDITA", "PRESSIONE"}){
    const string prefix=string(label)+" ";
    if(s.compare(0,prefix.size(),prefix)!=0)continue;
    const size_t space=s.find(' ',prefix.size());
    if(space==string::npos){result=s;return true;}
    const string number=s.substr(prefix.size(),space-prefix.size());
    const string unit=s.substr(space+1);
    if(s.size()<=18){result=s;return true;}
    if(prefix.size()+number.size()+unit.size()<=18){result=prefix+number+unit;return true;}
    if(prefix.size()+number.size()<=18){result=prefix+number;return true;}
    // Solo per misure con precisione superiore a quella stampabile.
    // Il parser meteo ha gia' validato il numero e la sua unita'.
    const double v=std::strtod(number.c_str(),nullptr);
    char buf[32];
    for(int precision=3;precision>=0;--precision){
      std::snprintf(buf,sizeof buf,"%.*f",precision,v);
      const string candidate=prefix+buf;
      if(candidate.size()<=18){result=candidate;return true;}
    }
    result=s;return true;
  }
  return false;
}
static void appendWeather(Listing& b,const string& date,const std::vector<string>& rows,unsigned color){
  b.size(1);b.add("COLOR "+std::to_string(color%4));
  b.text("METEO GAZZATA");b.text(date);b.text("");
  // Prima le tre misure principali in CSIZE 2, anche con PRINT_CSIZE=1.
  for(const auto& row:rows){
    string large;
    if(primaryWeatherRow(row,large)){b.size(2);b.text(large);}
  }
  // Le misure secondarie restano piccole e ciascuna sulla propria riga.
  bool small=false;
  for(const auto& row:rows){
    string large;
    if(!primaryWeatherRow(row,large)){b.size(1);b.text(row);small=true;}
  }
  if(small)b.text(""); // conserva il salto intero dopo il blocco piccolo
  b.separator();
}
string weatherProgram(const string& date,const std::vector<string>& rows,unsigned color) {
  Listing b(1);appendWeather(b,date,rows,color);return b.finish();
}
string localDate(const std::tm* local) {
  if(!local)return "DATA/ORA NON DISP.";
  static const char* days[]={"DOM","LUN","MAR","MER","GIO","VEN","SAB"};
  char date[64];
  snprintf(date,sizeof date,"%s %02d/%02d/%04d %02d:%02d:%02d",days[local->tm_wday>=0&&local->tm_wday<=6?local->tm_wday:0],local->tm_mday,local->tm_mon+1,local->tm_year+1900,local->tm_hour,local->tm_min,local->tm_sec);
  return date;
}
string startupBatchProgram(const std::tm* local,unsigned color,unsigned csize,const std::vector<News>& alerts,bool cycle,
    const std::vector<News>& news,size_t count,size_t maxDescription,const string& weatherDate,const std::vector<string>& weatherRows) {
  Listing b(csize);b.display();b.add("COLOR "+std::to_string(color%4));b.text("--- NEWS ---");
  if(local){const auto date=localDate(local);b.text(date.substr(0,14));b.text(date.substr(15));}
  else b.text("DATA/ORA NON DISP.");
  if(!alerts.empty())color=nextColor(color,cycle); // avviso diverso dall'intestazione
  for(const auto& alert:alerts){appendNews(b,alert,0,color,csize,cycle);color=nextColor(color,cycle);}
  bool international=false;
  for(size_t i=0;i<std::min(count,news.size());++i){
    appendNews(b,news[i],maxDescription,color,csize,cycle);color=nextColor(color,cycle);
    international=international||news[i].english;
  }
  if(!weatherRows.empty())appendWeather(b,weatherDate,weatherRows,color);
  return b.finish(international);
}
string startupProgram(const std::tm* local,unsigned color,unsigned csize,const std::vector<News>& alerts,bool cycle) {
  return startupBatchProgram(local,color,csize,alerts,cycle,{},0,0,"",{});
}
string startupProgram(const std::tm& local,unsigned color,unsigned csize) {
  return startupProgram(&local,color,csize,{},true);
}
}
