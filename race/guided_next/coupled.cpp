#define RACE_NO_ADAPTIVE_MAIN
#include "../guided/adaptive.cpp"
#include <map>

struct Entry { Word word; std::vector<int> core; };
struct Flip { Word word, bit; int source; std::vector<int> fringe; };
int main(int argc,char**argv){
    if(argc<7){std::cerr<<"Usage: coupled anchor.hex prefix rng trials walk_steps catalog...\n";return 2;}
    Words book=read_words(argv[1]);verify(book);std::string prefix=argv[2];Generator g(std::stoul(argv[3]));
    int trials=std::stoi(argv[4]),walk_steps=std::stoi(argv[5]);
    auto p=build_pool(book);Word axis=p.axis;
    Words core,fringe,all=p.words;
    for(auto x:book)(x&axis?fringe:core).push_back(x);
    for(int i=6;i<argc;++i){auto d=read_words(argv[i]);all.insert(all.end(),d.begin(),d.end());}
    std::vector<Flip> flips;
    for(int i=0;i<(int)core.size();++i){
        Word bits=core[i];
        while(bits){Word bit=bits&(-bits);bits^=bit;Word w=core[i]^bit^axis;
            Flip f{w,bit,i,{}};
            for(int j=0;j<(int)fringe.size();++j)if(conflicts(w,fringe[j]))f.fringe.push_back(j);
            if(f.fringe.size()<=7)flips.push_back(std::move(f));
            all.push_back(w);
        }
    }
    std::sort(all.begin(),all.end());all.erase(std::unique(all.begin(),all.end()),all.end());
    std::vector<Entry> catalog;
    for(Word x:all){
        if(ones(x)!=15)throw std::runtime_error("catalog weight");
        Entry e{x,{}};for(int i=0;i<(int)core.size();++i)if(conflicts(x,core[i])){
            e.core.push_back(i);if(e.core.size()>11)break;
        }
        if(e.core.size()<=11)catalog.push_back(std::move(e));
    }
    int best=0,max_relocated=0,max_axes=0;std::map<int,int> ps,rs;
    for(int trial=0;trial<trials;++trial){
        int allowance=1+g()%9,kmax=2+g()%11;std::vector<char> out(core.size()),del(fringe.size());
        Words forced;int used=0;Word usedbits=0;
        for(int k=0;k<kmax;++k){
            double top=1e9;int pick=-1;
            // Randomize the first source to visit different scarce blocker sets.
            for(int z=0;z<1300;++z){int idx=g()%flips.size();auto& f=flips[idx];if(out[f.source])continue;
                int delta=0;for(int b:f.fringe)delta+=!del[b];if(used+delta>allowance)continue;
                bool ok=true;for(auto w:forced)if(conflicts(w,f.word)){ok=false;break;}if(!ok)continue;
                double score=delta*2.8+(g()%1000)*0.005+((f.bit&usedbits)?1.1:0);
                if(score<top){top=score;pick=idx;}
            }
            if(pick<0)break;
            auto& f=flips[pick];for(int b:f.fringe)if(!del[b]){del[b]=1;++used;}
            forced.push_back(f.word);usedbits|=f.bit;out[f.source]=1;
        }
        if(ones(usedbits)<2)continue;
        Words pivot=forced;for(int i=0;i<(int)core.size();++i)if(!out[i])pivot.push_back(core[i]);
        for(int i=0;i<(int)fringe.size();++i)if(!del[i])pivot.push_back(fringe[i]);
        verify(pivot);++ps[pivot.size()];max_relocated=std::max(max_relocated,(int)forced.size());max_axes=std::max(max_axes,ones(usedbits));
        if(trial%3){int extra=1+g()%22;while(extra-->0)out[g()%core.size()]=1;}
        Words fixed=forced,allowed;
        for(int i=0;i<(int)core.size();++i)if(!out[i])fixed.push_back(core[i]);
        for(auto& e:catalog){
            bool ok=true;for(int i:e.core)if(!out[i]){ok=false;break;}
            if(ok)for(Word w:forced)if(conflicts(w,e.word)){ok=false;break;}
            if(ok)allowed.push_back(e.word);
        }
        Walk walk(allowed,pivot,g);Words extra=walk.run(walk_steps);
        if(allowed.size()<450 && trial%3==0){auto branch=refine(allowed,extra,15,g);if(branch.size()>extra.size())extra=std::move(branch);}
        fixed.insert(fixed.end(),extra.begin(),extra.end());++rs[fixed.size()];
        if((int)fixed.size()>best){
            best=fixed.size();save(fixed,(prefix+"_switch.hex").c_str());save(pivot,(prefix+"_pivot.hex").c_str());
            if(best>642)save(fixed,(prefix+"_"+std::to_string(best)+".hex").c_str());
            std::cout<<"switchbest "<<best<<" trial "<<trial<<" switched "<<forced.size()<<" axes "<<ones(usedbits)<<" pivot "<<pivot.size()<<" allowed "<<allowed.size()<<std::endl;
        }
    }
    std::cout<<"complete best_switched "<<best<<" max_relocated "<<max_relocated<<" max_axes "<<max_axes<<" catalog "<<catalog.size()<<" flips "<<flips.size()<<" pivots";
    for(auto [k,n]:ps)std::cout<<" "<<k<<"="<<n;std::cout<<" fits";for(auto [k,n]:rs)std::cout<<" "<<k<<"="<<n;std::cout<<std::endl;
}
