// Compute covering radii and deep cosets for the 31-site rank-ten code.
// BFS Cayley quotient has 2^21 vertices, generators are 31 unit-bit syndromes.
#include <algorithm>
#include <array>
#include <iostream>
#include <cstdint>
#include <fstream>
#include <vector>
#include <stdexcept>
using W=uint32_t;
int main(int argc,char**argv){
 if(argc!=3)return 1;std::ifstream in(argv[1]);std::ofstream out(argv[2]);std::vector<W> list;W x;while(in>>std::hex>>x)list.push_back(x>>1);std::array<W,31> b{};for(W x:list){x^=list[0];for(int i=30;i>=0;i--)if(x&(1u<<i)){if(b[i])x^=b[i];else{b[i]=x;break;}}}
 std::vector<int> free;for(int i=0;i<31;i++)if(!b[i])free.push_back(i);
 if(free.size()!=21)throw std::runtime_error("bad subcode rank");
 for(int i=0;i<31;i++)if(b[i])for(int j=i+1;j<31;j++)if(b[j]&(1u<<i))b[j]^=b[i];
 std::vector<W> generators;for(int i=0;i<31;i++){W w=1u<<i;for(int j=30;j>=0;j--)if((w>>j&1)&&b[j])w^=b[j];W syndrome=0;for(int k=0;k<21;k++)if(w&(1u<<free[k]))syndrome|=1u<<k;generators.push_back(syndrome);}
 unsigned n=1<<21;std::vector<W>q(n);std::vector<int8_t>d(n,-1);d[0]=0;unsigned tail=1;
 for(unsigned h=0;h<tail;h++){W v=q[h];for(auto g:generators){W z=g^v;if(d[z]<0){d[z]=d[v]+1;q[tail++]=z;}}}
 std::array<int,32> hist{};for(unsigned v=0;v<n;v++){++hist[d[v]];if(d[v]>=11){W w=0;for(int k=0;k<21;k++)if(v&(1u<<k))w|=1u<<free[k];out<<std::hex<<(w<<1)<<' '<<std::dec<<int(d[v])<<'\n';}}
 for(size_t j=0;j<hist.size();j++)if(hist[j])std::cout<<j<<" "<<hist[j]<<"\n";
}
