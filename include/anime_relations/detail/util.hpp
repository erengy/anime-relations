#pragma once

#include <string_view>

namespace anime_relations::detail {

[[nodiscard]] constexpr bool is_space(const char ch) noexcept {
  return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

[[nodiscard]] constexpr bool is_digit(const char ch) noexcept {
  return '0' <= ch && ch <= '9';
}

[[nodiscard]] constexpr std::string_view trim(std::string_view view) noexcept {
  while (!view.empty() && is_space(view.front())) view.remove_prefix(1);
  while (!view.empty() && is_space(view.back())) view.remove_suffix(1);
  return view;
}

}  // namespace anime_relations::detail
