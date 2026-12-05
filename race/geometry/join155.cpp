// Build the complete semilinear orbit compatibility graph and solve maximum weight clique.
#define GLOBAL155_NO_MAIN
#include "global155.cpp"
#if defined(__AVX512VPOPCNTDQ__)
#include <immintrin.h>
#endif
struct Exact155 {
    vector<Vertex> v;vector<vector<int>> next;vector<int> picked,champ;int best=0;long long nodes=0;const char* output;
    static bool compatible(const Vertex& x,const Vertex& y){
        const Vertex *a=&x,*b=&y;if(b->words.size()>a->words.size())std::swap(a,b);
        // Move any word of a onto a->rep. This maps b onto itself.
        const Word point=a->rep;size_t k=0;
        #if defined(__AVX512VPOPCNTDQ__)
        const auto pw=_mm512_set1_epi32(point), bound=_mm512_set1_epi32(12);
        for(;k+16<=b->words.size();k+=16){
            auto block=_mm512_loadu_si512(b->words.data()+k);
            if(_mm512_cmplt_epi32_mask(_mm512_popcnt_epi32(_mm512_xor_si512(block,pw)),bound))return false;
        }
        #endif
        for(;k<b->words.size();k++)if(ones(point^b->words[k])<12)return false;return true;
    }
    void load(const char* input){
        std::ifstream in(input);Word r;int w;
        while(in>>std::hex>>r>>std::dec>>w){
            Vertex a{r,w,{}};Word z=r;
            for(int j=0;j<w;j++){for(int k=0;k<31;k++){a.words.push_back(z);z=shift(z);}z=square(z);}
            verify(a.words);v.push_back(std::move(a));
        }
        // Put large groups first so small vertices appear last in intersections.
        std::stable_sort(v.begin(),v.end(),[](const auto&a,const auto&b){return a.weight>b.weight;});
        next.resize(v.size());
    }
    void build(){
        const int n=v.size();long long ss=0,sl=0,ll=0;
        #pragma omp parallel for schedule(dynamic,8) reduction(+:ss,sl,ll)
        for(int i=0;i<n;i++){
            for(int j=i+1;j<n;j++)if(compatible(v[i],v[j])){
                next[i].push_back(j);
                if(v[i].weight==1)ss++;else if(v[j].weight==1)sl++;else ll++;
            }
        }
        std::cout<<"edges small-small "<<ss<<" small-large "<<sl<<" large-large "<<ll<<std::endl;
    }
    void improve(int score){
        if(score<=best)return;best=score;champ=picked;Words witness;
        for(int i:champ)witness.insert(witness.end(),v[i].words.begin(),v[i].words.end());
        save(witness,output);std::cout<<"verified score "<<witness.size()<<" orbit reps";
        for(int i:champ)std::cout<<" "<<std::hex<<v[i].rep;
        std::cout<<std::dec<<std::endl;
    }
    void recurse(const vector<int>& cand,int score){
        ++nodes;improve(score);int weight=0;for(int x:cand)weight+=v[x].weight;
        for(size_t pos=0;pos<cand.size()&&score+weight>best;++pos){
            int u=cand[pos];weight-=v[u].weight;
            vector<int> common;
            std::set_intersection(cand.begin()+pos+1,cand.end(),next[u].begin(),next[u].end(),std::back_inserter(common));
            picked.push_back(u);recurse(common,score+v[u].weight);picked.pop_back();
        }
    }
    void run(){
        for(int i=0;i<(int)v.size();i++){picked={i};recurse(next[i],v[i].weight);}
        std::cout<<"maximum units "<<best<<" words "<<best*31<<" search calls "<<nodes<<std::endl;
    }
};
int main(int argc,char** argv){
    if(argc!=3)return 2;Exact155 s;s.output=argv[2];s.load(argv[1]);s.build();s.run();return 0;
}
