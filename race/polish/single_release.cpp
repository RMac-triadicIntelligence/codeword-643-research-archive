// Exact independent-set decision with simplicial deletion, domination and degree-two folding.
// The fold replaces two nonadjacent neighbors and their degree-2 center with one union vertex.
// Every optimum of the folded graph lifts after adding one vertex back to its cardinality.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <array>
#include <cstdint>
using namespace std;
using Word=uint32_t;
constexpr int L=7,N=L*64;
struct Bits {
    array<uint64_t,L> b{};
    void set(int i){b[i/64]|=1ULL<<(i%64);}
    void rem(int i){b[i/64]&=~(1ULL<<(i%64));}
    bool has(int i)const{return b[i/64]>>(i%64)&1;}
    int pop()const{int n=0;for(auto w:b)n+=__builtin_popcountll(w);return n;}
    int first()const{for(int k=0;k<L;k++)if(b[k])return 64*k+__builtin_ctzll(b[k]);return -1;}
    Bits operator&(const Bits&o)const{Bits x;for(int i=0;i<L;i++)x.b[i]=b[i]&o.b[i];return x;}
    Bits operator|(const Bits&o)const{Bits x;for(int i=0;i<L;i++)x.b[i]=b[i]|o.b[i];return x;}
    Bits operator-(const Bits&o)const{Bits x;for(int i=0;i<L;i++)x.b[i]=b[i]&~o.b[i];return x;}
    bool sub(const Bits&o)const{for(int i=0;i<L;i++)if(b[i]&~o.b[i])return false;return true;}
};
using Adjacency=array<Bits,N>;long long nodes=0;
template<class F>void each(const Bits& s,F f){for(int k=0;k<L;k++)for(uint64_t v=s.b[k];v;v&=v-1)f(k*64+__builtin_ctzll(v));}
bool decide(Adjacency a,Bits live,int target) {
    ++nodes;
    while(true){
        if(target<=0)return true;
        if(live.pop()<target)return false;
        array<int,N>d{};int minD=1000,maxD=-1,mv=-1,bv=-1;
        each(live,[&](int i){a[i]=a[i]&live;d[i]=a[i].pop();if(d[i]<minD){minD=d[i];mv=i;}if(d[i]>maxD){maxD=d[i];bv=i;}});
        if(minD<=1){--target; live=live-a[mv];live.rem(mv);continue;}
        int dom=-1;
        each(live,[&](int i){if(dom>=0)return;Bits closed=a[i];closed.set(i);each(a[i],[&](int j){if(d[j]<=d[i]&&a[j].sub(closed))dom=i;});});
        if(dom>=0){live.rem(dom);continue;}
        if(minD==2){Bits pair=a[mv];int u=pair.first();pair.rem(u);int v=pair.first();
            // Adjacent neighbors would have been removed by domination above.
            Bits merged=a[u]|a[v];merged.rem(mv);merged.rem(u);merged.rem(v);
            a[mv]=merged;each(merged,[&](int j){a[j].set(mv);});live.rem(u);live.rem(v);--target;continue;}
        // Any disjoint partition of live into cliques bounds the independent-set cardinality.
        Bits rem=live;int cover=0;
        while(rem.first()>=0&&cover<target){
            Bits opts=rem; ++cover;
            while(opts.first()>=0){int v=-1,low=1000;
                each(opts,[&](int i){int x=(a[i]&rem).pop();if(x<low){low=x;v=i;}});
                rem.rem(v);opts=opts&a[v];
            }
        }
        if(cover<target)return false;
        Bits outside=live;outside.rem(bv);
        if(decide(a,outside-a[bv],target-1))return true;
        live=outside;
    }
}
int main(int argc,char**argv){
    if(argc<3 || argc>5)return 2;
    vector<Word> base;ifstream f(argv[1]);Word w;while(f>>hex>>w)base.push_back(w);
    ifstream file(argv[2]);string line;
    while(getline(file,line)){
        vector<Word> cand=base;
        size_t width=line.find(' '); if(width==string::npos)width=line.size(); string key=line.substr(0,width);
        for(size_t pos=width+1;pos+8<=line.size();pos+=9)cand.push_back(stoul(line.substr(pos,8),nullptr,16));
        if(argc==5 && string(argv[4])=="optional"){
            for(size_t pos=0;pos+8<=key.size();pos+=9)cand.push_back(stoul(key.substr(pos,8),nullptr,16));
        }
        Adjacency a{};Bits live;
        if(cand.size()>N)abort();
        for(int i=0;i<(int)cand.size();i++){
            live.set(i);for(int j=0;j<i;j++)if(__builtin_popcount(cand[i]^cand[j])<12){a[i].set(j);a[j].set(i);}
        }
        nodes=0;
        int releases=1+count(key.begin(),key.end(),','); int target=59+releases; bool yes=decide(a,live,target);
        cout<<key<<" "<<cand.size()<<" "<<nodes<<" "<<(yes?"yes":"no")<<endl;
        if(yes && argc>=4){
            ofstream out(string(argv[3])+"_"+key+".hex");
            while(target>0){
                int i=live.first(); if(i<0)abort();live.rem(i);
                if(!decide(a,live,target)){out<<hex<<cand[i]<<'\n';--target;live=live-a[i];}
            }
        }
    }
    return 0;
}
