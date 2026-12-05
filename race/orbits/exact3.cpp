// Exhaustively open 0 through 3 core orbits. Regular and fixed word additions are both allowed.
#define main old_orbit_main
#include "orbit_search.cpp"
#undef main
#include <map>
#include <numeric>
#include <filesystem>
#include <set>
struct Bits6 {std::array<uint64_t,6> b{};void put(unsigned i){b[i/64]|=1ULL<<(i%64);}void erase(unsigned i){b[i/64]&=~(1ULL<<(i%64));}
 int first()const{for(int j=0;j<6;j++)if(b[j])return 64*j+__builtin_ctzll(b[j]);return -1;}
 Bits6 intersect(const Bits6&q)const{Bits6 x;for(int j=0;j<6;j++)x.b[j]=b[j]&q.b[j];return x;}
 void subtract(const Bits6&q){for(int j=0;j<6;j++)b[j]&=~q.b[j];}
};
struct FindClique{
 const std::vector<Bits6>&adj;int target;long long visited=0;V path;
 bool search(Bits6 p,int depth){
  visited++;std::array<int,384>ord,colors;int n=0,c=0;
  Bits6 rem=p;
  while(rem.first()>=0){Bits6 cls=rem;++c;int v;
   while((v=cls.first())>=0){ord[n]=v;colors[n++]=c;rem.erase(v);cls.erase(v);cls.subtract(adj[v]);}}
  for(int i=n-1;i>=0;i--){if(depth+colors[i]<target)return false;int x=ord[i];path.push_back(x);
   if(depth+1>=target||search(p.intersect(adj[x]),depth+1))return true;path.pop_back();p.erase(x);}
  return false;
 }
};
struct Global{
 std::vector<W>core,ext,regular,singles;std::vector<V> orbits;
 std::map<V,V> bucket,fixbucket;std::vector<std::vector<uint64_t>> adj;
 std::vector<int>degrees;std::string dir;long long queries=0,nodes=0,branches=0;int goal=643,highest=0,coresize=0;
 Global(const char*cpath,const char*rpath,const char*d):dir(d){
  std::ifstream cf(cpath);for(W x;cf>>std::hex>>x;){auto o=orbit(x);if(x==*std::min_element(o.begin(),o.end()))core.push_back(x);}
  std::ifstream rf(rpath);for(W x;rf>>std::hex>>x;)regular.push_back(x);
  for(unsigned x=0;x<64;x++)if(pc(x)==3){W s=x*0x01041041;if(std::find(core.begin(),core.end(),s)==core.end())singles.push_back(s);}
  for(int i=0;i<(int)regular.size();i++){V blockers;for(int j=0;j<(int)core.size();j++)if(!fits(regular[i],core[j]))blockers.push_back(j);if(blockers.size()>3)abort();bucket[blockers].push_back(i);}
  for(int i=0;i<(int)singles.size();i++){V blockers;for(int j=0;j<(int)core.size();j++)if(!fits(singles[i],core[j]))blockers.push_back(j);if(blockers.size()<=3)fixbucket[blockers].push_back(i);}
  for(W w:core)coresize+=orbit(w).size();int n=regular.size();adj.assign(n,std::vector<uint64_t>((n+63)/64));degrees.assign(n,0);
  for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(fits(regular[i],regular[j])){adj[i][j/64]|=1ULL<<(j%64);adj[j][i/64]|=1ULL<<(i%64);degrees[i]++;degrees[j]++;}
 }
 void trial(const V&drop){
  queries++;int remain=coresize;for(int i:drop)remain-=orbit(core[i]).size();V candidates,fs;
  for(int mask=0;mask<1<<(int)drop.size();mask++){V sub;for(int j=0;j<(int)drop.size();j++)if(mask>>j&1)sub.push_back(drop[j]);auto k=bucket.find(sub);if(k!=bucket.end())candidates.insert(candidates.end(),k->second.begin(),k->second.end());k=fixbucket.find(sub);if(k!=fixbucket.end())fs.insert(fs.end(),k->second.begin(),k->second.end());}
  std::sort(candidates.begin(),candidates.end(),[&](int i,int j){return degrees[i]>degrees[j];});
  for(int mask=0;mask<1<<(int)fs.size();mask++){V fix;for(int j=0;j<(int)fs.size();j++)if(mask>>j&1)fix.push_back(fs[j]);bool valid=true;for(int i:fix)for(int j:fix)if(i<j&&!fits(singles[i],singles[j]))valid=false;if(!valid)continue;
   V local;for(int x:candidates){bool good=true;for(int j:fix)if(!fits(regular[x],singles[j]))good=false;if(good)local.push_back(x);}
   int n=local.size();if(n>384)throw std::runtime_error("increase local bitset size");highest=std::max(highest,n);int target=(goal-remain-(int)fix.size()+4)/5;
   std::vector<Bits6>a(n);Bits6 p;for(int i=0;i<n;i++){p.put(i);for(int j=0;j<i;j++)if((adj[local[i]][local[j]/64]>>(local[j]%64))&1){a[i].put(j);a[j].put(i);}}
   FindClique clique{a,target};bool found=clique.search(p,0);nodes+=clique.visited;branches++;
   if(found){std::vector<W>book;for(int j=0;j<(int)core.size();j++)if(std::find(drop.begin(),drop.end(),j)==drop.end()){auto o=orbit(core[j]);book.insert(book.end(),o.begin(),o.end());}for(int j:fix)book.push_back(singles[j]);for(int i:clique.path){auto o=orbit(regular[local[i]]);book.insert(book.end(),o.begin(),o.end());}
    std::sort(book.begin(),book.end());for(int i=0;i<(int)book.size();i++){if(pc(book[i])!=15)abort();for(int j=0;j<i;j++)if(pc(book[i]^book[j])<12)abort();}goal=book.size()+1;std::ofstream out(dir+"/exact_"+std::to_string(book.size())+".hex");for(W w:book)out<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<w<<'\n';std::cout<<"improvement "<<book.size()<<" trial "<<queries<<std::endl;}
  }
 }
};
int main(int argc,char**argv){if(argc!=5&&argc!=6){std::cerr<<"usage: exact3 core.hex complete3.hex first_index_start first_index_end(exclusive) [initial_target=643]; writes evidence beside catalog\n";return 2;}
 auto dir=std::filesystem::path(argv[2]).parent_path();Global g(argv[1],argv[2],dir.c_str());int start=atoi(argv[3]),end=atoi(argv[4]);if(argc==6)g.goal=atoi(argv[5]);if(!start)g.trial({});
 for(int i=start;i<std::min(end,(int)g.core.size());i++){g.trial({i});for(int j=0;j<i;j++){g.trial({j,i});for(int k=0;k<j;k++)g.trial({k,j,i});}
 if(i%10==0)std::cout<<"through "<<i<<" trials "<<g.queries<<" branches "<<g.branches<<" nodes "<<g.nodes<<" maxpool "<<g.highest<<" best "<<g.goal-1<<std::endl;}
 std::cout<<"finished "<<start<<' '<<end<<" trials "<<g.queries<<" branches "<<g.branches<<" nodes "<<g.nodes<<" maxpool "<<g.highest<<" best "<<g.goal-1<<std::endl;}
