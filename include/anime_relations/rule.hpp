#pragma once

#include <array>
#include <optional>

#include <anime_relations/range.hpp>
#include <anime_relations/service.hpp>

namespace anime_relations {

struct Rule {
  // One ID per service, indexed by `Service`. Unknown IDs (`?`) are empty.
  using Ids = std::array<std::optional<int>, service_count>;

  Ids source_ids;
  Range source_episodes;
  Ids destination_ids;  // repeated IDs (`~`) are copied from `source_ids`
  Range destination_episodes;
  bool redirect_destination = false;  // `!` suffix

  constexpr bool operator==(const Rule&) const noexcept = default;
};

}  // namespace anime_relations
