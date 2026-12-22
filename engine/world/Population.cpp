#include "world/Population.hpp"
#include <algorithm>
#include <queue>
#include <cmath>
#include <istream>
#include <ostream>
#include <iomanip>
namespace chronicles {
static bool pass(const Tilemap& m,Cell p){return !m.blocked(p.x*32.f+16,p.y*32.f+16);}
std::vector<Cell> findPath(const Tilemap& m,Cell a,Cell b){
 if(!pass(m,a)||!pass(m,b)||a==b)return {};
 int w=m.width(),n=w*m.height();auto idx=[w](Cell p){return p.y*w+p.x;};
 std::vector<int> g(n,1000000),parent(n,-1);
 using Entry=std::pair<int,int>;std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> q;
 auto h=[b](Cell p){return std::abs(p.x-b.x)+std::abs(p.y-b.y);};
 g[idx(a)]=0;q.push({h(a),idx(a)});
 while(!q.empty()){auto [f,i]=q.top();q.pop();Cell p{i%w,i/w};if(f!=g[i]+h(p))continue;if(p==b){std::vector<Cell> path;for(int k=i;k!=idx(a);k=parent[k])path.push_back({k%w,k/w});std::reverse(path.begin(),path.end());return path;}
 for(Cell d: {Cell{1,0},Cell{-1,0},Cell{0,1},Cell{0,-1}}){Cell t{p.x+d.x,p.y+d.y};if(!pass(m,t))continue;int j=idx(t);if(g[i]+1<g[j]){g[j]=g[i]+1;parent[j]=i;q.push({g[j]+h(t),j});}}
 }return {};
}
static const std::vector<CitizenDef>& legacyRoster(){
 static const std::vector<CitizenDef> defs=[](){
  std::vector<CitizenDef> r;const char* names[]={"Btharen","Dumarek","Kagrenil","Mzandrel","Ncharek","Vamyn","Relas","Dralyn","Nerethi","Velas","Saryon","Thalven"};
  const char* jobs[]={"Artisan","Scholar","Merchant","Archivist"};
  for(int i=0;i<12;++i)r.push_back({names[i],jobs[i%4],i<6?"Dwemer Guild":"Chimer Delegation",""});return r;
 }();return defs;
}
void Population::initialize(const Tilemap& m){initialize(m,legacyRoster());}
void Population::initialize(const Tilemap& m,const std::vector<CitizenDef>& roster){
 citizens.clear();minute=480;reputation=0;
 std::vector<Cell> cells;for(int y=1;y<m.height()-1;++y)for(int x=1;x<m.width()-1;++x)if(pass(m,{x,y}))cells.push_back({x,y});
 if(cells.empty())return;
 for(std::size_t i=0;i<roster.size();++i){auto home=cells[(i*17)%cells.size()];auto work=cells[(i*31+43)%cells.size()];auto market=cells[(i*7+9)%cells.size()];citizens.push_back({int(i+1),roster[i].name,roster[i].profession,roster[i].faction,home,home,work,market,0,{}});}
}
void Population::advance(const Tilemap& m,int minutes){
 for(int t=0;t<std::clamp(minutes,0,1440);++t){minute=(minute+1)%1440;for(auto& c:citizens){Cell goal=minute<420||minute>=1200?c.home:minute>=720&&minute<780?c.market:c.work;if(c.position==goal){c.route.clear();continue;}if(c.route.empty()||c.route.back()!=goal)c.route=findPath(m,c.position,goal);if(!c.route.empty()){c.position=c.route.front();c.route.erase(c.route.begin());}}}
}
bool Population::greet(int id){for(auto& c:citizens)if(c.id==id){if(c.disposition==0){c.disposition=1;reputation=std::min(100,reputation+1);}return true;}return false;}
bool Population::write(std::ostream& out)const{out<<"POPULATION 1 "<<minute<<' '<<reputation<<' '<<citizens.size()<<'\n';for(auto& c:citizens)out<<c.id<<' '<<c.position.x<<' '<<c.position.y<<' '<<c.disposition<<'\n';return bool(out);}
bool Population::read(std::istream& in,const Tilemap& m){return read(in,m,legacyRoster());}
bool Population::read(std::istream& in,const Tilemap& m,const std::vector<CitizenDef>& roster){Population p;p.initialize(m,roster);std::string tag;int version;size_t n;if(!(in>>tag>>version>>p.minute>>p.reputation>>n)||tag!="POPULATION"||version!=1||p.minute<0||p.minute>=1440||p.reputation<0||p.reputation>100||n>p.citizens.size())return false;for(std::size_t k=0;k<n;++k){auto& c=p.citizens[k];int id;if(!(in>>id>>c.position.x>>c.position.y>>c.disposition)||id!=c.id||c.disposition<0||c.disposition>1||c.position.x<0||c.position.y<0||c.position.x>=m.width()||c.position.y>=m.height()||!pass(m,c.position))return false;}*this=std::move(p);return true;}
}
