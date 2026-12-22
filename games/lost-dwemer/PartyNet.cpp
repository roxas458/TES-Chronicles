#include "PartyNet.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace lost_dwemer {
namespace {
using namespace chronicles;
using namespace chronicles::net;
// Format revision and content stamp detect accidental mismatches, not network identity.
// Ignore CRLF differences when a checkout moves between Windows and Unix.
std::string greeting(const Pack& pack){
 uint32_t stamp=2166136261u;
 auto byte=[&](unsigned char c){stamp=(stamp^c)*16777619u;};
 auto file=[&](const std::string& name){
  std::ifstream in(pack.root/name,std::ios::binary);if(!in)return false;
  for(char c:name)byte(c);byte(0);
  for(char c;in.get(c);)if(c!='\r')byte(c);
  byte(0);return in.eof();
 };
 for(auto name:{"game.txt","regions.txt","items.txt","citizens.txt","choices.txt"})if(!file(name))return {};
 for(auto& region:pack.regions)if(!file(region.map))return {};
 return "HELLO TES-COOP/1 0.15.0 "+pack.id+" "+std::to_string(stamp);
}
bool done(std::istream& s){s>>std::ws;return s.eof();}
int axis(float v){return std::isfinite(v)?int(std::lround(100*std::clamp(v,-1.f,1.f))):0;}
}
void PartyNet::close(){
 socket_.close();role_=Role::Offline;peers_={};axes_={};party_={};replica_={};slot_=-1;
 tick_=serverTick_=inputSeq_=actionSeq_=0;epoch_=1;silent_=0;dirty_=hasState_=hasPose_=false;
 status_.clear();notice_.clear();hello_.clear();
}
void PartyNet::fail(std::string why){close();status_=std::move(why);notice_=status_;}
bool PartyNet::host(Session& s,uint16_t port,std::string& error){
 close();hello_=greeting(s.world.pack());
 if(hello_.empty()){error="Cannot read party pack.";return false;}
 if(!socket_.host(port,error)){fail(error);return false;}
 role_=Role::Host;slot_=0;party_.reset(s);dirty_=true;error.clear();return true;
}
bool PartyNet::join(Session& s,std::string ip,uint16_t port,std::string& error){
 close();hello_=greeting(s.world.pack());
 if(hello_.empty()){error="Cannot read party pack.";return false;}
 if(!socket_.join(std::move(ip),port,error)){fail(error);return false;}
 role_=Role::Guest;status_="Connecting to host...";error.clear();return true;
}
std::string PartyNet::status()const{
 if(!ready())return status_;
 int n=0;for(auto& a:members())if(a.present)++n;
 return (isHost()?"Host":"Player "+std::to_string(slot_+1))+
   std::string(" | ")+std::to_string(n)+"/4"+(isHost()?" | TCP "+std::to_string(port()):"");
}
void PartyNet::drop(int peer){
 if(peer<1||peer>3)return;socket_.kick(peer);
 party_.remove(peer);peers_[peer]={};axes_[peer]={};dirty_=true;
}
bool PartyNet::send(int peer,const std::string& s){
 if(socket_.send(peer,s))return true;
 if(isHost())drop(peer);else fail("Host connection closed or stalled.");return false;
}
std::string PartyNet::perform(Session& s,int slot,PartyAction a,int arg,int extra){
 const auto old=s.world.activeIndex();auto outcome=party_.action(s,slot,a,arg,extra);
 if(s.world.activeIndex()!=old){++epoch_;axes_={};}
 dirty_=true;return outcome;
}
std::string PartyNet::command(Session& s,PartyAction a,int arg,int extra){
 if(!ready())return "Party is not connected.";
 if(isHost())return perform(s,0,a,arg,extra);
 if(a==PartyAction::Travel)return "Only the host can move the party.";
 auto f="A "+std::to_string(++actionSeq_)+" "+std::to_string(epoch_)+" "+std::to_string(int(a))
       +" "+std::to_string(arg)+" "+std::to_string(extra);
 return send(0,f)?"":status_;
}
void PartyNet::hostFrame(Session& s,int i,const std::string& f){
 auto& peer=peers_[i];if(!peer.connected)return;
 if(!peer.joined){
  if(f!=hello_||!party_.add(s,i)){drop(i);return;}
  peer.joined=true;peer.age=0;dirty_=true;
  send(i,"WELCOME 1 "+std::to_string(i));return;
 }
 if(++peer.commands>96){drop(i);return;}
 if(f.size()==17&&f[0]=='I'){
  auto* p=reinterpret_cast<const uint8_t*>(f.data()+1);
  auto c=chronicles::net::decode({p,16});
  if(!c||c->buttons){drop(i);return;}
  if(peer.gate.accept(*c,tick_)){axes_[i]={c->x/100.f,c->y/100.f};peer.age=0;}
  return;
 }
 if(f.size()>90||!f.starts_with("A ")){drop(i);return;}
 std::istringstream in(f.substr(2));uint32_t seq,area;int type,arg,extra;
 if(!(in>>seq>>area>>type>>arg>>extra)||!done(in)||type<0||type>int(PartyAction::Greet)){drop(i);return;}
 if(seq!=peer.lastAction+1){drop(i);return;}
 peer.lastAction=seq;if(area!=epoch_)return;
 if(++peer.actionCount>12)return;
 auto result=perform(s,i,PartyAction(type),arg,extra);if(!result.empty())send(i,"N "+result.substr(0,240));
}
bool PartyNet::guestFrame(Session& s,const std::string& f){
 if(f.starts_with("WELCOME ")){
  std::istringstream in(f.substr(8));int v,id;
  if(slot_!=-1||!(in>>v>>id)||!done(in)||v!=1||id<1||id>3)return false;
  slot_=id;status_="Receiving world...";return true;
 }
 if(slot_<1)return false;
 if(f.starts_with("S ")){
  auto nl=f.find('\n');if(nl==std::string::npos||nl>14)return false;
  std::istringstream header(f.substr(2,nl-2));uint32_t epoch;
  if(!(header>>epoch)||!epoch||!done(header)||!std::string_view(f).substr(nl+1).starts_with("CHRONICLES_SESSION 3 "))return false;
  std::istringstream in(f.substr(nl+1));if(!s.read(in))return false;
  if(epoch!=epoch_)hasPose_=false;
  else if(hasPose_){const auto& me=replica_[slot_];s.player=me.pos;s.facing=me.facing;s.moving=me.moving;}
  epoch_=epoch;hasState_=true;return true;
 }
 if(f.starts_with("N ")&&f.size()<=242){notice_=f.substr(2);return true;}
 if(!hasState_||!f.starts_with("P ")||f.size()>360)return false;
 std::istringstream in(f.substr(2));uint32_t tick,epoch;unsigned mask;
 if(!(in>>tick>>epoch>>mask)||epoch!=epoch_||mask>15||!(mask&1)||!(mask&(1u<<slot_)))return false;
 auto next=replica_;
 for(unsigned i=0;i<4;++i){
  auto& a=next[i];a={};a.present=bool(mask&(1u<<i));if(!a.present)continue;
  int moving;if(!(in>>a.pos.x>>a.pos.y>>a.facing>>moving)||a.facing<0||a.facing>3||moving<0||moving>1||
   s.world.active().map.blocked(a.pos.x,a.pos.y))return false;
  a.moving=moving!=0;
 }
 if(!done(in))return false;serverTick_=tick;replica_=next;hasPose_=true;
 const auto& me=replica_[slot_];s.player=me.pos;s.facing=me.facing;s.moving=me.moving;return true;
}
void PartyNet::broadcast(Session& s,bool full){
 bool any=false;for(int i=1;i<4;++i)any|=peers_[i].joined;if(!any){dirty_=false;return;}
 std::string state;
 if(full){
  std::ostringstream stream;stream<<"S "<<epoch_<<'\n';
  if(!s.write(stream)||stream.tellp()>std::streamoff(chronicles::net::LanTransport::MaxFrame)){
   fail("Party world exceeds this protocol's snapshot limit.");return;
  }
  state=std::move(stream).str();
 }
 unsigned mask=0;for(int i=0;i<4;++i)if(party_.avatars[i].present)mask|=1u<<i;
 std::ostringstream pose;pose<<"P "<<tick_<<' '<<epoch_<<' '<<mask<<std::setprecision(9);
 for(auto& a:party_.avatars)if(a.present)pose<<' '<<a.pos.x<<' '<<a.pos.y<<' '<<a.facing<<' '<<int(a.moving);
 auto frame=std::move(pose).str();dirty_=false;
 for(int i=1;i<4;++i)if(peers_[i].joined){
  if(full&&!send(i,state))continue;
  send(i,frame);
 }
}
void PartyNet::step(Session& s,chronicles::Vec2 motion){
 if(!active())return;++tick_;
 if(isHost()&&tick_%60==1)for(auto& p:peers_){p.commands=p.actionCount=0;}
 for(auto& e:socket_.poll()){
  if(isHost()){
   if(e.peer<1||e.peer>3)continue;
   if(e.kind==chronicles::net::LanEvent::Connected){peers_[e.peer]={};peers_[e.peer].connected=true;}
   else if(e.kind==chronicles::net::LanEvent::Data)hostFrame(s,e.peer,e.data);
   else {party_.remove(e.peer);peers_[e.peer]={};axes_[e.peer]={};dirty_=true;}
  }else if(e.kind==chronicles::net::LanEvent::Connected){if(!send(0,hello_))return;}
  else if(e.kind==chronicles::net::LanEvent::Data){
   if(!guestFrame(s,e.data)){fail("Host sent an incompatible party update.");return;}silent_=0;
  }else {fail(ready()?"Host disconnected.":("Cannot join: host unavailable, full, or incompatible."));return;}
 }
 if(isHost()){
  axes_[0]=motion;for(int i=1;i<4;++i)if(peers_[i].connected){
   if(++peers_[i].age>600)drop(i);else if(peers_[i].age>40)axes_[i]={};
  }
  party_.tick(s,axes_);
  if(dirty_||tick_%3==0)broadcast(s,dirty_||tick_%60==0);
 }else{
  if(++silent_>600){fail("Host timed out.");return;}
  if(ready()&&tick_%3==0){
   auto p=chronicles::net::encode({++inputSeq_,serverTick_,int8_t(axis(motion.x)),int8_t(axis(motion.y)),0});
   std::string f="I";f.append(reinterpret_cast<const char*>(p.data()),p.size());send(0,f);
  }
 }
}
}
