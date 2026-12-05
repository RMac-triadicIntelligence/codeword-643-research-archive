#include "matching.hpp"
int main(int argc,char**argv){
 if(argc!=7)return 2;
 Words base=read_words(argv[1]);verify(base);Generator rng(std::stoul(argv[2]));int sweeps=std::stoi(argv[3]);
 Words code;Word z;std::ifstream f(argv[4]);while(f>>std::hex>>z)code.push_back(z);
 int w=ones(code.front());int direction=w==14?1:-1;Words current=base,best=base;
 std::vector<Words> pools;for(int j=0;j<32;j++){Words donor;Word bit=Word(1)<<j;for(Word x:code)if(ones(x^bit)==w+direction)donor.push_back(x^bit);verify(donor);pools.push_back(std::move(donor));}
 std::ifstream other(argv[5]);Words othercode;while(other>>std::hex>>z)othercode.push_back(z);
 int w2=ones(othercode[0]);for(int j=0;j<32;j++){Words donor;Word bit=Word(1)<<j;for(Word x:othercode)if(ones(x^bit)==15)donor.push_back(x^bit);verify(donor);pools.push_back(std::move(donor));}
 // Full sets translated by a fixed bit also allow disjoint labels from both geometries.
 int changes=0,tests=0;std::vector<int> order(pools.size());std::iota(order.begin(),order.end(),0);
 for(int i=0;i<sweeps;i++){
 if(i%5==0)current=best;else if(i%3){shuffle(current,rng);current.resize(current.size()-1-rng()%8);}
 shuffle(order,rng);
 for(int k:order){auto trial=hybrid(current,pools[k],rng);tests++;std::sort(current.begin(),current.end());if(trial!=current)changes++;current=trial;
 if(current.size()>best.size()){best=current;save(best,argv[6]);std::cout<<"gain "<<best.size()<<" step "<<i<<std::endl;}}
 }
 std::cout<<"sweeps "<<sweeps<<" bipartite optimizations "<<tests<<" changes "<<changes<<" best "<<best.size()<<std::endl;
}
