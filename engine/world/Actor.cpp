#include "world/Actor.hpp"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>
namespace chronicles {
void Actor::advance(const Tilemap& map,Cell player){
 if(!active())return;
 if(cooldown>0)--cooldown;
 int distance=std::abs(position.x-player.x)+std::abs(position.y-player.y);
 if(distance>6||distance<=1)return;
 auto route=findPath(map,position,player);
 if(route.size()>1)position=route.front();
}
bool Actor::encounter(Character& c,const Inventory& bag){
 if(!active()||c.health<=0)return false;
 int bonus=bag.equipped[1]>=0?4:0;
 vitality=std::max(0,vitality-(5+c.strength/10+bonus));
 c.practice(0,1);return true;
}
bool Actor::contact(Character& c,const Magic& m){
 if(!active()||cooldown||c.health<=0)return false;
 c.health=std::max(0.f,c.health-(m.ward?1.f:4.f));cooldown=3;return true;
}
bool Actor::reward(Inventory& bag){if(active()||rewarded||!bag.add(Item::Gear,2))return false;rewarded=true;return true;}
bool Actor::write(std::ostream& out)const{out<<"ACTOR 1 "<<position.x<<' '<<position.y<<' '<<vitality<<' '<<cooldown<<' '<<rewarded<<'\n';return bool(out);}
bool Actor::read(std::istream& in,const Tilemap& map){Actor a;std::string tag;int v;if(!(in>>tag>>v>>a.position.x>>a.position.y>>a.vitality>>a.cooldown>>a.rewarded)||tag!="ACTOR"||v!=1||a.position.x<0||a.position.y<0||a.position.x>=map.width()||a.position.y>=map.height()||map.blocked(a.position.x*32.f+16,a.position.y*32.f+16)||a.vitality<0||a.vitality>40||a.cooldown<0||a.cooldown>3||(a.rewarded&&a.active()))return false;*this=a;return true;}
}
