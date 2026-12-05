// Outside the BCH dual: inspect the least representative of each order-five
// orbit on the entire constant-weight shell. Retain self-compatible orbits
// whose representative has <=K individual conflicts with the fixed core.
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>
#include <algorithm>
#include <immintrin.h>
using W=uint32_t;
int main(int argc,char**argv){
 if(argc!=5 && argc!=6)return 1;
 const bool grouped=(argc==6 && std::string(argv[5])=="units");
 std::ifstream seedfile(argv[1]),mapfile(argv[2]);W a;std::vector<W> seed;
 while(seedfile>>std::hex>>a)seed.push_back(a);int m[32];for(int& i:m)mapfile>>i;
 const int cap=std::stoi(argv[3]);std::array<std::array<W,256>,4> lut{};
 for(int k=0;k<4;k++)for(W b=0;b<256;b++) for(int j=0;j<8;j++)if((b>>j)&1)lut[k][b]|=1u<<m[k*8+j];
 auto rot=[&](W x){return lut[0][x&255]|lut[1][(x>>8)&255]|lut[2][(x>>16)&255]|lut[3][x>>24];};
 std::vector<std::array<W,16>> pack;
 if(grouped){
    std::vector<std::array<W,5>> units;
    for(W u:seed){std::array<W,5> orb{u,rot(u),0,0,0}; if(orb[0]==orb[1])continue;
      for(int j=2;j<5;j++)orb[j]=rot(orb[j-1]);
      if(*std::min_element(orb.begin(),orb.end())==u)units.push_back(orb);
    }
    std::array<W,16> v{};
    for(int i=0;i<int(units.size());i++){
      std::copy(units[i].begin(),units[i].end(),v.begin()+5*(i%3));
      if((i%3)==2 || (i+1)==int(units.size())){pack.push_back(v);v={};}
    }
 }
 std::array<std::vector<W>,17> low;for(W x=0;x<(1u<<16);++x)low[std::popcount(x)].push_back(x);
 std::ofstream out(argv[4]);uint64_t reps=0,valid=0,keep=0;
 for(W hi=0;hi<65536;hi++){
 int w=15-std::popcount(hi);if(w<0)continue;
 for(W lo:low[w]){
 const W x=(hi<<16)|lo;W y=rot(x);bool good=true;
 if(y<x)continue;
 for(;y!=x;y=rot(y)){if(y<x || std::popcount(y^x)<12){good=false;break;}}
 if(!good)continue;
 reps++;
 int n=0;size_t j=0;
 if(grouped){
  for(auto& t:pack){
   unsigned mask=0;
   #if defined(__AVX512VPOPCNTDQ__)
   auto dist=_mm512_popcnt_epi32(_mm512_xor_si512(_mm512_loadu_si512(t.data()),_mm512_set1_epi32(x)));
   mask=_mm512_cmple_epi32_mask(dist,_mm512_set1_epi32(11));
   #else
   for(int k=0;k<15;k++) if(std::popcount(x^t[k])<12) mask|=1u<<k;
   #endif
   n+=!!(mask&31)+!!(mask&992)+!!(mask&31744);
   if(n>cap)break;
  }
  j=seed.size();
 }
 #if defined(__AVX512VPOPCNTDQ__)
 auto vec=_mm512_set1_epi32(x), eleven=_mm512_set1_epi32(11);
 for(;j+16<=seed.size();j+=16){
  auto v=_mm512_loadu_si512(seed.data()+j);
  n+=std::popcount(static_cast<unsigned>(_mm512_cmple_epi32_mask(_mm512_popcnt_epi32(_mm512_xor_si512(v,vec)),eleven)));
  if(n>cap)break;
 }
 #endif
 for(;n<=cap && j<seed.size();++j)n+=std::popcount(x^seed[j])<12;
 if(n<=cap){out<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<x<<'\n';keep++;}
 }}
 std::cout<<"self-compatible canonical orbits examined "<<reps<<" retained "<<keep<<" cap "<<cap<<" blocker_unit "<<(grouped ? "size-five orbits, singleton core words omitted":"individual words")<<'\n';
}
