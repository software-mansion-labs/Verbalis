#include "readings.h"
#include "scan.h"
#include "strings.h"
#include "unicode.h"

#include <algorithm>

namespace verbalis::text {


std::optional<std::u32string> read(const std::vector<Reading>& readings, const Context& context) {
  for (const auto& reading : readings) {
    if (!reading.when || reading.when(context)) {
      return reading.words;
    }
  }
  return std::nullopt;
}

bool after_name(const Context& context) {
  // Digits right after the letters count with them: LAB4+, but not 50%+ or HDR 10+
  std::u32string_view head = context.head();
  size_t end = head.size();
  while (end > 0 && unicode::isdigit(head[end - 1])) {
    end--;
  }
  return end >= 2 && unicode::isalpha(head[end - 1]) && unicode::isalpha(head[end - 2]);
}

bool before_number(const Context& context) {
  std::u32string_view tail = context.tail();
  return is_digit_after(tail, skip_space(tail, 0));
}

bool after_digit(const Context& context) {
  std::u32string_view head = context.head();
  size_t end = head.find_last_not_of(U' ');
  return end != std::u32string_view::npos && unicode::isdigit(head[end]);
}

bool before_value(const Context& context) {
  std::u32string_view head = context.head();
  std::u32string_view tail = context.tail();
  // Not an arrow (->, =>), between numbers (2018~2019, a range), or in a tag or a chain (<sup>2, </i> 10, 100<P<250)
  if (!head.empty() && (unicode::isdigit(head.back()) || head.back() == U'-' || head.back() == U'=')) {
    return false;
  }
  for (size_t i = head.size(); i > 0 && !unicode::isspace(head[i - 1]); --i) {
    if (head[i - 1] == U'<') {
      return false;
    }
  }
  // A space after only without one before: THI< 84, (< 60%), but not "ME ~ 8pm"; a spaced <, >, ≤, ≥, or ≈ compares
  // (creatinina < 30, x > 5), but a spaced > before a time is a separator (see below)
  size_t i = skip_space(tail, 0);
  bool spaced = i > 0 && !head.empty() && unicode::isspace(head.back());
  if (spaced && context.text() == U"~") {
    return false;
  }
  if (i < tail.size() && strings::contains(std::u32string_view(U"$€£"), tail[i])) {
    i++;
  }
  size_t number = i;
  while (i < tail.size() &&
         (unicode::isdigit(tail[i]) || (i > number && strings::contains(std::u32string_view(U".,"), tail[i]) &&
                                        i + 1 < tail.size() && unicode::isdigit(tail[i + 1])))) {
    i++;
  }
  // Not a tag or a citation (<27>), a heart (<3, but x < 3 compares), nor a separator before a time (octobre > 9h)
  bool closed = i < tail.size() && tail[i] == U'>';
  bool heart = context.text() == U"<" && number == 0 && tail.substr(number, i - number) == U"3";
  bool time = spaced && context.text() == U">" && i < tail.size() && (unicode::isalpha(tail[i]) || tail[i] == U':');
  return i > number && !closed && !heart && !time;
}

bool compares_name(const Context& context) {
  std::u32string_view head = context.head();
  std::u32string_view tail = context.tail();
  bool spaced = !head.empty() && unicode::isspace(head.back());
  size_t end = head.size() - (spaced ? 1 : 0);
  return end > 0 && (unicode::isalpha(head[end - 1]) || unicode::is_cjk(head[end - 1])) &&
         spaced == (skip_space(tail, 0) > 0) && before_value(context);
}

bool between_numbers(const Context& context) {
  std::u32string_view head = context.head();
  std::u32string_view tail = context.tail();
  bool spaced = !head.empty() && unicode::isspace(head.back());
  size_t left = head.size() - (spaced ? 1 : 0);
  size_t right = spaced ? skip_space(tail, 0) : 0;
  char32_t previous = left == 0 ? U' ' : head[left - 1];
  bool operand = (spaced ? unicode::isdigit(previous) : unicode::isalnum(previous)) || previous == U')';
  if (left == 0 || (spaced && right == 0) || !operand) {
    return false;
  }
  if (right < tail.size() && strings::contains(std::u32string_view(U"$€£("), tail[right])) {
    right++;
  }
  return is_digit_after(tail, right);
}

bool before_name(const Context& context) {
  std::u32string word = context.after();
  return !word.empty() && unicode::isupper(word[0]);
}

bool after_ordinal(const Context& context) {
  std::u32string_view head = context.head();
  size_t end = head.find_last_not_of(U' ');
  if (end == std::u32string_view::npos || end + 1 == head.size() || unicode::isdigit(head[end])) {
    return false;
  }
  size_t start = end;
  while (start > 0 && !unicode::isspace(head[start - 1]) && !unicode::isdigit(head[start - 1])) {
    start--;
  }
  return start > 0 && unicode::isdigit(head[start - 1]) && start + 3 >= end;
}

bool after_plural(const Context& context) {
  std::u32string word = context.before();
  return !word.empty() && word != U"1" && std::ranges::all_of(word, unicode::isdigit);
}

bool after_degrees(const Context& context) {
  std::u32string_view head = context.head();
  while (!head.empty() && unicode::isspace(head.back())) {
    head.remove_suffix(1);
  }
  return !head.empty() && strings::contains(std::u32string_view(U"°′″"), head.back());
}

bool after_note(const Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  size_t n = head.size();
  return n > 0 && head[n - 1] >= U'A' && head[n - 1] <= U'G' && (n == 1 || !unicode::isword(head[n - 2])) &&
         (tail.empty() || !unicode::isword(tail[0]));
}

Condition after_any(std::unordered_set<std::u32string> words) {
  return [words = std::move(words)](const Context& context) { return words.contains(context.before()); };
}

Condition beside_other(const std::vector<std::pair<std::u32string, std::u32string>>& table) {
  std::vector<std::u32string> abbreviations;
  for (const auto& [abbreviation, words] : table) {
    abbreviations.push_back(abbreviation);
  }
  return [abbreviations = std::move(abbreviations)](const Context& context) {
    auto other = [&](std::u32string_view word) {
      while (!word.empty() && !unicode::isalpha(word[0])) {
        word.remove_prefix(1);
      }
      return std::ranges::any_of(abbreviations, [&](const std::u32string& a) {
        return word.starts_with(a) && word.size() > a.size() && word[a.size()] == U'.' && context.text() != a + U".";
      });
    };
    // Within the sentence: back to a word that ends one, on to a capitalized word or a word that ends one
    auto ends = [](std::u32string_view word) { return strings::contains(std::u32string_view(U".!?"), word.back()); };
    auto before = last_words(context.head(), 3);
    for (auto word = before.rbegin(); word != before.rend(); ++word) {
      if (other(*word)) {
        return true;
      }
      if (ends(*word)) {
        break;
      }
    }
    for (auto word : first_words(context.tail(), 3)) {
      if (other(word)) {
        return true;
      }
      if (unicode::isupper(word[0]) || ends(word)) {
        break;
      }
    }
    return false;
  };
}

} // namespace verbalis::text
