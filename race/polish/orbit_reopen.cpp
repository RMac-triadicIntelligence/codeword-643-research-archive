// Uses the supplied baseline's verified Hamming and subproblem routines.
// Anchor a perturbation on a five-cycle, then allow every individual word to move.
#define main baseline_main
#include "dual_baseline.cpp"
#undef main
#include <numeric>
#include <memory>
#include <sstream>
#include <unordered_map>
Word rotate5(Word x){return (x&0xc0000000u)|((x&0xffffffu)<<6)|((x&0x3fffffffu)>>24);}
struct Outer {Word word;std::vector<int> core_conflicts;};
void fullsave(const Words& code,const std::string& path){save(code,path.c_str());}
int main(int argc,char**argv){
 if(argc!=6){std::cerr<<"orbit_reopen seed.hex output_prefix rng epochs rounds\n";return 2;}
 const Words seed=read_words(argv[1]);verify(seed);auto p=build_pool(seed);
 const unsigned random_seed=std::stoul(argv[3]);const int epochs=std::stoi(argv[4]),rounds=std::stoi(argv[5]);
 std::string out=argv[2];Generator rng(random_seed);
 Words core;for(Word x:p.words)if(!(x&p.axis))core.push_back(x);
 std::vector<Outer> ext;std::unordered_map<Word,int> ids;
 for(Word x:p.words)if(x&p.axis){Outer e{x,{}};for(int i=0;i<(int)core.size();i++)if(conflicts(x,core[i]))e.core_conflicts.push_back(i);
   ids[x]=ext.size();ext.push_back(std::move(e));}
 std::vector<std::vector<int>> eligible(18);
 for(int i=0;i<(int)ext.size();++i)if(ext[i].core_conflicts.size()<eligible.size())
   eligible[ext[i].core_conflicts.size()].push_back(i);
 Words best=seed;std::vector<Words> archive{seed};fullsave(seed,out+".hex");
 for(int t=0;t<epochs;t++){
   Words current= t%9 ? archive[rng()%archive.size()] : best;
   std::unordered_set<Word> taken(current.begin(),current.end());Words other;
   for(Word x:current)if(x&p.axis)other.push_back(x);
   std::vector<char> opened(core.size(),0);
   for(int i=0;i<(int)core.size();i++)opened[i]=!taken.count(core[i]);
   int want=6+rng()%36;
   if(t%13==0)want+=36;
   // Select a few high-quality outside proposals; sample from small true blocker bins.
   for(int draw=0;draw<400 && std::count(opened.begin(),opened.end(),true)<want;draw++){
     int k=1+rng()%7;if(eligible[k].empty())continue;
     int id=eligible[k][rng()%eligible[k].size()];
     int n=0;for(Word old:other)if(conflicts(old,ext[id].word))++n;
     if(n>2+int(t%3))continue;
     Word pivot=ext[id].word;
     for(int rot=0;rot<5;rot++,pivot=rotate5(pivot)){
       auto at=ids.find(pivot);
       if(at==ids.end())continue;
       if(rot && (t%5==0||rng()%5==0))continue;
       for(int i:ext[at->second].core_conflicts)opened[i]=1;
     }
   }
   Words fixed,available,start;
   for(int i=0;i<(int)core.size();++i){
     if(opened[i]){available.push_back(core[i]); if(taken.count(core[i]))start.push_back(core[i]);}
     else fixed.push_back(core[i]);
   }
   for(const auto&e:ext){
     bool legal=true;for(int i:e.core_conflicts)if(!opened[i]){legal=false;break;}
     if(legal)available.push_back(e.word);
   }
   if(t%7==2||t%7==3){ // temporarily discard complete outside rotations or uniformly sampled words
     std::unordered_set<Word> omitted;Word pivot=other[rng()%other.size()];for(int i=0;i<5;i++,pivot=rotate5(pivot))omitted.insert(pivot);
     for(Word x:other)if(!omitted.count(x))start.push_back(x);
   } else start.insert(start.end(),other.begin(),other.end());
   auto extension=refine(available,start,rounds,rng);
   fixed.insert(fixed.end(),extension.begin(),extension.end());std::sort(fixed.begin(),fixed.end());
   if(fixed.size()>best.size()){
     best=fixed; std::cout<<"improved="<<best.size()<<" epoch="<<t<<std::endl;
     fullsave(best,out+".hex");fullsave(best,out+"_"+std::to_string(best.size())+".hex");
   }
   // Keep diverse states up to two below peak, with the seed always available.
   if(fixed.size()+2>=best.size() && std::find(archive.begin(),archive.end(),fixed)==archive.end()){
     if(archive.size()<18)archive.push_back(fixed);else archive[1+rng()%(archive.size()-1)]=fixed;
   }
   if(t%20==19)std::cout<<"epochs="<<t+1<<" best="<<best.size()<<" population="<<archive.size()<<std::endl;
 }
 std::cout<<"final="<<best.size()<<" seed="<<random_seed<<std::endl;
}
