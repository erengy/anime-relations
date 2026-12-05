#pragma once

#include <optional>

#include <anime_relations/detail/rule_table.hpp>
#include <anime_relations/document.hpp>
#include <anime_relations/range.hpp>
#include <anime_relations/redirection.hpp>
#include <anime_relations/service.hpp>

namespace anime_relations {

class Map final {
public:
  explicit Map(const Document& document) noexcept {
    for (const auto& rule : document.rules) {
      table_.add(rule);
    }
  }

  [[nodiscard]] std::optional<Redirection> find(const Service service, const int id,
                                                const int episode) const noexcept {
    return table_.find(service, id, episode);
  }

  // Both ends of the range must be redirected to the same anime.
  [[nodiscard]] std::optional<Redirection> find(const Service service, const int id,
                                                const Range episodes) const noexcept {
    return table_.find(service, id, episodes);
  }

private:
  detail::RuleTable table_;
};

}  // namespace anime_relations
