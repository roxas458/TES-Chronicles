#include "net/Protocol.hpp"
namespace chronicles::net {
static void put(Packet& p,int i,std::uint32_t n){for(int k=0;k<4;++k)p[i+k]=std::uint8_t(n>>(k*8));}
static std::uint32_t get(std::span<const std::uint8_t> p,int i){std::uint32_t n=0;for(int k=0;k<4;++k)n|=std::uint32_t(p[i+k])<<(8*k);return n;}
Packet encode(Command c){Packet p{'C','R',1,1};put(p,4,c.sequence);put(p,8,c.tick);p[12]=static_cast<std::uint8_t>(c.x);p[13]=static_cast<std::uint8_t>(c.y);p[14]=c.buttons;return p;}
std::optional<Command> decode(std::span<const std::uint8_t> p){
 if(p.size()!=16||p[0]!='C'||p[1]!='R'||p[2]!=1||p[3]!=1||p[15]!=0||(p[14]&0xf0))return {};
 auto axis=[](std::uint8_t x){return x<128?int(x):int(x)-256;};int x=axis(p[12]),y=axis(p[13]);if(x< -100||x>100||y< -100||y>100)return {};
 return Command{get(p,4),get(p,8),static_cast<std::int8_t>(x),static_cast<std::int8_t>(y),p[14]};
}
bool CommandGate::accept(Command c,std::uint32_t now){
 auto forward=c.tick-now,backward=now-c.tick;
 if((forward>6&&backward>120)||c.x< -100||c.x>100||c.y< -100||c.y>100||(c.buttons&0xf0))return false;
 auto distance=c.sequence-sequence_;if(started_&&(distance==0||distance>=0x80000000u))return false;
 started_=true;sequence_=c.sequence;return true;
}
}
