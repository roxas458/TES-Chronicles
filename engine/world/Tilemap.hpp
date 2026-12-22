#pragma once
#include <string>
#include <vector>
#include <istream>
namespace chronicles {
class Tilemap {
 std::vector<std::string> rows_;
public:
 bool load(std::istream& in);
 int width() const { return rows_.empty()?0:int(rows_[0].size()); }
 int height() const { return int(rows_.size()); }
 char at(int x,int y) const;
 bool blocked(float x,float y,float radius=7) const;
};
}
