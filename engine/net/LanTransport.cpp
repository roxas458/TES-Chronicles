#include "net/LanTransport.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace chronicles::net {
namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
#ifdef _WIN32
using Sock = SOCKET;
using AddrLen = int;
constexpr Sock Invalid = INVALID_SOCKET;
int lastError() { return WSAGetLastError(); }
void dropSocket(Sock s) { if (s != Invalid) closesocket(s); }
bool pending(int e) { return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS || e == WSAEALREADY; }
bool interrupted(int e) { return e == WSAEINTR; }
bool nonblocking(Sock s) { u_long enabled = 1; return ioctlsocket(s, FIONBIO, &enabled) == 0; }
int readyToConnect(Sock s) {
    fd_set w,e; FD_ZERO(&w); FD_ZERO(&e); FD_SET(s,&w); FD_SET(s,&e);
    timeval now{}; return select(0,nullptr,&w,&e,&now);
}
#else
using Sock = int;
using AddrLen = socklen_t;
constexpr Sock Invalid = -1;
int lastError() { return errno; }
void dropSocket(Sock s) { if (s != Invalid) ::close(s); }
bool pending(int e) { return e == EAGAIN || e == EWOULDBLOCK || e == EINPROGRESS || e == EALREADY; }
bool interrupted(int e) { return e == EINTR; }
bool nonblocking(Sock s) {
    const int flags = fcntl(s, F_GETFL);
    return flags >= 0 && fcntl(s,F_SETFL, flags | O_NONBLOCK) == 0;
}
int readyToConnect(Sock s) {
    pollfd item{s,POLLOUT,0}; return ::poll(&item,1,0);
}
#endif
std::string diagnostic(const char* operation, int code) {
    return std::string(operation) + " (socket error " + std::to_string(code) + ")";
}
bool setInt(Sock s,int level,int key,int value) {
    return setsockopt(s,level,key,reinterpret_cast<const char*>(&value),sizeof(value))==0;
}
bool configure(Sock s) {
    if (!nonblocking(s) || !setInt(s,IPPROTO_TCP,TCP_NODELAY,1)) return false;
#if defined(SO_NOSIGPIPE) && !defined(MSG_NOSIGNAL)
    if (!setInt(s,SOL_SOCKET,SO_NOSIGPIPE,1)) return false;
#endif
    return true;
}
constexpr int WriteFlags =
#ifdef MSG_NOSIGNAL
    MSG_NOSIGNAL;
#else
    0;
#endif
// Per connection: memory and work limits independent of advertised frame sizes.
constexpr std::size_t Header=4, QueueLimit=4*(LanTransport::MaxFrame+Header);
constexpr std::size_t IOQuota=64*1024, EventQuota=32;
constexpr int SyscallsPerDirection=8;
struct Peer {
    Sock socket=Invalid;
    bool connecting=false, announce=false;
    Clock::time_point deadline{},partialSince{},writeSince{};
    std::string input,output;
    std::size_t readPos=0,writePos=0;
};
std::uint32_t lengthAt(const std::string& bytes, std::size_t p) {
    std::uint32_t n=0;
    for(unsigned i=0;i<Header;++i)n=(n<<8)|static_cast<unsigned char>(bytes[p+i]);
    return n;
}
}

struct LanTransport::Impl {
    Sock listener=Invalid;
    std::array<Peer,4> peers{}; // guest uses 0; host uses 1..3
    std::vector<LanEvent> queued;
    std::uint16_t activePort=0;
#ifdef _WIN32
    bool started=false;
#endif
    bool start(std::string& error) {
#ifdef _WIN32
        if(!started){
            WSADATA data{};const int result=WSAStartup(MAKEWORD(2,2),&data);
            if(result){error=diagnostic("Cannot initialize Winsock",result);return false;}
            started=true;
        }
#else
        (void)error;
#endif
        return true;
    }
    void reset() {
        dropSocket(listener);listener=Invalid;
        for(auto& p:peers){dropSocket(p.socket);p=Peer{};}
        queued.clear();activePort=0;
    }
    ~Impl() {
        reset();
#ifdef _WIN32
        if(started)WSACleanup();
#endif
    }
    void remove(int i,LanEvent::Kind kind,std::string why,std::vector<LanEvent>& to) {
        dropSocket(peers[i].socket);peers[i]=Peer{};
        if(i==0)activePort=0;
        to.push_back({kind,i,std::move(why)});
    }
    void acceptPeers(std::vector<LanEvent>& events) {
        // Limit accepts even when the party is full, so servicing the game
        // does not depend on how many prospective connections are queued.
        for(int n=0;n<4;++n) {
            Sock s=::accept(listener,nullptr,nullptr);
            if(s==Invalid) {
                int code=lastError();
                if(!pending(code)&&!interrupted(code))events.push_back({LanEvent::Error,-1,diagnostic("Accept failed",code)});
                break;
            }
            int i=1;while(i<=3&&peers[i].socket!=Invalid)++i;
            if(i==4||!configure(s)){dropSocket(s);continue;}
            peers[i].socket=s;peers[i].announce=true;
        }
    }
    bool flush(int i,Clock::time_point now,std::vector<LanEvent>& events) {
        auto& p=peers[i];std::size_t budget=IOQuota;
        for(int j=0;j<SyscallsPerDirection&&budget&&p.writePos<p.output.size();++j){
            int n=static_cast<int>(std::min(budget,p.output.size()-p.writePos));
            int wrote=static_cast<int>(::send(p.socket,p.output.data()+p.writePos,n,WriteFlags));
            if(wrote>0){p.writePos+=wrote;budget-=wrote;p.writeSince=now;continue;}
            int code=lastError();if(wrote<0&&(pending(code)||interrupted(code)))break;
            remove(i,LanEvent::Disconnected,diagnostic("Connection lost while sending",code),events);return false;
        }
        if(p.writePos==p.output.size()){p.output.clear();p.writePos=0;}
        else if(now-p.writeSince>10s){remove(i,LanEvent::Disconnected,"Peer stopped receiving",events);return false;}
        return true;
    }
    void receive(int i,Clock::time_point now,std::vector<LanEvent>& events) {
        auto& p=peers[i];std::size_t budget=IOQuota, delivered=0;int calls=0;
        std::array<char,8192> scratch;
        for(;;) {
            while(p.input.size()-p.readPos>=Header && delivered<EventQuota){
                auto n=lengthAt(p.input,p.readPos);
                if(n==0||n>LanTransport::MaxFrame){remove(i,LanEvent::Disconnected,"Invalid frame size",events);return;}
                if(p.input.size()-p.readPos-Header<n)break;
                events.push_back({LanEvent::Data,i,p.input.substr(p.readPos+Header,n)});
                p.readPos+=Header+n;++delivered;p.partialSince={};
            }
            // Backpressure: leave further bytes in the socket for a later tick.
            if(delivered==EventQuota)break;
            if(p.readPos){p.input.erase(0,p.readPos);p.readPos=0;}
            if(!p.input.empty()){
                if(p.partialSince==Clock::time_point{})p.partialSince=now;
                else if(now-p.partialSince>10s){remove(i,LanEvent::Disconnected,"Incomplete frame timed out",events);return;}
            }
            if(!budget||calls>=SyscallsPerDirection)break;
            const int want=static_cast<int>(std::min(budget,scratch.size()));++calls;
            int got=static_cast<int>(::recv(p.socket,scratch.data(),want,0));
            if(got>0){budget-=got;p.input.append(scratch.data(),std::size_t(got));continue;}
            if(got==0){remove(i,LanEvent::Disconnected,p.input.empty()?"Peer left":"Connection closed mid-frame",events);return;}
            int code=lastError();if(pending(code)||interrupted(code))break;
            remove(i,LanEvent::Disconnected,diagnostic("Connection lost while receiving",code),events);return;
        }
    }
};

LanTransport::LanTransport():impl_(std::make_unique<Impl>()) {}
LanTransport::~LanTransport()=default;
void LanTransport::close(){impl_->reset();}
std::uint16_t LanTransport::port()const{return impl_->activePort;}

bool LanTransport::host(std::uint16_t port,std::string& error) {
    close();error.clear();if(!impl_->start(error))return false;
    Sock s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(s==Invalid){error=diagnostic("Cannot create host socket",lastError());return false;}
    auto fail=[&](const char* why){error=diagnostic(why,lastError());dropSocket(s);return false;};
    if(!nonblocking(s))return fail("Cannot configure host socket");
#ifdef _WIN32
    if(!setInt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,1))return fail("Cannot reserve host port");
#else
    if(!setInt(s,SOL_SOCKET,SO_REUSEADDR,1))return fail("Cannot configure host port");
#endif
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(::bind(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))!=0 || ::listen(s,4)!=0)
        return fail("Cannot host on that port");
    AddrLen len=sizeof(a);if(getsockname(s,reinterpret_cast<sockaddr*>(&a),&len)!=0)return fail("Cannot read bound port");
    impl_->listener=s;impl_->activePort=ntohs(a.sin_port);return true;
}
bool LanTransport::join(std::string ipv4,std::uint16_t port,std::string& error) {
    close();error.clear();if(!impl_->start(error))return false;
    if(ipv4=="localhost")ipv4="127.0.0.1";
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);
    if(!port||ipv4.find('\0')!=std::string::npos||inet_pton(AF_INET,ipv4.c_str(),&a.sin_addr)!=1){
        error="Enter an IPv4 address and a port from 1 to 65535";return false;
    }
    Sock s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(s==Invalid){error=diagnostic("Cannot create client socket",lastError());return false;}
    if(!configure(s)){error=diagnostic("Cannot configure client socket",lastError());dropSocket(s);return false;}
    const bool connected=::connect(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0;
    if(!connected){int code=lastError();if(!pending(code)&&!interrupted(code)){
        error=diagnostic("Cannot connect",code);dropSocket(s);return false;
    }}
    auto& p=impl_->peers[0];p.socket=s;p.connecting=!connected;p.announce=true;p.deadline=Clock::now()+8s;
    impl_->activePort=port;return true;
}
void LanTransport::kick(int i) {
    if(i<0||i>3||impl_->peers[i].socket==Invalid)return;
    impl_->remove(i,LanEvent::Disconnected,"Connection closed locally",impl_->queued);
}
bool LanTransport::send(int i,std::string_view frame) {
    if(i<0||i>3||frame.empty()||frame.size()>MaxFrame)return false;
    auto& p=impl_->peers[i];
    if(p.socket==Invalid||p.connecting||p.announce)return false;
    const auto unsent=p.output.size()-p.writePos;
    if(unsent+Header+frame.size()>QueueLimit)return false;
    if(!unsent)p.writeSince=Clock::now();
    if(p.writePos && (p.writePos>=MaxFrame || p.output.size()+Header+frame.size()>QueueLimit)){
        p.output.erase(0,p.writePos);p.writePos=0;
    }
    auto size=static_cast<std::uint32_t>(frame.size());
    for(int shift=24;shift>=0;shift-=8)p.output.push_back(static_cast<char>((size>>shift)&0xffu));
    p.output.append(frame);return true;
}
std::vector<LanEvent> LanTransport::poll() {
    std::vector<LanEvent> events;events.swap(impl_->queued);
    if(impl_->listener!=Invalid)impl_->acceptPeers(events);
    const auto now=Clock::now();
    for(int i=0;i<4;++i){
        auto& p=impl_->peers[i];if(p.socket==Invalid)continue;
        if(p.connecting){
            int result=readyToConnect(p.socket);
            if(result==0 || (result<0&&interrupted(lastError()))){
                if(now>=p.deadline)impl_->remove(i,LanEvent::Error,"Connection timed out",events);
                continue;
            }
            int code=0;AddrLen len=sizeof(code);
            if(result<0 || getsockopt(p.socket,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&code),&len)!=0)
                code=lastError();
            if(code){impl_->remove(i,LanEvent::Error,diagnostic("Cannot connect",code),events);continue;}
            p.connecting=false;
        }
        if(p.announce){events.push_back({LanEvent::Connected,i,{}});p.announce=false;}
        if(impl_->flush(i,now,events))impl_->receive(i,now,events);
    }
    return events;
}
} // namespace chronicles::net
