#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "world/Tilemap.hpp"
#include "graphics/Resources.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include "rpg/Character.hpp"
#include "world/Npc.hpp"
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
 chronicles::Character character; character.initialize();
 int screen=0,field=0,facing=0; bool editing=false;
 const chronicles::Npc npc{1,"Dwemer artisan",160,80};
 char* pref=SDL_GetPrefPath("Chronicles","LostDwemer"); std::string savepath=pref?std::string(pref)+"character.sav":""; SDL_free(pref);
 float x=80,y=80,tx=0,ty=0; bool running=true,touch=false;
 SDL_FingerID finger=0;
 Uint64 previous=SDL_GetTicksNS(); double acc=0; unsigned ticks=0;
 while(running){
 SDL_Event e;
 while(SDL_PollEvent(&e)){
 if(e.type==SDL_EVENT_QUIT)running=false;
 if(e.type==SDL_EVENT_TEXT_INPUT&&screen==1&&editing&&character.name.size()+SDL_strlen(e.text.text)<=48)character.name+=e.text.text;
 if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
 auto key=e.key.key;
 if(screen==0){
 if(key==SDLK_N){screen=1;field=0;}
 if(key==SDLK_L&&!savepath.empty()){std::ifstream in(savepath);float a,b;chronicles::Character loaded;if(chronicles::load(in,loaded,a,b)&&!map.blocked(a,b)){character=loaded;x=a;y=b;screen=2;}}
 if(key==SDLK_ESCAPE)running=false;
 }else if(screen==1){
 if(key==SDLK_ESCAPE){SDL_StopTextInput(window);editing=false;screen=0;}
 else if(editing){if(key==SDLK_RETURN){SDL_StopTextInput(window);editing=false;}else if(key==SDLK_BACKSPACE&&!character.name.empty()){do{auto byte=static_cast<unsigned char>(character.name.back());character.name.pop_back();if((byte&0xC0)!=0x80)break;}while(!character.name.empty());}}
 else if(key==SDLK_UP)field=(field+5)%6;
 else if(key==SDLK_DOWN)field=(field+1)%6;
 else if(key==SDLK_LEFT||key==SDLK_RIGHT){int d=key==SDLK_RIGHT?1:-1;auto cycle=[d](int& v,int n){v=(v+d+n)%n;};if(field==1)cycle(character.race,int(chronicles::races.size()));if(field==2)cycle(character.gender,int(chronicles::genders.size()));if(field==3)cycle(character.profession,int(chronicles::classes.size()));if(field==4)cycle(character.origin,int(chronicles::origins.size()));}
 else if(key==SDLK_RETURN){if(field==0){editing=true;SDL_StartTextInput(window);}if(field==5&&!character.name.empty()){character.initialize();x=y=80;screen=2;}}
 }else{
 if(key==SDLK_ESCAPE)screen=0;
 if(key==SDLK_F5&&!savepath.empty()){std::ofstream out(savepath);chronicles::save(out,character,x,y);}
 }
 }
 if(e.type==SDL_EVENT_FINGER_DOWN&&!touch){touch=true;finger=e.tfinger.fingerID;}
 if(touch&&(e.type==SDL_EVENT_FINGER_DOWN||e.type==SDL_EVENT_FINGER_MOTION)&&e.tfinger.fingerID==finger){tx=std::clamp((e.tfinger.x-.25f)*4,-1.f,1.f);ty=std::clamp((e.tfinger.y-.75f)*4,-1.f,1.f);}
 if(e.type==SDL_EVENT_FINGER_UP&&e.tfinger.fingerID==finger){touch=false;tx=ty=0;}
 if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){touch=false;tx=ty=0;}
 }
 const bool* k=SDL_GetKeyboardState(nullptr); 
 float dx=float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A])+tx,dy=float(k[SDL_SCANCODE_S])-float(k[SDL_SCANCODE_W])+ty;
 float len=std::hypot(dx,dy);if(len>1){dx/=len;dy/=len;}
 auto now=SDL_GetTicksNS();acc+=std::min(double(now-previous)/1e9,.25);previous=now;
 while(acc>=1./60){if(screen==2){float ox=x,oy=y;if(!map.blocked(x+dx*2,y))x+=dx*2;if(!map.blocked(x,y+dy*2))y+=dy*2;character.tick(1.f/60,x!=ox||y!=oy);if(len>.01f)facing=std::abs(dx)>std::abs(dy)?(dx>0?1:3):(dy>0?2:0);}acc-=1./60;++ticks;}
 float cx=std::clamp(x-320,0.f,std::max(0.f,map.width()*32.f-640)),cy=std::clamp(y-180,0.f,std::max(0.f,map.height()*32.f-360));
 SDL_SetRenderDrawColor(renderer,15,13,12,255);SDL_RenderClear(renderer);
 auto label=[&](float a,float b,const std::string& str){SDL_SetRenderDrawColor(renderer,235,215,170,255);SDL_RenderDebugText(renderer,a,b,str.c_str());};
 if(screen!=2){
 label(40,35,"THE ELDER SCROLLS: THE LOST DWEMER");
 if(screen==0){label(40,90,"N - New game");label(40,115,"L - Load game");label(40,140,"Esc - Exit");}
 else {std::string rows[]={ "Name: "+character.name,"Race: "+std::string(chronicles::races[character.race]),"Gender: "+std::string(chronicles::genders[character.gender]),"Class: "+std::string(chronicles::classes[character.profession]),"Origin: "+std::string(chronicles::origins[character.origin]),"Begin journey"};
 for(int i=0;i<6;++i)label(40,85+i*25,(field==i?"> ":"  ")+rows[i]);
 label(40,260,editing?"Type name; Enter to finish":"Arrows to select/change; Enter to confirm");
 }
 SDL_RenderPresent(renderer);SDL_Delay(8);continue;
 }
 for(int layer=0;layer<2;++layer)
 for(int j=int(cy/32);j<std::min(map.height(),int(cy/32)+13);++j)
 for(int i=int(cx/32);i<std::min(map.width(),int(cx/32)+21);++i){
 char t=map.at(i,j);SDL_FRect rect{i*32.f-cx,j*32.f-cy,31,31};
 if(layer==0){if(floor)SDL_RenderTexture(renderer,floor,nullptr,&rect);else{SDL_SetRenderDrawColor(renderer,65,52,39,255);SDL_RenderFillRect(renderer,&rect);}}
 else if(t!='.'){if(t=='#')SDL_SetRenderDrawColor(renderer,125,94,46,255);else if(t=='m')SDL_SetRenderDrawColor(renderer,155,105,35,255);else SDL_SetRenderDrawColor(renderer,190,135+int(ticks/12%2)*50,45,255);SDL_RenderFillRect(renderer,&rect);}
 }
 SDL_FRect p{x-cx-7,y-cy-7,14,14};SDL_SetRenderDrawColor(renderer,220,190,100,255);SDL_RenderFillRect(renderer,&p);
 if(len>.01f){SDL_FRect foot{x-cx-5+float(ticks/8%2)*7,y-cy+6,4,4};SDL_SetRenderDrawColor(renderer,90,60,30,255);SDL_RenderFillRect(renderer,&foot);}
 SDL_FRect n{npc.x-cx-7,npc.y-cy-7,14,14};SDL_SetRenderDrawColor(renderer,120,165,180,255);SDL_RenderFillRect(renderer,&n);
 SDL_FRect direction{x-cx-2+(facing==1?7.f:facing==3?-7.f:0.f),y-cy-2+(facing==2?7.f:facing==0?-7.f:0.f),4,4};SDL_SetRenderDrawColor(renderer,255,240,180,255);SDL_RenderFillRect(renderer,&direction);
 auto bar=[&](float yy,float v,float max,Uint8 red,Uint8 green,Uint8 blue){SDL_FRect bg{10,yy,100,7};SDL_SetRenderDrawColor(renderer,35,35,35,255);SDL_RenderFillRect(renderer,&bg);bg.w=100*std::clamp(v/max,0.f,1.f);SDL_SetRenderDrawColor(renderer,red,green,blue,255);SDL_RenderFillRect(renderer,&bg);};
 bar(320,character.health,character.endurance*2.f,190,50,45);bar(332,character.magicka,character.intelligence*2.f,50,100,200);bar(344,character.stamina,character.endurance*2.f,65,170,80);
 label(125,344,"F5 Save | Esc Menu | Athletics "+std::to_string(character.skill[0]));
 SDL_RenderPresent(renderer);SDL_Delay(1);
 }
 }
 }
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
