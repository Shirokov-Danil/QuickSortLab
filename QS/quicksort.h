#pragma once

#include <vector>
#include <cstdint>
#include <parlay/parallel.h>

template <typename T>
inline void my_swap(T& a, T& b) {
    T tmp = a;
    a = b;
    b = tmp;
}

inline int my_log2(size_t n) {
    int res = 0;
    while (n > 1) {
        n >>= 1;
        res++;
    }
    return res;
}

inline uint64_t next_random() {
    thread_local uint64_t state = 88172645463325252ULL ^ reinterpret_cast<uintptr_t>(&state);
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

template <typename T>
void sift_down(std::vector<T>& a, int l, int n, int i) {
    while (true) {
        int largest = i;
        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < n && a[l + largest] < a[l + left]) {
            largest = left;
        }
        if (right < n && a[l + largest] < a[l + right]) {
            largest = right;
        }
        if (largest == i) {
            break;
        }
        my_swap(a[l + i], a[l + largest]);
        i = largest;
    }
}

template <typename T>
void heapsort_range(std::vector<T>& a, int l, int r) {
    int n = r - l + 1;
    if (n <= 1) {
        return;
    }
    for (int i = n / 2 - 1; i >= 0; i--) {
        sift_down(a, l, n, i);
    }
    for (int i = n - 1; i > 0; i--) {
        my_swap(a[l], a[l + i]);
        sift_down(a, l, i, 0);
    }
}

template <typename T>
int partition(std::vector<T>& a, int l, int r) {
    int random_index = l + static_cast<int>(next_random() % static_cast<uint64_t>(r - l + 1));
    T v = a[random_index];
    int i = l;
    int j = r;

    while (i <= j) {
        while (a[i] < v) {
            i++;
        }
        while (a[j] > v) {
            j--;
        }
        if (i >= j) {
            break;
        }
        my_swap(a[i], a[j]);
        i++;
        j--;
    }
    return j;
}

template <typename T>
void quicksort_seq(std::vector<T>& a, int l, int r, int depth_limit) {
    while (l < r) {
        if (depth_limit == 0) {
            heapsort_range(a, l, r);
            return;
        }
        depth_limit--;

        int q = partition(a, l, r);
        if (q - l < r - (q + 1)) {
            quicksort_seq(a, l, q, depth_limit);
            l = q + 1;
        }
        else {
            quicksort_seq(a, q + 1, r, depth_limit);
            r = q;
        }
    }
}

template <typename T>
void quicksort_seq(std::vector<T>& a) {
    if (!a.empty()) {
        int depth_limit = 2 * my_log2(a.size());
        quicksort_seq(a, 0, static_cast<int>(a.size()) - 1, depth_limit);
    }
}

template <typename T>
void quicksort_par(std::vector<T>& a, int l, int r, int depth_limit) {
    if (l >= r) {
        return;
    }
    if (depth_limit == 0) {
        heapsort_range(a, l, r);
        return;
    }
    if (r - l < 10000) {
        quicksort_seq(a, l, r, depth_limit);
        return;
    }

    int q = partition(a, l, r);
    parlay::par_do(
        [&]() { quicksort_par(a, l, q, depth_limit - 1); },
        [&]() { quicksort_par(a, q + 1, r, depth_limit - 1); }
    );
}

template <typename T>
void quicksort_par(std::vector<T>& a) {
    if (!a.empty()) {
        int depth_limit = 2 * my_log2(a.size());
        quicksort_par(a, 0, static_cast<int>(a.size()) - 1, depth_limit);
    }
}
