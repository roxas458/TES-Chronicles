#pragma once
#include "world/Population.hpp"
#include <array>
namespace chronicles {
inline constexpr std::array<const char*,4> regionNames{"Dwemer complex","Dwemer city","Chimer settlement","Red Mountain"};
inline constexpr std::array<const char*,4> regionFiles{"complex.map","city.map","settlement.map","mountain.map"};
struct Regions {
 int current=0; std::array<Population,4> populations; std::array<bool,4> visited{};
 void advanceInactive(const std::string&,int minute);
 bool write(std::ostream&,const Population&)const;
 bool read(std::istream&,const std::string&);
 bool enter(int id,const std::string& directory,Tilemap& map,Population& population);
};
}
