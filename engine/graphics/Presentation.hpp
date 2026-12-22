#pragma once
#include "graphics/Resources.hpp"
#include "graphics/WorldLook.hpp"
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
 SDL_Texture* shadow_{};
 SDL_Texture* decor_{}; // optional, owned by Resources
 WorldLook look_=WorldLook::Classic;
 bool lowEffects_=false,compactFrames_=false;
 std::vector<SDL_FRect> shadowEdges_,softEdges_,litEdges_;
 void batch(const std::vector<SDL_FRect>&,Color);
public:
 explicit Canvas(SDL_Renderer* r):renderer_(r),resources_(r){}
 ~Canvas(){if(shadow_)SDL_DestroyTexture(shadow_);}
 bool init(const std::string& base);
 void setDecor(SDL_Texture* atlas){decor_=atlas&&FrameGrid{4,3}.cell(atlas->w,atlas->h)?atlas:nullptr;}
 void setLook(WorldLook l){look_=l;}
 void setLowEffects(bool low){lowEffects_=low;}
 bool lowEffects()const{return lowEffects_;}
 static int atlasCell(SDL_Texture* t,AtlasKind kind){return t?frameGrid(kind).cell(t->w,t->h):0;}
 // Pack maps are immutable during play. Caller owns the returned texture.
 SDL_Texture* mapThumbnail(const Tilemap&);
 void atlasImage(SDL_Texture*,AtlasKind,int column,int row,Bounds destination);
 SDL_Renderer* renderer()const{return renderer_;}
 SDL_Texture* sheet(const std::string& path,bool opaque=false){return resources_.load(path,true,opaque);}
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
