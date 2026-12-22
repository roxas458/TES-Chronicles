#include "rpg/Inventory.hpp"
#include <istream>
#include <ostream>
#include <limits>
#include <unordered_set>
namespace chronicles {
std::shared_ptr<const ItemCatalog> defaultCatalog(){
 static auto d=[](){ItemCatalog c;const char* ids[]={"coin","robe","armor","blade","tool","gear"};for(int i=0;i<6;++i)c.push_back({ids[i],catalog[i].name,catalog[i].weight,catalog[i].price,catalog[i].slot});return std::make_shared<const ItemCatalog>(std::move(c));}();return d;
}
Inventory::Inventory(std::shared_ptr<const ItemCatalog> defs):definitions(defs?std::move(defs):defaultCatalog()),counts(definitions->size()){}
int Inventory::index(const std::string& id)const{for(std::size_t i=0;i<definitions->size();++i)if((*definitions)[i].id==id)return int(i);return -1;}
static bool valid(const Inventory& a,int i){return i>=0&&i<int(a.counts.size())&&i<int(a.definitions->size());}
int Inventory::weight()const{long long w=0;for(unsigned i=0;i<counts.size();++i)w+=static_cast<long long>(counts[i])*(*definitions)[i].weight;return int(std::min(w,static_cast<long long>(std::numeric_limits<int>::max())));}
bool Inventory::add(int i,int n){if(!valid(*this,i)||n<=0||n>10000||counts[i]>10000-n||static_cast<long long>(weight())+n*(*definitions)[i].weight>capacity)return false;counts[i]+=n;return true;}
bool Inventory::remove(int i,int n){if(!valid(*this,i)||n<=0||counts[i]<n)return false;counts[i]-=n;if(!counts[i])for(auto& e:equipped)if(e==i)e=-1;return true;}
bool Inventory::equip(int i){if(!valid(*this,i))return false;int s=(*definitions)[i].slot;if(s<0||s>=2||!counts[i])return false;equipped[s]=equipped[s]==i?-1:i;return true;}
bool transfer(Inventory& a,Inventory& b,int i,int n){if(&a==&b||!valid(a,i))return false;int j=b.index((*a.definitions)[i].id);auto x=a,y=b;if(!x.remove(i,n)||!y.add(j,n))return false;a=std::move(x);b=std::move(y);return true;}
bool purchase(Inventory& buyer,Inventory& seller,int i,int n){if(&buyer==&seller||!valid(buyer,i)||i==0||n<=0||n>100)return false;auto a=buyer,b=seller;int j=b.index((*a.definitions)[i].id);if(!valid(b,j))return false;int price=(*b.definitions)[j].price*n;if((price>0&&!transfer(a,b,0,price))||!transfer(b,a,j,n))return false;buyer=std::move(a);seller=std::move(b);return true;}
bool writeInventory(std::ostream& out,const Inventory& a){out<<"INVENTORY 2 "<<a.capacity<<' '<<a.counts.size()<<' ';for(std::size_t i=0;i<a.counts.size();++i)out<<(*a.definitions)[i].id<<' '<<a.counts[i]<<' ';for(auto e:a.equipped)out<<(e<0?"-":(*a.definitions)[e].id)<<' ';out<<'\n';return bool(out);}
bool readInventory(std::istream& in,Inventory& a){
 Inventory t(a.definitions);std::string magic;int version;
 if(!(in>>magic>>version>>t.capacity)||magic!="INVENTORY"||(version!=1&&version!=2)||t.capacity<0||t.capacity>10000)return false;
 if(version==1){if(t.counts.size()!=6)return false;for(auto& n:t.counts)if(!(in>>n)||n<0||n>10000)return false;}
 else{std::size_t n;std::unordered_set<int> seen;if(!(in>>n)||n!=t.counts.size())return false;
  for(std::size_t k=0;k<n;++k){std::string id;int count;if(!(in>>id>>count)||count<0||count>10000)return false;int i=t.index(id);if(i<0||!seen.insert(i).second)return false;t.counts[i]=count;}
 }
 if(t.weight()>t.capacity)return false;
 for(int s=0;s<2;++s){int e;if(version==1){if(!(in>>e))return false;}else{std::string id;if(!(in>>id))return false;e=id=="-"?-1:t.index(id);if(id!="-"&&e<0)return false;}
  if(e< -1||e>=int(t.counts.size())||(e>=0&&(!t.counts[e]||(*t.definitions)[e].slot!=s)))return false;t.equipped[s]=e;}
 a=std::move(t);return true;
}
}
