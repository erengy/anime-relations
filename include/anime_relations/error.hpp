#pragma once

#include <cstddef>
#include <string>

namespace anime_relations {

enum class ErrorKind {
  InvalidMeta,      // meta entry is not `name: value`
  InvalidIds,       // e.g. not a number, too few, or `~` in source
  InvalidEpisodes,  // e.g. not a number, or a reversed range
  InvalidSyntax,    // e.g. missing `:` or ` -> `, or unexpected characters
};

struct Error {
  std::size_t line = 0;  // 1-based
  ErrorKind kind = ErrorKind::InvalidMeta;
  std::string text;
};

}  // namespace anime_relations
