#pragma once
#include "world/RuntimeWorld.hpp"
#include "content/Dialogue.hpp"
#include "core/SaveFile.hpp"
#include "Technology.hpp"
namespace lost_dwemer {
class Session {
public:
 chronicles::RuntimeWorld world;
 chronicles::Character character;
 chronicles::Inventory bag;
 chronicles::Magic magic;
 chronicles::Dialogue dialogue;
 chronicles::Variables story{{"stage",0},{"allegiance",0},{"side",0},{"survey",0},{"well",0},{"ending",0}};
 chronicles::Vec2 player;
 std::vector<Technology> technologies;
 int facing=2;
 bool moving=false;
 unsigned actorTicks{},minuteTicks{},attackCooldown{};
 bool initialize(const chronicles::Pack&,const chronicles::Character&,std::string& error);
 Technology& tech(){return technologies.at(world.activeIndex());}
 const Technology& tech()const{return technologies.at(world.activeIndex());}
 bool travel(std::size_t);
 void step(chronicles::Vec2 motion,bool allowMotion);
 // Single-player and co-op share the same fixed-step rules. Advance global
 // timers once, but collide and orient each independent physical avatar.
 void stepWorld(chronicles::Vec2 actorTarget);
 bool moveAvatar(chronicles::Vec2& pos,int& direction,chronicles::Vec2 input)const;
 bool near(float x,float y,float range=48)const;
 chronicles::Variables conditions()const;
 int guildFavor()const;
 int envoyFavor()const;
 chronicles::Vec2 councilPosition()const;
 chronicles::Vec2 resonatorPosition()const;
 bool choose(std::size_t option);
 bool save(const std::filesystem::path&,std::string& error)const;
 bool load(const std::filesystem::path&,std::string& error);
 bool write(std::ostream&)const;
 bool read(std::istream&);
};
}
