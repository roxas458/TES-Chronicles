#include "graphics/Presentation.hpp"
#include <iostream>
#include <sstream>
#include <filesystem>
using namespace chronicles;
static SDL_Color swatch(int col,int row){return {Uint8(25+col*28),Uint8(35+row*40),174,255};}
static SDL_Texture* atlas(SDL_Renderer* r,int cols,int rows,int cell){
 SDL_Surface* s=SDL_CreateSurface(cols*cell,rows*cell,SDL_PIXELFORMAT_RGBA32);if(!s)return nullptr;
 for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){auto c=swatch(x,y);SDL_Rect a{x*cell,y*cell,cell,cell};
  SDL_FillSurfaceRect(s,&a,SDL_MapSurfaceRGBA(s,c.r,c.g,c.b,255));}
 SDL_Texture* t=SDL_CreateTextureFromSurface(r,s);SDL_DestroySurface(s);return t;
}
static bool pixel(SDL_Surface* s,int x,int y,SDL_Color want){
 Uint8 r,g,b,a;if(!SDL_ReadSurfacePixel(s,x,y,&r,&g,&b,&a))return false;
 if(r!=want.r||g!=want.g||b!=want.b){std::cerr<<"pixel "<<x<<","<<y<<" was "<<int(r)<<","<<int(g)<<","<<int(b)<<" expected "<<int(want.r)<<","<<int(want.g)<<","<<int(want.b)<<"\n";return false;}return true;
}
int main(){
 SDL_Surface* s=SDL_CreateSurface(128,96,SDL_PIXELFORMAT_RGBA32);if(!s)return 1;
 SDL_Renderer* r=SDL_CreateSoftwareRenderer(s);if(!r)return 2;
 {
  Canvas canvas(r);Camera cam{{},128,96};std::istringstream input(".#m+\n....\n....\n");Tilemap map;
  if(!map.load(input))return 3;
  // Static terrain and markers should be distinguishable on the compact minimap.
  std::istringstream miniMapInput(".#m+\n....\n");Tilemap miniMap;if(!miniMap.load(miniMapInput))return 7;
  auto mini=canvas.mapThumbnail(miniMap);if(!mini||mini->w!=4||mini->h!=2)return 8;
  canvas.image(mini,{0,0,4,2});SDL_RenderPresent(r);
  if(!pixel(s,0,0,{45,56,59,255})||!pixel(s,1,0,{110,103,84,255})||!pixel(s,3,0,{122,177,154,255}))return 9;
  SDL_DestroyTexture(mini);

  for(int cell:{32,64}){
   auto t=atlas(r,6,3,cell),a=atlas(r,3,4,cell);if(!t||!a)return 4;
   canvas.tiles(map,t,cam,2);SDL_RenderPresent(r);
   if(!pixel(s,48,16,swatch(3,2))||!pixel(s,80,16,swatch(4,2))||!pixel(s,112,16,swatch(5,2)))return 5;
   Scene scene;scene.create({64,70},{0,3,2});canvas.drawScene(scene,{a},cam);SDL_RenderPresent(r);
   if(!pixel(s,60,55,swatch(2,3)))return 6;
   SDL_DestroyTexture(a);SDL_DestroyTexture(t);
  }
 }
 // Test the real file-loading/cache path: at 2x logical scale the HD grid's
 // one-pixel stripes must remain distinct, while Low FX may use a 32px sample.
 SDL_DestroyRenderer(r);SDL_DestroySurface(s);
 s=SDL_CreateSurface(160,128,SDL_PIXELFORMAT_RGBA32);if(!s)return 10;
 r=SDL_CreateSoftwareRenderer(s);if(!r)return 11;
 SDL_SetRenderLogicalPresentation(r,80,64,SDL_LOGICAL_PRESENTATION_LETTERBOX);
 {
  auto* stripes=SDL_CreateSurface(384,192,SDL_PIXELFORMAT_RGBA32);if(!stripes)return 12;
  for(int x=0;x<384;++x){SDL_Rect stripe{x,0,1,192};
   SDL_FillSurfaceRect(stripes,&stripe,SDL_MapSurfaceRGB(stripes,x%2?255:1,15,x%2?1:255));}
  auto path=std::filesystem::temp_directory_path()/("tes-hd-"+std::to_string(SDL_GetTicksNS())+".bmp");
  bool wrote=SDL_SaveBMP(stripes,path.string().c_str());SDL_DestroySurface(stripes);if(!wrote)return 13;
  Canvas canvas(r);auto* t=canvas.sheet(path.string(),true);std::filesystem::remove(path);if(!t)return 14;
  std::istringstream input("....\n....\n");Tilemap map;if(!map.load(input))return 15;
  auto sample=[&](int x){Uint8 rr,gg,bb,aa;SDL_ReadSurfacePixel(s,x,16,&rr,&gg,&bb,&aa);return int(rr);};
  canvas.tiles(map,t,Camera{{},80,64},0);SDL_RenderPresent(r);
  if(sample(30)==sample(31)){std::cerr<<"lost one-pixel HD detail at 2x display scale\n";return 16;}
  canvas.setLowEffects(true);canvas.tiles(map,t,Camera{{},80,64},0);SDL_RenderPresent(r);
  if(sample(30)!=sample(31)){std::cerr<<"reduced mode skipped compact atlas\n";return 17;}
 }
 // 1.6x is the game's default window. A software blitter can truncate each
 // tile's origin and width independently, leaving the clear color on grid edges.
 SDL_DestroyRenderer(r);SDL_DestroySurface(s);
 s=SDL_CreateSurface(512,256,SDL_PIXELFORMAT_RGBA32);if(!s)return 18;
 r=SDL_CreateSoftwareRenderer(s);if(!r)return 19;
 SDL_SetRenderLogicalPresentation(r,320,160,SDL_LOGICAL_PRESENTATION_LETTERBOX);
 {
  Canvas canvas(r);auto* t=atlas(r,6,3,64);if(!t)return 20;
  std::istringstream input(std::string("..........\n..........\n..........\n..........\n..........\n"));Tilemap map;
  if(!map.load(input))return 21;
  SDL_SetRenderDrawColor(r,0,254,0,255);SDL_RenderClear(r);
  canvas.tiles(map,t,Camera{{},320,160},0);SDL_RenderPresent(r);
  for(int y=15;y<255;++y)for(int x=0;x<512;++x){
   Uint8 rr,gg,bb,aa;SDL_ReadSurfacePixel(s,x,y,&rr,&gg,&bb,&aa);
   if(gg==254&&rr==0&&bb==0){std::cerr<<"unpainted tile seam at "<<x<<","<<y<<"\n";return 22;}
  }
  SDL_DestroyTexture(t);
 }
 SDL_DestroyRenderer(r);SDL_DestroySurface(s);return 0;
}
