// Open every blocker of a new joint proposal, then repair across the entire
// freed core/fringe catalog. Anchors are selected outside the incoming solution
// before a local graph is built, so an otherwise frozen blocker cannot exclude one.
#define FRINGE_NO_MAIN
#include "../fringe/search.cpp"
struct Witness {Word w; IDs core, fringe;};
Region anchored_region(const Family& f,const Words& book,Generator& rng,int epoch){
    std::unordered_set<Word> member(book.begin(),book.end());
    std::vector<bool> held(f.core.size());Words fringe;
    for(Word w:book){
        auto g=f.coreidx.find(w);
        if(g==f.coreidx.end())fringe.push_back(w);
        else held[g->second]=true;
    }
    std::vector<Witness> candidates;
    int tries=5000+rng()%6000;
    for(int t=0;t<tries;t++){
        int j=rng()%f.fringe.size();Word w=f.fringe[j];
        if(member.count(w))continue;
        Witness candidate{w,{},{}};
        for(int v:f.blocked[j]) if(held[v])candidate.core.push_back(v);
        if(candidate.core.size()>5)continue;
        for(int v=0;v<(int)fringe.size();v++)if(conflicts(w,fringe[v])){
            candidate.fringe.push_back(v);
            if(candidate.core.size()+candidate.fringe.size()>9)break;
        }
        if(candidate.core.size()+candidate.fringe.size()<=9)candidates.push_back(std::move(candidate));
    }
    std::vector<bool> release(f.core.size()),drop(fringe.size());
    Words anchors;
    int count=1+rng()%4;
    for(int k=0;k<count&&!candidates.empty();k++){
        long best=-1000000;int chosen=-1;
        for(int j=0;j<(int)candidates.size();j++){
            auto& v=candidates[j];
            if(std::any_of(anchors.begin(),anchors.end(),[&](Word w){return conflicts(w,v.w);}))continue;
            int total=v.core.size()+v.fringe.size(),extra=0;
            for(int q:v.core)extra+=!release[q];
            for(int q:v.fringe)extra+=!drop[q];
            int merit=(total-extra)*40-extra*(8+epoch%7)+rng()%65;
            if(merit>best){best=merit;chosen=j;}
        }
        if(chosen<0)break;
        auto&v=candidates[chosen];
        anchors.push_back(v.w);for(int q:v.core)release[q]=true;for(int q:v.fringe)drop[q]=true;
    }
    int random_core=5+rng()%44;
    for(int j=0;j<random_core;j++)release[rng()%f.core.size()]=true;
    Region z; z.fixed=anchors;
    for(int j=0;j<(int)held.size();j++)if(release[j])held[j]=false;
    for(int j=0;j<(int)held.size();j++)if(held[j])z.fixed.push_back(f.core[j]);
    Words noncore=anchors;
    int freeze=rng()%58;
    for(int j=0;j<(int)fringe.size();j++)if(!drop[j]&&int(rng()%100)<freeze){
        noncore.push_back(fringe[j]);z.fixed.push_back(fringe[j]);
    }
    auto fits=[&](Word x){return std::none_of(noncore.begin(),noncore.end(),[&](Word y){return conflicts(x,y);});};
    for(int j=0;j<(int)held.size();j++)if(!held[j]&&fits(f.core[j]))z.w.push_back(f.core[j]);
    for(int j=0;j<(int)f.fringe.size();j++){
        if(std::any_of(f.blocked[j].begin(),f.blocked[j].end(),[&](int v){return held[v];}))continue;
        if(fits(f.fringe[j]))z.w.push_back(f.fringe[j]);
    }
    shuffle(z.w,rng);
    int n=z.w.size();z.adj.assign(n,Set((n+63)/64));
    for(int i=0;i<n;i++){
        if(member.count(z.w[i]))z.start.push_back(i);
        for(int j=0;j<i;j++)if(!conflicts(z.w[i],z.w[j])){put(z.adj[i],j);put(z.adj[j],i);}
    }
    return z;
}
int main(int argc,char**argv){
    if(argc!=7&&argc!=8){std::cerr<<"anchored input.hex extra.hex outdir epochs repairs seed [direct]\n";return 2;}
    Words seed=read_words(argv[1]),extra=read_words(argv[2]);verify(seed);
    Family f(seed,extra);std::string out=argv[3];std::filesystem::create_directories(out);
    Generator rng(std::stoul(argv[6]));int epochs=std::stoi(argv[4]),repairs=std::stoi(argv[5]);
    Words best=seed,current=seed;std::vector<Words> elite{seed};long long nodes=0;
    for(int epoch=0;epoch<epochs;epoch++){
        if(epoch%13==0)current=elite[rng()%elite.size()];
        Region z=epoch%4==0?region(f,current,epoch,rng):anchored_region(f,current,rng,epoch);
        if(z.w.empty())continue;
        IDs ext=improve(z,repairs,rng,nodes);
        if(argc==8){
            // Retain a random part of the extension. Solve the entire remaining
            // graph toward cardinality one above the best whole codebook.
            std::vector<bool> initially(z.w.size());for(int x:ext)initially[x]=true;
            Set available=mask_for(z.w.size());IDs keep;
            int freeze=20+rng()%48;
            for(int x:ext)if(int(rng()%100)<freeze){keep.push_back(x);intersect(available,z.adj[x]);}
            IDs rem;for(int i=0;i<(int)z.w.size();i++)if(bit(available,i))rem.push_back(i);
            shuffle(rem,rng);int n=rem.size();IDs seedpart;
            std::vector<Set> graph(n,Set((n+63)/64));
            for(int i=0;i<n;i++){
                if(initially[rem[i]])seedpart.push_back(i);
                for(int j=0;j<i;j++)if(bit(z.adj[rem[i]],rem[j])){put(graph[i],j);put(graph[j],i);}
            }
            int goal=int(best.size()+1-z.fixed.size()-keep.size());
            CliqueRepair solver{graph,22000,0,goal,seedpart,{}};
            solver.solve(mask_for(n));nodes+=solver.nodes;ext=keep;
            for(int i:solver.solution)ext.push_back(rem[i]);
        }
        Words outcome=z.fixed;
        for(int i:ext)outcome.push_back(z.w[i]);std::sort(outcome.begin(),outcome.end());
        if(outcome.size()+6>=best.size())current=outcome;
        if(outcome.size()>best.size()){
            best=outcome;save(best,(out+"/best_"+std::to_string(best.size())+".hex").c_str());
            std::cout<<"epoch "<<epoch<<" new "<<best.size()<<" nodes "<<nodes<<std::endl;
        }
        if(outcome.size()+2>=best.size()&&std::find(elite.begin(),elite.end(),outcome)==elite.end()){
            if(elite.size()<64)elite.push_back(outcome);
            else{
                int idx=rng()%elite.size();
                for(int j=0;j<4;j++){int k=rng()%elite.size();if(elite[k].size()<elite[idx].size())idx=k;}
                elite[idx]=outcome;
            }
        }
        if(epoch%25==24)std::cout<<"progress "<<epoch+1<<" best "<<best.size()<<" elite "<<elite.size()<<" nodes "<<nodes<<std::endl;
    }
    save(best,(out+"/terminal.hex").c_str());
    int emitted=0;for(const auto& b:elite)if(b.size()>=best.size()-1){save(b,(out+"/elite_"+std::to_string(emitted++)+".hex").c_str());}
    std::cout<<"complete best "<<best.size()<<" elite "<<emitted<<" nodes "<<nodes<<std::endl;
}
