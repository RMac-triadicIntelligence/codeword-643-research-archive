// Search all orbits of C31 semidirect C5 on 31 positions, fixing site 31.
#define main inherited_dual_main
#include "../../structure/dual_search.cpp"
#undef main
#include <array>
#include <chrono>
#include <map>
#include <numeric>
#include <algorithm>
using std::vector;
constexpr Word low31=0x7fffffff;
Word shift(Word x){return (x&~low31)|((x<<1)&low31)|((x>>30)&1);}
Word square(Word x){
    // Doubling indices modulo 31 shuffles two half-registers together.
    auto spread=[](Word x){
        x=(x|(x<<8))&0x00ff00ffu;x=(x|(x<<4))&0x0f0f0f0fu;
        x=(x|(x<<2))&0x33333333u;return (x|(x<<1))&0x55555555u;
    };
    return (x&~low31)|spread(x&0xffffu)|(spread((x&low31)>>16)<<1);
}
Word min_rotate(Word x){Word m=x,y=x;for(int i=1;i<31;i++){y=shift(y);m=std::min(m,y);}return m;}
bool cyclic_ok(Word a, Word b){for(int j=0;j<31;j++){if(ones(a^b)<12)return false;b=shift(b);}return true;}
struct Vertex{Word rep;int weight;Words words;};
struct Universe{
    int a[32]{};vector<Vertex> v;long long seen=0,internal31=0;
    void add(Word w){
        seen++;
        Word x=w;for(int i=0;i<15;i++){x=shift(x);if(ones(w^x)<12)return;}internal31++;
        const Word f=square(w), r=min_rotate(f);
        if(r<w)return;
        int weight=1;
        if(w!=r){
            const Word ff=square(f);
            if(!cyclic_ok(w,f)||!cyclic_ok(w,ff))return;
            Word y=ff;for(int k=2;k<5;k++){if(min_rotate(y)<w)return;y=square(y);}
            weight=5;
        }
        Vertex z{w,weight,{}};Word b=w;
        for(int t=0;t<weight;t++){
            for(int k=0;k<31;k++){z.words.push_back(b);b=shift(b);}
            b=square(b);
        }
        v.push_back(std::move(z));
    }
    void neck(int t,int period,int num,int need,Word w,Word fixed){
        if(num>need||num+32-t<need)return;
        if(t==32){if(31%period==0&&num==need)add(w|fixed);return;}
        a[t]=a[t-period];neck(t+1,period,num+a[t],need,(w<<1)|a[t],fixed);
        if(!a[t-period]){a[t]=1;neck(t+1,t,num+1,need,(w<<1)|1u,fixed);}
    }
};
#ifndef GLOBAL155_NO_MAIN
int main(int argc,char**argv){
    if(argc!=3)return 2;Universe g;
    g.neck(1,1,0,15,0,0);g.neck(1,1,0,14,0,1u<<31);
    std::sort(g.v.begin(),g.v.end(),[](const auto&a,const auto&b){return a.weight<b.weight||(a.weight==b.weight&&a.rep<b.rep);});
    std::ofstream out(argv[1]);int small=0;
    for(auto&v:g.v){out<<std::hex<<v.rep<<" "<<std::dec<<v.weight<<"\n";small+=v.weight==1;}
    out.close();
    std::cout<<"necklaces "<<g.seen<<" cyclic internally valid "<<g.internal31<<" semilinear small "<<small<<" large "<<g.v.size()-small<<std::endl;
    return 0;
}

#endif
