#pragma once
#include "core/Runtime.hpp"
#include <filesystem>
#include <string>
#include <vector>
#include <memory>
#include <istream>
namespace chronicles {
struct CitizenDef {std::string name,profession,faction,region;};
struct RegionDef {
 std::string id,name,map,theme; Vec2 spawn; 
};
struct ItemDefinition {std::string id,name;int weight{},price{},slot{-1};};
using ItemCatalog=std::vector<ItemDefinition>;
struct Pack {
 std::filesystem::path root;
 std::string id,title;
 std::vector<RegionDef> regions;
 std::vector<CitizenDef> citizens;
 std::shared_ptr<const ItemCatalog> items;
 bool load(const std::filesystem::path&,std::string& error);
 std::vector<CitizenDef> roster(const std::string& region)const;
};
bool validId(const std::string&);
std::vector<std::string> splitFields(const std::string&);
bool readCatalog(std::istream&,ItemCatalog&);
}
