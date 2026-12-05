#pragma once

#include <cstddef>

namespace anime_relations {

// Each service corresponds to an ID column in a rule, in this order.
enum class Service {
  MyAnimeList,
  Kitsu,
  AniList,
};

inline constexpr std::size_t service_count = 3;

}  // namespace anime_relations
