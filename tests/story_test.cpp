#include "rpg/Story.hpp"
#include <sstream>
int main(){chronicles::Story s;std::istringstream q("A|B\nC|D\n");if(!s.load(q)||s.choose(3,true,0)||!s.choose(2,false,0)||s.allegiance!=-1||s.choose(3,false,0)||!s.choose(3,true,0)||!s.choose(4,false,2)||s.choose(4,false,2))return 1;std::stringstream out;s.write(out);chronicles::Story t;if(!t.read(out)||t.stage!=2||!t.sideDone)return 2;return 0;}
