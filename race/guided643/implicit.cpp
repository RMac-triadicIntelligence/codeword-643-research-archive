// Optimize fringe count minus number of displaced core words. The entire compatible
// portion of the 572-word core is restored after every candidate move.
#define RACE_NO_ADAPTIVE_MAIN
#include "../guided/adaptive.cpp"
#include <array>
#include <map>

struct Node { Word w;std::vector<int> blockers; };
struct Move {std::vector<int> drop,add;int delta=0;};
struct Implicit {
    const std::vector<Node>& v;
    std::vector<std::vector<int>> edge;
    std::vector<int> cost,tabu, marking, shift, changed;
    std::vector<char> in,peak;
    int clock=0,score=0,high=0;
    Generator& g;
    Implicit(const std::vector<Node>& catalog,const Words& seed,int cores,Generator& rng):
        v(catalog),edge(v.size()),cost(cores),tabu(v.size()),marking(v.size()),shift(cores),in(v.size()),g(rng){
        for(int i=0;i<(int)v.size();++i)for(int j=0;j<i;++j)if(conflicts(v[i].w,v[j].w)){edge[i].push_back(j);edge[j].push_back(i);}
        std::unordered_set<Word> s(seed.begin(),seed.end());
        for(int i=0;i<(int)v.size();++i)if(s.count(v[i].w))add(i);
        high=score;peak=in;
    }
    void drop(int i){in[i]=0;--score;for(int c:v[i].blockers)if(--cost[c]==0)++score;}
    void add(int i){in[i]=1;++score;for(int c:v[i].blockers)if(cost[c]++==0)--score;}
    void restore(){for(int i=0;i<(int)v.size();++i)if(in[i])drop(i);for(int i=0;i<(int)v.size();++i)if(peak[i])add(i);}
    Move price(int x,int y){
        Move m; m.add.push_back(x);if(y>=0)m.add.push_back(y);
        ++clock;changed.clear();
        auto touch=[&](int c,int d){if(shift[c]==0)changed.push_back(c);shift[c]+=d;};
        for(int i:m.add)for(int j:edge[i])if(in[j] && marking[j]!=clock){
            marking[j]=clock;m.drop.push_back(j);for(int c:v[j].blockers)touch(c,-1);
        }
        for(int i:m.add)for(int c:v[i].blockers)touch(c,1);
        m.delta=int(m.add.size())-int(m.drop.size());
        for(int c:changed){
            if(!shift[c])continue;
            int after=cost[c]+shift[c];m.delta+=(cost[c]>0)-(after>0);shift[c]=0;
        }
        return m;
    }
    void run(int budget){
        int stale=0;
        for(int t=1;t<=budget;++t){
            if(stale>100 || score+6<high){
                restore();stale=0;int kick=2+g()%6;
                while(kick){int i=g()%v.size();if(in[i]){drop(i);--kick;}}
            }
            int bestkey=-1000000;Move choice;
            for(int probe=0;probe<23;++probe){
                int x=g()%v.size();if(in[x] || tabu[x]>t)continue;
                int y=-1;
                if(probe%3==0){
                    int z=g()%v.size();if(z==x||in[z]||tabu[z]>t||conflicts(v[x].w,v[z].w))continue;
                    y=z;
                }
                auto m=price(x,y);int key=18*m.delta+(g()%28);if(key>bestkey){bestkey=key;choice=std::move(m);}
            }
            if(!choice.add.empty() && choice.delta>=-int(1+g()%3)){
                for(int id:choice.drop){drop(id);tabu[id]=t+2+g()%13;}
                for(int id:choice.add)add(id);
            }
            if(score>high || (score==high&&g()%7==0)){if(score>high){high=score;stale=0;}peak=in;}++stale;
        }
    }
};
int main(int argc,char** argv){
    if(argc<7){std::cerr<<"Usage: implicit seed.hex prefix epochs steps rng [donor.hex | +catalog.hex]...\n";return 2;}
    Words start=read_words(argv[1]);verify(start);
    auto family=build_pool(start);Words core,pool=family.words;
    for(Word w:pool)if(!(w&family.axis))core.push_back(w);
    std::vector<Words> donors{start};std::vector<std::vector<int>> holes;
    for(int i=6;i<argc;++i){
        bool is_catalog=argv[i][0]=='+';
        auto d=read_words(argv[i]+int(is_catalog));
        if(!is_catalog){verify(d);donors.push_back(d);}
        pool.insert(pool.end(),d.begin(),d.end());
    }
    std::sort(pool.begin(),pool.end());pool.erase(std::unique(pool.begin(),pool.end()),pool.end());
    for(auto& d:donors){std::unordered_set<Word> s(d.begin(),d.end());std::vector<int> h;for(int i=0;i<(int)core.size();++i)if(!s.count(core[i]))h.push_back(i);holes.push_back(h);}
    std::vector<Node> total;
    std::unordered_set<Word> core_set(core.begin(),core.end());
    for(Word w:pool)if(!core_set.count(w)){
        Node n{w,{}};for(int i=0;i<(int)core.size();++i)if(conflicts(w,core[i])){
            n.blockers.push_back(i);if(n.blockers.size()>6)break;
        }
        if(n.blockers.size()<=6)total.push_back(std::move(n));
    }
    Generator g(std::stoul(argv[5]));int record=start.size();Words best=start;
    std::map<int,int> hist;
    for(int e=0;e<std::stoi(argv[3]);++e){
        int base=g()%donors.size();std::vector<char> free(core.size());
        for(int i:holes[base])free[i]=1;
        int parents=g()%4;while(parents-->0)for(int i:holes[g()%holes.size()])free[i]=1;
        int random_extra=g()%33;while(random_extra-->0)free[g()%core.size()]=1;
        std::vector<Node> active;for(auto& n:total){
            bool ok=true;for(int i:n.blockers)if(!free[i]){ok=false;break;}if(ok)active.push_back(n);
        }
        Implicit walk(active,donors[base],core.size(),g);walk.run(std::stoi(argv[4]));
        Words answer;std::vector<bool> displaced(core.size());
        for(int i=0;i<(int)active.size();++i)if(walk.peak[i]){answer.push_back(active[i].w);for(int c:active[i].blockers)displaced[c]=1;}
        for(int i=0;i<(int)core.size();++i)if(!displaced[i])answer.push_back(core[i]);
        if((int)answer.size()!=int(core.size())+walk.high)throw std::runtime_error("score mismatch");
        ++hist[answer.size()];
        if((int)answer.size()>=record){
            if((int)answer.size()>record){record=answer.size();save(answer,(std::string(argv[2])+"_"+std::to_string(record)+".hex").c_str());std::cout<<"newbest "<<record<<" epoch "<<e<<std::endl;}
            best=answer;
            if(e%3==0){
                std::vector<int> missing;for(int i=0;i<(int)core.size();++i)if(displaced[i])missing.push_back(i);
                if(donors.size()<70){donors.push_back(answer);holes.push_back(missing);}
            }
        }
    }
    save(best,(std::string(argv[2])+".hex").c_str());std::cout<<"complete best "<<record<<" donors "<<donors.size()<<" fits";for(auto [s,n]:hist)std::cout<<" "<<s<<"="<<n;std::cout<<std::endl;
}
