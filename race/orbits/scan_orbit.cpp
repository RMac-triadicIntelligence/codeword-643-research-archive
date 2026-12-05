// Enumerate canonical five-element orbits and count distinct conflicting parent orbits.
#define main original_orbit_main
#include "orbit_search.cpp"
#undef main
#include <omp.h>
int main(int argc,char**argv){
 if(argc!=5){std::cerr<<"usage: scan_orbit core.hex max_blocker_orbits new_reps.hex threads\n";return 2;}
 std::ifstream f(argv[1]);std::vector<std::vector<W>> core;for(W w;f>>std::hex>>w;){auto o=orbit(w);if(w==*std::min_element(o.begin(),o.end()))core.push_back(o);}
 unsigned limit=atoi(argv[2]);int threads=atoi(argv[4]);std::ofstream out(argv[3]);if(core.empty()||!out)return 2;
 std::vector<W> halves[17];for(W i=0;i<65536;i++)halves[pc(i)].push_back(i);
 uint64_t visited=0,canonical=0,eligible=0;std::vector<uint64_t> allcounts(limit+1);
 for(int hwt=0;hwt<=15;hwt++){
  const auto& H=halves[hwt];const auto& L=halves[15-hwt];
  std::vector<std::vector<std::pair<W,unsigned>>> byH(H.size());
  #pragma omp parallel for schedule(dynamic,4) num_threads(threads) reduction(+:canonical,eligible)
  for(size_t i=0;i<H.size();i++)for(W low:L){
   W x=(H[i]<<16)|low;W r=rot(x);if(r<=x)continue;bool admissible=pc(x^r)>=12;
   for(int j=1;j<4;j++){r=rot(r);if(r<x){admissible=false;break;}admissible &=pc(x^r)>=12;}
   if(!admissible)continue;canonical++;
   unsigned n=0;bool member=false;
   for(auto& old:core){
    bool hit=false;
    for(W y:old)if(pc(y^x)<12){hit=true;member|=x==y;break;}
    if(hit&&++n>limit)break;
   }
   if(n<=limit&&!member){byH[i].push_back({x,n});eligible++;}
  }
  visited+=uint64_t(H.size())*L.size();
  for(auto& v:byH)for(auto [x,n]:v){out<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<x<<'\n';allcounts[n]++;}
 }
 std::cout<<"visited "<<visited<<" self_admissible_regular_orbits "<<canonical<<" eligible_external "<<eligible<<"\n";
 for(unsigned i=0;i<allcounts.size();i++)std::cout<<"blocker_orbits "<<i<<" candidates "<<allcounts[i]<<'\n';
}
