#include "core/World.hpp"
#include <algorithm>
#include <cmath>
namespace chronicles {
void World::step(Input input, float dt) {
 const float length = std::hypot(input.x,input.y);
 if(length > 1.f) { input.x /= length; input.y /= length; }
 x = std::clamp(x + input.x * 120.f * dt, 8.f, 632.f);
 y = std::clamp(y + input.y * 120.f * dt, 8.f, 352.f);
}
}
