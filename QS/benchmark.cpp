#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
#include <numeric>
#include <cassert>
#include "quicksort.h"

enum class Pattern {
    Random,
    Sorted,
    ReverseSorted,
    OrganPipe,
    InverseOrganPipe,
    AllEqual,
    FewDistinct,
    Sawtooth
};

const char* PATTERN_NAMES[] = {
    "Random",
    "Sorted",
    "ReverseSorted",
    "OrganPipe",
    "InverseOrganPipe",
    "AllEqual",
    "FewDistinct",
    "Sawtooth"
};

template <typename T>
std::vector<T> generate_array(int n, Pattern pattern, std::mt19937& gen) {
    std::vector<T> a(n);
    std::uniform_int_distribution<int> dist(-1000000000, 1000000000);

    switch (pattern) {
    case Pattern::Random:
        for (int i = 0; i < n; ++i) a[i] = dist(gen);
        break;
    case Pattern::Sorted:
        for (int i = 0; i < n; ++i) a[i] = i;
        break;
    case Pattern::ReverseSorted:
        for (int i = 0; i < n; ++i) a[i] = n - i;
        break;
    case Pattern::OrganPipe:
        for (int i = 0; i < n / 2; ++i) a[i] = i;
        for (int i = n / 2; i < n; ++i) a[i] = n - i;
        break;
    case Pattern::InverseOrganPipe:
        for (int i = 0; i < n / 2; ++i) a[i] = n / 2 - i;
        for (int i = n / 2; i < n; ++i) a[i] = i - n / 2;
        break;
    case Pattern::AllEqual:
        std::fill(a.begin(), a.end(), 42);
        break;
    case Pattern::FewDistinct:
        for (int i = 0; i < n; ++i) a[i] = i % 4;
        break;
    case Pattern::Sawtooth:
        for (int i = 0; i < n; ++i) a[i] = i % 100;
        break;
    }
    return a;
}

template <typename SortFn>
double measure(SortFn sort_fn, std::vector<int>& a) {
    auto t1 = std::chrono::high_resolution_clock::now();
    sort_fn(a);
    auto t2 = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(t2 - t1).count();
}

int main() {
    const std::vector<int> sizes = { 10000, 1000000, 100000000 };
    const int RUNS = 2;
    std::mt19937 gen(42);

    std::cout << "Parlay worker threads: " << parlay::num_workers() << "\n\n";

    std::vector<Pattern> patterns = {
        Pattern::Random,
        Pattern::Sorted,
        Pattern::ReverseSorted,
        Pattern::OrganPipe,
        Pattern::InverseOrganPipe,
        Pattern::AllEqual,
        Pattern::FewDistinct,
        Pattern::Sawtooth
    };

    for (Pattern pat : patterns) {
        const char* name = PATTERN_NAMES[static_cast<int>(pat)];
        std::cout << "=== Pattern: " << name << " ===\n";

        for (int n : sizes) {
            double total_seq = 0.0;
            double total_par = 0.0;

            for (int run = 1; run <= RUNS; ++run) {
                auto base_arr = generate_array<int>(n, pat, gen);

                auto work_arr = base_arr;
                double time_seq = measure([](std::vector<int>& v) {
                    quicksort_seq(v);
                    }, work_arr);

                if (!std::is_sorted(work_arr.begin(), work_arr.end())) {
                    std::cerr << "FAIL: seq on " << name << " (N=" << n << ")\n";
                    return 1;
                }
                total_seq += time_seq;

                work_arr = base_arr;
                double time_par = measure([](std::vector<int>& v) {
                    quicksort_par(v);
                    }, work_arr);

                if (!std::is_sorted(work_arr.begin(), work_arr.end())) {
                    std::cerr << "FAIL: par on " << name << " (N=" << n << ")\n";
                    return 1;
                }
                total_par += time_par;

                std::cout << "  N = " << n << " | Run " << run
                    << " | Seq: " << time_seq << "s"
                    << " | Par: " << time_par << "s"
                    << " | Speedup: " << (time_seq / time_par) << "x\n";
            }

            double avg_seq = total_seq / RUNS;
            double avg_par = total_par / RUNS;
            std::cout << "  -> Avg (N = " << n << ")"
                << " | Seq: " << avg_seq << "s"
                << " | Par: " << avg_par << "s"
                << " | Speedup: " << (avg_seq / avg_par) << "x\n\n";
        }
    }
    return 0;
}
