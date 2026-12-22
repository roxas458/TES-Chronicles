#pragma once
#include <map>
#include <istream>
#include <ostream>
#include <vector>
#include <string>
namespace chronicles {
// A small declarative rule interpreter: condition key >= value, or key == value.
struct Predicate {std::string key;bool exact{};int value{};};
struct Change {std::string key;int value{};};
struct DialogueOption {
 std::string id,label;std::vector<Predicate> conditions;std::vector<Change> changes;
};
using Variables=std::map<std::string,int>;
class Dialogue {
 std::vector<DialogueOption> options_;
public:
 bool load(std::istream&);
 const std::vector<DialogueOption>& options()const{return options_;}
 bool available(const std::string& id,const Variables&)const;
 bool apply(const std::string& id,Variables&)const;
};
bool writeVariables(std::ostream&,const Variables&);
bool readVariables(std::istream&,Variables&);
}
