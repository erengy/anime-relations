#pragma once

#include <anime_relations/range.hpp>

namespace anime_relations {

struct Redirection {
  int id = 0;
  Range episodes;

  constexpr bool operator==(const Redirection&) const noexcept = default;
};

}  // namespace anime_relations
