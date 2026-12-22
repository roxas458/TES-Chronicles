#include "platform/Input.hpp"
namespace chronicles {
void PlatformInput::event(const SDL_Event& e,bool allowTouch){
 if(e.type==SDL_EVENT_GAMEPAD_ADDED&&!gamepad_)gamepad_=SDL_OpenGamepad(e.gdevice.which);
 if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&gamepad_&&SDL_GetGamepadID(gamepad_)==e.gdevice.which){SDL_CloseGamepad(gamepad_);gamepad_=nullptr;}
 if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST)clear();
 if(e.type==SDL_EVENT_FINGER_DOWN&&allowTouch&&!fingerDown_){finger_=e.tfinger.fingerID;origin_={e.tfinger.x,e.tfinger.y};fingerDown_=true;}
 if(fingerDown_&&(e.type==SDL_EVENT_FINGER_MOTION||e.type==SDL_EVENT_FINGER_UP)&&e.tfinger.fingerID==finger_){
  if(e.type==SDL_EVENT_FINGER_UP)clear();else touch_=normalized({(e.tfinger.x-origin_.x)/48.f,(e.tfinger.y-origin_.y)/48.f});
 }
}
Vec2 PlatformInput::motion()const{
 const bool* k=SDL_GetKeyboardState(nullptr);Vec2 v{float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A]),float(k[SDL_SCANCODE_S])-float(k[SDL_SCANCODE_W])};
 if(gamepad_){auto get=[&](SDL_GamepadAxis a){float x=SDL_GetGamepadAxis(gamepad_,a)/32767.f;return std::abs(x)<.18f?0.f:x;};v.x+=get(SDL_GAMEPAD_AXIS_LEFTX);v.y+=get(SDL_GAMEPAD_AXIS_LEFTY);}
 return normalized({v.x+touch_.x,v.y+touch_.y});
}
}
