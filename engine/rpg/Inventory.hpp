#pragma once
#include <array>
#include <iosfwd>
namespace chronicles {
enum class Item { Coin, Robe, Armor, Blade, Tool, Gear, Count };
struct ItemDef { const char* name; int weight; int price; int slot; };
inline constexpr std::array<ItemDef,6> catalog{{{"Resdayn coin",0,1,-1},{"Linen robe",2,12,0},{"Dwemer armor",15,90,0},{"Bronze blade",5,35,1},{"Artisan tool",3,20,1},{"Brass gear",1,5,-1}}};
struct Inventory {
 std::array<int,6> counts{};
 std::array<int,2> equipped{-1,-1};
 int capacity=60;
 int weight() const;
 bool add(Item,int);
 bool remove(Item,int);
 bool equip(Item);
};
bool transfer(Inventory&,Inventory&,Item,int);
bool purchase(Inventory& buyer,Inventory& seller,Item,int);
bool writeInventory(std::ostream&,const Inventory&);
bool readInventory(std::istream&,Inventory&);
}
