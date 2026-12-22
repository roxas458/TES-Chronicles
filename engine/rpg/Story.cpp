#include "rpg/Story.hpp"
#include <istream>
#include <ostream>
namespace chronicles {
bool Story::load(std::istream& in){std::vector<Quest> q;std::string line;while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();auto p=line.find('|');if(p==std::string::npos||p==0||p+1==line.size()||q.size()>=2)return false;q.push_back({line.substr(0,p),line.substr(p+1)});}if(q.size()!=2)return false;quests=std::move(q);return true;}
bool Story::choose(int option,bool resonance,int gears){
 if(stage==0&&(option==1||option==2)){allegiance=option==1?1:-1;stage=1;return true;}
 if(stage==1&&option==3&&resonance){stage=2;return true;}
 if(option==4&&!sideDone&&gears>=2){sideDone=true;return true;}return false;
}
bool Story::write(std::ostream& out)const{out<<"STORY 1 "<<allegiance<<' '<<stage<<' '<<sideDone<<'\n';return bool(out);}
bool Story::read(std::istream& in){std::string tag;int v,a,s;bool d;if(!(in>>tag>>v>>a>>s>>d)||tag!="STORY"||v!=1||a< -1||a>1||s<0||s>2||(s==0)!=(a==0))return false;allegiance=a;stage=s;sideDone=d;return true;}
}
