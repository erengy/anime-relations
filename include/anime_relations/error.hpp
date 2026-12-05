#pragma once

#include <cstddef>
#include <string>

namespace anime_relations {

struct Error {
  std::size_t line = 0;  // 1-based
  std::string text;
};

}  // namespace anime_relations
