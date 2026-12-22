#include "content/Dialogue.hpp"
#include "content/Pack.hpp"
#include <charconv>
#include <sstream>
#include <unordered_set>
namespace chronicles {
static bool integer(std::string s,int& v){auto [p,e]=std::from_chars(s.data(),s.data()+s.size(),v);return e==std::errc{}&&p==s.data()+s.size()&&v>=-100000&&v<=100000;}
bool Dialogue::load(std::istream& in){
 std::vector<DialogueOption> out;std::unordered_set<std::string> ids;std::string line;
 while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty()||line[0]=='#')continue;auto f=splitFields(line);
  if(f.size()!=4||!validId(f[0])||!ids.insert(f[0]).second||f[1].empty()||f[1].size()>100||out.size()>=128)return false;
  DialogueOption o;o.id=f[0];o.label=f[1];std::istringstream cond(f[2]),effects(f[3]);std::string token;
  while(cond>>token){auto pos=token.find(">=");bool exact=pos==std::string::npos;if(exact)pos=token.find("==");if(pos==std::string::npos)return false;Predicate p{token.substr(0,pos),exact,0};if(!validId(p.key)||!integer(token.substr(pos+2),p.value))return false;o.conditions.push_back(p);}
  while(effects>>token){auto pos=token.find('=');if(pos==std::string::npos)return false;Change c{token.substr(0,pos),0};if(!validId(c.key)||!integer(token.substr(pos+1),c.value))return false;o.changes.push_back(c);}
  out.push_back(std::move(o));
 }
 if(out.empty()||in.bad())return false;options_=std::move(out);return true;
}
bool Dialogue::available(const std::string& id,const Variables& v)const{
 for(const auto& o:options_)if(o.id==id){for(auto& p:o.conditions){auto it=v.find(p.key);int value=it==v.end()?0:it->second;if(p.exact?value!=p.value:value<p.value)return false;}return true;}return false;
}
bool Dialogue::apply(const std::string& id,Variables& v)const{if(!available(id,v))return false;for(auto& o:options_)if(o.id==id){for(auto& c:o.changes)v[c.key]=c.value;return true;}return false;}
bool writeVariables(std::ostream& out,const Variables& v){out<<"VARIABLES 1 "<<v.size()<<'\n';for(auto& [key,value]:v)out<<key<<' '<<value<<'\n';return bool(out);}
bool readVariables(std::istream& in,Variables& v){Variables tmp;std::string tag,key;int version,value;std::size_t n;if(!(in>>tag>>version>>n)||tag!="VARIABLES"||version!=1||n>256)return false;
 for(std::size_t i=0;i<n;++i){if(!(in>>key>>value)||!validId(key)||value< -100000||value>100000||!tmp.emplace(key,value).second)return false;}v=std::move(tmp);return true;}
}
