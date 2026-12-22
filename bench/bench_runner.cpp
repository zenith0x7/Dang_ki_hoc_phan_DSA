#include <iostream>
#include <string>

#include "bench_data_gen.h"

using namespace std;

int main(int argc, char* argv[]) {
    string mode = "--all";
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--csv") {
            bench::g_csv_mode = true;
        } else {
            mode = arg;
        }
    }

    cout << "DSA NHOM 3 - PERFORMANCE BENCHMARK\n";
    cout << "5 repetitions per dataset (Release build)\n";

    if (mode == "--all" || mode == "--load") bench::runBenchLoad();
    if (mode == "--all" || mode == "--mc1") bench::runBenchMC1();
    if (mode == "--all" || mode == "--mc2a") bench::runBenchMC2aSort();
    if (mode == "--all" || mode == "--waitlist") bench::runBenchWaitlist();
    if (mode == "--all" || mode == "--trie") bench::runBenchTrie();

    return 0;
}
