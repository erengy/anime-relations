#pragma once

#include <limits>

namespace anime_relations {

// Inclusive range of episode numbers
struct Range {
  // Open-ended ranges (e.g. `13-?`) end here.
  static constexpr int open_end = std::numeric_limits<int>::max();

  int first = 0;
  int last = 0;

  [[nodiscard]] constexpr bool contains(const int number) const noexcept {
    return first <= number && number <= last;
  }

  constexpr bool operator==(const Range&) const noexcept = default;
};

}  // namespace anime_relations
