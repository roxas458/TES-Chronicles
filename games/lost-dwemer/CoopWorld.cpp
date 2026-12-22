#include "CoopWorld.hpp"
#include <algorithm>
#include <cmath>

namespace lost_dwemer {
using namespace chronicles;
namespace {
constexpr int seats=4;
float distance(Vec2 a,Vec2 b){return std::hypot(a.x-b.x,a.y-b.y);}
Vec2 center(Cell c){return {c.x*32.f+16,c.y*32.f+16};}
std::string changeItem(Session& s,bool atCouncil,int op,int id){
 if(id<0||std::size_t(id)>=s.bag.counts.size())return "Unknown item.";
 auto& r=s.world.active();auto& b=s.bag;bool ok=false;
 switch(op){
 case 'e':ok=b.equip(id);break;
 case 'g':ok=transfer(b,r.ground,id,1);break;
 case 'p':ok=transfer(r.ground,b,id,1);break;
 case 't':ok=atCouncil&&transfer(r.chest,b,id,1);break;
 case 'r':ok=atCouncil&&transfer(b,r.chest,id,1);break;
 case 'b':ok=atCouncil&&purchase(b,r.merchant,id,1);break;
 case 'v':ok=atCouncil&&purchase(r.merchant,b,id,1);break;
 default:return "Unknown item action.";
 }
 return ok?"Party inventory updated.":"Unavailable: check distance, supplies or capacity.";
}
// Walk a short offset from the host rather than finding some arbitrary free
// tile on the far side of a wall. It is safe to overlap if space is tight.
Vec2 joinPosition(const Session& s,int slot){
 constexpr Vec2 offsets[]={{1,0},{0,1},{-1,0},{0,-1}};
 Vec2 best=s.player;
 for(int k=0;k<4;++k){
  Vec2 offset=offsets[(slot-1+k)%4];
  auto p=moveWithCollision(s.world.active().map,s.player,offset,120.f,.2f);
  if(distance(p,s.player)>=20)return p;
  if(distance(p,s.player)>distance(best,s.player))best=p;
 }
 return best;
}
}

void CoopWorld::reset(Session& s){
 avatars={};players={};
 players[0]={s.character,s.bag,s.magic,s.attackCooldown};
 avatars[0]={true,s.player,s.facing,false};s.moving=false;
}
bool CoopWorld::add(Session& s,int slot){
 if(slot<=0||slot>=seats||!avatars[0].present||avatars[slot].present)return false;
 PlayerState state;
 state.character=s.character;
 state.character.name="Traveler "+std::to_string(slot+1);
 state.character.initialize();
 state.inventory=Inventory(s.world.pack().items);
 if(!state.inventory.add(Item::Coin,100)||!state.inventory.add(Item::Robe,1))return false;
 players[slot]=std::move(state);
 avatars[slot]={true,joinPosition(s,slot),s.facing,false};return true;
}
void CoopWorld::remove(int slot){if(slot>0&&slot<seats){avatars[slot]={};players[slot]=PlayerState{};}}

void CoopWorld::tick(Session& s,const std::array<Vec2,4>& motion){
 if(!avatars[0].present)return;
 const auto actor=center(s.world.active().actor.position);
 Vec2 target=avatars[0].pos;float nearest=distance(target,actor);
 for(const auto& a:avatars)if(a.present){
  float d=distance(a.pos,actor);
  if(d<nearest){nearest=d;target=a.pos;}
 }
 s.stepWorld(target);
 bool anyMoving=false;
 for(std::size_t i=0;i<avatars.size();++i){
  auto& a=avatars[i];if(!a.present)continue;
  a.moving=s.moveAvatar(a.pos,a.facing,motion[i]);anyMoving|=a.moving;
 }
 if(s.character.health>0)s.character.tick(1.f/60,anyMoving);
 s.player=avatars[0].pos;s.facing=avatars[0].facing;s.moving=avatars[0].moving;
}

std::string CoopWorld::action(Session& s,int slot,PartyAction cmd,int arg,int extra){
 if(slot<0||slot>=seats||!avatars[slot].present)return "No active player in this slot.";
 if(s.character.health<=0)return "The party is incapacitated.";
 const auto pos=avatars[slot].pos;
 auto near=[pos](Vec2 target){return distance(pos,target)<48;};
 auto& r=s.world.active();
 switch(cmd){
 case PartyAction::Travel:{
  if(slot!=0)return "Only the host can move the party between regions.";
  if(arg<0||std::size_t(arg)>=s.world.count())return "Unknown destination.";
  if(std::size_t(arg)==s.world.activeIndex())return "The party is already here.";
  if(!s.travel(std::size_t(arg)))return "Travel unavailable.";
  avatars[0]={true,s.player,s.facing,false};
  for(int i=1;i<seats;++i)if(avatars[i].present)avatars[i]={true,joinPosition(s,i),s.facing,false};
  return "Party arrived at "+s.world.pack().regions[arg].name+".";
 }
 case PartyAction::Choose:
  if(!near(s.councilPosition()))return "Move closer to the council artisan.";
  if(arg<0||!s.choose(std::size_t(arg)))return "This dialogue choice is no longer available.";
  return "Party journal updated.";
 case PartyAction::Tune:
  if(!near(s.resonatorPosition()))return "Move closer to the resonator.";
  if(arg<0||arg>=3||!s.tech().tune(unsigned(arg)))return "No tonal change.";
  return s.tech().unlocked?"Resonance achieved.":"Tonal frequency adjusted.";
 case PartyAction::Brew:
  if(!near(s.resonatorPosition()))return "Move closer to the resonator.";
  return s.tech().brew(s.bag,s.character)?"Party vitality restored.":"Alchemy unavailable.";
 case PartyAction::Enchant:
  if(!near(s.resonatorPosition()))return "Move closer to the resonator.";
  return s.tech().enchant(s.bag)?"Item attuned.":"Attunement unavailable.";
 case PartyAction::Encounter:
  if(!near(center(r.actor.position)))return "No automaton within reach.";
  if(s.attackCooldown)return "Wait for the next strike.";
  if(r.actor.encounter(s.character,s.bag)){
   s.attackCooldown=30;return "Automaton integrity: "+std::to_string(r.actor.vitality);
  }
  return r.actor.reward(s.bag)?"Recovered two brass gears.":"No components to recover.";
 case PartyAction::Spell:
  if(arg<0||arg>=int(Spell::Count))return "Unknown spell.";
  return s.magic.cast(s.character,Spell(arg))?"Party spell activated.":"Not enough magicka.";
 case PartyAction::Item:return changeItem(s,near(s.councilPosition()),arg,extra);
 case PartyAction::Greet:{
  const Citizen* nearest=nullptr;float limit=48;
  for(const auto& c:r.population.citizens){
   float d=distance(pos,center(c.position));if(d<limit){nearest=&c;limit=d;}
  }
  if(!nearest||!r.population.greet(nearest->id))return "No one nearby.";
  bool guild=nearest->faction=="Dwemer Guild";int favor=guild?s.guildFavor():s.envoyFavor();
  return nearest->name+": "+(favor>=2?(guild?"The Guild remembers your help.":"You have friends among the envoys."):"Welcome, traveler.");
 }
 }
 return "Unknown party action.";
}
}
