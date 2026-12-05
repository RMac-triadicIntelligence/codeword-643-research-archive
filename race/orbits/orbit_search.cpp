// Search for five-word-orbit additions after deleting up to a few complete core orbits.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <unordered_map>
#include <vector>
using W=uint32_t; using Mask=std::array<uint64_t,2>; using V=std::vector<int>;
W rot(W x){return (x&0xc0000000)|((x&0xffffff)<<6)|((x&0x3fffffff)>>24);}
int pc(W x){return __builtin_popcount(x);}
std::vector<W> orbit(W x){std::vector<W> out{x};for(W y=rot(x);y!=x;y=rot(y))out.push_back(y);return out;}
bool fits(W a,W b){W y=b;do{if(pc(a^y)<12)return false;y=rot(y);}while(y!=b);return true;}
bool self(W x){for(W y=rot(x);y!=x;y=rot(y))if(pc(x^y)<12)return false;return true;}
struct PairHash{size_t operator()(const Mask& a)const{return a[0]^(a[1]*0x9e3779b97f4a7c15ULL);}};
struct Candidate{W rep;Mask mask;int count;};
struct Search{
const std::vector<W>& words;
std::vector<std::vector<char>> ok;int goal;long nodes=0,cap;V found,path;
Search(const std::vector<W>& w,int g,long cap_):words(w),ok(w.size(),std::vector<char>(w.size())),goal(g),cap(cap_){
for(unsigned i=0;i<w.size();i++)for(unsigned j=0;j<i;j++)ok[i][j]=ok[j][i]=fits(w[i],w[j]);}
bool descend(V& pool){
if(++nodes>cap)return false;
V sort,colors;int color=0;
while(!pool.empty()){++color;V cls,later;for(int a:pool){bool valid=true;for(int b:cls)if(ok[a][b]){valid=false;break;}if(valid){cls.push_back(a);sort.push_back(a);colors.push_back(color);}else later.push_back(a);}pool.swap(later);}
for(int i=(int)sort.size()-1;i>=0;i--){
if((int)path.size()+colors[i]<goal || nodes>cap)return false;
int a=sort[i];path.push_back(a);
if((int)path.size()>=goal){found=path;return true;}
V next;for(int j=0;j<i;j++)if(ok[a][sort[j]])next.push_back(sort[j]);
if(!next.empty()&&descend(next))return true;
path.pop_back();}
return false;}
};
struct Zone{
W shift; bool global_input; int core_size=0; std::vector<W> cores; std::vector<Candidate> universe;
std::unordered_map<Mask,std::vector<W>,PairHash> bySupport;
int& best;std::string out;long queries=0,capped=0,nodes=0;std::mt19937 prng;
Zone(W sh,const std::vector<W>& D,const std::vector<W>& dual,int &best_,std::string o,int seed,bool global,const std::vector<W>* custom=nullptr):shift(sh),global_input(global),best(best_),out(o),prng(seed){
for(W d:D){W w=d^sh;if(pc(w)!=15)continue;auto a=orbit(w);if(*std::min_element(a.begin(),a.end())==w)cores.push_back(w);}
if(custom)cores=*custom;std::sort(cores.begin(),cores.end());for(auto w:cores)core_size+=orbit(w).size();
for(W w:dual)if((global || (pc(w&sh)&1)) && self(w)){
Mask blocked{};int count=0;
for(int i=0;i<(int)cores.size();i++)if(!fits(w,cores[i])){blocked[i/64]|=1ULL<<(i%64);count++;}
if(count<=10){bySupport[blocked].push_back(w);universe.push_back({w,blocked,count});}
}}
void test(const V& removed,long ncap){
queries++;int retained=core_size;Mask loss{};
for(int x:removed){loss[x/64]|=1ULL<<(x%64);retained-=orbit(cores[x]).size();}
int goal=(best-retained)/5+1;
std::vector<W> words;
if(removed.size()<9){
for(uint64_t i=loss[0];;i=(i-1)&loss[0]){for(uint64_t j=loss[1];;j=(j-1)&loss[1]){auto it=bySupport.find({i,j});if(it!=bySupport.end())words.insert(words.end(),it->second.begin(),it->second.end());if(!j)break;}if(!i)break;}
}else{for(auto c:universe)if(!(c.mask[0]&~loss[0])&&!(c.mask[1]&~loss[1]))words.push_back(c.rep);}
if((int)words.size()<goal)return;
std::shuffle(words.begin(),words.end(),prng);Search s(words,goal,ncap);
V order(words.size());for(int i=0;i<(int)order.size();i++)order[i]=i;
V degrees;for(const auto& row:s.ok)degrees.push_back(std::count(row.begin(),row.end(),1));auto higher=[&](int a,int b){return degrees[a]>degrees[b];};if(global_input)std::stable_sort(order.begin(),order.end(),higher);else std::sort(order.begin(),order.end(),higher);
if(s.descend(order)){
std::vector<W> book;for(int i=0;i<(int)cores.size();i++)if(!(loss[i/64]&(1ULL<<(i%64)))){auto v=orbit(cores[i]);book.insert(book.end(),v.begin(),v.end());}
for(int i:s.found){auto v=orbit(words[i]);book.insert(book.end(),v.begin(),v.end());}
std::sort(book.begin(),book.end());
for(int i=0;i<(int)book.size();i++){if(pc(book[i])!=15)abort();for(int j=0;j<i;j++)if(pc(book[i]^book[j])<12)abort();}
best=book.size();std::string filename=out+"/orbit_"+std::to_string(best)+".hex";std::ofstream f(filename);for(W w:book)f<<std::uppercase<<std::setfill('0')<<std::setw(8)<<std::hex<<w<<'\n';
std::cout<<"success "<<best<<" shift "<<std::hex<<shift<<std::dec<<" query "<<queries<<" removed_orbits "<<removed.size()<<" output "<<filename<<std::endl;
}nodes+=s.nodes;capped+=s.nodes>ncap;
}
};
int main(int argc,char**argv){
if(argc<7 || argc>9){std::cerr<<"usage: orbit_search shift_index max_removed random_trials_per_level nodecap initial_incumbent outdir [eligible_orbit_representatives.hex [custom_core.hex]]\n";return 1;}
int index=atoi(argv[1]), maxk=atoi(argv[2]), trials=atoi(argv[3]),ncap=atoi(argv[4]),best=atoi(argv[5]);
std::vector<W>D={0},generators;
for(W seed:{0x0088e96eU,0x400c31b7U})for(W g:orbit(seed)){generators.push_back(g);size_t n=D.size();for(size_t j=0;j<n;j++)D.push_back(D[j]^g);}
std::array<W,32> rows{};for(W g:generators){for(int k=31;k>=0;k--)if(g>>k&1){if(rows[k])g^=rows[k];else{rows[k]=g;break;}}}
for(int k=0;k<32;k++)if(rows[k])for(int j=k+1;j<32;j++)if(rows[j]>>k&1)rows[j]^=rows[k];
std::vector<W>b;for(int k=0;k<32;k++)if(!rows[k]){W x=1U<<k;for(int j=0;j<32;j++)if(rows[j]>>k&1)x|=1U<<j;b.push_back(x);}
std::vector<W>dual;W x=0;
for(unsigned j=1;j<(1u<<b.size());j++){x^=b[__builtin_ctz(j)];if(!(x>>31)||pc(x)!=15)continue;auto v=orbit(x);if(*std::min_element(v.begin(),v.end())==x)dual.push_back(x);}
std::vector<W> shifts;for(int t=0;t<2;t++)for(int v=0;v<64;v++){W sh=(W(t)<<30)|W(v)*0x01041041;int n=0;for(W d:D)n+=pc(d^sh)==15;if(n==572)shifts.push_back(sh);}
W sh; if(argv[1][0]=='@'){sh=std::strtoul(argv[1]+1,nullptr,16);index=sh%999;}else{if(index<0||index>=(int)shifts.size())return 2;sh=shifts[index];}
if(argc>=8){std::ifstream f(argv[7]);if(!f)return 3;dual.clear();for(W a; f>>std::hex>>a;)dual.push_back(a);}
std::vector<W> custom;
if(argc==9){std::ifstream f(argv[8]);for(W a;f>>std::hex>>a;){auto v=orbit(a);if(*std::min_element(v.begin(),v.end())==a)custom.push_back(a);}if(custom.empty())return 4;}
Zone z(sh,D,dual,best,argv[6],7841+index,argc>=8,argc==9?&custom:nullptr);
std::cout<<"shift "<<std::hex<<sh<<std::dec<<" core orbits "<<z.cores.size()<<" admissible near representatives "<<z.universe.size()<<"\n"<<std::flush;
V temp;z.test(temp,ncap);std::cout<<"level 0 queries "<<z.queries<<" nodes "<<z.nodes<<" cap_events "<<z.capped<<" best "<<best<<std::endl;
for(int k=1;k<=maxk;k++){
if(k==1){for(int i=0;i<(int)z.cores.size();i++)z.test({i},ncap);}
else if(k==2){for(int i=0;i<(int)z.cores.size();i++)for(int j=0;j<i;j++)z.test({i,j},ncap);}
else{
std::vector<const Candidate*> targets;for(auto&c:z.universe)if(c.count>0&&c.count<=k)targets.push_back(&c);
if(targets.empty())continue;for(int j=0;j<trials;j++){Mask loss{};V r;while((int)r.size()<k){auto c=targets[z.prng()%targets.size()];auto m=loss;m[0]|=c->mask[0];m[1]|=c->mask[1];int n=__builtin_popcountll(m[0])+__builtin_popcountll(m[1]);if(n>k||m==loss){int i=z.prng()%z.cores.size();if(!(loss[i/64]&(1ull<<(i%64)))){r.push_back(i);loss[i/64]|=1ull<<(i%64);}continue;}
for(int i=0;i<(int)z.cores.size();i++)if((m[i/64]^loss[i/64])&(1ull<<(i%64)))r.push_back(i);loss=m;}
z.test(r,ncap);}
}
std::cout<<"level "<<k<<" queries "<<z.queries<<" nodes "<<z.nodes<<" cap_events "<<z.capped<<" best "<<best<<std::endl;
}
}
