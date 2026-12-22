#include "Session.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
using namespace chronicles;
using lost_dwemer::Session;
#define CHECK(x) do { if(!(x)) { std::cerr<<__LINE__<<": "<<#x<<"\n";return 1;} } while(false)

static bool choose(Session& s,const std::string& id) {
 const auto& opts=s.dialogue.options();
 auto it=std::find_if(opts.begin(),opts.end(),[&](const auto& o){return o.id==id;});
 return it!=opts.end() && s.choose(static_cast<std::size_t>(it-opts.begin()));
}
static bool tune(Session& s) {
 for(auto dial:{0,1,1,1,2,2}) if(!s.tech().tune(dial))return false;
 return s.tech().unlocked;
}
static std::string snapshot(const Session& s){std::ostringstream o;s.write(o);return o.str();}
int main(int argc,char** argv){
 CHECK(argc>=2);
 Pack p;Session s;std::string err;CHECK(p.load(argv[1],err));CHECK(s.initialize(p,Character{},err));
 const std::vector<std::string> ids={"complex","city","settlement","mountain","siphon","archive"};
 CHECK(p.regions.size()==ids.size());
 for(std::size_t i=0;i<ids.size();++i){
  CHECK(p.regions[i].id==ids[i]);
  if(i>=4){auto& map=s.world.region(i).map;Cell spawn{2,2};CHECK(s.travel(i));
   auto council=s.councilPosition(),pump=s.resonatorPosition();
   // Both the council and resonator must be reachable on foot from the entrance.
   CHECK(!findPath(map,spawn,{int(council.x/32),int(council.y/32)}).empty()&&!findPath(map,spawn,{int(pump.x/32),int(pump.y/32)}).empty());
   CHECK(!p.roster(ids[i]).empty());
  }
 }
 CHECK(s.travel(0));
 CHECK(s.bag.counts.size()==18 && p.citizens.size()>=60);
 for(std::size_t j=6;j<p.items->size();++j){
  bool found=false;for(std::size_t i=0;i<s.world.count();++i){
   const auto& r=s.world.region(i);found|=r.chest.count(int(j))>0||r.merchant.count(int(j))>0;
  }CHECK(found);
 }
 CHECK(!choose(s,"relay"));CHECK(choose(s,"research"));CHECK(tune(s));CHECK(choose(s,"report"));
 CHECK(!choose(s,"relay"));CHECK(s.travel(4));CHECK(!choose(s,"relay"));CHECK(tune(s));CHECK(choose(s,"relay"));
 CHECK(!choose(s,"relay"));CHECK(!choose(s,"seal_guild"));CHECK(s.travel(5));
 CHECK(!choose(s,"seal_compact"));CHECK(!choose(s,"seal_envoys"));Session solo=s;
 CHECK(choose(solo,"seal_guild")&&!choose(solo,"seal_guild"));CHECK(solo.story.at("stage")==4);
 auto crystal=s.bag.index("resonance_crystal"),salt=s.bag.index("ash_salt"),copper=s.bag.index("copper_ingot");
 CHECK(s.travel(4));auto& chest=s.world.active().chest;CHECK(transfer(chest,s.bag,crystal,1));CHECK(transfer(chest,s.bag,copper,1));
 CHECK(s.travel(5));CHECK(transfer(s.world.active().chest,s.bag,salt,1));CHECK(!choose(s,"supply_well"));
 CHECK(s.travel(1));CHECK(choose(s,"survey_sample"));CHECK(!choose(s,"survey_sample"));CHECK(!s.bag.count(crystal));
 CHECK(s.travel(2));CHECK(choose(s,"supply_well"));CHECK(!choose(s,"supply_well"));CHECK(!s.bag.count(copper)&&!s.bag.count(salt));
 CHECK(s.travel(5));CHECK(choose(s,"seal_compact"));CHECK(!choose(s,"seal_guild"));CHECK(s.story.at("ending")==3);
 auto saved=snapshot(s);std::istringstream current(saved);Session restored;
 CHECK(restored.initialize(p,Character{},err)&&restored.read(current));CHECK(snapshot(restored)==saved);
 Session d;CHECK(d.initialize(p,Character{},err));CHECK(choose(d,"diplomacy"));CHECK(tune(d));CHECK(choose(d,"report"));CHECK(d.travel(4));CHECK(tune(d));CHECK(choose(d,"relay"));CHECK(d.travel(5));CHECK(choose(d,"seal_envoys"));
 // Restore an actual version-0.12.0 session over a *played*, expanded session.
 auto fixture=std::filesystem::path(argv[1]).lexically_normal();
 if(fixture.filename().empty()) fixture=fixture.parent_path();
 std::ifstream legacy(fixture.parent_path().parent_path().parent_path()/"tests/fixtures/lost-dwemer-0.12.sav");
 CHECK(legacy&&s.read(legacy));CHECK(s.character.name=="Archive Traveler"&&s.world.activeIndex()==1);
 CHECK(s.world.time()==613&&s.story.at("stage")==2&&s.story.at("ending")==0&&s.story.at("well")==0);
 CHECK(s.world.region(4).population.minute==613&&s.world.region(5).population.minute==613);
 CHECK(!s.technologies[4].unlocked&&s.world.region(4).chest.count(crystal)==1);
 CHECK(s.world.region(0).population.citizens.at(0).disposition==1);
 CHECK(s.world.region(1).ground.count(int(Item::Tool))==1);
 auto& cityStock=s.world.region(1).merchant;
 CHECK(cityStock.count(int(Item::Blade))==0);
 CHECK(cityStock.count(s.bag.index("survey_rod"))==2&&cityStock.remove(s.bag.index("survey_rod"),2));
 {auto depleted=snapshot(s);std::istringstream reload(depleted);CHECK(s.read(reload));
  CHECK(s.world.region(1).merchant.count(s.bag.index("survey_rod"))==0);
 }
 CHECK(s.world.region(0).population.citizens.size()==p.roster("complex").size());
 // New slots in an old save's bag are empty; new regions have their normal supplies.
 CHECK(s.bag.count(crystal)==0);CHECK(s.travel(4));CHECK(tune(s));CHECK(choose(s,"relay"));
 auto pristine=snapshot(s);
 auto broken=pristine;auto at=broken.find("TECHNOLOGIES 1 6");CHECK(at!=std::string::npos);broken.replace(at,16,"TECHNOLOGIES 1 4");
 std::istringstream invalid(broken);CHECK(!s.read(invalid)&&snapshot(s)==pristine);
 int rod=s.bag.index("survey_rod");CHECK(s.bag.add(rod,1)&&s.bag.equip(rod)&&s.bag.add(Item::Gear,2)&&s.tech().enchant(s.bag));
 auto enchanted=snapshot(s);std::istringstream roundtrip(enchanted);CHECK(s.read(roundtrip)&&snapshot(s)==enchanted);
 return 0;
}
