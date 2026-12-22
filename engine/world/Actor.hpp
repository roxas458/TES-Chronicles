#pragma once
#include "world/Population.hpp"
#include "rpg/Character.hpp"
#include "rpg/Inventory.hpp"
#include "rpg/Magic.hpp"
#include <iosfwd>
namespace chronicles {
struct Actor {
 Cell position{8,3}; int vitality=40; int cooldown=0; bool rewarded=false;
 bool active()const{return vitality>0;}
 void advance(const Tilemap&,Cell player);
 bool encounter(Character&,const Inventory&);
 bool contact(Character&,const Magic&);
 bool reward(Inventory&);
 bool write(std::ostream&)const;
 bool read(std::istream&,const Tilemap&);
};
}
