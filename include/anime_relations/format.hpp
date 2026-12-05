#pragma once

#include <format>
#include <string_view>

#include <anime_relations/detail/format.hpp>
#include <anime_relations/error.hpp>

template <>
struct std::formatter<anime_relations::ErrorKind> : std::formatter<std::string_view> {
  auto format(anime_relations::ErrorKind value, std::format_context& ctx) const {
    auto view = anime_relations::detail::to_string(value);
    return std::formatter<std::string_view>::format(view, ctx);
  }
};
