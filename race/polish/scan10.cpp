// Exact scan of all length-32, weight-15 words within ten blockers of a given codebook.
// Build: c++ -O3 -std=c++17 -fopenmp scan.cpp -o scan  (OpenMP is optional).
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <iomanip>
using Word = uint32_t;
using Mask = uint64_t;

static int weight(Word x) { return __builtin_popcount(x); }

static std::vector<Word> load(const char* path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("cannot open input");
    std::vector<Word> words;
    for (std::string token; file >> token;) {
        if (token == "$BASE=16") continue;
        if (token.size() > 8 || token.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
            throw std::runtime_error("invalid hex word");
        auto word = static_cast<Word>(std::stoul(token, nullptr, 16));
        if (weight(word) != 15) throw std::runtime_error("incorrect word weight");
        for (Word old : words) if (weight(word ^ old) < 12) throw std::runtime_error("invalid seed");
        words.push_back(word);
    }
    if (words.empty()) throw std::runtime_error("empty seed");
    return words;
}

int main(int argc, char** argv) {
    if (argc != 3) { std::cerr << "usage: scan seed.hex near.tsv\n"; return 1; }
    const auto seed = load(argv[1]);
    std::array<std::vector<Word>, 17> halves;
    for (Word half = 0; half < (1u << 16); ++half) halves[weight(half)].push_back(half);
    std::ofstream out(argv[2]);
    if (!out) throw std::runtime_error("cannot open output");
    out << "word\tblockers (hex, including self for seed words)\n";
    uint64_t visited = 0;
    std::array<uint64_t, 11> counts{};
    for (int lowWeight = 0; lowWeight <= 15; ++lowWeight) {
        const auto& lows = halves[lowWeight];
        const auto& highs = halves[15-lowWeight];
        const size_t chunks = (lows.size() + 63) / 64;
        // covers[(word * 11 + r) * chunks + b] covers low halves within distance r.
        std::vector<Mask> covers(seed.size() * 11 * chunks, 0);
        for (size_t j = 0; j < seed.size(); ++j) {
            auto* base = covers.data() + j * 11 * chunks;
            for (size_t k = 0; k < lows.size(); ++k) {
                int d = weight(lows[k] ^ (seed[j] & 0xffff));
                if (d <= 10) base[d * chunks + k / 64] |= Mask(1) << (k % 64);
            }
            for (int r = 1; r <= 10; ++r)
                for (size_t b = 0; b < chunks; ++b)
                    base[r * chunks + b] |= base[(r-1) * chunks + b];
        }
        std::vector<std::vector<Word>> candidates(highs.size());
        #pragma omp parallel for schedule(static)
        for (int h = 0; h < static_cast<int>(highs.size()); ++h) {
            Word high = highs[h];
            // Bit-sliced count, with permanent overflow at 16; select counts zero through ten.
            std::vector<Mask> one(chunks), two(chunks), four(chunks), eight(chunks), overflow(chunks);
            for (size_t j = 0; j < seed.size(); ++j) {
                int radius = 10 - weight(high ^ (seed[j] >> 16));
                if (radius < 0) continue;
                const auto* row = covers.data() + (j * 11 + radius) * chunks;
                for (size_t b = 0; b < chunks; ++b) {
                    Mask hit = row[b], c1 = one[b] & hit, c2 = two[b] & c1;
                    Mask c3=four[b]&c2; overflow[b] |= eight[b] & c3; eight[b]^=c3;
                    four[b] ^= c2;
                    two[b] ^= c1;
                    one[b] ^= hit;
                }
            }
            for (size_t b = 0; b < chunks; ++b) {
                Mask survivors = ~overflow[b] & ~(eight[b] & (four[b] | (two[b] & one[b])));
                while (survivors) {
                    int bit = __builtin_ctzll(survivors);
                    size_t k = b * 64 + bit;
                    if (k < lows.size()) candidates[h].push_back((high << 16) | lows[k]);
                    survivors &= survivors-1;
                }
            }
        }
        for (const auto& part : candidates) for (Word word : part) {
            std::vector<Word> blockers;
            for (Word old : seed) if (weight(old ^ word) < 12) blockers.push_back(old);
            if (blockers.size() >= counts.size()) throw std::runtime_error("counter disagreement");
            ++counts[blockers.size()];
            out << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << word << '\t';
            for (auto old : blockers) out << std::setw(8) << std::setfill('0') << old << ' ';
            out << '\n';
        }
        visited += uint64_t(lows.size()) * highs.size();
        std::cerr << "low_weight " << lowWeight << ", cumulative " << visited << '\n';
    }
    if (visited != 565722720) throw std::runtime_error("incomplete universe");
    if (!out.good()) throw std::runtime_error("write failed");
    std::cout << "visited " << visited << "\nblockers count_including_seed\n";
    for (size_t n = 0; n < counts.size(); ++n) std::cout << n << ' ' << counts[n] << '\n';
}
