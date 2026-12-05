// Permit partial five-word groups in a neighborhood selected in whole groups.
// The incumbent and its symmetry determine the group blockers once per run.
#define main older_search_main
#include "../../structure/dual_search.cpp"
#undef main
#include <map>
#include <numeric>
#include <set>
using std::vector;
struct Mask {
    uint64_t a[3]{};
    void add(int i) { a[i/64] |= uint64_t(1)<<(i%64); }
    bool inside(const Mask& m) const {return !( (a[0]&~m.a[0])|(a[1]&~m.a[1])|(a[2]&~m.a[2]) );}
    int size() const {return __builtin_popcountll(a[0])+__builtin_popcountll(a[1])+__builtin_popcountll(a[2]);}
    void join(const Mask& b){for(int i=0;i<3;i++) a[i]|=b.a[i];}
    bool hits(const Mask& b) const {return (a[0]&b.a[0])|(a[1]&b.a[1])|(a[2]&b.a[2]);}
};
struct Group {Words words; Mask owners; bool original;};
using Row=vector<uint64_t>;
struct Decision {
    vector<Row> adj;
    vector<int> path,answer;
    int calls=0,limit=0,goal=0;
    bool run(Row active) {
        if(++calls>limit)return false;
        if((int)path.size()>=goal){answer=path;return true;}
        const size_t width=active.size();
        vector<int> sequence,colors;
        Row remaining=active;
        int color=0;bool more=true;
        while(more) {
            color++;Row eligible=remaining;
            for(size_t b=0;b<width;b++)while(eligible[b]){
                int j=__builtin_ctzll(eligible[b]), v=64*b+j;uint64_t bit=uint64_t(1)<<j;
                eligible[b]^=bit; remaining[b]^=bit;
                sequence.push_back(v);colors.push_back(color);
                for(size_t k=b;k<width;k++) eligible[k]&=~adj[v][k];
            }
            more=false;for(auto x:remaining)if(x){more=true;break;}
        }
        for(int i=int(sequence.size())-1;i>=0;i--){
            if(calls>=limit || (int)path.size()+colors[i]<goal)return false;
            int v=sequence[i]; path.push_back(v);
            Row next(width); for(size_t b=0;b<width;b++)next[b]=active[b]&adj[v][b];
            if(run(std::move(next)))return true;
            path.pop_back();active[v/64]&=~(uint64_t(1)<<(v%64));
        }
        return false;
    }
};
int main(int argc,char** argv){
    if(argc<8){std::cerr<<"seed.hex map.txt output.hex rounds nodecap rng max_groups [extra_pool.hex]\n";return 1;}
    auto start=read_words(argv[1]);verify(start);auto pool=build_pool(start).words;
    if(argc>8){auto extra=read_words(argv[8]);pool.insert(pool.end(),extra.begin(),extra.end());}
    std::array<int,32> perm{};std::ifstream f(argv[2]);for(auto& v:perm)if(!(f>>v))return 2;
    auto orbit=[&](Word x){Words o{x};Word z=x;for(int k=0;k<5;k++){
        Word next=0;while(z){int p=__builtin_ctz(z);next|=Word(1)<<perm[p];z&=z-1;}z=next;if(z==x)break;o.push_back(z);}
        std::sort(o.begin(),o.end());return o;};
    vector<Words> original;std::unordered_set<Word> old(start.begin(),start.end());
    for(auto x:start){auto o=orbit(x);if(o.front()!=x)continue;for(auto y:o)if(!old.count(y))return 3;original.push_back(o);}
    if(original.size()>192)return 4;
    std::map<Word,Words> unique;for(auto x:pool){auto o=orbit(x);unique.try_emplace(o.front(),std::move(o));}
    vector<Group> groups;
    const int maxGroups=std::stoi(argv[7]);
    for(auto& kv:unique){Group g{kv.second,{},bool(old.count(kv.first))};
        for(int i=0;i<(int)original.size();i++)for(auto y:original[i])if(conflicts(kv.first,y)){g.owners.add(i);break;}
        if(g.owners.size()<=maxGroups)groups.push_back(std::move(g));}
    std::vector<int> anchors;for(int i=0;i<int(groups.size());i++)if(!groups[i].original&&groups[i].owners.size()<=maxGroups/2+1)anchors.push_back(i);
    std::cout<<"groups "<<groups.size()<<" anchors "<<anchors.size()<<" original groups "<<original.size()<<std::endl;
    Generator rng(std::stoul(argv[6]));const int rounds=std::stoi(argv[4]),cap=std::stoi(argv[5]);int solved=0,best=start.size();uint64_t nodes=0;
    for(int iteration=0;iteration<rounds;iteration++){
        Mask release=groups[anchors[rng()%anchors.size()]].owners;
        int intended=4+rng()%std::max(1,maxGroups-3);
        for(int k=0;k<60 && release.size()<intended;k++){auto &m=groups[anchors[rng()%anchors.size()]].owners;if(!m.hits(release))continue;auto both=release;both.join(m);if(both.size()<=intended)release=both;}
        Words available,kept;int removed=0;
        for(int j=0;j<(int)original.size();j++){
            Mask self;self.add(j);
            if(self.inside(release))removed+=original[j].size();else kept.insert(kept.end(),original[j].begin(),original[j].end());}
        for(auto& g:groups)if(g.owners.inside(release))available.insert(available.end(),g.words.begin(),g.words.end());
        if((int)available.size()<=removed || available.size()>680)continue;
        shuffle(available,rng);
        int n=available.size(),w=(n+63)/64;
        Decision solve;solve.limit=cap;solve.goal=best+1-kept.size();solve.adj.resize(n,Row(w));
        for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(!conflicts(available[i],available[j])){
            solve.adj[i][j/64]|=uint64_t(1)<<(j%64);solve.adj[j][i/64]|=uint64_t(1)<<(i%64);}
        Row all(w,~uint64_t(0));if(n%64)all.back()=(uint64_t(1)<<(n%64))-1;
        bool success=solve.run(all);nodes+=solve.calls;solved++;
        if(success){for(int j:solve.answer)kept.push_back(available[j]);verify(kept);best=kept.size();
            std::string out=std::string(argv[3])+"."+std::to_string(best)+".hex";save(kept,out.c_str());
            std::cout<<"gain "<<best<<" iteration "<<iteration<<" groups_open "<<release.size()<<" removed "<<removed<<std::endl;}
    }
    std::cout<<"finished iterations "<<rounds<<" solved "<<solved<<" nodes "<<nodes<<" best "<<best<<std::endl;
}
