#include "Session.hpp"
#include <fstream>
#include <iomanip>
#include <cmath>
namespace lost_dwemer {
using namespace chronicles;
namespace {
struct Stock { const char* region; bool chest; const char* item; int quantity; };
// Merchants carry regional goods; neither quest requires paying for its materials.
constexpr Stock stock[]={
 {"complex",false,"artisan_hammer",2},{"complex",false,"scholar_robe",1},
 {"city",false,"bronze_mail",2},{"city",false,"survey_rod",2},{"city",false,"copper_ingot",3},
 {"settlement",false,"ash_cloak",2},{"settlement",false,"linen_roll",4},{"settlement",false,"scrib_root",4},
 {"mountain",false,"ash_salt",3},{"mountain",false,"quartz",3},
 {"siphon",true,"copper_ingot",1},{"siphon",true,"resonance_crystal",1},{"siphon",false,"resonance_crystal",2},
 {"archive",true,"ash_salt",1},{"archive",false,"archive_tablet",2},
};
bool validStory(const Variables& v){
 for(auto key:{"stage","allegiance","side","survey","well","ending"})if(!v.contains(key))return false;
 if(v.size()!=6)return false;
 for(auto flag:{"side","survey","well"})if(v.at(flag)<0||v.at(flag)>1)return false;
 int stage=v.at("stage"),a=v.at("allegiance"),end=v.at("ending");
 return stage>=0&&stage<=4&&a>=-1&&a<=1&&(stage==0)==(a==0)&&end>=0&&end<=3&&
        (stage==4)==(end!=0)&&(end!=1||a==1)&&(end!=2||a==-1)&&(end!=3||(v.at("survey")&&v.at("well")));
}
}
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
 for(std::size_t i=0;i<s.world.count();++i){
  auto& r=s.world.region(i);
  for(const auto& entry:stock)if(entry.region==pack.regions[i].id){
   auto& store=entry.chest?r.chest:r.merchant;
   if(!store.add(store.index(entry.item),entry.quantity)){error="Invalid regional stock: "+std::string(entry.item);return false;}
  }
 }
 s.player=pack.regions[0].spawn;s.technologies.resize(s.world.count());*this=std::move(s);return true;
}
bool Session::travel(std::size_t region){if(character.health<=0||region>=world.count())return false;if(!world.enter(region,player))return false;moving=false;return true;}
bool Session::near(float x,float y,float range)const{return std::hypot(player.x-x,player.y-y)<range;}
void Session::stepWorld(Vec2 target){
 magic.tick();if(attackCooldown>0)--attackCooldown;
 auto& r=world.active();
 if(++actorTicks>=60){
  actorTicks=0;r.actor.advance(r.map,{int(target.x/32),int(target.y/32)});
  if(std::hypot(target.x-(r.actor.position.x*32.f+16),target.y-(r.actor.position.y*32.f+16))<40)
   r.actor.contact(character,magic);
 }
 if(++minuteTicks>=120){minuteTicks=0;world.advance(1);}
}
bool Session::moveAvatar(Vec2& pos,int& direction,Vec2 input)const{
 if(character.health<=0)return false;
 auto next=moveWithCollision(world.active().map,pos,input,120.f,1.f/60);
 if(next.x==pos.x&&next.y==pos.y)return false;
 pos=next;
 direction=std::abs(input.x)>std::abs(input.y)?(input.x>0?1:3):(input.y>0?2:0);
 return true;
}
void Session::step(Vec2 input,bool allowMotion){
 stepWorld(player);
 moving=allowMotion&&moveAvatar(player,facing,input);
 if(character.health>0)character.tick(1.f/60,moving);
}
int Session::guildFavor()const{
 return (story.at("allegiance")==1) + 2*story.at("survey") + (story.at("ending")==1||story.at("ending")==3);
}
int Session::envoyFavor()const{
 return (story.at("allegiance")==-1) + 2*story.at("well") + (story.at("ending")==2||story.at("ending")==3);
}
Vec2 Session::councilPosition()const{
 return world.pack().regions[world.activeIndex()].id=="archive"?Vec2{18*32.f+16,7*32.f+16}:Vec2{160,80};
}
Vec2 Session::resonatorPosition()const{
 const auto& id=world.pack().regions[world.activeIndex()].id;
 if(id=="siphon")return {23*32.f+16,11*32.f+16};
 if(id=="archive")return {10*32.f+16,15*32.f+16};
 return {240,80};
}
Variables Session::conditions()const{
 auto v=story;v["resonance"]=technologies[0].unlocked;v["local_tone"]=tech().unlocked;
 v["gears"]=bag.count(int(Item::Gear));v["crystals"]=bag.count(bag.index("resonance_crystal"));
 v["salt"]=bag.count(bag.index("ash_salt"));v["copper"]=bag.count(bag.index("copper_ingot"));
 v["guild_favor"]=guildFavor();v["envoy_favor"]=envoyFavor();
 v["at_"+world.pack().regions[world.activeIndex()].id]=1;
 return v;
}
bool Session::choose(std::size_t option){
 if(option>=dialogue.options().size()||character.health<=0)return false;
 auto next=conditions();const auto& id=dialogue.options()[option].id;
 if(!dialogue.apply(id,next))return false;
 Inventory b=bag;
 if(id=="delivery"&&(!b.remove(Item::Gear,2)||!b.add(Item::Coin,10)))return false;
 if(id=="survey_sample"&&(!b.remove(b.index("resonance_crystal"),1)||!b.add(Item::Coin,60)))return false;
 if(id=="supply_well"&&(!b.remove(b.index("copper_ingot"),1)||!b.remove(b.index("ash_salt"),1)||!b.add(Item::Coin,30)))return false;
 if(id=="seal_guild"&&!b.add(b.index("survey_rod"),1))return false;
 if(id=="seal_envoys"&&!b.add(b.index("ash_cloak"),1))return false;
 if(id=="seal_compact"&&!b.add(b.index("archive_tablet"),1))return false;
 Variables flags=story;
 for(auto& [key,value]:flags)value=next.at(key); // Derived predicates are never persisted.
 if(!validStory(flags))return false;
 story=std::move(flags);bag=std::move(b);
 auto& rep=world.active().population.reputation;rep=std::min(rep+2,100);return true;
}
bool Session::write(std::ostream& out)const{
 out<<"CHRONICLES_SESSION 3 "<<world.pack().id<<'\n'<<std::setprecision(9);
 if(!chronicles::save(out,character,player.x,player.y))return false;out<<'\n';
 if(!writeInventory(out,bag)||!world.write(out)||!writeVariables(out,story))return false;
 out<<"SESSION_STATE 1 "<<facing<<' '<<actorTicks<<' '<<minuteTicks<<' '<<attackCooldown<<' '<<magic.ward<<' '<<magic.insight<<'\n';
 out<<"TECHNOLOGIES 1 "<<technologies.size()<<'\n';
 for(std::size_t i=0;i<technologies.size();++i){out<<world.pack().regions[i].id<<' ';if(!technologies[i].write(out))return false;}
 out<<"END\n";return bool(out);
}
bool Session::read(std::istream& in){
 std::string tag,id;int version;
 if(!(in>>tag>>version>>id)||tag!="CHRONICLES_SESSION"||(version!=2&&version!=3)||id!=world.pack().id)return false;
 const bool legacy=version==2;
 const auto& pack=world.pack();
 // v2 shipped precisely these four regions. Do not treat truncated current saves as migrations.
 if(legacy&&(pack.regions.size()<4||pack.regions[0].id!="complex"||pack.regions[1].id!="city"||
             pack.regions[2].id!="settlement"||pack.regions[3].id!="mountain"))return false;
 const auto count=legacy?std::size_t{4}:pack.regions.size();
 Session s;std::string error;
 if(!s.initialize(pack,Character{},error))return false; // No inventory or technology may leak from the live session.
 if(!chronicles::load(in,s.character,s.player.x,s.player.y)||!readInventory(in,s.bag)||!s.world.read(in,count)||
    !readVariables(in,s.story)||s.world.active().map.blocked(s.player.x,s.player.y))return false;
 if(legacy){
  if(s.story.size()!=3||!s.story.contains("stage")||s.story.at("stage")>2)return false;
  // Legacy merchants never stocked these expansion wares. Introduce absent entries
  // once, without refilling old/depleted staples or overwriting saved quantities.
  // A full merchant keeps their old goods rather than blocking the character's load.
  for(std::size_t i=0;i<count;++i){
   auto& merchant=s.world.region(i).merchant;
   for(const auto& entry:stock)if(!entry.chest&&entry.region==pack.regions[i].id){
    int item=merchant.index(entry.item);
    if(item>=int(Item::Count)&&!merchant.count(item))merchant.add(item,entry.quantity);
   }
  }
  s.story.emplace("survey",0);s.story.emplace("well",0);s.story.emplace("ending",0);
 }
 if(!validStory(s.story))return false;
 if(!(in>>tag>>version>>s.facing>>s.actorTicks>>s.minuteTicks>>s.attackCooldown>>s.magic.ward>>s.magic.insight)||tag!="SESSION_STATE"||version!=1||s.facing<0||s.facing>3||s.actorTicks>=60||s.minuteTicks>=120||s.attackCooldown>30||s.magic.ward<0||s.magic.ward>300||s.magic.insight<0||s.magic.insight>300)return false;
 std::size_t n;if(!(in>>tag>>version>>n)||tag!="TECHNOLOGIES"||version!=1||n!=count)return false;
 std::vector<bool> seen(n);
 for(std::size_t k=0;k<n;++k){if(!(in>>id))return false;std::size_t i=0;while(i<n&&s.world.pack().regions[i].id!=id)++i;if(i==n||seen[i]||!s.technologies[i].read(in,*pack.items))return false;seen[i]=true;}
 if(!(in>>tag)||tag!="END")return false;in>>std::ws;if(!in.eof())return false;
 s.moving=false;*this=std::move(s);return true;
}
bool Session::save(const std::filesystem::path& path,std::string& error)const{return writeSave(path,[&](std::ostream& out){return write(out);},error);}
bool Session::load(const std::filesystem::path& path,std::string& error){return readSave(path,[&](std::istream& in){return read(in);},error);}
}
