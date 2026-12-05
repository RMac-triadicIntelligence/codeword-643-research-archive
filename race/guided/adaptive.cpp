// Warm-started core/fringe neighborhood search. Reuses the exact historical
// core candidate generator and independent pairwise validation.
#define main historical_search_entry
#include "original.cpp"
#undef main
#include <cmath>
#include <numeric>
#include <string>
#include <unordered_map>

struct Fringe {
    Word word;
    std::vector<int> core_blockers;
};
struct Family {
    Words core;
    std::vector<Fringe> fringe;
    Word axis;
    Family(const Words& book) {
        auto pool=build_pool(book); axis=pool.axis;
        for(Word x:pool.words) if(!(x&axis)) core.push_back(x);
        for(Word x:pool.words) if(x&axis) {
            Fringe f{x,{}};
            for(int i=0;i<(int)core.size();++i) if(conflicts(x,core[i])) f.core_blockers.push_back(i);
            fringe.push_back(std::move(f));
        }
    }
    // Retain the incumbent and open biased or random core coordinates.
    std::pair<Words,Words> open(const Words& current,int epoch,Generator& g) {
        std::unordered_set<Word> present(current.begin(),current.end());
        Words opposite;for(Word x:current)if(x&axis)opposite.push_back(x);
        std::vector<char> opened(core.size());std::vector<double> priority(core.size(),1);
        for(int i=0;i<(int)core.size();++i)opened[i]=!present.count(core[i]);
        // Favor a position already obstructing several low-conflict alternatives.
        for(const auto& f:fringe) {
            if(f.core_blockers.empty() || f.core_blockers.size()>3 || g()%4) continue;
            int closed=0, which=-1;
            for(int id:f.core_blockers) if(!opened[id]) {++closed;which=id;}
            if(closed!=1) continue;
            int hits=0;
            for(Word y:opposite) if(conflicts(y,f.word) && ++hits>3)break;
            if(hits<=3)priority[which]+=(24.0/(1+hits*hits));
        }
        int additional=6+g()%48;
        if(epoch%6==0)additional=4+g()%7;
        if(epoch%6==5)additional=65+g()%56;
        std::vector<std::pair<double,int>> ranked;
        for(int i=0;i<(int)core.size();++i)if(!opened[i]){
            double uniform=(g()+1.)/(Generator::max()+2.);
            double key=-std::log(uniform)/(epoch%5?priority[i]:1.0);
            ranked.emplace_back(key,i);
        }
        std::sort(ranked.begin(),ranked.end());
        for(int i=0;i<additional && i<(int)ranked.size();++i)opened[ranked[i].second]=true;
        Words frozen, available;
        for(int i=0;i<(int)core.size();++i)(opened[i]?available:frozen).push_back(core[i]);
        for(const auto& f:fringe){
            bool eligible=true;
            for(int c:f.core_blockers)if(!opened[c]){eligible=false;break;}
            if(eligible)available.push_back(f.word);
        }
        return {frozen,available};
    }
};

struct Walk {
    const Words& words;
    std::vector<std::vector<int>> edges;
    std::vector<int> hits, forbidden, order;
    std::vector<char> chosen, incumbent;
    int count=0,best=0;
    Generator& g;
    Walk(const Words& available,const Words& seed,Generator& gen):words(available),edges(words.size()),
      hits(words.size()),forbidden(words.size()), order(words.size()), chosen(words.size()), g(gen){
        const int n=words.size();
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)if(conflicts(words[i],words[j])){
            edges[i].push_back(j); edges[j].push_back(i);
        }
        std::unordered_set<Word> s(seed.begin(),seed.end());
        for(int i=0;i<n;++i)if(s.count(words[i]))add(i);
        std::iota(order.begin(),order.end(),0);
        incumbent=chosen;best=count;
    }
    void add(int i){chosen[i]=1;++count;for(int j:edges[i])++hits[j];}
    void drop(int i){chosen[i]=0;--count;for(int j:edges[i])--hits[j];}
    void restore(const std::vector<char>& mask){
        std::fill(hits.begin(),hits.end(),0);std::fill(chosen.begin(),chosen.end(),0);count=0;
        for(int i=0;i<(int)mask.size();++i)if(mask[i])add(i);
        std::fill(forbidden.begin(),forbidden.end(),0);
    }
    void fill(int step){
        int n=order.size(),pos=g()%n;
        for(int k=0;k<n;++k){if(pos>=n)pos-=n;int i=order[pos++];if(!chosen[i]&&!hits[i]&&forbidden[i]<=step)add(i);}
    }
    Words run(int budget) {
        shuffle(order,g);
        int limit=2,stale=0;
        for(int t=1;t<=budget;++t) {
            if(t%41==1)shuffle(order,g);
            if(stale>220 || count+7<best){
                restore(incumbent);stale=0;
                int k=2+g()%9;
                for(int i:order)if(chosen[i] && k>0){drop(i);forbidden[i]=t+3;--k;}
            }
            if(t%47==2)limit=1+g()%4;
            // Within a brief sample choose conflict-light forced moves. With
            // occasional unrestricted random force, initially losing paths remain open.
            int x=-1,bestscore=10000;
            int proposals=t%23==0?8:42;
            for(int z=0;z<proposals;++z){
                int i=g()%words.size();
                if(chosen[i]||forbidden[i]>t)continue;
                int b=hits[i];
                if(b>limit+2)continue;
                int score=16*b+(g()%23);
                if(score<bestscore){x=i;bestscore=score;}
            }
            if(x>=0){
                for(int y:edges[x])if(chosen[y]){
                    drop(y); forbidden[y]=t+1+g()%10;
                }
                add(x);
            }
            fill(t);
            if(count>=best){
                if(count>best){best=count;stale=0;incumbent=chosen;}
                else if(g()%8==0)incumbent=chosen;
            }
            ++stale;
        }
        Words result;for(int i=0;i<(int)words.size();++i)if(incumbent[i])result.push_back(words[i]);
        return result;
    }
};

#ifndef RACE_NO_ADAPTIVE_MAIN
int main(int argc,char**argv){
    if(argc!=6){std::cerr<<"usage: adaptive INPUT.hex OUTPUT_PREFIX epochs steps seed\n";return 2;}
    const Words original=read_words(argv[1]);verify(original);
    const std::string prefix=argv[2];const int epochs=std::stoi(argv[3]),steps=std::stoi(argv[4]);
    Generator g(std::stoul(argv[5]));Family family(original);Words best=original, current=original;
    for(int e=0;e<epochs;++e){
        if(e%9==0)current=best;
        auto [frozen,available]=family.open(current,e,g);
        Walk walk(available,current,g);
        auto extra=walk.run(steps);frozen.insert(frozen.end(),extra.begin(),extra.end());
        if(frozen.size()>=best.size()){
            if(frozen.size()>best.size()){
                verify(frozen);
                save(frozen,(prefix+"_"+std::to_string(frozen.size())+".hex").c_str());
                std::cout<<"epoch "<<e<<" size "<<frozen.size()<<" active "<<available.size()<<std::endl;
            }
            best=frozen;
        }
        if(frozen.size()+2>=best.size())current=frozen;
    }
    save(best,(prefix+".hex").c_str());
    std::cout<<"complete best "<<best.size()<<" epochs "<<epochs<<" steps "<<steps<<std::endl;
}

#endif
