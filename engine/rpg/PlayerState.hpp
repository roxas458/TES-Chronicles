#pragma once
#include "rpg/Character.hpp"
#include "rpg/Inventory.hpp"
#include "rpg/Magic.hpp"

namespace chronicles {
// Per-player RPG data. World, quests and regional actors remain outside this
// object. Each instance owns its inventory counts and temporary spell effects;
// only the immutable item definitions are shared.
struct PlayerState {
 Character character;
 Inventory inventory;
 Magic magic;
 unsigned attackCooldown=0;

 void tick(float dt,bool moving){
  magic.tick();
  if(attackCooldown>0)--attackCooldown;
  if(character.health>0)character.tick(dt,moving);
 }

 bool exchangeWith(PlayerState& recipient,int item,int count){
  return transfer(inventory,recipient.inventory,item,count);
 }
};
}
