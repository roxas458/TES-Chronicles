#include "rpg/Magic.hpp"
#include <algorithm>
namespace chronicles {
bool Magic::cast(Character& c,Spell s){
 int i=int(s); if(i<0||i>=3)return false;
 constexpr float costs[]={12,8,15};if(c.magicka<costs[i])return false;
 if(s==Spell::Restoration)c.health=std::min(c.endurance*2.f,c.health+20);
 if(s==Spell::Mysticism)insight=300;
 if(s==Spell::Alteration)ward=300;
 c.magicka-=costs[i];c.practice(2,2);return true;
}
void Magic::tick(){if(ward>0)--ward;if(insight>0)--insight;}
}
