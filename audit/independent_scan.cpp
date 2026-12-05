// Direct exhaustive search using intersections with the supplied 640-word book.
// Build: c++ -O3 -std=c++17 -march=native [-fopenmp] audit/independent_scan.cpp -o /tmp/independent_scan
// Run: /tmp/independent_scan data/seed640.hex 7 /tmp/independent.tsv
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(__AVX512VPOPCNTDQ__)
#include <immintrin.h>
#endif

using Word = std::uint32_t;

static int weight(Word x) { return __builtin_popcount(x); }

static int count_blockers(Word candidate, const std::vector<Word>& seed, int limit) {
    // Both words have weight 15. A distance below 12 means an intersection of 10 or more.
    int n = 0;
    size_t j = 0;
#if defined(__AVX512VPOPCNTDQ__)
    const auto q = _mm512_set1_epi32(static_cast<int>(candidate));
    const auto nine = _mm512_set1_epi32(9);
    for (; j + 16 <= seed.size(); j += 16) {
        const auto words = _mm512_loadu_si512(seed.data() + j);
        const auto overlaps = _mm512_popcnt_epi32(_mm512_and_si512(q, words));
        const auto blocked = _mm512_cmpgt_epi32_mask(overlaps, nine);
        n += __builtin_popcount(blocked);
        if (n > limit) return n;
    }
#endif
    for (; j < seed.size(); ++j) {
        if (weight(candidate & seed[j]) >= 10 && ++n > limit) break;
    }
    return n;
}

struct PrefixResult {
    std::uint64_t visited = 0;
    std::vector<Word> retained;
};

int main(int argc, char** argv) {
    if (argc != 4) throw std::runtime_error("usage: scan book.hex blocker_limit retained.tsv");
    const int limit = std::stoi(argv[2]);
    if (limit < 0 || limit > 15) throw std::runtime_error("unsupported blocker limit");
    std::ifstream input(argv[1]);
    std::ofstream output(argv[3]);
    if (!input || !output) throw std::runtime_error("input/output open failed");
    std::vector<Word> seed;
    for (std::string token; input >> token;) {
        if (token.size() != 8 || token.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
            throw std::runtime_error("expected 8-digit hexadecimal codeword");
        auto x = static_cast<Word>(std::stoul(token, nullptr, 16));
        if (weight(x) != 15) throw std::runtime_error("wrong seed weight");
        for (auto y : seed) if (weight(x & y) >= 10) throw std::runtime_error("invalid seed pair");
        seed.push_back(x);
    }
    if (seed.size() != 640) throw std::runtime_error("expected 640 words");
    std::set<Word> old(seed.begin(), seed.end());
    std::array<PrefixResult, 256> results;
    #pragma omp parallel for schedule(dynamic,1)
    for (unsigned prefix = 0; prefix < 256; ++prefix) {
        auto& result = results[prefix];
        int suffix_weight = 15 - weight(prefix);
        Word suffix = (Word(1) << suffix_weight) - 1;
        while (suffix < (Word(1) << 24)) {
            const Word candidate = (Word(prefix) << 24) | suffix;
            ++result.visited;
            if (count_blockers(candidate, seed, limit) <= limit) result.retained.push_back(candidate);
            // Next 24-bit combination in numeric order (Gosper's recurrence).
            const Word low = suffix & (Word(0) - suffix);
            const Word next = suffix + low;
            suffix = next | ((suffix ^ next) >> (__builtin_ctz(low) + 2));
        }
    }
    std::uint64_t total = 0;
    std::vector<std::uint64_t> counts(limit + 1);
    for (const auto& result : results) {
        total += result.visited;
        for (auto x : result.retained) {
            if (old.count(x)) continue; // Only possible new words are reported.
            int n = 0;
            output << std::hex << std::uppercase << std::setfill('0') << std::setw(8) << x;
            for (auto y : seed) if (weight(x & y) >= 10) {
                ++n;
                output << " " << std::hex << std::setw(8) << y;
            }
            if (n > limit) throw std::runtime_error("vector/scalar disagreement");
            ++counts[n];
            output << '\n';
        }
    }
    if (total != 565722720ULL) throw std::runtime_error("incorrect universe cardinality");
    if (!output) throw std::runtime_error("write failed");
    std::cout << "weight-15 candidates visited: " << total << '\n' << "seed words: " << seed.size() << '\n';
    for (int i = 0; i <= limit; ++i) std::cout << "new words with " << i << " blockers: " << counts[i] << '\n';
}
