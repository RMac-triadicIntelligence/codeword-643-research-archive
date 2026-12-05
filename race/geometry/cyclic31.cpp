// Enumerate fixed-weight binary necklaces on 31 cyclic sites plus a fixed site.
// A positive orbit witness is explicitly expanded back to the input coordinates.
#define main dual_unused_main
#include "../../structure/dual_search.cpp"
#undef main
#include <map>
#include <unordered_map>
#include <numeric>
using std::vector;
using Set = std::vector<int>;
Word cycle(Word w){return (w&0x80000000u)|((w<<1)&0x7fffffffu)|((w>>30)&1);}
struct Unit{Word rep;Words words;uint32_t blockers;};
struct Solver{
 int perm[32]{};vector<Unit> core,candidates;int goalCap;uint64_t visited=0, valid=0;
 unsigned a[32]{};int mapseen=0;
 Word reorder(Word w,bool undo=false){Word r=0;for(int i=0;i<32;i++){int src=undo?i:perm[i],dst=undo?perm[i]:i;if(w&(1u<<src))r|=1u<<dst;}return r;}
 Unit orbit(Word x){
    Unit o{x,{},0};Word v=x;do{o.words.push_back(v);v=cycle(v);}while(v!=x);return o;
 }
 void init(const Words& s){
    perm[31]=0;int y=1;for(int i=0;i<31;i++){perm[i]=y;y<<=1;if(y>=32)y^=37;}
    std::unordered_set<Word> pool;for(auto x:s)pool.insert(reorder(x));
    while(!pool.empty()){auto e=orbit(*pool.begin());for(auto x:e.words){if(!pool.erase(x))throw std::runtime_error("core is not rotation invariant");}core.push_back(e);}
    std::sort(core.begin(),core.end(),[](const auto&a,const auto&b){return *std::min_element(a.words.begin(),a.words.end())<*std::min_element(b.words.begin(),b.words.end());});
 }
 bool conflict(Word v,const Words& qs){for(Word q:qs) if(ones(v^q)<12)return true;return false;}
 void screen(Word v){
    ++visited;
    // Nontrivial cyclic shifts paired by symmetry: shifts 1..15 suffice.
    Word x=v;for(int i=0;i<15;i++){x=cycle(x);if(ones(x^v)<12)return;}++valid;
    uint32_t blockers=0;
    for(size_t j=0;j<core.size();j++)if(conflict(v,core[j].words)){
       blockers|=1u<<j;if(ones(blockers)>goalCap)return;
    }
    auto unit=orbit(v);unit.blockers=blockers;
    if(ones(blockers)==1){auto& old=core[__builtin_ctz(blockers)].words;if(std::find(old.begin(),old.end(),v)!=old.end())return;}
    candidates.push_back(std::move(unit));
 }
 // Fredricksen-Kessler-Maiorana generation, restricted to the requested weight.
 void necklace(int t,int period,int num,int want,Word word,Word fixed){
    if(num>want || num+32-t<want)return;
    if(t==32){if(31%period==0 && num==want)screen(word|fixed);return;}
    a[t]=a[t-period];necklace(t+1,period,num+a[t],want,(word<<1)|a[t],fixed);
    if(!a[t-period]){a[t]=1;necklace(t+1,t,num+1,want,(word<<1)|1u,fixed);}
 }
};
unsigned long long nodes=0;int threshold,capPer=50000,capped=0;
bool clique(const vector<vector<uint8_t>>& ok,Set p,Set& selected,int goal,int& count){
 if((int)selected.size()==goal)return true;
 if(++count>capPer)return false;
 if((int)p.size()+(int)selected.size()<goal)return false;
 Set ord,col;int c=0;
 while(!p.empty()){
    ++c;Set rest,layer;for(int v:p){bool fits=true;for(int y:layer)if(ok[y][v]){fits=false;break;}
      if(fits){layer.push_back(v);ord.push_back(v);col.push_back(c);}else rest.push_back(v);}p.swap(rest);
 }
 for(int i=(int)ord.size()-1;i>=0;i--){
   if(count>capPer || int(selected.size())+col[i]<goal)break;
   int v=ord[i];selected.push_back(v);Set next;
   for(int j=0;j<i;j++)if(ok[ord[j]][v])next.push_back(ord[j]);
   if(clique(ok,std::move(next),selected,goal,count))return true;
   selected.pop_back();
 }return false;
}
int main(int argc,char**argv){
 if(argc!=5){std::cerr<<"usage: cyclic31 core.hex result.hex max_removed goal_in_orbits\n";return 2;}
 Solver s;s.goalCap=std::stoi(argv[3]);s.init(read_words(argv[1]));threshold=std::stoi(argv[4]);
 const int ncore=s.core.size();if(ncore<1 || ncore>29)throw std::runtime_error("expected 1 to 29 core orbits");
 for(auto [ww,fixed]:{std::pair<int,Word>{15,0},std::pair<int,Word>{14,0x80000000u}})s.necklace(1,1,0,ww,0,fixed);
 vector<int> hist(ncore+1,0);for(auto&u:s.candidates)++hist[ones(u.blockers)];
 std::cout<<"necklaces="<<s.visited<<" internally_valid="<<s.valid<<" retained="<<s.candidates.size()<<" blocker_hist";for(auto h:hist)std::cout<<" "<<h;std::cout<<std::endl;
 std::unordered_map<uint32_t,Set> by_blockers;
 for(int j=0;j<(int)s.candidates.size();j++)by_blockers[s.candidates[j].blockers].push_back(j);
 int sets=0;
 for(uint32_t mask=0;mask<(1u<<s.core.size());mask++){
   int k=ones(mask);if(k>s.goalCap)continue;
   Set vars;for(uint32_t sub=mask;;sub=(sub-1)&mask){
      auto it=by_blockers.find(sub);if(it!=by_blockers.end())vars.insert(vars.end(),it->second.begin(),it->second.end());
      if(sub==0)break;
   }
   std::sort(vars.begin(),vars.end());
   int target=threshold-(ncore-k);++sets;if((int)vars.size()<target)continue;
   vector<vector<uint8_t>> ok(vars.size(),vector<uint8_t>(vars.size()));Set inds(vars.size());std::iota(inds.begin(),inds.end(),0);
   for(int i=0;i<(int)vars.size();i++)for(int j=0;j<i;j++)ok[i][j]=ok[j][i]=!s.conflict(s.candidates[vars[i]].rep,s.candidates[vars[j]].words);
   Set selected;int n=0;
   if(clique(ok,inds,selected,target,n)){
      Words out;for(int i=0;i<(int)s.core.size();i++)if(!(mask&(1u<<i)))for(auto v:s.core[i].words)out.push_back(s.reorder(v,true));
      for(auto z:selected)for(auto v:s.candidates[vars[z]].words)out.push_back(s.reorder(v,true));
      verify(out);save(out,argv[2]);std::cout<<"verified "<<out.size()<<" mask "<<mask<<std::endl;++threshold;
   }
   nodes+=n;capped+=n>capPer;
 }
 std::cout<<"finished drop_sets="<<sets<<" branch_nodes="<<nodes<<" capped="<<capped<<std::endl;
}
