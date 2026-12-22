#include "world/Population.hpp"
#include <sstream>
using namespace chronicles;
int main(){Tilemap m;std::istringstream map("#####\n#...#\n#.#.#\n#...#\n#####\n");if(!m.load(map))return 1;auto p=findPath(m,{1,2},{3,2});if(p.size()!=4||p.back()!=Cell{3,2})return 2;Population pop;pop.initialize(m);pop.advance(m,60);if(pop.minute!=540||pop.citizens.size()!=12)return 3;pop.greet(1);pop.greet(1);if(pop.reputation!=1)return 4;std::stringstream s;pop.write(s);Population restored;if(!restored.read(s,m)||restored.minute!=540||restored.reputation!=1)return 5;return 0;}
