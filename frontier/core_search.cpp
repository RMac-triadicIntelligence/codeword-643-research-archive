// Build a free fringe against a fixed core. Each cycle first takes every
// compatible addition and then tries to replace one incumbent with two words.
#include "graph.hpp"

void climb(Walk& walk, Rng& rng) {
    for (;;) {
        while (!walk.buckets[0].empty()) {
            const auto& choices = walk.buckets[0];
            walk.force(choices[choose(rng, choices.size())]);
        }
        auto selected = walk.ids();
        std::shuffle(selected.begin(), selected.end(), rng);
        bool improved = false;
        for (int incumbent : selected) {
            Ids freed;
            for (int word : walk.g.adjacent[incumbent]) {
                if (!walk.in_code[word] && walk.count[word] == 1) freed.push_back(word);
            }
            if (freed.size() < 2) continue;
            std::shuffle(freed.begin(), freed.end(), rng);
            for (size_t i = 0; !improved && i < freed.size(); ++i) {
                for (size_t j = 0; !improved && j < i; ++j) {
                    int left = freed[i], right = freed[j];
                    if (!conflict(walk.g.words[left], walk.g.words[right])) {
                        walk.force(left);
                        walk.force(right);
                        improved = true;
                    }
                }
            }
            if (improved) break;
        }
        if (!improved) break;
    }
}

int main(int argc, char** argv) {
    if (argc != 7) {
        std::cerr << "usage: core_search CORE CANDIDATES OUTPUT RNG RESTARTS MOVES\n";
        return 2;
    }
    Words core = load(argv[1]), candidates;
    std::ifstream in(argv[2]);
    Word word;
    while (in >> std::hex >> word) candidates.push_back(word);
    if (candidates.empty()) return 2;
    for (auto x : candidates) {
        if (weight(x) != 15) return 2;
        for (auto y : core) if (conflict(x,y)) return 2;
    }

    Graph graph({}, candidates, 0);
    Walk walk(graph);
    Rng rng(std::stoul(argv[4]));
    int restarts = std::stoi(argv[5]), moves = std::stoi(argv[6]);
    Ids best;
    for (int restart = 0; restart < restarts; ++restart) {
        walk.reset(restart % 5 ? best : Ids{});
        climb(walk, rng);
        Ids recent = walk.ids();
        int local_size = recent.size();
        for (int move = 0; move < moves; ++move) {
            int perturb = choose(rng, 100);
            if (perturb < 30 && !walk.buckets[1].empty()) {
                const auto& choices = walk.buckets[1];
                walk.force(choices[choose(rng, choices.size())]);
            } else {
                int jumps = 1 + choose(rng, 4);
                while (jumps-- > 0) {
                    int x = choose(rng, graph.words.size());
                    if (!walk.in_code[x]) walk.force(x);
                }
            }
            climb(walk, rng);
            if (walk.size > static_cast<int>(best.size())) {
                best = walk.ids();
                auto result = core;
                for (int x : best) result.push_back(graph.words[x]);
                save(result, argv[3]);
                std::cout << "best=" << result.size() << " restart=" << restart
                          << " move=" << move << std::endl;
            }
            if (walk.size >= local_size || choose(rng, 100) < 6) {
                local_size = walk.size;
                recent = walk.ids();
            } else {
                walk.reset(recent);
            }
            if (move % 1000 == 999) {
                recent = best;
                local_size = best.size();
                walk.reset(best);
            }
        }
    }
}
