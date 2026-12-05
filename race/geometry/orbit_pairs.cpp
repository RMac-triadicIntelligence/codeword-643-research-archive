// Explore exact fixed-core neighborhoods with BOTH cheap fixed points open.
// Build from repository root: g++ -std=c++17 -O3 -march=native race/geometry/orbit_pairs.cpp
#define main dual_unused_main
#include "../../structure/dual_search.cpp"
#undef main
#include <numeric>
#include <map>
using std::vector;
using Mask = std::array<uint64_t,5>;
static bool any(const Mask& x){return x[0]|x[1]|x[2]|x[3]|x[4];}
static void setbit(Mask& x,int i){x[i>>6]|=1ull<<(i%64);}
static void popbit(Mask& x,int i){x[i>>6]&=~(1ull<<(i%64));}
static int first(const Mask& x){for(int j=0;j<5;j++)if(x[j])return 64*j+__builtin_ctzll(x[j]);return -1;}
struct CliqueSearch{
 vector<Mask> compat;vector<int> localToOrbit,chosen,solution;int goal,budget,nodes=0;
 bool find(Mask p){
  if(++nodes>budget)return false;
  int order[320],colors[320],end=0,col=0;
  Mask remaining=p;
  while(any(remaining)){
   Mask layer=remaining;++col;
   while(any(layer)){
    int v=first(layer);order[end]=v;colors[end++]=col;
    popbit(remaining,v);popbit(layer,v);
    for(int j=0;j<5;j++)layer[j]&=~compat[v][j];
   }
  }
  for(int k=end-1;k>=0;k--){
   if(colors[k]+(int)chosen.size()<goal || nodes>budget)return false;
   int v=order[k];chosen.push_back(v);
   if((int)chosen.size()==goal){solution=chosen;return true;}
   Mask next;for(int i=0;i<5;i++)next[i]=p[i]&compat[v][i];
   if(any(next)&&find(next))return true;
   chosen.pop_back();popbit(p,v);
  }
  return false;
 }
};
struct Orbit{Words xs;int block1=-1,block2=-1,block3=-1;};
int main(int argc,char** argv){
 if(argc!=8){std::cerr<<"usage: orbit_pairs core.hex map.txt out.hex initial_top pair_budget [max_extra_drops] seed\n";return 2;}
 auto src=read_words(argv[1]);auto p=build_pool(src);
 std::array<int,32> m;std::ifstream mf(argv[2]);for(auto& x:m) mf>>x;
 auto rot=[&](Word x){Word y=0;while(x){int i=__builtin_ctz(x);y|=1u<<m[i];x&=x-1;}return y;};
 auto cls=[&](Word x){Words o{x};for(auto y=rot(x);y!=x;y=rot(y)){o.push_back(y);if(o.size()>5)throw std::runtime_error("unexpected orbit");}return o;};
 auto blocked=[&](const Words& a,const Words& b){for(auto y:b)if(conflicts(y,a[0]))return true;return false;};
 const int cap=std::stoi(argv[5]),extra=std::stoi(argv[6]);Generator rng(std::stoul(argv[7]));
 int top=std::stoi(argv[4]);
 vector<Orbit> core,outs;Words singles;
 for(auto x:p.words){
  auto o=cls(x);if(*std::min_element(o.begin(),o.end())!=x)continue;
  if(!(x&p.axis)){if(o.size()==1)singles.push_back(x);else core.push_back({o});continue;}
  if(o.size()!=5)throw std::runtime_error("expected full order-five orbit in opposite-axis slice");
  bool good=true;for(int i=1;i<5;i++)if(conflicts(x,o[i]))good=false;
  if(good)outs.push_back({o});
 }
 vector<Orbit> small;
 for(auto& o:outs){vector<int>b;for(int j=0;j<(int)core.size();j++)if(blocked(o.xs,core[j].xs))b.push_back(j);
  if((int)b.size()>extra)continue;
  if(b.size()>0)o.block1=b[0];if(b.size()>1)o.block2=b[1];if(b.size()>2)o.block3=b[2];small.push_back(o);
 }
 std::cout<<"core5="<<core.size()<<" fixedpoints="<<singles.size()<<" fringe orbit pool="<<small.size()<<" target="<<top+1<<std::endl;
 vector<vector<int>> drops{{}};for(int i=0;i<(int)core.size();i++){drops.push_back({i});if(extra>=2)for(int j=i+1;j<(int)core.size();j++){drops.push_back({i,j});if(extra>=3)for(int k=j+1;k<(int)core.size();k++)drops.push_back({i,j,k});}}
 shuffle(drops,rng);
 long long totalNodes=0;int tried=0,overcap=0;
 for(const auto& drop:drops){
  auto inDrop=[&](int x){return x<0||std::find(drop.begin(),drop.end(),x)!=drop.end();};
  vector<int> can;for(int i=0;i<(int)small.size();i++)if(inDrop(small[i].block1)&&inDrop(small[i].block2)&&inDrop(small[i].block3))can.push_back(i);
  if(can.size()>320)throw std::runtime_error("increase mask capacity");
  vector<std::pair<int,int>> order;for(int i:can){int degree=0;for(int j:can)if(j!=i && !blocked(small[i].xs,small[j].xs))degree++;order.push_back({-degree,i});}
  std::sort(order.begin(),order.end());
  // Additions come in whole groups. Try all fixed-point inclusion patterns, easiest high score first.
  for(unsigned keep=0;keep<(1u<<singles.size());keep++){
   vector<int> ext;for(auto [neg,i]:order){bool good=true;for(size_t j=0;j<singles.size();j++)if((keep>>j&1) && conflicts(singles[j],small[i].xs[0]))good=false;if(good)ext.push_back(i);}
   int base=(core.size()-drop.size())*5+ones(keep),goal=(top+1-base+4)/5;
   if(int(ext.size())<goal)continue;
   CliqueSearch q;q.compat.resize(ext.size());q.goal=goal;q.budget=cap;Mask cand{};
   for(int i=0;i<(int)ext.size();i++){setbit(cand,i);for(int j=0;j<i;j++)if(!blocked(small[ext[i]].xs,small[ext[j]].xs)){setbit(q.compat[i],j);setbit(q.compat[j],i);}}
   bool found=q.find(cand);totalNodes+=q.nodes;overcap+=q.nodes>cap;
   if(found){Words book;for(int j=0;j<(int)core.size();j++)if(!inDrop(j))book.insert(book.end(),core[j].xs.begin(),core[j].xs.end());
    for(int j=0;j<(int)singles.size();j++)if(keep>>j&1)book.push_back(singles[j]);
    for(int z:q.solution){auto &xs=small[ext[z]].xs;book.insert(book.end(),xs.begin(),xs.end());}
    verify(book);top=book.size();save(book,argv[3]);std::cout<<"verified "<<top<<" attempt "<<tried<<" dropped "<<drop.size()<<" fixedpointmask "<<keep<<std::endl;
   }
  }
  ++tried;
 }
 std::cout<<"finished "<<tried<<" removal sets, "<<totalNodes<<" search nodes, "<<overcap<<" over-cap cases. threshold "<<top<<std::endl;
}
