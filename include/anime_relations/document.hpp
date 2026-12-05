#pragma once

#include <vector>

#include <anime_relations/error.hpp>
#include <anime_relations/meta.hpp>
#include <anime_relations/rule.hpp>

namespace anime_relations {

struct Document {
  Meta meta;
  std::vector<Rule> rules;
  std::vector<Error> errors;
};

}  // namespace anime_relations
