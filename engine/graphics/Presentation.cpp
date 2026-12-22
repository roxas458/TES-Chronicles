#include "graphics/Presentation.hpp"
#include <algorithm>
#include <cmath>
namespace chronicles {
namespace {
struct Grade{Color sky,lamp,edge,mote;int day,night,range;};
Grade grade(WorldLook look){
 switch(look){
 case WorldLook::Halls:    return {{12,27,33},{98,222,193},{238,210,137,94},{178,196,154,100},24,34,49};
 case WorldLook::Brass:    return {{36,26,22},{255,193,111},{255,212,125,108},{247,195,120,110},16,37,44};
 case WorldLook::Ashland:  return {{39,36,49},{247,201,133},{223,196,160,79},{207,197,173,120},10,59,39};
 case WorldLook::Mountain: return {{40,23,35},{249,117,64},{231,146,101,90},{229,136,82,110},23,54,49};
 case WorldLook::Siphon:   return {{37,18,31},{255,130,64},{239,151,98,94},{246,164,92,140},28,46,51};
 case WorldLook::Archive:  return {{12,25,40},{124,190,236},{209,212,162,100},{182,203,222,105},23,37,54};
 default:                 return {{7,11,22},{97,230,193},{210,176,115,85},{205,181,124,80},18,55,47};
 }
}
SDL_Texture* contactShadow(SDL_Renderer* renderer){
 auto* mask=SDL_CreateSurface(28,10,SDL_PIXELFORMAT_RGBA32);if(!mask)return nullptr;
 for(int y=0;y<mask->h;++y)for(int x=0;x<mask->w;++x){
  float dx=(x-13.5f)/14.f,dy=(y-4.5f)/5.f;
  auto alpha=Uint8(120*std::clamp(1.f-dx*dx-dy*dy,0.f,1.f));
  SDL_WriteSurfacePixel(mask,x,y,13,12,16,alpha);
 }
 auto* t=SDL_CreateTextureFromSurface(renderer,mask);SDL_DestroySurface(mask);
 if(t){SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST);SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);}
 return t;
}
}
bool Canvas::init(const std::string& base){
 font_=texture(base+"font.bmp");light_=texture(base+"light.bmp");
 if(light_)SDL_SetTextureBlendMode(light_,SDL_BLENDMODE_ADD);
 if(!shadow_)shadow_=contactShadow(renderer_);
 SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND);
 return font_&&light_;
}
static SDL_FRect rect(Bounds b){return {b.x,b.y,b.w,b.h};}
void Canvas::fill(Bounds b,Color c){color(c);auto r=rect(b);SDL_RenderFillRect(renderer_,&r);}
void Canvas::outline(Bounds b,Color c){color(c);auto r=rect(b);SDL_RenderRect(renderer_,&r);}
void Canvas::panel(Bounds b,Color c){fill(b,c);outline(b,{176,133,77});if(b.w>8&&b.h>8)outline({b.x+3,b.y+3,b.w-6,b.h-6},{70,75,69});}
void Canvas::image(SDL_Texture* t,Bounds b,const SDL_FRect* src){if(t){auto r=rect(b);SDL_RenderTexture(renderer_,t,src,&r);}}
void Canvas::text(Vec2 pos,std::string_view s,Color c,float scale){
 if(!font_)return;SDL_SetTextureColorMod(font_,c.r,c.g,c.b);SDL_SetTextureAlphaMod(font_,c.a);
 float start=pos.x;
 for(std::size_t i=0;i<s.size();){unsigned cp=static_cast<unsigned char>(s[i++]);
  if(cp>=0xc0&&cp<0xe0&&i<s.size()){auto c2=static_cast<unsigned char>(s[i++]);cp=((cp&31)<<6)|(c2&63);}
  else if(cp>=0x80){while(i<s.size()&&(static_cast<unsigned char>(s[i])&0xc0)==0x80)++i;cp='?';}
  if(cp=='\n'){pos.x=start;pos.y+=16*scale;continue;}
  unsigned index=cp>=32&&cp<=126?cp-32:cp>=0x410&&cp<=0x44f?95+cp-0x410:cp==0x401?159:cp==0x451?160:'?'-32;
  SDL_FRect src{float(index%16*8),float(index/16*16),8,16};image(font_,{pos.x,pos.y,8*scale,16*scale},&src);pos.x+=8*scale;
 }
}
void Canvas::glow(Vec2 p,float radius,Color c){if(!light_)return;SDL_SetTextureColorMod(light_,c.r,c.g,c.b);SDL_SetTextureAlphaMod(light_,c.a);image(light_,{p.x-radius,p.y-radius,radius*2,radius*2});}
SDL_Texture* Canvas::mapThumbnail(const Tilemap& map){
 auto* surface=SDL_CreateSurface(map.width(),map.height(),SDL_PIXELFORMAT_RGBA32);if(!surface)return nullptr;
 for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
  char tile=map.at(x,y);Color c=tile=='#'||tile=='m'?Color{110,103,84}:tile=='+'?Color{122,177,154}:Color{45,56,59};
  SDL_WriteSurfacePixel(surface,x,y,c.r,c.g,c.b,255);
 }
 auto* result=SDL_CreateTextureFromSurface(renderer_,surface);SDL_DestroySurface(surface);
 if(result)SDL_SetTextureScaleMode(result,SDL_SCALEMODE_NEAREST);
 return result;
}
void Canvas::atlasImage(SDL_Texture* t,AtlasKind kind,int col,int row,Bounds dest){
 if((compactFrames_||lowEffects_)&&dest.w<=32&&dest.h<=32)t=resources_.compact(t);
 const auto grid=frameGrid(kind);const int n=atlasCell(t,kind);
 if(!n||col<0||col>=grid.columns||row<0||row>=grid.rows)return;
 SDL_FRect src{float(col*n),float(row*n),float(n),float(n)};image(t,dest,&src);
}
void Canvas::batch(const std::vector<SDL_FRect>& items,Color c){
 if(!items.empty()){color(c);SDL_RenderFillRects(renderer_,items.data(),int(items.size()));}
}
void Canvas::tiles(const Tilemap& map,SDL_Texture* atlas,const Camera& cam,int theme){
 SDL_FRect viewport{};SDL_GetRenderLogicalPresentationRect(renderer_,&viewport);
 const float sx=viewport.w>0?viewport.w/cam.width:1.f,sy=viewport.h>0?viewport.h/cam.height:1.f;
 compactFrames_=lowEffects_||sx<=1.f||sy<=1.f;
 // SDL's software backend truncates the blit origin and width separately.
 // At a fractional display scale, snap both physical edges of the opaque
 // tile instead. Its neighbor uses the same edge; sprites remain unmodified.
 const bool snapX=std::abs(32.f*sx-std::round(32.f*sx))>.0001f;
 const bool snapY=std::abs(32.f*sy-std::round(32.f*sy))>.0001f;
 auto snap=[](float pos,float scale,float& origin,float& extent){
  float a=std::floor(pos*scale),b=std::floor((pos+32.f)*scale);
  origin=(a+(a<0?-.001f:.001f))/scale;extent=(b-a+.001f)/scale;
 };
 if(compactFrames_)atlas=resources_.compact(atlas);
 auto* decoration=compactFrames_?resources_.compact(decor_):decor_;
 const auto n=atlasCell(atlas,AtlasKind::Terrain);if(!n)return;
 const auto row=std::clamp(theme,0,2);
 int left=std::max(0,int(cam.position.x/32)),top=std::max(0,int(cam.position.y/32));
 const int right=std::min(map.width(),int(std::ceil((cam.position.x+cam.width)/32)));
 const int bottom=std::min(map.height(),int(std::ceil((cam.position.y+cam.height)/32)));
 shadowEdges_.clear();softEdges_.clear();litEdges_.clear();
 auto solid=[](char c){return c=='#'||c=='m';};
 for(int y=top;y<bottom;++y)for(int x=left;x<right;++x){
  char t=map.at(x,y);int variant=t=='#'?3:t=='m'?4:t=='+'?5:floorVariant(x,y,look_);
  SDL_FRect src{float(variant*n),float(row*n),float(n),float(n)};
  auto p=cam.screen({float(x*32),float(y*32)});Bounds ground{p.x,p.y,32,32};
  if(snapX)snap(p.x,sx,ground.x,ground.w);if(snapY)snap(p.y,sy,ground.y,ground.h);
  image(atlas,ground,&src);
  if(look_==WorldLook::Classic){
   if(t=='.'&&map.at(x,y-1)=='#')shadowEdges_.push_back({p.x,p.y,32,5});
   continue;
  }
  // Shade exposed wall silhouettes, not joints between adjacent masonry cells.
  if(t=='#'){
   if(decoration&&!lowEffects_&&!solid(map.at(x,y+1))){
    const auto hash=patternHash(x,y,unsigned(look_)+37);
    if(hash%5==0){
     int cell=decoration->w/4;SDL_FRect prop{float((hash>>8)%4*cell),float(row*cell),float(cell),float(cell)};
     image(decoration,{p.x,p.y,32,32},&prop);
    }
   }
   if(!solid(map.at(x,y-1)))litEdges_.push_back({p.x,p.y,32,1});
   if(!solid(map.at(x,y+1)))shadowEdges_.push_back({p.x,p.y+27,32,5});
  }else if(!solid(t)){
   if(solid(map.at(x,y-1))){
    shadowEdges_.push_back({p.x,p.y,32,3});
    if(!lowEffects_)softEdges_.push_back({p.x,p.y+3,32,4});
   }
   if(solid(map.at(x-1,y)))softEdges_.push_back({p.x,p.y,3,32});
  }
 }
 batch(shadowEdges_,{7,10,18,look_==WorldLook::Classic?Uint8(72):Uint8(86)});
 batch(softEdges_,{14,15,23,37});batch(litEdges_,grade(look_).edge);
}
void Canvas::drawScene(const Scene& scene,const std::vector<SDL_Texture*>& tex,const Camera& cam){
 for(const auto& e:scene.ordered()){auto p=cam.screen(e.position);if(p.x< -16||p.y< -16||p.x>cam.width+16||p.y>cam.height+32||e.sprite.texture>=tex.size())continue;
  if(shadow_&&look_!=WorldLook::Classic)image(shadow_,{p.x-11,p.y-3,24,7});
  else {fill({p.x-10,p.y-2,20,5},{0,0,0,85});fill({p.x-7,p.y-4,14,8},{0,0,0,60});}
  atlasImage(tex[e.sprite.texture],AtlasKind::Actor,std::clamp(e.sprite.frame,0,2),std::clamp(e.sprite.direction,0,3),
            {p.x-16,p.y-28,32,32});
 }
}
void Canvas::lighting(const Tilemap& m,const Camera& cam,Vec2 player,int minute,int theme,std::uint64_t tick){
 if(look_!=WorldLook::Classic){
  const auto g=grade(look_);const float night=duskWeight(minute);
  auto sky=g.sky;sky.a=Uint8(g.day+(g.night-g.day)*night);fill({0,0,cam.width,cam.height},sky);
  // Offscreen lamps may cast light through the edge of the viewport. Paired rune
  // strips share broad pools instead of drawing one large overlapping light per tile.
  int left=std::max(0,int(cam.position.x/32)-2),top=std::max(0,int(cam.position.y/32)-2);
  int right=std::min(m.width(),int((cam.position.x+cam.width)/32)+3);
  int bottom=std::min(m.height(),int((cam.position.y+cam.height)/32)+3);
  for(int y=top;y<bottom;++y)for(int x=left;x<right;++x){
   if(m.at(x,y)!='+')continue;
   if((m.at(x-1,y)=='+'||m.at(x,y-1)=='+')&&(x%3||y%3))continue;
   auto p=cam.screen({x*32.f+16,y*32.f+16});auto lamp=g.lamp;
   float breath=.5f+.5f*std::sin((float(tick%360)*.017453293f)+float(patternHash(x,y,0)%256)*.02454f);
   int radius=lowEffects_?33:g.range+int(4*breath);lamp.a=Uint8(115+night*35+breath*12);
   glow(p,float(radius),lamp);
   if(!lowEffects_){lamp.a=128;glow(p,18+breath*2,lamp);}
  }
  glow(cam.screen(player),lowEffects_?25:38,{227,205,158,Uint8(65+night*33)});
  if(lowEffects_)return;
  const bool ash=look_==WorldLook::Ashland;
  const bool ember=look_==WorldLook::Mountain||look_==WorldLook::Siphon;
  const int count=ember?18:(ash?16:10);
  auto wrap=[](int v,int n){int r=v%n;return r<0?r+n:r;};
  int w=std::max(1,int(cam.width)),h=std::max(1,int(cam.height));
  for(int i=0;i<count;++i){
   const auto hash=patternHash(i,17,unsigned(look_));
   int drift=int((tick/(ash?3:12))%unsigned(w));
   int rise=int((tick/(ember?3:12))%unsigned(h));
   int x=wrap(int(hash%1009)+drift-int(cam.position.x*.55f),w);
   int y=wrap(int((hash>>12)%503)+(ember?-rise:rise)-int(cam.position.y*.5f),h);
   fill({float(x),float(y),ash?2.f:1.f,ember&&i%5==0?2.f:1.f},g.mote);
  }
  return;
 }
 int shade=theme==0?36:(minute<360||minute>=1140?85:14);
 fill({0,0,cam.width,cam.height},{7,11,22,Uint8(shade)});
 int l=std::max(0,int(cam.position.x/32)),t=std::max(0,int(cam.position.y/32));
 for(int y=t;y<std::min(m.height(),t+int(cam.height/32)+2);++y)for(int x=l;x<std::min(m.width(),l+int(cam.width/32)+2);++x)
 if(m.at(x,y)=='+'){auto p=cam.screen({x*32.f+16,y*32.f+16});glow(p,47+float((tick/5+x+y)%9),theme==2?Color{255,113,53,160}:Color{97,230,193,155});}
 glow(cam.screen(player),45,{230,206,142,100});
 // deterministic ambient motes (no simulation state)
 for(unsigned i=0;i<24;++i){float x=float((i*149+tick/3)%unsigned(cam.width));float y=float((i*83+tick/8)%unsigned(cam.height));fill({x,y,1,1},{205,181,124,80});}
}
}
