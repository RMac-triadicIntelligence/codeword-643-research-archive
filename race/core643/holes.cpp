// Search unions of the missing core words of two or more coordinate images
// of the 643 set. Subject to the frozen words, consider every compatible word.
#define FRINGE_NO_MAIN
#include "../fringe/search.cpp"
#include <map>
int main(int argc,char** argv){
 if(argc!=7)return 1;
 std::string dir=argv[1];auto path=[&](std::string n){return dir+"/"+n;};
 Words core=read_words(path("core572.hex").c_str()), common=read_words(path("common_core.hex").c_str());
 Words catalog=read_words(argv[2]);std::map<IDs,Words> groups;
 std::unordered_set<Word> cs(core.begin(),core.end()),commonset(common.begin(),common.end());
 for(auto x:catalog){IDs bs;for(int j=0;j<(int)common.size();++j)if(conflicts(x,common[j]))bs.push_back(j);groups[bs].push_back(x);}
 std::vector<Words> parents;for(int j=0;j<5;j++)parents.push_back(read_words(path("rotation"+std::to_string(j)+".hex").c_str()));
 Words best=parents[0];Generator rng(std::stoul(argv[5]));int epochs=std::stoi(argv[3]),rounds=std::stoi(argv[4]);long long nodes=0;
 std::cout<<"global no-conflict words "<<groups[{}].size()<<" catalog "<<catalog.size()<<std::endl;
 for(int e=0;e<epochs;++e){
  const Words& a=parents[rng()%parents.size()];const Words& b=parents[rng()%parents.size()];
  std::unordered_set<Word> present(a.begin(),a.end()),other(b.begin(),b.end()); Region r;
  int releaseN=e%4;IDs drop;for(int j=0;j<(int)common.size();++j)if(!present.count(common[j]))drop.push_back(j);while((int)drop.size()<releaseN){int x=rng()%common.size();if(std::find(drop.begin(),drop.end(),x)==drop.end())drop.push_back(x);}
  std::sort(drop.begin(),drop.end());for(int j=0;j<(int)common.size();++j)if(!std::binary_search(drop.begin(),drop.end(),j))r.fixed.push_back(common[j]);
  Words boundary;for(auto x:a)if(!commonset.count(x)){
   bool oncore=cs.count(x),shared=other.count(x);
   int p=oncore ? (shared?65+(e%6)*7:5+(e%4)*10) : (shared?40+(e%5)*11:5+(e%7)*8);
   if((int)(rng()%100)<p)boundary.push_back(x);
  }
  for(int mask=0;mask<(1<<drop.size());++mask){IDs key;for(int j=0;j<(int)drop.size();j++)if(mask>>j&1)key.push_back(drop[j]);auto it=groups.find(key);if(it==groups.end())continue;
   for(auto x:it->second)if(std::none_of(boundary.begin(),boundary.end(),[&](Word y){return conflicts(x,y);}))r.w.push_back(x);
  }
  r.fixed.insert(r.fixed.end(),boundary.begin(),boundary.end()); shuffle(r.w,rng);
  int n=r.w.size();r.adj.assign(n,Set((n+63)/64));for(int i=0;i<n;i++){if(present.count(r.w[i]))r.start.push_back(i);
   for(int j=0;j<i;j++)if(!conflicts(r.w[i],r.w[j])){put(r.adj[i],j);put(r.adj[j],i);}
  }
  if(r.fixed.size()+r.start.size()!=a.size())throw std::runtime_error("incomplete catalog or parent");
  if(e%4==0)force_pivots(r,rng,1+unsigned(e%13==0));
  IDs sol=improve(r,rounds,rng,nodes);Words next=r.fixed;for(int j:sol)next.push_back(r.w[j]);std::sort(next.begin(),next.end());
  if(next.size()>best.size()){best=next;save(best,argv[6]);std::cout<<"improved "<<best.size()<<" epoch "<<e<<std::endl;}
  if(next.size()+1>=best.size()&&std::find(parents.begin(),parents.end(),next)==parents.end()){
   if(parents.size()<65)parents.push_back(next);else parents[5+rng()%(parents.size()-5)]=next;
  }
  if(e%50==49)std::cout<<"epoch "<<e+1<<" best "<<best.size()<<" parents "<<parents.size()<<" nodes "<<nodes<<std::endl;
 }
 save(best,argv[6]);std::cout<<"complete best "<<best.size()<<" nodes "<<nodes<<std::endl;
}
