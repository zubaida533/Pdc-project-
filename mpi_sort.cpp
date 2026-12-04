#include <mpi.h>
#include <bits/stdc++.h>
using namespace std;

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    long long n = (argc > 1) ? atoll(argv[1]) : 10000000;
    if (n < size) {
        if (rank == 0) cerr << "Error: n must be >= number of processes\n";
        MPI_Finalize(); return 1;
    }

    vector<int> data;
    if (rank == 0) {                         // only root owns the full dataset
        mt19937 gen(42);
        uniform_int_distribution<int> dist(0, 1000000000);
        data.resize(n);
        for (auto &x : data) x = dist(gen);
    }

    // workload distribution (handles n not divisible by size)
    vector<int> counts(size), displs(size);
    for (int i = 0; i < size; i++) {
        counts[i] = n / size + (i < n % size ? 1 : 0);
        displs[i] = (i == 0) ? 0 : displs[i - 1] + counts[i - 1];
    }

    vector<int> local(counts[rank]);
    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    // 1) distribute
    MPI_Scatterv(data.data(), counts.data(), displs.data(), MPI_INT,
                 local.data(), counts[rank], MPI_INT, 0, MPI_COMM_WORLD);
    // 2) local sort
    sort(local.begin(), local.end());
    // 3) collect
    vector<int> result;
    if (rank == 0) result.resize(n);
    MPI_Gatherv(local.data(), counts[rank], MPI_INT,
                result.data(), counts.data(), displs.data(), MPI_INT, 0, MPI_COMM_WORLD);
    // 4) root merges the sorted chunks (tree merge)
    if (rank == 0) {
        for (int step = 1; step < size; step *= 2)
            for (int i = 0; i + step < size; i += 2 * step) {
                long long lo = displs[i], mid = displs[i + step];
                long long hi = (i + 2 * step < size) ? displs[i + 2 * step] : n;
                inplace_merge(result.begin() + lo, result.begin() + mid, result.begin() + hi);
            }
    }

    double t1 = MPI_Wtime();
    if (rank == 0) {
        bool ok = is_sorted(result.begin(), result.end());
        cout << "n=" << n << " processes=" << size
             << " time=" << fixed << setprecision(4) << (t1 - t0) << "s"
             << " sorted=" << (ok ? "YES" : "NO") << endl;
    }
    MPI_Finalize();
    return 0;
}
