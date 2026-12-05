// Search maximal independent sets in an opened structural neighborhood with
// exhaustive one-out/two-in and two-out/three-in augmentation attempts.
#define RACE_NO_ADAPTIVE_MAIN
#include "adaptive.cpp"
#include <unordered_map>

struct Augment : Walk {
    using Walk::Walk;
    std::vector<std::vector<bool>> incompatible;
    std::vector<std::vector<int>> single;
    std::unordered_map<uint64_t,std::vector<int>> dual;
    void initialize() {
        int n=words.size();incompatible.assign(n,std::vector<bool>(n));single.resize(n);
        for(int i=0;i<n;++i)for(int j:edges[i])incompatible[i][j]=true;
    }
    void collate(bool pairs){
        for(auto& s:single)s.clear();dual.clear();
        for(int x:order)if(!chosen[x] && (hits[x]==1 || (pairs && hits[x]==2))){
            int a=-1,b=-1;
            for(int y:edges[x])if(chosen[y]){if(a==-1)a=y;else{b=y;break;}}
            if(b<0)single[a].push_back(x);
            else {
                auto l=std::min(a,b),r=std::max(a,b);
                dual[(uint64_t(l)<<32)|r].push_back(x);
            }
        }
    }
    bool improve(bool pairs){
        collate(pairs);
        for(int u:order) if(chosen[u]&&single[u].size()>=2){
            const auto& p=single[u];
            for(size_t i=0;i<p.size();++i)for(size_t j=0;j<i;++j)if(!incompatible[p[i]][p[j]]){
                drop(u);add(p[i]);add(p[j]);return true;
            }
        }
        if(!pairs)return false;
        for(auto const& item:dual){
            int u=item.first>>32, v=uint32_t(item.first);
            if(item.second.size()+single[u].size()+single[v].size()<3)continue;
            std::vector<int> pool=item.second;
            pool.insert(pool.end(),single[u].begin(),single[u].end());
            pool.insert(pool.end(),single[v].begin(),single[v].end());
            for(size_t i=0;i<item.second.size();++i)for(size_t j=i+1;j<pool.size();++j)if(!incompatible[pool[i]][pool[j]]){
                for(size_t k=j+1;k<pool.size();++k)if(!incompatible[pool[i]][pool[k]]&&!incompatible[pool[j]][pool[k]]){
                    drop(u);drop(v);add(pool[i]);add(pool[j]);add(pool[k]);return true;
                }
            }
        }
        return false;
    }
    Words optimize(int budget){
        initialize();shuffle(order,g);int stale=0;
        for(int step=1;step<=budget;++step){
            if(step%31==1)shuffle(order,g);
            fill(step);
            if(improve(step%3==0)){
                fill(step);
                if(count>=best){best=count;incumbent=chosen;stale=0;}
                continue;
            }
            if(count>best || (count==best && g()%9==0)){if(count>best)stale=0;best=count;incumbent=chosen;}
            ++stale;
            if(stale>64 || count+5<best){
                restore(incumbent);stale=0;
                int k=3+g()%9;
                for(int x:order)if(k&&chosen[x]){drop(x);forbidden[x]=step+4;--k;}
                continue;
            }
            int selected=-1,score=1000;
            for(int j=0;j<100;++j){
                int x=g()%words.size(); if(chosen[x]||forbidden[x]>step||!hits[x])continue;
                int rank=hits[x]*12+(g()%25);
                if(rank<score){score=rank;selected=x;}
            }
            if(selected<0)continue;
            for(int y:edges[selected])if(chosen[y]){drop(y);forbidden[y]=step+1+g()%6;}
            add(selected);
        }
        Words result;for(int i=0;i<(int)words.size();++i)if(incumbent[i])result.push_back(words[i]);
        return result;
    }
};
int main(int argc,char**argv){
    if(argc!=6)return 2;
    const Words input=read_words(argv[1]);verify(input);Words best=input,cur=input;
    Family family(cur);Generator g(std::stoul(argv[5]));std::string prefix=argv[2];
    for(int e=0;e<std::stoi(argv[3]);++e){
        if(e%8==0)cur=best;
        auto [base, pool]=family.open(cur,e,g);
        Augment opt(pool,cur,g);auto result=opt.optimize(std::stoi(argv[4]));
        base.insert(base.end(),result.begin(),result.end());
        if(base.size()>best.size()){
            save(base,(prefix+"_"+std::to_string(base.size())+".hex").c_str());
            std::cout<<"improvement "<<base.size()<<" epoch "<<e<<std::endl;
        }
        if(base.size()>=best.size())best=base;
        if(base.size()+2>=best.size())cur=base;
    }
    save(best,(prefix+".hex").c_str());
    std::cout<<"complete epochs "<<argv[3]<<" best "<<best.size()<<std::endl;
}
