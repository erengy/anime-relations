#include <cstdlib>
#include <format>
#include <fstream>
#include <initializer_list>
#include <optional>
#include <print>
#include <source_location>
#include <sstream>
#include <string_view>

#include <anime_relations.hpp>

namespace {

using namespace anime_relations;

int failures = 0;

// Unlike `assert`, this is not disabled in release builds.
void check(const bool condition,
           const std::source_location location = std::source_location::current()) {
  if (!condition) {
    std::println(stderr, "Failed: {}:{}", location.file_name(), location.line());
    ++failures;
  }
}

constexpr Rule::Ids ids(const std::optional<int> mal, const std::optional<int> kitsu,
                        const std::optional<int> anilist) {
  return {mal, kitsu, anilist};
}

Map make_map(const std::initializer_list<std::string_view> rules) {
  Document document;
  for (const auto rule : rules) {
    document.rules.push_back(*parse_rule(rule));
  }
  return Map{document};
}

void test_parse_rule() {
  // Single episode
  constexpr Rule single{
      .source_ids = ids(1, 2, 3),
      .source_episodes = {5, 5},
      .destination_ids = ids(4, 5, 6),
      .destination_episodes = {1, 1},
  };
  static_assert(parse_rule("1|2|3:5 -> 4|5|6:1") == single);

  // Ranges and `!`
  constexpr Rule range{
      .source_ids = ids(1, 2, 3),
      .source_episodes = {14, 25},
      .destination_ids = ids(4, 5, 6),
      .destination_episodes = {1, 12},
      .redirect_destination = true,
  };
  static_assert(parse_rule("1|2|3:14-25 -> 4|5|6:1-12!") == range);

  // Open-ended ranges
  static_assert(parse_rule("1|2|3:13-? -> 4|5|6:1-?")->source_episodes ==
                Range{13, Range::open_end});
  static_assert(parse_rule("1|2|3:13-? -> 4|5|6:1-?")->destination_episodes ==
                Range{1, Range::open_end});

  // Unknown (`?`) and repeated (`~`) IDs
  static_assert(parse_rule("?|2|3:2 -> ?|~|~:1")->source_ids == ids({}, 2, 3));
  static_assert(parse_rule("?|2|3:2 -> ?|~|~:1")->destination_ids == ids({}, 2, 3));
  static_assert(parse_rule("1|2|3:2 -> 4|?|~:1")->destination_ids == ids(4, {}, 3));

  // Extra IDs are ignored
  static_assert(parse_rule("1|2|3|7:2 -> 4|5|6|8:1")->source_ids == ids(1, 2, 3));
  static_assert(parse_rule("1|2|3|7:2 -> 4|5|6|8:1")->destination_ids == ids(4, 5, 6));
  static_assert(!parse_rule("1|2|3|7:2 -> 4|5|6|x:1"));  // but must still be valid

  // Surrounding whitespace
  static_assert(parse_rule("  1|2|3:2 -> 4|5|6:1\r").has_value());

  // Invalid rules
  using enum ErrorKind;
  static_assert(parse_rule("").error() == InvalidIds);
  static_assert(parse_rule("a|2|3:2 -> 4|5|6:1").error() == InvalidIds);
  static_assert(parse_rule("1||3:2 -> 4|5|6:1").error() == InvalidIds);
  static_assert(parse_rule("1|2|3|7:2 -> 4|5|6|x:1").error() == InvalidIds);
  static_assert(parse_rule("1|2|3:? -> 4|5|6:1").error() == InvalidEpisodes);
  static_assert(parse_rule("1|2|3:2- -> 4|5|6:1").error() == InvalidEpisodes);
  static_assert(parse_rule("1|2|3:-2 -> 4|5|6:1").error() == InvalidEpisodes);
  static_assert(parse_rule("99999999999|2|3:2 -> 4|5|6:1").error() == InvalidIds);
  static_assert(parse_rule("1|2|3:1-99999999999 -> 4|5|6:1").error() == InvalidEpisodes);
  static_assert(parse_rule("1:2 -> 4:1").error() == InvalidIds);
  static_assert(parse_rule("1|2:2 -> 4|5:1").error() == InvalidIds);
  static_assert(parse_rule("1|2|3|7:2 -> 4|5|6:1").error() == InvalidIds);
  static_assert(parse_rule("1|2|3:2 -> 4|5|6|8:1").error() == InvalidIds);
  static_assert(parse_rule("~|2|3:2 -> 4|5|6:1").error() == InvalidIds);
  static_assert(parse_rule("1|2|3 -> 4|5|6:1").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:2 -> 4|5|6").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:2").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:2 => 4|5|6:1").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:2->4|5|6:1").error() ==
                InvalidEpisodes);  // read as the range `2-`
  static_assert(parse_rule("1|2|3:2  -> 4|5|6:1").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:2 ->\t4|5|6:1").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:5-2 -> 4|5|6:1").error() == InvalidEpisodes);
  static_assert(parse_rule("1|2|3:2 -> 4|5|6:1!!").error() == InvalidSyntax);
  static_assert(parse_rule("1|2|3:2 -> 4|5|6:1 # comment").error() == InvalidSyntax);
}

void test_format() {
  check(std::format("{}", ErrorKind::InvalidIds) == "invalid IDs");
}

void test_document() {
  constexpr std::string_view document =
      "# Comment\r\n"
      "\r\n"
      "::meta\r\n"
      "- version: 1.3.0\r\n"
      "- last_modified: 2026-01-01\r\n"
      "- invalid\r\n"
      "::rules\r\n"
      "# Comment\r\n"
      "- 1|2|3:14-25 -> 4|5|6:1-12!\r\n"
      "- invalid\r\n"
      "::unknown\r\n"
      "- ignored\r\n";

  // Document parsing works at compile time
  static_assert(parse_document(document).rules.size() == 1);
  static_assert(parse_document(document).errors.size() == 2);

  const auto parsed = parse_document(document);

  check(parsed.meta.version == "1.3.0");
  check(parsed.meta.last_modified == "2026-01-01");

  check(parsed.errors.size() == 2);
  check(parsed.errors.at(0).line == 6);
  check(parsed.errors.at(0).kind == ErrorKind::InvalidMeta);
  check(parsed.errors.at(0).text == "invalid");
  check(parsed.errors.at(1).line == 10);
  check(parsed.errors.at(1).kind == ErrorKind::InvalidIds);

  const Map map{parsed};

  check(map.find(Service::MyAnimeList, 1, 14).has_value());

  // UTF-8 byte order mark
  static_assert(parse_document("\xEF\xBB\xBF::rules\n- 1|2|3:2 -> 4|5|6:1").rules.size() == 1);
  static_assert(parse_document("\xEF\xBB\xBF::rules\n- 1|2|3:2 -> 4|5|6:1").errors.empty());

  // Line numbers with LF line endings
  const auto lf = parse_document("::rules\n- 1|2|3:2 -> 4|5|6:1\n\n- invalid\n");
  check(lf.rules.size() == 1);
  check(lf.errors.size() == 1);
  check(lf.errors.at(0).line == 4);
}

void test_find() {
  const auto map = make_map({
      "1|2|3:14-25 -> 4|5|6:1-12!",
      "10|?|30:2 -> 11|?|31:1",
      "20|20|20:13-? -> 21|21|21:1-?",
      "40|40|40:1-3 -> ~|~|~:1",
      "50|50|50:1-? -> 51|51|51:100-?",
      "60|60|60:1-10 -> 61|61|61:1-5",
      "70|71|72:2 -> 73|?|75:1",
      "80|80|80:1-10 -> 81|81|81:1-10",
      "80|80|80:5-15 -> 82|82|82:1-11",
      "90|90|90:13-24 -> ~|~|~:1-12!",
      "100|100|100:13-? -> 101|101|101:1",
  });

  const auto redirection = [](const int id, const int first, const int last) {
    return std::optional{Redirection{.id = id, .episodes = {first, last}}};
  };

  // Each service uses its own column
  check(map.find(Service::MyAnimeList, 1, 14) == redirection(4, 1, 1));
  check(map.find(Service::Kitsu, 2, 14) == redirection(5, 1, 1));
  check(map.find(Service::AniList, 3, 25) == redirection(6, 12, 12));
  check(!map.find(Service::MyAnimeList, 2, 14));

  // Outside the source range
  check(!map.find(Service::MyAnimeList, 1, 13));
  check(!map.find(Service::MyAnimeList, 1, 26));

  // `!` redirects the destination to itself
  check(map.find(Service::MyAnimeList, 4, 14) == redirection(4, 1, 1));
  check(!map.find(Service::MyAnimeList, 4, 1));

  // Columns with an unknown ID are skipped
  check(map.find(Service::MyAnimeList, 10, 2) == redirection(11, 1, 1));
  check(map.find(Service::AniList, 30, 2) == redirection(31, 1, 1));

  // Open-ended ranges
  check(map.find(Service::MyAnimeList, 20, 13) == redirection(21, 1, 1));
  check(map.find(Service::MyAnimeList, 20, 1000) == redirection(21, 988, 988));
  check(map.find(Service::MyAnimeList, 20, Range::open_end) ==
        redirection(21, Range::open_end - 12, Range::open_end - 12));

  // Destination starting after the source, up to the largest episode number
  check(map.find(Service::MyAnimeList, 50, 1) == redirection(51, 100, 100));
  check(map.find(Service::MyAnimeList, 50, Range::open_end - 99) ==
        redirection(51, Range::open_end, Range::open_end));
  check(!map.find(Service::MyAnimeList, 50, Range::open_end - 98));  // would overflow
  check(!map.find(Service::MyAnimeList, 50, Range::open_end));

  // Destination shorter than the source
  check(map.find(Service::MyAnimeList, 60, 5) == redirection(61, 5, 5));
  check(!map.find(Service::MyAnimeList, 60, 6));

  // Unknown destination ID: no redirection for that service only
  check(map.find(Service::MyAnimeList, 70, 2) == redirection(73, 1, 1));
  check(!map.find(Service::Kitsu, 71, 2));
  check(map.find(Service::AniList, 72, 2) == redirection(75, 1, 1));

  // Overlapping rules: the first one wins
  check(map.find(Service::MyAnimeList, 80, 5) == redirection(81, 5, 5));
  check(map.find(Service::MyAnimeList, 80, 12) == redirection(82, 8, 8));

  // `!` with a repeated destination ID
  check(map.find(Service::MyAnimeList, 90, 13) == redirection(90, 1, 1));
  check(map.find(Service::MyAnimeList, 90, 24) == redirection(90, 12, 12));
  check(!map.find(Service::MyAnimeList, 90, 1));

  // Many-to-one
  check(map.find(Service::MyAnimeList, 40, 3) == redirection(40, 1, 1));
  check(map.find(Service::MyAnimeList, 100, 13) == redirection(101, 1, 1));
  check(map.find(Service::MyAnimeList, 100, 5000) == redirection(101, 1, 1));

  // Episode ranges
  check(map.find(Service::MyAnimeList, 1, Range{14, 15}) == redirection(4, 1, 2));
  check(map.find(Service::MyAnimeList, 1, Range{14, 14}) == redirection(4, 1, 1));
  check(!map.find(Service::MyAnimeList, 1, Range{13, 14}));
  check(!map.find(Service::MyAnimeList, 1, Range{25, 26}));
}

void test_range_to_different_anime() {
  const auto map = make_map({
      "1|1|1:1-12 -> 2|2|2:1-12",
      "1|1|1:13-24 -> 3|3|3:1-12",
      "1|1|1:25-36 -> 3|3|3:13-24",
  });

  check(map.find(Service::MyAnimeList, 1, Range{11, 12}).has_value());
  check(!map.find(Service::MyAnimeList, 1, Range{12, 13}));

  // Ends redirected by different rules, but to the same anime
  check(map.find(Service::MyAnimeList, 1, Range{24, 25}) ==
        std::optional{Redirection{.id = 3, .episodes = {12, 13}}});
}

// Parses the actual data file, which must not have any errors.
void test_data(const char* path) {
  std::ifstream file{path, std::ios::binary};
  if (!file) {
    std::println(stderr, "Could not read: {}", path);
    ++failures;
    return;
  }

  std::stringstream buffer;
  buffer << file.rdbuf();

  const auto document = parse_document(buffer.str());

  for (const auto& [line, kind, text] : document.errors) {
    std::println(stderr, "Invalid line {} ({}): {}", line, kind, text);
    ++failures;
  }

  check(!document.rules.empty());
  check(!document.meta.version.empty());
  check(!document.meta.last_modified.empty());
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc == 3 && std::string_view{argv[1]} == "--test-data") {
    test_data(argv[2]);
  } else {
    test_parse_rule();
    test_format();
    test_document();
    test_find();
    test_range_to_different_anime();
  }

  if (failures) {
    std::println(stderr, "{} check(s) failed", failures);
    return EXIT_FAILURE;
  }

  std::println("Passed all tests!");
  return EXIT_SUCCESS;
}
