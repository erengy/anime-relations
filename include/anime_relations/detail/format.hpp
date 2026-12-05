#pragma once

#include <string_view>

#include <anime_relations/error.hpp>

namespace anime_relations::detail {

constexpr std::string_view to_string(const ErrorKind kind) noexcept {
  using enum ErrorKind;
  // clang-format off
  switch (kind) {
    case InvalidMeta: return "invalid meta entry";
    case InvalidIds: return "invalid IDs";
    case InvalidEpisodes: return "invalid episodes";
    case InvalidSyntax: return "invalid syntax";
  }
  // clang-format on
  return "?";
}

}  // namespace anime_relations::detail
