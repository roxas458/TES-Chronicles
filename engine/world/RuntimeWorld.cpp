#include "world/RuntimeWorld.hpp"
#include <fstream>
#include <limits>
#include <unordered_set>
namespace chronicles {
bool RuntimeWorld::initialize(const Pack& pack,std::string& error){
 if(!pack.items||pack.regions.empty()){error="Empty content pack";return false;}
 RuntimeWorld t;t.pack_=pack;
 for(const auto& def:pack.regions){
  RegionState r(pack.items);std::ifstream f(pack.root/def.map);
  if(!r.map.load(f)||r.map.blocked(def.spawn.x,def.spawn.y)){error="Invalid map "+def.map;return false;}
  r.population.initialize(r.map,pack.roster(def.id));
  if(r.map.blocked(r.actor.position.x*32.f+16,r.actor.position.y*32.f+16)){
   r.actor.position={int(def.spawn.x/32),int(def.spawn.y/32)};r.actor.vitality=0;r.actor.rewarded=true;
  }
  r.chest.capacity=r.merchant.capacity=r.ground.capacity=10000;
  t.states_.push_back(std::move(r));
 }
 *this=std::move(t);error.clear();return true;
}
bool RuntimeWorld::enter(std::size_t i,Vec2& p){if(i>=states_.size())return false;if(i==active_)return true;active_=i;p=pack_.regions[i].spawn;return true;}
void RuntimeWorld::advance(unsigned minutes){
 minutes=std::min(minutes,1440u);
 if(time_>std::numeric_limits<std::uint64_t>::max()-minutes)return;
 time_+=minutes;
 for(auto& r:states_)r.population.advance(r.map,int(minutes));
}
bool RuntimeWorld::write(std::ostream& out)const{
 if(states_.empty())return false;
 out<<"WORLD 1 "<<pack_.id<<' '<<pack_.regions[active_].id<<' '<<time_<<' '<<states_.size()<<'\n';
 for(std::size_t i=0;i<states_.size();++i){auto& r=states_[i];out<<pack_.regions[i].id<<'\n';if(!r.population.write(out)||!writeInventory(out,r.chest)||!writeInventory(out,r.merchant)||!writeInventory(out,r.ground)||!r.actor.write(out))return false;}
 return bool(out);
}
bool RuntimeWorld::read(std::istream& in,std::size_t savedRegionCount){
 RuntimeWorld t=*this;std::string tag,pack,active,id;int version;std::size_t n;std::uint64_t time;
 if(!(in>>tag>>version>>pack>>active>>time>>n)||tag!="WORLD"||version!=1||pack!=pack_.id||n!=savedRegionCount||n==0||n>states_.size()||time>1000000000000ULL)return false;
 auto index=[&](const std::string& id){for(std::size_t i=0;i<pack_.regions.size();++i)if(pack_.regions[i].id==id)return i;return pack_.regions.size();};
 t.active_=index(active);if(t.active_>=n)return false;t.time_=time;
 std::unordered_set<std::size_t> seen;
 for(std::size_t k=0;k<n;++k){if(!(in>>id))return false;auto i=index(id);if(i>=n||!seen.insert(i).second)return false;auto& r=t.states_[i];
  if(!r.population.read(in,r.map,pack_.roster(id))||r.population.minute!=int(time%1440)||!readInventory(in,r.chest)||!readInventory(in,r.merchant)||!readInventory(in,r.ground)||!r.actor.read(in,r.map))return false;
 }
 for(std::size_t i=n;i<t.states_.size();++i){
  auto& r=t.states_[i];
  r.population.advance(r.map,(int(time%1440)-r.population.minute+1440)%1440);
 }
 *this=std::move(t);return true;
}
Vec2 moveWithCollision(const Tilemap& m,Vec2 p,Vec2 input,float speed,float dt){
 if(!std::isfinite(input.x)||!std::isfinite(input.y)||!std::isfinite(speed)||!std::isfinite(dt)||dt<0||speed<0)return p;
 input=normalized(input);float distance=std::min(speed,2000.f)*std::min(dt,.25f);
 int steps=std::max(1,int(std::ceil(distance/4.f)));float dx=input.x*distance/steps,dy=input.y*distance/steps;
 for(int i=0;i<steps;++i){if(!m.blocked(p.x+dx,p.y))p.x+=dx;if(!m.blocked(p.x,p.y+dy))p.y+=dy;}
 return p;
}
}
