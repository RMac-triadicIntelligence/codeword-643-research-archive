// Joint core/fringe neighborhood search with exact bounded bit-parallel clique repair.
// Reuses the audited family construction and word checker from the previous release.
#define main previous_solver_main
#include "../../structure/dual_search.cpp"
#undef main
#include <chrono>
#include <filesystem>
#include <map>
#include <numeric>
#include <string>
using Mask=std::uint64_t;
using Set=std::vector<Mask>;
using IDs=std::vector<int>;
using std::size_t;
static bool bit(const Set& s,int i){return (s[i/64]>>(i%64))&1;}
static void put(Set& s,int i){s[i/64]|=(1ULL<<(i%64));}
static void del(Set& s,int i){s[i/64]&=~(1ULL<<(i%64));}
static int card(const Set& s){int n=0;for(auto b:s)n+=__builtin_popcountll(b);return n;}
static Set mask_for(int n){Set s((n+63)/64,~Mask(0));if(n%64)s.back()=(Mask(1)<<(n%64))-1;return s;}
static int first(const Set& s){for(size_t k=0;k<s.size();++k)if(s[k])return k*64+__builtin_ctzll(s[k]);return -1;}
static int last(const Set& s){for(int k=(int)s.size()-1;k>=0;--k)if(s[k])return k*64+63-__builtin_clzll(s[k]);return -1;}
static void intersect(Set& s,const Set&t){for(size_t k=0;k<s.size();++k)s[k]&=t[k];}
struct Family{
  Words core,fringe;
  std::vector<IDs> blocked;
  std::map<Word,int> coreidx, fringeidx;
  Family(const Words& seed,const Words& extra){
    auto p=build_pool(seed);
    for(auto w:p.words) if(w&p.axis)fringe.push_back(w);else core.push_back(w);
    for(int i=0;i<(int)core.size();i++)coreidx[core[i]]=i;
    for (auto word:extra) if(!coreidx.count(word)) fringe.push_back(word);
    std::sort(fringe.begin(),fringe.end());
    fringe.erase(std::unique(fringe.begin(),fringe.end()),fringe.end());
    for(int i=0;i<(int)fringe.size();i++){fringeidx[fringe[i]]=i;IDs b;for(int j=0;j<(int)core.size();j++)if(conflicts(fringe[i],core[j]))b.push_back(j);blocked.push_back(std::move(b));}
  }
};
struct CliqueRepair{
  const std::vector<Set>& adj;
  int cap,nodes=0,goal;
  IDs solution,chosen;
  bool solve(Set alive){
    if(++nodes>cap)return true;
    if((int)chosen.size()>=(int)solution.size())solution=chosen;
    if((int)solution.size()>=goal)return true;
    // Greedy proper coloring of the remaining compatibility graph.
    IDs ordered,bounds;Set pending=alive;int color=0;
    while(first(pending)>=0){
      color++; Set free=pending;
      while(true){int v=first(free);if(v<0)break;ordered.push_back(v);bounds.push_back(color);del(pending,v);del(free,v);
        for(size_t j=0;j<free.size();j++) free[j]&=~adj[v][j];}
    }
    for(int i=(int)ordered.size()-1;i>=0;--i){
      if((int)chosen.size()+bounds[i]<=(int)solution.size())break;
      int v=ordered[i];Set next=alive;intersect(next,adj[v]);chosen.push_back(v);
      if(solve(std::move(next)))return true;
      chosen.pop_back();del(alive,v);
    }
    return false;
  }
};
// Every selected extension is independent. The allowed fringe additionally
// benefits from simultaneous removal of any core words in the opened core set.
struct Region{
  Words fixed,w;
  std::vector<Set> adj;
  IDs start;
};
Region region(const Family& f,const Words& incumbent,int epoch,Generator& rng){
  std::vector<bool> core_kept(f.core.size(),false);
  Words old_fringe;
  for(auto w:incumbent){auto p=f.coreidx.find(w);if(p==f.coreidx.end())old_fringe.push_back(w);else core_kept[p->second]=true;}
  // Different epochs select neighborhoods from real near-miss proposals.
  // Their blockers' unions make co-funded removals available together.
  IDs counts(f.core.size());int samples=2800+(rng()%6500);
  int fringe_limit=epoch%4==0?4:epoch%4==1?2:3;
  for(int i=0;i<samples;i++){
    auto j=rng()%f.fringe.size();int nf=0;for(auto w:old_fringe)if(conflicts(w,f.fringe[j])&&++nf>fringe_limit)break;
    if(nf>fringe_limit)continue;
    int nc=0;for(auto k:f.blocked[j]) nc+=core_kept[k];
    if(nc==0||nc>3)continue;
    int votes=(1+fringe_limit-nf)*(4-nc);for(auto k:f.blocked[j])if(core_kept[k])counts[k]+=votes;
  }
  IDs ranked(f.core.size());std::iota(ranked.begin(),ranked.end(),0);shuffle(ranked,rng);
  std::vector<int> score(counts.size());
  for(size_t i=0;i<score.size();i++)score[i]=counts[i]*(4+rng()%24)+rng()%55;
  std::stable_sort(ranked.begin(),ranked.end(),[&](int a,int b){return score[a]>score[b];});
  int budget=epoch%9==0?0:6+rng()%(epoch%3==0?75:37);
  for(int j=0;j<budget;j++)core_kept[ranked[j]]=false;
  Region z;
  for(size_t k=0;k<f.core.size();k++)(core_kept[k]?z.fixed:z.w).push_back(f.core[k]);
  for(size_t i=0;i<f.fringe.size();i++){bool ok=true;for(auto k:f.blocked[i])if(core_kept[k]){ok=false;break;}if(ok) z.w.push_back(f.fringe[i]);}
  shuffle(z.w,rng);std::unordered_set<Word> seen(incumbent.begin(),incumbent.end());
  int n=z.w.size();z.adj.assign(n,Set((n+63)/64));
  for(int i=0;i<n;i++){
    if(seen.count(z.w[i]))z.start.push_back(i);
    for(int j=0;j<i;j++)if(!conflicts(z.w[i],z.w[j])){put(z.adj[i],j);put(z.adj[j],i);}
  }
  return z;
}
IDs improve(const Region& z,int rounds,Generator& rng,long long& nodes){
  IDs best=z.start,current=best;
  Set all=mask_for(z.w.size());
  for(int step=0;step<rounds;step++){
    if(step%101==0||current.size()+4<best.size())current=best;
    shuffle(current,rng);int release=4+(rng()%std::max(6,(int)current.size()/2));
    // As well as uniformly selected removals, choose the blockers of pivots
    // that already fit almost the whole incumbent. Complete their union
    // while concentrating the repair on proposals those pivots enable.
    IDs keep;
    if(step%3==0)keep.assign(current.begin()+std::min(release,(int)current.size()),current.end());
    else{
      std::vector<bool> rm(z.w.size());int marked=0;
      for(int attempt=0;attempt<120 && marked<release;attempt++){
        int x=rng()%z.w.size(); IDs hits;for(int v:current)if(!bit(z.adj[x],v))hits.push_back(v);
        if(hits.size()>10)continue;
        for(int v:hits)if(!rm[v]){rm[v]=true;++marked;}
      }
      for(int v:current)if(!rm[v])keep.push_back(v);
    }
    Set free=all;
    for(int v:keep)intersect(free,z.adj[v]);
    // Prune the repair to just the induced free graph so colors are cheap.
    IDs free_ids;for(int i=first(free);i>=0;i=first(free)){free_ids.push_back(i);del(free,i);}
    shuffle(free_ids,rng);int n=free_ids.size();
    int prev=(int)current.size()-(int)keep.size();
    if(n<=prev||!prev)continue;
    int target=prev+(step%6<3?1:0)-(step%17==0?1:0);
    std::vector<Set> sub(n,Set((n+63)/64));
    for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(bit(z.adj[free_ids[i]],free_ids[j])){put(sub[i],j);put(sub[j],i);}
    CliqueRepair solver{sub,step%13==0?2400:200,0,target,{},{}};
    solver.solve(mask_for(n));nodes+=solver.nodes;
    if((int)solver.solution.size()<target)continue;
    current=keep;for(int i:solver.solution)current.push_back(free_ids[i]);
    if(current.size()>best.size()||(current.size()==best.size()&&rng()%3==0))best=current;
  }
  return best;
}
// A forced alternative is kept for an epoch. The algorithm can carry an
// initially losing pivot across epochs while the clique repairs regrow a book.
void force_pivots(Region& z,Generator& rng,int howmany) {
    IDs locked;
    for(int pick=0;pick<howmany;++pick){
        std::vector<bool> member(z.w.size());
        for(int k:z.start)member[k]=true;
        IDs pool; int target=2+rng()%8;
        for(int x=0;x<(int)z.w.size();x++){
            if(member[x])continue;
            bool good=true;for(int v:locked)good &= bit(z.adj[x],v);
            if(!good)continue;
            int n=0;for(int v:z.start) if(!bit(z.adj[x],v)) ++n;
            if(n>0&&n<=target)pool.push_back(x);
        }
        if(pool.empty())break;
        int x=pool[rng()%pool.size()];
        locked.push_back(x);z.start.erase(std::remove_if(z.start.begin(),z.start.end(),[&](int y){return !bit(z.adj[x],y);}),z.start.end());
    }
    if(locked.empty())return;
    Set eligible=mask_for(z.w.size());
    for(int x:locked){z.fixed.push_back(z.w[x]);intersect(eligible,z.adj[x]);}
    IDs idx;for(int i=0;i<(int)z.w.size();i++)if(bit(eligible,i))idx.push_back(i);
    std::vector<bool> in(z.w.size());for(int x:z.start)in[x]=true;
    Words w; IDs start;std::vector<Set> adj(idx.size(),Set((idx.size()+63)/64));
    for(int i=0;i<(int)idx.size();i++){
        if(in[idx[i]])start.push_back(i);w.push_back(z.w[idx[i]]);
        for(int j=0;j<i;j++)if(bit(z.adj[idx[i]],idx[j])){put(adj[i],j);put(adj[j],i);}
    }
    z.w.swap(w);z.start.swap(start);z.adj.swap(adj);
}
#ifndef FRINGE_NO_MAIN
int main(int argc,char**argv){
 if(argc!=7&&argc!=9){std::cerr<<"search A.hex B.hex outdir epochs rounds rngseed [canonical-family.hex extra-candidates.hex]\n";return 2;}
 auto a=read_words(argv[1]),b=read_words(argv[2]);verify(a);verify(b);
 Words extra=argc==9?read_words(argv[8]):Words{};
 extra.insert(extra.end(),a.begin(),a.end());extra.insert(extra.end(),b.begin(),b.end());
 Family f(argc==9?read_words(argv[7]):a,extra);
 
 std::string out=argv[3];std::filesystem::create_directories(out);
 int count=std::stoi(argv[4]),rounds=std::stoi(argv[5]);Generator rng(std::stoul(argv[6]));
 std::vector<Words> elite{a,b};Words best=a.size()>=b.size()?a:b,current=best;long long nodes=0;
 for(int epoch=0;epoch<count;epoch++){
    if(epoch%29==0)current=elite[rng()%elite.size()];
    Region z=region(f,current,epoch,rng);
    if(epoch%5==0||rng()%100<18)force_pivots(z,rng,1+(rng()%4==0));
    auto ext=improve(z,rounds,rng,nodes);
    auto w=z.fixed;for(int i:ext)w.push_back(z.w[i]);std::sort(w.begin(),w.end());
    if(w.size()+6>=best.size())current=w;
    if(w.size()>=best.size()){
      if(w.size()>best.size()){
        best=w;elite.clear();save(w,(out+"/best_"+std::to_string(w.size())+".hex").c_str());
        std::cout<<"epoch "<<epoch<<" score "<<w.size()<<" nodes "<<nodes<<" region "<<z.w.size()<<std::endl;
      }
      if(std::find(elite.begin(),elite.end(),w)==elite.end()){if(elite.size()>=24)elite[rng()%elite.size()]=w;else elite.push_back(w);}
    }
    if(epoch%20==19)std::cout<<"progress "<<epoch+1<<" best "<<best.size()<<" elite "<<elite.size()<<" nodes "<<nodes<<std::endl;
 }
 save(best,(out+"/terminal.hex").c_str());std::cout<<"complete best "<<best.size()<<" nodes "<<nodes<<std::endl;
}

#endif
