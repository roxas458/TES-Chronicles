#include "world/Regions.hpp"
#include <fstream>
namespace chronicles {
void Regions::advanceInactive(const std::string& directory,int minute){
 for(int i=0;i<4;++i){if(i==current||!visited[i])continue;Tilemap m;std::ifstream in(directory+regionFiles[i]);if(m.load(in))populations[i].advance(m,(minute-populations[i].minute+1440)%1440);}
}
bool Regions::write(std::ostream& out,const Population& active)const{
 out<<"REGIONS 1 "<<current<<'\n';for(int i=0;i<4;++i){bool present=i==current||visited[i];out<<present<<'\n';if(present&&!(i==current?active:populations[i]).write(out))return false;}return bool(out);
}
bool Regions::read(std::istream& in,const std::string& directory){
 Regions t;std::string tag;int version;if(!(in>>tag>>version>>t.current)||tag!="REGIONS"||version!=1||t.current<0||t.current>=4)return false;
 for(int i=0;i<4;++i){if(!(in>>t.visited[i]))return false;if(t.visited[i]){Tilemap m;std::ifstream f(directory+regionFiles[i]);if(!m.load(f)||!t.populations[i].read(in,m))return false;}}
 if(!t.visited[t.current])return false;*this=std::move(t);return true;
}

bool Regions::enter(int id,const std::string& directory,Tilemap& map,Population& population){
 if(id<0||id>=4)return false;
 Tilemap next;std::ifstream in(directory+regionFiles[id]);if(!next.load(in)||next.blocked(80,80))return false;
 populations[current]=population;visited[current]=true;
 if(!visited[id]){populations[id].initialize(next);populations[id].minute=population.minute;}
 map=std::move(next);population=populations[id];current=id;visited[id]=true;return true;
}
}
