#pragma once
#include "world/Tilemap.hpp"
#include "content/Pack.hpp"
#include <vector>
#include <string>
#include <iosfwd>
namespace chronicles {
struct Cell {int x{},y{}; bool operator==(const Cell&)const=default;};
std::vector<Cell> findPath(const Tilemap&,Cell,Cell);
struct Citizen {int id{};std::string name,profession,faction;Cell position,home,work,market;int disposition=0;std::vector<Cell> route;};
struct Population {
 int minute=480; int reputation=0; std::vector<Citizen> citizens;
 void initialize(const Tilemap&);
 void initialize(const Tilemap&,const std::vector<CitizenDef>&);
 void advance(const Tilemap&,int minutes);
 bool greet(int id);
 bool write(std::ostream&)const;
 bool read(std::istream&,const Tilemap&);
 bool read(std::istream&,const Tilemap&,const std::vector<CitizenDef>&);
};
}
