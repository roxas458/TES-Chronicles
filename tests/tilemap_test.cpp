#include "world/Tilemap.hpp"
#include <sstream>
int main(){
 chronicles::Tilemap map;
 std::istringstream good("#####\n#...#\n#####\n");
 if(!map.load(good)||map.width()!=5||map.height()!=3)return 1;
 if(map.blocked(48,48)||!map.blocked(33,48)||!map.blocked(-10,48))return 2;
 std::istringstream bad("##\n#\n");
 if(map.load(bad)||map.width()!=5)return 3;
 return 0;
}
