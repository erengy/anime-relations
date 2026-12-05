#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

#include <anime_relations/range.hpp>
#include <anime_relations/redirection.hpp>
#include <anime_relations/rule.hpp>
#include <anime_relations/service.hpp>

namespace anime_relations::detail {

// Rules indexed by service and source ID
class RuleTable final {
public:
  void add(const Rule& rule) noexcept {
    for (std::size_t i = 0; i < service_count; ++i) {
      const auto& source_id = rule.source_ids[i];
      const auto& destination_id = rule.destination_ids[i];

      if (!source_id || !destination_id) continue;

      const Entry entry{
          .destination_id = *destination_id,
          .source = rule.source_episodes,
          .destination = rule.destination_episodes,
      };

      entries_[i][*source_id].push_back(entry);

      if (rule.redirect_destination) {
        entries_[i][*destination_id].push_back(entry);
      }
    }
  }

  [[nodiscard]] std::optional<Redirection> find(const Service service, const int id,
                                                const int episode) const noexcept {
    const auto& entries = entries_[std::to_underlying(service)];

    const auto it = entries.find(id);
    if (it == entries.end()) return {};

    for (const auto& entry : it->second) {
      if (const auto number = entry.redirect(episode)) {
        return Redirection{
            .id = entry.destination_id,
            .episodes =
                {
                    .first = *number,
                    .last = *number,
                },
        };
      }
    }

    return {};
  }

  [[nodiscard]] std::optional<Redirection> find(const Service service, const int id,
                                                const Range episodes) const noexcept {
    const auto first = find(service, id, episodes.first);
    if (!first || episodes.first == episodes.last) return first;

    const auto last = find(service, id, episodes.last);
    if (!last) return {};

    // Both ends of the range must be redirected to the same anime.
    if (last->id != first->id) return {};

    return Redirection{
        .id = first->id,
        .episodes =
            {
                .first = first->episodes.first,
                .last = last->episodes.last,
            },
    };
  }

private:
  struct Entry {
    int destination_id = 0;
    Range source;
    Range destination;

    // Maps the episode number from the source range to the destination range.
    [[nodiscard]] constexpr std::optional<int> redirect(const int episode) const noexcept {
      if (!source.contains(episode)) return {};

      // A single destination episode receives the whole source range.
      if (destination.first == destination.last) return destination.first;

      // Comparing distances instead of episode numbers avoids overflow, as all values are
      // non-negative.
      const int distance = episode - source.first;
      if (distance > destination.last - destination.first) return {};

      return destination.first + distance;
    }
  };

  std::array<std::unordered_map<int, std::vector<Entry>>, service_count> entries_;
};

}  // namespace anime_relations::detail
