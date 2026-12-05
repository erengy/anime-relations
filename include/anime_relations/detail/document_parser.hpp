#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

#include <anime_relations/detail/rule_parser.hpp>
#include <anime_relations/detail/util.hpp>
#include <anime_relations/document.hpp>
#include <anime_relations/error.hpp>

namespace anime_relations::detail {

class DocumentParser final {
public:
  constexpr explicit DocumentParser(std::string_view input) noexcept : input_{remove_bom(input)} {
  }

  [[nodiscard]] constexpr Document parse() const noexcept {
    Document document;
    Section section = Section::None;
    std::size_t line_number = 0;

    for (const auto range : input_ | std::views::split('\n')) {
      ++line_number;

      auto line = trim(std::string_view{range.begin(), range.end()});

      if (line.empty() || line.starts_with('#')) continue;

      if (line.starts_with("::")) {
        section = parse_section(line.substr(2));
        continue;
      }

      if (line.starts_with('-')) line = trim(line.substr(1));

      if (const auto result = parse_line(line, section, document); !result) {
        document.errors.emplace_back(line_number, result.error(), std::string{line});
      }
    }

    return document;
  }

private:
  enum class Section {
    None,
    Meta,
    Rules,
  };

  [[nodiscard]] static constexpr std::string_view remove_bom(std::string_view input) noexcept {
    constexpr std::string_view bom = "\xEF\xBB\xBF";
    if (input.starts_with(bom)) input.remove_prefix(bom.size());
    return input;
  }

  [[nodiscard]] static constexpr Section parse_section(const std::string_view name) noexcept {
    if (name == "meta") return Section::Meta;
    if (name == "rules") return Section::Rules;
    return Section::None;
  }

  static constexpr std::expected<void, ErrorKind> parse_line(const std::string_view line,
                                                             const Section section,
                                                             Document& document) noexcept {
    switch (section) {
      case Section::None:
        return {};  // ignore unknown sections

      case Section::Meta: {
        const auto entry = parse_meta(line);
        if (!entry) return std::unexpected{ErrorKind::InvalidMeta};
        const auto& [name, value] = *entry;
        if (name == "version") {
          document.meta.version = value;
        } else if (name == "last_modified") {
          document.meta.last_modified = value;
        }
        return {};
      }

      case Section::Rules: {
        auto rule = RuleParser{line}.parse();
        if (!rule) return std::unexpected{rule.error()};
        document.rules.push_back(std::move(*rule));
        return {};
      }
    }

    return {};
  }

  [[nodiscard]] static constexpr std::optional<std::pair<std::string_view, std::string_view>>
  parse_meta(const std::string_view line) noexcept {
    const auto pos = line.find(':');
    if (pos == std::string_view::npos) return {};

    const auto name = trim(line.substr(0, pos));
    const auto value = trim(line.substr(pos + 1));
    if (name.empty() || value.empty()) return {};

    return std::pair{name, value};
  }

  std::string_view input_;
};

}  // namespace anime_relations::detail
