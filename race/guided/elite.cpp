// Consensus neighborhoods: retain common parts of high-quality parents, then
// admit all structured candidates allowed by that fixed part (including
// candidates never seen in any supplied parent). Optimize the reopened graph.
#define main historical_search_entry
#include "original.cpp"
#undef main
#include <numeric>
#include <string>
#include <unordered_map>
#include <set>

struct Item {Word x;std::vector<int> blockers;};
int main(int argc,char**argv){
 if(argc<7){std::cerr<<"usage: elite BASE PREFIX EPOCHS RNG CATALOG-or-- DONOR...\n";return 2;}
 const Words base=read_words(argv[1]);verify(base);
 Words pool=build_pool(base).words;
 if(std::string(argv[5])!="-"){auto extra=read_words(argv[5]);pool.insert(pool.end(),extra.begin(),extra.end());}
 std::vector<std::vector<int>> diffs;
 std::vector<Words> donors;
 for(int a=6;a<argc;++a){
  auto d=read_words(argv[a]);verify(d);std::unordered_set<Word> set(d.begin(),d.end());std::vector<int> diff;
  for(int i=0;i<(int)base.size();++i)if(!set.count(base[i]))diff.push_back(i);
  if(!diff.empty()&&diff.size()<=125){diffs.push_back(diff);donors.push_back(d);pool.insert(pool.end(),d.begin(),d.end());}
 }
 std::sort(pool.begin(),pool.end());pool.erase(std::unique(pool.begin(),pool.end()),pool.end());
 std::vector<Item> items;std::vector<int> low;
 for(auto x:pool){
  Item a{x,{}};for(int j=0;j<(int)base.size();++j)if(conflicts(x,base[j]))a.blockers.push_back(j);
  if(a.blockers.size()<=12){if(a.blockers.size()<=5)low.push_back(items.size());items.push_back(std::move(a));}
 }
 Generator g(std::stoul(argv[4]));int best=base.size();Words bestbook=base;
 int solved=0, capped=0, skipped=0; long long nodes=0;std::vector<int> last;
 for(int epoch=0;epoch<std::stoi(argv[3]);++epoch){
  std::vector<char> open(base.size());std::vector<int> opened;
  auto release=[&](int id){if(!open[id]){open[id]=1;opened.push_back(id);}};
  if(!last.empty()&&g()%5==0){auto copy=last;shuffle(copy,g);copy.resize(copy.size()*(50+g()%51)/100);for(int i:copy)release(i);}
  int parents=1+g()%4;
  for(int t=0;t<parents && !diffs.empty();++t){
   auto d=diffs[g()%diffs.size()];shuffle(d,g);
   if(epoch%4 && d.size()>12)d.resize(7+g()%(d.size()-6));
   for(int i:d)release(i);
  }
  int target=std::min(115, (int)opened.size()+3+(int)(g()%42));
  if(opened.size()>100){shuffle(opened,g);for(int i:opened)open[i]=0;opened.resize(60+g()%36);for(int i:opened)open[i]=1;}
  for(int j=0;(int)opened.size()<target && j<500;++j){
    int bestid=-1,bs=1000;
    for(int trial=0;trial<15;++trial){
     int id=low[g()%low.size()],old=0;for(int b:items[id].blockers)old+=open[b];
     int extra=items[id].blockers.size()-old;
     if(extra==0||items[id].blockers.size()==1)continue;
     int sc=8*extra-3*old+g()%36;
     if(sc<bs){bs=sc;bestid=id;}
    }
    if(bestid>=0)for(int b:items[bestid].blockers)release(b);
  }
  Words active; std::vector<int> native;
  std::unordered_set<Word> original(base.begin(),base.end());
  for(auto const& a:items){bool fits=true;for(int b:a.blockers)if(!open[b]){fits=false;break;}
    if(fits){if(original.count(a.x))native.push_back(active.size());active.push_back(a.x);}
  }
  int n=active.size();if(n>340 || n<=int(opened.size())){++skipped;continue;}
  std::vector<std::vector<unsigned char>> ok(n,std::vector<unsigned char>(n));
  for(int i=0;i<n;++i)for(int j=0;j<i;++j)ok[i][j]=ok[j][i]=!conflicts(active[i],active[j]);
  int locked=base.size()-opened.size(), need=best+1-locked;
  std::vector<int> order(n),degrees(n);std::iota(order.begin(),order.end(),0);
  for(int i=0;i<n;++i)degrees[i]=std::accumulate(ok[i].begin(),ok[i].end(),0);
  shuffle(order,g);if(epoch%3)std::stable_sort(order.begin(),order.end(),[&](int a,int b){return degrees[a]<degrees[b];});
  int cap=epoch%17?6500:45000;
  Clique exact{ok,0,cap,need,native,{}};
  exact.descend(std::move(order));nodes+=exact.nodes;
  if(exact.nodes>cap)++capped;else ++solved;
  if(locked+(int)exact.best.size()>best){
    best=locked+exact.best.size();bestbook.clear();for(int i=0;i<(int)base.size();++i)if(!open[i])bestbook.push_back(base[i]);for(int j:exact.best)bestbook.push_back(active[j]);verify(bestbook);
    save(bestbook,(std::string(argv[2])+"_"+std::to_string(best)+".hex").c_str());last=opened;
    std::cout<<"improvement "<<best<<" epoch "<<epoch<<" opened "<<opened.size()<<" options "<<n<<std::endl;
  }
  if(epoch%500==499)std::cout<<"epoch "<<epoch+1<<" best "<<best<<" exhausted_or_hit "<<solved<<" capped "<<capped<<" skipped "<<skipped<<std::endl;
 }
 save(bestbook,(std::string(argv[2])+".hex").c_str());std::cout<<"complete best "<<best<<" nodes "<<nodes<<" exhausted_or_hit "<<solved<<" capped "<<capped<<" skipped "<<skipped<<std::endl;
}
