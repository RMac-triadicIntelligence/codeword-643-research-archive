#include "graph.hpp"

int main(int argc, char** argv) {
    if (argc!=8) {
        std::cerr << "usage: frontier SEED.hex OUT.hex RNG_SEED PHASES RESTARTS MOVES BLOCKER_LIMIT\n";
        return 2;
    }
    try {
        auto best=load(argv[1]);
        auto candidates=span_candidates(best);
        Rng rng(std::stoul(argv[3]));
        int phases=std::stoi(argv[4]), restarts=std::stoi(argv[5]), moves=std::stoi(argv[6]);
        int blocker_limit=std::stoi(argv[7]);
        uint64_t actual=0;
        save(best,argv[2]);
        std::cout<<"start="<<best.size()<<" affinity_weight15="<<candidates.size()<<"\n";
        for (int phase=0; phase<phases; ++phase) {
            Graph graph(best,candidates,blocker_limit);
            Ids elite;
            for (size_t i=0; i<best.size(); ++i) elite.push_back(i);
            Walk walk(graph);
            std::cout<<"phase="<<phase<<" pool="<<graph.words.size()<<std::endl;
            for (int r=0; r<restarts; ++r) {
                walk.reset(elite);
                for (int s=0; s<moves; ++s) {
                    int bucket=0;
                    if (walk.buckets[0].empty()) {
                        int draw=choose(rng,100);
                        bucket=(draw<78)?1:(draw<97?2:3);
                        while (bucket>0 && walk.buckets[bucket].empty()) --bucket;
                        if (bucket==0) break;
                    }
                    auto& choices=walk.buckets[bucket];
                    int x=choices[choose(rng,choices.size())];
                    walk.force(x);
                    ++actual;
                    if (walk.size>static_cast<int>(elite.size())) {
                        elite=walk.ids(); best.clear();
                        for (int i : elite) best.push_back(graph.words[i]);
                        save(best,argv[2]);
                        std::cout<<"best="<<best.size()<<" phase="<<phase<<" restart="<<r<<" move="<<s<<" total="<<actual<<std::endl;
                    }
                }
            }
        }
        std::cout<<"final="<<best.size()<<" total_moves="<<actual<<std::endl;
    } catch (const std::exception& exc) { std::cerr<<exc.what()<<"\n";return 1; }
}
