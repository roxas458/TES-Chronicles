#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "world/RuntimeWorld.hpp"
#include "graphics/Presentation.hpp"
#include "ui/Widgets.hpp"
#include "platform/Input.hpp"
#include <iostream>
using namespace chronicles;
int main(int argc,char** argv){
 const bool smoke=argc==2&&std::string_view(argv[1])=="--smoke";
 if(!SDL_Init(SDL_INIT_VIDEO)){return 1;}SDL_InitSubSystem(SDL_INIT_GAMEPAD);
 SDL_Window* window=nullptr;SDL_Renderer* renderer=nullptr;
 if(!SDL_CreateWindowAndRenderer("Chronicles Engine - Lantern Isle",960,540,SDL_WINDOW_RESIZABLE,&window,&renderer)){SDL_Quit();return 1;}
 SDL_SetRenderLogicalPresentation(renderer,640,360,SDL_LOGICAL_PRESENTATION_LETTERBOX);
 int result=0;
 {
  std::string base=SDL_GetBasePath()?SDL_GetBasePath():"",assets=base+"assets/",error;
  Pack p;RuntimeWorld w;Canvas canvas(renderer);PlatformInput input;FixedStep step;Camera camera;Scene scene;
  if(!p.load(assets,error)||!w.initialize(p,error)||!canvas.init(assets)){SDL_Log("%s",error.c_str());result=2;}
  else {
   auto* atlas=canvas.texture(assets+"terrain.bmp");auto* traveler=canvas.texture(assets+"traveler.bmp");
   if(!atlas||!traveler)result=3;
   else{
    bool running=true;unsigned frames=0;Vec2 player=p.regions[0].spawn;Inventory bag(p.items);bag.add(0,20);bag.add(2,1);std::vector<SDL_Texture*> textures{traveler};
    auto previous=SDL_GetTicksNS();int dir=2;bool moving=false;
    while(running){
     SDL_Event e;while(SDL_PollEvent(&e)){input.event(e,false);if(e.type==SDL_EVENT_QUIT)running=false;
      if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){if(e.key.key==SDLK_ESCAPE)running=false;if(e.key.key==SDLK_TAB)w.enter((w.activeIndex()+1)%w.count(),player);}}
     auto now=SDL_GetTicksNS();step.advance(double(now-previous)/1e9,[&](std::uint64_t t){auto v=input.motion();auto pos=moveWithCollision(w.active().map,player,v,100,1.f/60);moving=pos.x!=player.x||pos.y!=player.y;player=pos;if(moving)dir=std::abs(v.x)>std::abs(v.y)?(v.x>0?1:3):(v.y>0?2:0);if(t%120==0)w.advance(1);});previous=now;
     canvas.color({20,29,34});SDL_RenderClear(renderer);camera.follow(player,{w.active().map.width()*32.f,w.active().map.height()*32.f});
     canvas.tiles(w.active().map,atlas,camera,w.activeIndex()==0?1:0);scene.clear();
     for(auto& c:w.active().population.citizens)scene.create({c.position.x*32.f+16,c.position.y*32.f+16},{0,2,0});
     scene.create(player,{0,dir,moving?1+int(step.tick()/8%2):0});canvas.drawScene(scene,textures,camera);canvas.lighting(w.active().map,camera,player,w.active().population.minute,1,step.tick());
     canvas.panel({16,225,608,120});canvas.text({28,236},p.title+" / "+p.regions[w.activeIndex()].name,{218,178,105},1.25f);
     canvas.text({28,262},"WASD: explore | Tab: switch region | Esc: quit");
     canvas.text({28,282},"Independent maps, citizens and catalog; same engine.");
     canvas.text({28,302},(*p.items)[2].name+" x "+std::to_string(bag.count(2))+" | "+(*p.items)[0].name+" x "+std::to_string(bag.count(0)));
     SDL_RenderPresent(renderer);if(smoke&&++frames>=8)break;SDL_Delay(12);
    }
   }
  }
 }
 SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();return result;
}
