#include "content/Locale.hpp"
#include <sstream>
int main(){chronicles::Locale l;std::istringstream s("new=Новая игра\nexit=Выход\n");if(!l.load(s)||l.get("new","New")!="Новая игра"||l.get("missing","Fallback")!="Fallback")return 1;
 std::istringstream bad("new=A\nnew=B\n");if(l.load(bad)||l.get("new","New")!="Новая игра")return 2;return 0;}
