#include "core/Runtime.hpp"
#include "world/RuntimeWorld.hpp"
#include <sstream>
int main(){
 using namespace chronicles;FixedStep step;int calls=0;
 step.advance(1.0/30,[&](auto){++calls;});if(calls!=2)return 1;
 step.advance(100,[&](auto){++calls;});if(calls!=17)return 2;
 step.advance(-2,[&](auto){++calls;});if(calls!=17)return 3;
 Scene scene;auto a=scene.create({0,5},{0}),b=scene.create({0,1},{1});auto order=scene.ordered();if(order.size()!=2||order.front().id!=b)return 4;
 if(!scene.destroy(a)||scene.destroy(a))return 5;auto c=scene.create({0,2},{2});if(c.slot!=a.slot||c.generation==a.generation||scene.update(a,{0,0},{0}))return 6;scene.clear();if(!scene.ordered().empty())return 7;
 Camera cam;cam.follow({1000,900},{1280,960});if(cam.position.x!=640||cam.position.y!=600)return 8;
 Tilemap m;std::istringstream f("#####\n#.#.#\n#####\n");if(!m.load(f))return 9;
 auto p=moveWithCollision(m,{48,48},{1,0},2000,.25f);if(p.x>=64||p.x<48||m.blocked(p.x,p.y))return 10;
 return 0;
}
