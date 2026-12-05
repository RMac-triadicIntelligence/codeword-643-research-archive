// Exact weighted-clique tests on selected fivefold-invariant neighborhoods.
#define main original_unused_main
#include "../../structure/dual_search.cpp"
#undef main
#include <map>
#include <numeric>
using std::vector;
struct Orbit { Words xs; vector<int> blocked; };
struct Branch {
    const vector<vector<unsigned char>>& adj;
    const vector<int>& weight;
    uint64_t left;
    vector<int> path,best;
    int score,goal;
    bool solve(vector<int> c,int v) {
        if(!left || score>=goal) return false;
        --left;
        vector<int> seq,bound;
        int ub=0;
        while(!c.empty()) {
            vector<int> same,remain;
            int cap=0;
            for(int x:c) {
                bool ok=true;
                for(int y:same)if(adj[x][y]){ok=false;break;}
                if(!ok){remain.push_back(x);continue;}
                same.push_back(x);cap=std::max(cap,weight[x]);
                seq.push_back(x);bound.push_back(ub+cap);
            }
            ub+=cap;c.swap(remain);
        }
        for(int i=int(seq.size())-1;i>=0;--i) {
            if(v+bound[i]<=score || !left || score>=goal)break;
            int x=seq[i]; path.push_back(x);
            if(v+weight[x]>score){score=v+weight[x];best=path;}
            vector<int> next;
            for(int j=0;j<i;++j)if(adj[x][seq[j]])next.push_back(seq[j]);
            if(!next.empty())solve(std::move(next),v+weight[x]);
            path.pop_back();
        }
        return true;
    }
};
int main(int argc,char** argv){
 if(argc!=7) return 1;
 auto input=read_words(argv[1]); auto pool=build_pool(input);std::ifstream mf(argv[2]);int m[32];for(int& v:m)mf>>v;
 const int epochs=std::stoi(argv[4]), cap=std::stoi(argv[5]);Generator rng(std::stoul(argv[6]));
 auto rot=[&](Word x){Word y=0;while(x){int i=__builtin_ctz(x);y|=Word(1)<<m[i];x&=x-1;}return y;};
 auto orbit=[&](Word x){Words r{x};for(Word y=rot(x);y!=x;y=rot(y)){if(r.size()>=5)throw std::runtime_error("invalid map");r.push_back(y);}return r;};
 auto conflict=[](const Words& a,const Words& b){for(auto y:b)if(conflicts(a[0],y))return true;return false;};
 vector<Orbit> core, ext;
 std::unordered_set<Word> allowed(pool.words.begin(),pool.words.end());
 for(Word x:pool.words){
  auto o=orbit(x);if(*std::min_element(o.begin(),o.end())!=x)continue;
  for(Word y:o)if(!allowed.count(y)) throw std::runtime_error("pool not invariant"); 
  bool okay=true;for(size_t j=1;j<o.size();++j)if(conflicts(x,o[j]))okay=false;
  if(!okay)continue;
  if(x&pool.axis)ext.push_back({o,{}});else core.push_back({o,{}});
 }
 for(auto& o:ext)for(int j=0;j<int(core.size());++j)if(conflict(o.xs,core[j].xs))o.blocked.push_back(j);
 vector<int> hist(core.size()+1);for(auto& o:ext) ++hist[o.blocked.size()];
 std::cout<<"core_units "<<core.size()<<" ext_units "<<ext.size()<<" zero "<<hist[0]<<" one "<<hist[1]<<" two "<<hist[2]<<std::endl;
 vector<int> order(core.size());std::iota(order.begin(),order.end(),0);
 int top=input.size();save(input,argv[3]);vector<int> elite;
 for(int e=0;e<epochs;++e){
  vector<bool> drop(core.size()); vector<int> opened;
  if(e>0 && e<=int(core.size())) opened.push_back(e-1);
  else if(e>int(core.size())){
    int want=1+rng()%16;
    if(e%4 && !elite.empty()){opened=elite;shuffle(opened,rng);if(opened.size()>2)opened.resize(rng()%(opened.size()+1));}
    for(int i:opened)drop[i]=true;
    // Select promising bundles by the number of blockers already covered.
    if(e%2==0 && !ext.empty()){
        for(int k=0;k<100 && (int)opened.size()<want;k++){
            auto& a=ext[rng()%ext.size()];if(a.blocked.size()>4)continue;
            for(int i:a.blocked)if(!drop[i]){drop[i]=true;opened.push_back(i);}
        }
    }
    shuffle(order,rng);for(int i:order)if(!drop[i] && (int)opened.size()<want){drop[i]=true;opened.push_back(i);}
  }
  for(int j:opened)drop[j]=true;
  Words fixed;vector<const Words*> opts;
  for(int j=0;j<(int)core.size();++j){
    if(drop[j])opts.push_back(&core[j].xs);else fixed.insert(fixed.end(),core[j].xs.begin(),core[j].xs.end());
  }
  for(auto& o:ext){bool ok=true;for(int j:o.blocked)if(!drop[j]){ok=false;break;}if(ok) opts.push_back(&o.xs);}
  const int n=opts.size();
  vector<vector<unsigned char>> adj(n,vector<unsigned char>(n));
  vector<int> weight(n),idx(n);std::iota(idx.begin(),idx.end(),0);
  for(int i=0;i<n;++i){weight[i]=opts[i]->size();for(int j=0;j<i;++j)adj[i][j]=adj[j][i]=!conflict(*opts[i],*opts[j]);}
  // A quick greedy incumbent provides guidance to the bounded branch-and-bound.
  Branch solve{adj,weight,(uint64_t)cap,{}, {},0,top+1-(int)fixed.size()};
  for(int r=0;r<20;r++){
    shuffle(idx,rng);vector<int> sol;int score=0;
    for(int i:idx){bool ok=true;for(int j:sol)if(!adj[i][j]){ok=false;break;}if(ok){sol.push_back(i);score+=weight[i];}}
    if(score>solve.score){solve.score=score;solve.best=sol;}
  }
  shuffle(idx,rng);solve.solve(idx,0);
  if(e==0)std::cout<<"fixed-core optimum or lower bound "<<fixed.size()+solve.score<<" free "<<opts.size()<<" remaining nodes "<<solve.left<<std::endl;
  int score=fixed.size()+solve.score;
  if(score>top || (score==top && rng()%3==0)){
    elite.clear();vector<bool> restored(core.size());
    for(int j:solve.best)for(int k:opened)if(opts[j]==&core[k].xs)restored[k]=true;
    for(int j:opened)if(!restored[j])elite.push_back(j);
    if(score>top){
      top=score;Words out=fixed;for(int j:solve.best)out.insert(out.end(),opts[j]->begin(),opts[j]->end());
      save(out,argv[3]);std::cout<<"improvement "<<score<<" epoch "<<e<<" opener "<<opened.size()<<" missing core units "<<elite.size()<<std::endl;
    }
  }
 }
 std::cout<<"completed "<<epochs<<" cap "<<cap<<" best "<<top<<std::endl;
}
