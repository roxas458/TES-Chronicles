#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>
namespace chronicles {
class Resources {
 SDL_Renderer* renderer_;
 std::unordered_map<std::string,SDL_Texture*> textures_;
 std::unordered_map<SDL_Texture*,SDL_Texture*> compact_;
 SDL_Texture* fromSurface(SDL_Surface* s,bool opaque){
  if(!opaque)SDL_SetSurfaceColorKey(s,true,SDL_MapSurfaceRGB(s,255,0,255));
  auto* t=SDL_CreateTextureFromSurface(renderer_,s);
  if(t){SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST);if(opaque)SDL_SetTextureBlendMode(t,SDL_BLENDMODE_NONE);}
  return t;
 }
public:
 explicit Resources(SDL_Renderer* r):renderer_(r){}
 Resources(const Resources&)=delete;
 Resources& operator=(const Resources&)=delete;
 ~Resources(){for(auto& [key,t]:compact_)SDL_DestroyTexture(t);for(auto& [key,t]:textures_)SDL_DestroyTexture(t);}
 SDL_Texture* compact(SDL_Texture* full)const{
  auto it=compact_.find(full);return it==compact_.end()?full:it->second;
 }
 SDL_Texture* load(const std::string& path,bool hdFrames=false,bool opaque=false){
  if(auto it=textures_.find(path);it!=textures_.end())return it->second;
  SDL_Surface* s=SDL_LoadBMP(path.c_str());if(!s)return nullptr;
  SDL_Texture* t=fromSurface(s,opaque);
  if(t){
   textures_.emplace(path,t);
   // Exact half-size, nearest-sampled fallback. It costs one quarter of the
   // full atlas, and avoids rescaling every tile on a software renderer.
   bool hd=hdFrames&&((s->w==384&&s->h==192)||(s->w==256&&s->h==192)||(s->w==192&&s->h==256));
   if(hd){
    if(!opaque)SDL_SetSurfaceColorKey(s,false,0); // Keep the key's RGB through the downsample.
    if(auto* small=SDL_ScaleSurface(s,s->w/2,s->h/2,SDL_SCALEMODE_NEAREST)){
     if(auto* alt=fromSurface(small,opaque))compact_.emplace(t,alt);
     SDL_DestroySurface(small);
    }
   }
  }
  SDL_DestroySurface(s);return t;
 }
};
}
