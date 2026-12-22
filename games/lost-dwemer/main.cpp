#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "world/Tilemap.hpp"
#include "graphics/Resources.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
int main(int,char**) {
 if(!SDL_Init(SDL_INIT_VIDEO))return 1;
 SDL_Window* window=nullptr; SDL_Renderer* renderer=nullptr;
 if(!SDL_CreateWindowAndRenderer("TES Chronicles - The Lost Dwemer",960,540,SDL_WINDOW_RESIZABLE,&window,&renderer)){SDL_Quit();return 1;}
 SDL_SetRenderLogicalPresentation(renderer,640,360,SDL_LOGICAL_PRESENTATION_LETTERBOX);
 int result=0;
 {
 chronicles::Resources resources(renderer);
 std::string base=SDL_GetBasePath()?SDL_GetBasePath():"";
 chronicles::Tilemap map; std::ifstream file(base+"assets/complex.map");
 if(!map.load(file)){SDL_Log("Cannot load complex.map");result=2;}
 else {
 auto* floor=resources.load(base+"assets/floor.bmp");
 float x=80,y=80,tx=0,ty=0; bool running=true,touch=false;
 SDL_FingerID finger=0;
 Uint64 previous=SDL_GetTicksNS(); double acc=0; unsigned ticks=0;
 while(running){
 SDL_Event e;
 while(SDL_PollEvent(&e)){
 if(e.type==SDL_EVENT_QUIT)running=false;
 if(e.type==SDL_EVENT_FINGER_DOWN&&!touch){touch=true;finger=e.tfinger.fingerID;}
 if(touch&&(e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION)&&e.tfinger.fingerID==finger){tx=std::clamp((e.tfinger.x-.25f)*4,-1.f,1.f);ty=std::clamp((e.tfinger.y-.75f)*4,-1.f,1.f);}
 if(e.type==SDL_EVENT_FINGER_UP&&e.tfinger.fingerID==finger){touch=false;tx=ty=0;}
 if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){touch=false;tx=ty=0;}
 }
 const bool* k=SDL_GetKeyboardState(nullptr); if(k[SDL_SCANCODE_ESCAPE])running=false;
 float dx=float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A])+tx,dy=float(k[SDL_SCANCODE_S])-float(k[SDL_SCANCODE_W])+ty;
 float len=std::hypot(dx,dy);if(len>1){dx/=len;dy/=len;}
 auto now=SDL_GetTicksNS();acc+=std::min(double(now-previous)/1e9,.25);previous=now;
 while(acc>=1./60){if(!map.blocked(x+dx*2,y))x+=dx*2;if(!map.blocked(x,y+dy*2))y+=dy*2;acc-=1./60;++ticks;}
 float cx=std::clamp(x-320,0.f,std::max(0.f,map.width()*32.f-640)),cy=std::clamp(y-180,0.f,std::max(0.f,map.height()*32.f-360));
 SDL_SetRenderDrawColor(renderer,15,13,12,255);SDL_RenderClear(renderer);
 for(int layer=0;layer<2;++layer)
 for(int j=int(cy/32);j<std::min(map.height(),int(cy/32)+13);++j)
 for(int i=int(cx/32);i<std::min(map.width(),int(cx/32)+21);++i){
 char t=map.at(i,j);SDL_FRect rect{i*32.f-cx,j*32.f-cy,31,31};
 if(layer==0){if(floor)SDL_RenderTexture(renderer,floor,nullptr,&rect);else{SDL_SetRenderDrawColor(renderer,65,52,39,255);SDL_RenderFillRect(renderer,&rect);}}
 else if(t!='.'){if(t=='#')SDL_SetRenderDrawColor(renderer,125,94,46,255);else if(t=='m')SDL_SetRenderDrawColor(renderer,155,105,35,255);else SDL_SetRenderDrawColor(renderer,190,135+int(ticks/12%2)*50,45,255);SDL_RenderFillRect(renderer,&rect);}
 }
 SDL_FRect p{x-cx-7,y-cy-7,14,14};SDL_SetRenderDrawColor(renderer,220,190,100,255);SDL_RenderFillRect(renderer,&p);
 if(len>.01f){SDL_FRect foot{x-cx-5+float(ticks/8%2)*7,y-cy+6,4,4};SDL_SetRenderDrawColor(renderer,90,60,30,255);SDL_RenderFillRect(renderer,&foot);}
 SDL_RenderPresent(renderer);SDL_Delay(1);
 }
 }
 }
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
