// Every translate of the screenshot's 1024-word linear code is internally compatible.
// Cross the current book with a complete constant-weight coset using maximum matching.
#define main ignored_dual_main
#include "../../structure/dual_search.cpp"
#undef main
#include <map>
#include <numeric>
#include <queue>
#include <set>
Word spin(Word x){return (x&0xc0000000)|((x&0xffffff)<<6)|((x&0x3fffffff)>>24);}
Words hybrid(const Words& book,const Words& donor,Generator& rng){
 std::unordered_set<Word> inc(book.begin(),book.end()),ext(donor.begin(),donor.end());Words a,b,common;
 for(Word x:book)if(ext.count(x))common.push_back(x);else a.push_back(x);
 for(Word x:donor)if(!inc.count(x))b.push_back(x);
 // Maximum matching on conflicts; taking the dual cover in this orientation maximizes donor access.
 int n=a.size(),m=b.size();std::vector<std::vector<int>> adj(n);
 for(int i=0;i<n;i++)for(int j=0;j<m;j++)if(conflicts(a[i],b[j]))adj[i].push_back(j);
 std::vector<int> matchA(n,-1),matchB(m,-1),order(n);std::iota(order.begin(),order.end(),0);shuffle(order,rng);
 for(int i:order){shuffle(adj[i],rng);for(int j:adj[i])if(matchB[j]<0){matchA[i]=j;matchB[j]=i;break;}}
 std::vector<int>visit(m,0);int epoch=0;auto dfs=[&](auto&& dfs,int i)->bool{for(int j:adj[i])if(visit[j]!=epoch){visit[j]=epoch;if(matchB[j]<0||dfs(dfs,matchB[j])){matchA[i]=j;matchB[j]=i;return true;}}return false;};
 // Repeating sweeps accommodates a greedy initialization at any matching.
 bool progress=true;while(progress){progress=false;for(int i:order)if(matchA[i]<0){epoch++;if(dfs(dfs,i))progress=true;}}
 std::vector<bool> la(n),rb(m);std::queue<int> todo;for(int i=0;i<n;i++)if(matchA[i]<0){todo.push(i);la[i]=true;}
 while(!todo.empty()){int i=todo.front();todo.pop();for(int j:adj[i])if(!rb[j]&&matchA[i]!=j){rb[j]=true;if(matchB[j]>=0&&!la[matchB[j]]){la[matchB[j]]=true;todo.push(matchB[j]);}}}
 Words result=common;for(int i=0;i<n;i++)if(la[i])result.push_back(a[i]);for(int j=0;j<m;j++)if(!rb[j])result.push_back(b[j]);
 size_t matching=0;for(int j:matchB)matching+=j>=0;if(result.size()+matching!=a.size()+b.size()+common.size())throw std::runtime_error("bad vertex cover");
 std::sort(result.begin(),result.end());return result;
}
int main(int argc,char**argv){
 if(argc!=6){std::cerr<<"usage coset_crossover start.hex core.hex sweeps seed outdir\n";return 2;}
 Words current=read_words(argv[1]),initial=current,best=current;std::sort(current.begin(),current.end());verify(current);auto initCore=read_words(argv[2]);
 auto pool=build_pool(initCore);std::array<Word,32> basis{};for(Word v:initCore){v^=initCore[0];for(int k=31;k>=0;k--)if(v>>k&1){if(basis[k])v^=basis[k];else{basis[k]=v;break;}}}
 std::map<Word,Words> groups;for(Word x:pool.words){Word y=x;for(int k=31;k>=0;k--)if(y>>k&1)y^=basis[k];groups[y].push_back(x);}
 std::vector<Words> donors;for(auto& [key,ws]:groups){verify(ws);donors.push_back(ws);}
 std::string dir=argv[5];int sweeps=atoi(argv[3]);Generator rng(atoi(argv[4]));std::vector<int> order(donors.size());std::iota(order.begin(),order.end(),0);
 unsigned changes=0,total=0,accepted=0;std::set<Words> seen;
 for(int sweep=0;sweep<sweeps;sweep++){
  if(sweep%8==0)current=best;
  if(sweep%5!=0){shuffle(current,rng);current.resize(current.size()-1-rng()%4);std::sort(current.begin(),current.end());}
  shuffle(order,rng);
  for(int j:order){auto candidate=hybrid(current,donors[j],rng);total++;
   if(candidate!=current){changes++;current=candidate;accepted++; if(current.size()==best.size() && seen.size()<100 && seen.insert(current).second){save(current,(dir+"/equal_"+std::to_string(seen.size())+".hex").c_str());}}
   if(current.size()>best.size()){best=current;save(best,(dir+"/coset_"+std::to_string(best.size())+".hex").c_str());std::cout<<"improved "<<best.size()<<" sweep "<<sweep<<" donor "<<j<<std::endl;}
  }
  std::cout<<"sweep "<<sweep<<" donors "<<order.size()<<" best "<<best.size()<<" current "<<current.size()<<" trades "<<changes<<" trials "<<total<<std::endl;
 }
}
