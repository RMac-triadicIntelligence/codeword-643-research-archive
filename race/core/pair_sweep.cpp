// Sweep every pair of ordinary core orbits, always reopening both fixed words.
// Individual core changes are completed by selecting any compatible orbit subset.
#define main old_unused_main
#include "../../structure/dual_search.cpp"
#undef main
#include <map>
#include <numeric>
using std::vector;
using Bits=vector<uint64_t>;
struct G{int n,w;vector<Bits> row;G(int n):n(n),w((n+63)/64),row(n,Bits(w)){}
void set(int a,int b){row[a][b/64]|=1ull<<(b%64);}};
struct Solver{
 const G& g;const vector<int>& w;int target;int left;vector<int> path,winner;
 bool go(Bits free,int size){
   if(size>=target){winner=path;return true;} if(--left<0)return false;
   vector<int> order,ub;int col=0;
   for(;;){Bits available=free;int top=0;
    for(int k=0;k<g.w;++k)while(available[k]){
      int bit=__builtin_ctzll(available[k]),v=64*k+bit;
      available[k]&=~(1ull<<bit);free[k]&=~(1ull<<bit);
      for(int j=k;j<g.w;++j)available[j]&=~g.row[v][j];
      top=std::max(top,w[v]);order.push_back(v);ub.push_back(col+top);
    }
    if(!top)break;col+=top;
   }
   for(int v:order)free[v/64]|=1ull<<(v%64);
   for(int i=order.size()-1;i>=0 && left>0;--i){if(size+ub[i]<target)break;
      int v=order[i];Bits next(g.w);for(int j=0;j<g.w;++j)next[j]=free[j]&g.row[v][j];
      path.push_back(v);if(go(next,size+w[v]))return true;path.pop_back();
      free[v/64]&=~(1ull<<(v%64));
   }
   return false;
 }
};
int main(int argc,char**argv){
 if(argc!=7 && argc!=8)return 1;Words base=read_words(argv[1]), input=read_words(argv[3]);Pool p=build_pool(base);
 std::ifstream mf(argv[2]);int perm[32];for(int& a:perm)mf>>a;
 auto orbit=[&](Word x){Words o{x};for(;;){Word y=0;for(Word t=o.back();t;t&=t-1)y|=Word(1)<<perm[__builtin_ctz(t)];if(y==x)break;o.push_back(y);}return o;};
 vector<Words> units;std::unordered_set<Word> visited,start(base.begin(),base.end());
 Words universe=p.words;universe.insert(universe.end(),input.begin(),input.end());
 for(Word x:universe){auto o=orbit(x);Word rep=*std::min_element(o.begin(),o.end());if(!visited.insert(rep).second)continue;
   if(std::any_of(o.begin()+1,o.end(),[&](Word y){return conflicts(x,y);}))continue;
   units.push_back(o);
 }
 auto hit=[&](int x,int y){Word w=units[x].front();for(Word q:units[y])if(conflicts(w,q))return true;return false;};
 vector<int> core;for(int i=0;i<(int)units.size();++i)if(start.count(units[i].front()) && units[i].size()==5)core.push_back(i);
 const int width=std::stoi(argv[5]);
 std::map<vector<int>,vector<int>> groups;
 for(int i=0;i<(int)units.size();++i){vector<int> blockers;for(int v:core)if(hit(i,v)){blockers.push_back(v);if(blockers.size()>static_cast<size_t>(width))break;}
  if(blockers.size()<=static_cast<size_t>(width))groups[blockers].push_back(i);
 }
 // Most candidate pairs include an orbit with at most one core blocker.
 // Cache those rows once to reuse their distance checks across neighborhoods.
 vector<int> row_index(units.size(),-1),frequent;
 for(const auto& group:groups)if(group.first.size()<=1){
  for(int v:group.second){row_index[v]=frequent.size();frequent.push_back(v);}
 }
 vector<Bits> cache(frequent.size(),Bits((units.size()+63)/64));
 for(int r=0;r<(int)frequent.size();++r){
  for(const auto& group:groups)for(int i:group.second)
   if(hit(frequent[r],i))cache[r][i/64]|=1ull<<(i%64);
 }
 auto intersects=[&](int a,int b){
  if(row_index[a]>=0)return bool(cache[row_index[a]][b/64]>>(b%64)&1);
  if(row_index[b]>=0)return bool(cache[row_index[b]][a/64]>>(a%64)&1);
  return hit(a,b);
 };
 const int cap=std::stoi(argv[6]);int top=642,checked=0,timeouts=0;uint64_t nodes=0;Generator rng(43915);
 std::unordered_set<int> anchored;
 auto examine=[&](vector<int> drop){
  vector<int> choices;for(unsigned mask=0;mask<(1u<<drop.size());++mask){vector<int> key;for(int j=0;j<(int)drop.size();++j)if(mask>>j&1)key.push_back(drop[j]);
   auto it=groups.find(key);if(it!=groups.end())choices.insert(choices.end(),it->second.begin(),it->second.end());
  }
  // deterministic first-fit degree ordering prior to greedy coloring.
  shuffle(choices,rng);vector<int> deg(choices.size());for(int j=0;j<(int)choices.size();++j)for(int k=0;k<j;++k)if(!intersects(choices[j],choices[k])){deg[j]++;deg[k]++;}
  vector<int> order(choices.size());std::iota(order.begin(),order.end(),0);
  std::stable_sort(order.begin(),order.end(),[&](int a,int b){return deg[a]>deg[b];});
  vector<int> opts;for(int k:order)opts.push_back(choices[k]);G g(opts.size());vector<int> w;
  for(int i=0;i<g.n;i++){w.push_back(units[opts[i]].size());for(int j=0;j<i;j++)if(!intersects(opts[i],opts[j])){g.set(i,j);g.set(j,i);}}
  int fixed=5*(core.size()-drop.size());Solver solver{g,w,top+1-fixed,cap,{},{}};
  Bits free(g.w,~0ull);if(g.n%64)free.back()=(1ull<<(g.n%64))-1;
  bool found=false;
#ifdef REQUIRE_BLOCKERS
  // Requires a verified upper bound of 642 for every neighborhood of width-1.
  // If a dropped orbit were compatible with every chosen orbit, reinserting it
  // would yield a forbidden improvement in one of those smaller neighborhoods.
  // Hence every dropped orbit must have a genuine replacement that blocks it.
  vector<int> witnesses;
  bool first=true;
  for(int v:drop){
   if(width>=5 && anchored.count(v))continue;
   vector<int> candidates;
   for(int j=0;j<(int)opts.size();++j){
    if(opts[j]==v){free[j/64]&=~(1ull<<(j%64));continue;}
    if(intersects(opts[j],v))candidates.push_back(j);
   }
   if(first || candidates.size()<witnesses.size())witnesses=std::move(candidates);
   first=false;
  }
  for(int j:witnesses){
   if(solver.left<=0)break;
   Bits next(g.w);for(int b=0;b<g.w;++b)next[b]=free[b]&g.row[j][b];
   solver.path.push_back(j);found=solver.go(next,w[j]);solver.path.pop_back();
   if(found)break;
   free[j/64]&=~(1ull<<(j%64));
  }
#else
  found=solver.go(free,0);
#endif
  if(found){
    Words out;
    for(int v:core)if(std::find(drop.begin(),drop.end(),v)==drop.end())out.insert(out.end(),units[v].begin(),units[v].end());
    for(int i:solver.winner)out.insert(out.end(),units[opts[i]].begin(),units[opts[i]].end());
    top=out.size();save(out,argv[4]);std::cout<<"new "<<top<<" at "<<checked<<std::endl;
  }
  checked++;nodes+=cap-std::max(0,solver.left);timeouts+=solver.left<=0;
 };
 std::cout<<"core ordinary orbits "<<core.size()<<" initial zero-conflict units "<<groups[{}].size()<<" depth "<<width<<std::endl;
 if(width>=4){
  // Four-orbit neighborhoods that include the ordinary core orbits omitted by the supplied incumbent.
  if(argc!=8)throw std::runtime_error("depth 4 requires an incumbent book");
  Words words=read_words(argv[7]);std::unordered_set<Word> anchor(words.begin(),words.end());
  vector<int> required,others;
  for(int v:core)(anchor.count(units[v].front())?others:required).push_back(v);
  if(required.size()>static_cast<size_t>(width))throw std::runtime_error("incumbent drops more than four regular orbits");
  anchored.insert(required.begin(),required.end());
  std::cout<<"required regular holes "<<required.size()<<std::endl;
  auto visit=[&](auto&& self,int start,vector<int>& selection) -> void {
   if(selection.size()==static_cast<size_t>(width)){auto d=selection;std::sort(d.begin(),d.end());examine(d);return;}
   for(int j=start;j+width-(int)selection.size()<=(int)others.size();++j){
    selection.push_back(others[j]);self(self,j+1,selection);selection.pop_back();
   }
  };visit(visit,0,required);
 }else{
  for(int i=0;i<(int)core.size();++i)for(int j=0;j<i;++j){
   if(width==2)examine({core[j],core[i]});else for(int k=0;k<j;++k)examine({core[k],core[j],core[i]});
  }
 }
 std::cout<<"complete neighborhoods "<<checked<<" capped "<<timeouts<<" nodes "<<nodes<<" strongest "<<top<<std::endl;
}
