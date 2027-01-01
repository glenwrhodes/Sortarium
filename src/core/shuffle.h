#pragma once
#include <cstdint>
#include <vector>

namespace sortarium {

// The values 1..n in a random order that depends only on `seed`, so the same
// seed gives the same array on every machine and every run.
std::vector<int> makeShuffled(int n, std::uint32_t seed);

} // namespace sortarium
