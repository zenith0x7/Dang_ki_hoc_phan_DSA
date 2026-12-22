#include <iostream>
#include <string>

#include "bench_data_gen.h"

int main(int argc, char* argv[]) {
    std::string mode = (argc >= 2) ? argv[1] : "--all";
    std::cout << "=== DSA NHOM 3 BENCHMARK RUNNER (mode=" << mode << ") ===\n";

    if (mode == "--all" || mode == "--load") bench::runBenchLoad();
    if (mode == "--all" || mode == "--mc1") bench::runBenchMC1();
    if (mode == "--all" || mode == "--mc2a") bench::runBenchMC2aSort();
    if (mode == "--all" || mode == "--waitlist") bench::runBenchWaitlist();
    if (mode == "--all" || mode == "--trie") bench::runBenchTrie();

    std::cout << "\nBenchmark done (sink=" << bench::g_sink << ").\n";
    return 0;
}
