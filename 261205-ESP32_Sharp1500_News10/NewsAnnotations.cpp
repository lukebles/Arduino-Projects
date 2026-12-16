#include "NewsAnnotations.h"
#include "NewsBasic.h"
#include <algorithm>
#include <cctype>
#include <sstream>
namespace NewsBasic {
static bool word(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c=='_'; }
static bool findNormalized(const std::string& t,const std::string& v,Span& result) {
  if(v.empty())return false;
  for(size_t p=t.find(v);p!=std::string::npos;p=t.find(v,p+1)) {
    size_t e=p+v.size();
    if((p==0||!word(t[p-1]))&&(e==t.size()||!word(t[e]))) {result={p,e};return true;}
  }
  return false;
}
bool literalSpan(const std::string& title,const std::string& value,Span& result) {
  return findNormalized(title,plain(value),result);
}
static size_t words(const std::string& s) {std::istringstream in(s);std::string v;size_t n=0;while(in>>v)++n;return n;}
bool validPerson(const Person& p) {
  return !plain(p.name).empty() && !plain(p.fullName).empty() && !plain(p.description).empty() &&
    p.name.size()<=100 && p.fullName.size()<=100 && p.description.size()<=150 && words(p.description)<=10;
}
bool PersonCache::remember(const Person& p) {
  if(!capacity||!validPerson(p))return false;
  // Una chiave e' una forma del nome + identita'; gli omonimi rimangono distinti.
  for(auto it=data.begin();it!=data.end();++it) {
    if(plain(it->name)==plain(p.name)&&plain(it->fullName)==plain(p.fullName)) {
      if(it->description==p.description)return false;
      data.erase(it);break;
    }
  }
  data.push_back(p);if(data.size()>capacity)data.erase(data.begin());return true;
}
std::vector<Person> PersonCache::lookup(const std::string& title) const {
  std::vector<Person> out;std::vector<Span> spans;
  struct Candidate {Person p;Span s;};std::vector<Candidate> candidates;
  for(auto it=data.rbegin();it!=data.rend();++it) {
    const auto& p=*it;
    for(const auto& alias:{p.fullName,p.name}) {
      Span s;if(!literalSpan(title,alias,s))continue;
      bool ambiguous=false;
      for(const auto& q:data)if(plain(q.fullName)!=plain(p.fullName) &&
          (plain(q.name)==plain(alias)||plain(q.fullName)==plain(alias))) {ambiguous=true;break;}
      if(!ambiguous)candidates.push_back({{alias,p.fullName,p.description},s});
    }
  }
  std::stable_sort(candidates.begin(),candidates.end(),[](const Candidate& a,const Candidate& b){return a.s.end-a.s.start>b.s.end-b.s.start;});
  for(const auto& c:candidates) {
    bool overlap=false;for(const auto& s:spans)if(c.s.start<s.end&&s.start<c.s.end)overlap=true;
    if(overlap)continue;
    bool duplicate=false;for(const auto& p:out)if(plain(p.fullName)==plain(c.p.fullName))duplicate=true;
    if(!duplicate){out.push_back(c.p);spans.push_back(c.s);}
  }
  std::vector<size_t> order(out.size());for(size_t i=0;i<order.size();++i)order[i]=i;
  std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return spans[a].start<spans[b].start;});
  std::vector<Person> sorted;for(size_t i:order)sorted.push_back(out[i]);return sorted;
}
void mergeAnnotation(const std::string& title,Annotation& dest,const Annotation& incoming,PersonCache& cache) {
  for(const auto& w:incoming.keywords) {
    Span s;if(dest.keywords.size()>=3)break;
    if(words(w)!=1||!literalSpan(title,w,s))continue;
    bool duplicate=false;for(const auto& x:dest.keywords)if(plain(x)==plain(w))duplicate=true;
    if(!duplicate)dest.keywords.push_back(w);
  }
  for(const auto& p:incoming.people) {
    Span s;if(!validPerson(p)||!literalSpan(title,p.name,s))continue;
    // La IA puo' correggere un omonimo individuato dalla cache.
    dest.people.erase(std::remove_if(dest.people.begin(),dest.people.end(),[&](const Person& q){
      Span t;return plain(q.fullName)==plain(p.fullName)||(literalSpan(title,q.name,t)&&s.start<t.end&&t.start<s.end);
    }),dest.people.end());
    cache.remember(p);
    if(dest.people.size()<12)dest.people.push_back(p);
  }
  std::stable_sort(dest.people.begin(),dest.people.end(),[&](const Person& a,const Person& b){Span s{},t{};literalSpan(title,a.name,s);literalSpan(title,b.name,t);return s.start<t.start;});
}
}
