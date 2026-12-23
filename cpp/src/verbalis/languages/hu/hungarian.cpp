#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace verbalis::languages::hu {

namespace {
using namespace text;
using namespace numbers;

// -------------------------------
// ----- Suffixes and harmony -----
// -------------------------------

bool is_vowel(char32_t c) {
  return strings::contains(kVowels, c);
}

// Whether a word takes back-vowel suffixes: hat (hatban), második (másodikban); not tíz (tízben), ötödik
bool is_back(std::u32string_view word) {
  if (word.ends_with(U"tíz")) {
    return false; // száztízben: the last element decides, and the í of tíz is front
  }
  for (auto it = word.rbegin(); it != word.rend(); ++it) {
    if (strings::contains(kBackVowels, *it)) {
      return true;
    }
    if (strings::contains(kFrontVowels, *it)) {
      return false;
    }
  }
  return false;
}

// A final a or e lengthens before a suffix: nulla, nullát; óra, órától; tizenötödike, tizenötödikén
std::u32string lengthened(std::u32string words) {
  if (words.ends_with(U'a')) {
    words.back() = U'á';
  } else if (words.ends_with(U'e')) {
    words.back() = U'é';
  }
  return words;
}

// The consonant a word ends with, doubled as a suffix assimilates it: egy, eggyel; húsz, hússzal; öt, öttel
std::u32string doubled_end(const std::u32string& words) {
  for (std::u32string_view digraph : kDigraphs) {
    if (words.ends_with(digraph)) {
      return words.substr(0, words.size() - digraph.size()) + digraph[0] + std::u32string(digraph);
    }
  }
  size_t n = words.size();
  // kilogramm, kilogrammal; watt, wattal: never three of a letter (AkH. 62)
  return n >= 2 && words[n - 1] == words[n - 2] ? words : words + words.back();
}

// Whether a suffix is made only of consonants before its vowel ending: the gy of gyel, the v of val
bool assimilating(std::u32string_view suffix, std::u32string_view ending) {
  if (!suffix.ends_with(ending) || suffix.size() == ending.size()) {
    return false;
  }
  return std::ranges::none_of(suffix.substr(0, suffix.size() - ending.size()), is_vowel);
}

// Whether the last vowel of a word is front and rounded: öt, kettő (ötször, kettőhöz)
bool is_rounded(std::u32string_view word) {
  for (auto it = word.rbegin(); it != word.rend(); ++it) {
    if (is_vowel(*it)) {
      return strings::contains(kRoundedVowels, *it);
    }
  }
  return false;
}

/**
 * A suffix said in the harmony of the number words it follows, which its writer may have missed: 89-70-ra,
 * hetvenre; 1,5-ös, egy egész öt tizedes. Only its vowels with a back and a front form change.
 */
std::u32string harmonized(const std::u32string& words, std::u32string suffix) {
  bool back = is_back(words), round = !back && is_rounded(words);
  for (char32_t& c : suffix) {
    if (c == U'a' || c == U'e') {
      c = back ? U'a' : U'e';
    } else if (c == U'á' || c == U'é') {
      c = back ? U'á' : U'é';
    } else if (c == U'o' || c == U'ö') {
      c = back ? U'o' : round ? U'ö' : U'e';
    } else if (c == U'ó' || c == U'ő') {
      c = back ? U'ó' : U'ő';
    } else if (c == U'u' || c == U'ü') {
      c = back ? U'u' : U'ü';
    } else if (c == U'ú' || c == U'ű') {
      c = back ? U'ú' : U'ű';
    }
  }
  // the suffixes with three forms: öthöz, ötször, not öthez
  if (round && (suffix.starts_with(U"hez") || suffix.starts_with(U"szer"))) {
    suffix[suffix.starts_with(U"hez") ? 1 : 2] = U'ö';
  }
  return suffix;
}

// -ért, -ig, -kor, -ként, -i, and the possessive -é have one form: hatért, hatig, haté
bool is_invariant(const std::u32string& suffix) {
  return suffix.starts_with(U"ért") || suffix.starts_with(U"ig") || suffix.starts_with(U"kor") ||
         suffix.starts_with(U"ként") || suffix == U"i" || suffix == U"é" || suffix == U"éi";
}

/**
 * Words with a suffix written after a number with a hyphen (2024-ben, 3-at, 5-tel, 10%-kal), said on their last word:
 * the suffix was written for the words its writer had in mind, so its harmony stays, but the stem of the last word
 * changes (három, hármat; hét, hetet; tíz, tizet; ezer, ezret; kettő, kettes, kétszer) and the instrumental and the
 * translative assimilate (öt, öttel; egy, eggyel; kettő, kettővel).
 */
std::u32string attach(std::u32string words, std::u32string suffix, bool number = true) {
  if (words.empty() || suffix.empty()) {
    return words + suffix;
  }
  if (words.ends_with(U"két") && !suffix.starts_with(U"sz")) {
    words.replace(words.size() - 3, 3, U"kettő"); // két, the count, said alone before a suffix: kettőtől
  }
  if (number && !is_invariant(suffix)) {
    suffix = harmonized(words, suffix);
  }
  // -val/-vel and -vá/-vé: after a vowel with v, after a consonant doubling it
  for (std::u32string_view ending : {U"al", U"el", U"á", U"é"}) {
    if (assimilating(suffix, ending)) {
      std::u32string tail(ending);
      return is_vowel(words.back()) ? lengthened(words) + U"v" + tail : doubled_end(words) + tail;
    }
  }
  // 40-50-el: -el and -al written for -vel and -val after a consonant, ötvennel
  if (number && (suffix == U"el" || suffix == U"al") && !is_vowel(words.back())) {
    return doubled_end(words) + suffix;
  }
  if (suffix.starts_with(U"sz") && words.ends_with(U"kettő")) {
    words.replace(words.size() - 5, 5, U"két"); // kétszer, kétszeres; harmonized again, as két is not rounded
    return words + (number ? harmonized(words, suffix) : suffix);
  }
  if (is_vowel(suffix[0])) {
    char32_t first = suffix[0];
    if (words.ends_with(U"három") && strings::contains(std::u32string_view(U"aáou"), first)) {
      words.replace(words.size() - 5, 5, U"hárm"); // hármat, hármas, hárman, hármon
    } else if (words.ends_with(U"hét") && first == U'e') {
      words.replace(words.size() - 3, 3, U"het"); // hetet, hetes, heten
    } else if (words.ends_with(U"tíz") && first == U'e' && suffix.size() == 2 && suffix[1] == U't') {
      words.replace(words.size() - 3, 3, U"tiz"); // tizet; but tízes, tízen
    } else if (words.ends_with(U"ezer") && first == U'e') {
      words.replace(words.size() - 4, 4, U"ezr"); // ezret, ezres, ezren
    } else if (words.ends_with(U"kettő") && first == U'e') {
      words.replace(words.size() - 5, 5, U"kett"); // kettes, ketten
    } else if (is_vowel(words.back())) {
      // millió-t written millió-at: the link vowel goes; nulla-as: nullás
      bool linked = suffix.size() == 2 && (suffix[1] == U't' || suffix[1] == U's');
      if (linked) {
        suffix.erase(0, 1);
      }
    }
  } else if (!is_vowel(words.back()) && (suffix == U"t" || suffix == U"s") &&
             (number || suffix == U"s" || !strings::contains(std::u32string_view(U"rlnjszy"), words.back()))) {
    // 3-t, 6-s, km-s: the link vowel the writer left out; kilométert, but kilométeres
    bool back = is_back(words);
    char32_t link =
        !back ? (words.ends_with(U"öt") ? U'ö' : U'e') :
                (words.ends_with(U"hat") || words.ends_with(U"milliárd") || words.ends_with(U"század") ? U'o' : U'a');
    if (words.ends_with(U"három")) {
      words.replace(words.size() - 5, 5, U"hárm");
    }
    suffix.insert(0, 1, link);
  }
  // óra, órakor: -kor and -ként leave the vowel short
  return (suffix.starts_with(U"kor") || suffix.starts_with(U"ként") ? words : lengthened(words)) + suffix;
}

// Whether letters after a number and a hyphen are a suffix (2024-ben, 5-ször, 3-asok) rather than a word of a
// compound (7-országos, 4-exkluzív): short, or starting as the longer suffixes do
bool is_suffix(std::u32string_view letters) {
  for (std::u32string_view word : kNumberStarts) {
    if (letters.starts_with(word) && letters != U"öt") {
      return false;
    }
  }
  if (letters.size() <= 5) {
    return true;
  }
  for (std::u32string_view start : kSuffixStarts) {
    if (letters.starts_with(start)) {
      return true;
    }
  }
  return false;
}

// The suffix written after a match with a hyphen: the ben of 2024-ben; empty if none
std::u32string hyphen_suffix(const Match& match) {
  std::u32string_view text = match.text;
  size_t hyphen = text.rfind(U'-');
  if (hyphen == std::u32string_view::npos || hyphen + 1 >= text.size()) {
    return U"";
  }
  std::u32string_view suffix = text.substr(hyphen + 1);
  return std::ranges::all_of(suffix, [](char32_t c) { return unicode::islower(c); }) && is_suffix(suffix) ?
             std::u32string(suffix) :
             U"";
}

// ------------------------
// ----- Number words -----
// ------------------------

// Below a thousand, in one word: kétszázhuszonnégy. After a higher group, 100 is egyszáz; as a count, 2 is két.
std::u32string below_thousand(uint64_t n, bool after_higher, bool count) {
  std::u32string words;
  uint64_t hundreds = n / 100, tens = n / 10 % 10, ones = n % 10;
  if (hundreds == 1) {
    words = after_higher ? U"egyszáz" : U"száz";
  } else if (hundreds > 1) {
    words = (hundreds == 2 ? U"két" : std::u32string(kOnes[hundreds])) + U"száz";
  }
  if (tens > 0) {
    words += ones > 0 ? kTensBefore[tens] : kTens[tens];
  }
  if (ones > 0) {
    words += ones == 2 && count ? U"két" : std::u32string(kOnes[ones]);
  }
  return words;
}

/**
 * AkH. 12: up to 2000 one word (ezerkilencszázkilencvenkilenc), above it a hyphen between the non-zero groups of three
 * digits (kétezer-huszonnégy, egymillió-kétszázezer). As a count, a final 2 is két: két ember, tizenkét fő.
 */
std::u32string cardinal(uint64_t n, bool count = false) {
  if (n == 0) {
    return U"nulla";
  }
  if (n < 1000) {
    return below_thousand(n, false, count);
  }
  if (n <= 2000) {
    return (n < 2000 ? U"ezer" : U"kétezer") + below_thousand(n % 1000, true, count);
  }
  std::vector<std::u32string> parts;
  uint64_t rest = n;
  for (auto [scale, name] : kGroups) {
    uint64_t group = rest / scale;
    rest %= scale;
    if (group == 0) {
      continue;
    }
    bool first = parts.empty();
    // ezer at the start, egyezer after a higher group; egymillió always
    std::u32string head = group == 1 && scale == 1000 && first ? U"" : below_thousand(group, false, true);
    parts.push_back(head + std::u32string(name));
  }
  if (rest > 0) {
    // After a hyphen, száz: ötezer-százhatvankét. AkH. 12 writes kétezer-egyszáz, but the readers of the corpus say
    // száz 13 times to 10.
    parts.push_back(below_thousand(rest, false, count));
  }
  return join(parts, U"-");
}

// első, második, harmadik, tizenkettedik, huszadik, kétezer-huszonnegyedik, egymilliomodik
std::u32string ordinal(uint64_t n) {
  if (n == 1) {
    return U"első";
  }
  if (n == 2) {
    return U"második";
  }
  std::u32string words = cardinal(n);
  for (const auto& [end, form] : kOrdinalEnds) {
    if (words.ends_with(end)) {
      return words.substr(0, words.size() - end.size()) + form;
    }
  }
  return words;
}

// The ordinal of a day of a month, as its possessive: elseje, másodika, tizenötödike
std::u32string day_of_month(uint64_t n) {
  if (n == 1) {
    return U"elseje";
  }
  std::u32string words = ordinal(n);
  return words + (is_back(words) ? U"a" : U"e");
}

/**
 * A day of a month with the suffix written after its digits: 15-én, tizenötödikén; 1-jétől, elsejétől; 15-i,
 * tizenötödikei; 15-ig, tizenötödikéig. The possessive the writer wrote (-a, -je, -á, -é) is said by the day.
 */
std::u32string day_with(uint64_t n, std::u32string_view suffix) {
  std::u32string words = day_of_month(n);
  if (suffix.starts_with(U'j')) {
    suffix.remove_prefix(1);
  }
  if (!suffix.empty() && strings::contains(kPossessiveVowels, suffix[0])) {
    suffix.remove_prefix(1);
  }
  if (suffix.empty()) {
    return words;
  }
  if (suffix == U"i") {
    return words + U"i";
  }
  // The harmony of the day: másodikától, tizenötödikétől
  std::u32string tail(suffix);
  bool back = is_back(words);
  for (char32_t& c : tail) {
    if (c == U'ó' || c == U'ő') {
      c = back ? U'ó' : U'ő';
    } else if (c == U'o' || c == U'ö') {
      c = back ? U'o' : U'ö';
    } else if (c == U'a' || c == U'e') {
      c = back ? U'a' : U'e';
    }
  }
  return lengthened(words) + tail;
}

// Whether a suffix marks a day of a month: 15-én, 1-jén, 20-án, 1-jétől, 3-áig, 15-ei
bool is_day_suffix(std::u32string_view suffix) {
  if (suffix.starts_with(U'j') && suffix.size() > 1 && strings::contains(kPossessiveVowels, suffix[1])) {
    return true;
  }
  return suffix.size() > 1 && (suffix[0] == U'á' || suffix[0] == U'é') &&
         (suffix[1] == U'n' || suffix.substr(1).starts_with(U"tól") || suffix.substr(1).starts_with(U"től") ||
          suffix.substr(1).starts_with(U"ig"));
}

// The denominator of a fraction: harmad, negyed, század; 2 is ketted
std::u32string denominator(uint64_t n) {
  if (n == 2) {
    return U"ketted";
  }
  std::u32string words = ordinal(n);
  return words.substr(0, words.size() - 2);
}

// Whether a number's integer part is empty or fits 18 digits, so its words can say it: longer ones are read digit by digit
bool fits(const Number& number) {
  return number.integer.empty() || parse_value(number.integer);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// The length of a clock time at the start of a text (8.30, 16:00), or 0
size_t clock_at(std::u32string_view text) {
  size_t colon = digits_end(text, 0);
  if (colon == 0 || colon > 2 || colon + 3 > text.size() || (text[colon] != U':' && text[colon] != U'.') ||
      digits_end(text, colon + 1) != colon + 3) {
    return 0;
  }
  return colon + 3;
}

// Whether a text ends with a clock time: the 8.00 of 8.00-
bool clock_before(std::u32string_view text) {
  for (size_t length : {size_t{5}, size_t{4}}) {
    if (text.size() >= length && clock_at(text.substr(text.size() - length)) == length &&
        (text.size() == length || !unicode::isdigit(text[text.size() - length - 1]))) {
      return true;
    }
  }
  return false;
}

// Whether a clock time is the end of a span from the one before: the 16:30-ig of 8:00–16:30-ig, as written or already
// read (tizenhat óra harmincig)
bool is_until(std::u32string_view text) {
  size_t end = clock_at(text);
  if (end > 0) {
    return text.substr(end).starts_with(U"-ig") || text.substr(end).starts_with(U" óráig");
  }
  auto words = first_words(text, 4);
  for (size_t i = 1; i < std::min<size_t>(words.size(), 4); ++i) {
    if (stripped(words[i - 1]) == U"óra" && stripped(words[i]).ends_with(U"ig")) {
      return true;
    }
    if (stripped(words[i]).starts_with(U"óráig")) {
      return true;
    }
  }
  return false;
}

// Whether a word is a day of a month from which a span runs: elsejétől, tizenötödikétől (március 1-től 15-ig)
bool is_day_from(std::u32string_view word) {
  return word.starts_with(U"elsejé") || word.ends_with(U"dikától") || word.ends_with(U"dikétől");
}

// Whether the number a match ends with counts the word after it: 2 ember, két ember; but 2 után, kettő után
bool counts_next(const Match& match) {
  std::u32string_view tail = match.context.tail();
  // A range counts what its second number counts: 2-3 nap, két-három nap
  if (tail.starts_with(U'-') || tail.starts_with(U'–')) {
    size_t end = digits_end(tail, 1);
    if (end > 1) {
      tail.remove_prefix(end);
    }
  }
  size_t start = skip_space(tail, 0);
  if (start == 0 || start >= tail.size() || !unicode::islower(tail[start])) {
    return false;
  }
  size_t end = start;
  while (end < tail.size() && unicode::isalpha(tail[end])) {
    end++;
  }
  return !kAlone.contains(std::u32string(tail.substr(start, end - start)));
}

// --------------------
// ----- Patterns -----
// --------------------

/**
 * A match of a base pattern with the suffix written after it with a hyphen: 2024-ben, 10%-kal, 5 Ft-ot, 8:30-kor. The
 * base sees the text up to the hyphen, and its match must end there; the reading says the suffix (see attach).
 */
class SuffixedPattern : public Pattern {
public:
  // @param kind the kind it runs with, if not the base's: before codes take 2024-ben
  explicit SuffixedPattern(std::unique_ptr<Pattern> base, std::optional<Kind> kind = std::nullopt)
      : Pattern(kind.value_or(base->kind())), base_(std::move(base)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!unicode::isdigit(text[position]) && !strings::contains(std::u32string_view(U"%€$£'’IVX+"), text[position])) {
      return std::nullopt;
    }
    // ponytail: looks 40 characters ahead for the hyphen; a longer amount (rare) goes without its suffix
    size_t limit = std::min(text.size(), position + 40), hyphen = position + 1;
    while (hyphen < limit &&
           !(text[hyphen] == U'-' && hyphen + 1 < text.size() && unicode::islower(text[hyphen + 1]))) {
      hyphen++;
    }
    if (hyphen >= limit) {
      return std::nullopt;
    }
    // '90-es: the apostrophe of a short year goes with the number
    size_t start = text[position] == U'\'' || text[position] == U'’' ? position + 1 : position;
    if (start == hyphen) {
      return std::nullopt;
    }
    // 1555 -ben: a space slipped in before the hyphen
    size_t base_end = hyphen > start + 1 && text[hyphen - 1] == U' ' ? hyphen - 1 : hyphen;
    auto found = base_->match(text.substr(0, base_end), start);
    if (!found || found->span.end != base_end) {
      return std::nullopt;
    }
    size_t end = hyphen + 1;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    if (!is_suffix(text.substr(hyphen + 1, end - hyphen - 1))) {
      return std::nullopt;
    }
    found->span = {position, end};
    return found;
  }

private:
  std::unique_ptr<Pattern> base_;
};

/**
 * A date with its month written as a word: március 15., 2024. március 15-én, március 15–17-én. Its numbers are the
 * day, the month, the year if written, and a second day if a range.
 */
class MonthDatePattern : public Pattern {
public:
  MonthDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    std::optional<Number> year;
    size_t at = position;
    // 2024. március
    if (unicode::isdigit(text[at])) {
      size_t end = digits_end(text, at);
      if (end - at != 4 || end >= text.size() || text[end] != U'.') {
        return std::nullopt;
      }
      year = digits_at(text, at);
      at = skip_space(text, end + 1);
      if (at == end + 1) {
        return std::nullopt;
      }
    }
    size_t month = 0, name_end = at;
    for (size_t m = 0; m < kMonths.size() && !month; ++m) {
      const std::u32string& name = kMonths[m];
      if (text.size() - at >= name.size() && strings::to_lower(text.substr(at, name.size())) == name) {
        month = m + 1;
        name_end = at + name.size();
      }
    }
    if (!month) {
      return std::nullopt;
    }
    size_t day = skip_space(text, name_end);
    if (day == name_end || day >= text.size() || !unicode::isdigit(text[day])) {
      return std::nullopt;
    }
    size_t day_end = digits_end(text, day);
    Number first = digits_at(text, day);
    if (day_end - day > 2 || value(first) < 1 || value(first) > 31) {
      return std::nullopt;
    }
    Match date{.kind = Kind::DATE, .numbers = {first, Number{.integer = to_digits(month)}}};
    if (year) {
      date.numbers.push_back(*year);
    }
    size_t end = day_end;
    // március 15–17-én: a range of days
    if (end + 1 < text.size() && (text[end] == U'-' || text[end] == U'–') && unicode::isdigit(text[end + 1])) {
      size_t second_end = digits_end(text, end + 1);
      Number second = digits_at(text, end + 1);
      if (second_end - end - 1 <= 2 && value(second) > value(first) && value(second) <= 31) {
        if (!year) {
          date.numbers.push_back(Number{});
        }
        date.numbers.push_back(second);
        end = second_end;
      }
    }
    if (end < text.size() && text[end] == U'.') {
      end++;
    } else if (end + 1 < text.size() && text[end] == U'-' && unicode::islower(text[end + 1])) {
      end++;
      while (end < text.size() && unicode::isalpha(text[end])) {
        end++;
      }
    } else if (end < text.size() && unicode::isalnum(text[end])) {
      return std::nullopt;
    }
    date.span = {position, end};
    return date;
  }
};

/**
 * A clock time followed by the word óra with its suffix, which it reads: 10.30 órakor, 14:00 óráig. Its text ends with
 * the word.
 */
class TimeWordPattern : public Pattern {
public:
  TimeWordPattern() : Pattern(Kind::TIME), base_(kNotation) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto found = base_.match(text, position);
    if (!found) {
      return std::nullopt;
    }
    size_t end = found->span.end;
    if (!text.substr(end).starts_with(U" óra") && !text.substr(end).starts_with(U" órá")) {
      return std::nullopt;
    }
    end += 4;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    found->span.end = end;
    return found;
  }

private:
  TimePattern base_;
};

/**
 * 2:09.02, 1:52,43: a race time of minutes, seconds, and their fraction. A TIME match with the separator ′ and the
 * unit min: its numbers are the minutes and the seconds with their fraction.
 */
class RaceTimePattern : public Pattern {
public:
  RaceTimePattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,:")) {
      return std::nullopt;
    }
    size_t colon = digits_end(text, position);
    if (colon == position || colon - position > 2 || colon >= text.size() || text[colon] != U':') {
      return std::nullopt;
    }
    size_t mark = digits_end(text, colon + 1);
    if (mark - colon != 3 || mark + 1 >= text.size() || (text[mark] != U'.' && text[mark] != U',') ||
        !unicode::isdigit(text[mark + 1])) {
      return std::nullopt;
    }
    size_t end = digits_end(text, mark + 1);
    if (end - mark > 4 || (end < text.size() && (unicode::isalnum(text[end]) || text[end] == U':'))) {
      return std::nullopt;
    }
    Number seconds = digits_at(text, colon + 1);
    seconds.fraction = std::u32string(text.substr(mark + 1, end - mark - 1));
    seconds.decimal_mark = text[mark];
    seconds.span.end = end;
    return Match{.kind = Kind::TIME,
                 .span = {position, end},
                 .numbers = {digits_at(text, position), seconds},
                 .unit = U"min",
                 .separator = U'′'};
  }
};

// 1–3. hely, 12–15. o.: a range of ordinals with a dot after the second only. Its separator is '-'.
class DashOrdinalRangePattern : public Pattern {
public:
  DashOrdinalRangePattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,-")) {
      return std::nullopt;
    }
    size_t dash = digits_end(text, position);
    if (dash == position || dash - position > 3 || dash + 1 >= text.size() ||
        (text[dash] != U'-' && text[dash] != U'–') || !unicode::isdigit(text[dash + 1])) {
      return std::nullopt;
    }
    size_t dot = digits_end(text, dash + 1);
    if (dot - dash > 4 || dot >= text.size() || text[dot] != U'.' || (dot + 1 < text.size() && text[dot + 1] != U' ')) {
      return std::nullopt;
    }
    // Followed by a word in lower case: not 2020–2024. Az
    size_t next = skip_space(text, dot + 1);
    if (next >= text.size() || !unicode::islower(text[next])) {
      return std::nullopt;
    }
    return Match{.kind = Kind::ORDINAL,
                 .span = {position, dot + 1},
                 .numbers = {digits_at(text, position), digits_at(text, dash + 1)},
                 .suffix = U".",
                 .separator = U'-'};
  }
};

// 1 000. hely, 1.000. hely: a grouped number with the dot of an ordinal, before the word it ranks
class GroupedOrdinalPattern : public Pattern {
public:
  GroupedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,/-")) {
      return std::nullopt;
    }
    size_t end = digits_end(text, position);
    if (end == position || end - position > 3) {
      return std::nullopt;
    }
    std::u32string integer(text.substr(position, end - position));
    while (end + 4 <= text.size() && strings::contains(std::u32string_view(U". \u00a0\u202f"), text[end]) &&
           digits_end(text, end + 1) == end + 4) {
      integer += text.substr(end + 1, 3);
      end += 4;
    }
    bool ranked =
        end + 2 < text.size() && text[end] == U'.' && text[end + 1] == U' ' && unicode::islower(text[end + 2]);
    if (integer.size() < 4 || !ranked) {
      return std::nullopt;
    }
    Number number{.span = {position, end}, .integer = integer, .grouped = true};
    return Match{.kind = Kind::ORDINAL, .span = {position, end + 1}, .numbers = {number}, .suffix = U"."};
  }
};

// I-III. osztály, XX–XXI. század: a range of Roman ordinals, its dot after the second, before the word they rank
class RomanRangePattern : public Pattern {
public:
  RomanRangePattern() : Pattern(Kind::ROMAN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position > 0 && unicode::isalnum(text[position - 1])) {
      return std::nullopt;
    }
    auto numeral_end = [&](size_t from) {
      size_t end = from;
      while (end < text.size() && strings::contains(std::u32string_view(U"IVXLC"), text[end])) {
        end++;
      }
      return end;
    };
    size_t dash = numeral_end(position);
    if (dash == position || dash >= text.size() || (text[dash] != U'-' && text[dash] != U'–')) {
      return std::nullopt;
    }
    size_t dot = numeral_end(dash + 1);
    bool ranked = dot > dash + 1 && dot + 2 < text.size() && text[dot] == U'.' && text[dot + 1] == U' ' &&
                  unicode::islower(text[dot + 2]);
    if (!ranked) {
      return std::nullopt;
    }
    auto from = roman_value(text.substr(position, dash - position));
    auto to = roman_value(text.substr(dash + 1, dot - dash - 1));
    if (!from || !to || *from >= *to) {
      return std::nullopt;
    }
    return Match{.kind = Kind::ROMAN,
                 .span = {position, dot + 1},
                 .numbers = {{.span = {position, dash}, .integer = to_digits(*from)},
                             {.span = {dash + 1, dot}, .integer = to_digits(*to)}},
                 .suffix = U"."};
  }
};

// (06 1) 234-5678, (06-30) 123-4567: the trunk zero and the area code in parentheses
class ParenthesizedPhonePattern : public Pattern {
public:
  ParenthesizedPhonePattern() : Pattern(Kind::PHONE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (text[position] != U'(' || position + 1 >= text.size() || text[position + 1] != U'0') {
      return std::nullopt;
    }
    std::vector<Number> numbers;
    // the groups and what may follow each: 06, a space or hyphen; the area code, ") "; then the number
    constexpr std::array<std::pair<size_t, size_t>, 4> kLengths = {{{2, 2}, {1, 2}, {3, 3}, {3, 4}}};
    size_t at = position + 1;
    for (size_t i = 0; i < kLengths.size(); ++i) {
      size_t end = digits_end(text, at);
      if (end - at < kLengths[i].first || end - at > kLengths[i].second) {
        return std::nullopt;
      }
      numbers.push_back({.span = {at, end}, .integer = std::u32string(text.substr(at, end - at))});
      at = end;
      if (i == 0 && at < text.size() && (text[at] == U' ' || text[at] == U'-')) {
        at++;
      } else if (i == 1 && text.substr(at).starts_with(U") ")) {
        at += 2;
      } else if (i == 2 && at < text.size() && (text[at] == U' ' || text[at] == U'-')) {
        at++;
      } else if (i < 3) {
        return std::nullopt;
      }
    }
    if (at < text.size() && unicode::isalnum(text[at])) {
      return std::nullopt;
    }
    return Match{.kind = Kind::PHONE, .span = {position, at}, .numbers = numbers};
  }
};

// 4.14.: a month and its day, each with a dot and no space. Its numbers are the day and the month.
class MonthDayPattern : public Pattern {
public:
  MonthDayPattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,/-")) {
      return std::nullopt;
    }
    size_t dot = digits_end(text, position);
    if (dot == position || dot - position > 2 || dot >= text.size() || text[dot] != U'.') {
      return std::nullopt;
    }
    size_t end = digits_end(text, dot + 1);
    if (end - dot != 3 || end >= text.size() || text[end] != U'.' ||
        (end + 1 < text.size() && unicode::isalnum(text[end + 1]))) {
      return std::nullopt;
    }
    Number month = digits_at(text, position), day = digits_at(text, dot + 1);
    if (value(month) < 1 || value(month) > 12 || value(day) < 1 || value(day) > 31) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DATE, .span = {position, end + 1}, .numbers = {day, month}, .separator = U'.'};
  }
};

// 2024.03.15., 2024. 03. 15.: a date with the year first; its numbers are the day, the month, and the year
class YearFirstDatePattern : public Pattern {
public:
  YearFirstDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    // Online2019.04.14.: also right after a word, as a date line follows a site's name
    if (position > 0 &&
        (unicode::isdigit(text[position - 1]) || strings::contains(std::u32string_view(U".,/-"), text[position - 1]))) {
      return std::nullopt;
    }
    size_t year_end = digits_end(text, position);
    if (year_end - position != 4 || year_end >= text.size() || text[year_end] != U'.') {
      return std::nullopt;
    }
    size_t month = skip_space(text, year_end + 1);
    size_t month_end = digits_end(text, month);
    if (month_end == month || month_end - month > 2 || month_end >= text.size() || text[month_end] != U'.') {
      return std::nullopt;
    }
    size_t day = skip_space(text, month_end + 1);
    size_t day_end = digits_end(text, day);
    if (day_end == day || day_end - day > 2 || (month > year_end + 1) != (day > month_end + 1)) {
      return std::nullopt;
    }
    Number y = digits_at(text, position), m = digits_at(text, month), d = digits_at(text, day);
    if (value(m) < 1 || value(m) > 12 || value(d) < 1 || value(d) > 31) {
      return std::nullopt;
    }
    size_t end = day_end;
    if (end < text.size() && text[end] == U'.') {
      end++;
    } else if (end + 1 < text.size() && text[end] == U'-' && unicode::islower(text[end + 1])) {
      end++;
      while (end < text.size() && unicode::isalpha(text[end])) {
        end++;
      }
    } else if (end < text.size() && (unicode::isalnum(text[end]) || text[end] == U'.')) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DATE, .span = {position, end}, .numbers = {d, m, y}, .separator = U'.'};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Hungarian final : public PatternLanguage {
public:
  Hungarian() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<MonthDatePattern>());
    add_pattern(std::make_unique<YearFirstDatePattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<IsoDatePattern>()));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<DatePattern>(kDateFormat)));
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<ParenthesizedPhonePattern>());
    add_pattern(std::make_unique<DatePattern>(kSlashDateFormat));
    add_pattern(std::make_unique<MonthDayPattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<SecondsPattern>()));
    add_pattern(std::make_unique<SecondsPattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<PhonePattern>(format)));
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<FractionPattern>()));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<RaceTimePattern>()));
    add_pattern(std::make_unique<RaceTimePattern>());
    add_pattern(std::make_unique<TimeWordPattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<TimePattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<MoneyPattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<ScalePattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<PercentPattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<UnitPattern>(kNotation)));
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DashOrdinalRangePattern>());
    add_pattern(std::make_unique<GroupedOrdinalPattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<DotOrdinalPattern>(true)));
    add_pattern(std::make_unique<DotOrdinalPattern>(true, true));
    add_pattern(std::make_unique<RomanRangePattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<RomanPattern>()));
    add_pattern(std::make_unique<RomanPattern>(true));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<NumberPattern>(kNotation), Kind::ORDINAL));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<CodePattern>(kNotation)));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 2,5 óra: két és fél óra; 1,5 kilométer: másfél kilométer
    if (number.fraction == U"5" && match.kind == Kind::NUMBER &&
        kHalves.contains(strings::to_lower(match.context.after()))) {
      return half(number);
    }
    // 2-5 kg, 12-15 fő: the first number of a range of amounts counts as the last does
    bool amount = match.kind == Kind::UNIT || match.kind == Kind::MONEY || match.kind == Kind::PERCENT ||
                  match.kind == Kind::FRACTION;
    bool counting = match.kind == Kind::NUMBER || match.kind == Kind::ORDINAL || match.kind == Kind::RANGE;
    return number_words(number, amount || (counting && counts_next(match)));
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::u32string read_code(const Match& match) const override {
    // M3-as: M hármas; MP3: MP három
    std::u32string suffix = hyphen_suffix(match);
    if (suffix.empty()) {
      return PatternLanguage::read_code(match);
    }
    Match code = match;
    code.text = match.text.substr(0, match.text.size() - suffix.size() - 1);
    std::u32string words = PatternLanguage::read_code(code);
    return unicode::isdigit(code.text.back()) ? attach(words, suffix) : words + U"-" + suffix;
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 06 30 123 4567: nulla hat harminc százhuszonhárom negyvenöt hatvanhét; +36 70/338-4534: plusz harminchat ...
    if (match.kind == Kind::PHONE && match.text[0] != U'0' && match.text[0] != U'+' && match.text[0] != U'(') {
      return std::nullopt; // 14 478 430: a grouped number, for the number patterns
    }
    std::vector<std::u32string> words;
    if (match.text.starts_with(U"+36")) {
      words.emplace_back(U"plusz harminchat");
    }
    for (const auto& number : match.numbers) {
      const std::u32string& group = number.integer;
      if (group.size() == 4 && group[0] == U'0' && group.ends_with(U"00")) {
        words.emplace_back(U"nulla " + cardinal(value(number))); // 0800: nulla nyolcszáz
      } else if (group.size() == 4 && group[0] == U'0') {
        // 0267: nulla kettő hatvanhét
        words.emplace_back(U"nulla " + std::u32string(kOnes[group[1] - U'0']) + U" " + pair_words(group.substr(2)));
      } else if (group.size() == 4 || group.size() == 7) {
        for (size_t i = 0; i < group.size(); i += 2) {
          words.push_back(pair_words(group.substr(i, std::min<size_t>(2, group.size() - i))));
        }
      } else {
        words.push_back(pair_words(group));
      }
    }
    // 0267 352 552-es: the suffix on its last group
    words.back() = attach(words.back(), hyphen_suffix(match));
    return join(words);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    const Number& number = match.numbers[0];
    std::u32string suffix = hyphen_suffix(match);
    if (suffix.empty()) {
      return read_number(number, match);
    }
    if (number.fraction.empty() && fits(number) &&
        (suffix == U"ik" || suffix == U"odik" || suffix == U"edik" || suffix == U"adik" || suffix == U"ödik")) {
      return ordinal(value(number)); // 2-ik: második
    }
    if (number.fraction.empty() && value(number) >= 1 && value(number) <= 31 &&
        (is_day_suffix(suffix) || (suffix == U"ig" && is_day_from(match.context.before())))) {
      return day_with(value(number), suffix); // 15-én: tizenötödikén
    }
    // okt. 12-i és 14-i: the second day after a day with -i, as the first was read
    std::u32string day = match.context.before(2);
    if (suffix == U"i" && number.fraction.empty() && value(number) >= 1 && value(number) <= 31 &&
        (match.context.before() == U"és" || match.context.before() == U"vagy") &&
        (day == U"elsejei" || day.ends_with(U"dikai") || day.ends_with(U"dikei"))) {
      return day_with(value(number), suffix);
    }
    return attach(number_words(number, false), suffix);
  }

  std::optional<std::u32string> read_date(const Match& match) const override {
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (month < 1 || month > 12 || day < 1 || day > kDays[month - 1]) {
      return std::nullopt; // február 30.
    }
    std::u32string suffix = hyphen_suffix(match);
    std::u32string words;
    if (numbers.size() > 2 && !numbers[2].integer.empty()) {
      words = cardinal(value(numbers[2])) + U" "; // 2024. március 15.: kétezer-huszonnégy március tizenötödike
    }
    std::u32string name = kMonths[month - 1];
    if (unicode::isupper(match.text.front())) {
      name[0] = unicode::toupper(name[0]); // Május 1-jén: Május elsején, as written
    }
    words += name + U" ";
    if (numbers.size() == 4) { // március 15–17-én: tizenötödikétől tizenhetedikéig
      uint64_t last = value(numbers[3]);
      if (match.context.after().starts_with(U"között")) {
        return words + day_of_month(day) + U" és " + day_of_month(last); // március 15–17. között
      }
      if (suffix.empty() || is_day_suffix(suffix) || suffix == U"ig") {
        return words + day_with(day, U"tól") + U" " + day_with(last, U"ig");
      }
      return words + day_of_month(day) + U"-" + day_with(last, suffix);
    }
    return words + (suffix.empty() ? day_of_month(day) : day_with(day, suffix));
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    if ((match.numbers.size() == 3 && a >= b) || !std::ranges::all_of(match.numbers, fits)) {
      return std::nullopt;
    }
    std::u32string suffix = hyphen_suffix(match);
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    // Seasons: 2023/2024-es, 1998/99-es
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    if (years) {
      return cardinal(a) + U"–" + attach(cardinal(b), suffix);
    }
    if (a >= b || b > 100 || b < 2) {
      return attach(cardinal(a) + U" per " + cardinal(b), suffix); // 123/2024: százhuszonhárom per kétezer-huszonnégy
    }
    // '48/49-es: negyvennyolc–negyvenkilences
    if (!suffix.empty() && b == a + 1 && first.size() == 2 && second.size() == 2) {
      return cardinal(a) + U"–" + attach(cardinal(b), suffix);
    }
    // 4/9-es: négy per kilences; but 2/3-a: két harmada, 1/3-án: egy harmadán
    bool adjective =
        suffix.size() >= 2 && suffix[1] == U's' && strings::contains(std::u32string_view(U"aeoö"), suffix[0]);
    if (!suffix.empty() && (adjective || !strings::contains(std::u32string_view(U"aáeéj"), suffix[0]))) {
      return cardinal(a) + U" per " + attach(cardinal(b), suffix);
    }
    // 1/2 liter: fél liter; 3/4 liter: háromnegyed liter; 2/3: két harmad
    bool noun = counts_next(match) && suffix.empty();
    if (noun && a == 1 && b == 2) {
      return U"fél";
    }
    std::u32string head = cardinal(a, true);
    return noun ? head + denominator(b) : attach(head + U" " + denominator(b), suffix);
  }

  std::optional<std::u32string> read_primes(const Match& match) const override {
    // 2:09.02: két perc kilenc egész két század másodperc; 26:11 percig: the -ig of its word goes to the seconds
    std::u32string words =
        cardinal(value(match.numbers[0]), true) + U" perc " + number_words(match.numbers[1], true) + U" ";
    return words + attach(U"másodperc", match.text.ends_with(U"percig") ? U"ig" : hyphen_suffix(match), false);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3 || !fits_clock(match)) {
      if (match.numbers.size() == 3 && match.separator == U':') {
        // 1:05:30: egy óra öt perc harminc másodperc
        return cardinal(value(match.numbers[0]), true) + U" óra " + cardinal(value(match.numbers[1]), true) +
               U" perc " + cardinal(value(match.numbers[2]), true) + U" másodperc";
      }
      return std::nullopt;
    }
    std::u32string suffix = hyphen_suffix(match);
    // 10.30 órakor: the óra written after it, said after the hour (tíz óra harminckor)
    size_t ora = match.text.find(U" ór");
    if (ora != std::u32string_view::npos) {
      suffix = std::u32string(match.text.substr(ora + 4));
    }
    // 8.30 only with a word of time or a suffix, or on the hour: a decimal otherwise
    std::u32string before = match.context.before();
    // 8.00-16.30: a time in a range of times
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    bool dashed = tail.starts_with(U'-') || tail.starts_with(U'–');
    bool paired = (dashed && clock_at(tail.substr(1)) > 0) ||
                  ((head.ends_with(U'-') || head.ends_with(U'–')) && clock_before(head.substr(0, head.size() - 1)));
    // 12.48 és 14.05 óra között, 10.30-11.30 között (its dash read as és): paired with a time the words say is one,
    // or with a time already read (tíz óra harminc perc és 11.30)
    // (digits alone pair only quarter hours: 10.30-11.30 között, but not the prices 1.25 és 2.50 között)
    auto quarter = [](std::u32string_view minutes) {
      return minutes == U"00" || minutes == U"15" || minutes == U"30" || minutes == U"45";
    };
    if (tail.starts_with(U" és ")) {
      size_t other = clock_at(tail.substr(4));
      std::u32string_view rest = tail.substr(4 + other);
      auto next = first_words(tail.substr(4), 2);
      bool between =
          rest.starts_with(U" között") && quarter(match.numbers[1].integer) && quarter(tail.substr(4 + other - 2, 2));
      paired = paired || (other > 0 && (rest.starts_with(U" ór") || between)) ||
               (next.size() >= 2 && stripped(next[1]) == U"óra");
    }
    if (before == U"és") {
      std::u32string_view joined = head.substr(0, head.find_last_not_of(U" és") + 1);
      bool clocks =
          clock_before(joined) && quarter(joined.substr(joined.size() - 2)) && quarter(match.numbers[1].integer);
      paired = paired || clocks || match.context.before(2) == U"óra" || match.context.before(2) == U"perc";
    }
    // 12.43 perckor: the perc written after it
    bool minute_word = strings::to_lower(match.context.after()).starts_with(U"perc");
    bool cued = paired || minute_word || kTimeWords.contains(before) || ora != std::u32string_view::npos ||
                std::ranges::any_of(kWeekdays, [&](const auto& day) { return before.starts_with(day); });
    if (match.separator == U'.' && suffix.empty() && !cued && match.numbers[1].integer != U"00") {
      return std::nullopt;
    }
    uint64_t hours = value(match.numbers[0]), minutes = value(match.numbers[1]);
    std::u32string words = cardinal(hours, true) + U" óra";
    // (the joiner may already be read as the space before it)
    if (suffix.empty() && (dashed || tail.starts_with(U' ')) && is_until(tail.substr(1))) {
      suffix = is_back(minutes == 0 ? words : cardinal(minutes)) ? U"tól" : U"től"; // 8:00–16:30-ig: nyolc órától
    }
    if (minutes == 0) {
      return attach(words, suffix); // 14:00-tól: tizennégy órától
    }
    if (!suffix.empty()) {
      return words + U" " + attach(cardinal(minutes), suffix); // 8:30-kor: nyolc óra harminckor
    }
    return words + U" " + cardinal(minutes, true) + (minute_word ? U"" : U" perc");
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    if (!fits(match.numbers[0])) {
      return std::nullopt;
    }
    uint64_t n = value(match.numbers[0]);
    std::u32string next = strings::to_lower(match.context.after());
    // A 2.-at: a második with its suffix
    if (std::u32string suffix = hyphen_suffix(match); !suffix.empty()) {
      return attach(ordinal(n), suffix);
    }
    // 86 452 232.: the last group of a grouped number before the full stop, not an ordinal
    std::u32string_view head = match.context.head();
    if (match.suffix == U"." && match.numbers[0].integer.size() == 3 && head.size() > 1 && head.back() == U' ' &&
        unicode::isdigit(head[head.size() - 2])) {
      return std::nullopt;
    }
    // július 10. és 12.: the second day of a date, as its possessive
    std::u32string day = match.context.before(2);
    if (n >= 1 && n <= 31 && (match.context.before() == U"és" || match.context.before() == U"vagy") &&
        (day == U"elseje" || day.ends_with(U"dika") || day.ends_with(U"dike"))) {
      return day_of_month(n);
    }
    // ... Csoport 2024.: a text cut after a number with a dot reads it as the count it may be; after an article, an
    // ordinal (Ő lett a 3.)
    // (the dot that closes the text stays out of the match)
    if (match.suffix == U"." && match.context.tail().find_first_not_of(U" .") == std::u32string_view::npos &&
        !kArticles.contains(match.context.before())) {
      return cardinal(n);
    }
    // Kossuth utca 5.: a house number; Üllői út 323. szám
    if (match.suffix == U"." && (kStreets.contains(match.context.before()) || next == U"szám" || next == U"alatt")) {
      return cardinal(n);
    }
    // 2024. március: a year before its month
    if (std::ranges::find(kMonths, next) != kMonths.end()) {
      return cardinal(n);
    }
    // 2000. augusztusban, Budapest, 1970.,, 1862. Előadatott: a year before an inflected month, a comma, or a sentence
    std::u32string_view tail = match.context.tail();
    size_t word = tail.find_first_not_of(U" .");
    bool month = std::ranges::any_of(kMonths, [&](std::u32string_view name) { return next.starts_with(name); });
    if (match.suffix == U"." && is_year_value(n) &&
        (month || tail.starts_with(U',') || (word != std::u32string_view::npos && unicode::isupper(tail[word])))) {
      return cardinal(n);
    }
    return ordinal(n);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    if (match.numbers.size() == 2) {
      return ordinal(n) + U"–" + ordinal(value(match.numbers[1])); // I-III. osztály: első–harmadik osztály
    }
    // VII-es: hetes; III-at: hármat
    if (std::u32string suffix = hyphen_suffix(match); !suffix.empty()) {
      return attach(cardinal(n), suffix);
    }
    bool dot = match.text.ends_with(U'.');
    std::u32string_view tail = match.context.tail();
    const Span& numeral = match.numbers[0].span;
    bool letters = numeral.end - numeral.begin > 1;
    // a XX.: a text cut after a numeral, before its noun
    if (!dot && tail.starts_with(U'.') && is_sentence_end(tail, 1) &&
        (letters || kArticles.contains(match.context.before()))) {
      return ordinal(n);
    }
    auto role = roman_role(match, kRomanCues);
    std::u32string next = strings::to_lower(match.context.after());
    // Kovács V. Péter: one letter before a capitalized word is an initial, unless a regnal name
    std::u32string written = match.context.after();
    bool dotted = dot || tail.starts_with(U'.');
    std::u32string_view rest = dot ? tail : tail.substr(std::min<size_t>(tail.size(), 1));
    size_t start = skip_space(rest, 0);
    bool name = written.size() > 1 && unicode::isupper(written[0]) && unicode::islower(written[1]) &&
                rest.starts_with(U' ') && start < rest.size() && unicode::isalpha(rest[start]);
    // Kovács V. Péter, but és V. Károly: the word before, as written, capitalized
    auto heads = last_words(match.context.head(), 2);
    std::u32string previous(heads.empty() ? std::u32string_view() : stripped(heads.back()));
    // a surname: not the first word (unless a known surname), not a regnal name or Szent, and no mark between them
    std::u32string_view head = match.context.head();
    bool surname = previous.size() > 1 && unicode::isupper(previous[0]) && unicode::islower(previous[1]) &&
                   (heads.size() > 1 || kSurnames.contains(strings::to_lower(previous))) &&
                   head.ends_with(previous + U" ") && !kRomanNames.contains(strings::to_lower(previous)) &&
                   !kRomanCues.after.contains(strings::to_lower(previous)) && previous != U"Szent" &&
                   previous != U"Boldog";
    if (dotted && !letters && name && ((dot && !kRomanCues.after.contains(next)) || surname)) {
      return std::nullopt;
    }
    if (dot && (role || kRomanCues.after.contains(next) || (!next.empty() && unicode::isalpha(next[0])))) {
      // IV. Béla: negyedik Béla; XX. század: huszadik század; I. fokú: elsőfokú
      if (next == U"fokú" || next == U"rendű") {
        return n == 1 ? U"első" : n == 2 ? U"másod" : ordinal(n).substr(0, ordinal(n).size() - 2);
      }
      // I.DAN: apart from the word it touches
      return ordinal(n) + (!tail.empty() && unicode::isalpha(tail[0]) ? U" " : U"");
    }
    // Diablo IV, Baldur's Gate III: a title's number
    auto before = last_words(match.context.head(), 1);
    bool titled = !before.empty() &&
                  unicode::isupper(stripped(before.back()).empty() ? U' ' : stripped(before.back())[0]) && letters &&
                  !dot && match.text.find_first_not_of(U"IVX") == std::u32string_view::npos;
    if (!role && titled) {
      return cardinal(n);
    }
    if (!role) {
      return std::nullopt;
    }
    if (*role == RomanRole::NAME) {
      return ordinal(n); // Louis XIV: Louis tizennegyedik
    }
    return cardinal(n);
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    const std::u32string& noun = kCurrencies.at(std::u32string(match.unit));
    std::u32string suffix = hyphen_suffix(match);
    Number whole = number;
    if (std::ranges::all_of(whole.fraction, [](char32_t c) { return c == U'0'; })) {
      whole.fraction.clear(); // 5,00 €: öt euró
    }
    std::u32string amount = !match.scale.empty()   ? scaled(whole, match) :
                            whole.fraction == U"5" ? half(whole) :
                                                     number_words(whole, true);
    return with_suffix(amount, noun, suffix);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    std::u32string suffix = hyphen_suffix(match);
    return attach(scaled(number, match), suffix);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return with_suffix(number_words(number, true), U"százalék", hyphen_suffix(match));
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    // 1 A Mol: the article before a name, not amper
    std::u32string after = match.context.after();
    if (match.unit == U"A" && strings::contains(match.text, U' ') && !after.empty() && unicode::isupper(after[0])) {
      return std::nullopt;
    }
    // 2h 30m: két óra harminc perc
    std::u32string_view head = match.context.head();
    bool hours = head.size() > 2 && head.ends_with(U"h ") && unicode::isdigit(head[head.size() - 3]);
    if (match.unit == U"m" && (hours || head.ends_with(U"óra "))) {
      return number_words(number, true) + U" perc";
    }
    // 1,5 km: másfél kilométer
    std::u32string amount = number.fraction == U"5" ? half(number) : number_words(number, true);
    return with_suffix(amount, kUnits.at(std::u32string(match.unit)), hyphen_suffix(match));
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // 3x4: háromszor négy; the multiplier is said on the number before (see attach)
    if (match.kind == Kind::DIMENSION) {
      return U"-szor ";
    }
    // 50%-70%, 10€-20€: a range between amounts, not a minus
    std::u32string_view head = match.context.head();
    // 8:00–16:30-ig: nyolc órától tizenhat óra harmincig, the from on the first time
    if ((match.kind == Kind::RANGE || match.kind == Kind::SIGN) && clock_before(head) &&
        is_until(match.context.tail())) {
      return U" ";
    }
    // (50 % - 70 %: spaced as well, on both sides; 10 % -5 is a minus)
    bool spaced = head.ends_with(U' ') && match.context.tail().starts_with(U' ');
    std::u32string_view amount = spaced ? head.substr(0, head.find_last_not_of(U' ') + 1) : head;
    size_t sign = amount.size();
    if (match.kind == Kind::SIGN && sign > 1 && strings::contains(std::u32string_view(U"%€$£"), amount.back()) &&
        (unicode::isdigit(amount[sign - 2]) ||
         (sign > 2 && amount[sign - 2] == U' ' && unicode::isdigit(amount[sign - 3])))) {
      return U"–";
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    std::u32string_view tail = match.context.tail();
    std::u32string_view after = tail.substr(std::min(to.integer.size(), tail.size()));
    // 1990–95 között: ezerkilencszázkilencven és kilencvenöt között
    std::u32string second = match.context.after(2), third = match.context.after(3);
    if (second.starts_with(U"között") || third.starts_with(U"között")) {
      return U" és ";
    }
    // 8–16-ig: nyolctól tizenhatig
    // 2-8 évig terjedő: kettőtől nyolc évig
    bool term = match.context.after(2).ends_with(U"ig") && match.context.after(3) == U"terjedő";
    if (after.starts_with(U"-ig") || after.starts_with(U"-éig") || after.starts_with(U" óráig") || term) {
      return is_back(cardinal(value(from))) ? U"-tól " : U"-től ";
    }
    return joiners().range;
  }

private:
  // A number as words; as a count, its final 2 is két
  std::u32string number_words(const Number& number, bool count) const {
    if (!number.fraction.empty()) {
      // 3,14: három egész tizennégy század; 0,5: nulla egész öt tized
      std::u32string head = fits(number) ? cardinal(value(number), true) : digits(number.integer);
      const auto& fraction = number.fraction;
      if (fraction.size() > 6) {
        return head + U" egész " + digits(fraction);
      }
      return head + U" egész " + cardinal(parse_value(fraction).value_or(0), true) + U" " +
             std::u32string(kPlaces[fraction.size()]);
    }
    // 10800 forinton: whole; 0036 and numbers past 18 digits digit by digit
    auto n = parse_value(number.integer);
    if (!n || (number.integer.size() > 1 && number.integer[0] == U'0')) {
      return digits(number.integer);
    }
    // 2022 júniusában: a year is said alone, kettő
    bool year = number.integer.size() == 4 && !number.grouped && is_year_value(*n, 1000, 2100);
    return cardinal(*n, count && !year);
  }

  // 0,5: fél; 1,5: másfél; 2,5: két és fél
  std::u32string half(const Number& number) const {
    if (!fits(number)) {
      return number_words(number, true);
    }
    uint64_t whole = number.integer.empty() ? 0 : value(number);
    return whole == 0 ? U"fél" : whole == 1 ? U"másfél" : cardinal(whole, true) + U" és fél";
  }

  // 06, 30, 45: a group of a phone number; a leading zero said alone
  std::u32string pair_words(std::u32string_view group) const {
    if (group.size() > 1 && group[0] == U'0') {
      return U"nulla " + pair_words(group.substr(1));
    }
    return cardinal(parse_value(group).value_or(0));
  }

  // An amount with its scale: ötezer, tízmillió; két és fél milliárd; 0,5 millió: félmillió
  std::u32string scaled(const Number& number, const Match& match) const {
    const std::u32string& scale = kScales.at(std::u32string(match.scale));
    // az 1,5 millió: after az, the decimal as written
    if (number.fraction == U"5" && fits(number) && match.context.before() != U"az") {
      return number.integer.empty() || value(number) == 0 ? U"fél" + scale : half(number) + U" " + scale;
    }
    if (number.fraction.empty() && fits(number) && value(number) <= 2000) {
      return cardinal(value(number), true) + scale; // 5 ezer: ötezer
    }
    return number_words(number, true) + U" " + scale;
  }

  /**
   * An amount and the word of what it counts, with the suffix on the word: 10%-kal, tíz százalékkal. A one-word number
   * and a one-word unit fuse before -s, -nyi, -ú, -ű (AkH. 12, 119. §): 5%-os, ötszázalékos; but 25%-os, huszonöt
   * százalékos.
   */
  static std::u32string with_suffix(const std::u32string& amount, const std::u32string& noun,
                                    const std::u32string& suffix) {
    if (suffix.empty()) {
      return amount + U" " + noun;
    }
    bool adjective = suffix == U"s" || suffix == U"os" || suffix == U"es" || suffix == U"ös" || suffix == U"as" ||
                     suffix.starts_with(U"nyi") || suffix == U"ú" || suffix == U"ű";
    // (not Celsius-fok: a name, or a word with a hyphen, stays apart: öt Celsius-fokos)
    bool one_word = noun.find_first_of(U" -") == std::u32string::npos && !unicode::isupper(noun[0]);
    bool fuses = adjective && kSimple.contains(amount) && one_word;
    // 100 Mbps-os: the suffix the writer gave the abbreviation, in the harmony of the last word said (másodperces)
    size_t last = noun.rfind(U' ');
    std::u32string said =
        last == std::u32string::npos || is_invariant(suffix) ? suffix : harmonized(noun.substr(last + 1), suffix);
    return amount + (fuses ? U"" : U" ") + attach(noun, said, false);
  }
};
} // namespace

const Language& language() {
  static const Hungarian language;
  return language;
}

} // namespace verbalis::languages::hu
