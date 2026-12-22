#include "rpg/Inventory.hpp"
#include <istream>
#include <ostream>
namespace chronicles {
static bool valid(Item i){return int(i)>=0&&int(i)<int(catalog.size());}
int Inventory::weight()const{int w=0;for(unsigned i=0;i<counts.size();++i)w+=counts[i]*catalog[i].weight;return w;}
bool Inventory::add(Item item,int n){if(!valid(item)||n<=0||n>10000)return false;int i=int(item);if(counts[i]>10000-n||weight()+n*catalog[i].weight>capacity)return false;counts[i]+=n;return true;}
bool Inventory::remove(Item item,int n){if(!valid(item)||n<=0||counts[int(item)]<n)return false;int i=int(item);counts[i]-=n;if(!counts[i])for(auto& e:equipped)if(e==i)e=-1;return true;}
bool Inventory::equip(Item item){if(!valid(item))return false;int i=int(item),s=catalog[i].slot;if(s<0||!counts[i])return false;equipped[s]=equipped[s]==i?-1:i;return true;}
bool transfer(Inventory& a,Inventory& b,Item item,int n){if(&a==&b)return false;auto x=a,y=b;if(!x.remove(item,n)||!y.add(item,n))return false;a=x;b=y;return true;}
bool purchase(Inventory& buyer,Inventory& seller,Item item,int n){if(&buyer==&seller||!valid(item)||item==Item::Coin||n<=0||n>100)return false;auto a=buyer,b=seller;int price=catalog[int(item)].price*n;if(!transfer(a,b,Item::Coin,price)||!transfer(b,a,item,n))return false;buyer=a;seller=b;return true;}
bool writeInventory(std::ostream& out,const Inventory& a){out<<"INVENTORY 1 "<<a.capacity<<' ';for(auto n:a.counts)out<<n<<' ';for(auto e:a.equipped)out<<e<<' ';return bool(out);}
bool readInventory(std::istream& in,Inventory& a){Inventory t;std::string magic;int version;if(!(in>>magic>>version>>t.capacity)||magic!="INVENTORY"||version!=1||t.capacity<0||t.capacity>10000)return false;for(auto& n:t.counts)if(!(in>>n)||n<0||n>10000)return false;if(t.weight()>t.capacity)return false;for(int s=0;s<2;++s){int e;if(!(in>>e)||e< -1||e>=int(catalog.size()))return false;if(e>=0&&(!t.counts[e]||catalog[e].slot!=s))return false;t.equipped[s]=e;}a=t;return true;}
}
