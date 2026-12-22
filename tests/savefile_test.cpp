#include "core/SaveFile.hpp"
#include <chrono>
#include <fstream>
int main(){
 namespace fs=std::filesystem;auto dir=fs::temp_directory_path()/("chronicles-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 auto path=dir/"save.sav";std::string e;int n=0;
 if(!chronicles::writeSave(path,[](auto& f){f<<42;return bool(f);},e))return 1;
 if(chronicles::writeSave(path,[](auto& f){f<<99;return false;},e))return 2;
 if(!chronicles::readSave(path,[&](auto& f){return bool(f>>n);},e)||n!=42)return 3;
 if(!chronicles::writeSave(path,[](auto& f){f<<43;return bool(f);},e))return 4;
 auto bak=path;bak+=".bak";std::ifstream previous(bak);if(!(previous>>n)||n!=42)return 5;previous.close();fs::remove_all(dir);return 0;
}
