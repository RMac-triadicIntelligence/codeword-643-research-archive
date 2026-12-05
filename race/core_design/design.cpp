// Vary two of six coordinate cycles in a rotation-invariant, dimension-ten
// generator. Validate all repaired codes, then screen all invariant cosets.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <vector>
using Word=uint32_t;
using Vec=std::vector<int>;
int wt(Word x){return __builtin_popcount(x);}
Word rot(Word x){return (x&0xc0000000u)|((x&0xffffffu)<<6)|((x>>24)&63u);}
Word expand(int p,int col){Word x=0;for(int k=0;k<5;k++)if((p>>k)&1)x|=Word(1)<<(col+6*k);return x;}
struct Shape {int a,b;std::array<unsigned char,1024> block;};
int main(int argc,char**argv){
    if(argc!=2 && argc!=3){std::cerr<<"usage: design outdir [three-or-four]\n";return 1;}
    std::array<Word,10> gens;
    gens[0]=0x0088e96e;gens[5]=0x400c31b7;
    for(int h:{0,5})for(int j=1;j<5;j++)gens[h+j]=rot(gens[h+j-1]);
    std::array<Word,1024>D{};for(int t=1;t<1024;t++)D[t]=D[t&(t-1)]^gens[__builtin_ctz(t)];
    Vec reps;for(int m=1;m<1024;m++){int s=m,b=m;for(int k=0;k<4;k++){s=((s<<1)&0x3de)|((s>>4)&0x21);b=std::min(b,s);}if(m==b)reps.push_back(m);}
    std::vector<Shape> shapes;
    for(int a=0;a<32;a++)for(int b=0;b<32;b++){
        Word group[10]={expand(a,0),0,0,0,0,expand(b,0),0,0,0,0};
        for(int h:{0,5})for(int j=1;j<5;j++)group[h+j]=rot(group[h+j-1]);
        std::array<Word,1024> vals{};Shape form{a,b,{}};
        for(int t=1;t<1024;t++){vals[t]=vals[t&(t-1)]^group[__builtin_ctz(t)];form.block[t]=wt(vals[t]);}
        bool same=false;for(const auto& s:shapes)if(s.block==form.block){same=true;break;}
        if(!same)shapes.push_back(form);
    }
    std::vector<Word> shifts;for(int t=0;t<256;t++){Word x=Word(t>>6)<<30;for(int j=0;j<6;j++)if((t>>j)&1)x|=expand(31,j);shifts.push_back(x);}
    std::cout<<"cycle block representatives "<<shapes.size()<<" message representatives "<<reps.size()<<std::endl;
    unsigned long long valid=0;int best=0;std::map<int,int> hist;std::set<std::vector<unsigned short>> classes;
    int count=argc==3?std::stoi(argv[2]):2;
    for(int variable=1;variable<64;variable++){
        if(wt(variable)!=count)continue;Vec blocks;for(int j=0;j<6;j++)if(variable&(1<<j))blocks.push_back(j);
        Word mask=0xffffffff;for(int block:blocks)mask&=~expand(31,block);std::array<int,1024> base{};
        for(int t=0;t<1024;t++)base[t]=wt(D[t]&mask);
        Vec ordered=reps;std::sort(ordered.begin(),ordered.end(),[&](int x,int y){return base[x]<base[y];});
        Vec choices;
        auto enumerate=[&](auto&& rec,int maximum)->void {
            if((int)choices.size()<count){
                for(int j=0;j<=maximum;j++){choices.push_back(j);rec(rec,j);choices.pop_back();}return;
            }
            for(int t:ordered){int total=base[t];for(int j:choices)total+=shapes[j].block[t];if(total<12)return;}
            valid++;
            // Rebuild and verify all 1023 nonzero words independently of the rotation shortcut.
            std::array<Word,10> gs=gens;
            Word xa=0,xb=0;for(int z=0;z<count;z++){xa|=expand(shapes[choices[z]].a,blocks[z]);xb|=expand(shapes[choices[z]].b,blocks[z]);}
            for(int j=0;j<5;j++){gs[j]=(gs[j]&mask)|xa;gs[5+j]=(gs[5+j]&mask)|xb;xa=rot(xa);xb=rot(xb);}
            std::array<Word,1024> E{};for(int t=1;t<1024;t++){E[t]=E[t&(t-1)]^gs[__builtin_ctz(t)];if(wt(E[t])<12){throw std::runtime_error("orbit discrepancy");}}
            std::vector<unsigned short> weights;int m=0;Word shbest=0;
            for(Word s:shifts){int n=0;for(Word x:E)n+=wt(x^s)==15;weights.push_back(n);if(n>m){m=n;shbest=s;}}
            std::sort(weights.begin(),weights.end());
            if(!classes.insert(weights).second)return;
            hist[m]++; best=std::max(best,m);
            std::ofstream out(std::string(argv[1])+"/class"+std::to_string(classes.size())+".hex");
            for(Word x:E)if(wt(x^shbest)==15)out<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<(x^shbest)<<'\n';
            std::cout<<"class "<<classes.size()<<" slice "<<m<<" block_mask "<<variable<<" shift "<<std::hex<<shbest<<std::dec<<std::endl;
        };enumerate(enumerate,shapes.size()-1);
    }
    std::cout<<"valid designs "<<valid<<" distinct invariant spectra "<<classes.size()<<" best direct code "<<best<<std::endl;
}
