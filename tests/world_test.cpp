#include "core/World.hpp"
#include <cmath>
int main() {
 chronicles::World w;
 w.step({1,0},1.f);
 if(std::abs(w.x-440.f)>0.01f) return 1;
 w.step({1,0},10.f);
 if(w.x!=632.f) return 2;
 return 0;
}
