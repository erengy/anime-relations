#pragma once

#include <expected>
#include <string_view>

#include <anime_relations/detail/document_parser.hpp>
#include <anime_relations/detail/rule_parser.hpp>
#include <anime_relations/document.hpp>
#include <anime_relations/error.hpp>
#include <anime_relations/format.hpp>
#include <anime_relations/map.hpp>
#include <anime_relations/meta.hpp>
#include <anime_relations/range.hpp>
#include <anime_relations/redirection.hpp>
#include <anime_relations/rule.hpp>
#include <anime_relations/service.hpp>

namespace anime_relations {

// Parses `anime-relations.txt`. See `errors` for skipped lines.
[[nodiscard]] constexpr Document parse_document(std::string_view input) noexcept {
  return detail::DocumentParser{input}.parse();
}

// Parses a single rule. Returns the reason for an invalid rule.
[[nodiscard]] constexpr std::expected<Rule, ErrorKind> parse_rule(std::string_view input) noexcept {
  return detail::RuleParser{input}.parse();
}

}  // namespace anime_relations
