#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>
namespace chronicles {
enum class WorldLook { Classic, Halls, Brass, Ashland, Mountain, Siphon, Archive };
constexpr WorldLook regionLook(std::string_view id){
 if(id=="complex")return WorldLook::Halls;
 if(id=="city")return WorldLook::Brass;
 if(id=="settlement")return WorldLook::Ashland;
 if(id=="mountain")return WorldLook::Mountain;
 if(id=="siphon")return WorldLook::Siphon;
 if(id=="archive")return WorldLook::Archive;
 return WorldLook::Classic;
}
enum class AtlasKind{Terrain,Actor};
struct FrameGrid {
 int columns,rows;
 constexpr int cell(int width,int height)const{
  if(width<=0||height<=0||width%columns||height%rows||width/columns!=height/rows)return 0;
  auto size=width/columns;return size==32||size==64?size:0;
 }
};
constexpr FrameGrid frameGrid(AtlasKind k){return k==AtlasKind::Terrain?FrameGrid{6,3}:FrameGrid{3,4};}
constexpr std::uint32_t patternHash(int x,int y,unsigned salt){
 std::uint32_t v=std::uint32_t(x)*0x9e3779b9u^std::uint32_t(y)*0x85ebca6bu^salt*0x27d4eb2du;
 v^=v>>16;v*=0x7feb352du;return v^(v>>15);
}
constexpr int floorVariant(int x,int y,WorldLook look){
 if(look==WorldLook::Classic)return (x*19+y*11)%3;
 unsigned pattern=patternHash(x,y,unsigned(look))%12;
 return pattern<6?0:pattern<10?1:2;
}
// 0 in daylight, 1 at night; smooth transitions rather than a single-frame sunset.
constexpr float duskWeight(int minute){
 if(minute<300||minute>=1200)return 1.f;
 if(minute<480)return (480-minute)/180.f;
 if(minute<=1020)return 0.f;
 return (minute-1020)/180.f;
}
}
