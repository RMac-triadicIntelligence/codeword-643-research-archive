// Hybridize weight layers by translations preserving Hamming geometry.
// A constant-weight filtered translated book is itself valid. Its union with an
// archived target has a bipartite conflict graph. A maximum matching gives a
// minimum cover; its complement yields an exact maximum-size compatible union.
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <vector>
#include <sstream>
#include <iomanip>
#include <filesystem>
using Word=uint32_t;using Words=std::vector<Word>;
int wt(Word x){return __builtin_popcount(x);}
Words read(const char*p){Words x;std::ifstream in(p);Word w;while(in>>std::hex>>w)x.push_back(w);std::sort(x.begin(),x.end());return x;}
void save(Words w,std::string name){std::sort(w.begin(),w.end());std::ofstream out(name);for(auto x:w)out<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<x<<'\n';}
bool dfs(int u,const std::vector<std::vector<int>>& edges,std::vector<int>& pair,std::vector<int>& seen,int tick){
 for(int v:edges[u])if(seen[v]!=tick){seen[v]=tick;if(pair[v]==-1||dfs(pair[v],edges,pair,seen,tick)){pair[v]=u;return true;}}
 return false;
}
Words best_union(const Words& a,const Words& b,int threshold){
 Words shared,left,right;
 std::set_intersection(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(shared));
 std::set_difference(a.begin(),a.end(),b.begin(),b.end(),std::back_inserter(left));
 std::set_difference(b.begin(),b.end(),a.begin(),a.end(),std::back_inserter(right));
 // The smaller partition may reach full matching early; no strict gain then.
 std::vector<std::vector<int>> edges(right.size());
 std::vector<int> pair(left.size(),-1),seen(left.size(),-1);
 int matching=0;
 for(size_t j=0;j<right.size();j++){
   for(size_t i=0;i<left.size();i++)if(wt(left[i]^right[j])<12)edges[j].push_back(i);
   if(dfs(j,edges,pair,seen,j))matching++;
 }
 if(int(a.size()+right.size())-matching<=threshold)return {};
 std::vector<int> inverse(right.size(),-1);
 for(int j=0;j<(int)pair.size();j++)if(pair[j]>=0)inverse[pair[j]]=j;
 std::vector<bool> rq(right.size()),lq(left.size());std::queue<int> todo;
 for(int j=0;j<(int)right.size();j++)if(inverse[j]<0){todo.push(j);rq[j]=true;}
 while(!todo.empty()){int j=todo.front();todo.pop();for(int k:edges[j])if(inverse[j]!=k&&!lq[k]){lq[k]=true;if(pair[k]>=0&&!rq[pair[k]]){rq[pair[k]]=true;todo.push(pair[k]);}}}
 Words result=shared;
 for(int j=0;j<(int)right.size();j++)if(rq[j])result.push_back(right[j]);
 for(int k=0;k<(int)left.size();k++)if(!lq[k])result.push_back(left[k]);
 if(int(result.size())!=int(a.size()+right.size())-matching)throw 1;
 for(size_t i=0;i<result.size();i++)for(size_t j=0;j<i;j++)if(wt(result[i]^result[j])<12)throw 2;
 return result;
}
std::set<Word> starts(){
 std::set<Word> D={0};
 for(Word seed:{0x0088e96eu,0x400c31b7u})for(int rep=0;rep<5;rep++){
  std::set<Word> plus;for(auto x:D)plus.insert(x^seed);D.insert(plus.begin(),plus.end());
  seed=(seed&0xc0000000u)|((seed&0x00ffffffu)<<6)|((seed&0x3fffffffu)>>24);
 }
 return D;
}
int main(int argc,char**argv){
 if(argc!=4)return 2;auto a=read(argv[1]),b=read(argv[2]);int w=wt(a[0]),score=a.size();std::filesystem::create_directories(argv[3]);
 auto d=starts();std::set<Word> translations;for(auto x:d)translations.insert(x^0x134d34d3u^0x08208208u);
 for(int i=0;i<32;i++)for(int j=0;j<i;j++)translations.insert((1u<<i)|(1u<<j));
 int trials=0;for(Word delta:translations){Words moved;for(auto x:b){x^=delta;if(wt(x)==w)moved.push_back(x);}std::sort(moved.begin(),moved.end());if(moved.empty())continue;
  auto el=best_union(a,moved,score);++trials;if(!el.empty()){score=el.size();save(el,std::string(argv[3])+"/best_"+std::to_string(score)+".hex");std::cout<<"size "<<score<<" translation "<<std::hex<<delta<<std::dec<<std::endl;}
 }
 std::cout<<"nonempty filtered parents "<<trials<<" best "<<score<<" target weight "<<w<<std::endl;
}
