#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace verbalis::languages::ko {

namespace {
using namespace text;
using namespace numbers::cjk;
using numbers::cjk::Reading; // Not text::Reading
// A small value: a month, a day, a count; values past uint64_t stay at its maximum
using Value = uint64_t;

// ASCII only, unlike the shared one: with normalize off, full-width digits stay as written
bool is_digit(char32_t c) {
  return c >= U'0' && c <= U'9';
}

bool is_hangul(char32_t c) {
  return (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0x3131 && c <= 0x318E);
}

bool is_word(char32_t c) {
  return is_digit(c) || is_letter(c) || is_hangul(c);
}

size_t digits_at(std::u32string_view s, size_t i) {
  size_t j = i;
  while (j < s.size() && is_digit(s[j])) {
    j++;
  }
  return j - i;
}

// Whether i starts a group of thousands after a comma: the 234 of "1,234"
bool in_thousands(std::u32string_view s, size_t i) {
  return before(s, i) == U',' && is_digit(before(s, i, 2)) && digits_at(s, i) == 3;
}

// A number can start at i: no letter, digit, point, or thousands comma is written right before it ("1,3루" is a list).
bool free_before(std::u32string_view s, size_t i) {
  char32_t c = before(s, i);
  return !is_digit(c) && !is_letter(c) && c != U'.' && !in_thousands(s, i);
}

// Length of the longest word of a table at i, or 0.
template <typename Table>
size_t word_at(std::u32string_view s, size_t i, const Table& table) {
  size_t length = 0;
  for (const auto& w : table) {
    if (w.size() > length && starts_with(s, i, w)) {
      length = w.size();
    }
  }
  return length;
}

// Length of a number at i, with groups of thousands and decimals ("1,234.5"), or 0.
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
    // Groups of thousands with spaces: "1 000 000"
    while (j == i + n || s[j - 4] == U' ') {
      if (at(s, j) != U' ' || digits_at(s, j + 1) != 3) {
        break;
      }
      j += 4;
    }
  }
  if (at(s, j) == U'.' && digits_at(s, j + 1) > 0) {
    j += 1 + digits_at(s, j + 1);
  }
  return j - i;
}

// The value of the digits of a number: "1,234" -> 1234
Value value_of(std::u32string_view digits) {
  constexpr Value kMax = std::numeric_limits<Value>::max();
  Value value = 0;
  for (char32_t c : digits) {
    if (is_digit(c)) {
      Value d = c - U'0';
      value = value > (kMax - d) / 10 ? kMax : value * 10 + d;
    }
  }
  return value;
}

// The digits of a number alone, without leading zeros: "0,012" -> "12", "0" -> ""
std::u32string digits_of(std::u32string_view number) {
  std::u32string digits;
  for (char32_t c : number) {
    if (is_digit(c) && !(digits.empty() && c == U'0')) {
      digits += c;
    }
  }
  return digits;
}

// The sum of two runs of digits: "9" + "11" -> "20"
std::u32string add(std::u32string_view a, std::u32string_view b) {
  std::u32string sum;
  unsigned carry = 0;
  for (size_t k = 0; k < a.size() || k < b.size() || carry > 0; k++) {
    unsigned d =
        carry + (k < a.size() ? a[a.size() - 1 - k] - U'0' : 0) + (k < b.size() ? b[b.size() - 1 - k] - U'0' : 0);
    sum.insert(sum.begin(), static_cast<char32_t>(U'0' + d % 10));
    carry = d / 10;
  }
  return digits_of(sum);
}

std::u32string join(const std::u32string& a, const std::u32string& b) {
  return a.empty() ? b : b.empty() ? a : a + U" " + b;
}

// Whether words end in a final consonant, which picks a particle: "칠과", "사와"
bool closed(std::u32string_view words) {
  char32_t c = words.empty() ? 0 : words.back();
  return c >= 0xAC00 && c <= 0xD7A3 && (c - 0xAC00) % 28 != 0;
}

// Words with the topic particle: "십은", "오는"
std::u32string topic(const std::u32string& words) {
  return words + (closed(words) ? kTopic : kTopicOpen);
}

// The particle "and" after words: "칠과", "사와"
const std::u32string& with_particle(std::u32string_view words) {
  return closed(words) ? kWith : kWithOpen;
}

// ----- Words of numbers -----

// Digits one by one: Sino-Korean, or 공 for 0 in a code (K9)
std::u32string each_digit(std::u32string_view digits, bool code) {
  std::u32string words;
  for (char32_t c : digits) {
    if (is_digit(c)) {
      words += c == U'0' && code ? kCodeZero : kDigits[c - U'0'];
    }
  }
  return words;
}

// A whole number in Sino-Korean, by groups of four digits with a space after each (K2.2, K2.3): 1234567 ->
// "백이십삼만 사천오백육십칠"; a 1 before 십, 백, 천, and 만 is silent. Past the groups of 경, digit by digit.
std::u32string sino_value(std::u32string_view number) {
  std::u32string digits = digits_of(number);
  if (digits.empty()) {
    return kDigits[0];
  }
  size_t groups = (digits.size() + 3) / 4;
  if (groups > kGroupUnits.size()) {
    return each_digit(digits, true);
  }
  std::u32string words;
  for (size_t k = groups; k-- > 0;) {
    size_t end = digits.size() - 4 * k;
    std::u32string_view group = std::u32string_view(digits).substr(end < 4 ? 0 : end - 4, end < 4 ? end : 4);
    std::u32string part;
    for (size_t p = group.size(); p-- > 0;) {
      unsigned d = group[group.size() - 1 - p] - U'0';
      if (d > 0) {
        part += (d == 1 && p > 0 ? U"" : kDigits[d]) + kDigitUnits[p];
      }
    }
    if (part.empty()) {
      continue;
    }
    words = join(words, (part == kDigits[1] && k == 1 ? U"" : part) + kGroupUnits[k]);
  }
  return words;
}

std::u32string sino_value(Value value) {
  return sino_value(numbers::to_digits(value));
}

// A number such as "-1,234.5" in Sino-Korean ("마이너스 천이백삼십사 점 오"); longer than 20 digits, digit by digit.
std::u32string sino(std::u32string_view number) {
  std::u32string sign;
  if (number.starts_with(U'-')) {
    sign = kNegative + U" ";
    number.remove_prefix(1);
  }
  size_t point = number.find(U'.');
  std::u32string_view integer = number.substr(0, point);
  auto digits = static_cast<size_t>(std::ranges::count_if(integer, is_digit));
  std::u32string words = digits > 20 ? each_digit(integer, true) : sino_value(integer);
  if (point != std::u32string_view::npos) {
    words += U" " + kPoint + U" " + each_digit(number.substr(point + 1), false);
  }
  return sign + words;
}

// A native number from 1 to 99 (K3.1): standalone ("스물하나") or before a counter ("스물한", "스무")
std::u32string native(Value n, bool counting) {
  if (counting && n == 20) {
    return kTwenty;
  }
  return kNativeTens[static_cast<size_t>(n / 10)] + (counting ? kNativeCounting : kNative)[static_cast<size_t>(n % 10)];
}

// ----- Quantities: a number with its scale words -----

struct Quantity {
  size_t length = 0;
  std::u32string words; // In Sino-Korean
  bool whole = false;   // No decimals
  Value value = 0;      // If whole
};

// A number at i with the scale words written after it (K2.4): "83만8천", "1억2천만", "1.5억", "3천억".
std::optional<Quantity> quantity_at(std::u32string_view s, size_t i) {
  size_t n = number_at(s, i);
  if (n == 0) {
    return std::nullopt;
  }
  std::u32string_view first = s.substr(i, n);
  if (first.find(U'.') != std::u32string_view::npos) {
    // A decimal keeps its scale glued: "1.5억" -> "일 점 오억"
    size_t j = i + n;
    std::u32string scale;
    if (is_one_of(at(s, j), kSmallScales)) {
      scale += s[j++];
    }
    if (is_one_of(at(s, j), kLargeScales)) {
      scale += s[j++];
    }
    return Quantity{j - i, sino(first) + scale, false, 0};
  }
  std::u32string total; // Its digits
  size_t j = i;
  while (true) {
    size_t m = number_at(s, j);
    // Past 20 digits a chunk is read digit by digit
    if (m == 0 || m > 20 || s.substr(j, m).find(U'.') != std::u32string_view::npos) {
      break;
    }
    std::u32string chunk = digits_of(s.substr(j, m));
    size_t k = j + m;
    if (size_t small = kSmallScales.find(at(s, k)); at(s, k) != 0 && small != std::u32string_view::npos) {
      chunk.append(chunk.empty() ? 0 : small + 1, U'0');
      k++;
    }
    bool large = false;
    // Not the 경 of 경기: "3경기" -> "세 경기"
    if (size_t big = kLargeScales.find(at(s, k));
        at(s, k) != 0 && big != std::u32string_view::npos && !starts_with(s, k, kGames)) {
      chunk.append(chunk.empty() ? 0 : 4 * (big + 1), U'0');
      k++;
      large = true;
    }
    std::u32string sum = add(total, chunk);
    // Past the groups of 경, the scale stays as written: "10000경" -> "만경"
    if (sum.size() > 4 * kGroupUnits.size()) {
      break;
    }
    total = sum;
    j = k;
    if (!large) {
      break;
    }
  }
  if (j == i) {
    return Quantity{n, sino(first), false, 0};
  }
  return Quantity{j - i, sino_value(total), true, value_of(total)};
}

// ----- Counters -----

// The word before i, back to a space: "루이 14세" -> "루이"
std::u32string_view word_before(std::u32string_view s, size_t i) {
  size_t end = before(s, i) == U' ' ? i - 1 : i;
  size_t start = end;
  while (start > 0 && s[start - 1] != U' ') {
    start--;
  }
  return s.substr(start, end - start);
}

// A counter at i that a particle, an ending, or no Hangul follows: its length and whether it takes native numbers
struct Counter {
  size_t length = 0;
  bool native = false;
};

Counter counter_at(std::u32string_view s, size_t i) {
  size_t a = word_at(s, i, kNativeCounters);
  size_t b = word_at(s, i, kSinoCounters);
  size_t n = std::max(a, b);
  if (n == 0) {
    return {};
  }
  // 개 counts before a noun too: "5개광역시" -> "다섯 개광역시"
  bool piece = n == 1 && a == 1 && starts_with(s, i, kPiece);
  if (is_hangul(at(s, i + n)) && word_at(s, i + n, kParticles) == 0 && !piece) {
    return {};
  }
  return {n, a >= b};
}

// The words of a quantity before a counter (K3, K4): "3명" -> "세 명", "6월" -> "유월", "2번째" -> "두 번째"
std::u32string counted(const Quantity& q, std::u32string_view counter, bool native_counter, std::u32string_view s,
                       size_t start, size_t end, bool prefixed) {
  std::u32string c(counter);
  bool small = q.whole && q.value >= 1 && q.value <= 99 && !prefixed;
  if (c == kMonth && q.whole && q.value >= 1 && q.value <= 12) {
    return kMonths[static_cast<size_t>(q.value)];
  }
  if (c == kOrdinalShort && small) {
    return (q.value == 1 ? kFirst : native(q.value, false)) + c;
  }
  if (c == kOrdinal && small) {
    return (q.value == 1 ? kFirst : native(q.value, true)) + U" " + c;
  }
  if (c == kRegnal) {
    for (const auto& name : kRegnalNames) {
      if (word_before(s, start) == name) {
        return q.words + c;
      }
    }
  }
  bool use_native = native_counter && small;
  // "20대" counts ages, "5대 대통령" a rank; "3대가", "2대 이상", "20 대만", "자동차 3대" count cars
  bool more = at(s, end) == U' ' && word_at(s, end + 1, kAmounts) > 0;
  bool age = q.value % 10 == 0 && at(s, start + q.length) != U' ';
  bool machine = std::ranges::find(kMachineWords, word_before(s, start)) != kMachineWords.end();
  if (c == kMachines && !machine && (age || !(is_hangul(at(s, end)) || more))) {
    use_native = false;
  }
  // 개 before a noun as before a limited counter: "5개광역시" -> "다섯 개광역시", "65개소" -> "육십오 개소"
  bool piece = c == kPiece && is_hangul(at(s, end)) && word_at(s, end, kParticles) == 0;
  for (const auto& [limited, up_to] : kNativeLimits) {
    if ((c == limited || (piece && limited == kCountries)) && q.value > Value(up_to)) {
      use_native = false;
    }
  }
  if (c == kHour && q.value > 12) {
    use_native = false;
  }
  if (c == kNumber) {
    size_t k = at(s, end) == U' ' ? end + 1 : end;
    // A number's name: before a numbered noun, a mark, or 이, 으로, 을 ("1번으로", "6번)"); else a count
    std::u32string_view particle = s.substr(end, word_at(s, end, kParticles));
    bool name = word_at(s, k, kNumberedNouns) > 0 || (!is_hangul(at(s, end)) && at(s, end) != U' ') ||
                std::ranges::find(kNameParticles, particle) != kNameParticles.end();
    use_native = use_native && !name;
  }
  return (use_native ? native(q.value, true) : q.words) + U" " + c;
}

// ----- Passes -----

// A unit at i that no letter or digit continues
const Unit* unit_at(std::u32string_view s, size_t i) {
  const Unit* found = nullptr;
  for (const auto& unit : kUnits) {
    if ((!found || unit.symbol.size() > found->symbol.size()) && starts_with(s, i, unit.symbol)) {
      char32_t next = at(s, i + unit.symbol.size());
      if (!is_letter(next) && !is_digit(next)) {
        found = &unit;
      }
    }
  }
  return found;
}

bool is_temperature(const Unit& unit) {
  return unit.word == kDegrees;
}

// An equation of numbers: "5 - 3 = 2" -> "오 빼기 삼은 이", "5% - 3% = 2%" -> "오 퍼센트 빼기 삼 퍼센트는 이 퍼센트".
// Read first, so the - between percentages isn't a range.
std::optional<Reading> read_equation(std::u32string_view s, size_t i) {
  if (!free_before(s, i) || before(s, i) == U'-') {
    return std::nullopt;
  }
  auto space = [&](size_t k) { return k + (at(s, k) == U' ' ? 1 : 0); };
  auto term = [&](size_t& k) -> std::optional<std::u32string> {
    auto q = quantity_at(s, k);
    if (!q) {
      return std::nullopt;
    }
    k += q->length;
    if (at(s, k) != U'%') {
      return q->words;
    }
    ++k;
    return q->words + U" " + kPercentWord;
  };
  size_t k = i;
  auto words = term(k);
  if (!words) {
    return std::nullopt;
  }
  int operations = 0;
  for (;;) {
    size_t j = space(k);
    char32_t c = at(s, j);
    const std::u32string* operation = c == U'+'              ? &kPlus :
                                      c == U'-' || c == U'−' ? &kSubtracted :
                                      c == U'×'              ? &kTimes :
                                      c == U'÷'              ? &kDivided :
                                                               nullptr;
    if (operation == nullptr) {
      break;
    }
    j = space(j + 1);
    auto next = term(j);
    if (!next) {
      break;
    }
    *words += U" " + *operation + U" " + *next;
    k = j;
    ++operations;
  }
  size_t j = space(k);
  if (operations == 0 || at(s, j) != U'=') {
    return std::nullopt;
  }
  j = space(j + 1);
  auto right = term(j);
  if (!right || (is_word(at(s, j)) && word_at(s, j, kParticles) == 0)) { // "2+2=4라는": a particle may follow
    return std::nullopt;
  }
  return Reading{j - i, topic(*words) + U" " + *right};
}

// Signs between words, company forms, Roman numeral characters, and numbers read digit by digit after a word.
std::optional<Reading> read_sign(std::u32string_view s, size_t i) {
  char32_t c = at(s, i);
  if (c == U'㈜') {
    return Reading{1, kCompany};
  }
  if (starts_with(s, i, kCompanyShort)) {
    return Reading{kCompanyShort.size(), kCompany};
  }
  if (c >= U'Ⅰ' && c <= U'Ⅻ' && !is_digit(at(s, i + 1)) && !is_letter(at(s, i + 1))) {
    return Reading{1, sino_value(c - U'Ⅰ' + 1)};
  }
  // A hashtag; but not after a word, "C#"
  if (c == U'#' && !is_word(before(s, i)) && (is_hangul(at(s, i + 1)) || is_letter(at(s, i + 1)))) {
    return Reading{1, kHashtag};
  }
  if (starts_with(s, i, U" & ")) {
    return Reading{3, U" " + kAnd + U" "};
  }
  // But "S&P", one letter on each side, as written
  if (c == U'&' && !(is_letter(before(s, i)) && is_letter(at(s, i + 1)) && !is_letter(before(s, i, 2)) &&
                     !is_letter(at(s, i + 2)))) {
    return Reading{1, is_letter(before(s, i)) ? U" " + kAnd + U" " : kAnd};
  }
  if (starts_with(s, i, kNewsAgency) && !is_digit(at(s, i + kNewsAgency.size()))) {
    return Reading{kNewsAgency.size(), before(s, i) == U'/' ? kNewsAgencyCredit : kNewsAgencyName};
  }
  if (size_t r = word_at(s, i, kRomans);
      r > 0 && !is_letter(before(s, i)) && !is_letter(at(s, i + r)) && !is_digit(at(s, i + r))) {
    return Reading{r, sino_value(*numbers::roman_value(s.substr(i, r)))};
  }
  if (size_t n = number_at(s, i); n > 0 && free_before(s, i) && before(s, i) != U'-') {
    // Scientific notation: "1.5e-3" -> "일 점 오 곱하기 십의 마이너스 삼 승"
    size_t k = i + n + 1;
    bool minus = at(s, k) == U'-';
    k += is_one_of(at(s, k), U"-+") ? 1 : 0;
    if (size_t e = digits_at(s, k);
        is_one_of(at(s, i + n), U"eE") && digits_at(s, i) <= 3 && e > 0 && e <= 3 && !is_word(at(s, k + e))) {
      return Reading{k + e - i, sino(s.substr(i, n)) + U" " + kTimes + U" " + kDigitUnits[1] + kOf + U" " +
                                    (minus ? kNegative + U" " : U"") + sino(s.substr(k, e)) + U" " + kPower};
    }
    // A relation between numbers: "1=1" -> "일은 일", "10 > 5" -> "십은 오보다 크다"
    k = i + n + (at(s, i + n) == U' ' ? 1 : 0);
    for (const auto& [sign, word] : kRelations) {
      if (!starts_with(s, k, sign)) {
        continue;
      }
      size_t l = k + sign.size() + (at(s, k + sign.size()) == U' ' ? 1 : 0);
      size_t m = number_at(s, l);
      if (m == 0 || is_word(at(s, l + m))) {
        break;
      }
      std::u32string left = topic(sino(s.substr(i, n))) + U" ";
      if (word.empty()) {
        return Reading{l - i, left};
      }
      std::u32string right = sino(s.substr(l, m));
      std::u32string than = sign == U"≠" ? with_particle(right) : kThan;
      return Reading{l + m - i, left + right + than + U" " + word};
    }
  }
  for (const auto& [sign, word] : kComparisons) {
    // Not an angle bracket: "<2020년 국방백서>"; one space may follow: "< 5"; a particle may follow, on the word:
    // "≥ 18인" -> "십팔 이상인"
    size_t k = i + sign.size() + (at(s, i + sign.size()) == U' ' ? 1 : 0);
    if (auto q =
            starts_with(s, i, sign) && is_digit(at(s, k)) && !is_word(before(s, i)) ? quantity_at(s, k) : std::nullopt;
        q && (!is_hangul(at(s, k + q->length)) || word_at(s, k + q->length, kNameParticles) > 0)) {
      return Reading{k + q->length - i, q->words + U" " + word};
    }
  }
  // About a number: "~50", "≈ 3.14" -> "약 오십", "약 삼 점 일사"; but a range: "10 ~50"
  if (size_t k = i + 1 + (at(s, i + 1) == U' ' ? 1 : 0);
      is_digit(at(s, k)) &&
      (c == U'≈' || (c == U'~' && k == i + 1 && (before(s, i) == 0 || is_one_of(before(s, i), U" (")) &&
                     !is_word(before(s, i, 2)) && !is_one_of(before(s, i, 2), U"%)")))) {
    return Reading{k - i, kApproximately + U" "};
  }
  for (const auto& f : kFractionCharacters) {
    if (c == f.character) {
      return Reading{1, (is_digit(before(s, i)) ? U" " : U"") + sino_value(Value(f.denominator)) + kFraction + U" " +
                            sino_value(Value(f.numerator))};
    }
  }
  // "D-1" -> "D 마이너스 일"
  if (c == U'D' && at(s, i + 1) == U'-' && is_digit(at(s, i + 2)) && !is_letter(before(s, i))) {
    return Reading{2, U"D " + kNegative + U" "};
  }
  // + between words, glued or spaced: "출루율+장타율", "60% + 네티즌"
  auto word_end = [&](size_t k) { return is_word(before(s, k)) || is_one_of(before(s, k), U"%)"); };
  if (c == U'+' && word_end(i) && (is_word(at(s, i + 1)) || at(s, i + 1) == U'(')) {
    return Reading{1, U" " + kPlus + U" "};
  }
  if (starts_with(s, i, U" + ") && word_end(i) && is_word(at(s, i + 3))) {
    return Reading{3, U" " + kPlus + U" "};
  }
  for (auto [sign, word] : {std::pair{U'×', kTimes}, {U'÷', kDivided}}) {
    if (c == sign && is_digit(before(s, i)) && is_digit(at(s, i + 1))) {
      return Reading{1, U" " + word + U" "};
    }
    if (c == U' ' && at(s, i + 1) == sign && at(s, i + 2) == U' ' && is_digit(before(s, i)) && is_digit(at(s, i + 3))) {
      return Reading{3, U" " + word + U" "};
    }
  }
  // A dimension or a product: "1920x1080", "105x55cm"; not a hexadecimal number, "0x1F"
  if (c == U'x' && is_digit(before(s, i)) && is_digit(at(s, i + 1))) {
    size_t a = i;
    while (a > 0 && is_digit(s[a - 1])) {
      a--;
    }
    size_t b = i + 1 + digits_at(s, i + 1);
    if (!is_letter(before(s, a)) && s.substr(a, i - a) != U"0" && (!is_letter(at(s, b)) || unit_at(s, b))) {
      return Reading{1, U" " + kTimes + U" "};
    }
  }
  if ((starts_with(s, i, U"vs") || starts_with(s, i, U"VS")) && !is_letter(before(s, i)) && !is_letter(at(s, i + 2))) {
    return Reading{at(s, i + 2) == U'.' ? 3U : 2U, kScore};
  }
  if (size_t w = word_at(s, i, kDigitWords); w > 0 && !is_hangul(before(s, i)) && !is_letter(before(s, i))) {
    size_t space = at(s, i + w) == U' ' ? 1 : 0; // "코로나 19"
    size_t n = digits_at(s, i + w + space);
    if (n > 0 && !is_digit(at(s, i + w + space + n)) && at(s, i + w + space + n) != U'.') {
      return Reading{w + space + n,
                     std::u32string(s.substr(i, w + space)) + each_digit(s.substr(i + w + space, n), false)};
    }
  }
  return std::nullopt;
}

// A month and a day that exist (2월 30일 doesn't; 29 passes, the year is unknown here)
bool is_date(Value month, Value day) {
  static constexpr Value kDays[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return month >= 1 && month <= 12 && day >= 1 && day <= kDays[static_cast<size_t>(month - 1)];
}

// "2024.10.9.", "2024. 10. 9.", "2024-10-09", "2024/10/9" (K5.3); "'24년" (K5.5); "6·25", "3·1절" digit by digit.
std::optional<Reading> read_date(std::u32string_view s, size_t i) {
  if (is_one_of(at(s, i), U"'") && !is_digit(before(s, i)) && digits_at(s, i + 1) == 2 &&
      starts_with(s, i + 3, kYear)) {
    return Reading{3 + kYear.size(), sino(s.substr(i + 1, 2)) + U" " + kYear};
  }
  bool after_sentence = before(s, i) == U'.' && is_hangul(before(s, i, 2));
  if (!is_digit(at(s, i)) || !(free_before(s, i) || after_sentence) || is_one_of(before(s, i), U"-/")) {
    return std::nullopt;
  }
  size_t a = digits_at(s, i);
  // A day named by its date, not a list ("60·70·80대"): "6·25", "9·19", and "4.19" digit by digit
  if (a <= 2 && is_one_of(at(s, i + a), U"·・.") && !is_one_of(before(s, i), U"·・")) {
    size_t b = digits_at(s, i + a + 1);
    size_t e = i + a + 1 + b;
    char32_t next = at(s, e);
    Value month = value_of(s.substr(i, a));
    Value day = value_of(s.substr(i + a + 1, b));
    bool dot = at(s, i + a) == U'.';
    auto in = [&](const auto& days) {
      return std::ranges::any_of(days, [&](auto d) { return month == Value(d.first) && day == Value(d.second); });
    };
    bool named = in(kNamedDays);
    bool date = in(kDateDays);
    // After a dot, only a named day before a word: "4.19와", "5.18 민주묘지"; never "4.3배", "4.3%"
    bool word_after = is_hangul(next) ? counter_at(s, e).length == 0 :
                                        next == U' ' && is_hangul(at(s, e + 1)) && counter_at(s, e + 1).length == 0;
    if (b >= 1 && b <= 2 && !is_digit(next) && !is_letter(next) && !is_one_of(next, U"·・") && is_date(month, day) &&
        counter_at(s, e).length == 0 && (!dot || ((named || date) && word_after))) {
      if (date) {
        return Reading{e - i, kMonths[static_cast<size_t>(month)] + U" " + sino_value(day) + U" " + kDay};
      }
      // From October as two numbers: "12·12" -> "십이·십이"
      if (month >= 10 && !named) {
        return Reading{e - i, sino(s.substr(i, a)) + s[i + a] + sino(s.substr(i + a + 1, b))};
      }
      return Reading{e - i, each_digit(s.substr(i, a), false) + each_digit(s.substr(i + a + 1, b), false)};
    }
  }
  if (a != 4) {
    return std::nullopt;
  }
  char32_t separator = at(s, i + 4);
  if (!is_one_of(separator, U".-/")) {
    return std::nullopt;
  }
  size_t gap = separator == U'.' && at(s, i + 5) == U' ' ? 1 : 0;
  size_t j = i + 5 + gap;
  size_t m = digits_at(s, j);
  if (m == 0 || m > 2 || at(s, j + m) != separator) {
    return std::nullopt;
  }
  size_t k = j + m + 1 + (gap && at(s, j + m + 1) == U' ' ? 1 : 0);
  size_t d = digits_at(s, k);
  Value month = value_of(s.substr(j, m));
  Value day = value_of(s.substr(k, d));
  if (d == 0 || d > 2 || !is_date(month, day) || is_digit(at(s, k + d)) ||
      (at(s, k + d) == U'.' && is_digit(at(s, k + d + 1)))) {
    return std::nullopt;
  }
  size_t end = k + d + (separator == U'.' && at(s, k + d) == U'.' ? 1 : 0);
  return Reading{end - i, sino(s.substr(i, 4)) + U" " + kYear + U" " + kMonths[static_cast<size_t>(month)] + U" " +
                              sino(s.substr(k, d)) + U" " + kDay};
}

struct Clock {
  size_t length;
  std::u32string words;
};

// The hour of a clock (K6.1): native from 1 to 12, else Sino-Korean
std::u32string hour_words(Value hour) {
  return (hour >= 1 && hour <= 12 ? native(hour, true) : sino_value(hour)) + U" " + kHour;
}

// "14:30", "9:05:10" (K6.2); "2:01.35", a race time (minutes, seconds, and their fraction)
std::optional<Clock> clock_at(std::u32string_view s, size_t i) {
  size_t h = digits_at(s, i);
  if (h == 0 || h > 2 || at(s, i + h) != U':' || digits_at(s, i + h + 1) != 2) {
    return std::nullopt;
  }
  Value hour = value_of(s.substr(i, h));
  Value minute = value_of(s.substr(i + h + 1, 2));
  size_t j = i + h + 3;
  // The fraction after a point or a comma: "2:09,02"; but not a list, "14:30,15:00"
  size_t f = is_one_of(at(s, j), U".,") ? digits_at(s, j + 1) : 0;
  if (at(s, j) == U',' && (f > 3 || at(s, j + 1 + f) == U':')) {
    f = 0;
  }
  if (f > 0) {
    if (minute > 59) {
      return std::nullopt;
    }
    return Clock{j + 1 + f - i,
                 sino_value(hour) + U" " + kMinute + U" " +
                     sino(std::u32string(s.substr(i + h + 1, 2)) + U"." + std::u32string(s.substr(j + 1, f))) + U" " +
                     kSecond};
  }
  if (hour > 24 || minute > 59 || is_digit(at(s, j))) {
    return std::nullopt;
  }
  std::u32string words = hour_words(hour);
  // Zeros are read only at midnight with seconds: "00:00:00" -> "영 시 영 분 영 초", but "00:00" -> "영 시"
  bool midnight = hour == 0 && at(s, j) == U':' && digits_at(s, j + 1) == 2;
  if (minute > 0 || midnight) {
    words += U" " + sino_value(minute) + U" " + kMinute;
  }
  if (at(s, j) == U':' && digits_at(s, j + 1) == 2) {
    Value second = value_of(s.substr(j + 1, 2));
    if (second > 59) {
      return std::nullopt;
    }
    words += second > 0 || midnight ? U" " + sino_value(second) + U" " + kSecond : U"";
    j += 3;
  }
  return Clock{j - i, words};
}

// A time or a range of times: "09:30~18:00" -> "아홉 시 삼십 분에서 십팔 시"; a pair that is no time is a score:
// "2:1" -> "이 대 일" (K8.2)
std::optional<Reading> read_time(std::u32string_view s, size_t i) {
  if (!is_digit(at(s, i)) || !free_before(s, i) || before(s, i) == U':') {
    return std::nullopt;
  }
  auto clock = clock_at(s, i);
  if (!clock) {
    size_t a = digits_at(s, i);
    size_t b = at(s, i + a) == U':' ? digits_at(s, i + a + 1) : 0;
    // "48:12분": minutes and seconds before the word for minutes, not a score
    if (a > 0 && a <= 2 && b == 2 && at(s, i + a + 3) == kMinute[0] && value_of(s.substr(i + a + 1, 2)) <= 59) {
      Value second = value_of(s.substr(i + a + 1, 2));
      return Reading{a + 4, sino(s.substr(i, a)) + U" " + kMinute +
                                (second > 0 ? U" " + sino_value(second) + U" " + kSecond : U"")};
    }
    if (a > 0 && a <= 2 && b > 0 && b <= 2 && !is_digit(at(s, i + a + 1 + b)) && at(s, i + a + 1 + b) != U':' &&
        at(s, i + a + 1 + b) != U'.') {
      return Reading{a + 1 + b, sino(s.substr(i, a)) + U" " + kScore + U" " + sino(s.substr(i + a + 1, b))};
    }
    return std::nullopt;
  }
  size_t j = i + clock->length;
  size_t k = at(s, j) == U' ' ? j + 1 : j;
  if (is_one_of(at(s, k), U"~-")) {
    size_t l = at(s, k + 1) == U' ' ? k + 2 : k + 1;
    if (auto end = clock_at(s, l)) {
      return Reading{l + end->length - i, clock->words + kRangeFrom + U" " + end->words};
    }
  }
  return Reading{clock->length, clock->words};
}

// Phone numbers, account numbers, and numbers with a leading zero, digit by digit with 공 (K9)
std::optional<Reading> read_code(std::u32string_view s, size_t i) {
  auto groups_at = [&](size_t j, std::u32string& words) {
    size_t count = 0;
    size_t digits = 0;
    for (size_t n = digits_at(s, j); n > 0; n = at(s, j) == U'-' ? digits_at(s, j + 1) : 0) {
      if (count > 0) {
        j++;
      }
      words = join(words, each_digit(s.substr(j, n), true));
      j += n;
      digits += n;
      count++;
    }
    return std::tuple{j, count, digits};
  };
  // Groups apart with spaces, the last of four digits: "010 1234 5678"; the end, or 0
  auto spaced_at = [&](size_t j, size_t low, size_t high) -> size_t {
    size_t a = digits_at(s, j);
    size_t b = digits_at(s, j + a + 1);
    size_t c = digits_at(s, j + a + b + 2);
    bool groups = a >= low && a <= high && at(s, j + a) == U' ' && b >= 3 && b <= 4 && at(s, j + a + 1 + b) == U' ' &&
                  c == 4 && !is_word(at(s, j + a + b + c + 2)) && at(s, j + a + b + c + 2) != U'.';
    return groups ? j + a + b + c + 2 : 0;
  };
  auto spaced_words = [&](size_t j, size_t end) {
    std::u32string words;
    for (char32_t c : s.substr(j, end - j)) {
      words += c == U' ' ? std::u32string(U" ") : each_digit(std::u32string(1, c), true);
    }
    return words;
  };
  // "+82-10-1234-5678", "+82 10 1234 5678"
  if (size_t c = digits_at(s, i + 1),
      end = at(s, i) == U'+' && at(s, i + 1 + c) == U' ' ? spaced_at(i + 2 + c, 1, 2) : 0;
      end > 0 && c >= 1 && c <= 3 && !is_digit(before(s, i))) {
    return Reading{end - i, kPlus + U" " + spaced_words(i + 1, end)};
  }
  if (at(s, i) == U'+' && !is_digit(before(s, i)) && digits_at(s, i + 1) >= 1 && digits_at(s, i + 1) <= 3 &&
      is_one_of(at(s, i + 1 + digits_at(s, i + 1)), U"- ")) {
    size_t c = digits_at(s, i + 1);
    std::u32string words;
    auto [end, count, digits] = groups_at(i + 2 + c, words);
    if (count >= 2 && digits >= 7) {
      return Reading{end - i, kPlus + U" " + each_digit(s.substr(i + 1, c), true) + U" " + words};
    }
  }
  // "(02)123-4567"
  if (at(s, i) == U'(' && at(s, i + 1) == U'0') {
    size_t a = digits_at(s, i + 1);
    if (a >= 2 && a <= 3 && at(s, i + 1 + a) == U')') {
      std::u32string words;
      auto [end, count, digits] = groups_at(i + 2 + a, words);
      if (count == 2 && digits >= 7 && digits <= 8) {
        return Reading{end - i, each_digit(s.substr(i + 1, a), true) + U" " + words};
      }
    }
  }
  // After v, only a version: "v1.2.3" -> "v일 점 이 점 삼"
  bool after_v = is_one_of(before(s, i), U"vV") && !is_letter(before(s, i, 2));
  if (!is_digit(at(s, i)) || !(free_before(s, i) || after_v) || is_one_of(before(s, i), U"-/:")) {
    return std::nullopt;
  }
  if (size_t end = at(s, i) == U'0' && !after_v ? spaced_at(i, 2, 3) : 0; end > 0) {
    return Reading{end - i, spaced_words(i, end)};
  }
  std::u32string words;
  auto [end, count, digits] = groups_at(i, words);
  size_t first = digits_at(s, i);
  // A version, three or more groups with dots, a number each: "1.19.1" -> "일 점 십구 점 일"
  if (size_t j = i + first; at(s, j) == U'.' && digits_at(s, j + 1) > 0) {
    std::u32string version = sino(s.substr(i, first));
    size_t groups = 1;
    while (at(s, j) == U'.' && digits_at(s, j + 1) > 0) {
      version += U" " + kPoint + U" " + sino(s.substr(j + 1, digits_at(s, j + 1)));
      j += 1 + digits_at(s, j + 1);
      groups++;
    }
    if (groups >= 3 && !is_letter(at(s, j))) {
      return Reading{j - i, version};
    }
  }
  if (after_v) {
    return std::nullopt;
  }
  bool phone = at(s, i) == U'0' && first >= 2 && first <= 4 && count == 3 && digits >= 9 && digits <= 11;
  bool service = count == 2 && first == 4 && digits == 8 && at(s, i) == U'1' && is_one_of(at(s, i + 1), U"568");
  bool account = (count >= 3 && digits >= 10) || (count == 2 && digits >= 9);
  bool decimal = at(s, end) == U'.' && is_digit(at(s, end + 1));
  // A particle may follow: "2026-118-4409로"
  if ((phone || service || account) && !decimal && !is_letter(at(s, end)) &&
      (!is_hangul(at(s, end)) || word_at(s, end, kParticles) > 0)) {
    return Reading{end - i, words};
  }
  // A long run of digits, without commas, is a code: "104721486", "HS코드 6307909000"
  // But a round number as a number: "100000000" -> "일억"
  if (count == 1 && first >= 7 && !is_one_of(at(s, end), U".,") && counter_at(s, end).length == 0 &&
      !is_letter(at(s, end)) && !is_one_of(before(s, i), U"$€£¥₩") &&
      s.substr(i + 1, first - 1).find_first_not_of(U'0') != std::u32string_view::npos) {
    return Reading{first, each_digit(s.substr(i, first), true)};
  }
  // Service numbers: "112에", "119"
  if (first == 3 && count == 1 && !is_one_of(at(s, end), U".,") && !is_letter(at(s, end)) &&
      counter_at(s, end).length == 0 &&
      std::ranges::find(kServiceNumbers, static_cast<int>(value_of(s.substr(i, 3)))) != kServiceNumbers.end()) {
    return Reading{3, each_digit(s.substr(i, 3), false)};
  }
  // A leading zero, not before a counter: "06236", "007"; but "07월"
  if (first >= 2 && at(s, i) == U'0' && count == 1 && !is_one_of(at(s, i + first), U".,") &&
      !(before(s, i) == U' ' && is_digit(before(s, i, 2))) && // Not a group of "1 000 000"
      counter_at(s, i + first).length == 0 && !is_letter(at(s, i + first))) {
    return Reading{first, each_digit(s.substr(i, first), true)};
  }
  return std::nullopt;
}

// Billions and millions after an amount: "$59.7B" -> 597억, "$3.5 billion" -> 35억
std::optional<std::pair<size_t, std::u32string>> scaled_amount(std::u32string_view s, size_t j,
                                                               std::u32string_view number) {
  size_t zeros = 0;
  size_t length = 0;
  for (auto [word, power] :
       {std::pair{U" trillion", 12}, {U" billion", 9}, {U" million", 6}, {U"T", 12}, {U"B", 9}, {U"M", 6}}) {
    std::u32string_view w = word;
    if (starts_with(s, j, w) && !is_letter(at(s, j + w.size()))) {
      zeros = static_cast<size_t>(power);
      length = w.size();
      break;
    }
  }
  if (zeros == 0) {
    return std::nullopt;
  }
  size_t point = number.find(U'.');
  size_t decimals = point == std::u32string_view::npos ? 0 : number.size() - point - 1;
  std::u32string digits = digits_of(number);
  // Past the groups of 경, the scale stays as written: "$1000000000T"
  if (decimals > zeros || number.size() > 20 || digits.size() + zeros - decimals > 4 * kGroupUnits.size()) {
    return std::nullopt;
  }
  return std::pair{length, sino_value(digits + std::u32string(digits.empty() ? 0 : zeros - decimals, U'0'))};
}

// "$100" -> "백 달러", "€5-10" -> "오에서 십 유로", "₩5000" -> "오천 원" (K8.4), "-$50" -> "마이너스 오십 달러"
std::optional<Reading> read_money(std::u32string_view s, size_t i) {
  size_t p = at(s, i) == U'-' ? i + 1 : i;
  for (const auto& [symbol, name] : kCurrencies) {
    if (!starts_with(s, p, symbol) || is_letter(before(s, i)) || is_digit(before(s, i))) {
      continue;
    }
    size_t j = p + symbol.size() + (at(s, p + symbol.size()) == U' ' ? 1 : 0);
    auto q = quantity_at(s, j);
    if (!q) {
      return std::nullopt;
    }
    std::u32string words = q->words;
    size_t end = j + q->length;
    if (auto scaled = scaled_amount(s, end, s.substr(j, q->length))) {
      words = scaled->second;
      end += scaled->first;
    } else if (is_one_of(at(s, end), U"-~")) {
      // The symbol may come again: "$10-$20"
      size_t h = end + 1 + (starts_with(s, end + 1, symbol) ? symbol.size() : 0);
      if (auto high = quantity_at(s, h)) {
        words += kRangeFrom + U" " + high->words;
        end = h + high->length;
      }
    }
    size_t space = at(s, end) == U' ' ? 1 : 0;
    if (starts_with(s, end + space, name)) {
      end += space + name.size();
    }
    return Reading{end - i, (p > i ? kNegative + U" " : U"") + words + U" " + name};
  }
  return std::nullopt;
}

// A duration in h, m, and s, in this order: "2h 30m" -> "두 시간 삼십 분", "1h 5m 10s"; m alone is a metre
std::optional<Reading> duration_at(std::u32string_view s, size_t i) {
  std::u32string words;
  size_t end = i;
  size_t next = 0; // The first of h, m, s allowed
  size_t first = 3;
  size_t parts = 0;
  for (size_t j = i;; j = end + 1) {
    size_t n = digits_at(s, j);
    size_t u = n > 0 && n <= 3 ? std::u32string_view(U"hms").find(at(s, j + n)) : std::u32string_view::npos;
    if (u == std::u32string_view::npos || u < next || is_word(at(s, j + n + 1))) {
      break;
    }
    Value v = value_of(s.substr(j, n));
    words = join(words, u == 0 ? (v >= 1 && v <= 99 ? native(v, true) : sino_value(v)) + U" " + kHours :
                                 sino_value(v) + U" " + (u == 1 ? kMinute : kSecond));
    first = std::min(first, u);
    next = u + 1;
    parts++;
    end = j + n + 1;
    if (at(s, end) != U' ') {
      break;
    }
  }
  if (parts < 2 || (first > 0 && next < 3)) {
    return std::nullopt;
  }
  return Reading{end - i, words};
}

// "25kg" -> "이십오 킬로그램", "3~5%" -> "삼에서 오 퍼센트", "100km/h" -> "시속 백 킬로미터", "-5℃" -> "영하 오 도"
std::optional<Reading> read_measure(std::u32string_view s, size_t i) {
  // A unit with 당 and no number: "ℓ당", "㎡당", "kWh당" -> "리터당", "제곱미터당", "킬로와트시당"
  if (const Unit* unit = is_digit(before(s, i)) || is_letter(before(s, i)) ? nullptr : unit_at(s, i);
      unit && unit->per.empty() && at(s, i + unit->symbol.size()) == kPer[0]) {
    return Reading{unit->symbol.size(), unit->word};
  }
  bool negative = at(s, i) == U'-' && free_before(s, i) && is_digit(at(s, i + 1));
  bool positive = at(s, i) == U'+' && free_before(s, i) && is_digit(at(s, i + 1));
  size_t start = negative || positive ? i + 1 : i;
  if (!is_digit(at(s, start)) || (start == i && !free_before(s, i)) || is_one_of(before(s, i), U"-+")) {
    return std::nullopt;
  }
  // The denominator of "1/2kg", read below with its numerator
  if (start == i && before(s, i) == U'/' && is_digit(before(s, i, 2))) {
    return std::nullopt;
  }
  if (auto duration = start == i ? duration_at(s, i) : std::nullopt) {
    return duration;
  }
  // A fraction before a unit: "1/2kg" -> "이분의 일 킬로그램"
  if (size_t x = digits_at(s, start), y = digits_at(s, start + x + 1);
      x <= 3 && at(s, start + x) == U'/' && y > 0 && y <= 3 && value_of(s.substr(start + x + 1, y)) > 0) {
    if (const Unit* unit = unit_at(s, start + x + 1 + y); unit && unit->per.empty() && unit->symbol != U"K") {
      return Reading{start + x + 1 + y + unit->symbol.size() - i, sino(s.substr(start + x + 1, y)) + kFraction + U" " +
                                                                      sino(s.substr(start, x)) + U" " + unit->word};
    }
  }
  auto a = quantity_at(s, start);
  size_t j = start + a->length;
  std::optional<Quantity> b;
  if (is_one_of(at(s, j), U"~-") && is_digit(at(s, j + 1))) {
    b = quantity_at(s, j + 1);
  }
  auto unit_after = [&](size_t k) -> std::pair<const Unit*, size_t> {
    // Kelvin only apart from its number: "273 K", but "4K"
    if (const Unit* unit = unit_at(s, k); unit && unit->symbol != U"K") {
      return {unit, k + unit->symbol.size()};
    }
    // After a space, a unit of one letter only before the end or a mark: "(76 m)"
    if (const Unit* unit = at(s, k) == U' ' ? unit_at(s, k + 1) : nullptr;
        unit && (!(unit->symbol.size() == 1 && is_letter(unit->symbol[0])) || k + 2 == s.size() ||
                 is_one_of(at(s, k + 2), U").,;!?") || is_hangul(at(s, k + 2)))) {
      return {unit, k + 1 + unit->symbol.size()};
    }
    return {nullptr, k};
  };
  std::u32string words;
  const Unit* unit = nullptr;
  size_t end = j;
  if (b) {
    std::tie(unit, end) = unit_after(j + 1 + b->length);
    if (unit) {
      words = a->words + kRangeFrom + U" " + b->words;
    }
  }
  if (!unit) {
    std::tie(unit, end) = unit_after(j);
    words = a->words;
    // "10%~20%", "50% - 70%", "-5%~-2%"; a spaced hyphen after a negative number is a dash
    size_t k = starts_with(s, end, U" ~ ") || (starts_with(s, end, U" - ") && !negative) ? end + 3 :
               is_one_of(at(s, end), U"~-")                                              ? end + 1 :
                                                                                           0;
    bool minus = k > 0 && at(s, k) == U'-' && at(s, k - 1) != U'-';
    if (unit && k > 0 && is_digit(at(s, k + minus))) {
      auto c = quantity_at(s, k + minus);
      auto [next, next_end] = unit_after(k + minus + c->length);
      if (next == unit) {
        std::u32string below = minus ? (is_temperature(*unit) ? kBelowZero : kNegative) + U" " : U"";
        words += U" " + unit->word + kRangeFrom + U" " + below + c->words;
        end = next_end;
      }
    }
  }
  if (!unit) {
    return std::nullopt;
  }
  std::u32string sign = negative ? (is_temperature(*unit) ? kBelowZero : kNegative) + U" " :
                        positive ? kPlus + U" " :
                                   U"";
  std::u32string per = unit->per.empty() || s.substr(0, i).ends_with(unit->per + U" ") ? U"" : unit->per + U" ";
  // A rate, read with 당 before the number: "100 MB/s" -> "초당 백 메가바이트", "10 €/m²" -> "제곱미터당 십 유로"
  if (const Unit* by = at(s, end) == U'/' ? unit_at(s, end + 1) : nullptr; unit->per.empty() && at(s, end) == U'/') {
    char32_t letter = at(s, end + 1);
    std::u32string word = by && by->per.empty()                                ? by->word :
                          is_one_of(letter, U"sh") && !is_word(at(s, end + 2)) ? (letter == U's' ? kSecond : kHours) :
                                                                                 U"";
    if (!word.empty()) {
      per = word + kPer + U" ";
      end += 1 + (by ? by->symbol.size() : 1);
    }
  }
  // A video resolution: "1080p" -> "천팔십 피"
  std::u32string word = unit->word;
  if (unit->symbol == U"p" && !b && a->whole && a->value <= 4320 &&
      std::ranges::find(kResolutions, int(a->value)) != kResolutions.end()) {
    word = kProgressive;
  }
  return Reading{end - i, per + sign + words + U" " + word};
}

// "1/2" -> "이분의 일" (K7.3); "3/4분기" -> "삼사 분기"; "4⅔이닝", normalized to "4 2/3", -> "사와 삼분의 이"
std::optional<Reading> read_fraction(std::u32string_view s, size_t i) {
  if (size_t w = digits_at(s, i); w > 0 && w <= 3 && free_before(s, i) && at(s, i + w) == U' ') {
    size_t k = i + w + 1;
    char32_t x = at(s, k);
    char32_t y = at(s, k + 2);
    if (is_digit(x) && at(s, k + 1) == U'/' && is_one_of(y, U"234") && x < y && x > U'0' && !is_digit(at(s, k + 3)) &&
        !is_one_of(at(s, k + 3), U"/.")) {
      std::u32string whole = sino(s.substr(i, w));
      return Reading{k + 3 - i, whole + with_particle(whole) + U" " + sino(s.substr(k + 2, 1)) + kFraction + U" " +
                                    sino(s.substr(k, 1))};
    }
  }
  size_t a = digits_at(s, i);
  if (a == 0 || a > 3 || !free_before(s, i) || before(s, i) == U'/' || at(s, i + a) != U'/') {
    return std::nullopt;
  }
  size_t b = digits_at(s, i + a + 1);
  size_t end = i + a + 1 + b;
  // Not over zero: "1/0" isn't a fraction
  if (b == 0 || b > 3 || is_one_of(at(s, end), U"/.") || is_letter(at(s, end)) || is_digit(at(s, end)) ||
      s.substr(i + a + 1, b).find_first_not_of(U'0') == std::u32string_view::npos) {
    return std::nullopt;
  }
  if (starts_with(s, end, kQuarter)) {
    return Reading{end - i, sino(s.substr(i, a)) + sino(s.substr(i + a + 1, b)) + U" "};
  }
  return Reading{end - i, sino(s.substr(i + a + 1, b)) + kFraction + U" " + sino(s.substr(i, a))};
}

// Ranges and scores (K8.1, K8.2, K3.5): "3~5일" -> "삼에서 오 일", "2~3개" -> "두세 개", "10~20명" -> "열에서 스무 명",
// "9~10월" -> "구월에서 시월", "3-1로" -> "삼 대 일로", "3대1" -> "삼 대 일"
std::optional<Reading> read_range(std::u32string_view s, size_t i) {
  // A range from below zero: "-5~4도" -> "영하 오에서 사 도"
  bool negative = at(s, i) == U'-' && is_digit(at(s, i + 1)) && free_before(s, i) && !is_hangul(before(s, i));
  size_t start = negative ? i + 1 : i;
  if (!is_digit(at(s, start)) || !free_before(s, i) || before(s, i) == U'-') {
    return std::nullopt;
  }
  auto a = quantity_at(s, start);
  size_t j = start + a->length;
  if (!negative && starts_with(s, j, kScore) && digits_at(s, j + 1) > 0 && digits_at(s, i) <= 3 && a->whole) {
    size_t b = digits_at(s, j + 1);
    if (b <= 3 && !is_digit(at(s, j + 1 + b))) {
      return Reading{j + 1 + b - i, a->words + U" " + kScore + U" " + sino(s.substr(j + 1, b))};
    }
  }
  size_t k = j + (at(s, j) == U' ' && at(s, j + 1) == U'~' ? 1 : 0);
  char32_t sign = at(s, k);
  if (!is_one_of(sign, U"~-")) {
    return std::nullopt;
  }
  size_t l = k + 1 + (sign == U'~' && at(s, k + 1) == U' ' ? 1 : 0);
  // Below zero on both sides: "-10~-5도" -> "영하 십에서 영하 오 도"
  bool minus = negative && sign == U'~' && at(s, l) == U'-';
  l += minus ? 1 : 0;
  if (!is_digit(at(s, l))) {
    return std::nullopt;
  }
  auto b = quantity_at(s, l);
  size_t end = l + b->length;
  if (is_one_of(at(s, end), U"-~") && is_digit(at(s, end + 1))) {
    return std::nullopt;
  }
  size_t space = at(s, end) == U' ' ? 1 : 0;
  Counter counter = counter_at(s, end + space);
  if (counter.length == 0) {
    space = 0;
  }
  std::u32string_view c = s.substr(end + space, counter.length);
  size_t stop = end + space + counter.length;
  if (negative) {
    if (sign != U'~' || counter.length == 0) {
      return std::nullopt;
    }
    std::u32string below = (c == kDegrees ? kBelowZero : kNegative) + U" ";
    return Reading{stop - i,
                   below + a->words + kRangeFrom + U" " + (minus ? below : U"") + b->words + U" " + std::u32string(c)};
  }
  // After a number word, a code digit by digit: "번호 2026-77" -> "번호 이공이육 칠칠"
  if (size_t da = digits_at(s, start), db = digits_at(s, l);
      sign == U'-' && counter.length == 0 && da >= 3 && a->length == da && b->length == db && !is_digit(at(s, end)) &&
      std::ranges::find(kCodeCues, word_before(s, i)) != kCodeCues.end()) {
    return Reading{end - i, each_digit(s.substr(start, da), true) + U" " + each_digit(s.substr(l, db), true)};
  }
  // Seasons and periods: "2015-16시즌", "1950-1953"
  if (sign == U'-' && counter.length == 0 && a->whole && b->whole && a->length == 4 && a->value >= 1000 &&
      !is_digit(at(s, end)) && at(s, end) != U'.' &&
      ((b->length == 2 && b->value > a->value % 100) ||
       (b->length == 4 && b->value > a->value && b->value - a->value < 100))) {
    return Reading{end - i, a->words + kRangeFrom + U" " + b->words};
  }
  // From three digits: a local phone number, "6012-6373"; a lot and its sub-number, "173-7" -> "백칠십삼의 칠"; a range
  // to a scaled number, "100-2만"
  if (size_t da = digits_at(s, start), db = digits_at(s, l); sign == U'-' && counter.length == 0 && da >= 3 &&
                                                             a->whole && b->whole && !is_digit(at(s, end)) &&
                                                             at(s, end) != U'.') {
    if (b->length > db) {
      return Reading{end - i, a->words + kRangeFrom + U" " + b->words};
    }
    if (da <= 4 && db == 4) {
      return Reading{end - i, each_digit(s.substr(start, da), true) + U" " + each_digit(s.substr(l, db), true)};
    }
    return Reading{end - i, a->words + kOf + U" " + b->words};
  }
  if (sign == U'-' && counter.length == 0) {
    bool score = a->whole && b->whole && digits_at(s, i) <= 2 && digits_at(s, l) <= 2 && a->length <= 2 &&
                 b->length <= 2 && !is_digit(at(s, end)) && at(s, end) != U'.';
    if (!score) {
      return std::nullopt;
    }
    return Reading{end - i, a->words + U" " + kScore + U" " + b->words};
  }
  bool small = a->whole && b->whole && a->value >= 1 && a->value <= 99 && b->value >= 1 && b->value <= 99;
  if (c == kMonth && a->whole && b->whole && a->value >= 1 && a->value <= 12 && b->value >= 1 && b->value <= 12) {
    return Reading{stop - i,
                   kMonths[static_cast<size_t>(a->value)] + kRangeFrom + U" " + kMonths[static_cast<size_t>(b->value)]};
  }
  if (c == kHour && small && a->value <= 12 && b->value <= 12) {
    if (b->value == a->value + 1 && a->value < kNativePairs.size()) {
      return Reading{stop - i, kNativePairs[static_cast<size_t>(a->value)] + U" " + kHour}; // "3~4시" -> "서너 시"
    }
    return Reading{stop - i, native(a->value, true) + kRangeFrom + U" " + hour_words(b->value)}; // K8.1
  }
  bool use_native = counter.native && small && c != kHour && !(c == kMachines && b->value % 10 == 0) && c != kOrdinal &&
                    c != kOrdinalShort;
  if (use_native) {
    if (b->value == a->value + 1 && a->value < kNativePairs.size()) {
      return Reading{stop - i, kNativePairs[static_cast<size_t>(a->value)] + U" " + std::u32string(c)};
    }
    return Reading{stop - i,
                   native(a->value, true) + kRangeFrom + U" " + native(b->value, true) + U" " + std::u32string(c)};
  }
  std::u32string tail = counter.length > 0 ? U" " + std::u32string(c) : U"";
  return Reading{stop - i, a->words + kRangeFrom + U" " + b->words + tail};
}

// Any other number, with the counter after it (K2-K4): "3명" -> "세 명", "2024년" -> "이천이십사 년", "제3차" ->
// "제삼 차", "G20" -> "G이십", "-5" -> "마이너스 오", ".5" -> "영 점 오"
std::optional<Reading> read_number(std::u32string_view s, size_t i) {
  // "-.5" -> "마이너스 영 점 오"
  size_t dot = at(s, i) == U'-' && at(s, i + 1) == U'.' && !is_word(before(s, i)) ? i + 1 : i;
  if (at(s, dot) == U'.' && is_digit(at(s, dot + 1)) && free_before(s, i) && !is_hangul(before(s, i))) {
    size_t n = digits_at(s, dot + 1);
    return Reading{dot + 1 + n - i,
                   (dot > i ? kNegative + U" " : U"") + sino(U"0" + std::u32string(s.substr(dot, 1 + n)))};
  }
  bool sign_before = is_one_of(at(s, i), U"-+") && is_digit(at(s, i + 1)) && !is_digit(before(s, i)) &&
                     !is_letter(before(s, i)) && !is_hangul(before(s, i));
  bool negative = sign_before && at(s, i) == U'-';
  size_t start = sign_before ? i + 1 : i;
  if (!is_digit(at(s, start)) || is_digit(before(s, start)) ||
      (before(s, start) == U'.' && is_digit(before(s, start, 2))) || in_thousands(s, start)) {
    return std::nullopt;
  }
  auto q = quantity_at(s, start);
  size_t j = start + q->length;
  // Codes: after a Latin letter ("G20", "F-35") or before one ("5G"), the number alone
  bool code = is_letter(before(s, start)) || (before(s, start) == U'-' && is_letter(before(s, start, 2))) ||
              is_letter(at(s, j));
  std::u32string sign = sign_before ? (negative ? kNegative : kPlus) + U" " : U"";
  if (code) {
    return Reading{j - i, sign + q->words};
  }
  bool prefixed = before(s, start) == kPrefix[0] && !is_hangul(before(s, start, 2));
  if (starts_with(s, j, kFraction)) {
    return Reading{j - i, sign + q->words};
  }
  // A birth year in two digits, digit by digit: "88년생" -> "팔팔 년생", "01년생" -> "공일 년생"
  if (q->length == 2 && q->whole && starts_with(s, j, kBirthYear)) {
    return Reading{j - i, sign + each_digit(s.substr(start, 2), true) + U" "};
  }
  bool about = starts_with(s, j, kAbout);
  size_t k = j + (about ? kAbout.size() : 0);
  size_t space = at(s, k) == U' ' ? 1 : 0;
  Counter counter = counter_at(s, k + space);
  if (counter.length == 0) {
    return Reading{j - i, sign + q->words};
  }
  std::u32string_view c = s.substr(k + space, counter.length);
  size_t end = k + space + counter.length;
  if (negative && c == kDegrees) {
    sign = kBelowZero + U" ";
  }
  if (about) {
    return Reading{end - i, sign + q->words + kAbout + U" " + std::u32string(c)}; // "30여 명" -> "삼십여 명"
  }
  // A range after the counter: "11월~12월" -> "십일월에서 십이월", "9시-18시" -> "아홉 시에서 십팔 시"
  if ((at(s, end) == U'~' || (at(s, end) == U'-' && starts_with(s, end + 1 + digits_at(s, end + 1), c))) &&
      is_digit(at(s, end + 1))) {
    return Reading{end + 1 - i, sign + counted(*q, c, counter.native, s, start, end, prefixed) + kRangeFrom + U" "};
  }
  // A number right after the counter starts a word of its own: "1월1일", "8시5분"
  std::u32string gap = is_digit(at(s, end)) ? U" " : U"";
  return Reading{end - i, sign + counted(*q, c, counter.native, s, start, end, prefixed) + gap};
}

// A ~ left between words, glued or spaced on both sides (K8.1): "서울~부산" -> "서울에서 부산", "1층 ~ 지상" -> "일
// 층에서 지상"
std::optional<Reading> read_tilde(std::u32string_view s, size_t i) {
  size_t a = at(s, i) == U' ' ? 1 : 0;
  if (at(s, i + a) != U'~') {
    return std::nullopt;
  }
  size_t b = at(s, i + a + 1) == U' ' ? 1 : 0;
  char32_t left = before(s, i);
  char32_t right = at(s, i + a + 1 + b);
  if (a != b || !(is_word(left) || is_one_of(left, U")%")) || !(is_word(right) || is_one_of(right, U"(+-"))) {
    return std::nullopt;
  }
  return Reading{a + 1 + b, kRangeFrom + U" "};
}

/**
 * Spells out numbers in Korean as a news anchor reads them: Sino-Korean numbers by groups of four digits (2024 ->
 * 이천이십사, 1234567 -> 백이십삼만 사천오백육십칠), native numbers before native counters (3명 -> 세 명), dates,
 * times, money, units, ranges and scores, and phone numbers digit by digit. In order, it reads signs, dates, times,
 * codes, money, units, fractions, ranges, and plain numbers.
 */
class Korean final : public Language {
public:
  Korean() : Language({.characters = &kCharacters, .terms = &kTerms, .symbols = &kSymbols}) {}

  void read_numbers(Document& document) const override {
    // Each pass rewrites a draft in turn: later passes see the words of earlier ones
    Document draft(document.text());
    for (auto read : {read_equation, read_sign, read_date, read_time, read_code, read_money, read_measure,
                      read_fraction, read_range, read_number, read_tilde}) {
      substitute(draft, read);
    }
    for (auto& [span, words] : draft.changes()) {
      document.replace(span, std::move(words));
    }
  }
};
} // namespace

const Language& language() {
  static const Korean language;
  return language;
}

} // namespace verbalis::languages::ko
