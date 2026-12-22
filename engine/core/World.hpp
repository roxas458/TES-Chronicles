#pragma once
namespace chronicles {
struct Input { float x{}, y{}; };
struct World {
 float x{320}, y{180};
 void step(Input input, float dt);
};
}
