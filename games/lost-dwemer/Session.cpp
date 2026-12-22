#include "Session.hpp"
#include <fstream>
#include <iomanip>
#include <cmath>
namespace lost_dwemer {
using namespace chronicles;
bool Session::initialize(const Pack& pack,const Character& created,std::string& error){
 Session s;
 if(!s.world.initialize(pack,error))return false;
 // The legacy Lost Dwemer spell/technology code uses the first six items by index.
 const char* ids[]={"coin","robe","armor","blade","tool","gear"};
 if(pack.items->size()<6){error="Missing Lost Dwemer item definitions";return false;}
 for(int i=0;i<6;++i)if((*pack.items)[i].id!=ids[i]){error="Lost Dwemer item index mismatch";return false;}
 std::ifstream choices(pack.root/"choices.txt");if(!s.dialogue.load(choices)){error="Invalid choices.txt";return false;}
 s.character=created;s.character.initialize();s.bag=Inventory(pack.items);s.bag.add(Item::Coin,100);s.bag.add(Item::Robe,1);
 for(std::size_t i=0;i<s.world.count();++i){auto& r=s.world.region(i);r.chest.add(Item::Gear,i==0?4:2);r.merchant.add(Item::Armor,1);r.merchant.add(Item::Tool,2);r.merchant.add(Item::Blade,1);r.merchant.add(Item::Coin,300);}
 s.player=pack.regions[0].spawn;s.technologies.resize(s.world.count());*this=std::move(s);return true;
}
bool Session::travel(std::size_t region){if(character.health<=0||region>=world.count())return false;if(!world.enter(region,player))return false;moving=false;return true;}
bool Session::near(float x,float y,float range)const{return std::hypot(player.x-x,player.y-y)<range;}
void Session::step(Vec2 input,bool allowMotion){
 magic.tick();if(attackCooldown>0)--attackCooldown;
 auto& r=world.active();
 if(++actorTicks>=60){actorTicks=0;r.actor.advance(r.map,{int(player.x/32),int(player.y/32)});if(near(r.actor.position.x*32.f+16,r.actor.position.y*32.f+16,40))r.actor.contact(character,magic);}
 if(++minuteTicks>=120){minuteTicks=0;world.advance(1);}
 moving=false;if(character.health<=0)return;
 if(allowMotion){Vec2 p=moveWithCollision(r.map,player,input,120.f,1.f/60);moving=p.x!=player.x||p.y!=player.y;player=p;
  if(moving)facing=std::abs(input.x)>std::abs(input.y)?(input.x>0?1:3):(input.y>0?2:0);
 }
 character.tick(1.f/60,moving);
}
Variables Session::conditions()const{
 auto v=story;v["resonance"]=technologies[0].unlocked?1:0;v["gears"]=bag.count(int(Item::Gear));return v;
}
bool Session::choose(std::size_t option){
 if(option>=dialogue.options().size()||character.health<=0)return false;auto next=conditions();auto id=dialogue.options()[option].id;
 if(!dialogue.apply(id,next))return false;
 Inventory b=bag;if(id=="delivery"&&(!b.remove(Item::Gear,2)||!b.add(Item::Coin,10)))return false;
 next.erase("resonance");next.erase("gears");story=std::move(next);bag=std::move(b);
 auto& rep=world.active().population.reputation;rep=std::min(rep+2,100);return true;
}
bool Session::write(std::ostream& out)const{
 out<<"CHRONICLES_SESSION 2 "<<world.pack().id<<'\n'<<std::setprecision(9);
 if(!chronicles::save(out,character,player.x,player.y))return false;out<<'\n';
 if(!writeInventory(out,bag)||!world.write(out)||!writeVariables(out,story))return false;
 out<<"SESSION_STATE 1 "<<facing<<' '<<actorTicks<<' '<<minuteTicks<<' '<<attackCooldown<<' '<<magic.ward<<' '<<magic.insight<<'\n';
 out<<"TECHNOLOGIES 1 "<<technologies.size()<<'\n';
 for(std::size_t i=0;i<technologies.size();++i){out<<world.pack().regions[i].id<<' ';if(!technologies[i].write(out))return false;}
 out<<"END\n";return bool(out);
}
bool Session::read(std::istream& in){
 Session s=*this;std::string tag,id;int version;
 if(!(in>>tag>>version>>id)||tag!="CHRONICLES_SESSION"||version!=2||id!=world.pack().id)return false;
 if(!chronicles::load(in,s.character,s.player.x,s.player.y)||!readInventory(in,s.bag)||!s.world.read(in)||!readVariables(in,s.story)||s.world.active().map.blocked(s.player.x,s.player.y))return false;
 if(s.story.size()!=3||!s.story.contains("stage")||!s.story.contains("allegiance")||!s.story.contains("side"))return false;
 int stage=s.story["stage"],a=s.story["allegiance"],side=s.story["side"];if(stage<0||stage>2||a< -1||a>1||(stage==0)!=(a==0)||side<0||side>1)return false;
 if(!(in>>tag>>version>>s.facing>>s.actorTicks>>s.minuteTicks>>s.attackCooldown>>s.magic.ward>>s.magic.insight)||tag!="SESSION_STATE"||version!=1||s.facing<0||s.facing>3||s.actorTicks>=60||s.minuteTicks>=120||s.attackCooldown>30||s.magic.ward<0||s.magic.ward>300||s.magic.insight<0||s.magic.insight>300)return false;
 std::size_t n;if(!(in>>tag>>version>>n)||tag!="TECHNOLOGIES"||version!=1||n!=s.technologies.size())return false;
 std::vector<bool> seen(n);
 for(std::size_t k=0;k<n;++k){if(!(in>>id))return false;std::size_t i=0;while(i<n&&s.world.pack().regions[i].id!=id)++i;if(i==n||seen[i]||!s.technologies[i].read(in))return false;seen[i]=true;}
 if(!(in>>tag)||tag!="END")return false;in>>std::ws;if(!in.eof())return false;
 s.moving=false;*this=std::move(s);return true;
}
bool Session::save(const std::filesystem::path& path,std::string& error)const{return writeSave(path,[&](std::ostream& out){return write(out);},error);}
bool Session::load(const std::filesystem::path& path,std::string& error){return readSave(path,[&](std::istream& in){return read(in);},error);}
}
