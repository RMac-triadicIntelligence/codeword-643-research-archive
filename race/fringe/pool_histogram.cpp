#define main other_main
#include "../../structure/dual_search.cpp"
#undef main
int main(){auto base=read_words("structure/alternate_642.hex");auto p=build_pool(base); Words core; for(auto x:p.words) if(!(x&p.axis))core.push_back(x);std::array<int,64> h{};for(auto x:p.words) if(x&p.axis){int cnt=0;for(auto y:core)cnt+=conflicts(x,y);h[cnt]++;}for(unsigned i=0;i<h.size();i++)if(h[i])std::cout<<i<<" "<<h[i]<<"\n"; }
