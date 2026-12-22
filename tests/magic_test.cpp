#include "rpg/Magic.hpp"
int main(){chronicles::Character c;c.initialize();chronicles::Magic m;c.health=30;if(!m.cast(c,chronicles::Spell::Restoration)||c.health!=50)return 1;c.magicka=0;if(m.cast(c,chronicles::Spell::Alteration))return 2;return 0;}
