#define main release_program
#include "single_release.cpp"
#undef main
#include <random>
// Verify every decision target against exhaustive enumeration on seeded small graphs.
int main(){
    std::mt19937 gen(1421098);
    for(int sample=0;sample<600;sample++){
        int n=4+gen()%13,t=5+gen()%90;
        std::vector<unsigned> edge(n);
        Adjacency a{};Bits live;
        for(int i=0;i<n;i++){
            live.set(i);
            for(int j=0;j<i;j++)if(int(gen()%100)<t){edge[i]|=1U<<j;edge[j]|=1U<<i;a[i].set(j);a[j].set(i);}
        }
        int maxI=0;std::vector<char> valid(1U<<n);valid[0]=1;
        for(unsigned s=1;s<valid.size();s++){
            int i=__builtin_ctz(s);
            valid[s]=valid[s&(s-1)] && !(edge[i]&s);
            if(valid[s])maxI=std::max(maxI,__builtin_popcount(s));
        }
        for(int k=1;k<=n;k++)if(decide(a,live,k)!=(k<=maxI))return 1;
    }
    std::cout<<"All decision thresholds matched brute force on 600 seeded graphs."<<std::endl;
}
