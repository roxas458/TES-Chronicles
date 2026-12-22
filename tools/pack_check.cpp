#include "content/Pack.hpp"
#include "world/RuntimeWorld.hpp"
#include <iostream>
#include <sstream>
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"Usage: chronicles-pack-check <asset directory>\n";return 2;}
 chronicles::Pack p;chronicles::RuntimeWorld w;std::string error;
 if(!p.load(argv[1],error)||!w.initialize(p,error)){std::cerr<<error<<'\n';return 1;}
 w.advance(60);std::stringstream snapshot;if(!w.write(snapshot)||!w.read(snapshot)){std::cerr<<"World roundtrip failed\n";return 1;}
 std::cout<<p.title<<": "<<p.regions.size()<<" regions, "<<p.items->size()<<" item definitions, "<<p.citizens.size()<<" citizen templates. World simulation and roundtrip OK.\n";
}
