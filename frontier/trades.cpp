// Plateau search over independently verifiable swaps. Each step catalogs
// replacement candidates by which current words block them. It tries trades
// involving all the blockers of any one low-conflict candidate, and also
// small unions of blocker sets. A neutral trade can expose a later gain.
#include <algorithm>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using W=uint32_t;
using Words=std::vector<W>;
using Key=uint64_t;
static bool conflict(W x,W y){return std::popcount(x^y)<12;}
static Words hexfile(const char* file){
    Words a;std::ifstream in(file);std::string line;
    while(std::getline(in,line)){
        std::istringstream row(line);W x;
        if(row>>std::hex>>x && std::popcount(x)==15)a.push_back(x);
    }
    return a;
}
static void save(Words code,const char* file){
    std::sort(code.begin(),code.end());std::ofstream out(file);
    if(!out)throw std::runtime_error("write failed");
    for(W w:code)out<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<w<<'\n';
}
static int parts(Key key,int* out){
    int n=0;while(key){out[n++]=(key&1023)-1;key>>=10;}return n;
}
static Key combine(Key a,Key b,int limit){
    int left[6],right[6],joined[12];
    int na=parts(a,left),nb=parts(b,right);
    std::sort(left,left+na);std::sort(right,right+nb);
    int n=std::set_union(left,left+na,right,right+nb,joined)-joined;
    if(n>limit)return 0;
    Key out=0;for(int i=0;i<n;i++)out=(out<<10)|(joined[i]+1);
    return out;
}
using Map=std::unordered_map<Key,Words>;
struct Move{Key removed;Words inserted;};
static bool independent(const Words& options,int start,int target,Words& out){
    if(int(out.size())==target)return true;
    for(int i=start; i+target-int(out.size())<=int(options.size()); ++i){
        W x=options[i];bool good=true;
        for(W y:out)if(conflict(x,y)){good=false;break;}
        if(!good)continue;
        out.push_back(x);if(independent(options,i+1,target,out))return true;
        out.pop_back();
    }
    return false;
}
static void keys_for_unions(const std::vector<Key>& small,std::vector<Key>& targets,
                            int limit,std::mt19937& rng){
    // Cheap neutral transitions near a locally maximal code often combine
    // two near misses. Larger unions are sampled deterministically by seed.
    auto n=small.size(); if(!n)return;
    for(size_t i=0;i<n;i++){
        size_t visits=std::min(n,size_t(14));
        for(size_t j=0;j<visits;j++){
            auto z=combine(small[i],small[rng()%n],limit);
            if(z)targets.push_back(z);
        }
    }
}
static Move catalog(const Words& code,const Words& pool,int limit,
                    std::mt19937& rng,const std::unordered_map<W,int>& tabu,int step){
    auto sorted=code;std::sort(sorted.begin(),sorted.end());Map blocks;
    std::vector<Key> smaller,targets;
    for(W x:pool){
        int count=0;Key key=0;
        for(size_t i=0;i<code.size();i++)if(conflict(x,code[i])){
            key=(key<<10)|(i+1);if(++count>limit)break;
        }
        if(count>limit || std::binary_search(sorted.begin(),sorted.end(),x))continue;
        if(!count)return {0,{x}};
        auto [it,inserted]=blocks.try_emplace(key);
        it->second.push_back(x);
        if(inserted){targets.push_back(key);if(count<=2)smaller.push_back(key);}
    }
    keys_for_unions(smaller,targets,limit,rng);
    std::sort(targets.begin(),targets.end());
    targets.erase(std::unique(targets.begin(),targets.end()),targets.end());
    std::shuffle(targets.begin(),targets.end(),rng);
    std::vector<Move> neutral;
    for(auto key:targets){
        int removed[6],n=parts(key,removed);
        std::reverse(removed,removed+n);Words options;
        for(int mask=1;mask<(1<<n);mask++){
            Key sub=0;
            for(int j=0;j<n;j++)if(mask>>j&1)sub=(sub<<10)|(removed[j]+1);
            auto it=blocks.find(sub);
            if(it!=blocks.end())options.insert(options.end(),it->second.begin(),it->second.end());
        }
        if(int(options.size())<n)continue;
        std::shuffle(options.begin(),options.end(),rng);Words add;
        if(independent(options,0,n+1,add))return{key,std::move(add)};
        // Tabu prevents immediately undoing the same recent swaps.
        std::erase_if(options,[&](W x){auto it=tabu.find(x);return it!=tabu.end() && step-it->second<4;});
        if(independent(options,0,n,add))neutral.push_back({key,std::move(add)});
    }
    if(neutral.empty())return{0,{}};
    return neutral[rng()%neutral.size()];
}
int main(int argc,char**argv){
    if(argc!=8){std::cerr<<"usage: trades SEED POOL_FILE BEST_OUT RNG RESTARTS MOVES MAX_REMOVED\n";return 2;}
    Words start=hexfile(argv[1]),pool=hexfile(argv[2]),best=start;
    if(start.empty()||pool.empty())return 2;
    for(size_t i=0;i<start.size();++i)for(size_t j=0;j<i;++j)if(conflict(start[i],start[j]))return 2;
    if(start.size()>1000)return 2;
    pool.insert(pool.end(),start.begin(),start.end());std::sort(pool.begin(),pool.end());
    pool.erase(std::unique(pool.begin(),pool.end()),pool.end());
    int reps=std::stoi(argv[5]),moves=std::stoi(argv[6]),limit=std::stoi(argv[7]);
    if(limit<1||limit>5)return 2;
    std::mt19937 rng(std::stoul(argv[4]));
    std::cout<<"start="<<start.size()<<" pool="<<pool.size()<<std::endl;
    save(best,argv[3]);int completed=0;
    for(int r=0;r<reps;r++){
        auto code=best;std::unordered_map<W,int>tabu;
        for(int step=0;step<moves;step++){
            auto m=catalog(code,pool,limit,rng,tabu,step);
            if(m.inserted.empty())break;
            int ids[6],n=parts(m.removed,ids);
            std::sort(ids,ids+n,std::greater<>());
            for(int j=0;j<n;j++){tabu[code[ids[j]]]=step;code.erase(code.begin()+ids[j]);}
            code.insert(code.end(),m.inserted.begin(),m.inserted.end());++completed;
            if(code.size()>best.size()){
                best=code;save(best,argv[3]);std::cout<<"best="<<best.size()<<" restart="<<r<<" step="<<step<<" cumulative="<<completed<<std::endl;
            }
        }
    }
    std::cout<<"final="<<best.size()<<" completed="<<completed<<std::endl;
}
