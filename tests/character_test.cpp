#include "rpg/Character.hpp"
#include <sstream>
int main(){
 chronicles::Character c;c.initialize();
 if(c.intelligence!=50||c.skill[3]!=20)return 1;
 c.practice(0,10);if(c.skill[0]!=6)return 2;
 std::stringstream s;if(!chronicles::save(s,c,80,90))return 3;
 chronicles::Character d;float x=0,y=0;
 if(!chronicles::load(s,d,x,y)||x!=80||y!=90||d.skill!=c.skill)return 4;
 std::istringstream bad("TESCHRONICLES 99");if(chronicles::load(bad,d,x,y))return 5;
 return 0;
}
