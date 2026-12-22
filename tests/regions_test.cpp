#include "world/Regions.hpp"
int main(){chronicles::Regions r;chronicles::Tilemap m;chronicles::Population p;if(r.enter(-1,"",m,p)||r.enter(4,"",m,p)||r.enter(1,"nonexistent/",m,p)||r.current!=0)return 1;return 0;}
