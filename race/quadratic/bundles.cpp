// Search weight-15 slices of unions of second-order Reed-Muller function classes on F2^5.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>
using W=uint32_t;
using namespace std;
int wt(W x){return __builtin_popcount(x);}
W table(int a,int b){W t=0;for(int i=0;i<32;i++)if(((i>>a)&1)&&((i>>b)&1))t|=W(1)<<i;return t;}
int main(int argc,char**argv){
 if(argc!=6)return 2;
 ifstream f(argv[1]);vector<W> input;W x;while(f>>hex>>x)input.push_back(x);
 uint32_t shift=stoul(argv[2],nullptr,16);if(!shift)shift=input[0];
 vector<W> lin{0,~W(0)},q{0};for(int i=0;i<5;i++){int n=lin.size();for(int j=0;j<n;j++)lin.push_back(lin[j]^table(i,i));}
 for(int i=0;i<5;i++)for(int j=0;j<i;j++){int n=q.size();for(int k=0;k<n;k++)q.push_back(q[k]^table(i,j));}
 vector<vector<W>> words(1024);vector<int> w(1024),known;
 for(int i=0;i<1024;i++){int count=0;for(W a:lin){W z=shift^q[i]^a;
 if(wt(z)==15){words[i].push_back(z);count+=find(input.begin(),input.end(),z)!=input.end();}}
 w[i]=words[i].size();if(count>0&&count==w[i])known.push_back(i);}
 vector<int> delta; vector<vector<short>> adj(1024);
 for(int j=1;j<1024;j++)if(any_of(lin.begin(),lin.end(),[&](W a){return wt(a^q[j])<12;}))delta.push_back(j);
 for(int i=0;i<1024;i++)for(int d:delta){int j=i^d;if(j<=i)continue;
 bool bad=false;for(W a:words[i]){for(W b:words[j])if(wt(a^b)<12){bad=true;break;}if(bad)break;}
 if(bad){adj[i].push_back(j);adj[j].push_back(i);}}
 int edges=0;for(auto &v:adj)edges+=v.size();cout<<"shift "<<hex<<shift<<dec<<" bad differences "<<delta.size()<<" bad pairs "<<edges/2<<" incumbent bundles "<<known.size()<<" histogram ";
 for(int j=0;j<65;j++){int n=count(w.begin(),w.end(),j);if(n)cout<<j<<"/"<<n<<" ";}cout<<endl;
 mt19937 rng(stoul(argv[4]));vector<int> bestList;int best=0,iterations=stoi(argv[3]);auto save=[&](vector<char>&in,int score){
 if(score<=best)return;best=score;bestList.clear();vector<W> book;
 for(int v=0;v<1024;v++)if(in[v]){bestList.push_back(v);book.insert(book.end(),words[v].begin(),words[v].end());}
 sort(book.begin(),book.end());for(int i=0;i<int(book.size());i++)for(int j=0;j<i;j++)if(wt(book[i]^book[j])<12)abort();
 if(best>=565){ofstream o(string(argv[5])+".hex");for(W z:book)o<<hex<<uppercase<<setfill('0')<<setw(8)<<z<<'\n';}
 if(best>=545)cout<<"score "<<best<<" classes "<<bestList.size()<<endl;};
 vector<char> in(1024,0);vector<int> cost(1024),num(1024);int score=0;auto flip=[&](int v){int sign=in[v]?-1:1;in[v]=!in[v];score+=sign*w[v];for(int t:adj[v]){cost[t]+=sign*w[v];num[t]+=sign;}};
 auto start=[&](const vector<int>& s){fill(in.begin(),in.end(),0);fill(cost.begin(),cost.end(),0);fill(num.begin(),num.end(),0);score=0;for(int v:s)if(!num[v])flip(v);};
 start(known);save(in,score);
 for(int k=0;k<iterations;k++){
 if(k%2500==0){if(k%10000==0)start(known);else start(bestList);}
 if(k%127==0){int take=2+rng()%14;vector<int> live;for(int i=0;i<1024;i++)if(in[i])live.push_back(i);shuffle(live.begin(),live.end(),rng);for(int i=0;i<min((int)live.size(),take);i++)flip(live[i]);}
 int j=-1; double val=-1e9;double penalty=0.62+(rng()%140)*0.01;int noise=4+rng()%15;if(k%31==0)noise=40;
 for(int i=0;i<1024;i++)if(!in[i]&&w[i]){double v=w[i]-penalty*cost[i]+(rng()%noise);if(v>val){val=v;j=i;}}
 if(j<0)break;for(auto n:adj[j])if(in[n])flip(n);flip(j);
 // Greedily saturate in randomized cyclic order, preferring near-best available classes.
 for(;;){int b=-1,s=-1;int u=rng()%1024;for(int i=0;i<1024;i++){int v=(u+i)%1024;if(!in[v]&&!num[v]&&w[v]&&w[v]>s){s=w[v];b=v;}}if(b<0)break;flip(b);}
 save(in,score);}
 cout<<"finished "<<iterations<<" best "<<best<<endl;
}
