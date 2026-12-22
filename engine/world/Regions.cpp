#include "world/Regions.hpp"
#include <fstream>
namespace chronicles {
bool Regions::enter(int id,const std::string& directory,Tilemap& map,Population& population){
 if(id<0||id>=4)return false;
 Tilemap next;std::ifstream in(directory+regionFiles[id]);if(!next.load(in)||next.blocked(80,80))return false;
 populations[current]=population;visited[current]=true;
 if(!visited[id]){populations[id].initialize(next);populations[id].minute=population.minute;}
 map=std::move(next);population=populations[id];current=id;visited[id]=true;return true;
}
}
