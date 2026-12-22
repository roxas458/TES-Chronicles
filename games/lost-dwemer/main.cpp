#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "core/World.hpp"
#include <algorithm>
int main(int, char**) {
 if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
 SDL_Window* window = nullptr;
 SDL_Renderer* renderer = nullptr;
 if (!SDL_CreateWindowAndRenderer("TES Chronicles - The Lost Dwemer", 960, 540, SDL_WINDOW_RESIZABLE, &window, &renderer)) { SDL_Quit(); return 1; }
 SDL_SetRenderLogicalPresentation(renderer,640,360,SDL_LOGICAL_PRESENTATION_LETTERBOX);
 chronicles::World world;
 bool running = true;
 Uint64 previous = SDL_GetTicksNS();
 double accumulator = 0;
 constexpr double tick = 1.0/60.0;
 while(running) {
  SDL_Event event;
  while(SDL_PollEvent(&event)) if(event.type == SDL_EVENT_QUIT) running = false;
  const bool* keys = SDL_GetKeyboardState(nullptr);
  if(keys[SDL_SCANCODE_ESCAPE]) running = false;
  chronicles::Input input{float(keys[SDL_SCANCODE_D])-float(keys[SDL_SCANCODE_A]),float(keys[SDL_SCANCODE_S])-float(keys[SDL_SCANCODE_W])};
  auto now = SDL_GetTicksNS();
  accumulator += std::min(double(now-previous)/1e9,0.25);
  previous = now;
  while(accumulator >= tick) { world.step(input,float(tick)); accumulator -= tick; }
  SDL_SetRenderDrawColor(renderer,24,22,20,255);
  SDL_RenderClear(renderer);
  SDL_SetRenderDrawColor(renderer,55,49,39,255);
  for(int y=0;y<360;y+=32) for(int x=0;x<640;x+=32) { SDL_FRect tile{float(x),float(y),31,31}; SDL_RenderFillRect(renderer,&tile); }
  SDL_SetRenderDrawColor(renderer,220,170,75,255);
  SDL_FRect player{world.x-8,world.y-8,16,16};
  SDL_RenderFillRect(renderer,&player);
  SDL_RenderPresent(renderer);
  SDL_Delay(1);
 }
 SDL_DestroyRenderer(renderer);
 SDL_DestroyWindow(window);
 SDL_Quit();
 return 0;
}
