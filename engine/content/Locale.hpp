#pragma once
#include <istream>
#include <map>
#include <string>
namespace chronicles {
class Locale {
 std::map<std::string,std::string> strings_;
public:
 bool load(std::istream&);
 std::string get(const std::string& id,const std::string& fallback)const;
};
}
