#include "world/Actor.hpp"
int main(){using namespace chronicles;Actor a;Character c;c.initialize();Inventory bag;Magic m;if(!a.contact(c,m)||c.health!=76||a.contact(c,m))return 1;while(a.active())if(!a.encounter(c,bag))return 2;if(!a.reward(bag)||a.reward(bag)||bag.counts[int(Item::Gear)]!=2)return 3;return 0;}
