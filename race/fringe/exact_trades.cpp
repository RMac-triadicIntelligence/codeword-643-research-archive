// Exhaust all connected blocker unions up to K. Any improving exchange has a
// connected improving component in its bipartite insertion/deletion graph.
// Compiling requires C++20. The input catalog must contain all eligible words
// with at most K incumbent conflicts for the claimed global neighborhood result.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using Word = uint32_t;
using Key = uint64_t;
using Words = std::vector<Word>;
using Indices = std::array<int,6>;
Words read_hex(const char* path) {
    std::ifstream in(path);
    if(!in) throw std::runtime_error("missing file");
    Words result;
    Word w;
    while(in >> std::hex >> w) result.push_back(w);
    std::sort(result.begin(),result.end());
    return result;
}
void write_hex(const char* path,const Words& words){
    std::ofstream out(path);
    if(!out) throw std::runtime_error("cannot write output");
    for(auto w:words) out<<std::hex<<std::uppercase<<std::setw(8)<<std::setfill('0')<<w<<'\n';
}
Key pack(const Indices& ix,int n){
    Key key=0;
    for(int i=n-1;i>=0;i--) key=(key<<10)|(ix[i]+1);
    return key;
}
int unpack(Key x,Indices& ix){
    int n=0;
    while(x){ix[n++]=(x&1023)-1;x>>=10;}
    return n;
}
struct Group{Key key;Indices ix;int n;Words words;};
bool clique(const Words& words,int lo,int need,Words& selected){
    if(!need) return true;
    for(int i=lo;i+need<=(int)words.size();i++){
        if(std::any_of(selected.begin(),selected.end(),[&](Word w){return std::popcount(w^words[i])<12;})) continue;
        selected.push_back(words[i]);
        if(clique(words,i+1,need-1,selected)) return true;
        selected.pop_back();
    }
    return false;
}
int main(int argc,char** argv){
    if(argc!=5){std::cerr<<"usage: exact_trades seed.hex all_le_K.hex K improved.hex\n";return 2;}
    auto book=read_hex(argv[1]),catalog=read_hex(argv[2]);int K=std::stoi(argv[3]);
    if(book.empty()||book.size()>=1023||K<1||K>6)throw std::runtime_error("invalid input size");
    int weight=std::popcount(book[0]);
    for(size_t i=0;i<book.size();i++){
        if(std::popcount(book[i])!=weight)throw std::runtime_error("seed weight");
        for(size_t j=0;j<i;j++)if(std::popcount(book[i]^book[j])<12)throw std::runtime_error("seed collision");
    }
    std::unordered_map<Key,int> lookup;std::vector<Group> groups;
    std::vector<std::vector<int>> incident(book.size());
    std::vector<std::vector<Key>> layers(K+1);
    std::unordered_set<Key> seen;
    for(Word w:catalog){
        if(std::popcount(w)!=weight)throw std::runtime_error("catalog weight");
        if(std::binary_search(book.begin(),book.end(),w))continue;
        Indices ix{}; int n=0;
        for(int i=0;i<(int)book.size();i++)if(std::popcount(book[i]^w)<12){
            if(n==K)throw std::runtime_error("catalog exceeds K");
            ix[n++]=i;
        }
        Key key=pack(ix,n);
        if(!lookup.count(key)){
            int g=groups.size();
            lookup[key]=g;groups.push_back({key,ix,n,{}});
            for(int i=0;i<n;i++)incident[ix[i]].push_back(g);
            layers[n].push_back(key);seen.insert(key);
        }
        groups[lookup[key]].words.push_back(w);
    }
    std::vector<size_t> viable(K+1),watched(K+1);
    for(int n=0;n<=K;n++){
        for(Key key:layers[n]){
            Indices ix{};int count=unpack(key,ix);if(count!=n)throw std::runtime_error("incorrect key size");
            Words candidates;
            for(int mask=0;mask<(1<<n);mask++){
                Indices sub{};int len=0;
                for(int i=0;i<n;i++)if(mask&(1<<i))sub[len++]=ix[i];
                auto it=lookup.find(pack(sub,len));
                if(it!=lookup.end()){auto& v=groups[it->second].words;candidates.insert(candidates.end(),v.begin(),v.end());}
            }
            watched[n]++;
            if((int)candidates.size()>n){
                viable[n]++;Words chosen;
                if(clique(candidates,0,n+1,chosen)){
                    Words newbook=chosen;
                    for(int i=0;i<(int)book.size();i++)if(!std::binary_search(ix.begin(),ix.begin()+n,i))newbook.push_back(book[i]);
                    std::sort(newbook.begin(),newbook.end());
                    for(int j=0;j<(int)newbook.size();j++)for(int i=0;i<j;i++)if(std::popcount(newbook[i]^newbook[j])<12)throw std::runtime_error("bad output");
                    write_hex(argv[4],newbook);std::cout<<"improvement "<<newbook.size()<<" removed "<<n<<" inserted "<<chosen.size()<<std::endl;return 0;
                }
            }
            if(n==K)continue;
            for(int i=0;i<n;i++)for(int gid:incident[ix[i]]){
                const auto& g=groups[gid];
                std::array<int,12> joined;
                int m=std::set_union(ix.begin(),ix.begin()+n,g.ix.begin(),g.ix.begin()+g.n,joined.begin())-joined.begin();
                if(m<=n||m>K)continue;
                Indices v{};std::copy_n(joined.begin(),m,v.begin());Key next=pack(v,m);
                if(seen.insert(next).second)layers[m].push_back(next);
            }
        }
        std::cout<<"removed "<<n<<" connected blocker sets "<<watched[n]<<" with sufficient candidates "<<viable[n]<<std::endl;
    }
    std::cout<<"no improving exchange removing at most "<<K<<" words from the "<<book.size()<<"-word book"<<std::endl;
}
