#pragma once
#include <string>
#include <vector>
#include <iosfwd>
namespace chronicles {
struct Quest {std::string title,description;};
struct Story {
 std::vector<Quest> quests; int allegiance=0; int stage=0; bool sideDone=false;
 bool load(std::istream&);
 bool choose(int option,bool resonance,int gears);
 bool write(std::ostream&)const;
 bool read(std::istream&);
};
}
