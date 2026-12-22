#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace chronicles {
struct Vec2 { float x{}, y{}; };
struct Bounds { float x{},y{},w{},h{}; bool contains(Vec2 p) const {return p.x>=x&&p.y>=y&&p.x<x+w&&p.y<y+h;} };
inline Vec2 normalized(Vec2 v) { float n=std::hypot(v.x,v.y); return n>1?Vec2{v.x/n,v.y/n}:v; }
struct Camera {
 Vec2 position{}; float width=640,height=360;
 void follow(Vec2 target,Vec2 world) {
  position={std::clamp(target.x-width/2,0.f,std::max(0.f,world.x-width)),
            std::clamp(target.y-height/2,0.f,std::max(0.f,world.y-height))};
 }
 Vec2 screen(Vec2 world) const {return {world.x-position.x,world.y-position.y};}
};
class FixedStep {
 double accumulator_{};
 std::uint64_t tick_{};
public:
 static constexpr double step=1.0/60;
 template<class F> void advance(double elapsed,F&& fn){
  if(!std::isfinite(elapsed)||elapsed<0)return;
  accumulator_+=std::min(elapsed,.25);
  while(accumulator_+1e-12>=step){ accumulator_-=step; fn(++tick_); }
 }
 std::uint64_t tick() const{return tick_;}
 void reset(){accumulator_=0;tick_=0;}
};
// Generational entity handles prevent stale references after a slot is reused.
struct Entity {std::uint32_t slot{},generation{}; bool operator==(const Entity&)const=default;};
struct Sprite {std::size_t texture{}; int direction{},frame{}; float elevation{};};
struct RenderEntity {Entity id;Vec2 position;Sprite sprite;};
class Scene {
 struct Slot{std::uint32_t generation=1;bool alive=false;Vec2 position;Sprite sprite;};
 std::vector<Slot> slots_;
 std::vector<std::uint32_t> free_;
 bool valid(Entity e)const{return e.slot<slots_.size()&&slots_[e.slot].alive&&slots_[e.slot].generation==e.generation;}
public:
 Entity create(Vec2 p,Sprite s){
  std::uint32_t i;
  if(free_.empty()){i=static_cast<std::uint32_t>(slots_.size());slots_.push_back({});}
  else{i=free_.back();free_.pop_back();}
  auto& slot=slots_[i];slot.alive=true;slot.position=p;slot.sprite=s;return {i,slot.generation};
 }
 bool update(Entity e,Vec2 p,Sprite s){if(!valid(e))return false;slots_[e.slot].position=p;slots_[e.slot].sprite=s;return true;}
 bool destroy(Entity e){if(!valid(e))return false;auto& s=slots_[e.slot];s.alive=false;++s.generation;free_.push_back(e.slot);return true;}
 void clear(){for(std::uint32_t i=0;i<slots_.size();++i)if(slots_[i].alive)destroy({i,slots_[i].generation});}
 std::vector<RenderEntity> ordered() const {
  std::vector<RenderEntity> out;for(std::uint32_t i=0;i<slots_.size();++i){auto& s=slots_[i];if(s.alive)out.push_back({{i,s.generation},s.position,s.sprite});}
  std::stable_sort(out.begin(),out.end(),[](auto& a,auto& b){return a.position.y+a.sprite.elevation<b.position.y+b.sprite.elevation;});return out;
 }
};
}
