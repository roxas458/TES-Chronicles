#include "core/SaveFile.hpp"
namespace chronicles {
bool writeSave(const std::filesystem::path& path,const std::function<bool(std::ostream&)>& writer,std::string& error){
 if(path.empty()){error="Save path unavailable";return false;}
 auto tmp=path;tmp+=".tmp";auto backup=path;backup+=".bak";std::error_code ec;
 if(!path.parent_path().empty()){std::filesystem::create_directories(path.parent_path(),ec);if(ec){error="Cannot create save directory";return false;}}
 {std::ofstream f(tmp,std::ios::binary|std::ios::trunc);bool ok=f&&writer(f);f.flush();ok=ok&&bool(f);f.close();if(!ok||f.fail()){std::filesystem::remove(tmp,ec);error="Cannot write save";return false;}}
 bool previous=std::filesystem::exists(path,ec);if(ec){error="Cannot inspect save";return false;}
 if(previous){std::filesystem::remove(backup,ec);if(ec){error="Cannot rotate backup";return false;}std::filesystem::rename(path,backup,ec);if(ec){error="Cannot back up save";return false;}}
 std::filesystem::rename(tmp,path,ec);if(ec){if(previous){std::error_code restore;std::filesystem::rename(backup,path,restore);}error="Cannot install save; backup retained where possible";return false;}
 error.clear();return true;
}
bool readSave(const std::filesystem::path& path,const std::function<bool(std::istream&)>& reader,std::string& error){
 if(path.empty()){error="Save path unavailable";return false;}std::error_code ec;auto size=std::filesystem::file_size(path,ec);if(ec||size>16*1024*1024){error="Save not found or too large";return false;}
 std::ifstream f(path,std::ios::binary);if(!f||!reader(f)){error="Invalid or incompatible save";return false;}error.clear();return true;
}
}
