#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// Explore subsets of the starting code's affine span. One plateau move inserts
// a candidate and removes its current blockers. Compatible additions are free
// choices in the graph, but are included in the reported move count.
using Word = uint32_t;
using Words = std::vector<Word>;
using Ids = std::vector<int>;
using Rng = std::mt19937;
static int weight(Word word) { return std::popcount(word); }
static int choose(Rng& rng, int n) { return static_cast<int>(rng() % n); }
static bool conflict(Word a, Word b) { return weight(a ^ b) < 12; }

Words load(const char* path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("cannot open seed");
    Words code;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty() || line[0]=='$') continue;
        size_t end = 0;
        auto raw = std::stoul(line, &end, 16);
        if (raw > UINT32_MAX || end != line.find_last_not_of(" \r\t")+1)
            throw std::runtime_error("invalid hex line");
        Word word = static_cast<Word>(raw);
        if (weight(word) != 15) throw std::runtime_error("wrong weight");
        for (auto old : code) if (conflict(old, word))
            throw std::runtime_error("seed contains incompatible pair");
        code.push_back(word);
    }
    if (code.empty()) throw std::runtime_error("empty seed");
    return code;
}
void save(const Words& code, const char* path) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot open output");
    Words ordered = code;
    std::sort(ordered.begin(), ordered.end());
    for (auto a : ordered)
        out << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << a << '\n';
}
Words span_candidates(const Words& seed) {
    std::array<Word,32> basis{};
    for (auto a : seed) {
        a ^= seed[0];
        while (a) {
            int p = std::bit_width(a)-1;
            if (!basis[p]) { basis[p]=a; break; }
            a ^= basis[p];
        }
    }
    Words candidates{seed[0]};
    for (Word b : basis) if (b) {
        if (candidates.size() >= (1u<<22)) throw std::runtime_error("affine span too large");
        auto n = candidates.size();
        for (size_t i=0; i<n; ++i) candidates.push_back(candidates[i]^b);
    }
    std::erase_if(candidates, [](Word x){ return weight(x)!=15; });
    std::sort(candidates.begin(),candidates.end());
    return candidates;
}
struct Graph {
    Words words;
    std::vector<Ids> adjacent;
    Graph(const Words& seed, const Words& candidates, int blocker_limit) : words(seed) {
        Words known = seed;
        std::sort(known.begin(),known.end());
        for (auto candidate : candidates) {
            int count = 0;
            for (auto old : seed) if (conflict(candidate,old) && ++count>blocker_limit) break;
            if (count <= blocker_limit && !std::binary_search(known.begin(), known.end(), candidate))
                words.push_back(candidate);
        }
        adjacent.resize(words.size());
        for (size_t i=0; i<words.size(); ++i)
            for (size_t j=0; j<i; ++j) if (conflict(words[i],words[j])) {
                adjacent[i].push_back(j);
                adjacent[j].push_back(i);
            }
    }
};
// A vertex belongs to its blocker-count bucket only while outside the code.
struct Walk {
    const Graph& g;
    std::vector<Ids> buckets;
    Ids count, position;
    std::vector<bool> in_code;
    int size = 0;
    explicit Walk(const Graph& graph) : g(graph), buckets(graph.words.size()+1),
        count(graph.words.size()), position(graph.words.size()), in_code(graph.words.size()) {
        for (size_t i=0; i<count.size(); ++i) insert_bucket(i);
    }
    void remove_bucket(int x) {
        auto& b=buckets[count[x]];
        position[b.back()] = position[x];
        b[position[x]] = b.back();
        b.pop_back();
    }
    void insert_bucket(int x) {
        auto& b=buckets[count[x]];
        position[x]=b.size();
        b.push_back(x);
    }
    void toggle(int x, bool active) {
        if (active) remove_bucket(x);
        in_code[x]=active;
        size += active?1:-1;
        for (int y : g.adjacent[x]) {
            if (!in_code[y]) remove_bucket(y);
            count[y] += active?1:-1;
            if (!in_code[y]) insert_bucket(y);
        }
        if (!active) insert_bucket(x);
    }
    void force(int x) {
        for (int y : g.adjacent[x]) if (in_code[y]) toggle(y,false);
        toggle(x,true);
    }
    Ids ids() const {
        Ids selected;
        for (size_t i=0; i<in_code.size(); ++i) if (in_code[i]) selected.push_back(i);
        return selected;
    }
    void reset(const Ids& selected) {
        for (size_t i=0; i<in_code.size(); ++i) if (in_code[i]) toggle(i,false);
        for (int x : selected) toggle(x,true);
    }
};
