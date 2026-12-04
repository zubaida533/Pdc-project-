#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;

vector<int> generateData(size_t n, unsigned seed = 42) {
    mt19937 gen(seed);
    uniform_int_distribution<int> dist(0, 1000000000);
    vector<int> v(n);
    for (auto &x : v) x = dist(gen);
    return v;
}

// ---------- Phase 1: Sequential merge sort on [lo, hi) ----------
void mergeSortSeq(vector<int> &a, vector<int> &tmp, size_t lo, size_t hi) {
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    mergeSortSeq(a, tmp, lo, mid);
    mergeSortSeq(a, tmp, mid, hi);
    merge(a.begin() + lo, a.begin() + mid,
          a.begin() + mid, a.begin() + hi, tmp.begin() + lo);
    copy(tmp.begin() + lo, tmp.begin() + hi, a.begin() + lo);
}

void sequentialSort(vector<int> &a) {
    vector<int> tmp(a.size());
    mergeSortSeq(a, tmp, 0, a.size());
}

// ---------- Phase 2: Parallel sort with std::thread ----------
void parallelSort(vector<int> &a, int T) {
    size_t n = a.size();
    vector<size_t> b(T + 1);                       // chunk boundaries
    for (int i = 0; i <= T; i++) b[i] = n * i / T;
    vector<int> tmp(n);

    // Step A: each thread sorts its own chunk (no shared writes)
    {
        vector<thread> th;
        for (int i = 0; i < T; i++)
            th.emplace_back([&, i] { mergeSortSeq(a, tmp, b[i], b[i + 1]); });
        for (auto &t : th) t.join();               // barrier
    }

    // Step B: tree merge, merging neighbouring sorted chunks in parallel
    for (int step = 1; step < T; step *= 2) {
        vector<thread> th;
        for (int i = 0; i + step < T; i += 2 * step) {
            size_t lo = b[i], mid = b[i + step], hi = b[min(i + 2 * step, T)];
            th.emplace_back([&a, lo, mid, hi] {
                inplace_merge(a.begin() + lo, a.begin() + mid, a.begin() + hi);
            });
        }
        for (auto &t : th) t.join();               // barrier between rounds
    }
}

double timeIt(void (*f)(vector<int>&), const vector<int> &src, vector<int> &out) {
    out = src;
    auto t0 = Clock::now();
    f(out);
    return chrono::duration<double>(Clock::now() - t0).count();
}

int main() {
    vector<size_t> sizes = {1000000, 5000000, 10000000, 20000000};
    vector<int> threadCounts = {1, 2, 4, 8};
    const int RUNS = 3;

    ofstream csv("results.csv");
    csv << "size,threads,seq_time,par_time,speedup,efficiency\n";
    cout << left << setw(12) << "Size" << setw(9) << "Workers"
         << setw(12) << "Seq(s)" << setw(12) << "Par(s)"
         << setw(10) << "Speedup" << "Efficiency\n";

    for (size_t n : sizes) {
        vector<int> data = generateData(n), ref, res;

        // sequential baseline = best of RUNS
        double seq = 1e9;
        for (int r = 0; r < RUNS; r++) {
            double t = timeIt(sequentialSort, data, ref);
            seq = min(seq, t);
        }
        if (!is_sorted(ref.begin(), ref.end())) { cerr << "SEQ WRONG\n"; return 1; }

        for (int T : threadCounts) {
            double par = 1e9;
            for (int r = 0; r < RUNS; r++) {
                res = data;
                auto t0 = Clock::now();
                parallelSort(res, T);
                par = min(par, chrono::duration<double>(Clock::now() - t0).count());
                if (res != ref) { cerr << "PARALLEL WRONG (n=" << n << ", T=" << T << ")\n"; return 1; }
            }
            double speedup = seq / par, eff = speedup / T;
            cout << left << setw(12) << n << setw(9) << T << fixed << setprecision(4)
                 << setw(12) << seq << setw(12) << par
                 << setw(10) << setprecision(2) << speedup << eff << "\n";
            csv << n << "," << T << "," << seq << "," << par << ","
                << speedup << "," << eff << "\n";
        }
    }
    cout << "All results verified correct. Saved to results.csv\n";
}
