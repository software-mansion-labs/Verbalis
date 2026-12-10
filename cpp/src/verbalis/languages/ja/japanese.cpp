#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace verbalis::languages::ja {

namespace {
using namespace text;

bool is_digit(char32_t c) {
  return (c >= U'0' && c <= U'9') || (c >= U'０' && c <= U'９');
}

bool is_letter(char32_t c) {
  return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z');
}

int digit_value(char32_t c) {
  return c <= U'9' ? static_cast<int>(c - U'0') : static_cast<int>(c - U'０');
}

// The character at i, or 0 past the end.
char32_t at(std::u32string_view s, size_t i) {
  return i < s.size() ? s[i] : 0;
}

char32_t before(std::u32string_view s, size_t i) {
  return i > 0 ? s[i - 1] : 0;
}

bool starts_with(std::u32string_view s, size_t i, std::u32string_view word) {
  return i <= s.size() && s.substr(i).starts_with(word);
}

bool is_one_of(char32_t c, std::u32string_view characters) {
  return c != 0 && characters.find(c) != std::u32string_view::npos;
}

// A number can start at i: no letter, digit, point, or comma after a digit is written right before it.
bool free_before(std::u32string_view s, size_t i) {
  char32_t c = before(s, i);
  return !is_digit(c) && !is_letter(c) && c != U'.' && !(c == U',' && is_digit(before(s, i - 1)));
}

// A minus sign: a dash not after a word, also after a space ("L -29", "APQ -120"), and not one a later dash closes:
// "-5℃", but "-1980年代-", "「ERO -2012 version-」"
bool minus_at(std::u32string_view s, size_t i) {
  if (at(s, i) != U'-' || is_digit(before(s, i)) || is_letter(before(s, i)) ||
      (before(s, i) == U' ' && is_letter(before(s, i - 1)) && !numbers::is_degrees_after(s, i + 1))) { // Oslo -7°C
    return false;
  }
  for (size_t j = i + 1; j < s.size() && j < i + 30 && !is_one_of(s[j], U"、。"); j++) {
    if (s[j] == U'-' && s[j - 1] != U' ' && (j + 1 == s.size() || is_one_of(s[j + 1], U" )」』\"”、。"))) {
      return false;
    }
  }
  return true;
}

// Length of the digit run starting at i.
size_t digits_at(std::u32string_view s, size_t i) {
  size_t j = i;
  while (j < s.size() && is_digit(s[j])) {
    j++;
  }
  return j - i;
}

// Length of a number starting at i, with groups of thousands and decimals ("1,234.5"), or 0.
size_t number_at(std::u32string_view s, size_t i) {
  size_t n = digits_at(s, i);
  if (n == 0) {
    return 0;
  }
  size_t j = i + n;
  if (n <= 3) {
    while (at(s, j) == U',' && digits_at(s, j + 1) == 3) {
      j += 4;
    }
  }
  if (at(s, j) == U'.') {
    if (size_t fraction = digits_at(s, j + 1); fraction > 0) {
      j += 1 + fraction;
    }
  }
  return j - i;
}

// The length of a number grouped by spaces at a position ("1 000 000"), or 0 if none starts there.
size_t spaced_at(std::u32string_view s, size_t i) {
  size_t n = digits_at(s, i);
  size_t j = i + n;
  while (n > 0 && n <= 3 && at(s, j) == U' ' && digits_at(s, j + 1) == 3) {
    j += 4;
  }
  return j > i + n ? j - i : 0;
}

// The value of a short run of digits.
uint64_t value_of(std::u32string_view digits) {
  uint64_t value = 0;
  for (char32_t c : digits) {
    if (is_digit(c)) {
      value = value * 10 + static_cast<uint64_t>(digit_value(c));
    }
  }
  return value;
}

// Length of the longest word of a table starting at i, or 0.
template <typename Table, typename Word>
size_t longest_at(std::u32string_view s, size_t i, const Table& table, Word word) {
  size_t length = 0;
  for (const auto& entry : table) {
    std::u32string_view w = word(entry);
    if (w.size() > length && starts_with(s, i, w)) {
      length = w.size();
    }
  }
  return length;
}

size_t word_at(std::u32string_view s, size_t i, const auto& table) {
  return longest_at(s, i, table, [](const auto& w) -> std::u32string_view { return w; });
}

// Reads the digits of a number without its sign and decimal part, e.g. "1024" -> "千二十四", by groups of four
// digits. A zero is silent, and a 1 before 十, 百, and 千 too (十, 百, 千), but a group of exactly 1000 before 万 and
// above keeps it: 一千万.
std::optional<std::u32string> integer_to_words(std::u32string_view digits) {
  size_t first = 0;
  while (first + 1 < digits.size() && digit_value(digits[first]) == 0) {
    first++;
  }
  digits = digits.substr(first);
  if (digits.size() > 4 * kGroupUnits.size()) {
    return std::nullopt;
  }

  std::u32string words;
  size_t groups = (digits.size() + 3) / 4;
  for (size_t g = 0; g < groups; g++) {
    size_t end = digits.size() - 4 * (groups - 1 - g);
    std::u32string_view group = digits.substr(g == 0 ? 0 : end - 4, g == 0 ? end : 4);
    uint64_t value = value_of(group);
    if (value == 0) {
      continue;
    }
    for (size_t k = 0; k < group.size(); k++) {
      int digit = digit_value(group[k]);
      size_t power = group.size() - 1 - k;
      if (digit == 0) {
        continue;
      }
      if (digit > 1 || power == 0 || (power == 3 && value == 1000 && g + 1 < groups)) {
        words += kDigits[static_cast<size_t>(digit)];
      }
      words += kDigitUnits[power];
    }
    words += kGroupUnits[groups - 1 - g];
  }
  return words.empty() ? kDigits[0] : words;
}

// Reads a number such as "-1,012.5" ("マイナス千十二点五"); nullopt if its integer part is too long.
std::optional<std::u32string> to_cardinal(std::u32string_view number) {
  std::u32string sign;
  if (number.starts_with(U'-')) {
    sign = kNegative;
    number.remove_prefix(1);
  }

  size_t point = number.find(U'.');
  std::u32string integer;
  for (char32_t c : number.substr(0, point)) {
    if (c != U',' && c != U' ') {
      integer += c;
    }
  }
  // Too long to name (over 20 digits): digit by digit, so every caller gets words
  auto words = integer_to_words(integer);
  if (!words) {
    words.emplace();
    for (char32_t c : integer) {
      *words += kDigits[static_cast<size_t>(digit_value(c))];
    }
  }

  *words = sign + *words;
  if (point != std::u32string_view::npos && point + 1 < number.size()) {
    *words += kPoint;
    for (char32_t c : number.substr(point + 1, kMaxDecimals)) {
      *words += kDigits[static_cast<size_t>(digit_value(c))];
    }
  }
  return words;
}

// A digit of a code: "0" -> "ゼロ"
std::u32string code_digit(char32_t c) {
  return digit_value(c) == 0 ? kCodeZero : kDigits[static_cast<size_t>(digit_value(c))];
}

// Reads a number digit by digit, such as a code ("007" -> "〇〇七"), keeping its hyphens.
std::u32string to_digits(std::u32string_view number) {
  std::u32string words;
  for (char32_t c : number) {
    if (c == U'.') {
      words += kPoint;
    } else if (c == U'-') {
      words += c;
    } else if (is_digit(c)) {
      words += kKanjiDigits[static_cast<size_t>(digit_value(c))];
    }
  }
  return words;
}

// A match at a position: its length, and the words in its place (nullopt to keep it as written).
struct Reading {
  size_t length;
  std::optional<std::u32string> words;
};

// One pass: replaces every reading left to right, like re.sub(). `read` returns the reading at a position, if any.
template <typename Read>
void substitute(Document& draft, Read read) {
  std::u32string_view text = draft.text();
  for (size_t i = 0; i < text.size();) {
    auto reading = read(text, i);
    if (!reading) {
      i++;
      continue;
    }
    if (reading->words) {
      draft.replace({i, i + reading->length}, std::move(*reading->words));
    }
    i += reading->length;
  }
  draft.commit();
}

// ----- Signs and written forms -----

// A Roman numeral in the letters I, V, and X between non-letters: "III" -> {3, "3"}, or {0, ""}
std::pair<size_t, std::u32string> roman_at(std::u32string_view s, size_t i) {
  size_t n = 0;
  while (is_one_of(at(s, i + n), U"IVX")) {
    n++;
  }
  if (n == 0 || is_letter(before(s, i)) || is_letter(at(s, i + n))) {
    return {0, U""};
  }
  for (size_t tens = 0; tens <= 3; tens++) {
    for (size_t units = 0; units < kRomanUnits.size(); units++) {
      if (tens + units > 0 && s.substr(i, n) == std::u32string(tens, U'X') + kRomanUnits[units]) {
        std::u32string digits = tens > 0 ? std::u32string(1, U'0' + static_cast<char32_t>(tens)) : U"";
        return {n, digits + static_cast<char32_t>(U'0' + units)};
      }
    }
  }
  return {0, U""};
}

// Signs between words (&, vs, +, a spaced ×), a percentage of 数, No. before a number, a Roman numeral character,
// and a year in kanji digits.
std::optional<Reading> read_sign(std::u32string_view s, size_t i) {
  char32_t c = at(s, i);
  if (starts_with(s, i, U" & ")) {
    return Reading{3, U" " + kAnd + U" "};
  }
  // A catalogue name of a star, digit by digit: "J1120+0641" -> "J一一二〇プラス〇六四一", "SGR 1935+2154"
  char32_t name = before(s, i) == U' ' ? before(s, i - 1) : before(s, i);
  if (name >= U'A' && name <= U'Z' && digits_at(s, i) == 4 && is_one_of(at(s, i + 4), U"+-") &&
      digits_at(s, i + 5) == 4 && !is_digit(at(s, i + 9))) {
    return Reading{
        9, to_digits(s.substr(i, 4)) + (at(s, i + 4) == U'+' ? kPlus : kNegative) + to_digits(s.substr(i + 5, 4))};
  }
  // A plus between Japanese words or between numbers: "おつまみ+ライス", "TOTAL662+120", but "Fruit+Bistro"
  if (c == U'+' &&
      ((before(s, i) > 0x3000 && at(s, i + 1) > 0x3000) || (is_digit(before(s, i)) && is_digit(at(s, i + 1))))) {
    return Reading{1, kPlus};
  }
  // Else not between Latin letters: "虫&糞", "馬場& ジャンボ", but "Q&A"
  if (c == U'&' && !(is_letter(before(s, i)) && is_letter(at(s, i + 1)))) {
    return Reading{1, kAnd};
  }
  if (starts_with(s, i, U" + ") || starts_with(s, i, U" × ")) {
    return Reading{3, U" " + (at(s, i + 1) == U'+' ? kPlus : kTimes) + U" "};
  }
  // An x between numbers and between Japanese words: "198 x 122 x 8.3mm", "(高さx幅x厚さ)"
  if ((starts_with(s, i, U" x ") && is_digit(before(s, i)) && is_digit(at(s, i + 3))) ||
      (c == U'x' && before(s, i) > 0x3000 && at(s, i + 1) > 0x3000)) {
    return Reading{c == U'x' ? 1U : 3U, c == U'x' ? kTimes : U" " + kTimes + U" "};
  }
  // vs. with its dot: "A vs. B" -> "A 対 B"
  if ((starts_with(s, i, U"vs") || starts_with(s, i, U"VS")) && !is_letter(before(s, i)) && !is_letter(at(s, i + 2))) {
    return Reading{at(s, i + 2) == U'.' ? 3U : 2U, kVersus};
  }
  for (const auto& [form, company] : kCompanies) {
    if (starts_with(s, i, form)) {
      return Reading{form.size(), company};
    }
  }
  // A year in kanji digits: "一九八九年" -> "千九百八十九年"
  if (kKanjiDigits.find(c) != std::u32string_view::npos && c != 0 && at(s, i + 4) == U'年' &&
      kKanjiDigits.find(before(s, i)) == std::u32string_view::npos && !is_one_of(before(s, i), U"十百千")) {
    std::u32string digits;
    for (size_t k = i; k < i + 4 && at(s, k) != 0 && kKanjiDigits.find(at(s, k)) != std::u32string_view::npos; k++) {
      digits += static_cast<char32_t>(U'0' + kKanjiDigits.find(at(s, k)));
    }
    if (digits.size() == 4) {
      return Reading{4, to_cardinal(digits)};
    }
  }
  // A page, "p43", "p. 52", "P.17", "pp.183-184", but not a code such as "P2"
  if (is_one_of(c, U"pP") && !is_letter(before(s, i))) {
    size_t j = i + (c == U'p' && at(s, i + 1) == U'p' ? 2 : 1);
    bool dot = at(s, j) == U'.';
    j += dot ? (at(s, j + 1) == U' ' ? 2 : 1) : 0;
    size_t n = digits_at(s, j);
    if ((dot || c == U'p') && n > 0 && n <= 5 && !is_letter(at(s, j + n))) {
      auto first = *to_cardinal(s.substr(j, n));
      size_t dash = starts_with(s, j + n, U" - ") ? 3 : is_one_of(at(s, j + n), U"-–") ? 1 : 0;
      if (size_t m = dash > 0 ? digits_at(s, j + n + dash) : 0; m > 0 && m <= 5) {
        return Reading{j + n + dash + m - i,
                       first + kPage + kRangeTo + *to_cardinal(s.substr(j + n + dash, m)) + kPage};
      }
      return Reading{j + n - i, kPage + first};
    }
  }
  // A Roman numeral after a model number, before a number in a citation, or alone: "Xperia 1 II", "III, 42", "I. 7. 3"
  if (auto [n, digits] = roman_at(s, i); n > 0) {
    bool model = n >= 2 && before(s, i) == U' ' &&
                 (is_digit(before(s, i - 1)) || (is_letter(before(s, i - 1)) && is_digit(before(s, i - 2))));
    bool cited = is_one_of(at(s, i + n), U",.") && at(s, i + n + 1) == U' ' && is_digit(at(s, i + n + 2));
    // Not right after katakana, with an I or a V: "ブラックオプス III", "鉄(III)", "II.49", "Part II"; but
    // "ストリートファイターII", "XX社"
    bool alone = n >= 2 && !(before(s, i) >= U'ァ' && before(s, i) <= U'ー') &&
                 s.substr(i, n).find_first_of(U"IV") != std::u32string_view::npos;
    // A Latin name in brackets keeps it: "(Intef II)", "( 350 Mark III Desmo )"
    size_t k = i;
    while (k > 0 && (is_letter(s[k - 1]) || is_digit(s[k - 1]) || is_one_of(s[k - 1], U" .'-"))) {
      k--;
    }
    bool named = before(s, k) == U'(' && std::ranges::any_of(s.substr(k, i - k), is_letter);
    // Right after katakana, in English: "マークIII" -> "マークスリー", "エボIV" -> "エボフォー"
    if (uint64_t value = value_of(digits);
        n >= 2 && before(s, i) >= U'ァ' && before(s, i) <= U'ー' && value < kEnglishNumbers.size()) {
      return Reading{n, kEnglishNumbers[value]};
    }
    if ((model || cited || alone) && !named) {
      return Reading{n, to_cardinal(digits)};
    }
  }
  // A small number before ウェイ, and a one-two finish, in English: "2ウェイ" -> "ツーウェイ", "1-2フィニッシュ" ->
  // "ワンツーフィニッシュ"
  if (is_digit(c) && !is_digit(before(s, i)) && !is_digit(at(s, i + 1))) {
    if (starts_with(s, i + 1, U"ウェイ") && c > U'0') {
      return Reading{1, kEnglishNumbers[static_cast<size_t>(digit_value(c))]};
    }
    if (at(s, i + 1) == U'-' && is_digit(at(s, i + 2)) && starts_with(s, i + 3, U"フィニッシュ")) {
      return Reading{3, kEnglishNumbers[static_cast<size_t>(digit_value(c))] +
                            kEnglishNumbers[static_cast<size_t>(digit_value(at(s, i + 2)))]};
    }
  }
  // Not before a digit, a letter, katakana, or a hyphen, which make it part of a name
  if (size_t k = std::min(kGreekSmall.find(c), kGreekCapital.find(c)); c != 0 && k != std::u32string_view::npos) {
    char32_t next = at(s, i + 1);
    if (!is_digit(next) && !is_letter(next) && !(next >= U'ァ' && next <= U'ー') && next != U'-') {
      return Reading{1, kGreekNames[k]};
    }
  }
  // A magnitude: "M7.2" -> "マグニチュード七点二", "M7・0", but "M1搭載"
  if (c == U'M' && !is_letter(before(s, i)) && digits_at(s, i + 1) == 1 && is_one_of(at(s, i + 2), U".・") &&
      digits_at(s, i + 3) == 1 && !is_letter(at(s, i + 4)) && !is_one_of(at(s, i + 4), U".0123456789")) {
    return Reading{4, kMagnitude + *to_cardinal(std::u32string{s[i + 1], U'.', s[i + 3]})};
  }
  // A circled number, not before a digit: "①" -> "一", "⑮" -> "十五"; but "①４６１３人"
  if (c >= U'①' && c <= U'⑳' && !is_digit(at(s, i + 1))) {
    auto n = static_cast<char32_t>(c - U'①' + 1);
    return Reading{1, to_cardinal(n < 10 ? std::u32string{U'0' + n} : std::u32string{U'0' + n / 10, U'0' + n % 10})};
  }
  if (c == U'%' && before(s, i) == U'数') {
    return Reading{1, kPercentWord};
  }
  // "No.1", "NO1"
  if ((starts_with(s, i, U"No") || starts_with(s, i, U"NO")) && !is_letter(before(s, i))) {
    size_t j = at(s, i + 2) == U'.' ? i + 3 : i + 2;
    size_t n = digits_at(s, j);
    if (n > 0 && n <= 16 && !is_letter(at(s, j + n)) && number_at(s, j) == n) {
      return Reading{j + n - i, kNumber + (value_of(s.substr(j, n)) == 1 ? kOne : *to_cardinal(s.substr(j, n)))};
    }
  }
  for (const auto& [form, word] : kShortForms) {
    if (starts_with(s, i, form) && !is_letter(before(s, i)) && !is_digit(before(s, i)) &&
        !is_letter(at(s, i + form.size())) && !is_digit(at(s, i + form.size()))) {
      return Reading{form.size(), word};
    }
  }
  if (size_t k = kRomans.find(c); c != 0 && k != std::u32string_view::npos && !is_digit(at(s, i + 1)) &&
                                  !is_letter(at(s, i + 1)) && !(at(s, i + 1) >= U'ァ' && at(s, i + 1) <= U'ヺ')) {
    std::u32string number = k >= 9 ? U"1" : U"";
    number += static_cast<char32_t>(U'0' + (k + 1) % 10);
    return Reading{1, *to_cardinal(number)};
  }
  return std::nullopt;
}

// ----- Joints between numbers -----

bool is_year(std::u32string_view digits, uint64_t from = 1000);

// The counter of a date written once after a range, said after both numbers: "27~28日" -> "二十七日から二十八日",
// "1~3月", "2014~18年", "4~6時"; not a count of days, years, or hours: "5~10日間", "5~10年", "2~3時間"
std::u32string range_counter(std::u32string_view s, std::u32string_view first, size_t end) {
  char32_t c = at(s, end);
  if (is_one_of(at(s, end + 1), U"間後前程") || !(is_one_of(c, U"日月時") || (c == U'年' && is_year(first)))) {
    return U"";
  }
  return std::u32string(1, c);
}

// The signs between two numbers in the forms the later passes read: a wave dash is から ("10~15" -> "10から15"), a
// spaced dash a hyphen ("２―１", which normalizes to "2 - 1", -> "2-1"), and a ・ a decimal point unless it lists
// numbers ("3・1％" -> "3.1％", but "21・22日", "8・15").
std::optional<Reading> read_joint(std::u32string_view s, size_t i) {
  // Between days of the week: "火~土", "月曜 - 金曜"
  size_t day = i >= 2 && starts_with(s, i - 2, U"曜日") ? i - 2 : before(s, i) == U'曜' ? i - 1 : i;
  if (is_one_of(before(s, day), kWeekdays) && !is_digit(before(s, day - 1)) &&
      !is_one_of(before(s, day - 1), kKanjiNumerals)) {
    size_t sign = is_one_of(at(s, i), U"~〜") ? 1 : day < i && starts_with(s, i, U" - ") ? 3 : 0;
    if (sign > 0 && is_one_of(at(s, i + sign), kWeekdays)) {
      return Reading{sign, kRangeTo};
    }
  }
  // "10日~15日", "午前9時~午後5時", "15:00~翌4:00", "昨夜~今朝", "500円~)"
  if (is_one_of(at(s, i), U"~〜") && !is_one_of(at(s, i + 1), U"~〜") &&
      (is_digit(before(s, i)) || is_one_of(before(s, i), kRangeEnds))) {
    // Before a word, not a day of the week: "21,592円~と", "11月24日~となって", "下旬~来年"
    char32_t next = at(s, i + 1);
    bool word =
        (next >= U'ぁ' && next <= U'ゖ') || (next >= U'\u4e00' && next <= U'\u9fff' && !is_one_of(next, kWeekdays));
    if (word || word_at(s, i + 1, kRangeStarts) > 0 || is_digit(next) ||
        (before(s, i) == U')' && is_one_of(at(s, i + 1), kKanjiNumerals))) {
      size_t a = 0;
      while (is_digit(before(s, i - a))) {
        a++;
      }
      bool numbers = a > 0 && is_digit(at(s, i + 1));
      std::u32string_view first = s.substr(i - a, a);
      // A year of two digits after a full one takes its century: "2014~18年" -> "2014年から2018年"
      if (numbers && is_year(first) && number_at(s, i + 1) == 2 && at(s, i + 3) == U'年') {
        uint64_t year = value_of(first) / 100 * 100 + value_of(s.substr(i + 1, 2));
        year += year < value_of(first) ? 100 : 0;
        std::u32string digits;
        for (char d : std::to_string(year)) {
          digits += static_cast<char32_t>(d);
        }
        return Reading{3, kYear + kRangeTo + *to_cardinal(digits)};
      }
      return Reading{1, (numbers ? range_counter(s, first, i + 1 + number_at(s, i + 1)) : U"") + kRangeTo};
    }
  }
  // Between numbers in kanji: "七~十センチ", "十五~十七日"
  if (is_one_of(at(s, i), U"~〜") && is_one_of(before(s, i), kKanjiNumerals) &&
      is_one_of(at(s, i + 1), kKanjiNumerals)) {
    return Reading{1, kRangeTo};
  }
  // "0・数%" -> "零点数パーセント"
  if (is_digit(before(s, i)) && at(s, i) == U'・' && at(s, i + 1) == U'数') {
    return Reading{1, kPoint};
  }
  // A dash after a date, before a number: "9月14日 - 18日", "1845年 -1879年"
  if (is_one_of(before(s, i), U"年月日") &&
      (is_digit(before(s, i - 1)) || is_one_of(before(s, i - 1), kKanjiNumerals))) {
    size_t j = at(s, i) == U' ' ? i + 1 : i;
    if (at(s, j) == U'-') {
      j += at(s, j + 1) == U' ' ? 2 : 1;
      if (is_digit(at(s, j))) {
        return Reading{j - i, kRangeTo};
      }
    }
  }
  if (!is_digit(before(s, i))) {
    return std::nullopt;
  }
  if (starts_with(s, i, U" - ") && is_digit(at(s, i + 3))) {
    return Reading{3, U"-"};
  }
  size_t a = 0;
  while (is_digit(before(s, i - a))) {
    a++;
  }
  size_t b = digits_at(s, i + 1);
  if (at(s, i) != U'・' || b == 0 || (at(s, i + 1 + b) == U'・' && is_digit(at(s, i + 2 + b))) ||
      before(s, i - a) == U'・') {
    return std::nullopt;
  }
  char32_t next = at(s, i + 1 + b);
  uint64_t first = value_of(s.substr(i - a, a));
  uint64_t second = value_of(s.substr(i + 1, b));
  // A date ("3・11", "3・8国際婦人デー"), a list before a word ("1・2階"), or decades ("40・50")
  bool month = a <= 2 && first >= 1 && first <= 12 && !is_one_of(next, kDecimalWords);
  bool date = month && b == 2 && second >= 10 && second <= 31;
  bool listed = month && b == 1 && next >= U'\u4e00' && next <= U'\u9fff';
  bool decades = first > 0 && first % 10 == 0 && b == a && second == first + 10;
  if (date || listed || decades || is_one_of(next, kListWords)) {
    return std::nullopt;
  }
  return Reading{1, U"."};
}

// ----- Dates -----

// A Latin word and a space are written right before i: "iPhone 8/8"
bool after_name(std::u32string_view s, size_t i) {
  return before(s, i) == U' ' && is_letter(before(s, i - 1));
}

bool is_year(std::u32string_view digits, uint64_t from) {
  uint64_t value = value_of(digits);
  return digits.size() == 4 && value >= from && value <= 2099;
}

bool is_month_day(uint64_t month, uint64_t day) {
  return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

std::u32string date_words(std::u32string_view year, std::u32string_view month, std::u32string_view day) {
  std::u32string words;
  if (!year.empty()) {
    words += *to_cardinal(year) + kYear;
  }
  if (!month.empty()) {
    words += *to_cardinal(month) + kMonth;
  }
  if (!day.empty()) {
    words += *to_cardinal(day) + kDay;
  }
  return words;
}

// A year of two digits after an apostrophe, before 2030: "'80" -> "千九百八十", "'10" -> "二千十"; not "'80s"
std::optional<std::u32string> short_year_at(std::u32string_view s, size_t i) {
  if (!is_one_of(at(s, i), U"'’") || is_digit(before(s, i)) || digits_at(s, i + 1) != 2 || is_letter(at(s, i + 3)) ||
      is_one_of(at(s, i + 3), U"'’")) {
    return std::nullopt;
  }
  std::u32string_view digits = s.substr(i + 1, 2);
  return to_cardinal((value_of(digits) < 30 ? U"20" : U"19") + std::u32string(digits));
}

const Unit* unit_at(std::u32string_view s, size_t i);

// "2008-08-08", "2024/5/17", "08/2008", "08.08", "5/17": digit groups with one separator. A year after an
// apostrophe: "'80" -> "千九百八十年", "'10-'11" -> "二千十年から二千十一年"
std::optional<Reading> read_date(std::u32string_view s, size_t i) {
  // A decade after an apostrophe, by its two digits: "'80年代" -> "八十年代", "'70s" -> "七十年代"
  if (is_one_of(at(s, i), U"'’") && !is_digit(before(s, i)) && digits_at(s, i + 1) == 2 && at(s, i + 2) == U'0') {
    if (starts_with(s, i + 3, kDecade)) {
      return Reading{3, to_cardinal(s.substr(i + 1, 2))};
    }
    if (at(s, i + 3) == U's' && !is_letter(at(s, i + 4))) {
      return Reading{4, *to_cardinal(s.substr(i + 1, 2)) + kDecade};
    }
  }
  if (auto year = short_year_at(s, i)) {
    size_t j = i + 3;
    std::u32string words = *year;
    if (auto end = is_one_of(at(s, j), U"-~〜") ? short_year_at(s, j + 1) : std::nullopt) {
      words += kYear + kRangeTo + *end;
      j += 4;
    }
    return Reading{j - i, words + (at(s, j) == U'年' ? U"" : kYear)};
  }
  // Also after a colon not after a digit: "締切：2/28", but not "10:30/"
  if (!is_digit(at(s, i)) || !free_before(s, i) || is_one_of(before(s, i), U"-/") ||
      (before(s, i) == U':' && is_digit(before(s, i - 1)))) {
    return std::nullopt;
  }
  std::vector<std::u32string_view> groups = {s.substr(i, digits_at(s, i))};
  size_t j = i + groups[0].size();
  char32_t separator = at(s, j);
  if (!is_one_of(separator, U"-/.")) {
    return std::nullopt;
  }
  while (groups.size() < 4 && at(s, j) == separator && digits_at(s, j + 1) > 0) {
    groups.push_back(s.substr(j + 1, digits_at(s, j + 1)));
    j += 1 + groups.back().size();
  }
  if (groups.size() < 2 || groups.size() > 3 || (at(s, j) == U'.' && is_digit(at(s, j + 1)))) {
    return std::nullopt;
  }

  bool dotted = separator == U'.';
  // 10.05%, $12.05, 11.08秒, 2020.12km, 11.08 s: a decimal amount, which money, percentages and units read
  if (dotted && (unicode::is_latin(at(s, j)) || is_one_of(at(s, j), U"%％秒分時円") ||
                 is_one_of(before(s, i), U"$€£¥￥") || (at(s, j) == U' ' && unit_at(s, j + 1)))) {
    return std::nullopt;
  }
  auto words = [&](std::u32string_view year, std::u32string_view month, std::u32string_view day) {
    return Reading{j - i, date_words(year, month, day)};
  };
  if (groups.size() == 3) {
    const auto& [a, b, c] = std::tie(groups[0], groups[1], groups[2]);
    if (is_year(a) && b.size() <= 2 && c.size() <= 2 && is_month_day(value_of(b), value_of(c))) {
      return words(a, b, c);
    }
    // A year of two digits, before 2030: "24/1/1", "24-1-1" -> "二千二十四年一月一日"; not "24.1.1"
    if (a.size() == 2 && !dotted && b.size() <= 2 && c.size() <= 2 && is_month_day(value_of(b), value_of(c))) {
      return words((value_of(a) < 30 ? U"20" : U"19") + std::u32string(a), b, c);
    }
    // A year last, after the month and the day, or the day and the month: "12/12/2013", "25/12/2013"; with dots, the
    // day first: "12.05.2020" -> "二千二十年五月十二日"
    if (is_year(c) && a.size() <= 2 && b.size() <= 2) {
      if (!dotted && is_month_day(value_of(a), value_of(b))) {
        return words(c, a, b);
      }
      if (is_month_day(value_of(b), value_of(a))) {
        return words(c, b, a);
      }
    }
    return std::nullopt;
  }

  const auto& [a, b] = std::tie(groups[0], groups[1]);
  uint64_t first = value_of(a);
  uint64_t second = value_of(b);
  if (is_year(a, 1900) && (b.size() == 2 || (b.size() == 1 && !dotted)) && is_month_day(second, 1) &&
      (dotted || second != (first + 1) % 100) && !is_one_of(at(s, j), U"万億%")) {
    return words(a, b, U"");
  }
  if (a.size() == 2 && b.size() == 2 && (a[0] == U'0' || b[0] == U'0') && is_month_day(first, second)) {
    return words(U"", a, b);
  }
  // "5/17", "12/4", "5/17(水)"; not a fraction such as "1/3", "2/3", "1/24", nor versions after a name ("iPhone 8/8")
  bool weekday = at(s, j) == U'(' && is_one_of(at(s, j + 1), kWeekdays) && at(s, j + 2) == U')';
  bool fraction = first < second && (first == 1 || second <= 4);
  if (separator == U'/' && a.size() <= 2 && b.size() <= 2 && is_month_day(first, second) && (weekday || !fraction) &&
      !after_name(s, i)) {
    // A range to a second date: "11/16-11/22" -> "十一月十六日から十一月二十二日"
    size_t m = digits_at(s, j + 1);
    size_t d = at(s, j + 1 + m) == U'/' ? digits_at(s, j + 2 + m) : 0;
    if (at(s, j) == U'-' && m <= 2 && d > 0 && d <= 2 && at(s, j + 2 + m + d) != U'/' &&
        is_month_day(value_of(s.substr(j + 1, m)), value_of(s.substr(j + 2 + m, d)))) {
      return Reading{j + 2 + m + d - i,
                     date_words(U"", a, b) + kRangeTo + date_words(U"", s.substr(j + 1, m), s.substr(j + 2 + m, d))};
    }
    return words(U"", a, b);
  }
  return std::nullopt;
}

// ----- Times and ratios -----

struct Clock {
  size_t length;
  std::u32string_view hours, minutes, seconds;
};

// "13:10", "13: 10", "13:10:36", "13:10h"; with an h, "12h30" and "10.00h"
std::optional<Clock> clock_at(std::u32string_view s, size_t i) {
  size_t h = digits_at(s, i);
  char32_t separator = at(s, i + h);
  if (h > 0 && digits_at(s, i + h + 1) == 2 && (separator == U'h' || (separator == U'.' && at(s, i + h + 3) == U'h'))) {
    size_t j = i + h + (separator == U'h' ? 3 : 4);
    if (is_letter(at(s, j)) || is_digit(at(s, j))) {
      return std::nullopt;
    }
    return Clock{j - i, s.substr(i, h), s.substr(i + h + 1, 2), U""};
  }
  if (h == 0 || separator != U':') {
    return std::nullopt;
  }
  size_t j = i + h + 1;
  if (at(s, j) == U' ') {
    j++;
  }
  size_t m = digits_at(s, j);
  if (m == 0) {
    return std::nullopt;
  }
  Clock clock{0, s.substr(i, h), s.substr(j, m), U""};
  j += m;
  if (at(s, j) == U':' && digits_at(s, j + 1) == 2) {
    clock.seconds = s.substr(j + 1, 2);
    j += 3;
  }
  if (at(s, j) == U':' && is_digit(at(s, j + 1))) {
    return std::nullopt;
  }
  if (at(s, j) == U'h' && !is_letter(at(s, j + 1))) {
    j++;
  }
  clock.length = j - i;
  return clock;
}

// A time, not a ratio such as "1:50,000"
bool is_time(std::u32string_view s, const Clock& clock) {
  return number_at(s, static_cast<size_t>(clock.minutes.data() - s.data())) == clock.minutes.size() &&
         clock.hours.size() <= 2 && value_of(clock.hours) <= 30 && clock.minutes.size() == 2 &&
         value_of(clock.minutes) <= 59 && (clock.seconds.empty() || value_of(clock.seconds) <= 59);
}

std::u32string time_words(const Clock& clock) {
  std::u32string words = (value_of(clock.hours) == 0 ? kMidnight : *to_cardinal(clock.hours)) + kHour;
  if (value_of(clock.minutes) > 0 || !clock.seconds.empty()) {
    words += *to_cardinal(clock.minutes) + kMinute;
  }
  if (!clock.seconds.empty()) {
    words += *to_cardinal(clock.seconds) + kSecond;
  }
  return words;
}

// "am", "a.m.", "pm", "p.m.", in any case. Returns its length and whether it is after noon.
std::optional<std::pair<size_t, bool>> meridiem_at(std::u32string_view s, size_t i) {
  for (auto [meridiem, pm] : {std::pair{U"a.m.", false}, {U"p.m.", true}, {U"am", false}, {U"pm", true}}) {
    std::u32string_view word = meridiem;
    bool found = i + word.size() <= s.size();
    for (size_t k = 0; found && k < word.size(); k++) {
      found = (s[i + k] | 0x20) == word[k];
    }
    if (found && !is_letter(at(s, i + word.size()))) {
      return std::pair{word.size(), pm};
    }
  }
  return std::nullopt;
}

// "5'30\"" -> "五分三十秒": minutes and seconds written with primes; seconds from 12 on, as they are no inches
std::optional<Reading> read_primes(std::u32string_view s, size_t i) {
  size_t m = digits_at(s, i);
  size_t mark = before(s, i) == U' ' ? i - 1 : i;
  if (m == 0 || m > 3 || !is_one_of(at(s, i + m), U"'′") || digits_at(s, i + m + 1) != 2 ||
      !is_one_of(at(s, i + m + 3), U"\"″") || is_digit(at(s, i + m + 4)) || is_one_of(before(s, mark), U"°'′")) {
    return std::nullopt;
  }
  std::u32string_view seconds = s.substr(i + m + 1, 2);
  if (value_of(seconds) < 12 || value_of(seconds) > 59) {
    return std::nullopt;
  }
  return Reading{m + 4, *to_cardinal(s.substr(i, m)) + kMinute + *to_cardinal(seconds) + kSecond};
}

// "13:10:36" -> "十三時十分三十六秒", "1:02pm" -> "午後一時二分", "8:45-9:00" -> "八時四十五分から九時"; a pair of
// numbers that is no time is a ratio or a score: "2:0" -> "二対零".
std::optional<Reading> read_time(std::u32string_view s, size_t i) {
  // Also after a letter, and after a colon not after a digit: "L.O.14:30", "LO22:00", "営業時間：7:00"
  bool lettered = is_letter(before(s, i)) || (before(s, i) == U'.' && is_letter(before(s, i - 1)));
  if (!is_digit(at(s, i)) || !(free_before(s, i) || lettered) || (before(s, i) == U':' && is_digit(before(s, i - 1)))) {
    return std::nullopt;
  }
  if (auto primes = read_primes(s, i)) {
    return primes;
  }
  auto clock = clock_at(s, i);
  if (!clock) {
    return std::nullopt;
  }
  size_t j = i + clock->length;
  if (!is_time(s, *clock)) {
    if (!clock->seconds.empty() || clock->hours.size() > 3 || clock->minutes.size() > 3 ||
        at(s, i + clock->hours.size()) != U':') {
      return std::nullopt;
    }
    auto minutes = static_cast<size_t>(clock->minutes.data() - s.data());
    j = minutes + number_at(s, minutes); // "1:300,000"
    auto second = to_cardinal(s.substr(minutes, j - minutes));
    return second ? std::optional(Reading{j - i, *to_cardinal(clock->hours) + kScore + *second}) : std::nullopt;
  }

  std::u32string words = time_words(*clock);
  size_t space = at(s, j) == U' ' ? 1 : 0;
  if (auto meridiem = meridiem_at(s, j + space)) {
    words = (meridiem->second ? (value_of(clock->hours) <= 12 ? kAfternoon : U"") : kMorning) + words;
    j += space + meridiem->first;
  } else if (at(s, j) == U'-' && is_digit(at(s, j + 1))) {
    if (auto end = clock_at(s, j + 1); end && is_time(s, *end)) {
      words += kRangeTo + time_words(*end);
      j += 1 + end->length;
    }
  }
  return Reading{j - i, words};
}

// ----- Codes: telephone numbers, addresses, numbers with a leading zero -----

// "03-1234-5678", "0120-123-456", "090-1234-5678": two or three groups, the first with a leading 0, of 10 or 11
// digits in all.
size_t phone_at(std::u32string_view s, size_t i) {
  size_t j = i;
  size_t groups = 0;
  size_t digits = 0;
  for (size_t n = digits_at(s, j); n >= 2 && groups < 3; n = digits_at(s, j + 1)) {
    if (groups > 0) {
      j++;
    }
    j += n;
    digits += n;
    groups++;
    if (at(s, j) != U'-') {
      break;
    }
  }
  if (groups < 2 || digit_value(at(s, i)) != 0 || digits < 10 || digits > 11 || at(s, j) == U'-' ||
      (at(s, j) == U'.' && is_digit(at(s, j + 1)))) {
    return 0;
  }
  return j - i;
}

// Digit by digit, の for each hyphen or bracket: "03-1234" -> "ゼロ三の一二三四"; a postal code with 〇 for 0
std::u32string code_words(std::u32string_view code, bool postal = false) {
  std::u32string words;
  for (char32_t c : code) {
    if (is_digit(c)) {
      words += postal ? std::u32string(1, kKanjiDigits[static_cast<size_t>(digit_value(c))]) : code_digit(c);
    } else if (!words.empty() && !words.ends_with(kAddressJoint)) {
      words += kAddressJoint;
    }
  }
  return words;
}

// A cue of a table ends at i, maybe followed by a link: "電話は"
template <typename Cues>
bool cue_before(std::u32string_view s, size_t i, const Cues& cues) {
  auto cue_at = [&](std::u32string_view head) {
    return std::ranges::any_of(cues, [&](const auto& cue) { return head.ends_with(cue); });
  };
  return cue_at(s.substr(0, i)) || std::ranges::any_of(kCueLinks, [&](const auto& link) {
           return s.substr(0, i).ends_with(link) && cue_at(s.substr(0, i - link.size()));
         });
}

std::optional<Reading> read_code(std::u32string_view s, size_t i) {
  // "〒103-0001", in kanji digits as a postal code is read
  if (at(s, i) == U'〒') {
    size_t k = at(s, i + 1) == U' ' ? i + 2 : i + 1;
    if (digits_at(s, k) == 3 && at(s, k + 3) == U'-' && digits_at(s, k + 4) == 4) {
      std::u32string words = kPostalCode;
      for (size_t d = k; d < k + 8; d++) {
        words += d == k + 3 ? kAddressJoint : std::u32string(1, kKanjiDigits[static_cast<size_t>(digit_value(s[d]))]);
      }
      return Reading{k + 8 - i, words};
    }
  }
  if (is_digit(at(s, i)) && cue_before(s, i, kIsbnCues)) {
    size_t j = i;
    while (is_digit(at(s, j)) || (at(s, j) == U'-' && is_digit(at(s, j + 1)))) {
      j++;
    }
    return Reading{j - i, to_digits(s.substr(i, j - i))};
  }
  // A leading zero after a letter or 秒, digit by digit: "MP02" -> "MP零二", "DSCF0022", "10秒04" -> "十秒零四"
  if (size_t n = digits_at(s, i); n >= 2 && digit_value(at(s, i)) == 0 &&
                                  (is_letter(before(s, i)) || before(s, i) == U'秒') && !is_letter(at(s, i + n)) &&
                                  !cue_before(s, i, kDigitCues)) {
    std::u32string words;
    for (char32_t c : s.substr(i, n)) {
      words += kDigits[static_cast<size_t>(digit_value(c))];
    }
    return Reading{n, words};
  }
  // "+48 123 456 789", "0800 123 456": a phone number in spaced groups, digit by digit
  if (size_t end = numbers::phone_end(s, i, s.substr(0, i).ends_with(kPlus)); end > i) {
    return Reading{end - i, code_words(s.substr(i, end - i))};
  }
  bool cued = cue_before(s, i, kDigitCues) && !cue_before(s, i, kCountCues); // Also right after the cue: "TEL84-5938"
  // "v1.2.3": a version after a v standing alone, read below
  bool versioned = is_one_of(before(s, i), U"vV") && free_before(s, i - 1) && at(s, i + digits_at(s, i)) == U'.';
  if (!is_digit(at(s, i)) || !(free_before(s, i) || versioned || cued) || is_one_of(before(s, i), U"-/") ||
      (before(s, i) == U':' && is_digit(before(s, i - 1)))) {
    return std::nullopt;
  }
  size_t n = digits_at(s, i);
  char32_t next = at(s, i + n);
  if (size_t phone = phone_at(s, i); phone > 0) {
    return Reading{phone, code_words(s.substr(i, phone))};
  }
  // "0197(34)2498": an area code, a local code in brackets, and the number
  if (size_t m = digits_at(s, i + n + 1); digit_value(at(s, i)) == 0 && n >= 2 && n <= 5 && next == U'(' && m >= 1 &&
                                          m <= 4 && at(s, i + n + 1 + m) == U')' && digits_at(s, i + n + 2 + m) == 4) {
    return Reading{n + m + 6, code_words(s.substr(i, n + m + 6))};
  }
  // After a word such as 電話
  if (n >= 2 && cued) {
    size_t j = i + n;
    while (at(s, j) == U'-' && digits_at(s, j + 1) > 0) {
      j += 1 + digits_at(s, j + 1);
    }
    return Reading{j - i, code_words(s.substr(i, j - i), cue_before(s, i, std::array{kPostalCode}))};
  }
  // An address, a section, or a version, a number for each group (digit by digit after a leading zero): "8.2.4",
  // "1.12.13.0" -> "一点十二点十三点零"
  if (next == U'.' && digits_at(s, i + n + 1) > 0) {
    auto group = [&](size_t k) {
      std::u32string_view digits = s.substr(k, digits_at(s, k));
      return digits.size() > 1 && digit_value(digits[0]) == 0 ? to_digits(digits) :
                                                                to_cardinal(digits).value_or(to_digits(digits));
    };
    size_t j = i + n;
    size_t groups = 1;
    std::u32string words = group(i);
    // but groups of three are thousands, as no number has two decimal points: "2.000.000" -> "二百万"
    bool thousands = n <= 3;
    std::u32string digits(s.substr(i, n));
    while (at(s, j) == U'.' && digits_at(s, j + 1) > 0) {
      words += kPoint + group(j + 1);
      thousands = thousands && digits_at(s, j + 1) == 3;
      digits += s.substr(j + 1, digits_at(s, j + 1));
      j += 1 + digits_at(s, j + 1);
      groups++;
    }
    if (groups >= 3 && thousands) {
      return Reading{j - i, to_cardinal(digits).value_or(words)};
    }
    return groups >= 3 ? std::optional(Reading{j - i, words}) : std::nullopt;
  }
  // A year of two digits with a leading zero: "06年" -> "二千六年"
  if (n == 2 && digit_value(at(s, i)) == 0 && next == U'年') {
    return Reading{n, to_cardinal(U"20" + std::u32string(s.substr(i, n)))};
  }
  if (n >= 2 && digit_value(at(s, i)) == 0) {
    // A time of four digits: "0302時" -> "三時二分"
    if (Clock clock{n, s.substr(i, 2), s.substr(i + 2, 2), U""}; n == 4 && next == U'時' && is_time(s, clock)) {
      return Reading{n + 1, time_words(clock)};
    }
    // Before a counter or after 第, a number: "07月03日" -> "七月三日", "第02帖" -> "第二帖"; a group after 万 or
    // above, silent if all zeros: "1万0000円" -> "一万円"
    if (is_one_of(next, U"月日時分秒帖話巻号") || before(s, i) == U'第') {
      return Reading{n, to_cardinal(s.substr(i, n))};
    }
    if (n == 4 && is_one_of(before(s, i), U"万億兆")) {
      return Reading{n, value_of(s.substr(i, n)) == 0 ? U"" : *to_cardinal(s.substr(i, n))};
    }
  }
  // A leading zero: "007"; not the seconds of an angle: "54'00"
  bool grouped = is_one_of(before(s, i), U" ,'′") && (is_digit(before(s, i - 1)) || before(s, i - 1) == U',');
  if (n >= 2 && digit_value(at(s, i)) == 0 && !grouped && !(next == U',' && digits_at(s, i + n + 1) == 3)) {
    return Reading{n, to_digits(s.substr(i, n))};
  }
  return std::nullopt;
}

// ----- Money, units, and percentages -----

// "$1.5万" -> "一点五万ドル", "¥100" -> "百円"
std::optional<Reading> read_money(std::u32string_view s, size_t i) {
  // "-$5" -> "マイナス五ドル"
  if (minus_at(s, i)) {
    auto money = read_money(s, i + 1);
    return money && money->words ? std::optional(Reading{money->length + 1, kNegative + *money->words}) : std::nullopt;
  }
  for (const auto& [symbol, name] : kCurrencies) {
    if (!starts_with(s, i, symbol) || (is_letter(symbol[0]) && is_letter(before(s, i)))) {
      continue;
    }
    size_t j = i + symbol.size();
    if (at(s, j) == U' ') {
      j++;
    }
    size_t n = number_at(s, j);
    auto number = n > 0 ? to_cardinal(s.substr(j, n)) : std::nullopt;
    if (!number) {
      return std::nullopt;
    }
    // A range of amounts: "€5-10" -> "五から十ユーロ"
    if (size_t m = at(s, j + n) == U'-' ? number_at(s, j + n + 1) : 0;
        m > 0 && !is_letter(at(s, j + n + 1 + m)) && word_at(s, j + n + 1 + m, kScales) == 0) {
      if (auto high = to_cardinal(s.substr(j + n + 1, m))) {
        return Reading{j + n + 1 + m - i, *number + kRangeTo + *high + name};
      }
    }
    // Millions and billions: "$59.7B" -> "五百九十七億ドル", "$3.56B" -> "三十五億六千万ドル"
    if (size_t zeros = at(s, j + n) == U'B' ? 9 :
                       at(s, j + n) == U'M' ? 6 :
                                              0;
        zeros > 0 && !is_letter(at(s, j + n + 1))) {
      std::u32string digits;
      size_t point = s.substr(j, n).find(U'.');
      for (char32_t c : s.substr(j, n)) {
        if (is_digit(c)) {
          digits += c;
        }
      }
      size_t decimals = point == std::u32string_view::npos ? 0 : n - point - 1;
      if (decimals <= zeros) {
        if (auto amount = to_cardinal(digits + std::u32string(zeros - decimals, U'0'))) {
          return Reading{j + n + 1 - i, *amount + name};
        }
      }
    }
    size_t end = j + n + word_at(s, j + n, kScales);
    std::u32string words = *number + std::u32string(s.substr(j + n, end - j - n));
    // A second amount after the scale, and the currency written after it: "$9億6,000万ドル" -> "九億六千万ドル"
    size_t m = end > j + n ? number_at(s, end) : 0;
    if (size_t scale = m > 0 ? word_at(s, end + m, kScales) : 0; scale > 0) {
      if (auto second = to_cardinal(s.substr(end, m))) {
        words += *second + std::u32string(s.substr(end + m, scale));
        end += m + scale;
      }
    }
    return Reading{end - i, words + (starts_with(s, end, name) ? U"" : name)};
  }
  return std::nullopt;
}

// The unit starting at i, if a letter or digit doesn't continue it. A W before 杯 is a world cup: "W杯".
const Unit* unit_at(std::u32string_view s, size_t i) {
  const Unit* found = nullptr;
  for (const auto& unit : kUnits) {
    if ((!found || unit.symbol.size() > found->symbol.size()) && starts_with(s, i, unit.symbol)) {
      char32_t next = at(s, i + unit.symbol.size());
      // A unit before a price per unit is one: "1g11円"
      bool price = is_digit(next) && at(s, i + unit.symbol.size() + digits_at(s, i + unit.symbol.size())) == U'円';
      // A degree also before a letter or its minutes: "360°VR", "33°42'"
      bool degree = unit.symbol == U"°";
      // Metres before centimetres: "1m97cm"
      bool height = unit.symbol == U"m" && starts_with(s, i + 1 + digits_at(s, i + 1), U"cm");
      if ((!is_letter(next) || degree) && (!is_digit(next) || price || degree || height) &&
          !(unit.symbol == U"W" && next == U'杯')) {
        found = &unit;
      }
    }
  }
  return found;
}

// "25kg" -> "二十五キログラム", "5-6mm" -> "五から六ミリメートル", "4.4×4.1 cm" -> "四点四かける四点一センチメートル",
// "-5%" -> "マイナス五パーセント"
std::optional<Reading> read_measure(std::u32string_view s, size_t i) {
  bool negative = minus_at(s, i);
  size_t start = negative ? i + 1 : i;
  // After a letter, only a percentage, watts, or degrees: "GDP10%", "PD18W", "N43°"
  bool after_letter = !negative && is_letter(before(s, i));
  if (!is_digit(at(s, start)) || (!negative && !after_letter && !free_before(s, i))) {
    return std::nullopt;
  }

  // The numbers of the quantity: one, a range of two, or a product
  std::vector<std::u32string_view> numbers = {s.substr(start, number_at(s, start))};
  size_t j = start + numbers[0].size();
  std::u32string joint;
  for (std::u32string_view sign : {std::u32string_view(U"-"), std::u32string_view(kRangeTo), std::u32string_view(U"×"),
                                   std::u32string_view(U"x")}) {
    if (starts_with(s, j, sign) && number_at(s, j + sign.size()) > 0 && !negative) {
      joint = sign;
      while (starts_with(s, j, joint) && number_at(s, j + joint.size()) > 0 &&
             (sign == U"×" || sign == U"x" || numbers.size() < 2)) {
        numbers.push_back(s.substr(j + joint.size(), number_at(s, j + joint.size())));
        j += joint.size() + numbers.back().size();
      }
      break;
    }
  }

  auto unit_after = [&](size_t end) -> std::pair<const Unit*, size_t> {
    if (const Unit* unit = unit_at(s, end)) {
      return {unit, end + unit->symbol.size()};
    }
    if (at(s, end) == U' ') {
      // A unit of one letter is a word after a space, unless a bracket or a mark closes it or the text ends: "230 W
      // Cermak Road", but "(76 m)", "11.08 s"
      if (const Unit* unit = unit_at(s, end + 1);
          unit && (!(unit->symbol.size() == 1 && is_letter(unit->symbol[0])) || end + 2 == s.size() ||
                   is_one_of(at(s, end + 2), U")）.,;!?。、"))) {
        return {unit, end + 1 + unit->symbol.size()};
      }
      // Fahrenheit, a bare F: "95 F" -> "華氏九十五度"
      if (at(s, end + 1) == U'F' && !is_letter(at(s, end + 2)) && !is_digit(at(s, end + 2))) {
        return {&*std::ranges::find(kUnits, U"°F", &Unit::symbol), end + 2};
      }
    }
    return {nullptr, end};
  };
  // A scale word before the unit: "8.2万km"
  size_t scale = numbers.size() == 1 ? word_at(s, j, kScales) : 0;
  if (scale > 0 && !unit_at(s, j + scale)) {
    scale = 0;
  }
  // An area, 平方 before a length: "10平方km" -> "十平方キロメートル"
  const Unit* squared = scale == 0 && starts_with(s, j, kSquare) ? unit_at(s, j + kSquare.size()) : nullptr;
  bool square = squared && std::ranges::find(kLengths, squared->symbol) != kLengths.end();
  auto [unit, end] = unit_after(j + (square ? kSquare.size() : scale));
  if (!unit && numbers.size() > 1) {
    // Only the first number has a unit: "5-6" before nothing is a range for a later pass
    numbers.resize(1);
    std::tie(unit, end) = unit_after(start + numbers[0].size());
  }
  // An s glued to a whole number is no seconds: a decade ("1980s", which read_number reads) or a model ("6sプラス")
  bool model = unit && unit->symbol == U"s" && end == j + 1 && std::ranges::all_of(numbers.back(), is_digit);
  if (!unit || model || (after_letter && unit->symbol != U"%" && unit->symbol != U"W" && unit->symbol != U"°")) {
    return std::nullopt;
  }

  // Not after the same word: "時速100km/h" -> "時速百キロメートル". Celsius after Fahrenheit: "68°F (20°C)"
  size_t bracket = i;
  while (is_one_of(before(s, bracket), U" (")) {
    bracket--;
  }
  bool celsius = (unit->symbol == U"°C" || unit->symbol == U"℃") &&
                 (s.substr(0, bracket).ends_with(U"°F") || s.substr(0, bracket).ends_with(U"℉"));
  std::u32string words = (s.substr(0, i).ends_with(unit->per) ? U"" : unit->per) + (celsius ? kCelsius : U"") +
                         (negative ? kNegative : U""); // "-40°F" -> "華氏マイナス四十度"
  for (size_t k = 0; k < numbers.size(); k++) {
    auto number = to_cardinal(numbers[k]);
    if (!number) {
      return std::nullopt;
    }
    if (k > 0) {
      words += joint == U"×" || joint == U"x" ? U"かける" : kRangeTo;
    }
    words += *number;
  }
  // A W priced in yen is the Korean won: "5000W(約542円)"
  bool won = unit->symbol == U"W" && (starts_with(s, end, U"(約") || starts_with(s, end, U"=約"));
  std::u32string power;
  if (std::ranges::find(kLengths, unit->symbol) != kLengths.end()) {
    if (at(s, end) == U' ' && is_one_of(at(s, end + 1), U"23") && !is_digit(at(s, end + 2)) &&
        !is_one_of(at(s, end + 2), U".,")) {
      power = at(s, end + 1) == U'2' ? kSquare : kCube;
      end += 2;
    } else if (square ||
               s.substr(i - std::min<size_t>(i, 4), std::min<size_t>(i, 4)).find(kArea) != std::u32string_view::npos) {
      power = kSquare;
    }
  }
  words += std::u32string(s.substr(j, scale)) + (won ? kWon : power + unit->word);
  if (size_t m = unit->symbol == U"m" ? digits_at(s, end) : 0;
      m > 0 && unit_at(s, end + m) && unit_at(s, end + m)->symbol == U"cm") {
    words += *to_cardinal(s.substr(end, m)) + unit_at(s, end + m)->word;
    end += m + 2;
  }
  if (const Unit* per = at(s, end) == U'/' ? unit_at(s, end + 1) : nullptr;
      per && per->per.empty() && !is_one_of(per->symbol[0], U"%°€")) {
    words += kPer + per->word;
    end += 1 + per->symbol.size();
  }
  // Minutes and seconds of an angle: "33°42'" -> "三十三度四十二分", "135°22'50\"", "21°54'00"
  if (size_t m = unit->symbol == U"°" ? digits_at(s, end) : 0; m > 0 && m <= 2 && is_one_of(at(s, end + m), U"'′")) {
    words += *to_cardinal(s.substr(end, m)) + kMinute;
    end += m + 1;
    if (size_t n = digits_at(s, end); n > 0 && n <= 2) {
      words += *to_cardinal(s.substr(end, n)) + kSecond;
      end += n + (is_one_of(at(s, end + n), U"\"″") ? 1 : 0);
    }
  }
  // A hemisphere after an angle: "12°34'56\"S" -> "南緯十二度三十四分五十六秒"
  for (const auto& [letter, hemisphere] : kHemispheres) {
    if (unit->symbol == U"°" && starts_with(s, end, letter) && !is_letter(at(s, end + 1)) &&
        !is_one_of(before(s, i), U"緯経")) {
      words = hemisphere + words;
      end++;
    }
  }

  // "10%-20%" -> "十パーセントから二十パーセント"; a spaced dash only between percentages: "50 % - 70 %"
  for (std::u32string_view sign :
       {std::u32string_view(U"-"), std::u32string_view(kRangeTo), std::u32string_view(U" - ")}) {
    bool joins = numbers.size() == 1 && starts_with(s, end, sign) && (sign != U" - " || unit->symbol == U"%");
    size_t n = joins ? number_at(s, end + sign.size()) : 0;
    auto [next, next_end] = unit_after(end + sign.size() + n);
    size_t after = next_end + (at(s, next_end) == U' ' ? 1 : 0); // Not "5% - 3% = 2%"
    bool equation = sign == U" - " && (at(s, after) == U'=' || starts_with(s, after, U"イコール"));
    if (auto number = n > 0 ? to_cardinal(s.substr(end + sign.size(), n)) : std::nullopt;
        number && next == unit && !equation) {
      words += kRangeTo + unit->per + *number + unit->word;
      end = next_end;
    }
  }
  return Reading{end - i, words};
}

// ----- Expressions, fractions, ranges -----

// "1+2=3" -> "一プラス二イコール三"; a minus counts only in an equation.
std::optional<Reading> read_math(std::u32string_view s, size_t i) {
  size_t start = minus_at(s, i) ? i + 1 : i;
  if (!is_digit(at(s, start)) || !free_before(s, i)) {
    return std::nullopt;
  }
  size_t j = start + number_at(s, start);
  auto words = to_cardinal(s.substr(i, j - i));
  // Each operation: its symbol, its end, and the words up to it
  std::vector<std::tuple<std::u32string_view, size_t, std::u32string>> operations;
  while (words) {
    size_t k = at(s, j) == U' ' ? j + 1 : j;
    auto op = std::ranges::max_element(
        kOperators, {}, [&](const auto& o) { return starts_with(s, k, o.symbol) ? o.symbol.size() : 0; });
    // 0x1F: a hexadecimal prefix, not a product
    if (!starts_with(s, k, op->symbol) || (op->symbol == U"x" && k == start + 1 && at(s, start) == U'0')) {
      break;
    }
    k += op->symbol.size();
    if (at(s, k) == U' ') {
      k++;
    }
    // A negative operand: "1 - 2 = -1" -> "...イコールマイナス一"
    size_t sign = at(s, k) == U'-' && is_digit(at(s, k + 1)) ? 1 : 0;
    size_t n = number_at(s, k + sign);
    auto operand = to_cardinal(s.substr(k, sign + n));
    if (n == 0 || !operand) {
      break;
    }
    j = k + sign + n;
    *words += op->word + *operand;
    operations.emplace_back(op->symbol, j, *words);
  }
  // Without an equals sign, a minus is a dash: keep the operations before the first one
  if (std::ranges::none_of(operations, [](const auto& o) { return std::get<0>(o) == U"="; })) {
    operations.erase(std::ranges::find_if(operations, [](const auto& o) { return std::get<0>(o) == U"-"; }),
                     operations.end());
  }
  if (operations.empty()) {
    return std::nullopt;
  }
  return Reading{std::get<1>(operations.back()) - i, std::get<2>(operations.back())};
}

// "1/3" -> "三分の一", "-1/3" -> "マイナス三分の一", "2009/10" -> "二千九から十"; versions after a name stay
// numbers: "Windows 8/8.1" -> "Windows 八/八点一"
std::optional<Reading> read_fraction(std::u32string_view s, size_t i) {
  bool negative = minus_at(s, i);
  size_t start = negative ? i + 1 : i;
  if (!is_digit(at(s, start)) || !free_before(s, i) || before(s, i) == U'/' || after_name(s, i)) {
    return std::nullopt;
  }
  size_t a = number_at(s, start); // Also a decimal: "9.5/10" -> "十分の九点五"
  size_t j = start + a;
  bool spaced = at(s, j) == U' ';
  if (at(s, j + spaced) != U'/' || (spaced && at(s, j + 2) != U' ')) {
    return std::nullopt;
  }
  j += spaced ? 3 : 1;
  size_t b = digits_at(s, j);
  // Not a code such as a tyre size: "145/80R12"
  if (b == 0 || (at(s, j + b) == U'/' && is_digit(at(s, j + b + 1))) || is_letter(at(s, j + b))) {
    return std::nullopt;
  }
  auto numerator = s.substr(start, a);
  auto denominator = s.substr(j, b);
  auto top = to_cardinal(numerator);
  auto bottom = to_cardinal(denominator);
  if (!top || !bottom) {
    return Reading{j + b - i, std::nullopt};
  }
  uint64_t first = value_of(numerator);
  uint64_t second = value_of(denominator);
  if (!negative && !spaced && is_year(numerator, 1500) &&
      ((b == 2 && second == (first + 1) % 100) || (b == 4 && second == first + 1))) {
    auto end = b == 2 && second == 0 ? to_cardinal(numbers::to_digits(first + 1)) : bottom; // "1999/00": 二千
    return Reading{j + b - i, *top + kRangeTo + *end};
  }
  return Reading{j + b - i, (negative ? kNegative : U"") + *bottom + kFraction + *top};
}

// An address, a number for each group, also after a space: "3丁目1-1", "足立区千住3-92", "浜松町2 -4-1" ->
// "浜松町二の四の一"; not a score: "3-1で"
std::optional<Reading> read_address(std::u32string_view s, size_t i) {
  bool address = false;
  for (size_t k = i; k > 0 && i - k < 6 && !is_one_of(s[k - 1], U" 、。,()「」"); k--) {
    address =
        address || std::ranges::any_of(kAddressCues, [&](const auto& cue) { return s.substr(0, k).ends_with(cue); });
  }
  size_t n = digits_at(s, i);
  if (!address || n > 3) {
    return std::nullopt;
  }
  std::u32string words = *to_cardinal(s.substr(i, n));
  size_t j = i + n;
  for (size_t k = at(s, j) == U' ' ? j + 1 : j; at(s, k) == U'-' && digits_at(s, k + 1) > 0 && digits_at(s, k + 1) <= 3;
       k = at(s, j) == U' ' ? j + 1 : j) {
    words += kAddressJoint + *to_cardinal(s.substr(k + 1, digits_at(s, k + 1)));
    j = k + 1 + digits_at(s, k + 1);
  }
  if (j == i + n || is_digit(at(s, j)) || at(s, j) == U'.' || word_at(s, j, kScoreResults) > 0) {
    return std::nullopt;
  }
  return Reading{j - i, words};
}

// "3-5" -> "三から五", "2-1" -> "二対一", "17-25で" -> "十七対二十五で"
std::optional<Reading> read_range(std::u32string_view s, size_t i) {
  if (!is_digit(at(s, i)) || !free_before(s, i) || before(s, i) == U'-') {
    return std::nullopt;
  }
  if (auto address = read_address(s, i)) {
    return address;
  }
  size_t a = number_at(s, i);
  // "1 000-2 000": two numbers grouped by spaces
  bool spaced = spaced_at(s, i) > 0 && at(s, i + spaced_at(s, i)) == U'-' && spaced_at(s, i + spaced_at(s, i) + 1) > 0;
  a = spaced ? spaced_at(s, i) : a;
  size_t j = i + a;
  if (!is_one_of(at(s, j), U"-－―—ー")) {
    return std::nullopt;
  }
  size_t b = spaced ? spaced_at(s, j + 1) : number_at(s, j + 1);
  size_t end = j + 1 + b;
  if (b == 0 || (at(s, end) == U'-' && is_digit(at(s, end + 1)))) {
    return std::nullopt;
  }
  auto from = s.substr(i, a);
  auto to = s.substr(j + 1, b);
  uint64_t first = value_of(from.substr(0, from.find(U'.')));
  uint64_t second = value_of(to.substr(0, to.find(U'.')));
  Match range{.kind = Kind::RANGE, .numbers = {{.integer = std::u32string(from)}, {.integer = std::u32string(to)}}};
  range.context = Context(s, {j, j + 1});
  if (numbers::is_model_code(range)) {
    return std::nullopt; // "Boeing 737-800"
  }
  auto low = to_cardinal(from);
  auto high = to_cardinal(to);
  if (!low || !high) {
    return std::nullopt;
  }
  if (is_year(from) && b == 2 && (second > first % 100 || second == (first + 1) % 100)) {
    if (second == 0 && first % 100 == 99) { // "1999-00": into the next century
      high = to_cardinal(numbers::to_digits(first + 1));
    }
    return Reading{end - i, *low + range_counter(s, from, end) + kRangeTo + *high}; // "2023-24"
  }
  // Not "である" nor "です": "114 - 119である"
  bool score = word_at(s, end, kScoreResults) > 0 && !starts_with(s, end, U"であ") && !starts_with(s, end, U"です");
  // A score, also before a team: "2-1", "0-0", "17-25で", "8-2FC"
  bool whole = from.find(U'.') == std::u32string_view::npos && to.find(U'.') == std::u32string_view::npos;
  if (whole && a <= 3 && b <= 3 && ((second <= first && a <= 2 && b <= 2) || score)) {
    return Reading{end - i, *low + kScore + *high};
  }
  if (second < first || is_letter(at(s, end))) {
    return std::nullopt;
  }
  return Reading{end - i, *low + range_counter(s, from, end) + kRangeTo + *high};
}

// Any other number: "-12.5" -> "マイナス十二点五"
std::optional<Reading> read_number(std::u32string_view s, size_t i) {
  // A decimal without its leading zero: ".5" -> "零点五"; not after a number an earlier pass read: "二.49"
  if (at(s, i) == U'.' && is_digit(at(s, i + 1)) && free_before(s, i) &&
      !is_one_of(before(s, i), U"〇零一二两兩三四五六七八九十百千万萬亿億兆")) {
    size_t n = digits_at(s, i + 1);
    return Reading{1 + n, to_cardinal(U"0" + std::u32string(s.substr(i, 1 + n)))};
  }
  if (at(s, i) == U'-' && is_one_of(before(s, i), U"万億兆") && is_digit(at(s, i + 1))) {
    return Reading{1, kRangeTo}; // "3万-5万"
  }
  bool sign = minus_at(s, i);
  size_t start = sign ? i + 1 : i;
  size_t n = number_at(s, start);
  if (n == 0) {
    return std::nullopt;
  }
  // A whole number with a zero decimal before a scale: "10.0万" -> "十万"
  if (size_t point = s.substr(start, n).find(U'.'); point < n && is_one_of(at(s, start + n), U"万億兆") &&
                                                    value_of(s.substr(start + point + 1, n - point - 1)) == 0) {
    return Reading{start + n - i, to_cardinal(s.substr(i, start + point - i))};
  }
  // A thousand written beside 万 or above keeps its one, as in 一千万: "1000万" -> "一千万", "6万1000円" -> "六万一千円"
  if (!sign && (s.substr(start, n) == U"1000" || s.substr(start, n) == U"1,000") &&
      (is_one_of(at(s, start + n), U"万億兆") || is_one_of(before(s, i), U"万億兆"))) {
    return Reading{n, kDigits[1] + kDigitUnits[3]};
  }
  // A decade, not a model name: "1980s" -> "千九百八十年代", "60's", "'70s"; but "T490s", "TOKYO2020s"
  size_t decade = at(s, start + n) == U's' ? 1 : starts_with(s, start + n, U"'s") ? 2 : 0;
  if (decade > 0 && !sign && !is_letter(before(s, i)) && !is_letter(at(s, start + n + decade)) &&
      digits_at(s, start) == n && n >= 2 && digit_value(at(s, start + n - 1)) == 0) {
    return Reading{n + decade, *to_cardinal(s.substr(start, n)) + kDecade};
  }
  if (word_at(s, start + n, kOrdinals) > 0 && !is_letter(at(s, start + n + 2))) {
    uint64_t value = value_of(s.substr(start, n));
    if (sign || n > 2 || digit_value(at(s, start)) == 0) {
      return Reading{start + n - i, std::nullopt};
    }
    auto ones = static_cast<size_t>(value % (value < 20 ? 20 : 10));
    std::u32string tens = value < 20 ? U"" : kEnglishTens[value / 10];
    return Reading{start + n + 2 - i,
                   tens + (ones == 0 ? kEnglishTenth : kEnglishOrdinals[ones])}; // "2nd" -> "セカンド"
  }
  return Reading{start + n - i, to_cardinal(s.substr(i, start + n - i))};
}

// --------------------
// ----- Language -----
// --------------------

/**
 * Spells out Arabic numbers in Japanese kanji numerals as they are said, in the 万, 億, 兆 system: 2024 -> 二千二十四,
 * 1000000 -> 百万, 3.5 -> 三点五. Counters and the words of dates and times stay as written after them (3人 -> 三人,
 * 5月17日 -> 五月十七日). In order, it reads the signs between numbers, dates, times and ratios, codes (telephone
 * numbers, addresses, leading zeros) digit by digit, money, units and percentages, expressions, fractions, ranges and
 * scores, and plain numbers. Full-width digits count as digits.
 */
class Japanese final : public Language {
public:
  Japanese() : Language({.characters = &kCharacters, .terms = &kTerms, .symbols = &kSymbols}) {}

  void read_numbers(Document& document) const override {
    // Each pass rewrites a draft in turn: later passes see the words of earlier ones
    Document draft(document.text());
    for (auto read : {read_sign, read_joint, read_date, read_time, read_code, read_money, read_measure, read_math,
                      read_fraction, read_range, read_number}) {
      substitute(draft, read);
    }

    // The changes of the draft are the edits of the document
    for (auto& [span, words] : draft.changes()) {
      document.replace(span, std::move(words));
    }
  }
};
} // namespace

const Language& language() {
  static const Japanese language;
  return language;
}

} // namespace verbalis::languages::ja
