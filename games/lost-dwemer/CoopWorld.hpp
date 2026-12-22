#pragma once
#include "Session.hpp"
#include "rpg/PlayerState.hpp"
#include <array>
namespace lost_dwemer {
struct PartyAvatar {
 bool present=false;
 chronicles::Vec2 pos{};
 int facing=2;
 bool moving=false;
};
enum class PartyAction { Choose,Tune,Encounter,Spell,Item,Brew,Enchant,Travel,Greet };
// Only the host mutates a campaign. The four physical avatars deliberately share
// one character sheet, inventory, clock and journal. Slot zero is the save owner.
class CoopWorld {
public:
 std::array<PartyAvatar,4> avatars{};
 // Staging storage for independent RPG state; legacy actions still use Session.
 std::array<chronicles::PlayerState,4> players{};
 void reset(Session&);
 bool add(Session&,int slot);
 void remove(int slot);
 void tick(Session&,const std::array<chronicles::Vec2,4>& motion);
 std::string action(Session&,int slot,PartyAction,int argument,int extra=0);
};
}
