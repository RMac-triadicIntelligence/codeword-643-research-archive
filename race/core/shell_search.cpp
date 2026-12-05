// A bounded set-packing search on order-five orbits. Hamming constraints
// are evaluated on every rotated representative when building the graph.
#define main orbit_baseline_main
#include "../../structure/dual_search.cpp"
#include <numeric>
using std::vector;
#undef main
using Bits=std::vector<uint64_t>;
struct Graph {
    int n, width;
    vector<Bits> rows;
    Graph(int n):n(n),width((n+63)/64),rows(n,Bits(width)){}
    void set(int a,int b){rows[a][b>>6]|=1ull<<(b&63);}
    bool edge(int a,int b)const{return rows[a][b>>6]>>(b&63)&1;}
};
struct FastClique {
    const Graph& g;const vector<int>& weights;int cap,goal;
    vector<int> best,stack;int score=0,spent=0;
    void run(Bits open,int weight=0){
        if(++spent>cap || score>=goal)return;
        vector<int> sorted, bounds;
        int ub=0;
        for(;;){
            Bits color=open;int capWeight=0;
            for(int chunk=0;chunk<g.width;++chunk)while(color[chunk]){
                const int j=__builtin_ctzll(color[chunk]), u=64*chunk+j;
                open[chunk]&=~(1ull<<j);color[chunk]&=~(1ull<<j);
                for(int b=chunk;b<g.width;++b)color[b]&=~g.rows[u][b];
                capWeight=std::max(capWeight,weights[u]);sorted.push_back(u);bounds.push_back(ub+capWeight);
            }
            if(!capWeight)break;
            ub+=capWeight;
        }
        for(int x:sorted)open[x>>6]|=1ull<<(x&63);
        for(int i=int(sorted.size())-1;i>=0;--i){
            if(weight+bounds[i]<=score || spent>=cap || score>=goal)break;
            int u=sorted[i];
            stack.push_back(u);int nextWeight=weight+weights[u];
            if(nextWeight>score){score=nextWeight;best=stack;}
            Bits next(g.width);bool nonempty=false;
            for(int b=0;b<g.width;++b){next[b]=open[b]&g.rows[u][b];nonempty|=next[b]!=0;}
            if(nonempty)run(std::move(next),nextWeight);
            stack.pop_back();open[u>>6]&=~(1ull<<(u&63));
        }
    }
};
int main(int argc,char**argv){
 const bool include_singletons=argc>=9 && argc<=11 && std::string(argv[8])=="singletons";
 if(argc!=8 && !include_singletons){std::cerr<<"usage: shell core.hex map initial.hex output.hex epochs nodecap seed\n";return 1;}
 Words core=read_words(argv[1]),start=read_words(argv[3]);Pool pool=build_pool(core);
 const int epochs=std::stoi(argv[5]), cap=std::stoi(argv[6]);Generator rng(std::stoul(argv[7]));
 std::ifstream f(argv[2]);std::array<int,32> perm;for(int& i:perm)f>>i;
 auto rotate=[&](Word x){Word y=0;while(x){int i=__builtin_ctz(x);y|=Word(1)<<perm[i];x&=x-1;}return y;};
 Words anchors;
 if(argc==11){
    anchors=read_words(argv[10]);
    for(Word x:anchors)if(rotate(x)!=x)throw std::runtime_error("anchor must be a fixed word");
    start.erase(std::remove_if(start.begin(),start.end(),[&](Word w){return std::any_of(anchors.begin(),anchors.end(),[&](Word a){return a!=w && conflicts(a,w);});}),start.end());
    start.insert(start.end(),anchors.begin(),anchors.end());std::sort(start.begin(),start.end());start.erase(std::unique(start.begin(),start.end()),start.end());
    verify(start);
    pool.words.insert(pool.words.end(),anchors.begin(),anchors.end());
    std::cout<<"anchored fixed words "<<anchors.size()<<" initial score "<<start.size()<<std::endl;
 }
 if(argc>=10){
    for(Word x:read_words(argv[9])){
      pool.words.push_back(x);for(Word y=rotate(x);y!=x;y=rotate(y))pool.words.push_back(y);
    }
    std::sort(pool.words.begin(),pool.words.end());pool.words.erase(std::unique(pool.words.begin(),pool.words.end()),pool.words.end());
    std::cout<<"expanded pool "<<pool.words.size()<<std::endl;
 }
 vector<Words> orbs;vector<int> weight,initial;std::unordered_set<Word> base(start.begin(),start.end());
 for(Word x:pool.words){
    if(std::any_of(anchors.begin(),anchors.end(),[&](Word a){return a!=x && conflicts(a,x);}))continue;
    Words orb{x};for(Word y=rotate(x);y!=x;y=rotate(y))orb.push_back(y);
    if(*std::min_element(orb.begin(),orb.end())!=x)continue;
    if(std::any_of(orb.begin()+1,orb.end(),[&](Word u){return conflicts(x,u);}))continue;
    int included=std::count_if(orb.begin(),orb.end(),[&](Word u){return base.count(u);});
    if(included && included!=(int)orb.size())throw std::runtime_error("initial seed not invariant");
    if(included)initial.push_back(orbs.size());
    orbs.push_back(orb);weight.push_back(orb.size());
 }
 int n=orbs.size();Graph conflict(n);
 for(int i=0;i<n;++i){conflict.set(i,i);for(int j=0;j<i;++j){
    bool hit=false;for(Word x:orbs[j]){if(conflicts(x,orbs[i][0])){hit=true;break;}}
    if(hit){conflict.set(i,j);conflict.set(j,i);}
 }}
 auto mass=[&](const vector<int>& sol){int s=0;for(int i:sol)s+=weight[i];return s;};
 if(mass(initial)!=(int)start.size())throw std::runtime_error("initial seed lost");
 vector<int> current=initial, best=initial;
 auto export_best=[&](){Words result;for(int i:best)result.insert(result.end(),orbs[i].begin(),orbs[i].end());save(result,argv[4]);};
 export_best();
 vector<int> sample(n);std::iota(sample.begin(),sample.end(),0);
 int recent=0;uint64_t explored=0;
 for(int ep=0;ep<epochs;++ep){
    if(ep%80==0 || mass(current)+10<mass(best))current=best;
    vector<char> release(n); const int mode=ep%6;
    int num=(mode<3?1+rng()%7:1+rng()%17);
    if(mode!=5){
      // Prefer several low-conflict orbit pivots: merge their blocker sets.
      for(int b=0;b<num;++b){
         vector<int> blockers,chosen;int lowest=100000;
         for(int p=0;p<10+(ep%7)*4;++p){
            int id=rng()%n;int score=0;blockers.clear();bool old=false;
            for(int v:current){
               if(v==id)old=true;
               if(!release[v] && conflict.edge(id,v)){blockers.push_back(v);score+=weight[v];}
            }
            if(!old && score>0 && score<lowest){lowest=score;chosen=blockers;}
         }
         for(int v:chosen)release[v]=1;
      }
    }
    // Open part or all of the sparse opposite slice. Occasionally open a
    // random core orbit as well, making holes beyond the previous winner.
    for(int v:current){
      if((orbs[v][0]&pool.axis) && (rng()%100 < 40+(ep%4)*18))release[v]=1;
      else if(rng()%1000 < (unsigned)(mode==5?75:9))release[v]=1;
    }
    if(include_singletons)for(int v:current)if(weight[v]==1)release[v]=1;
    if(!anchors.empty())for(int v:current)if(std::find(anchors.begin(),anchors.end(),orbs[v][0])!=anchors.end())release[v]=0;
    vector<int> fixed,prior;Bits allowed(conflict.width,~0ull);
    for(int v:current)if(release[v])prior.push_back(v);else{
      fixed.push_back(v);for(int b=0;b<conflict.width;++b)allowed[b]&=~conflict.rows[v][b];
    }
    vector<int> free;
    for(int b=0;b<conflict.width;++b)while(allowed[b]){
      int j=__builtin_ctzll(allowed[b]);allowed[b]&=allowed[b]-1;
      if(64*b+j<n)free.push_back(64*b+j);
    }
    if(free.size()>900 || free.empty())continue;
    shuffle(free,rng);
    Graph local(free.size()); vector<int> qw, priorLocal;
    for(int i=0;i<int(free.size());++i){
       int u=free[i];qw.push_back(weight[u]);if(release[u])priorLocal.push_back(i);
       for(int j=0;j<i;++j)if(!conflict.edge(u,free[j])){local.set(i,j);local.set(j,i);}
    }
    int baseline=mass(prior),expected=mass(best)-mass(fixed);
    int threshold=(ep%7<3)?baseline:expected+1;
    if(ep%11==6)threshold=baseline-5;
    // Look for a different plateau solution, or a strictly higher solution.
    FastClique search{local,qw,cap,threshold,{}, {},std::max(0,threshold<=baseline?threshold-1:baseline),0};
    Bits all(local.width,~0ull);if(free.size()%64)all.back()=(1ull<<(free.size()%64))-1;
    search.run(std::move(all));explored+=search.spent;
    if(!search.best.empty()){
        vector<int> next=fixed;for(int i:search.best)next.push_back(free[i]);
        if(mass(next)>=threshold)current=std::move(next);
        if(mass(current)>mass(best)){
            best=current;export_best();std::cout<<"new "<<mass(best)<<" epoch "<<ep<<" options "<<free.size()<<" visited "<<explored<<std::endl;
        }else if(mass(current)==mass(best) && rng()%7==0){best=current;recent++;}
    }
    if(ep%2000==1999)std::cout<<"epoch "<<ep+1<<" best "<<mass(best)<<" rewrites "<<recent<<std::endl;
 }
 std::cout<<"complete epochs "<<epochs<<" cap "<<cap<<" nodes "<<explored<<" best "<<mass(best)<<std::endl;
}
