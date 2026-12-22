#include "net/LanTransport.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
using chronicles::net::LanEvent;
using chronicles::net::LanTransport;
using namespace std::chrono_literals;

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
template<class F> void until(F&& done, const char* why) {
    const auto end = std::chrono::steady_clock::now() + 4s;
    while (!done()) {
        require(std::chrono::steady_clock::now() < end, why);
        std::this_thread::sleep_for(1ms);
    }
}
// A plain loopback client drives framing directly (our transport ordinarily
// writes prefix + payload together). Never uses external hosts.
struct WireClient {
#ifdef _WIN32
    SOCKET s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    ~WireClient(){if(s!=INVALID_SOCKET)closesocket(s);}
#else
    int s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    ~WireClient(){if(s>=0)::close(s);}
#endif
    explicit WireClient(std::uint16_t port){
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        require(::connect(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0,"connect raw loopback peer");
    }
    void bytes(std::string_view data){
        for(std::size_t offset=0;offset<data.size();){
            int n=static_cast<int>(::send(s,data.data()+offset,static_cast<int>(data.size()-offset),0));
            require(n>0,"write raw bytes");offset+=std::size_t(n);
        }
    }
};
}
int main() try {
    LanTransport host;
    std::array<LanTransport,3> clients;
    std::string error;
    require(!clients[0].join("not an IP", 31000, error) && !error.empty(), "invalid endpoint");
    require(host.host(0,error) && host.port()!=0, "ephemeral host");
    for(auto& c:clients) require(c.join("127.0.0.1",host.port(),error), "start guest");
    std::array<int,3> slots{}, hello{};
    int arrivals=0;
    until([&]{
        for(auto& e:host.poll()) {
            require(e.kind==LanEvent::Connected && e.peer>=1 && e.peer<=3, "unexpected host event");
            ++arrivals;
        }
        for(std::size_t i=0;i<clients.size();++i) for(auto& e:clients[i].poll()) {
            require(e.kind==LanEvent::Connected && e.peer==0, "wrong host ID");
            ++hello[i];
        }
        return arrivals==3 && std::all_of(hello.begin(),hello.end(),[](int n){return n==1;});
    }, "connect three independent peers");

    for(unsigned i=0;i<clients.size();++i) {
        require(!clients[i].send(0,{}), "reject empty frame");
        require(!clients[i].send(0,std::string(LanTransport::MaxFrame+1,'!')), "reject oversized frame");
        require(clients[i].send(0,std::to_string(i)), "queue player ID");
    }
    const std::string sample(LanTransport::MaxFrame,'\0');
    int echoes=0;
    until([&]{
        for(auto& e:host.poll()) {
            require(e.kind==LanEvent::Data && e.data.size()==1,"guest ID frame");
            int idx=e.data.front()-'0';require(idx>=0 && idx<3 && slots[idx]==0,"unique client");
            slots[idx]=e.peer;
            auto msg=sample;msg.front()=char(idx+1);msg.back()=char(idx+11);
            require(host.send(e.peer,msg),"queue maximum binary frame");
            require(host.send(e.peer,"after"),"queue second frame");
        }
        for(unsigned i=0;i<clients.size();++i)for(auto& e:clients[i].poll()) {
            require(e.kind==LanEvent::Data && e.peer==0,"unexpected client data");
            if(hello[i]==1) {
                require(e.data.size()==sample.size() && e.data.front()==char(i+1) && e.data.back()==char(i+11) && e.data[73]==0,"truncated or misrouted payload");
            } else {require(hello[i]==2 && e.data=="after","lost frame order");++echoes;}
            ++hello[i];
        }
        return echoes==3;
    },"bidirectional frames with independent sockets");

    // A fourth guest cannot displace any admitted guest.
    LanTransport extra;
    require(extra.join("127.0.0.1",host.port(),error),"start fourth guest");
    bool full=false;
    until([&]{
        require(host.poll().empty(),"fourth guest admitted");
        for(auto& e:extra.poll()) if(e.kind==LanEvent::Disconnected || e.kind==LanEvent::Error)full=true;
        return full;
    },"capacity refusal");
    clients[1].close();
    bool removed=false;
    until([&]{
        for(auto& e:host.poll()) if(e.kind==LanEvent::Disconnected && e.peer==slots[1])removed=true;
        return removed;
    },"detect remote disconnect");
    require(!host.send(slots[1],"stale"),"send to closed peer");
    require(clients[1].join("127.0.0.1",host.port(),error),"start reconnect");
    bool hostOK=false,guestOK=false;
    until([&]{
        for(auto& e:host.poll())if(e.kind==LanEvent::Connected && e.peer==slots[1])hostOK=true;
        for(auto& e:clients[1].poll())if(e.kind==LanEvent::Connected)guestOK=true;
        return hostOK && guestOK;
    },"released slot is reusable");
    host.kick(slots[1]);bool kicked=false;
    until([&]{
        host.poll();for(auto& e:clients[1].poll())if(e.kind==LanEvent::Disconnected)kicked=true;
        return kicked;
    },"host kick");
    {
        WireClient raw(host.port());int slot=0;
        until([&]{for(auto& e:host.poll())if(e.kind==LanEvent::Connected)slot=e.peer;return slot!=0;},"raw guest");
        raw.bytes(std::string_view("\0\0",2));require(host.poll().empty(),"partial header delivered");
        raw.bytes(std::string_view("\0\3a",3));require(host.poll().empty(),"partial payload delivered");
        raw.bytes("bc");std::string value;
        until([&]{for(auto& e:host.poll())if(e.kind==LanEvent::Data)value=e.data;return !value.empty();},"fragmented frame");
        require(value=="abc","incremental frame boundaries");
        raw.bytes(std::string_view("\0\1\0\1",4));bool invalid=false;
        until([&]{for(auto& e:host.poll())if(e.peer==slot && e.kind==LanEvent::Disconnected)invalid=true;return invalid;},"reject over-limit wire length");
    }
    // Explicit global-output bound; queue overflow must not evict other peers.
    for(int q=0;q<4;++q) require(host.send(slots[0],sample),"queue within budget");
    require(!host.send(slots[0],"more"),"honor queue limit");
    require(host.send(slots[2],"independent"),"unaffected peer queue");
    const auto retiredPort=host.port();host.close();require(host.port()==0,"closed host port");
    LanTransport refused;
    if(refused.join("127.0.0.1",retiredPort,error)){
        bool failed=false;
        until([&]{for(auto& e:refused.poll())if(e.kind==LanEvent::Error&&!e.data.empty())failed=true;return failed;},"closed-port async failure");
    }else require(!error.empty(),"synchronous connection failure has reason");
    std::cout << "LAN transport: three guests, maximum binary frames, fullness, close, kick and reconnect OK\n";
    return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
