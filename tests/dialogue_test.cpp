#include "content/Dialogue.hpp"
#include <sstream>
int main(){
 using namespace chronicles;Dialogue d;std::istringstream s("open|Open|stage==0|stage=1\nfinish|Finish|stage==1 gears>=2|stage=2 done=1\n");
 if(!d.load(s))return 1;Variables v;if(d.apply("finish",v)||!v.empty()||!d.apply("open",v)||d.apply("open",v))return 2;
 v["gears"]=2;if(!d.apply("finish",v)||v["stage"]!=2||v["done"]!=1)return 3;
 std::stringstream ss;writeVariables(ss,v);Variables out;if(!readVariables(ss,out)||v!=out)return 4;
 std::istringstream invalid("VARIABLES 1 2\na 1\na 2\n");if(readVariables(invalid,out)||v!=out)return 5;return 0;
}
