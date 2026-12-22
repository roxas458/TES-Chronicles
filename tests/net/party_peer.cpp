// Scriptable game-facing peer. Each invocation owns exactly one TCP endpoint
// and one real campaign Session. stdin drives the same PartyNet commands as SDL;
// stdout reports observed state, never a copy supplied by the test controller.
#include "PartyNet.hpp"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

using namespace lost_dwemer;
using namespace chronicles;
int main(int argc,char** argv){
 if(argc!=4)return 2;
 Pack pack;Session session;PartyNet net;std::string error;
 if(!pack.load(argv[1],error)||!session.initialize(pack,Character{},error)){
  std::cerr<<error<<'\n';return 3;
 }
 int port;std::istringstream portInput(argv[3]);
 if(!(portInput>>port)||port<0||port>65535)return 2;
 std::string mode(argv[2]);bool started=mode=="host"?net.host(session,std::uint16_t(port),error):
     mode=="join"&&net.join(session,"127.0.0.1",std::uint16_t(port),error);
 if(!started){std::cerr<<"Network setup: "<<error<<'\n';return 4;}
 auto state=[&]{
  std::ostringstream line;line<<"STATE "<<net.slot()<<' '<<net.ready()<<' '<<net.active()<<' '<<net.port()
   <<' '<<session.world.activeIndex()<<' '<<session.world.time()<<' '<<session.story.at("stage")
   <<' '<<session.story.at("allegiance")<<' '<<session.bag.count(int(Item::Gear))
   <<' '<<session.world.active().chest.count(int(Item::Gear));
  for(const auto& a:net.members())line<<' '<<a.present<<' '<<a.pos.x<<' '<<a.pos.y<<' '<<a.facing;
  std::cout<<line.str()<<std::endl;
 };
 state();
 Vec2 motion{};
 for(std::string line;std::getline(std::cin,line);){
  std::istringstream args(line);std::string verb;args>>verb;
  if(verb=="PULSE"){
   int ticks=0;if(!(args>>ticks)||ticks<1||ticks>120)return 5;
   for(int i=0;i<ticks;++i){net.step(session,motion);std::this_thread::sleep_for(std::chrono::milliseconds(4));}
  }else if(verb=="MOVE"){if(!(args>>motion.x>>motion.y))return 5;}
  else if(verb=="ACT"){
   std::string name;int arg=0,extra=0;if(!(args>>name>>arg>>extra))return 5;
   PartyAction action;if(name=="choose")action=PartyAction::Choose;
   else if(name=="travel")action=PartyAction::Travel;
   else if(name=="item")action=PartyAction::Item;else return 5;
   auto message=net.command(session,action,arg,extra);
   if(!message.empty())std::cerr<<"action: "<<message<<'\n';
  }else if(verb=="CLOSE"){net.close();return 0;}
  else return 5;
  state();
 }
 net.close();return 0;
}
