#pragma once
#include <cstddef>
#include <vector>

#include "core/ops.h"

namespace sortarium {

// What a batch of steps touched, for drawing highlights. -1 means none.
struct Marks {
    int compareA = -1, compareB = -1; // latest pair compared in the batch
    int swapA = -1, swapB = -1;       // latest pair swapped in the batch
    std::vector<int> written;         // every position written in the batch
    int applied = 0;                  // operations actually applied

    bool compared() const { return compareA >= 0; }
    bool swapped() const { return swapA >= 0; }
};

// Replays a recorded trace on its starting array, one operation at a time,
// counting comparisons, swaps and writes as it goes.
class Track {
public:
    Track(std::vector<int> initial, Trace ops);

    // Applies the next operation. Returns false (and does nothing) once finished.
    bool step();
    // Applies up to n counted operations (markers are free) and reports
    // what they touched. Markers right after the batch are applied too, so a
    // newly chosen pivot shows before its first compare.
    Marks advance(int n);

    bool finished() const { return pos_ >= ops_.size(); }
    const std::vector<int>& values() const { return values_; }
    std::size_t position() const { return pos_; }
    std::size_t totalOps() const { return ops_.size(); }
    long comparisons() const { return comparisons_; }
    long swaps() const { return swaps_; }
    long writes() const { return writes_; }
    // Counted operations applied so far (markers excluded).
    long opsUsed() const { return comparisons_ + swaps_ + writes_; }
    // Counted operations in the whole recording.
    long opsTotal() const { return opsTotal_; }
    // How far through the recording, 0..1 (1 for an empty recording).
    double progress() const {
        return opsTotal_ == 0 ? 1.0 : static_cast<double>(opsUsed()) / static_cast<double>(opsTotal_);
    }
    // Position of the current pivot bar, or -1. Follows the bar when it is swapped.
    int pivot() const { return pivot_; }
    // Shell sort's current gap, or 0.
    int gap() const { return gap_; }

private:
    std::vector<int> values_;
    Trace ops_;
    std::size_t pos_ = 0;
    long comparisons_ = 0;
    long swaps_ = 0;
    long writes_ = 0;
    long opsTotal_ = 0;
    int pivot_ = -1;
    int gap_ = 0;
};

} // namespace sortarium
