#pragma once
#include "graphics/Resources.hpp"
#include "core/Runtime.hpp"
#include "world/Tilemap.hpp"
#include <string_view>
namespace chronicles {
struct Color{Uint8 r,g,b,a=255;};
class Canvas {
 SDL_Renderer* renderer_;
 Resources resources_;
 SDL_Texture* font_{};
 SDL_Texture* light_{};
public:
 explicit Canvas(SDL_Renderer* r):renderer_(r),resources_(r){}
 bool init(const std::string& base);
 SDL_Renderer* renderer()const{return renderer_;}
 SDL_Texture* texture(const std::string& path){return resources_.load(path);}
 void color(Color c){SDL_SetRenderDrawColor(renderer_,c.r,c.g,c.b,c.a);}
 void fill(Bounds,Color);
 void outline(Bounds,Color);
 void panel(Bounds,Color={23,31,34,245});
 void text(Vec2,std::string_view,Color={224,216,190,255},float scale=1);
 void image(SDL_Texture*,Bounds,const SDL_FRect* source=nullptr);
 void glow(Vec2,float,Color);
 void tiles(const Tilemap&,SDL_Texture*,const Camera&,int theme);
 void drawScene(const Scene&,const std::vector<SDL_Texture*>&,const Camera&);
 void lighting(const Tilemap&,const Camera&,Vec2,int minute,int theme,std::uint64_t tick);
};
}
