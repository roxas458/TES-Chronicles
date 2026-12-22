#include "net/Protocol.hpp"
int main(){using namespace chronicles::net;Command c{42,500,-100,100,3};auto p=encode(c);auto d=decode(p);
 if(!d||*d!=c)return 1;p[2]=2;if(decode(p))return 2;p=encode(c);p[12]=128;if(decode(p))return 3;
 CommandGate gate;if(!gate.accept(c,500)||gate.accept(c,500)||gate.accept({43,700,0,0,0},500)||!gate.accept({43,501,0,0,0},500))return 4;
 CommandGate wrap;if(!wrap.accept({0xffffffffu,5,0,0,0},5)||!wrap.accept({0,6,0,0,0},6))return 5;return 0;}
