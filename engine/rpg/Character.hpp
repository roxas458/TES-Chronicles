#pragma once
#include <array>
#include <string>
#include <iosfwd>
namespace chronicles {
inline constexpr std::array races{"Dwemer","Chimer","Nord","Altmer","Bosmer","Orsimer","Khajiit","Argonian","Redguard","Nede"};
inline constexpr std::array classes{"Artificer","Scholar","Scout","Mystic"};
inline constexpr std::array origins{"Resdayn","Skyrim","Wanderer"};
inline constexpr std::array genders{"Male","Female","Unspecified"};
inline constexpr std::array skills{"Athletics","Alchemy","Mysticism","Crafting"};
struct Character {
 std::string name="Traveler";
 int race=0, profession=0, origin=0, gender=2;
 int strength=40,intelligence=40,endurance=40;
 float health=80,magicka=80,stamina=80;
 std::array<int,4> skill{5,5,5,5};
 std::array<float,4> progress{};
 void initialize();
 void practice(unsigned index,float amount);
 void tick(float dt,bool moving);
};
bool save(std::ostream&,const Character&,float x,float y);
bool load(std::istream&,Character&,float& x,float& y);
}
