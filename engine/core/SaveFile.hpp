#pragma once
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
namespace chronicles {
// The caller serializes only complete snapshots. Never replace the old save on write failure.
bool writeSave(const std::filesystem::path&,const std::function<bool(std::ostream&)>&,std::string& error);
bool readSave(const std::filesystem::path&,const std::function<bool(std::istream&)>&,std::string& error);
}
