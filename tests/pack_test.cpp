#include "content/Pack.hpp"
#include "world/RuntimeWorld.hpp"
#include <sstream>
int main(int argc,char** argv){
 using namespace chronicles;if(argc<3)return 1;Pack a,b;std::string e;
 if(!a.load(argv[1],e)||!b.load(argv[2],e)||a.id==b.id||a.regions.size()!=4||b.regions.size()!=2||a.items->size()==b.items->size())return 2;
 RuntimeWorld w;if(!w.initialize(b,e))return 3;
 auto p=b.regions[0].spawn;w.active().chest.add(2,1);w.active().population.greet(1);w.advance(120);
 if(w.region(1).population.minute!=600||!w.enter(1,p)||w.active().chest.count(2)!=0)return 4;
 w.active().ground.add(3,3);std::stringstream s;if(!w.write(s))return 5;
 RuntimeWorld r;if(!r.initialize(b,e)||!r.read(s)||r.activeIndex()!=1||r.time()!=600||r.active().ground.count(3)!=3)return 6;
 if(!r.enter(0,p)||r.active().chest.count(2)!=1||r.active().population.reputation!=1)return 7;
 Inventory bag(b.items),merchant(b.items);if(!bag.add(0,20)||!merchant.add(2,1)||!purchase(bag,merchant,2,1)||bag.count(0)!=5||!bag.equip(2))return 8;
 std::stringstream inv;writeInventory(inv,bag);Inventory restored(b.items);if(!readInventory(inv,restored)||restored.equipped[1]!=2)return 9;
 std::istringstream dup("token|Token|0|1|-1\ntoken|Duplicate|1|2|0\n");ItemCatalog catalog;if(readCatalog(dup,catalog))return 10;
 std::stringstream snapshot;w.write(snapshot);RuntimeWorld other;if(!other.initialize(a,e)||other.read(snapshot)||other.activeIndex()!=0)return 11;
 return 0;
}
