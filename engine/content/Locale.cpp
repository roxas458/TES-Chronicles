#include "content/Locale.hpp"
#include "content/Pack.hpp"
namespace chronicles {
bool Locale::load(std::istream& in){
 std::map<std::string,std::string> values;std::string line;
 while(std::getline(in,line)){
  if(!line.empty()&&line.back()=='\r')line.pop_back();
  if(line.empty()||line[0]=='#')continue;
  auto p=line.find('=');if(p==std::string::npos||!validId(line.substr(0,p))||p+1==line.size()||line.size()>256||values.size()>=2048||!values.emplace(line.substr(0,p),line.substr(p+1)).second)return false;
 }
 if(values.empty()||in.bad())return false;
 strings_=std::move(values);return true;
}
std::string Locale::get(const std::string& id,const std::string& fallback)const{auto i=strings_.find(id);return i==strings_.end()?fallback:i->second;}
}
