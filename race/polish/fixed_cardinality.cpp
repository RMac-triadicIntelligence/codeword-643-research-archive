// Fixed-size local search on the measured union of rotated, individually valid parents.
// The incumbent is a proposal of cardinality best+1; feasibility is reached only
// when its violated-edge count becomes zero. All putative records get all-pairs verification.
#define main unused_baseline_main
#include "dual_baseline.cpp"
#undef main
#include <numeric>
#include <string>
struct Search {
    int n; Words pool; std::vector<std::vector<unsigned char>> bad;
    std::vector<std::vector<int>> adj; std::vector<int> cost, taboo;
    std::vector<char> active;
    Search(Words p):n(p.size()),pool(std::move(p)),bad(n,std::vector<unsigned char>(n)),adj(n),cost(n),taboo(n),active(n){
        for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(conflicts(pool[i],pool[j])){
            bad[i][j]=bad[j][i]=1;adj[i].push_back(j);adj[j].push_back(i);
        }
    }
    void toggle(int v,int value) {active[v]=(value==1);for(int i:adj[v])cost[i]+=value;}
    int load(const Words& start) {
        std::fill(active.begin(),active.end(),0); std::fill(cost.begin(),cost.end(),0); std::fill(taboo.begin(),taboo.end(),-1);
        for(Word x:start){int i=std::lower_bound(pool.begin(),pool.end(),x)-pool.begin();if(i==n||pool[i]!=x)throw std::runtime_error("seed not in pool");toggle(i,1);}
        return 0;
    }
    Words selected(){Words s;for(int i=0;i<n;i++)if(active[i])s.push_back(pool[i]);return s;}
    int outside(Generator&g){int i;do{i=g()%n;}while(active[i]);return i;}
};
int main(int argc,char**argv){
 if(argc!=6){std::cerr<<"fixed_cardinality pool seed out-prefix RNG iterations\n";return 2;}
 Words pool=read_words(argv[1]),best=read_words(argv[2]);std::sort(pool.begin(),pool.end());Search s(pool);verify(best);
 Generator g(std::stoul(argv[4]));int iterations=std::stoi(argv[5]);std::vector<Words>bases{best};
 int err=0,low=999,stale=999999,rest=0,visits1=0,times0=0;
 for(int step=0;step<iterations;step++){
    if(stale>1200||step%10000==0){
        auto&base=bases[g()%bases.size()];s.load(base);int x=s.outside(g);
        // Choose among the least conflicting of a changing sample.
        for(int i=0;i<24;i++){int y=s.outside(g);if(s.cost[y]<s.cost[x])x=y;}
        err=s.cost[x];s.toggle(x,1);stale=0;low=err;++rest;
    }
    if(!err){
        best=s.selected();verify(best);save(best,(std::string(argv[3])+".hex").c_str());save(best,(std::string(argv[3])+"_"+std::to_string(best.size())+".hex").c_str());
        std::cout<<"improvement="<<best.size()<<" step="<<step<<std::endl;
        bases={best};stale=10000;times0++;continue;
    }
    // Save alternative best-sized feasible parents when all violations meet at one endpoint.
    std::vector<int> offenders;for(int i=0;i<s.n;i++)if(s.active[i]&&s.cost[i]){
        offenders.push_back(i);
        if(s.cost[i]==err && err<=3 && g()%37==0){
            s.toggle(i,-1);auto base=s.selected();s.toggle(i,1);
            if(std::find(bases.begin(),bases.end(),base)==bases.end()){
                if(bases.size()<42)bases.push_back(std::move(base));else bases[1+g()%(bases.size()-1)]=std::move(base);
            }
        }
    }
    if(err==1)visits1++;
    int remove=-1,add=-1,delta=1000000,ties=0;
    bool noisy=stale%71==70 || g()%1000<12;
    for(int u:offenders){
        for(int j=0;j<s.n;j++)if(!s.active[j]){
            int d=s.cost[j]-s.bad[u][j]-s.cost[u];
            if(s.taboo[j]>step && d+err>0)continue;
            int score=8*d;
            if(noisy)score+=int(g()%28);else if(stale%7==6)score+=int(g()%9);
            if(score<delta){delta=score;ties=0;}
            if(score==delta && g()%++ties==0){remove=u;add=j;}
        }
    }
    if(remove<0){stale=2000;continue;}
    err-=s.cost[remove];s.toggle(remove,-1);err+=s.cost[add];s.toggle(add,1);
    s.taboo[remove]=step+3+g()%(3+std::min(25,stale/75));
    if(err<low){low=err;stale=0;}else stale++;
 }
 std::cout<<"final="<<best.size()<<" iterations="<<iterations<<" restarts="<<rest<<" one-edge visits="<<visits1<<" successful="<<times0<<std::endl;
}
