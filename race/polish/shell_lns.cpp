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
   shuffle(other,rng);
   // Freeze a random part of the peripheral shell FIRST. Collect promising
   // candidates in the complementary region; their blockers guide which core
   // coordinates to reopen. Each candidate below can enter individually.
   int nfix=other.size()*(29+rng()%32)/100;
   Words fixed(other.begin(),other.begin()+nfix),available,start;
   std::vector<int> assess;std::vector<double> fees(core.size(),0.0);
   for(int q=0;q<(int)ext.size();q++){
       auto &e=ext[q]; if(e.core_conflicts.size()>7)continue;
       int d=0;for(int j=0;j<nfix;j++)if(conflicts(e.word,other[j])){d=20;break;}
       if(d)continue;
       for(int j=nfix;j<(int)other.size();j++)if(conflicts(e.word,other[j]) && ++d>6)break;
       if(d>6)continue;
       assess.push_back(q);
       int k=0;for(int i:e.core_conflicts)k+=!opened[i];
       if(k && k<=5)for(int i:e.core_conflicts)fees[i]+=1.0/((k+1.0)*(d+1.0));
   }
   std::vector<int> rank(core.size());std::iota(rank.begin(),rank.end(),0);
   for(auto&v:fees)v*=0.3+(rng()%16000)/10000.0;
   std::stable_sort(rank.begin(),rank.end(),[&](int x,int y){return fees[x]>fees[y];});
   int take=5+rng()%32;for(int i=0;i<take;i++)opened[rank[i]]=1;
   shuffle(assess,rng);int extra=7+rng()%24;
   for(int j:assess){auto& e=ext[j];int c=0;for(int i:e.core_conflicts)c+=!opened[i];
      if(c>3 || !c)continue;for(int i:e.core_conflicts)opened[i]=1;
      extra-=c;if(extra<=0)break;}
   for(int i=0;i<(int)core.size();++i){
     if(opened[i]){bool fits=true;for(int j=0;j<nfix;j++)if(conflicts(other[j],core[i])){fits=false;break;}
       if(fits){available.push_back(core[i]); if(taken.count(core[i]))start.push_back(core[i]);}}
     else fixed.push_back(core[i]);
   }
   std::unordered_set<Word> fixed_ext(other.begin(),other.begin()+nfix);
   for(const auto&e:ext){
       if(fixed_ext.count(e.word))continue;bool legal=true;
       for(int i:e.core_conflicts)if(!opened[i]){legal=false;break;}
       if(legal)for(Word y:fixed_ext)if(conflicts(e.word,y)){legal=false;break;}
       if(legal)available.push_back(e.word);
   }
   start.insert(start.end(),other.begin()+nfix,other.end());
   auto extension=refine(available,start,rounds,rng);
   fixed.insert(fixed.end(),extension.begin(),extension.end());std::sort(fixed.begin(),fixed.end());
   verify(fixed);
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
