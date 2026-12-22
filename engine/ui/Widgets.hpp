#pragma once
#include "graphics/Presentation.hpp"
namespace chronicles {
class Widgets {
 Canvas& canvas_;
public:
 explicit Widgets(Canvas& c):canvas_(c){}
 void button(Bounds r,std::string_view label,bool selected=false,bool enabled=true){
  canvas_.fill(r,selected?Color{88,78,56}:Color{33,43,47});canvas_.outline(r,selected?Color{226,186,118}:Color{108,102,79});
  canvas_.text({r.x+8,r.y+(r.h-16)/2},label,enabled?Color{238,222,184}:Color{127,133,130});
 }
 void bar(Bounds r,float value,float maximum,Color c){canvas_.fill(r,{13,19,22});canvas_.outline(r,{86,91,86});r.x+=2;r.y+=2;r.h-=4;r.w=(r.w-4)*std::clamp(maximum>0?value/maximum:0.f,0.f,1.f);if(r.w>0)canvas_.fill(r,c);}
};
}
