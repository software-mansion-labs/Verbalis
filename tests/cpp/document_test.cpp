#include "test.h"

#include <verbalis/text/context.h>
#include <verbalis/text/document.h>

#include <stdexcept>

namespace verbalis::test {

using namespace text;

namespace {
// Whether a call rejects its arguments
template <typename F>
bool throws_invalid_argument(F call) {
  try {
    call();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
} // namespace

REGISTER_TEST(document_commit_test) {
  Document document(U"I have 2 cats and 3 dogs");

  // Edits are queued in any order, with spans of the text before the commit
  document.replace({18, 19}, U"three");
  document.replace({7, 8}, U"two");
  ASSERT_EQUALS(U"I have 2 cats and 3 dogs", std::u32string(document.text()));

  document.commit();
  ASSERT_EQUALS(U"I have two cats and three dogs", std::u32string(document.text()));

  // Deletions and insertions
  document.replace({0, 2}, U"");
  document.replace({6, 6}, U" got");
  document.commit();
  ASSERT_EQUALS(U"have got two cats and three dogs", std::u32string(document.text()));

  return true;
}

REGISTER_TEST(document_invalid_edits_test) {
  Document document(U"abcdef");
  document.replace({1, 3}, U"x");

  ASSERT_EQUALS(true, throws_invalid_argument([&] { document.replace({2, 4}, U"y"); }));
  ASSERT_EQUALS(true, throws_invalid_argument([&] { document.replace({0, 2}, U"y"); }));
  ASSERT_EQUALS(true, throws_invalid_argument([&] { document.replace({4, 7}, U"y"); }));
  ASSERT_EQUALS(false, throws_invalid_argument([&] { document.replace({3, 4}, U"y"); }));

  return true;
}

REGISTER_TEST(document_changes_test) {
  // Changes of several commits map to the original text
  Document document(U"10 km away");
  document.replace({0, 2}, U"ten");
  document.commit();
  document.replace({4, 6}, U"kilometers");
  document.commit();
  ASSERT_EQUALS(U"ten kilometers away", std::u32string(document.text()));

  auto changes = document.changes();
  ASSERT_EQUALS(2, changes.size());
  ASSERT_EQUALS(0, changes[0].span.begin);
  ASSERT_EQUALS(2, changes[0].span.end);
  ASSERT_EQUALS(U"ten", changes[0].text);
  ASSERT_EQUALS(3, changes[1].span.begin);
  ASSERT_EQUALS(5, changes[1].span.end);
  ASSERT_EQUALS(U"kilometers", changes[1].text);

  return true;
}

REGISTER_TEST(document_widened_edit_test) {
  // An edit inside a replaced piece replaces all of it
  Document document(U"10 km");
  document.replace({0, 2}, U"ten");
  document.commit();
  document.replace({0, 1}, U"T");
  document.commit();
  ASSERT_EQUALS(U"Ten km", std::u32string(document.text()));

  auto changes = document.changes();
  ASSERT_EQUALS(1, changes.size());
  ASSERT_EQUALS(0, changes[0].span.begin);
  ASSERT_EQUALS(2, changes[0].span.end);
  ASSERT_EQUALS(U"Ten", changes[0].text);

  return true;
}

namespace {
// The words joined by "|", to compare them as one string
std::u32string joined(const std::vector<std::u32string_view>& words) {
  std::u32string text;
  for (auto word : words) {
    text += (text.empty() ? U"" : U"|") + std::u32string(word);
  }
  return text;
}
} // namespace

REGISTER_TEST(context_first_last_words_test) {
  std::u32string_view text = U"  one two  three ";
  ASSERT_EQUALS(U"one|two", joined(first_words(text, 2)));
  ASSERT_EQUALS(U"two|three", joined(last_words(text, 2)));
  ASSERT_EQUALS(U"one|two|three", joined(first_words(text, 9)));
  ASSERT_EQUALS(U"one|two|three", joined(last_words(text, 9)));
  ASSERT_EQUALS(size_t{0}, first_words(text, 0).size());
  ASSERT_EQUALS(size_t{0}, last_words(text, 0).size());
  ASSERT_EQUALS(size_t{0}, last_words(U"   ", 3).size());
  ASSERT_EQUALS(joined(words_of(text)), joined(last_words(text, 3)));
  return true;
}

REGISTER_TEST(context_words_until_test) {
  std::u32string text;
  for (int i = 0; i < 100; ++i) {
    text += U"w ";
  }
  text += U"stop";
  auto has_stop = [](const auto& window) { return std::ranges::find(window, U"stop") != window.end(); };
  ASSERT_EQUALS(size_t{8}, words_until(text, has_stop, true).size()); // found in the first window
  ASSERT_EQUALS(size_t{64}, words_until(text, has_stop).size());      // past 64 words: capped
  ASSERT_EQUALS(size_t{3}, words_until(U"a b c", [](const auto&) { return false; }).size());
  return true;
}

REGISTER_TEST(context_any_word_test) {
  // Whether a word starting with "goal" is before or after the span of the number, with and without the index
  auto goal = [](std::u32string_view word) { return word.starts_with(U"goal"); };
  auto check = [&](std::u32string_view text, std::u32string_view number) {
    size_t at = text.find(number);
    Span span{at, at + number.size()};
    WordIndex index(text);
    bool indexed = Context(text, span, &index).any_word(&goal, goal);
    bool scanned = Context(text, span).any_word(&goal, goal);
    return indexed == scanned ? std::optional<bool>(indexed) : std::nullopt;
  };
  ASSERT_EQUALS(true, check(U"a goal and 3-1", U"3-1").value_or(false));  // before
  ASSERT_EQUALS(true, check(U"3-1 then goals", U"3-1").value_or(false));  // after
  ASSERT_EQUALS(true, check(U"x goal3-1 y", U"3-1").value_or(false));     // cut by the span: "goal" stays in the head
  ASSERT_EQUALS(false, check(U"x 3-1goal y", U"3-1goal").value_or(true)); // only inside the span
  ASSERT_EQUALS(false, check(U"no cue 3-1 here", U"3-1").value_or(true));
  return true;
}

} // namespace verbalis::test
