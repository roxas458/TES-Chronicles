#pragma once
#include "rpg/Character.hpp"
#include <array>
namespace chronicles {
enum class Spell { Restoration, Mysticism, Alteration, Count };
struct Magic { int ward=0; int insight=0; bool cast(Character&,Spell); void tick(); };
}
