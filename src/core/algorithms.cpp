#include "core/algorithms.h"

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

} // namespace sortarium
