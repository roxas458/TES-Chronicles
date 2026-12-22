#include "content/Pack.hpp"
#include "world/Tilemap.hpp"
#include <fstream>
#include <charconv>
#include <unordered_set>
namespace chronicles {
bool validId(const std::string& s){return !s.empty()&&s.size()<=64&&s.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")==std::string::npos;}
std::vector<std::string> splitFields(const std::string& input){
 std::vector<std::string> out;std::size_t from=0;
 for(;;){auto to=input.find('|',from);out.push_back(input.substr(from,to==std::string::npos?to:to-from));if(to==std::string::npos)break;from=to+1;}
 return out;
}
static bool number(const std::string& s,int& v){auto [p,e]=std::from_chars(s.data(),s.data()+s.size(),v);return e==std::errc{}&&p==s.data()+s.size();}
static bool display(const std::string& s){return !s.empty()&&s.size()<=120&&s.find_first_of("\r\n\t")==std::string::npos;}
static bool line(std::istream& f,std::string& s){if(!std::getline(f,s))return false;if(!s.empty()&&s.back()=='\r')s.pop_back();return true;}
bool readCatalog(std::istream& in,ItemCatalog& out){
 ItemCatalog tmp;std::unordered_set<std::string> ids;std::string s;
 while(line(in,s)){if(s.empty()||s[0]=='#')continue;auto p=splitFields(s);
  ItemDefinition d;
  if(p.size()!=5||!validId(p[0])||!display(p[1])||!number(p[2],d.weight)||!number(p[3],d.price)||!number(p[4],d.slot)||d.weight<0||d.weight>1000||d.price<0||d.price>10000||d.slot< -1||d.slot>1||tmp.size()>=256||!ids.insert(p[0]).second)return false;
  d.id=p[0];d.name=p[1];tmp.push_back(std::move(d));
 }
 if(tmp.empty()||in.bad()||tmp[0].weight!=0||tmp[0].slot!=-1||tmp[0].price!=1)return false;
 out=std::move(tmp);return true;
}
bool Pack::load(const std::filesystem::path& directory,std::string& error){
 Pack p;p.root=directory;
 std::ifstream manifest(directory/"game.txt");std::string s;
 if(!line(manifest,s)||s!="CHRONICLES_PACK 1"||!line(manifest,p.id)||!validId(p.id)||!line(manifest,p.title)||!display(p.title)){error="Invalid game.txt";return false;}
 std::ifstream regionsFile(directory/"regions.txt");std::unordered_set<std::string> ids;
 while(line(regionsFile,s)){if(s.empty()||s[0]=='#')continue;auto f=splitFields(s);int x,y;
  if(f.size()!=6||!validId(f[0])||!display(f[1])||f[2].size()<5||f[2].substr(f[2].size()-4)!=".map"||!validId(f[2].substr(0,f[2].size()-4))||!validId(f[3])||!number(f[4],x)||!number(f[5],y)||x<0||y<0||x>8192||y>8192||!ids.insert(f[0]).second||p.regions.size()>=64){error="Invalid regions.txt";return false;}
  Tilemap map;std::ifstream m(directory/f[2]);if(!map.load(m)||map.blocked(float(x),float(y))){error="Invalid map or spawn: "+f[2];return false;}
  p.regions.push_back({f[0],f[1],f[2],f[3],{float(x),float(y)}});
 }
 if(p.regions.empty()||regionsFile.bad()){error="No regions";return false;}
 std::ifstream npcs(directory/"citizens.txt");while(line(npcs,s)){if(s.empty()||s[0]=='#')continue;auto f=splitFields(s);
  if((f.size()!=3&&f.size()!=4)||!display(f[0])||!display(f[1])||!display(f[2])||(f.size()==4&&!ids.contains(f[3]))||p.citizens.size()>=128){error="Invalid citizens.txt";return false;}
  p.citizens.push_back({f[0],f[1],f[2],f.size()==4?f[3]:""});
 }
 if(!npcs.eof()||npcs.bad()){error="Cannot read citizens.txt";return false;}
 ItemCatalog items;std::ifstream i(directory/"items.txt");if(!readCatalog(i,items)){error="Invalid items.txt";return false;}
 p.items=std::make_shared<const ItemCatalog>(std::move(items));
 *this=std::move(p);error.clear();return true;
}
std::vector<CitizenDef> Pack::roster(const std::string& region)const{std::vector<CitizenDef> out;for(auto& c:citizens)if(c.region.empty()||c.region==region)out.push_back(c);return out;}
}
