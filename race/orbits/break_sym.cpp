// Open full core orbits, then repair with unrestricted individual words.
#define main original_dual_solver_main
#include "../../structure/dual_search.cpp"
#undef main
#include <sstream>
#include <map>
Word spin(Word x){return (x&0xc0000000)|((x&0xffffff)<<6)|((x&0x3fffffff)>>24);}
Word leader(Word x){Word best=x;for(Word y=spin(x);y!=x;y=spin(y))best=std::min(y,best);return best;}
int main(int argc,char**argv){
 if(argc!=8){std::cerr<<"usage: break_sym core.hex fullscan.tsv initial.hex outdir epochs rounds seed\n";return 2;}
 Words core=read_words(argv[1]),best=read_words(argv[3]);verify(core);verify(best);
 std::map<Word,int> ids;for(Word w:core)ids.emplace(leader(w),0);int next=0;for(auto&p:ids)p.second=next++;
 std::vector<Words> orbitCore(next);for(Word w:core)orbitCore[ids.at(leader(w))].push_back(w);
 std::map<std::vector<int>,Words> buckets;std::unordered_set<Word> originalCore(core.begin(),core.end());
 std::ifstream input(argv[2]);std::string line;std::getline(input,line);
 while(std::getline(input,line)){
 std::istringstream row(line);Word x;row>>std::hex>>x;if(originalCore.count(x))continue;
 std::vector<int> support;for(Word b;row>>b;)support.push_back(ids.at(leader(b)));
 std::sort(support.begin(),support.end());support.erase(std::unique(support.begin(),support.end()),support.end());
 if(support.size()<=4)buckets[support].push_back(x);
 }
 std::vector<std::vector<int>> supportPatterns;for(const auto& [support,ws]:buckets)if(!support.empty()&&ws.size()>=5)supportPatterns.push_back(support);
 const std::string dir=argv[4];int epochs=atoi(argv[5]),rounds=atoi(argv[6]);Generator gen(atoi(argv[7]));int sizeGoal=best.size()+1;
 struct State {Words book;};std::vector<State> archive{{best}};
 for(int epoch=0;epoch<epochs;epoch++){
   Words parent=archive[gen()%archive.size()].book;std::unordered_set<Word> present(parent.begin(),parent.end());
   std::vector<int> removed;for(int z=0;z<next;z++)for(Word w:orbitCore[z])if(!present.count(w)){removed.push_back(z);break;}
   int want=1+gen()%4;
   if(epoch%3==0)removed.clear();
   if(removed.size()>4){shuffle(removed,gen);removed.resize(4);}
   while((int)removed.size()<want){
     auto pattern=supportPatterns[gen()%supportPatterns.size()];
     if(epoch%5==0||pattern.size()+removed.size()>4){pattern={int(gen()%next)};}
     for(int z:pattern)if(std::find(removed.begin(),removed.end(),z)==removed.end())removed.push_back(z);
   }
   std::sort(removed.begin(),removed.end());
   Words free, kept, start;
   for(int z=0;z<next;z++){
     auto& dest=std::binary_search(removed.begin(),removed.end(),z)?free:kept;
     dest.insert(dest.end(),orbitCore[z].begin(),orbitCore[z].end());
   }
   for(unsigned mask=0;mask<(1u<<removed.size());mask++){
     std::vector<int> s;for(unsigned k=0;k<removed.size();k++)if((mask>>k)&1)s.push_back(removed[k]);
     auto it=buckets.find(s);if(it!=buckets.end())free.insert(free.end(),it->second.begin(),it->second.end());
   }
   for(Word w:free)if(present.count(w))start.push_back(w);
   auto fill=refine(free,start,rounds,gen);kept.insert(kept.end(),fill.begin(),fill.end());
   if(kept.size()>=best.size() || kept.size()+1>=best.size()&&gen()%7==0){
     verify(kept);
     if(kept.size()>best.size()){
       best=kept;save(best,(dir+"/broken_"+std::to_string(best.size())+".hex").c_str());
       std::cout<<"success "<<best.size()<<" epoch "<<epoch<<"\n"<<std::flush;
     }
     if(archive.size()<24)archive.push_back({kept}); else archive[gen()%archive.size()]={kept};
   }
   if(epoch%20==0)std::cout<<"epoch "<<epoch<<" best "<<best.size()<<" latest "<<kept.size()<<" free "<<free.size()<<" original_orbits_released "<<removed.size()<<std::endl;
 }
 std::cout<<"complete epochs "<<epochs<<" rounds "<<rounds<<" best "<<best.size()<<std::endl;
}
