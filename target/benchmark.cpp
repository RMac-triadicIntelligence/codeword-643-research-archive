// Matched fixed-incumbent searches that recover a codeword's exact blockers.
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using Word = uint32_t;
using Blocks = std::vector<int>;
using Bucket = std::unordered_map<uint64_t, std::vector<int>>;
constexpr int members = 6, observations = 512, trials = 16, lanes = 2, subsetSlots = 15;
constexpr int distanceSlots = 6;
struct Record { Word word; Blocks blockers; };

struct Rng {
    uint64_t state;
    uint64_t next() {
        uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    int below(int n) { return static_cast<int>(next() % static_cast<unsigned>(n)); }
    template<class T> void shuffle(T& data) {
        for (int i = static_cast<int>(data.size()) - 1; i > 0; --i)
            std::swap(data[i], data[below(i + 1)]);
    }
};

uint64_t encode(const Blocks& blockers, unsigned mask) {
    uint64_t key = 0;
    for (unsigned i = 0; i < blockers.size(); ++i)
        if ((mask >> i) & 1u) key = (key << 10) | static_cast<unsigned>(blockers[i]+1);
    return key;
}
struct Memory {
    Bucket exact, any;
    std::unordered_set<int> observed;
    void remember(int id, const Record& observation) {
        if (!observed.insert(id).second) return;
        const auto& b = observation.blockers;
        exact[encode(b, (1u << b.size()) - 1)].push_back(id);
        for (auto i : b) any[i].push_back(id);
    }
};
const std::vector<int>* findBucket(const Bucket& buckets, uint64_t key) {
    auto it = buckets.find(key);
    return it == buckets.end() ? nullptr : &it->second;
}
int probe(const Bucket& buckets, uint64_t key, uint64_t address) {
    const auto* result = findBucket(buckets,key);
    return result ? (*result)[address % result->size()] : -1;
}

struct Outcome {
    int gain = 0, first = 0, bestAt = 0, owner = -1;
    uint64_t distanceChecksum = 0, realDistances = 0, nonemptyProbes = 0;
    Blocks removed;
    std::vector<Word> added;
};
enum class Arm { Private, Sharing, Central };
const char* name(Arm a) {
    if (a == Arm::Private) return "private";
    if (a == Arm::Sharing) return "sharing";
    return "central";
}
void propose(const std::vector<Record>& records, const Record& pivot, const Blocks& removed,
             const Memory& left, const Memory& right, Rng& rng, int step, int owner,
             Outcome& out) {
    std::array<Word,distanceSlots> selected{};
    selected.fill(pivot.word);
    int n = 1;
    std::array<int,subsetSlots> masks{};
    std::iota(masks.begin(), masks.end(), 1);
    rng.shuffle(masks);
    const unsigned maxMask = (1u << removed.size()) - 1;
    for (unsigned mask : masks) {
        const auto key = mask <= maxMask ? encode(removed, mask) : 0;
        for (const Memory* memo : {&left,&right}) {
            const int id = probe(memo->exact, key, rng.next());
            const Word word = id >= 0 ? records[id].word : 0;
            bool legal = id >= 0;
            if (legal) { ++out.nonemptyProbes; out.realDistances += n; }
            // Padding makes the number of XOR/popcount operations fixed. The
            // checksum is recorded so that even padded operations are observed.
            for (int k = 0; k < distanceSlots; ++k) {
                int d = std::popcount(word ^ selected[k]);
                out.distanceChecksum += d;
                if (k < n && d < 12) legal = false;
            }
            if (legal && n < distanceSlots) selected[n++] = word;
        }
    }
    int gain = n - static_cast<int>(removed.size());
    if (gain <= out.gain) return;
    if (!out.first) out.first = step;
    out.gain = gain;
    out.bestAt = step;
    out.owner = owner;
    out.removed = removed;
    out.added.assign(selected.begin(), selected.begin()+n);
}
Outcome run(Arm arm, const std::vector<Record>& records,
            const std::array<std::vector<int>,members>& streams, uint64_t key) {
    std::array<Memory,members> local;
    Memory global;
    Outcome outcome;
    Rng rng{key};
    for (int pos = 0; pos < observations; ++pos) for (int m=0; m<members; ++m) {
        int id = streams[m][pos], step = pos * members + m + 1;
        const Record& pivot = records[id];
        // Peer selection sees only counts by blocker. A source pays for each
        // overlapping blocker; ties rotate by a shared pseudorandom offset.
        const int offset = rng.below(members);
        int donor = -1, score = -1;
        for (int j = 0; j < members; ++j) {
            int p = (offset+j) % members;
            if (p == m) continue;
            int support = 0;
            for (int b : pivot.blockers) {
                const auto* bucket = findBucket(local[p].any, b);
                if (bucket) support += static_cast<int>(bucket->size());
            }
            if (support > score) { donor = p; score = support; }
        }
        const Memory& left = arm == Arm::Central ? global : local[m];
        const Memory& right = arm == Arm::Central ? global :
                              arm == Arm::Sharing ? local[donor] : local[m];
        int b = pivot.blockers[rng.below(static_cast<int>(pivot.blockers.size()))];
        int witness = probe(right.any, b, rng.next());
        Blocks joint = pivot.blockers;
        if (witness >= 0) {
            joint.insert(joint.end(), records[witness].blockers.begin(), records[witness].blockers.end());
            std::sort(joint.begin(),joint.end());
            joint.erase(std::unique(joint.begin(),joint.end()),joint.end());
            if (joint.size()>4) joint = pivot.blockers;
        }
        propose(records,pivot,pivot.blockers,left,right,rng,step,m,outcome);
        propose(records,pivot,joint,left,right,rng,step,m,outcome);
        local[m].remember(id,pivot);
        global.remember(id,pivot);
    }
    return outcome;
}
std::string hex(Word word) {
    std::ostringstream out; out << std::hex << std::setw(8) << std::setfill('0') << std::uppercase << word;
    return out.str();
}
void emitWords(std::ostream& stream, const std::vector<Word>& words) {
    stream << '[';
    for (size_t j=0;j<words.size();++j) { if (j) stream << ','; stream << '"' << hex(words[j]) << '"'; }
    stream << ']';
}
int main(int argc, char** argv) {
    if (argc != 4) { std::cerr << "usage: benchmark SEED.hex NEAR.csv RESULTS.jsonl\n"; return 1; }
    std::ifstream seedFile(argv[1]), nearFile(argv[2]);
    std::ofstream output(argv[3]);
    if (!seedFile || !nearFile || !output) return 2;
    std::vector<Word> seed;
    std::string text;
    while (seedFile >> text) seed.push_back(std::stoul(text,nullptr,16));
    std::vector<Record> records;
    std::getline(nearFile,text);
    while (std::getline(nearFile,text)) {
        auto comma=text.find(',');
        if (comma==std::string::npos) throw std::invalid_argument("invalid near miss");
        Record r{static_cast<Word>(std::stoul(text.substr(0,comma),nullptr,16)),{}};
        std::istringstream ids(text.substr(comma+1)); int b;
        while (ids >> b) r.blockers.push_back(b);
        if (!r.blockers.empty() && r.blockers.size()<=3) records.push_back(std::move(r));
    }
    if (records.size() < observations) throw std::runtime_error("insufficient near misses for protocol");
    for (int trial=1; trial<=trials; ++trial) {
        Rng rng{static_cast<uint64_t>(seed.size())*1000000 + trial};
        std::array<std::vector<int>,members> streams;
        for (auto& s : streams) {
            s.resize(records.size()); std::iota(s.begin(),s.end(),0);
            rng.shuffle(s); s.resize(observations);
        }
        uint64_t key = rng.next();
        for (Arm arm : {Arm::Private, Arm::Sharing, Arm::Central}) {
            Outcome o = run(arm,records,streams,key);
            std::vector<Word> removed;
            for (int i : o.removed) removed.push_back(seed.at(i));
            output << "{\"seed_size\":" << seed.size() << ",\"trial\":" << trial << ",\"arm\":\"" << name(arm)
                   << "\",\"gain\":" << o.gain << ",\"first_gain_at\":" << o.first << ",\"best_at\":" << o.bestAt
                   << ",\"best_member_zero_based\":" << o.owner << ",\"observations\":" << members*observations
                   << ",\"subset_probes\":" << members*observations*2*subsetSlots*lanes
                   << ",\"popcounts\":" << members*observations*2*subsetSlots*lanes*distanceSlots
                   << ",\"nonempty_subset_probes\":" << o.nonemptyProbes << ",\"nonpadding_distances\":" << o.realDistances
                   << ",\"distance_checksum\":" << o.distanceChecksum << ",\"removed\":";
            emitWords(output, removed); output << ",\"added\":"; emitWords(output,o.added); output << "}\n";
        }
    }
    return output ? 0 : 1;
}
