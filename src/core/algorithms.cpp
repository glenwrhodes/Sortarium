#include "core/algorithms.h"

#include <algorithm>
#include <utility>

namespace sortarium {

namespace {

// Wraps the array being sorted so every comparison and swap is recorded.
class Recorder {
public:
    explicit Recorder(std::vector<int> values) : a_(std::move(values)) {}

    int size() const { return static_cast<int>(a_.size()); }

    bool greater(int i, int j) {
        ops_.push_back({OpKind::Compare, i, j});
        return a_[i] > a_[j];
    }

    // For values held outside the array (e.g. a spare copy): records a compare
    // of positions i and j for display, and compares the given values.
    bool greaterValues(int i, int vi, int j, int vj) {
        ops_.push_back({OpKind::Compare, i, j});
        return vi > vj;
    }

    void write(int i, int value) {
        ops_.push_back({OpKind::Write, i, value});
        a_[i] = value;
    }

    // Reading is free: it isn't an operation and isn't counted.
    int value(int i) const { return a_[i]; }

    // Display marker for the current pivot position (-1 clears it).
    void markPivot(int i) { ops_.push_back({OpKind::Pivot, i, 0}); }

    // Display marker for shell sort's current gap (0 clears it).
    void markGap(int gap) { ops_.push_back({OpKind::Gap, gap, 0}); }

    void swap(int i, int j) {
        ops_.push_back({OpKind::Swap, i, j});
        std::swap(a_[i], a_[j]);
    }

    Trace take() { return std::move(ops_); }

private:
    std::vector<int> a_;
    Trace ops_;
};

} // namespace

Trace recordBubble(std::vector<int> values) {
    Recorder r(std::move(values));
    // Each pass bubbles the largest remaining value to the end; stop early
    // once a pass makes no swaps.
    for (int end = r.size() - 1; end > 0; --end) {
        bool swapped = false;
        for (int i = 0; i < end; ++i) {
            if (r.greater(i, i + 1)) {
                r.swap(i, i + 1);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
    return r.take();
}

Trace recordCocktail(std::vector<int> values) {
    Recorder r(std::move(values));
    // Bubble passes in both directions: forward carries the largest to the
    // right end, backward carries the smallest to the left end.
    int start = 0;
    int end = r.size() - 1;
    for (;;) {
        bool swapped = false;
        for (int i = start; i < end; ++i) {
            if (r.greater(i, i + 1)) { r.swap(i, i + 1); swapped = true; }
        }
        if (!swapped) break;
        --end;

        swapped = false;
        for (int i = end - 1; i >= start; --i) {
            if (r.greater(i, i + 1)) { r.swap(i, i + 1); swapped = true; }
        }
        if (!swapped) break;
        ++start;
    }
    return r.take();
}

std::vector<int> shellGaps(int n) {
    // Ciura's gap sequence, largest first, keeping only gaps smaller than n.
    static const int kCiura[] = {701, 301, 132, 57, 23, 10, 4, 1};
    std::vector<int> gaps;
    for (int g : kCiura) {
        if (g < n) gaps.push_back(g);
    }
    return gaps;
}

Trace recordShell(std::vector<int> values) {
    Recorder r(std::move(values));
    // Insertion sort over every gap-th bar, for shrinking gaps. Big gaps move
    // bars far in one swap; the final gap of 1 is a plain insertion sort on an
    // almost-sorted array.
    for (int gap : shellGaps(r.size())) {
        r.markGap(gap);
        for (int i = gap; i < r.size(); ++i) {
            for (int j = i; j >= gap && r.greater(j - gap, j); j -= gap) {
                r.swap(j - gap, j);
            }
        }
    }
    r.markGap(0);
    return r.take();
}

Trace recordInsertion(std::vector<int> values) {
    Recorder r(std::move(values));
    // Grow a sorted prefix: swap each new value left until it is in place.
    for (int i = 1; i < r.size(); ++i) {
        for (int j = i; j > 0 && r.greater(j - 1, j); --j) {
            r.swap(j - 1, j);
        }
    }
    return r.take();
}

Trace recordSelection(std::vector<int> values) {
    Recorder r(std::move(values));
    // Scan the unsorted part for its smallest value, then swap it into place.
    for (int i = 0; i + 1 < r.size(); ++i) {
        int smallest = i;
        for (int j = i + 1; j < r.size(); ++j) {
            if (r.greater(smallest, j)) smallest = j;
        }
        if (smallest != i) r.swap(i, smallest);
    }
    return r.take();
}

Trace recordMerge(std::vector<int> values) {
    Recorder r(std::move(values));
    const int n = r.size();
    std::vector<int> spare;
    // Bottom-up: merge neighbouring runs of 1, then 2, 4, ... until one run is left.
    for (int width = 1; width < n; width *= 2) {
        for (int lo = 0; lo + width < n; lo += 2 * width) {
            const int mid = lo + width;
            const int hi = std::min(lo + 2 * width, n);
            spare.assign(hi - lo, 0);
            for (int k = lo; k < hi; ++k) spare[k - lo] = r.value(k);

            int i = lo, j = mid, k = lo;
            while (i < mid && j < hi) {
                // Take from the left on ties, which keeps the sort stable.
                if (r.greaterValues(i, spare[i - lo], j, spare[j - lo])) r.write(k++, spare[j++ - lo]);
                else                                                      r.write(k++, spare[i++ - lo]);
            }
            while (i < mid) r.write(k++, spare[i++ - lo]);
            // Anything left on the right is already in place (k == j).
        }
    }
    return r.take();
}

namespace {

// Lomuto partition of [lo, hi] around the middle value, then recurse.
void quickRange(Recorder& r, int lo, int hi) {
    if (lo >= hi) return;
    const int mid = lo + (hi - lo) / 2;
    r.markPivot(mid);
    if (mid != hi) r.swap(mid, hi); // park the pivot at the end (the marker follows it)

    int store = lo; // everything left of `store` is smaller than the pivot
    for (int j = lo; j < hi; ++j) {
        if (r.greater(hi, j)) { // value at j < pivot
            if (store != j) r.swap(store, j);
            ++store;
        }
    }
    if (store != hi) r.swap(store, hi); // pivot lands in its final place
    quickRange(r, lo, store - 1);
    quickRange(r, store + 1, hi);
}

// Push the value at `root` down until both children are smaller (max-heap of `size`).
void siftDown(Recorder& r, int root, int size) {
    for (;;) {
        int child = 2 * root + 1;
        if (child >= size) return;
        if (child + 1 < size && r.greater(child + 1, child)) ++child;
        if (!r.greater(child, root)) return;
        r.swap(root, child);
        root = child;
    }
}

} // namespace

Trace recordQuick(std::vector<int> values) {
    Recorder r(std::move(values));
    quickRange(r, 0, r.size() - 1);
    r.markPivot(-1);
    return r.take();
}

Trace recordHeap(std::vector<int> values) {
    Recorder r(std::move(values));
    const int n = r.size();
    // Phase 1: pile the array into a max-heap, largest value at position 0.
    for (int i = n / 2 - 1; i >= 0; --i) siftDown(r, i, n);
    // Phase 2: move the largest to the end of the heap, shrink it, repair it.
    for (int end = n - 1; end > 0; --end) {
        r.swap(0, end);
        siftDown(r, 0, end);
    }
    return r.take();
}

const std::vector<Algorithm>& algorithms() {
    static const std::vector<Algorithm> all = {
        // The quadratic sorts first, then the fast ones: four to a row in the grid.
        {"bubble", "Bubble sort", recordBubble},
        {"cocktail", "Cocktail shaker", recordCocktail},
        {"insertion", "Insertion sort", recordInsertion},
        {"selection", "Selection sort", recordSelection},
        {"shell", "Shell sort", recordShell},
        {"merge", "Merge sort", recordMerge},
        {"quick", "Quick sort", recordQuick},
        {"heap", "Heap sort", recordHeap},
    };
    return all;
}

const Algorithm* findAlgorithm(const std::string& id) {
    for (const Algorithm& a : algorithms()) {
        if (id == a.id) return &a;
    }
    return nullptr;
}

} // namespace sortarium
