// Force a coordinated alternative into an incumbent, then repair in the
// structured universe. The guide may come from another full codebook.
#define RACE_NO_ADAPTIVE_MAIN
#include "adaptive.cpp"

struct Repair {
    Family family;
    Words original,best,current;
    std::vector<Words> guides,elite;
    Generator rng;
    std::string prefix;
    Repair(Words seed,std::vector<Words> donors,unsigned random,std::string out):
      family(seed),original(seed),best(seed),current(seed),guides(std::move(donors)),rng(random),prefix(std::move(out)){
      for(const auto& guide:guides)verify(guide);
      guides.push_back(seed);elite.push_back(seed);
    }
    Words force_set(int epoch) {
        const std::unordered_set<Word> known(current.begin(),current.end());
        Words candidates;
        if(epoch%4!=0){
            auto& donor=guides[rng()%guides.size()];
            for(auto x:donor)if((x&family.axis)&&!known.count(x))candidates.push_back(x);
        }
        if(candidates.empty()){
            // Favor low-core-block alternatives; select by total lost seats later.
            for(int i=0;i<500;++i){
                const auto& f=family.fringe[rng()%family.fringe.size()];
                if(f.core_blockers.size()<=2&&!known.count(f.word))candidates.push_back(f.word);
            }
        }
        shuffle(candidates,rng);
        int force_count=(epoch%5==0?3:1+rng()%2);
        Words force; std::unordered_set<Word> gone;
        for(int k=0;k<force_count && !candidates.empty();++k){
            int score=INT32_MAX;Word pick=0; Words best_drops;
            for(auto x:candidates) {
                bool compatible=true;
                for(auto y:force)if(conflicts(x,y)){compatible=false;break;}
                if(!compatible)continue;
                Words drops;for(auto y:current)if(!gone.count(y)&&conflicts(x,y))drops.push_back(y);
                int cand_score=18*(int)drops.size()+rng()%60;
                if(cand_score<score){score=cand_score;pick=x;best_drops=drops;}
            }
            if(!pick)break;
            force.push_back(pick);gone.insert(best_drops.begin(),best_drops.end());
        }
        return force;
    }
    Words try_repair(const Words& forced,int epoch,int steps){
        auto [fixed,active]=family.open(current,epoch,rng);
        auto fits=[&](Word x){for(auto y:forced)if(conflicts(x,y))return false;return true;};
        Words must;for(auto x:fixed)if(fits(x))must.push_back(x);else active.push_back(x);
        must.insert(must.end(),forced.begin(),forced.end());
        // All active words were filtered against the pre-force fixed core. Add
        // back candidates newly freed by removing a core blocker to admit a guide.
        std::unordered_set<Word> locked(must.begin(),must.end());
        active.clear();
        for(auto x:family.core)if(!locked.count(x)&&fits(x))active.push_back(x);
        for(auto const& f:family.fringe){
            bool legal=true;
            for(int b:f.core_blockers)if(locked.count(family.core[b])){legal=false;break;}
            if(legal&&fits(f.word))active.push_back(f.word);
        }
        Walk walk(active,current,rng);
        Words middle=walk.run(steps);
        if(epoch%3!=0)middle=refine(active,middle,240,rng);
        must.insert(must.end(),middle.begin(),middle.end());
        // Some freed, unblocked core words may remain idle after force/repair.
        std::unordered_set<Word> now(must.begin(),must.end());
        for(Word c:family.core)if(!now.count(c)){
            bool legal=true;for(auto y:must)if(conflicts(c,y)){legal=false;break;}
            if(legal)must.push_back(c);
        }
        return must;
    }
    void run(int epochs,int steps) {
        for(int e=0;e<epochs;++e){
            if(e%20==0)current=best;
            else if(e%11==0)current=elite[rng()%elite.size()];
            auto force=force_set(e);
            Words result=try_repair(force,e,steps);
            if(result.size()>best.size()){
                save(result,(prefix+"_"+std::to_string(result.size())+".hex").c_str());
                std::cout<<"improvement "<<result.size()<<" epoch "<<e<<std::endl;
            }
            if(result.size()>=best.size())best=result;
            if(result.size()+3>=best.size() && (elite.size()<40 || rng()%3==0)){
                if(elite.size()<40)elite.push_back(result);else elite[rng()%elite.size()]=result;
            }
            if(result.size()+5>=best.size())current=result;
            if(e%100==99)std::cout<<"completed "<<e+1<<" current "<<current.size()<<" best "<<best.size()<<std::endl;
        }
        save(best,(prefix+".hex").c_str());
        std::cout<<"complete "<<epochs<<" epochs "<<steps<<" steps best "<<best.size()<<std::endl;
    }
};
int main(int argc,char**argv){
    if(argc<7){std::cerr<<"usage: relink SEED.hex PREFIX EPOCHS STEPS RNG GUIDE.hex ...\n";return 2;}
    Words seed=read_words(argv[1]);verify(seed);
    std::vector<Words> guides;for(int i=6;i<argc;++i)guides.push_back(read_words(argv[i]));
    Repair solver(seed,guides,std::stoul(argv[5]),argv[2]);solver.run(std::stoi(argv[3]),std::stoi(argv[4]));
}
