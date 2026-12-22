#pragma once
#include "content/Pack.hpp"
#include <array>
#include <iosfwd>
namespace chronicles {
// Legacy Lost Dwemer item indexes. New content should use its own stable IDs.
enum class Item { Coin, Robe, Armor, Blade, Tool, Gear, Count };
struct ItemDef { const char* name; int weight; int price; int slot; };
inline constexpr std::array<ItemDef,6> catalog{{{"Resdayn coin",0,1,-1},{"Linen robe",2,12,0},{"Dwemer armor",15,90,0},{"Bronze blade",5,35,1},{"Artisan tool",3,20,1},{"Brass gear",1,5,-1}}};
std::shared_ptr<const ItemCatalog> defaultCatalog();
struct Inventory {
 std::shared_ptr<const ItemCatalog> definitions;
 std::vector<int> counts;
 std::array<int,2> equipped{-1,-1};
 int capacity=60;
 explicit Inventory(std::shared_ptr<const ItemCatalog> defs=defaultCatalog());
 int index(const std::string& id)const;
 int count(int i)const{return i>=0&&i<int(counts.size())?counts[i]:0;}
 int weight() const;
 bool add(int,int); bool remove(int,int); bool equip(int);
 bool add(Item i,int n){return add(int(i),n);}
 bool remove(Item i,int n){return remove(int(i),n);}
 bool equip(Item i){return equip(int(i));}
};
bool transfer(Inventory&,Inventory&,int,int);
bool purchase(Inventory& buyer,Inventory& seller,int,int);
inline bool transfer(Inventory&a,Inventory&b,Item i,int n){return transfer(a,b,int(i),n);}
inline bool purchase(Inventory&a,Inventory&b,Item i,int n){return purchase(a,b,int(i),n);}
bool writeInventory(std::ostream&,const Inventory&);
bool readInventory(std::istream&,Inventory&);
}
