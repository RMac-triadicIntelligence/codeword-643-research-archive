// Neutral or positive orbit trades on the order-five quotient, with movable core and fringe.
// Input candidates are symmetry-representative five-orbits, one minimum hex word per line.
#include <set>
#define main enumeration_main
#include "orbit_search.cpp"
#undef main
using Bits=std::array<uint64_t,3>;
int weight(Bits a){return __builtin_popcountll(a[0])+__builtin_popcountll(a[1])+__builtin_popcountll(a[2]);}
bool sub(Bits a,Bits b){return !(a[0]&~b[0])&&!(a[1]&~b[1])&&!(a[2]&~b[2]);}
int main(int argc,char**argv){
 if(argc!=6){std::cerr<<"usage orbit_walk start.hex candidate_reps.hex epochs rng outdir\n";return 2;}
 std::vector<W> singleton, reps, pool;
 std::ifstream fin(argv[1]);for(W w;fin>>std::hex>>w;){auto o=orbit(w);if(w!=*std::min_element(o.begin(),o.end()))continue;if(o.size()==1)singleton.push_back(w);else reps.push_back(w);}
 std::ifstream cat(argv[2]);for(W w;cat>>std::hex>>w;){bool ok=self(w);for(auto a:singleton)ok &= fits(a,w);if(ok)pool.push_back(w);}
 pool.insert(pool.end(),reps.begin(),reps.end());std::sort(pool.begin(),pool.end());pool.erase(std::unique(pool.begin(),pool.end()),pool.end());
 std::string dir=argv[5];int epochs=atoi(argv[3]);std::mt19937 rng(atoi(argv[4]));V initial;for(auto a:reps)initial.push_back(std::lower_bound(pool.begin(),pool.end(),a)-pool.begin());
 std::vector<Bits> blocks(pool.size());V state=initial,best=initial,good=initial;
 auto setSlot=[&](int slot,int id){auto bit=1ull<<(slot%64);for(unsigned i=0;i<pool.size();i++){if(id>=0&&!fits(pool[i],pool[id]))blocks[i][slot/64]|=bit;else blocks[i][slot/64]&=~bit;}};
 auto setState=[&](V v){int n=std::max(v.size(),state.size());for(int j=0;j<n;j++)if(j>=(int)state.size()||j>=(int)v.size()||state[j]!=v[j])setSlot(j,j<(int)v.size()?v[j]:-1);state=v;};
 state.clear();setState(initial);
 long long nodes=0;int accepted=0;std::set<V> seen;bool rebuild=true;V near;
 for(int ep=0;ep<epochs;ep++){
  if(ep&&ep%180==0){setState(ep%720==0?initial:good);rebuild=true;}
  if(rebuild){near.clear();for(int i=0;i<(int)pool.size();i++){int count=weight(blocks[i]);if(count>=1&&count<=10)near.push_back(i);}rebuild=false;}
  Bits release{};int wanted=6+(ep%9==0?rng()%32:rng()%16);
  while(weight(release)<wanted){
    if(rng()%4){auto b=blocks[near[rng()%near.size()]];for(int k=0;k<3;k++)release[k]|=b[k];}
    else{int slot=rng()%state.size();release[slot/64]|=1ull<<(slot%64);}
  }
  int lost=weight(release);V free;for(int i=0;i<(int)pool.size();i++)if(sub(blocks[i],release))free.push_back(i);
  bool neutral=ep%3==0;int desired=lost+(neutral?0:1);if(ep%19==0)desired=lost-1;
  bool hasGrowthGoal=state.size()+desired-lost>best.size();
  std::shuffle(free.begin(),free.end(),rng);std::vector<W>w;for(auto i:free)w.push_back(pool[i]);Search sol(w,desired,hasGrowthGoal?1200:250);V order(free.size());for(unsigned i=0;i<free.size();i++)order[i]=i;
  if(sol.descend(order)){
   V old,chosen;for(int j=0;j<(int)state.size();j++)if((release[j/64]>>(j%64))&1)old.push_back(state[j]);for(auto j:sol.found)chosen.push_back(free[j]);
   std::sort(old.begin(),old.end());std::sort(chosen.begin(),chosen.end());if(old!=chosen){
    V drop,add;std::set_difference(old.begin(),old.end(),chosen.begin(),chosen.end(),std::back_inserter(drop));std::set_difference(chosen.begin(),chosen.end(),old.begin(),old.end(),std::back_inserter(add));
    V next=state;std::vector<int> erase;
    for(int x:drop){int slot=std::find(next.begin(),next.end(),x)-next.begin();if(!add.empty()){next[slot]=add.back();add.pop_back();}else erase.push_back(slot);}
    std::sort(erase.rbegin(),erase.rend());for(int j:erase){next[j]=next.back();next.pop_back();}next.insert(next.end(),add.begin(),add.end());
    setState(next);accepted++;rebuild=true;
    if(state.size()>best.size()){
      best=state;good=state;std::vector<W> book=singleton;for(int i:best){auto v=orbit(pool[i]);book.insert(book.end(),v.begin(),v.end());}
      std::sort(book.begin(),book.end());for(int i=0;i<(int)book.size();i++){if(pc(book[i])!=15)abort();for(int j=0;j<i;j++)if(pc(book[i]^book[j])<12)abort();}
      std::ofstream f(dir+"/walk_"+std::to_string(book.size())+".hex");for(auto w:book)f<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<w<<'\n';
      std::cout<<"success "<<book.size()<<" epoch "<<ep<<std::endl;
    }else if(state.size()==best.size()&&rng()%3==0){
      good=state;V key=state;std::sort(key.begin(),key.end());
      if(seen.size()<60 && seen.insert(key).second){
        std::vector<W> snapshot=singleton;for(int i:state){auto o=orbit(pool[i]);snapshot.insert(snapshot.end(),o.begin(),o.end());}
        std::sort(snapshot.begin(),snapshot.end());std::ofstream f(dir+"/plateau_"+std::to_string(seen.size())+".hex");
        for(auto w:snapshot)f<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<w<<'\n';
      }
    }
    if(state.size()+2>=best.size() && state.size()<best.size() && ep%11==0){
       V key=state;std::sort(key.begin(),key.end());
       if(seen.size()<180 && seen.insert(key).second){
         std::vector<W> snap=singleton;for(int i:state){auto v=orbit(pool[i]);snap.insert(snap.end(),v.begin(),v.end());}std::sort(snap.begin(),snap.end());
         std::ofstream f(dir+"/near_"+std::to_string(seen.size())+".hex");for(W w:snap)f<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<w<<'\n';
       }
     }
     if(state.size()+3<best.size())setState(good);
   }
  }
  nodes+=sol.nodes;
  if(ep%500==0)std::cout<<"epoch "<<ep<<" best "<<best.size()*5+singleton.size()<<" accepted "<<accepted<<" nodes "<<nodes<<"\n"<<std::flush;
 }
 std::cout<<"completed "<<epochs<<" best "<<best.size()*5+singleton.size()<<" accepted "<<accepted<<" nodes "<<nodes<<std::endl;
}
