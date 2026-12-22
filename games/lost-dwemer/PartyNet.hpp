#pragma once
#include "CoopWorld.hpp"
#include "net/LanTransport.hpp"
#include "net/Protocol.hpp"
#include <array>
namespace lost_dwemer {
// One controller per game. step() is driven by the existing fixed 60 Hz clock.
// There is deliberately no transport or simulation thread touching game/UI state.
class PartyNet {
 enum class Role{Offline,Host,Guest};
 Role role_=Role::Offline;
 chronicles::net::LanTransport socket_;
 CoopWorld party_;
 std::array<chronicles::Vec2,4> axes_{};
 struct Peer {bool connected=false,joined=false;unsigned age=0,commands=0,actionCount=0;uint32_t lastAction=0;chronicles::net::CommandGate gate;};
 std::array<Peer,4> peers_{};
 std::array<PartyAvatar,4> replica_{};
 int slot_=-1;
 uint32_t tick_=0,serverTick_=0,inputSeq_=0,actionSeq_=0,epoch_=1;
 unsigned silent_=0;
 bool dirty_=false,hasState_=false,hasPose_=false;
 std::string hello_,status_,notice_;
 void fail(std::string why);
 void drop(int peer);
 bool send(int peer,const std::string& data);
 void hostFrame(Session&,int peer,const std::string&);
 bool guestFrame(Session&,const std::string&);
 std::string perform(Session&,int slot,PartyAction,int,int);
 void broadcast(Session&,bool full);
public:
 bool host(Session&,uint16_t port,std::string& error);
 bool join(Session&,std::string ip,uint16_t port,std::string& error);
 void close();
 void step(Session&,chronicles::Vec2);
 std::string command(Session&,PartyAction,int arg=0,int extra=0);
 bool ready()const{return isHost()||(role_==Role::Guest&&hasState_&&hasPose_);}
 bool active()const{return role_!=Role::Offline;}
 bool isHost()const{return role_==Role::Host;}
 int slot()const{return slot_;}
 uint16_t port()const{return socket_.port();}
 const std::array<PartyAvatar,4>& members()const{return isHost()?party_.avatars:replica_;}
 std::string status()const;
 std::string takeNotice(){auto s=std::move(notice_);notice_.clear();return s;}
};
}
