#include <iostream>
#include <vector>
#include <thread>
#include <algorithm>
#include <random>
#include <chrono>
using namespace std;
using namespace chrono;

// Parallel sort: split into chunks, sort each chunk in a thread, then merge
void parallelSort(vector<int>& a, int T) {
    size_t n = a.size();
    size_t chunk = (n + T - 1) / T;

    // boundaries of each chunk
    vector<size_t> b;
    for (int i = 0; i <= T; i++) b.push_back(min(n, (size_t)i * chunk));

    // Phase 1: each thread sorts its own chunk (no sharing, no race)
    vector<thread> th;
    for (int i = 0; i < T; i++) {
        th.emplace_back([&a, &b, i]() {
            sort(a.begin() + b[i], a.begin() + b[i + 1]);
        });
    }
    for (auto& t : th) t.join();   // barrier: wait for all

    // Phase 2: merge neighbouring chunks in rounds
    for (int step = 1; step < T; step *= 2) {
        vector<thread> m;
        for (int i = 0; i + step < T; i += 2 * step) {
            size_t l = b[i];
            size_t mid = b[i + step];
            size_t r = b[min(i + 2 * step, T)];
            m.emplace_back([&a, l, mid, r]() {
                inplace_merge(a.begin() + l, a.begin() + mid, a.begin() + r);
            });
        }
        for (auto& t : m) t.join();   // barrier after each round
    }
}

int main(int argc, char* argv[]) {
    size_t N = 10000000;   // default 10 million numbers
    int T = 4;             // default 4 threads
    if (argc > 1) T = atoi(argv[1]);
    if (argc > 2) N = atol(argv[2]);

    // make random data (same seed = same data every time)
    vector<int> data(N);
    mt19937 gen(42);
    for (auto& x : data) x = gen();

    vector<int> seq = data;
    vector<int> par = data;

    // sequential
    auto s1 = high_resolution_clock::now();
    sort(seq.begin(), seq.end());
    auto s2 = high_resolution_clock::now();
    double ts = duration<double>(s2 - s1).count();

    // parallel
    auto p1 = high_resolution_clock::now();
    parallelSort(par, T);
    auto p2 = high_resolution_clock::now();
    double tp = duration<double>(p2 - p1).count();

    bool sortedOk = is_sorted(par.begin(), par.end());
    bool same = (seq == par);

    cout << "N = " << N << ", Threads = " << T << endl;
    cout << "Sequential time : " << ts << " s" << endl;
    cout << "Parallel time   : " << tp << " s" << endl;
    cout << "Speedup         : " << ts / tp << endl;
    cout << "Efficiency      : " << (ts / tp) / T << endl;
    cout << "Sorted          : " << (sortedOk ? "YES" : "NO") << endl;
    cout << "Matches sequential : " << (same ? "YES (CORRECT)" : "NO (MISMATCH)") << endl;
    return 0;
}
