#include "rpg/Character.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <ostream>
namespace chronicles {
void Character::initialize(){
 strength=40+(profession==2?10:0);
 intelligence=40+(race==0||profession==1?10:0);
 endurance=40+(race==2?10:0);
 health=endurance*2.f;magicka=intelligence*2.f;stamina=endurance*2.f;
 skill.fill(5);progress.fill(0);skill[profession==0?3:profession==1?1:profession==2?0:2]=20;
}
void Character::practice(unsigned i,float amount){
 if(i>=skill.size()||!std::isfinite(amount)||amount<=0)return;
 progress[i]+=std::min(amount,100.f);
 while(skill[i]<100&&progress[i]>=skill[i]+5){progress[i]-=skill[i]+5;++skill[i];}
 if(skill[i]==100)progress[i]=0;
}
void Character::tick(float dt,bool moving){
 if(!std::isfinite(dt)||dt<=0)return;
 stamina=std::clamp(stamina+(moving?-1.f:5.f)*dt,0.f,endurance*2.f);
 magicka=std::min(magicka+dt,intelligence*2.f);
 if(moving)practice(0,dt);
}
bool save(std::ostream& out,const Character& c,float x,float y){
 out<<"TESCHRONICLES 1\n"<<std::quoted(c.name)<<' '<<c.race<<' '<<c.profession<<' '<<c.origin<<' '<<c.gender<<'\n'<<c.strength<<' '<<c.intelligence<<' '<<c.endurance<<' '<<c.health<<' '<<c.magicka<<' '<<c.stamina<<' '<<x<<' '<<y<<'\n';
 for(auto s:c.skill)out<<s<<' ';for(auto p:c.progress)out<<p<<' ';return bool(out);
}
bool load(std::istream& in,Character& c,float& x,float& y){
 Character t;float a,b;std::string magic;int version;
 if(!(in>>magic>>version)||magic!="TESCHRONICLES"||version!=1)return false;
 if(!(in>>std::quoted(t.name)>>t.race>>t.profession>>t.origin>>t.gender>>t.strength>>t.intelligence>>t.endurance>>t.health>>t.magicka>>t.stamina>>a>>b))return false;
 if(t.name.empty()||t.name.size()>48||t.race<0||t.race>=int(races.size())||t.profession<0||t.profession>=int(classes.size())||t.origin<0||t.origin>=int(origins.size())||t.gender<0||t.gender>=int(genders.size()))return false;
 for(int v:{t.strength,t.intelligence,t.endurance})if(v<1||v>100)return false;
 for(float v:{t.health,t.magicka,t.stamina,a,b})if(!std::isfinite(v)||v<0)return false;
 if(t.health>t.endurance*2||t.magicka>t.intelligence*2||t.stamina>t.endurance*2||a>8192||b>8192)return false;
 for(auto& s:t.skill)if(!(in>>s)||s<0||s>100)return false;
 for(auto& p:t.progress)if(!(in>>p)||!std::isfinite(p)||p<0||p>105)return false;
 c=t;x=a;y=b;return true;
}
}
