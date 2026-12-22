#include "Technology.hpp"
#include <istream>
#include <ostream>
#include <algorithm>
namespace lost_dwemer {
bool Technology::tune(unsigned i){if(i>=tones.size()||unlocked)return false;tones[i]=(tones[i]+1)%4;unlocked=tones==std::array<int,3>{1,3,2};if(unlocked)automaton=1;return true;}
bool Technology::brew(chronicles::Inventory& bag,chronicles::Character& c){if(c.health>=c.endurance*2.f||!bag.remove(chronicles::Item::Gear,1))return false;c.health=std::min(c.endurance*2.f,c.health+15);c.practice(1,2);return true;}
bool Technology::enchant(chronicles::Inventory& bag){if(enchantment||bag.equipped[1]<0||!bag.remove(chronicles::Item::Gear,2))return false;enchantment=bag.equipped[1]+1;return true;}
bool Technology::write(std::ostream& out)const{out<<"TECH 1 "<<tones[0]<<' '<<tones[1]<<' '<<tones[2]<<' '<<unlocked<<' '<<automaton<<' '<<enchantment<<'\n';return bool(out);}
bool Technology::read(std::istream& in,const chronicles::ItemCatalog& catalog){Technology t;std::string tag;int v;if(!(in>>tag>>v>>t.tones[0]>>t.tones[1]>>t.tones[2]>>t.unlocked>>t.automaton>>t.enchantment)||tag!="TECH"||v!=1)return false;for(int x:t.tones)if(x<0||x>3)return false;if(t.unlocked!=(t.tones==std::array<int,3>{1,3,2})||t.automaton!=int(t.unlocked)||t.enchantment<0||std::size_t(t.enchantment)>catalog.size()||(t.enchantment&&catalog[t.enchantment-1].slot!=1))return false;*this=t;return true;}
}
