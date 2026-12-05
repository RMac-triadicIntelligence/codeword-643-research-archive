// Full candidate graph with exactly the 562 unchanged Stone core words fixed.
// Any candidate compatible with those 562 is in the full 532-core catalog.
#define FRINGE_NO_MAIN
#include "../fringe/search.cpp"
int main(int argc,char** argv){
 if(argc!=6 && argc!=7)return 1;
 Words core=read_words(argv[1]),book=read_words(argv[2]),cat=read_words(argv[3]),fixed,opts;
 std::unordered_set<Word> incumbent(book.begin(),book.end());
 for(auto w:core)if(incumbent.count(w))fixed.push_back(w);
 for(auto w:cat)if(std::none_of(fixed.begin(),fixed.end(),[&](Word x){return conflicts(w,x);}))opts.push_back(w);
 if(argc==7){std::ofstream f(argv[6]);for(Word w:opts)f<<std::uppercase<<std::hex<<std::setw(8)<<std::setfill('0')<<w<<'\n';}
 Generator rng(8451);shuffle(opts,rng);
 std::vector<Set> adj(opts.size(),Set((opts.size()+63)/64));
 IDs seed;for(int j=0;j<(int)opts.size();++j){
  if(incumbent.count(opts[j]))seed.push_back(j);
  for(int k=0;k<j;++k)if(!conflicts(opts[j],opts[k])){put(adj[j],k);put(adj[k],j);}
 }
 if(seed.size()+fixed.size()!=book.size())return 2;
 std::cout<<"fixed "<<fixed.size()<<" complete free set "<<opts.size()<<" incumbent extension "<<seed.size()<<std::endl;
 int cap=std::stoi(argv[4]);
 CliqueRepair solver{adj,cap,0,(int)seed.size()+1,seed,{}};
 solver.solve(mask_for(opts.size()));
 Words result=fixed;for(auto i:solver.solution)result.push_back(opts[i]);save(result,argv[5]);
 std::cout<<"verified size "<<result.size()<<" nodes "<<solver.nodes<<" capped "<<(solver.nodes>cap)<<std::endl;
}
