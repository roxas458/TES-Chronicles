#pragma once
#include "graphics/Presentation.hpp"
#include "interface/Advances.hpp"
#include <cmath>
#include <string>
#include <string_view>
namespace resonance {
using namespace chronicles;
inline constexpr Color paper{239,235,222},silver{185,193,189},grey{145,156,152},bronze{202,172,123},teal{132,191,174},ink{8,13,14},thread{78,78,66};
enum class Face { Serif,Sans };
inline unsigned glyph(std::string_view s,size_t& i){
 unsigned a=(unsigned char)s[i++];if(a>=0xc0&&a<0xe0&&i<s.size())a=((a&31)<<6)|((unsigned char)s[i++]&63);
 else if(a>=128){while(i<s.size()&&((unsigned char)s[i]&0xc0)==0x80)++i;return '?'-32;}
 return a>=32&&a<=126?a-32:a>=0x410&&a<=0x44f?95+a-0x410:a==0x401?159:a==0x451?160:'?'-32;
}
class Plate {
 Canvas* c_{}; SDL_Texture* fonts_[2]{}; SDL_Texture* instrument_{};SDL_Texture* mist_{};
public:
 bool contrast=false;
 bool init(Canvas& canvas,const std::string& base){
  c_=&canvas;auto load=[&](const char* n){auto* t=c_->texture(base+"interface/"+n+".bmp");if(t)SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR);return t;};
  fonts_[0]=load("type-serif");fonts_[1]=load("type-sans");instrument_=load("instrument");mist_=load("mist");
  for(auto*t:{fonts_[0],fonts_[1],mist_})if(t)SDL_SetTextureBlendMode(t,SDL_BLENDMODE_ADD);
  return fonts_[0]&&fonts_[1]&&instrument_&&mist_;
 }
 static float width(std::string_view s,float size,Face f=Face::Sans,float tracking=0){
  float w=0;for(size_t i=0;i<s.size();){auto n=glyph(s,i);w+=advances[int(f)][n]*size/256.f+tracking;}return std::max(0.f,w-tracking);
 }
 static std::string fit(std::string_view s,float max,float size,Face f=Face::Sans){
  if(width(s,size,f)<=max)return std::string(s);float lim=max-width("...",size,f),w=0;size_t len=0;
  for(size_t i=0;i<s.size();){auto n=glyph(s,i);w+=advances[int(f)][n]*size/256.f;if(w>lim)break;len=i;}return std::string(s.substr(0,len))+"...";
 }
 void type(float x,float y,std::string_view s,float size,Color color=paper,Face f=Face::Sans,float tracking=0){
  auto* font=fonts_[int(f)];if(!font)return;float scale=size/32.f;
  if(contrast&&color.r<165)color={193,201,194,color.a};
  SDL_SetTextureColorMod(font,color.r,color.g,color.b);SDL_SetTextureAlphaMod(font,color.a);
  for(size_t i=0;i<s.size();){auto n=glyph(s,i);SDL_FRect src{float(n%16*40),float(n/16*44),40,44};
   c_->image(font,{x-2*scale,y,40*scale,44*scale},&src);x+=advances[int(f)][n]*size/256.f+tracking;}
 }
 void end(float right,float y,std::string_view s,float size,Color color,Face face=Face::Sans,float tracking=0){type(right-width(s,size,face,tracking),y,s,size,color,face,tracking);}
 void title(float x,float y,std::string_view s,float size=26){type(x,y,s,size,paper,Face::Serif);}
 void kicker(float x,float y,std::string_view s){type(x,y,s,8.5f,bronze,Face::Sans,1.3f);}
 void edge(float x,float y,float end,float alpha=1){c_->fill({x,y,end-x,1},{117,109,88,Uint8(180*alpha)});}
 void diamond(float x,float y,float r,Color col=bronze){c_->color(col);SDL_FPoint pts[]={{x,y-r},{x+r,y},{x,y+r},{x-r,y},{x,y-r}};SDL_RenderLines(c_->renderer(),pts,5);}
 void backdrop(float phase,bool reduce){
  c_->fill({0,0,800,450},{4,6,6});c_->image(instrument_,{85,17,322,367});
  float off=reduce?0.f:std::fmod(phase*3.1f,600.f);SDL_SetTextureColorMod(mist_,84,102,98);SDL_SetTextureAlphaMod(mist_,178);
  for(int i=-1;i<=1;i++)c_->image(mist_,{i*600.f+off,288,600,162});
  off=reduce?0.f:std::fmod(phase*1.6f,800.f);SDL_SetTextureColorMod(mist_,103,90,74);SDL_SetTextureAlphaMod(mist_,110);
  c_->image(mist_,{-off,317,800,133});c_->image(mist_,{800-off,317,800,133});
 }
 void page(std::string_view index,std::string_view name,std::string_view folio){
  c_->fill({0,0,800,450},{3,6,8,157});c_->fill({28,23,744,403},{12,17,18,249});
  c_->fill({28,23,744,2},{151,126,82});kicker(53,42,index);title(52,57,name);end(745,46,folio,9,grey,Face::Sans,1.2f);edge(52,101,747,.72f);edge(52,387,747,.55f);
 }
 void row(Bounds b,std::string_view text,bool active,bool enabled,bool thin=false){
  if(active)c_->fill(b,contrast?Color{60,64,55}:Color{45,48,42,235});
  if(active){c_->fill({b.x,b.y+3,2,b.h-6},teal);}
  type(b.x+9,b.y+(b.h-16)/2,fit(text,b.w-15,thin?10.3f:12),thin?10.3f:12,enabled?(active?paper:silver):grey);
 }
};
}
