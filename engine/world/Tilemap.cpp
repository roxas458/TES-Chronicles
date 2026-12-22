#include "world/Tilemap.hpp"
#include <cmath>
namespace chronicles {
bool Tilemap::load(std::istream& in) {
 std::vector<std::string> rows; std::string line;
 while(std::getline(in,line)) {
  if(!line.empty() && line.back()=='\r') line.pop_back();
  if(line.empty() || line.size()>256 || rows.size()>=256 || (!rows.empty() && line.size()!=rows[0].size()) || line.find_first_not_of("#.m+")!=std::string::npos) return false;
  rows.push_back(line);
 }
 if(rows.empty()) return false;
 rows_=std::move(rows); return true;
}
char Tilemap::at(int x,int y) const {
 if(x<0||y<0||x>=width()||y>=height()) return '#';
 return rows_[y][x];
}
bool Tilemap::blocked(float x,float y,float r) const {
 if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(r)||r<0||r>128||x<0||y<0||x>=width()*32.f||y>=height()*32.f)return true;
 for(int ty=int(std::floor((y-r)/32));ty<=int(std::floor((y+r)/32));++ty)
 for(int tx=int(std::floor((x-r)/32));tx<=int(std::floor((x+r)/32));++tx)
 if(at(tx,ty)=='#'||at(tx,ty)=='m') return true;
 return false;
}
}
