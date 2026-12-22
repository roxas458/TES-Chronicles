#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>
namespace chronicles {
class Resources {
 SDL_Renderer* renderer_;
 std::unordered_map<std::string,SDL_Texture*> textures_;
public:
 explicit Resources(SDL_Renderer* r):renderer_(r){}
 Resources(const Resources&)=delete;
 Resources& operator=(const Resources&)=delete;
 ~Resources(){for(auto& [key,t]:textures_) SDL_DestroyTexture(t);}
 SDL_Texture* load(const std::string& path){
  if(auto it=textures_.find(path);it!=textures_.end()) return it->second;
  SDL_Surface* s=SDL_LoadBMP(path.c_str()); if(!s)return nullptr;
  SDL_SetSurfaceColorKey(s,true,SDL_MapSurfaceRGB(s,255,0,255));
  SDL_Texture* t=SDL_CreateTextureFromSurface(renderer_,s); SDL_DestroySurface(s);
  if(t){SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST);textures_.emplace(path,t);} return t;
 }
};
}
