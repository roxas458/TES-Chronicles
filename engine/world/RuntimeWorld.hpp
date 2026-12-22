#pragma once
#include "content/Pack.hpp"
#include "world/Actor.hpp"
#include <cstdint>
namespace chronicles {
struct RegionState {
 Tilemap map;
 Population population;
 Inventory chest,merchant,ground;
 Actor actor;
 explicit RegionState(std::shared_ptr<const ItemCatalog> items):chest(items),merchant(items),ground(items){}
};
class RuntimeWorld {
 Pack pack_;
 std::vector<RegionState> states_;
 std::size_t active_{};
 std::uint64_t time_=480;
public:
 bool initialize(const Pack&,std::string& error);
 const Pack& pack()const{return pack_;}
 std::size_t activeIndex()const{return active_;}
 std::uint64_t time()const{return time_;}
 RegionState& active(){return states_.at(active_);}
 const RegionState& active()const{return states_.at(active_);}
 RegionState& region(std::size_t i){return states_.at(i);}
 const RegionState& region(std::size_t i)const{return states_.at(i);}
 std::size_t count()const{return states_.size();}
 bool enter(std::size_t region,Vec2& player);
 void advance(unsigned minutes);
 bool write(std::ostream&)const;
 bool read(std::istream& in){return read(in,states_.size());}
 // A known older schema may supply an exact prefix count; caller initializes new region defaults.
 bool read(std::istream&,std::size_t savedRegionCount);
};
Vec2 moveWithCollision(const Tilemap&,Vec2,Vec2 input,float speed,float dt);
}
