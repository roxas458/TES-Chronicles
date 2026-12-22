#include "CoopWorld.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
using namespace lost_dwemer;
using namespace chronicles;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed at "<<__LINE__<<": "<<#x<<"\n";return 1;} } while(false)
static bool same(Vec2 a,Vec2 b){return a.x==b.x&&a.y==b.y;}
static std::string serial(const Session& s){std::ostringstream o;s.write(o);return o.str();}
int main(int argc,char** argv){
 CHECK(argc>=2);Pack pack;Session s;std::string err;
 CHECK(pack.load(argv[1],err)&&s.initialize(pack,Character{},err));
 CoopWorld party;party.reset(s);CHECK(party.avatars[0].present&&!party.avatars[1].present);
 CHECK(!party.add(s,-1)&&!party.add(s,0)&&!party.add(s,4));
 for(int i=1;i<4;i++){CHECK(party.add(s,i)&&!party.add(s,i));CHECK(!s.world.active().map.blocked(party.avatars[i].pos.x,party.avatars[i].pos.y));}
 std::array<Vec2,4> input{};auto g=party.avatars[1].pos,host=s.player;auto start=s.world.time();
 input[1]={1,1};party.tick(s,input);
 CHECK(same(s.player,host)&&party.avatars[1].moving&&party.avatars[1].facing==2);
 CHECK(std::abs(std::hypot(party.avatars[1].pos.x-g.x,party.avatars[1].pos.y-g.y)-2)<.01f);
 g=party.avatars[1].pos;input[1]={std::numeric_limits<float>::quiet_NaN(),1};party.tick(s,input);
 CHECK(!party.avatars[1].moving&&same(party.avatars[1].pos,g));
 for(int i=0;i<118;i++)party.tick(s,{});
 CHECK(s.world.time()==start+1&&s.actorTicks==0&&s.minuteTicks==0);
 for(auto i:{-4,4}){auto before=serial(s);party.action(s,i,PartyAction::Travel,1);CHECK(serial(s)==before);}
 auto before=serial(s);party.action(s,1,PartyAction::Travel,2);party.action(s,0,PartyAction::Travel,-1);
 party.action(s,0,PartyAction::Choose,0);party.action(s,0,PartyAction::Tune,2);
 party.action(s,1,PartyAction::Spell,400);party.action(s,1,PartyAction::Item,'p',999);
 party.action(s,1,PartyAction::Item,999,0);CHECK(serial(s)==before);
 // The guest walks from the entrance to the artisan while the host stays behind.
 input={};input[1]={1,0};for(int n=0;n<28;n++)party.tick(s,input);
 CHECK(same(host,s.player)&&!s.near(s.councilPosition().x,s.councilPosition().y));
 party.action(s,1,PartyAction::Choose,0);CHECK(s.story.at("stage")==1&&s.story.at("allegiance")==1);
 int oldGears=s.bag.count(int(Item::Gear));party.action(s,0,PartyAction::Item,'t',int(Item::Gear));CHECK(s.bag.count(int(Item::Gear))==oldGears);
 party.action(s,1,PartyAction::Item,'t',int(Item::Gear));CHECK(s.bag.count(int(Item::Gear))==oldGears+1&&same(host,s.player));
 for(int n=0;n<38;n++)party.tick(s,input);for(int i:{0,1,1,1,2,2})party.action(s,1,PartyAction::Tune,i);
 CHECK(s.tech().unlocked&&same(host,s.player));
 // A guest can draw the regional actor's attention, take hits and deal damage,
 // without moving the host or accelerating the global combat/magic timers.
 s.world.active().actor.position={8,3};s.world.active().actor.vitality=40;s.world.active().actor.cooldown=0;
 party.avatars[3].pos={8*32.f+16,3*32.f+16};s.actorTicks=59;s.magic.ward=3;
 auto hp=s.character.health;party.tick(s,{});CHECK(s.character.health==hp-1&&s.magic.ward==2);
 party.action(s,0,PartyAction::Encounter,0);CHECK(s.world.active().actor.vitality==40);
 party.action(s,3,PartyAction::Encounter,0);CHECK(s.world.active().actor.vitality<40&&s.attackCooldown==30);
 int v=s.world.active().actor.vitality;party.action(s,3,PartyAction::Encounter,0);CHECK(s.world.active().actor.vitality==v);
 party.action(s,2,PartyAction::Spell,int(Spell::Mysticism));CHECK(s.magic.insight==300);
 // Travel is a single group operation; the party remains valid and does not
 // overwrite the persisted character's location with a guest's position.
 party.action(s,0,PartyAction::Travel,4);CHECK(s.world.activeIndex()==4&&same(s.player,pack.regions[4].spawn));
 for(auto a:party.avatars)CHECK(a.present&&!a.moving&&!s.world.active().map.blocked(a.pos.x,a.pos.y));
 // Keep walking left into the boundary, even with full-speed diagonal inputs.
 input={};input[2]={-100,0};for(int n=0;n<150;n++)party.tick(s,input);
 CHECK(!s.world.active().map.blocked(party.avatars[2].pos.x,party.avatars[2].pos.y)&&party.avatars[2].pos.x<50);
 g=party.avatars[2].pos;for(int n=0;n<40;n++)party.tick(s,input);CHECK(same(g,party.avatars[2].pos));
 party.remove(0);party.remove(-7);party.remove(6);party.remove(2);
 CHECK(!party.avatars[2].present&&party.avatars[0].present);
 before=serial(s);party.action(s,2,PartyAction::Spell,1);CHECK(serial(s)==before);
 CHECK(party.add(s,2)&&!same(party.avatars[2].pos,g));CHECK(same(s.player,party.avatars[0].pos));
 Session restored;CHECK(restored.initialize(pack,Character{},err));std::istringstream saved(serial(s));CHECK(restored.read(saved));
 CHECK(same(s.player,restored.player)&&restored.story==s.story&&restored.bag.counts==s.bag.counts);
 return 0;
}
