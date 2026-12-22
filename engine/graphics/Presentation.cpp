#include "graphics/Presentation.hpp"
#include <algorithm>
#include <cmath>
namespace chronicles {
bool Canvas::init(const std::string& base){font_=texture(base+"font.bmp");light_=texture(base+"light.bmp");if(light_)SDL_SetTextureBlendMode(light_,SDL_BLENDMODE_ADD);SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND);return font_&&light_;}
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
void Canvas::tiles(const Tilemap& map,SDL_Texture* atlas,const Camera& cam,int theme){
 int left=std::max(0,int(cam.position.x/32)),top=std::max(0,int(cam.position.y/32));
 for(int y=top;y<std::min(map.height(),top+int(cam.height/32)+2);++y)
 for(int x=left;x<std::min(map.width(),left+int(cam.width/32)+2);++x){
  char t=map.at(x,y);int variant=t=='#'?3:t=='m'?4:t=='+'?5:(x*19+y*11)%3;
  SDL_FRect src{float(variant*32),float(std::clamp(theme,0,2)*32),32,32};auto p=cam.screen({float(x*32),float(y*32)});image(atlas,{p.x,p.y,32,32},&src);
  if(t=='.'&&map.at(x,y-1)=='#')fill({p.x,p.y,32,5},{0,0,0,72});
 }
}
void Canvas::drawScene(const Scene& scene,const std::vector<SDL_Texture*>& tex,const Camera& cam){
 for(const auto& e:scene.ordered()){auto p=cam.screen(e.position);if(p.x< -16||p.y< -16||p.x>cam.width+16||p.y>cam.height+32||e.sprite.texture>=tex.size())continue;
  fill({p.x-10,p.y-2,20,5},{0,0,0,85});fill({p.x-7,p.y-4,14,8},{0,0,0,60});
  SDL_FRect src{float(std::clamp(e.sprite.frame,0,2)*32),float(std::clamp(e.sprite.direction,0,3)*32),32,32};image(tex[e.sprite.texture],{p.x-16,p.y-28,32,32},&src);
 }
}
void Canvas::lighting(const Tilemap& m,const Camera& cam,Vec2 player,int minute,int theme,std::uint64_t tick){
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
