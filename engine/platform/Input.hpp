#pragma once
#include <SDL3/SDL.h>
#include "core/Runtime.hpp"
namespace chronicles {
class PlatformInput {
 SDL_Gamepad* gamepad_{};
 bool fingerDown_{};
 SDL_FingerID finger_{};
 Vec2 origin_{},touch_{};
public:
 ~PlatformInput(){if(gamepad_)SDL_CloseGamepad(gamepad_);}
 PlatformInput()=default;
 PlatformInput(const PlatformInput&)=delete;
 PlatformInput& operator=(const PlatformInput&)=delete;
 void event(const SDL_Event& e,bool allowTouch);
 Vec2 motion()const;
 void clear(){fingerDown_=false;touch_={};}
 bool usingTouch()const{return fingerDown_;}
 Vec2 touchOrigin()const{return origin_;}
};
}
