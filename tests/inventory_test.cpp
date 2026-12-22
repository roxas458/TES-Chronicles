#include "rpg/Inventory.hpp"
#include <sstream>
using namespace chronicles;
int main(){Inventory a,b;if(!a.add(Item::Coin,100)||!b.add(Item::Armor,1))return 1;if(!purchase(a,b,Item::Armor,1)||a.counts[0]!=10||b.counts[0]!=90)return 2;if(!a.equip(Item::Armor))return 3;if(a.add(Item::Armor,4))return 4;std::stringstream s;if(!writeInventory(s,a))return 5;Inventory c;if(!readInventory(s,c)||c.equipped!=a.equipped)return 6;if(!transfer(a,b,Item::Armor,1)||a.equipped[0]!=-1)return 7;return 0;}
