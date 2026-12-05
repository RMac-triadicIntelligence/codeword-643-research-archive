// Open individual words shared by differently oriented constructions, then recombine on the complete common shell.
#define main historical_dual_main
#include "../../structure/dual_search.cpp"
#undef main
#include <filesystem>
#include <set>
#include <numeric>
int main(int argc,char**argv){
 if(argc!=6){std::cerr<<"pool_search parent_folder common.hex shell.hex epochs output_folder\n";return 2;}
 namespace fs=std::filesystem;
 Words common=read_words(argv[2]),pool=read_words(argv[3]);std::set<Word> frozen(common.begin(),common.end());
 std::vector<Words>parents;
 std::vector<fs::path> paths;for(auto&e:fs::directory_iterator(argv[1]))if(e.path().extension()==".hex")paths.push_back(e.path());std::sort(paths.begin(),paths.end());
 for(auto p:paths){auto words=read_words(p.c_str());Words patch;for(auto w:words)if(!frozen.count(w))patch.push_back(w);parents.push_back(patch);}
 std::sort(pool.begin(),pool.end());std::vector<std::vector<int>> pbook;std::vector<std::vector<char>> bad(pool.size(),std::vector<char>(pool.size()));
 for(int i=0;i<(int)pool.size();i++)for(int j=0;j<i;j++)bad[i][j]=bad[j][i]=conflicts(pool[i],pool[j]);
 for(auto&ws:parents){std::vector<int> v;for(auto w:ws){auto it=std::lower_bound(pool.begin(),pool.end(),w);if(it==pool.end()||*it!=w)throw std::runtime_error("parent missing from shell");v.push_back(it-pool.begin());}pbook.push_back(v);}
 using Ids=std::vector<int>;Generator rng(554492);int epochs=atoi(argv[4]),best=0;
 for(auto&v:pbook)best=std::max(best,(int)v.size());std::vector<Ids>record;for(auto&v:pbook)if(v.size()==best)record.push_back(v);
 int inserts=0;for(int it=0;it<epochs;it++){
  Ids current=record[rng()%record.size()],donor=pbook[rng()%pbook.size()];if(it%3==0)donor=record[rng()%record.size()];
  std::vector<char>indonor(pool.size()),active(pool.size());for(auto x:donor)indonor[x]=true;for(auto x:current)active[x]=true;
  Ids differing,shared;for(auto x:current)(indonor[x]?shared:differing).push_back(x);shuffle(differing,rng);shuffle(shared,rng);
  Ids kept,opened;int release=12+rng()%38;
  std::vector<char>open(pool.size());
  if(it%4!=0){int dbudget=std::min((int)differing.size(),release*(70+int(rng()%31))/100);for(int i=0;i<dbudget;i++)open[differing[i]]=1;}
  else {
   // Plant compatible words from a single donor, then open every conflict they cause.
   shuffle(donor,rng);int count=0;
   for(auto y:donor)if(!active[y]&&count<release){for(auto x:current)if(bad[x][y]&&!open[x]){open[x]=1;count++;}}
  }
  int openedCount=0;for(auto x:current)openedCount+=open[x];shuffle(current,rng);
  for(auto x:current)if(openedCount<release&&!open[x]){open[x]=1;openedCount++;}
  for(auto x:current)(open[x]?opened:kept).push_back(x);
  Ids available;for(int i=0;i<(int)pool.size();i++){if(active[i]&&!open[i])continue;bool compatible=true;for(auto x:kept)if(bad[x][i]){compatible=false;break;}if(compatible)available.push_back(i);}
  Words aws,ows;for(auto i:available)aws.push_back(pool[i]);for(auto i:opened)ows.push_back(pool[i]);
  auto improved=refine(aws,ows,40+rng()%90,rng);
  Ids next=kept;for(auto w:improved)next.push_back(std::lower_bound(pool.begin(),pool.end(),w)-pool.begin());
  std::sort(next.begin(),next.end());
  if(next.size()>=best){if(next.size()>best){best=next.size();record.clear();Words ws=common;for(auto i:next)ws.push_back(pool[i]);verify(ws);save(ws,(std::string(argv[5])+"/patch_"+std::to_string(ws.size())+".hex").c_str());std::cout<<"gain "<<ws.size()<<" epoch "<<it<<std::endl;}
   if(std::find(record.begin(),record.end(),next)==record.end()){inserts++;Words witness=common;for(int i:next)witness.push_back(pool[i]);fs::path folder=fs::path(argv[5])/"alternatives";fs::create_directories(folder);save(witness,(folder/("patch_"+std::to_string(inserts)+".hex")).c_str());if(record.size()<110)record.push_back(next);else record[5+rng()%(record.size()-5)]=next;}
  }
  if(it%200==0)std::cout<<"epoch "<<it<<" kept "<<kept.size()<<" available "<<available.size()<<" best "<<common.size()+best<<" equal/new "<<inserts<<std::endl;
 }
 std::cout<<"finished "<<epochs<<" best "<<common.size()+best<<" equal/new "<<inserts<<std::endl;
}
