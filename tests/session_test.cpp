#include "Session.hpp"
#include <sstream>
int main(int argc,char** argv){
 using namespace chronicles;using lost_dwemer::Session;if(argc<2)return 1;Pack p;std::string e;Character c;c.name="Arin";Session s;
 if(!p.load(argv[1],e)||!s.initialize(p,c,e))return 2;
 if(!s.choose(0)||s.choose(1)||s.choose(2))return 3;
 for(int i=0;i<1;++i)s.tech().tune(0);for(int i=0;i<3;++i)s.tech().tune(1);for(int i=0;i<2;++i)s.tech().tune(2);
 if(!s.tech().unlocked||!s.choose(2))return 4;
 auto& a=s.world.active().actor;a.vitality=0;a.rewarded=true;
 s.world.active().chest.remove(Item::Gear,1);s.world.active().ground.add(Item::Tool,1);
 s.magic.cast(s.character,Spell::Alteration);
 auto start=s.world.time();for(int i=0;i<120;++i)s.step({},false);
 if(s.world.time()!=start+1||s.world.region(3).population.minute!=int(s.world.time()%1440))return 5;
 if(!s.travel(1)||s.tech().unlocked||s.world.active().ground.count(int(Item::Tool))!=0||!s.world.active().actor.active())return 6;
 s.world.active().chest.remove(Item::Gear,2);s.player={100,80};
 std::stringstream ss;if(!s.write(ss))return 7;Session restored;if(!restored.initialize(p,c,e)||!restored.read(ss)||restored.world.activeIndex()!=1||restored.player.x!=100||restored.magic.ward!=s.magic.ward||restored.story.at("stage")!=2)return 8;
 if(!restored.travel(0)||!restored.tech().unlocked||restored.world.active().actor.active()||restored.world.active().chest.count(int(Item::Gear))!=3||restored.world.active().ground.count(int(Item::Tool))!=1)return 9;
 std::stringstream bad;restored.write(bad);auto payload=bad.str();payload.resize(payload.size()/2);std::istringstream in(payload);
 if(restored.read(in)||restored.world.activeIndex()!=0||restored.story.at("stage")!=2)return 10;
 return 0;
}
