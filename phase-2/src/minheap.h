// minheap.h - a binary min-heap of (distance, junction) pairs, written by hand
// so no library priority queue is used. Supports lazy deletion: the same
// junction may be pushed more than once; skip stale entries when you pop them.
#ifndef MINHEAP_H
#define MINHEAP_H

#include <utility>
#include <vector>

class MinHeap {
public:
    bool empty() const { return a.empty(); }
    int size() const { return (int)a.size(); }

    // O(log n): add at the end, then move it up while it is smaller than its parent.
    void push(long long dist, int node) {
        a.push_back({dist, node});
        int i = (int)a.size() - 1;
        while (i > 0) {
            int p = (i - 1) / 2;
            if (a[p].first <= a[i].first) break;
            std::swap(a[p], a[i]);
            i = p;
        }
    }

    // O(log n): take the root, move the last item to the root, then move it down.
    std::pair<long long, int> pop() {
        std::pair<long long, int> top = a[0];
        a[0] = a.back();
        a.pop_back();
        int i = 0, n = (int)a.size();
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, small = i;
            if (l < n && a[l].first < a[small].first) small = l;
            if (r < n && a[r].first < a[small].first) small = r;
            if (small == i) break;
            std::swap(a[i], a[small]);
            i = small;
        }
        return top;
    }

private:
    std::vector<std::pair<long long, int>> a;  // a[0] is always the smallest
};

#endif
