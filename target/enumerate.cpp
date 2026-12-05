// Construct the affine span of a binary code. Save the nonmembers of weight
// 15 with at most six blockers, identified by zero-based input position.
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "usage: enumerate INPUT.hex NEAR.csv ENUMERATION.json\n";
        return 1;
    }
    std::ifstream input(argv[1]);
    std::ofstream records(argv[2]), summary(argv[3]);
    std::vector<uint32_t> seed;
    std::string token;
    while (input >> token) {
        if (token.size() != 8 || token.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos)
            return 2;
        auto word = static_cast<uint32_t>(std::stoul(token, nullptr, 16));
        if (std::popcount(word) != 15) return 2;
        seed.push_back(word);
    }
    std::set<uint32_t> in_seed(seed.begin(), seed.end());
    if (seed.empty() || in_seed.size() != seed.size() || !records || !summary) return 2;
    for (size_t i = 0; i < seed.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            if (std::popcount(seed[i] ^ seed[j]) < 12) return 2;
    std::array<uint32_t,32> pivots{};
    std::vector<uint32_t> basis;
    for (auto word : seed) {
        uint32_t difference = word ^ seed.front();
        while (difference) {
            int bit = 31 - std::countl_zero(difference);
            if (!pivots[bit]) {
                pivots[bit] = difference;
                basis.push_back(difference);
                break;
            }
            difference ^= pivots[bit];
        }
    }
    if (basis.size() > 22) { std::cerr << "affine rank exceeds the protocol cap\n"; return 3; }
    uint32_t point = seed.front();
    std::vector<unsigned> histogram(seed.size()+1);
    uint32_t points = uint32_t(1) << basis.size();
    unsigned weight15 = 0, retained = 0;
    records << "word,blockers\n";
    for (uint32_t i = 0; i < points; ++i) {
        if (i) point ^= basis[std::countr_zero(i)];
        if (std::popcount(point) != 15) continue;
        ++weight15;
        if (in_seed.count(point)) continue;
        size_t blocked = 0;
        std::array<unsigned,6> members{};
        for (size_t j = 0; j < seed.size(); ++j) {
            if (std::popcount(point ^ seed[j]) < 12) {
                if (blocked < members.size()) members[blocked] = static_cast<unsigned>(j);
                ++blocked;
            }
        }
        ++histogram[blocked];
        if (blocked > members.size()) continue;
        ++retained;
        records << std::hex << std::setw(8) << std::setfill('0') << std::uppercase << point << std::dec;
        records << ',';
        for (size_t j = 0; j < blocked; ++j) {
            if (j) records << ' ';
            records << members[j];
        }
        records << '\n';
    }
    summary << "{\"rank\":" << basis.size() << ",\"points\":" << points << ",\"weight15\":" << weight15
            << ",\"seed_size\":" << seed.size() << ",\"seed_validation_distances\":" << seed.size()*(seed.size()-1)/2
            << ",\"nonmember_to_seed_distances\":" << uint64_t(weight15 - seed.size()) * seed.size()
            << ",\"retained\":" << retained << ",\"blocker_histogram\":{";
    bool first = true;
    for (size_t j = 0; j < histogram.size(); ++j) {
        if (!histogram[j]) continue;
        if (!first) summary << ',';
        summary << '"' << j << "\":" << histogram[j];
        first = false;
    }
    summary << "}}\n";
    return records && summary ? 0 : 1;
}
