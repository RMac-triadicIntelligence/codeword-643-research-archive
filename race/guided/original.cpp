// Explore the orthogonal complement of the lowest-frequency coordinate slice.
// Input is normalized hexadecimal, one unsigned 32-bit word per line.
#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <unordered_set>
#include <vector>

using Word = std::uint32_t;
using Words = std::vector<Word>;
int ones(Word x) { return __builtin_popcount(x); }
bool conflicts(Word a, Word b) { return ones(a ^ b) < 12; }
using Generator = std::mt19937;
template<class T> void shuffle(std::vector<T>& xs, Generator& g) {
    for (std::size_t i=xs.size(); i>1; --i) std::swap(xs[i-1], xs[g()%i]);
}
Words read_words(const char* name) {
    std::ifstream f(name); Words words; Word word; while(f >> std::hex >> word) words.push_back(word);
    if (!f.eof() || words.empty()) throw std::runtime_error("invalid input file");
    return words;
}
void verify(const Words& words) {
    for(std::size_t i=0; i<words.size(); ++i) {
        if(ones(words[i])!=15) throw std::runtime_error("invalid weight");
        for(std::size_t j=0; j<i; ++j) if(conflicts(words[i],words[j])) throw std::runtime_error("invalid distance");
    }
}
void save(Words words, const char* path) {
    verify(words); std::sort(words.begin(),words.end()); std::ofstream out(path);
    for(auto x:words) out<<std::uppercase<<std::hex<<std::setfill('0')<<std::setw(8)<<x<<'\n';
    if(!out) throw std::runtime_error("cannot write witness");
}
struct Pool {
    Words words, core;
    Word axis;
};
Pool build_pool(const Words& original) {
    std::array<int,32> population{};
    for(auto x:original) for(int i=0; i<32; ++i) population[i]+=(x>>i)&1;
    Word axis = Word{1} << (std::min_element(population.begin(),population.end())-population.begin());
    Words core; for(Word x:original) if(!(x&axis)) core.push_back(x);
    std::array<Word,32> pivots{};
    for(auto x:core) {
        x^=core[0];
        for(int i=31; i>=0 && x; --i) if((x>>i)&1) {
            if(!pivots[i]) { pivots[i]=x; break; }
            x^=pivots[i];
        }
    }
    for(int i=0; i<32; ++i) if(pivots[i]) for(int j=i+1; j<32; ++j)
        if((pivots[j]>>i)&1) pivots[j]^=pivots[i];
    Words dual_basis, core_basis;
    for(int i=0; i<32; ++i) {
        if(pivots[i]) { core_basis.push_back(pivots[i]); continue; }
        Word g=Word{1}<<i;
        for(int j=0; j<32; ++j) if((pivots[j]>>i)&1) g|=Word{1}<<j;
        dual_basis.push_back(g);
    }
    if(core_basis.size()!=10 || dual_basis.size()!=22) throw std::runtime_error("expected rank-ten core");
    Words candidates; Word x=0;
    for(unsigned t=1; t<(1u<<dual_basis.size()); ++t) {
        x ^=dual_basis[__builtin_ctz(t)];
        if ((x&axis) && ones(x)==15 && (ones(x&core.front())&1)) candidates.push_back(x);
    }
    Word y=core[0]; if(ones(y)==15) candidates.push_back(y);
    for(unsigned t=1; t<(1u<<core_basis.size()); ++t) {
        y^=core_basis[__builtin_ctz(t)]; if(ones(y)==15) candidates.push_back(y);
    }
    candidates.insert(candidates.end(),original.begin(),original.end());
    std::sort(candidates.begin(),candidates.end());candidates.erase(std::unique(candidates.begin(),candidates.end()),candidates.end());
    std::cout<<"axis_mask="<<axis<<" initial_core="<<core.size()<<" core_rank="<<core_basis.size()<<" pool="<<candidates.size()<<'\n';
    return {candidates,core,axis};
}

// A bounded exact clique branch over each opened neighborhood. Each color class
// is pairwise conflicting, so at most one of its words can join the solution.
struct Clique {
    const std::vector<std::vector<unsigned char>>& ok;
    int nodes=0, cap, target;
    std::vector<int> best, path;
    bool descend(std::vector<int> candidates) {
        if(++nodes>cap || static_cast<int>(path.size())>=target) return true;
        std::vector<int> sorted, colors;
        int color=0;
        while(!candidates.empty()) {
            ++color;
            std::vector<int> later, in_color;
            for(auto x:candidates) {
                bool fits=true; for(auto y:in_color) if(ok[x][y]) { fits=false; break; }
                if(fits) {in_color.push_back(x); sorted.push_back(x); colors.push_back(color);}
                else later.push_back(x);
            }
            candidates.swap(later);
        }
        for(int i=static_cast<int>(sorted.size())-1; i>=0; --i) {
            if(path.size()+colors[i]<=best.size()) break;
            int x=sorted[i]; path.push_back(x);
            if(path.size()>best.size()) best=path;
            if(static_cast<int>(best.size())>=target) return true;
            std::vector<int> next; for(int j=0; j<i; ++j) if(ok[x][sorted[j]]) next.push_back(sorted[j]);
            if(!next.empty() && descend(std::move(next))) return true;
            path.pop_back();
        }
        return false;
    }
};

Words refine(const Words& available, const Words& start, int rounds, Generator& rng) {
    const int n=static_cast<int>(available.size());
    std::vector<std::vector<unsigned char>> ok(n,std::vector<unsigned char>(n));
    for(int i=0; i<n; ++i) for(int j=0; j<i; ++j) ok[i][j]=ok[j][i]=!conflicts(available[i],available[j]);
    std::unordered_set<Word> seed(start.begin(),start.end());
    std::vector<int> best;
    for(int i=0; i<n; ++i) if(seed.count(available[i])) best.push_back(i);
    if(best.size()!=start.size()) throw std::runtime_error("subproblem lost an incumbent word");
    std::vector<int> order(n); for(int i=0; i<n; ++i) order[i]=i;
    if(best.empty()) {
        for(int restart=0; restart<64; ++restart) {
            shuffle(order,rng); std::vector<int> trial;
            for(int x:order) {
                bool fits=true; for(int y:trial) if(!ok[x][y]) {fits=false; break;}
                if(fits) trial.push_back(x);
            }
            if(trial.size()>best.size()) best=trial;
        }
    }
    std::vector<int> current=best;
    for(int step=0; step<rounds; ++step) {
        if(!step || step%45==0 || current.size()+2<best.size()) current=best;
        shuffle(current,rng);
        int release=(int)current.size()*(22+rng()%44)/100;
        std::vector<int> kept(current.begin()+release,current.end()), free;
        for(int x=0; x<n; ++x) {
            bool fits=true; for(int y:kept) if(!ok[x][y]) { fits=false; break; }
            if(fits) free.push_back(x);
        }
        shuffle(free,rng);
        int target=release+1; if(step%6<2) target=release; if(step%17==0) target=release-1;
        Clique solver{ok,0,320,target,{}, {}};
        solver.descend(std::move(free));
        if(static_cast<int>(solver.best.size())>=target) {
            current=kept; current.insert(current.end(),solver.best.begin(),solver.best.end());
            if(current.size()>best.size() || (current.size()==best.size() && rng()%2==0)) best=current;
        }
    }
    Words answer; for(int i:best) answer.push_back(available[i]); return answer;
}

int main(int argc,char**argv) {
    if(argc!=6 && argc!=7) {std::cerr<<"usage: dual_search input.hex output.hex epochs rounds_per_epoch rng_seed [guided|wide]\n";return 2;}
    Words best=read_words(argv[1]);verify(best); Pool p=build_pool(best); save(best,argv[2]);
    Generator rng(std::stoul(argv[5])); const int epochs=std::stoi(argv[3]),rounds=std::stoi(argv[4]);
    const bool wide=argc==7 && std::string(argv[6])=="wide";
    const bool guided=wide || (argc==7 && std::string(argv[6])=="guided");
    if(argc==7 && !guided) throw std::runtime_error("unknown search option");
    Words current=best;
    for(int epoch=0;epoch<epochs;++epoch) {
        if(!guided || epoch%12==0) current=best;
        Words current_core,other;for(auto x:current) if(x&p.axis) other.push_back(x); else current_core.push_back(x);
        shuffle(current_core,rng);
        unsigned open=epoch%5==0 ? 0 : 4+(rng()%22);
        if(guided && epoch%4!=0) {
            // Release core words that actually obstruct proposals which already
            // fit most of the opposite-coordinate part of the current book.
            std::unordered_set<Word> reopen;
            unsigned wanted=wide ? 25+rng()%54 : 10+rng()%35;
            for(int attempt=0; attempt<3000 && reopen.size()<wanted; ++attempt) {
                Word proposal=p.words[rng()%p.words.size()];
                if(!(proposal&p.axis)) continue;
                int hits=0;
                for(auto x:other) if(conflicts(x,proposal) && ++hits>2) break;
                if(hits>2) continue;
                for(auto x:current_core) if(conflicts(x,proposal)) reopen.insert(x);
            }
            std::stable_partition(current_core.begin(),current_core.end(),[&](Word x){return reopen.count(x);});
            open=reopen.size();
            if(epoch%5==1 && other.size()>5) {shuffle(other,rng); other.resize(other.size()-3);}
        }
        if(open>current_core.size()) open=current_core.size();
        Words fixed(current_core.begin()+open,current_core.end());
        std::unordered_set<Word> fixed_set(fixed.begin(),fixed.end());
        Words available;
        for(auto x:p.words) {
            if(fixed_set.count(x)) continue;
            bool fits=true; for(auto y:fixed) if(conflicts(x,y)) {fits=false;break;}
            if(fits) available.push_back(x);
        }
        other.insert(other.end(),current_core.begin(),current_core.begin()+open);
        Words extension=refine(available,other,rounds,rng);
        fixed.insert(fixed.end(),extension.begin(),extension.end());
        if(fixed.size()+2>=best.size()) current=fixed;
        if(fixed.size()>=best.size()) {
            if(fixed.size()>best.size()) std::cout<<"improvement epoch="<<epoch<<" size="<<fixed.size()<<" unfrozen_pool="<<available.size()<<std::endl;
            best=fixed;save(best,argv[2]);
        }
    }
    std::cout<<"verified_size="<<best.size()<<" epochs="<<epochs<<" rounds="<<rounds<<" seed="<<argv[5]<<std::endl;
}
