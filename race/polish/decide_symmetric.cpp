// Independent positive-exchange decision engine. The input is independent_scan output.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <stdexcept>
#include <string>
#include <vector>

static uint32_t rotate_word(uint32_t x) {
    return (x & 0xc0000000u) | ((x & 0xffffffu)<<6) | ((x & 0x3fffffffu)>>24);
}
static bool least_orientation(uint32_t word){
    uint32_t x=word;
    for(int k=1;k<5;k++){
        x=rotate_word(x);
        if(x<word)return false;
    }
    return true;
}
struct Candidate {
    uint32_t word;
    std::vector<uint32_t> raw;
    std::vector<int> blocks;
    std::array<std::uint64_t,11> block_mask{};
};

class Search {
    const int budget;
    const std::vector<Candidate>& words;
    std::vector<std::vector<int>> by_block;
    std::vector<char> active;
    std::vector<int> chosen, degree, used;
    unsigned long long nodes = 0;
    std::unordered_map<std::uint64_t,std::vector<int>> partners;

    const std::vector<int>& partners_for(int b) {
        int anchor = -1;
        for (int id : chosen) {
            const auto& support = words[id].blocks;
            if (std::binary_search(support.begin(),support.end(),b)) { anchor=id; break; }
        }
        if (anchor < 0) throw std::runtime_error("missing blocker anchor");
        const auto key = (std::uint64_t(anchor) << 32) | std::uint32_t(b);
        auto item = partners.find(key);
        if (item != partners.end()) return item->second;
        std::vector<int> eligible;
        for (int id : by_block[b]) if (pair_fits(anchor,id)) eligible.push_back(id);
        return partners.emplace(key,std::move(eligible)).first->second;
    }

    bool fits(int id) const {
        int count = static_cast<int>(used.size());
        for (int b : words[id].blocks) if (!degree[b] && ++count > budget) return false;
        for (int j : chosen) if (__builtin_popcount(words[id].word ^ words[j].word) < 12) return false;
        return true;
    }

    bool pair_fits(int x, int y) const {
        if (x == y || __builtin_popcount(words[x].word ^ words[y].word) < 12) return false;
        const auto& a = words[x].blocks;
        const auto& b = words[y].blocks;
        if (int(a.size() + b.size()) <= budget) return true;
        int allowed_extra = budget - static_cast<int>(a.size());
        const auto& mask = words[x].block_mask;
        for (int i : b) {
            if (!(mask[i / 64] & (std::uint64_t(1) << (i % 64))) && --allowed_extra < 0)
                return false;
        }
        return true;
    }

    void push(int id) {
        chosen.push_back(id);
        for (int b : words[id].blocks) {
            if (degree[b]++ == 0) used.push_back(b);
        }
    }
    void pop(int id, std::size_t old_size) {
        for (int b : words[id].blocks) --degree[b];
        used.resize(old_size);
        chosen.pop_back();
    }
    bool dfs(int first) {
        ++nodes;
        if (chosen.size() > used.size()) return true;
        std::vector<int> options;
        bool deficit = false;
        for (int b : used) if (degree[b] == 1) {
            std::vector<int> available;
            for (int id : partners_for(b)) {
                if (id > first && fits(id)) available.push_back(id);
            }
            if (available.empty()) return false;
            if (!deficit || available.size() < options.size()) options.swap(available);
            deficit = true;
        }
        if (!deficit) {
            // A minimal gain is connected by shared blockers; a proper partial solution
            // must touch a remaining member of that gain at some already-used blocker.
            for (int b : used) for (int id : partners_for(b)) {
                if (id > first && fits(id)) options.push_back(id);
            }
            std::sort(options.begin(), options.end());
            options.erase(std::unique(options.begin(), options.end()), options.end());
        }
        const auto saved = used.size();
        for (int id : options) {
            push(id);
            if (dfs(first)) return true;
            pop(id, saved);
        }
        return false;
    }

public:
    Search(int k, const std::vector<Candidate>& w, const std::vector<std::vector<int>>& ix)
        : budget(k), words(w), by_block(ix), active(w.size()), degree(ix.size()) {}

    void run() {
        for (std::size_t i = 0; i < words.size(); ++i) active[i] = int(words[i].blocks.size()) <= budget;
        auto compact_index = [&]() {
            for (auto& ids : by_block)
                ids.erase(std::remove_if(ids.begin(),ids.end(),[&](int i){return !active[i];}),ids.end());
        };
        compact_index();
        std::vector<std::size_t> rounds;
        while (true) {
            std::vector<int> removals;
            for (int i = 0; i < int(words.size()); ++i) if (active[i]) {
                for (int b : words[i].blocks) {
                    bool found = false;
                    for (int j : by_block[b]) if (active[j] && pair_fits(i,j)) {found = true; break;}
                    if (!found) { removals.push_back(i); break; }
                }
            }
            if (removals.empty()) break;
            for (int i : removals) active[i] = 0;
            rounds.push_back(removals.size());
            compact_index();
        }
        bool gain = false;
        for (int i = 0; i < int(words.size()); ++i) if (active[i] && least_orientation(words[i].word)) {
            push(i);
            if (dfs(i)) {gain = true; break;}
            pop(i, 0);
        }
        std::cout << "limit " << budget << " | pruned per round";
        for (auto n : rounds) std::cout << ' ' << n;
        std::cout << " | retained " << std::count(active.begin(), active.end(), char(1))
                  << " | dfs states " << nodes << " | gain " << (gain ? "YES" : "NO") << '\n';
        if (gain) {
            std::cout << " additions";
            for (int i : chosen) std::cout << ' ' << std::hex << words[i].word;
            std::cout << std::dec << '\n';
        }
    }
};

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) throw std::runtime_error("usage: minimal_trades new-words-with-blockers.tsv maximum-limit [minimum-limit]");
    std::ifstream in(argv[1]);
    if (!in) throw std::runtime_error("cannot open input");
    int limit = std::stoi(argv[2]);
    if (limit < 1 || limit > 12) throw std::runtime_error("limit out of range");
    std::vector<Candidate> words;
    std::vector<uint32_t> old;
    for (std::string line; std::getline(in,line);) {
        std::istringstream s(line);
        Candidate w{};
        if (!(s >> std::hex >> w.word)) throw std::runtime_error("bad candidate");
        for (uint32_t b; s >> std::hex >> b;) w.raw.push_back(b);
        if (w.raw.size() > std::size_t(limit)) continue;
        old.insert(old.end(), w.raw.begin(), w.raw.end());
        words.push_back(std::move(w));
    }
    std::sort(old.begin(),old.end());
    old.erase(std::unique(old.begin(),old.end()),old.end());
    // Ascending support size makes pair viability witnesses cheap to find.
    std::sort(words.begin(),words.end(),[](const auto& a,const auto& b){
        if (a.raw.size() != b.raw.size()) return a.raw.size() < b.raw.size();
        return a.word < b.word;
    });
    if (old.size() > 704) throw std::runtime_error("expected at most 704 distinct blockers");
    std::vector<std::vector<int>> ix(old.size());
    for (std::size_t i = 0; i < words.size(); ++i) {
        for (auto x : words[i].raw) {
            int b = std::lower_bound(old.begin(),old.end(),x)-old.begin();
            words[i].blocks.push_back(b);
            words[i].block_mask[b / 64] |= std::uint64_t(1) << (b % 64);
            ix[b].push_back(static_cast<int>(i));
        }
        std::sort(words[i].blocks.begin(),words[i].blocks.end());
    }
    // Verify the entire input and blocker relation before quotienting the root choice.
    std::unordered_map<uint32_t,int> lookup;
    for (int i=0;i<int(words.size());i++)lookup[words[i].word]=i;
    for (const Candidate& c: words) {
        auto image=lookup.find(rotate_word(c.word));
        if(image==lookup.end()) throw std::runtime_error("rotation does not preserve words");
        std::vector<uint32_t> blocked;
        for (auto b : c.raw) blocked.push_back(rotate_word(b));
        std::sort(blocked.begin(),blocked.end());
        auto other=words[image->second].raw;
        std::sort(other.begin(),other.end());
        if(blocked!=other)throw std::runtime_error("rotation does not preserve blockers");
    }
    // Rotate a putative gain to minimize its least ordered word. That word is
    // the least member of its own orbit because rotation preserves support size.
    int first = (argc == 4) ? std::stoi(argv[3]) : 1;
    if (first < 1 || first > limit) throw std::runtime_error("minimum limit out of range");
    for (int k = first; k <= limit; ++k) Search(k,words,ix).run();
}
