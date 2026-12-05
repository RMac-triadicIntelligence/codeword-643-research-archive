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
