#pragma once
#include "rpg/Inventory.hpp"
#include "rpg/Character.hpp"
#include <array>
#include <iosfwd>
namespace lost_dwemer {
struct Technology {
 std::array<int,3> tones{}; bool unlocked=false; int automaton=0; int enchantment=0;
 bool tune(unsigned index);
 bool brew(chronicles::Inventory&,chronicles::Character&);
 bool enchant(chronicles::Inventory&);
 bool write(std::ostream&)const;
 bool read(std::istream&,const chronicles::ItemCatalog&);
};
}
