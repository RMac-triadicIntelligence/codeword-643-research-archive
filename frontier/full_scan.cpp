// Count all weight-15 32-bit words having at most K conflicts with a supplied
// code. Each seed member counts as conflicting with itself. Order is numeric,
// independently of the number of OpenMP threads. The output supplies new
// vertices for repair search, not a valid codebook by itself.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc!=4) { std::cerr<<"usage: full_scan SEED.hex LIMIT OUTPUT.hex\n"; return 2; }
    int limit=std::stoi(argv[2]);
    std::ifstream in(argv[1]);
    std::vector<uint32_t> seed;
    uint32_t word;
    while(in>>std::hex>>word) seed.push_back(word);
    if(seed.empty() || limit<0) return 2;
    std::array<std::vector<uint32_t>,17> lows;
    for (uint32_t low=0;low<65536;++low) lows[std::popcount(low)].push_back(low);
    std::vector<std::vector<uint32_t>> chunks(256);
    std::vector<std::array<uint64_t,33>> hist(256);
    #pragma omp parallel for schedule(dynamic)
    for(int chunk=0;chunk<256;++chunk) {
        for(uint32_t high=chunk*256;high<(chunk+1u)*256;++high) {
            int remain=15-std::popcount(high);
            if(remain<0) continue;
            for (uint32_t low:lows[remain]) {
                uint32_t x=(high<<16)|low;
                int count=0;
                for (auto y:seed) count+=std::popcount(x^y)<12;
                hist[chunk][std::min(count,32)]++;
                if(count<=limit) chunks[chunk].push_back(x);
            }
        }
    }
    std::ofstream out(argv[3]);
    if(!out) return 2;
    std::array<uint64_t,33> sums{};
    for(size_t i=0;i<chunks.size();++i) {
        for(auto x:chunks[i]) out<<std::hex<<std::uppercase<<std::setw(8)<<std::setfill('0')<<x<<'\n';
        for(size_t j=0;j<sums.size();++j) sums[j]+=hist[i][j];
    }
    for(size_t j=0;j<sums.size();++j) std::cout<<j<<(j==32?"+ ":" ")<<sums[j]<<'\n';
}
