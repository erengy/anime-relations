#pragma once

#include <array>
#include <charconv>
#include <cstddef>
#include <expected>
#include <optional>
#include <string_view>
#include <system_error>

#include <anime_relations/detail/util.hpp>
#include <anime_relations/error.hpp>
#include <anime_relations/range.hpp>
#include <anime_relations/rule.hpp>
#include <anime_relations/service.hpp>

namespace anime_relations::detail {

class RuleParser final {
public:
  constexpr explicit RuleParser(std::string_view input) noexcept : view_{trim(input)} {
  }

  [[nodiscard]] constexpr std::expected<Rule, ErrorKind> parse() noexcept {
    Rule rule;

    const auto source_ids = parse_ids();
    if (!source_ids) return std::unexpected{ErrorKind::InvalidIds};
    if (!take(':')) return std::unexpected{ErrorKind::InvalidSyntax};
    const auto source_episodes = parse_range();
    if (!source_episodes) return std::unexpected{ErrorKind::InvalidEpisodes};

    if (!take(" -> ")) return std::unexpected{ErrorKind::InvalidSyntax};

    const auto destination_ids = parse_ids();
    if (!destination_ids) return std::unexpected{ErrorKind::InvalidIds};
    if (!take(':')) return std::unexpected{ErrorKind::InvalidSyntax};
    const auto destination_episodes = parse_range();
    if (!destination_episodes) return std::unexpected{ErrorKind::InvalidEpisodes};

    rule.redirect_destination = take('!');

    if (!view_.empty()) return std::unexpected{ErrorKind::InvalidSyntax};

    if (source_ids->count != destination_ids->count) return std::unexpected{ErrorKind::InvalidIds};

    for (std::size_t i = 0; i < service_count; ++i) {
      const auto& source = source_ids->ids[i];
      const auto& destination = destination_ids->ids[i];

      switch (source.kind) {
        case IdKind::Number:
          rule.source_ids[i] = source.value;
          break;
        case IdKind::Unknown:
          break;
        case IdKind::Repeat:
          return std::unexpected{ErrorKind::InvalidIds};  // nothing to repeat
      }

      switch (destination.kind) {
        case IdKind::Number:
          rule.destination_ids[i] = destination.value;
          break;
        case IdKind::Unknown:
          break;
        case IdKind::Repeat:
          rule.destination_ids[i] = rule.source_ids[i];
          break;
      }
    }

    rule.source_episodes = *source_episodes;
    rule.destination_episodes = *destination_episodes;

    return rule;
  }

private:
  enum class IdKind {
    Number,   // e.g. `10001`
    Unknown,  // `?`
    Repeat,   // `~`
  };

  struct Id {
    IdKind kind = IdKind::Unknown;
    int value = 0;
  };

  struct Ids {
    std::array<Id, service_count> ids;
    std::size_t count = 0;  // including the ignored ones
  };

  [[nodiscard]] constexpr std::optional<Ids> parse_ids() noexcept {
    Ids result;

    do {
      Id id;
      if (take('?')) {
        id.kind = IdKind::Unknown;
      } else if (take('~')) {
        id.kind = IdKind::Repeat;
      } else if (const auto number = parse_number()) {
        id = {.kind = IdKind::Number, .value = *number};
      } else {
        return {};
      }
      // IDs beyond `service_count` are ignored for forward compatibility.
      if (result.count < service_count) result.ids[result.count] = id;
      ++result.count;
    } while (take('|'));

    // There must be an ID for each service.
    if (result.count < service_count) return {};

    return result;
  }

  [[nodiscard]] constexpr std::optional<Range> parse_range() noexcept {
    const auto first = parse_number();
    if (!first) return {};

    Range range{.first = *first, .last = *first};

    if (take('-')) {
      if (take('?')) {
        range.last = Range::open_end;
      } else if (const auto last = parse_number()) {
        range.last = *last;
      } else {
        return {};
      }
    }

    if (range.first > range.last) return {};

    return range;
  }

  [[nodiscard]] constexpr std::optional<int> parse_number() noexcept {
    if (view_.empty() || !is_digit(view_.front())) return {};

    int value = 0;

    const auto [ptr, ec] = std::from_chars(view_.data(), view_.data() + view_.size(), value);
    if (ec != std::errc{}) return {};

    view_.remove_prefix(ptr - view_.data());

    return value;
  }

  constexpr bool take(const char ch) noexcept {
    if (view_.empty() || view_.front() != ch) return false;
    view_.remove_prefix(1);
    return true;
  }

  constexpr bool take(const std::string_view str) noexcept {
    if (!view_.starts_with(str)) return false;
    view_.remove_prefix(str.size());
    return true;
  }

  std::string_view view_;
};

}  // namespace anime_relations::detail
