#define RACE_NO_ADAPTIVE_MAIN
#include "../guided/adaptive.cpp"
#include <map>

struct Option {Word x; std::vector<int> blockers;};
Word transpose(Word x,Word a,Word b){
    return bool(x&a)==bool(x&b)?x:x^a^b;
}
struct Edge {int index; std::vector<int> neighbors;};
int main(int argc,char**argv){
    if(argc<7){std::cerr<<"Usage: switch anchor.hex output_prefix rng axes epochs walk_steps [aligned_donors.hex...]\n";return 2;}
    Words book=read_words(argv[1]);verify(book);
    std::string prefix=argv[2];Generator g(std::stoul(argv[3]));
    int axes=std::stoi(argv[4]),epochs=std::stoi(argv[5]),steps=std::stoi(argv[6]);
    Words best=book, bestnovel;
    auto family=build_pool(book);Word a=family.axis;
    std::unordered_map<Word,int> frequency;
    Words donors;
    for(int arg=7;arg<argc;++arg){
        Words d=read_words(argv[arg]);verify(d);
        for(Word x:d){++frequency[x];donors.push_back(x);}
    }
    Words corebase;for(Word x:book)if(!(x&a))corebase.push_back(x);
    std::vector<int> js;for(int j=0;j<32;++j)if((Word(1)<<j)!=a)js.push_back(j);
    shuffle(js,g);
    for(int at=0;at<std::min(axes,31);++at){
        int j=js[at];Word b=Word(1)<<j;
        std::vector<Edge> choices;
        for(int i=0;i<(int)corebase.size();++i)if(corebase[i]&b){
            Edge e{i,{}};
            for(int k=0;k<(int)book.size();++k)if((book[k]&a)&&!(book[k]&b)&&ones(book[k]^corebase[i])==12)e.neighbors.push_back(k);
            if(e.neighbors.size()<=8)choices.push_back(e);
        }
        Words pool=family.words;pool.insert(pool.end(),donors.begin(),donors.end());
        auto size=pool.size();for(size_t k=0;k<size;++k)pool.push_back(transpose(pool[k],a,b));
        std::sort(pool.begin(),pool.end());pool.erase(std::unique(pool.begin(),pool.end()),pool.end());
        std::vector<Option> candidates;
        for(Word x:pool){
            Option opt{x,{}};
            for(int i=0;i<(int)corebase.size();++i)if(conflicts(x,corebase[i])){
                opt.blockers.push_back(i);if(opt.blockers.size()>12)break;
            }
            if(opt.blockers.size()<=12)candidates.push_back(std::move(opt));
        }
        int maxswitch=0,maxpivot=0,topfit=0;
        std::map<int,int> pivots, fits;
        for(int r=0;r<epochs;++r){
            std::vector<char> removed(book.size()),open(corebase.size());
            int cost_limit=2+g()%8;
            std::vector<int> idx(choices.size());std::iota(idx.begin(),idx.end(),0);shuffle(idx,g);
            int used=0;Words forced;
            while(true){
                int next=-1,newcost=0;double bestscore=10000;
                for(int ei:idx){
                    auto& e=choices[ei];if(open[e.index])continue;
                    int cost=0,cons=0;for(int t:e.neighbors)if(!removed[t]){++cost;cons+=frequency[book[t]];}
                    if(used+cost>cost_limit)continue;
                    double score=4*cost+(r%3?0.4*cons:0)+(g()%1000)*0.004;
                    if(score<bestscore){next=ei;newcost=cost;bestscore=score;}
                }
                if(next<0)break;
                Edge& e=choices[next];used+=newcost;open[e.index]=1;
                forced.push_back(transpose(corebase[e.index],a,b));for(int t:e.neighbors)removed[t]=1;
                if(forced.size()>=12)break;
            }
            if(forced.empty())continue;
            Words pivot=forced;
            for(int bi=0;bi<(int)book.size();++bi){
                if(removed[bi])continue;
                Word x=book[bi];if(!(x&a)&&std::find(forced.begin(),forced.end(),transpose(x,a,b))!=forced.end())continue;
                pivot.push_back(x);
            }
            if(pivot.size()!=book.size()-used)throw std::runtime_error("switch pivot count");
            verify(pivot);
            ++pivots[pivot.size()];maxswitch=std::max(maxswitch,(int)forced.size());maxpivot=std::max(maxpivot,(int)pivot.size());
            if(r%3!=0){
                int extra=3+g()%34;
                while(extra-->0)open[g()%corebase.size()]=1;
            }
            Words fixed=forced;
            for(int t=0;t<(int)corebase.size();++t)if(!open[t])fixed.push_back(corebase[t]);
            Words available;
            for(auto& opt:candidates){
                bool ok=true;for(int t:opt.blockers)if(!open[t]){ok=false;break;}
                if(!ok)continue;
                for(Word y:forced)if(conflicts(y,opt.x)){ok=false;break;}
                if(ok)available.push_back(opt.x);
            }
            if(available.empty())continue;
            Walk walk(available,pivot,g);auto solution=walk.run(steps);
            if(available.size()<310 && r%3==0){auto improved=refine(available,solution,8,g);if(improved.size()>=solution.size())solution=std::move(improved);}
            fixed.insert(fixed.end(),solution.begin(),solution.end());
            ++fits[fixed.size()];topfit=std::max(topfit,(int)fixed.size());
            if(fixed.size()>bestnovel.size()){
                bestnovel=fixed;save(bestnovel,(prefix+"_switch.hex").c_str());save(pivot,(prefix+"_pivot.hex").c_str());
                std::cout<<"switchbest "<<fixed.size()<<" axis "<<j<<" epoch "<<r<<" pivot "<<pivot.size()<<" switched "<<forced.size()<<" eligible "<<available.size()<<std::endl;
            }
            if(fixed.size()>best.size()){
                best=fixed;save(best,(prefix+"_"+std::to_string(best.size())+".hex").c_str());
            }
        }
        std::cout<<"axis "<<j<<" catalog "<<candidates.size()<<" maxswitch "<<maxswitch<<" maxpivot "<<maxpivot<<" bestfit "<<topfit<<" pivots";
        for(auto [k,v]:pivots)std::cout<<" "<<k<<"="<<v;std::cout<<" fits";for(auto [k,v]:fits)std::cout<<" "<<k<<"="<<v;std::cout<<std::endl;
    }
    std::cout<<"complete incumbent "<<best.size()<<" largest_switched "<<bestnovel.size()<<std::endl;
}
