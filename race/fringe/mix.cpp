// Intersect several well-performing incumbents, then reopen the resulting
// subproblem over the full candidate catalog rather than the parent union.
#define FRINGE_NO_MAIN
#include "search.cpp"
struct Parent {Words w; int created=0;};
Region shared_region(const Family& f,const Words& a,const Words& b,Generator& rng,int epoch){
   std::unordered_set<Word> other(b.begin(),b.end());
   std::vector<char> locked_core(f.core.size());Words locked_fringe;
   // Vary the rigidity of the consensus; known group boundaries do not constrain replacements.
   for(Word w:a)if(other.count(w)){
      auto p=f.coreidx.find(w);
      if(p!=f.coreidx.end()){if(rng()%1000>=((epoch%8)*5))locked_core[p->second]=1;}
      else if(rng()%100>=10+(epoch%6)*9)locked_fringe.push_back(w);
   }
   Region z; z.fixed=locked_fringe;
   for(int k=0;k<(int)f.core.size();k++)if(locked_core[k])z.fixed.push_back(f.core[k]);
   auto fits=[&](Word w){for(auto y:locked_fringe)if(conflicts(w,y))return false;return true;};
   for(int k=0;k<(int)f.core.size();k++)if(!locked_core[k]&&fits(f.core[k]))z.w.push_back(f.core[k]);
   for(int k=0;k<(int)f.fringe.size();k++){bool blocked=false;for(int i:f.blocked[k])if(locked_core[i]){blocked=true;break;}if(!blocked&&fits(f.fringe[k]))z.w.push_back(f.fringe[k]);}
   shuffle(z.w,rng);std::unordered_set<Word> old(a.begin(),a.end());
   int n=z.w.size();z.adj.assign(n,Set((n+63)/64));
   for(int i=0;i<n;i++){
      if(old.count(z.w[i]))z.start.push_back(i);
      for(int j=0;j<i;j++)if(!conflicts(z.w[i],z.w[j])){put(z.adj[i],j);put(z.adj[j],i);}
   }
   if(z.start.size()+z.fixed.size()!=a.size())throw std::runtime_error("missing parent member");
   return z;
}
int main(int argc,char**argv){
   if(argc<8){std::cerr<<"mix canonical_family.hex candidate_catalog.hex outdir epochs rounds seed parent1.hex [other parents...]\n";return 2;}
   std::vector<Parent> parents;Words extra=read_words(argv[2]);Words best;
   for(int j=7;j<argc;j++){Words w=read_words(argv[j]);verify(w);std::sort(w.begin(),w.end());parents.push_back({w,0});extra.insert(extra.end(),w.begin(),w.end());if(w.size()>best.size())best=w;}
   auto base=read_words(argv[1]);Family f(base,extra);int count=std::stoi(argv[4]),rounds=std::stoi(argv[5]);
   Generator rng(std::stoul(argv[6]));std::string out=argv[3];std::filesystem::create_directories(out);long long nodes=0;
   auto parent_count=parents.size();
   for(int epoch=0;epoch<count;epoch++){
       int i=rng()%parents.size(),j=rng()%parents.size();if(epoch%7==0)i=rng()%parent_count;if(epoch%4==0)j=rng()%parent_count;
       Region z=shared_region(f,parents[i].w,parents[j].w,rng,epoch);
       if(epoch%6==0)force_pivots(z,rng,1+(rng()%5==0));
       IDs solved=improve(z,rounds,rng,nodes);Words outcome=z.fixed;for(int k:solved)outcome.push_back(z.w[k]);std::sort(outcome.begin(),outcome.end());
       if(outcome.size()>best.size()){
            best=outcome;save(best,(out+"/best_"+std::to_string(best.size())+".hex").c_str());
            std::cout<<"epoch "<<epoch<<" best "<<best.size()<<" parents "<<i<<" "<<j<<" local region "<<z.w.size()<<std::endl;
       }
       if(outcome.size()+2>=best.size()&&std::none_of(parents.begin(),parents.end(),[&](const auto& p){return p.w==outcome;})){
          if(parents.size()<100)parents.push_back({outcome,epoch});
          else {int idx=parent_count+rng()%(parents.size()-parent_count);for(int v=0;v<3;v++){int k=parent_count+rng()%(parents.size()-parent_count);if(parents[k].w.size()<parents[idx].w.size())idx=k;}parents[idx]={outcome,epoch};}
       }
       if(epoch%50==49)std::cout<<"progress "<<epoch+1<<" best "<<best.size()<<" bank "<<parents.size()<<" nodes "<<nodes<<std::endl;
   }
   save(best,(out+"/terminal.hex").c_str());std::cout<<"complete "<<best.size()<<" nodes "<<nodes<<std::endl;
}
