#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace verbalis::languages::ar {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

std::u32string cardinal(uint64_t n, bool feminine = false);
std::u32string construct(std::u32string words);

// A noun after a number, in the form the number takes: ثلاثة آلاف, أحد عشر ألفا, مئتا ألف; 1 and 2 are said by the
// noun alone (ألف, ألفان)
std::u32string counted(uint64_t n, const Noun& noun) {
  if (n == 1 || n == 2) {
    return n == 1 ? noun.one : noun.two;
  }
  uint64_t r = n % 100;
  std::u32string words = cardinal(n, noun.feminine);
  if (r >= 3 && r <= 10) {
    return words + U" " + noun.few;
  }
  if (r >= 11) {
    return words + U" " + noun.many;
  }
  if (r == 0) { // The construct state: مئتا ألف, خمسمائة وثمانون ألف دولار, ألفا جنيه
    words = construct(words);
  }
  return words + U" " + noun.one;
}

// A noun after an amount, which says the one: دولار واحد, دقيقة واحدة
std::u32string measured(uint64_t n, const Noun& noun) {
  return n == 1 ? noun.one + (noun.feminine ? U" واحدة" : U" واحد") : counted(n, noun);
}

// Below 100: units before tens, joined by و (خمسة وعشرون)
std::u32string tens(uint64_t n, bool feminine) {
  const auto& ones = feminine ? kFeminineOnes : kOnes;
  if (n <= 10) {
    return std::u32string(ones[n]);
  }
  if (n < 20) {
    if (n <= 12) {
      return feminine ? (n == 11 ? U"إحدى عشرة" : U"اثنتا عشرة") : (n == 11 ? U"أحد عشر" : U"اثنا عشر");
    }
    return std::u32string(ones[n - 10]) + (feminine ? U" عشرة" : U" عشر");
  }
  std::u32string ten(kTens[n / 10]);
  if (n % 10 == 0) {
    return ten;
  }
  std::u32string one = n % 10 == 1 && feminine ? U"إحدى" : std::u32string(ones[n % 10]);
  return one + U" و" + ten;
}

// The words of a number, in the pause form of the nominative: ألفان وأربعة وعشرون. Its scales count masculine nouns
// (ثلاثة آلاف); feminine makes the part below 1000 count a feminine one (ثلاث دقائق).
std::u32string cardinal(uint64_t n, bool feminine) {
  if (n == 0) {
    return std::u32string(kOnes[0]);
  }
  std::vector<std::u32string> parts;
  for (const auto& [scale, noun] : kCardinalScales) {
    uint64_t count = scale == kCardinalScales[0].first ? n / scale : n / scale % 1000;
    if (count > 0) {
      parts.push_back(counted(count, noun));
    }
  }
  uint64_t rest = n % 1000;
  if (rest >= 100) {
    parts.emplace_back(kHundreds[rest / 100]);
  }
  if (rest % 100 > 0) {
    parts.push_back(tens(rest % 100, feminine));
  }
  return join(parts, U" و");
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// The genitive of a reading: اثنان -> اثنين, عشرون -> عشرين, ألفان -> ألفين; the other words have none in the pause form
std::u32string genitive(std::u32string_view words) {
  std::vector<std::u32string> out;
  for (auto word : strings::split(words, U' ')) {
    bool conjunction = word.starts_with(U'و') && word.size() > 1;
    std::u32string stem(conjunction ? word.substr(1) : word);
    bool scale = false; // ألفا جنيه, in the construct state, unlike the ألفا of أحد عشر ألفا which follows its count
    for (const auto& [value, noun] : kCardinalScales) {
      scale |= stem + U"ن" == noun.two && (out.empty() || conjunction);
    }
    if (auto it = kGenitives.find(stem); it != kGenitives.end()) {
      stem = it->second;
    } else if (scale) {
      stem.back() = U'ي';
    } else if (stem.ends_with(U"ان") && stem.size() > 3) { // A dual: اثنان, مئتان, ألفان, دولاران
      stem.replace(stem.size() - 2, 2, U"ين");
    }
    out.push_back((conjunction ? U"و" : U"") + stem);
  }
  return join(out);
}

// An ordinal from 1 to 99: الأول, الحادية عشرة, الخامس والعشرون (in the genitive: والعشرين)
std::u32string ordinal(uint64_t n, bool feminine, bool genitive_case) {
  const auto& ones = feminine ? kFeminineOrdinals : kOrdinals;
  if (n <= 10) {
    return std::u32string(ones[n]);
  }
  std::u32string unit = n % 10 == 1 ? (feminine ? U"الحادية" : U"الحادي") : std::u32string(ones[n % 10]);
  if (n < 20) {
    return unit + (feminine ? U" عشرة" : U" عشر");
  }
  std::u32string ten = U"ال" + (genitive_case ? genitive(kTens[n / 10]) : std::u32string(kTens[n / 10]));
  return n % 10 ? unit + U" و" + ten : ten;
}

// A clock time: الرابعة عشرة والنصف, التاسعة وخمس دقائق
std::u32string clock(uint64_t hours, uint64_t minutes) {
  std::u32string words(kHours[hours]);
  if (minutes == 15 || minutes == 30) {
    return words + (minutes == 15 ? U" والربع" : U" والنصف");
  }
  return minutes > 0 ? words + U" و" + measured(minutes, kMinute) : words;
}

// Whether a word governs the genitive, also after و: في, وفي
bool is_governor(std::u32string_view word) {
  return kGovernors.contains(std::u32string(word)) ||
         (word.size() > 2 && word.starts_with(U'و') && kGovernors.contains(std::u32string(word.substr(1))));
}

// The construct state of a reading which ends in a scale, before the noun the scale counts: ثلاثة عشر ألفا -> ثلاثة عشر
// ألف شخص, ألفان -> ألفا شخص, مئتان -> مئتا شخص
std::u32string construct(std::u32string words) {
  std::u32string_view last = words;
  last = last.substr(last.rfind(U' ') + 1);
  if (last.starts_with(U'و')) {
    last.remove_prefix(1);
  }
  bool dual = last.ends_with(U"ان") || last.ends_with(U"ين");
  std::u32string nominative = dual ? std::u32string(last.substr(0, last.size() - 2)) + U"ان" : U"";
  bool scale = nominative == kHundreds[2];
  for (const auto& [value, noun] : kCardinalScales) {
    scale |= last == noun.many || nominative == noun.two;
  }
  if (scale) {
    words.pop_back();
  }
  return words;
}

// Whether a word after a number is a feminine noun it counts: نقطة, ساعات, درجات; not a word with a preposition
// (بالمائة)
bool counts_feminine(std::u32string_view written) {
  std::u32string word;
  for (char32_t c : written) {
    if (c < U'\u064b' || c > U'\u0652') { // Without its vowel marks: سنواتٍ
      word.push_back(c);
    }
  }
  if (word.ends_with(U'،') || word.ends_with(U'-')) { // The context strips only some punctuation: حالة، دقيقة-
    word.pop_back();
  }
  // و, or a preposition before the article or a noun it governs: بالمائة, بنسبة; but not the ب of بوصة or the ف of
  // فرقاطة
  bool prefixed = word.starts_with(U"ال") || word.starts_with(U'و') ||
                  (!word.empty() && strings::contains(std::u32string_view(U"بلفك"), word[0]) &&
                   (std::u32string_view(word).substr(1).starts_with(U"ال") || is_governor(word)));
  if (auto gender = kNounGenders.find(word); gender != kNounGenders.end()) {
    return gender->second;
  }
  return kFeminineNouns.contains(word) ||
         (!prefixed && word.ends_with(U'ة') && word != U"مائة" && !kEraWords.contains(word)); // عام 1431 هجرية
}

// Whether a count in brackets after names counts the feminine plural before them, back in its clause: ولايات نزوى (7)،
// وبهلا (5): سبع, خمس
bool counts_places(std::u32string_view head) {
  head = head.substr(0, head.find_last_not_of(U" (") + 1);
  head = head.substr(head.find_last_of(U".؛:") + 1);
  for (auto view : last_words(head, 12)) {
    std::u32string word(view);
    if (kFemininePlaces.contains(word) || (word.starts_with(U"وال") && kFemininePlaces.contains(word.substr(1)))) {
      return true;
    }
  }
  return false;
}

// Whether a word names a month, also with its other name after a slash or an Arabic comma after it: مايو/أيار,
// سبتمبر،
bool is_month(std::u32string_view word) {
  return kMonthWords.contains(std::u32string(word.substr(0, word.find_first_of(U"/،؛"))));
}

// Whether a day before its month stays a cardinal, as the corpus and its blind readers have it when the year follows
// سنة or the month's other name follows a spaced slash: 29 يونيو سنة 1944, 20 تشرين الثاني / نوفمبر
bool cardinal_day(const Context& context) {
  auto words = first_words(context.tail(), 3);
  size_t next = words.size() > 1 && (words[1] == U"الأول" || words[1] == U"الثاني") ? 2 : 1;
  return next < words.size() && (words[next] == U"/" || words[next] == U"سنة");
}

// A day before its month, as an ordinal: السابع من أغسطس, الحادي والعشرين من
std::u32string day(uint64_t n) {
  return ordinal(n, false, true) + U" من";
}

// Whether a number is written as a year: 2022, not 2,022 or 2022.5
bool is_year(const Number& number) {
  return number.integer.size() == 4 && !number.grouped && number.fraction.empty() &&
         is_year_value(parse_value(number.integer).value_or(0), 1900, 2100);
}

// Whether a vote's verb stands that many words before, or one more, past its subject: صوت البرلمان 22-15
bool votes(const Context& context, size_t gap) {
  return kVoteWords.contains(context.before(gap)) || kVoteWords.contains(context.before(gap + 1));
}

// Whether a range is a score: 2-1 in a text of sport, after بنتيجة, or a vote; never pages (ص41-42, صفحة)
bool scores(const Number& from, const Number& to, const Match& match) {
  bool small = from.integer.size() <= 2 && to.integer.size() <= 2;
  for (const auto& page : {U"صفحة", U"صفحات"}) {
    if (match.context.before() == page || match.context.before(2) == page) { // The hyphen alone or from 41
      return false;
    }
  }
  return is_score(match, kSportWords) || (small && mentions(match.context, kSportWords)) ||
         kScoreWords.contains(match.context.before(2)) || votes(match.context, 2);
}

// --------------------
// ----- Patterns -----
// --------------------

// و2022, بـ20, الـ15: a number written onto the prefixes before it. Its pattern reads the text after them, so they
// stay as written before its words (بعشرين), and its context starts with them.
class GluedPattern final : public Pattern {
public:
  explicit GluedPattern(std::unique_ptr<Pattern> pattern) : Pattern(pattern->kind()), pattern_(std::move(pattern)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    // Every prefix starts with one of these letters
    if (position >= text.size() || !strings::contains(std::u32string_view(U"وفبلكا"), text[position]) ||
        !is_clear_before(text, position)) {
      return std::nullopt;
    }
    for (auto proclitic : keys_at(text, position, kProclitics)) {
      // The article says its number with it, also after a space: الـ 24, الأربع والعشرين
      size_t start = position + proclitic.size();
      bool article = proclitic.ends_with(U"الـ");
      start += article && start < text.size() && text[start] == U' ';
      // وXIII: a Roman numeral after و
      bool roman = kind() == Kind::ROMAN && proclitic == U"و" && start < text.size() &&
                   strings::contains(std::u32string_view(U"IVX"), text[start]);
      if (!is_digit_after(text, start) && !(start < text.size() && strings::contains(kCurrencySigns, text[start])) &&
          !roman) {
        continue;
      }
      auto found = pattern_->match(text.substr(start), 0);
      if (found) {
        // So its tatweel goes with it: الـ24, الأربع والعشرين; but not that of بـ or لـ (بـ20, لـ 35), which the corpus
        // and its blind readers keep
        size_t begin = article ? position + proclitic.size() - 1 : start;
        found->span = {found->span.begin + begin, found->span.end + start};
        for (auto& number : found->numbers) {
          number.span = {number.span.begin + start, number.span.end + start};
        }
      }
      return found;
    }
    return std::nullopt;
  }

private:
  std::unique_ptr<Pattern> pattern_;
};

// 8ر1, 7ر38: a decimal written fraction first (1.8, 38.7), as some Egyptian and Algerian agencies write it; read by
// rewriting it as digits (see read_date)
class ReversedDecimalPattern final : public Pattern {
public:
  ReversedDecimalPattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t mark = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || mark == position || mark >= text.size() || text[mark] != U'ر' ||
        !is_digit_after(text, mark + 1)) {
      return std::nullopt;
    }
    size_t end = digits_end(text, mark + 1);
    if (!is_clear_after(text, end)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DATE,
                 .span = {position, end},
                 .numbers = {digits_at(text, position), digits_at(text, mark + 1)},
                 .separator = U'ر'};
  }
};

// 2020/12/15, 1437/10/14 هـ: a date with its year first, which reads as one with its day first, with its era; and
// 17/ 10/ 1203, 8 / 4 / 2022: one with its day first and a space at a slash, which DatePattern leaves
class SlashDatePattern final : public Pattern {
public:
  SlashDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    std::vector<Number> fields;
    bool spaced = false;
    size_t at = position, end = position;
    for (int i = 0; i < 3; i++) {
      end = digits_end(text, at);
      if (end == at || end > at + 4) {
        return std::nullopt;
      }
      fields.push_back(digits_at(text, at));
      if (i < 2) {
        size_t slash = skip_space(text, end);
        if (slash + 1 >= text.size() || text[slash] != U'/') {
          return std::nullopt;
        }
        at = skip_space(text, slash + 1);
        spaced = spaced || slash > end || at > slash + 1;
      }
    }
    auto size = [&](size_t i) { return fields[i].integer.size(); };
    bool year_first = !spaced && size(0) == 4 && size(1) <= 2 && size(2) <= 2;
    if (!year_first && !(spaced && size(0) <= 2 && size(1) <= 2 && size(2) == 4)) {
      return std::nullopt;
    }
    const Number &day = fields[year_first ? 2 : 0], &month = fields[1], &year = fields[year_first ? 0 : 2];
    if (value(month) < 1 || value(month) > 12 || value(day) < 1 || value(day) > 31 || !is_clear_after(text, end) ||
        is_digit_after(text, end, U"/")) {
      return std::nullopt;
    }
    Match date{.kind = Kind::DATE, .span = {position, end}, .numbers = {day, month, year}, .separator = U'/'};
    size_t suffix = skip_space(text, end);
    for (auto key : keys_at(text, suffix, kDateFormat.suffixes)) {
      if (is_clear_after(text, suffix + key.size())) {
        date.suffix = key;
        date.span.end = suffix + key.size();
        break;
      }
    }
    return date;
  }
};

// 2017/ 2018, 37 / 63: two numbers a slash with a space joins, read as FractionPattern's are (see read_fraction)
class SpacedFractionPattern final : public Pattern {
public:
  SpacedFractionPattern() : Pattern(Kind::FRACTION) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t end = digits_end(text, position);
    size_t slash = skip_space(text, end);
    if (end == position || !is_clear_before(text, position, U"./") || slash >= text.size() || text[slash] != U'/') {
      return std::nullopt;
    }
    size_t second = skip_space(text, slash + 1), last = digits_end(text, second);
    if ((slash == end && second == slash + 1) || last == second || !is_clear_after(text, last, U"/") ||
        is_digit_after(text, last, U".,")) {
      return std::nullopt;
    }
    return Match{.kind = Kind::FRACTION,
                 .span = {position, last},
                 .numbers = {digits_at(text, position), digits_at(text, second)},
                 .separator = U'/'};
  }
};

// Whether a character is a letter of a script other than Latin: the Arabic letters and the tatweel
bool is_arabic_letter(char32_t c) {
  return unicode::isalpha(c) && !unicode::is_latin(c);
}

// A list mark before an Arabic word: 3. or 3- or ٣ ــ, ثالثًا. At the start of the text, or with a dot after a word
// in a text which starts with one (1. ... 2. ...); not a number a dash joins to its word (3-نقص)
std::optional<std::u32string> list_mark(uint64_t n, const Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  size_t start = head.find_first_not_of(U' ');
  bool first = start == std::u32string_view::npos;
  size_t digits = first ? 0 : digits_end(head, start);
  bool marked = tail.starts_with(U'ـ') || tail.starts_with(U" ـ") || tail.starts_with(U". ") ||
                (first && tail.starts_with(U"- "));
  bool listed = first || (digits > start && digits < head.size() && head[digits] == U'.' && head.ends_with(U' '));
  size_t word = tail.find_first_not_of(U" .-ـ");
  if (n < 1 || n > 10 || !listed || !marked || word == std::u32string_view::npos || !is_arabic_letter(tail[word])) {
    return std::nullopt;
  }
  return std::u32string(kListOrdinals[n]);
}

// الثلاثاء04, 3متر, 1ــ: a number an Arabic word touches, which is a typo or a list mark; read apart from it (see
// read_plain)
class TouchingNumberPattern final : public Pattern {
public:
  TouchingNumberPattern() : Pattern(Kind::NUMBER) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    bool before = position > 0 && is_arabic_letter(text[position - 1]);
    if (!before && !is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    for (auto& number : numbers_at(text, position, kNotation.group_separators, kNotation.decimal_separators)) {
      size_t end = number.span.end;
      bool after = end < text.size() && is_arabic_letter(text[end]);
      if ((before || after) && (after || is_clear_after(text, end))) {
        return Match{.kind = Kind::NUMBER, .span = number.span, .numbers = {number}};
      }
    }
    return std::nullopt;
  }
};

// (2002- ), (2002-): a year from which a range runs on, read with its hyphen: من ألفين واثنين إلى
class OpenRangePattern final : public Pattern {
public:
  OpenRangePattern() : Pattern(Kind::NUMBER) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t end = skip_space(text, digits_end(text, position)); // Also with a space: (1950 – )
    size_t open = text.substr(0, position).find_last_not_of(U' ');
    if (open == std::u32string_view::npos || text[open] != U'(' || digits_end(text, position) != position + 4 ||
        end >= text.size() || (text[end] != U'-' && text[end] != U'–')) {
      return std::nullopt;
    }
    size_t close = skip_space(text, end + 1);
    if (close < text.size() && text[close] != U')') {
      return std::nullopt;
    }
    return Match{.kind = Kind::NUMBER, .span = {position, end + 1}, .numbers = {digits_at(text, position)}};
  }
};

// Whether the number after a minus is a measure, not the number of a name: يمثل -10,4 بالمائة, ميل النجم -90°
bool measured_after(std::u32string_view tail) {
  size_t end = digits_end(tail, 0);
  if (end + 1 < tail.size() && strings::contains(std::u32string_view(U".,ر"), tail[end]) &&
      unicode::isdigit(tail[end + 1])) {
    return true;
  }
  // -5°C, -5 °C, -10 درجات مئوية
  size_t mark = skip_space(tail, end);
  if (mark < tail.size() && (tail[mark] == U'°' || tail[mark] == U'%')) {
    return true;
  }
  auto words = first_words(tail.substr(end), 1);
  return !words.empty() &&
         (words[0] == U"بالمائة" || words[0] == U"بالمئة" || words[0] == U"درجة" || words[0] == U"درجات");
}

// ص-1: a variable minus a number, which SignPattern leaves, as the hyphen touches the letter
class VariableMinusPattern final : public Pattern {
public:
  VariableMinusPattern() : Pattern(Kind::SIGN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position == 0 || text[position] != U'-' || !kVariables.contains(std::u32string(1, text[position - 1])) ||
        !is_clear_before(text, position - 1) || !is_digit_after(text, position + 1)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::SIGN, .span = {position, position + 1}};
  }
};

// 0- 3, 39- 26: a range or a score typed with a space after its hyphen only
class SpacedRangePattern final : public Pattern {
public:
  SpacedRangePattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position == 0 || position + 2 >= text.size() || text[position] != U'-' || text[position + 1] != U' ' ||
        !unicode::isdigit(text[position - 1]) || !unicode::isdigit(text[position + 2])) {
      return std::nullopt;
    }
    size_t start = position;
    while (start > 0 && unicode::isdigit(text[start - 1])) {
      start--;
    }
    if (!is_clear_before(text, start, U".,") || !is_clear_after(text, digits_end(text, position + 2), U".,")) {
      return std::nullopt;
    }
    return Match{.kind = Kind::RANGE,
                 .span = {position, position + 2},
                 .numbers = {digits_at(text, start), digits_at(text, position + 2)},
                 .separator = U'-'};
  }
};

// 1915-1918, 2005-06: a range with its first number, which it reads after من (من ألف وتسعمائة وخمسة عشر إلى), and a
// season with its short second year too; not a score or a range after بين, which the hyphen alone reads
class RangeStartPattern final : public Pattern {
public:
  RangeStartPattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,-/") || !is_digit_after(text, position)) {
      return std::nullopt;
    }
    // 1807ـ1873, 1807 ـ 1873: two years joined by a tatweel
    size_t first_end = digits_end(text, position);
    size_t tatweel = skip_space(text, first_end), second = tatweel;
    while (second < text.size() && text[second] == U'ـ') {
      second++;
    }
    second = skip_space(text, second);
    if (second > tatweel && digits_end(text, second) == second + 4) {
      Number from = digits_at(text, position), to = digits_at(text, second);
      if (is_year_value(value(from), 1000, 2100) && value(to) > value(from) &&
          is_clear_after(text, second + 4, U".,")) {
        return Match{.kind = Kind::RANGE, .span = {position, second}, .numbers = {from, to}, .separator = U'-'};
      }
    }
    // 10- 20 مليون: a range typed with a space after its hyphen only, from its first number too; not a score, a chain
    // (60- 200- 800 متر) or the number of a name (إيه 220- 300)
    if (auto spaced = spaced_.match(text, first_end)) {
      spaced->context = Context(text, spaced->span);
      size_t end = digits_end(text, spaced->span.end);
      size_t next = skip_space(text, end);
      size_t back = text.find_last_not_of(U' ', position == 0 ? 0 : position - 1);
      bool chain = (next + 1 < text.size() && text[next] == U'-' && is_digit_after(text, skip_space(text, next + 1))) ||
                   (back != std::u32string_view::npos && back > 0 && back < position && text[back] == U'-' &&
                    unicode::isdigit(text[back - 1]));
      if (chain || scores(spaced->numbers[0], spaced->numbers[1], *spaced) ||
          kCodeNames.contains(spaced->context.before(2))) {
        return std::nullopt;
      }
      spaced->span.begin = position;
      return within(text, *spaced);
    }
    auto found = range_.match(text, first_end);
    if (!found) {
      return std::nullopt;
    }
    Match hyphen = *found;
    hyphen.text = text.substr(hyphen.span.begin, hyphen.span.end - hyphen.span.begin);
    hyphen.context = Context(text, hyphen.span);
    std::u32string between = hyphen.context.before(2);
    // 8:00-16:30: a range of times, from the hours (the generic range takes its hyphen)
    if (scores(hyphen.numbers[0], hyphen.numbers[1], hyphen) || joins_clock_times(hyphen) ||
        kBetweenWords.contains(between.starts_with(U'و') ? between.substr(1) : between)) {
      return std::nullopt;
    }
    // 2005-06, 1999-00: a season's short year follows the first; 2020-05 is no season (a year and month)
    bool season = is_year(found->numbers[0]) && found->numbers[1].integer.size() == 2;
    uint64_t short_first = value(found->numbers[0]) % 100, short_second = value(found->numbers[1]);
    if (season && short_second != short_first + 1 && !(short_first == 99 && short_second == 0)) {
      return std::nullopt;
    }
    found->span = {position, season ? found->numbers[1].span.end : found->span.end};
    return within(text, *found);
  }

  // في غضون 250-350: both numbers, which read ما بين مئتين وخمسين وثلاثمائة وخمسين
  static Match within(std::u32string_view text, Match match) {
    if (Context(text, match.span).before() == U"غضون") {
      match.span.end = match.numbers[1].span.end;
    }
    return match;
  }

private:
  RangePattern range_;
  SpacedRangePattern spaced_;
};

// ISBN 1-85233-099-6, ردمك 9953-18-084-9: a book number in groups, read digit by digit with شرطة between them
class IsbnPattern final : public Pattern {
public:
  IsbnPattern() : Pattern(Kind::PHONE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    std::u32string_view head = text.substr(0, position);
    head = head.substr(0, head.find_last_not_of(U" :") + 1);
    if (!is_clear_before(text, position) || !(head.ends_with(U"ISBN") || head.ends_with(U"ردمك"))) {
      return std::nullopt;
    }
    std::vector<Number> groups;
    size_t end = position;
    while (is_digit_after(text, end)) {
      groups.push_back(digits_at(text, end));
      end = digits_end(text, end);
      if (end + 1 >= text.size() || text[end] != U'-' || !unicode::isdigit(text[end + 1])) {
        break;
      }
      end++;
    }
    if (groups.size() < 2 || !is_clear_after(text, end)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::PHONE, .span = {position, end}, .numbers = groups, .separator = U'-'};
  }
};

// 500$ مليون, 26.5$ مليون دولار, $5 مليون دولار, 600 $ مليون دولار: an amount with its sign before its scale, which
// reads خمسمائة مليون دولار; the currency written again after the scale goes with it. Also a sign after the scale, before
// an amount it isn't the currency of: 192 مليون $ 2015 دولار
class SignScalePattern final : public Pattern {
public:
  SignScalePattern() : Pattern(Kind::MONEY) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    bool first = position < text.size() && strings::contains(kCurrencySigns, text[position]); // $5 مليون
    for (auto& number : numbers_at(text, position + first, kNotation.group_separators, kNotation.decimal_separators)) {
      size_t scaled = skip_space(text, number.span.end);
      for (auto scale : keys_at(text, scaled, kNotation.scales)) {
        size_t after = skip_space(text, scaled + scale.size());
        if (!first && after < text.size() && strings::contains(kCurrencySigns, text[after]) &&
            is_clear_after(text, after + 1)) {
          return Match{.kind = Kind::MONEY,
                       .span = {position, after + 1},
                       .numbers = {number},
                       .unit = text.substr(after, 1),
                       .scale = scale};
        }
      }
      size_t sign = first ? position : number.span.end;
      if (!first && sign + 1 < text.size() && text[sign] == U' ' && strings::contains(kCurrencySigns, text[sign + 1])) {
        sign++; // 600 $ مليون
      }
      size_t space = first ? number.span.end : sign + 1;
      if (space >= text.size() || !strings::contains(kCurrencySigns, text[sign]) || text[space] != U' ') {
        continue;
      }
      for (auto scale : keys_at(text, space + 1, kNotation.scales)) {
        size_t end = space + 1 + scale.size();
        if (!is_clear_after(text, end)) {
          continue;
        }
        const Noun& noun = kCurrencies.at(std::u32string(1, text[sign]));
        // Not past the end of the text: 500$ مليون
        for (auto word : keys_at(text, std::min(end + 1, text.size()), kNotation.currencies)) {
          if (text[end] == U' ' && is_clear_after(text, end + 1 + word.size()) &&
              kCurrencies.at(std::u32string(word)).one == noun.one) {
            end += 1 + word.size();
            break;
          }
        }
        return Match{.kind = Kind::MONEY,
                     .span = {position, end},
                     .numbers = {number},
                     .unit = text.substr(sign, 1),
                     .scale = scale};
      }
    }
    return std::nullopt;
  }
};

// MHC-II: a Roman numeral after a hyphen, the model number of a capitalized Latin name, read as a cardinal (see
// read_roman); not one inside a longer code (DSM-IV-TR)
class ModelNumeralPattern final : public Pattern {
public:
  ModelNumeralPattern() : Pattern(Kind::ROMAN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position < 3 || text[position - 1] != U'-' || !unicode::is_latin(text[position - 2]) ||
        !unicode::isupper(text[position - 2]) || !unicode::isupper(text[position - 3])) {
      return std::nullopt;
    }
    size_t end = position;
    while (end < text.size() && strings::contains(std::u32string_view(U"IVX"), text[end])) {
      end++;
    }
    auto n = roman_value(text.substr(position, end - position));
    if (end == position || !n || !is_clear_after(text, end, U"-")) {
      return std::nullopt;
    }
    return Match{.kind = Kind::ROMAN,
                 .span = {position, end},
                 .numbers = {{.span = {position, end}, .integer = to_digits(*n)}},
                 .separator = U'-'};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Arabic final : public PatternLanguage {
public:
  Arabic()
      : PatternLanguage({.characters = &kCharacters, .terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    std::vector<std::unique_ptr<Pattern>> patterns;
    patterns.push_back(std::make_unique<ReversedDecimalPattern>());
    patterns.push_back(std::make_unique<DatePattern>(kDateFormat));
    patterns.push_back(std::make_unique<SlashDatePattern>());
    for (const auto& format : kPhoneFormats) {
      patterns.push_back(std::make_unique<PhonePattern>(format));
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    patterns.push_back(std::make_unique<GroupedRangePattern>());
    patterns.push_back(std::make_unique<RangeStartPattern>());
    patterns.push_back(std::make_unique<SpacedFractionPattern>());
    patterns.push_back(std::make_unique<SignScalePattern>());
    patterns.push_back(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    patterns.push_back(std::make_unique<RomanPattern>());
    for (auto& pattern : generic_patterns(kNotation)) {
      patterns.push_back(std::move(pattern));
    }
    add_pattern(std::make_unique<ReversedDecimalPattern>());
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<SecondsPattern>());
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<SlashDatePattern>());
    add_pattern(std::make_unique<IsbnPattern>());
    add_pattern(std::make_unique<GroupedRangePattern>()); // Before RangeStartPattern takes 000-2 of 1 000-2 000
    add_pattern(std::make_unique<RangeStartPattern>());
    add_pattern(std::make_unique<SpacedFractionPattern>());
    add_pattern(std::make_unique<SignScalePattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<RomanPattern>());
    add_pattern(std::make_unique<ModelNumeralPattern>());
    for (auto& pattern : patterns) {
      add_pattern(std::make_unique<GluedPattern>(std::move(pattern)));
    }
    add_pattern(std::make_unique<TouchingNumberPattern>());
    add_pattern(std::make_unique<SpacedRangePattern>());
    add_pattern(std::make_unique<VariableMinusPattern>());
    add_pattern(std::make_unique<OpenRangePattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    if (auto words = ranked(number, match)) {
      return *words;
    }
    // A year in the genitive, as after the عام it stands for: قطر 2022, ألفين واثنين وعشرين; but not a year cited
    // alone in brackets (Anderson (1978)) or set apart from its month by a comma (12 أكتوبر، 2021), which the corpus and
    // its blind readers keep in the nominative
    std::u32string words = spoken(number, match);
    if (match.kind == Kind::NUMBER && (match.text.ends_with(U'-') || match.text.ends_with(U'–'))) { // OpenRangePattern
      return U"من " + genitive(words) + U" إلى";
    }
    std::u32string_view head = match.context.head();
    head = head.substr(0, head.find_last_not_of(U' ') + 1);
    bool cited = (head.ends_with(U'(') && match.context.tail().starts_with(U')')) ||
                 ((head.ends_with(U',') || head.ends_with(U'،')) && is_month(match.context.before()));
    // A vote's first number, too, its hyphen read already: صوت البرلمان 22-15, اثنين وعشرين مقابل
    bool vote = match.context.tail().starts_with(joiners().score) && votes(match.context, 1);
    return cased(match.kind == Kind::NUMBER && ((is_year(number) && !cited) || vote) ? genitive(words) : words, match);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    // Apart from a word it touches (الثلاثاء04), but not from a prefix (و2022)
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    bool proclitic = std::ranges::find(kProclitics, match.context.before()) != kProclitics.end();
    bool before = !head.empty() && is_arabic_letter(head.back()) && !proclitic;
    bool after = !tail.empty() && is_arabic_letter(tail.front());
    return (before ? U" " : U"") + read_number(match.numbers[0], match) + (after ? U" " : U"");
  }

  std::u32string read_code(const Match& match) const override {
    // 2nd, 21st, 5th: an English ordinal, as written
    std::u32string_view suffix = match.text.substr(digits_end(match.text, 0));
    bool english =
        suffix.size() < match.text.size() && (suffix == U"st" || suffix == U"nd" || suffix == U"rd" || suffix == U"th");
    return english ? std::u32string(match.text) : PatternLanguage::read_code(match);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    const auto& numbers = match.numbers;
    if (match.separator == U'ر') { // 8ر1: 1.8; 00ر20 after سا, or with 00, is a time: 20:00
      const auto& fraction = numbers[0].integer;
      bool time = fraction.size() == 2 && value(numbers[1]) <= 24 && value(numbers[0]) <= 59 &&
                  (fraction == U"00" || kClockWords.contains(match.context.before()));
      return numbers[1].integer + (time ? U":" : U".") + fraction;
    }
    // 15/5/2024: الخامس عشر من مايو عام ألفين وأربعة وعشرين
    uint64_t first = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 2 && match.separator == U'/') { // 23/09, without a year (see DatePattern)
      return day(first) + U" " + kMonths[month - 1];
    }
    if (numbers.size() < 3 || first < 1 || first > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    // 20/7/1400 هـ: العشرين من رجب عام ألف وأربعمائة للهجرة
    bool hijri = match.suffix == U"هـ" || match.suffix == U"ه";
    std::u32string words = day(first) + U" " + (hijri ? kHijriMonths : kMonths)[month - 1];
    if (numbers.size() == 4) { // 21/11-18/12: الحادي والعشرين من نوفمبر إلى الثامن عشر من ديسمبر
      return words + joiners().range + day(value(numbers[2])) + U" " + kMonths[value(numbers[3]) - 1];
    }
    // 6/1/2008م: ... عام ألفين وثمانية ميلادي
    std::u32string era = match.suffix.empty() ? U"" :
                         hijri                ? U" للهجرة" :
                                                U" " + kEras.at(std::u32string(match.suffix));
    return words + U" عام " + genitive(cardinal(value(numbers[2]))) + era;
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // 1950s: الخمسينيات; 1780s: ثمانينيات القرن الثامن عشر; 1800s: القرن التاسع عشر, a century, as in أواخر 1800s
    const Number& number = match.numbers[0];
    uint64_t n = value(number);
    if (number.integer.size() == 4 && n % 100 == 0 && n < 2000) {
      return U"القرن " + ordinal(n / 100 + 1, false, true);
    }
    // The ordinals reach the ninety-ninth century: 9920s stays as written
    if (number.integer.size() != 4 || n % 10 != 0 || n % 100 < 20 || n / 100 + 1 > 99) {
      return std::nullopt;
    }
    std::u32string decade(kDecades[n % 100 / 10]);
    std::u32string_view conjunction = match.suffix.ends_with(U'و') ? U" و" : U""; // 1830sو 1840s
    return (n / 100 == 19 ? U"ال" + decade : decade + U" القرن " + ordinal(n / 100 + 1, false, true)) +
           std::u32string(conjunction);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    // Amenhotep III, MHC II, يأمر XIII: a masculine ordinal; not I, V or X alone, unless after a Latin name and before
    // Arabic (Henry I ملك), nor a numeral with L, C, D or M, which are mostly abbreviations (XLI, CD)
    uint64_t n = value(match.numbers[0]);
    if (match.separator == U'-') { // See ModelNumeralPattern
      return cardinal(n);
    }
    std::u32string_view head = match.context.head();
    head = head.substr(0, head.find_last_not_of(U' ') + 1);
    size_t name = head.find_last_of(U' ') + 1; // npos + 1: the start of the text
    std::u32string after = match.context.after();
    bool regnal = head.size() > name + 1 && unicode::is_latin(head[name]) && unicode::isupper(head[name]) &&
                  !after.empty() && is_arabic_letter(after[0]);
    // العامل V, العاملين V وVI: a numbered factor, also when a single letter
    const Context& context = match.context;
    bool factor = kFactorWords.contains(context.before()) ||
                  (context.before() == U"و" && kFactorWords.contains(context.before(3)));
    if ((match.text.size() < 2 && !regnal && !factor) ||
        match.text.find_first_not_of(U"IVX") != std::u32string_view::npos || n > 99) {
      return std::nullopt;
    }
    return ordinal(n, false, false);
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    std::u32string all;
    std::u32string before = match.context.before();
    if (before.ends_with(U"isbn") || before.ends_with(U"ردمك")) { // See IsbnPattern
      for (const auto& group : match.numbers) {
        all += (all.empty() ? U"" : U" شرطة ") + digits(group.integer);
      }
      return all;
    }
    for (const auto& group : match.numbers) {
      all += group.integer;
    }
    return digits(all);
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    if (match.numbers.size() == 3 && a >= b) {
      return std::nullopt; // 1 5/3: the whole number and the fraction read apart
    }
    if (kScoreWords.contains(match.context.before())) { // بنتيجة 3/1: ثلاثة مقابل واحد
      return cardinal(a) + std::u32string(joiners().score) + cardinal(b);
    }
    if (match.numbers.size() == 2 && kDayWords.contains(match.context.before()) && a >= 1 && a <= 31 && b >= 1 &&
        b <= 12) { // يوم 14/6: الرابع عشر من يونيو
      return day(a) + U" " + kMonths[b - 1];
    }
    // A volume and page in brackets after a book's title in its own: (الأعلام) (1/125), الجزء الأول صفحة مائة وخمسة
    // وعشرون
    std::u32string_view head = match.context.head();
    head = head.substr(0, head.find_last_not_of(U' ') + 1);
    if (match.numbers.size() == 2 && head.ends_with(U'(') && match.context.tail().starts_with(U')') && a >= 1 &&
        a <= 99) {
      head.remove_suffix(1);
      if (head.substr(0, head.find_last_not_of(U' ') + 1).ends_with(U')')) {
        return U"الجزء " + ordinal(a, false, false) + U" صفحة " + cardinal(b);
      }
    }
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }
    // Seasons and fiscal years: 2021/2022, 2022/2021, 1445/1446 read as two years, joined by و (ألفين وواحد وعشرين
    // وألفين واثنين وعشرين); 2005/06 with its short year after a space
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool year = first.size() == 4 && is_year_value(a, 1300, 2099);
    if (year && second.size() == 4 && (b == a + 1 || a == b + 1)) {
      return cased(genitive(cardinal(a) + U" و" + cardinal(b)), match);
    }
    if (year && second.size() == 2 && b == (a + 1) % 100) {
      return cased(cardinal(a) + U" " + cardinal(b), match);
    }
    if (count == 2 && scores(match.numbers[0], match.numbers[1], match)) { // In a text of sport: (75/70)
      return cardinal(a) + std::u32string(joiners().score) + cardinal(b);
    }
    // Any other two numbers, as a ratio: القانون 665/97, ستمائة وخمسة وستون على سبعة وتسعين; a long one digit by digit,
    // as a phone number or a code: 780141/09
    if (count == 2) {
      bool code = first.size() >= 6 || second.size() >= 6;
      return code ? digits(first) + U" على " + digits(second) :
                    cased(cardinal(a), match) + U" على " + genitive(cardinal(b));
    }
    return std::nullopt;
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    // 1:30:45: hours, minutes and seconds, as a time with primes reads them
    if (match.numbers.size() == 3) {
      Match duration = match;
      duration.unit = U"h";
      return read_primes(duration);
    }
    if (!fits_clock(match)) {
      return std::nullopt;
    }
    // الساعة الرابعة عشرة والنصف, الساعة التاسعة وخمس دقائق; 11.30 only after الساعة; الساعة الـ17:05, after its
    // article: الساعة السابعة عشرة
    bool article = match.context.before() == U"ال";
    bool after_clock = kClockWords.contains(match.context.before(article ? 2 : 1));
    if (match.separator == U'.' && !after_clock) {
      return std::nullopt;
    }
    uint64_t minutes = match.numbers.size() == 2 ? value(match.numbers[1]) : 0;
    std::u32string words = clock(value(match.numbers[0]), minutes);
    return after_clock ? words.substr(article ? 2 : 0) : U"الساعة " + words;
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // $5: خمسة دولارات; $5.50: خمسة دولارات وخمسون سنتا; 3 مليون دولار: ثلاثة ملايين دولار
    const Noun& noun = kCurrencies.at(std::u32string(match.unit));
    if (!match.scale.empty()) {
      return cased(scaled(number, match), match, true) + U" " + noun.one;
    }
    if (number.fraction.size() == 2 && (noun.one == kDollar.one || noun.one == kEuro.one)) {
      uint64_t whole = value(number), cents = parse_value(number.fraction).value_or(0);
      std::u32string words = whole ? measured(whole, noun) : U"";
      if (cents) {
        words += (whole ? U" و" : U"") + measured(cents, kCent);
      }
      return cased(words.empty() ? measured(0, noun) : words, match);
    }
    return cased(amount(number, match, noun), match);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return cased(scaled(number, match), match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    // The word a % is written onto stays after it: 40 %من, أربعون في المائة من
    std::u32string suffix = match.suffix.empty() ? U"" : U" " + std::u32string(match.suffix);
    return cased(spoken(number, match) + U" في المائة", match) + suffix;
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    std::u32string unit(match.unit);
    // 1445 هـ: ألف وأربعمائة وخمسة وأربعين هجري; 2022م, عام 614م and 494م are years, 100 م and 400م lengths
    bool glued = match.text.find(U' ') == std::u32string_view::npos;
    bool year = !number.grouped && number.fraction.empty() &&
                ((number.integer.size() == 4 && is_year_value(value(number), 1000, 2100)) ||
                 (glued && number.integer.size() == 3 && value(number) % 10 != 0) ||
                 kYearWords.contains(match.context.before()));
    if (unit.starts_with(U"ق.") && number.integer.size() < 3) { // Not the minutes ق. also shortens: 10ق.
      return std::nullopt;
    }
    if (auto era = kEras.find(unit); era != kEras.end() && (unit != U"م" || year)) {
      // ميلادي, هجري, also after سنة (سنة 1917 م, ميلادي), as the corpus and its blind readers have it
      return cased(genitive(spoken(number, match)) + U" " + era->second, match);
    }
    return cased(amount(number, match, kUnits.at(unit)), match);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // كوفيد -19: the number of a name, not a minus; after another noun a dash as written (سعر -6, مير -184), but a minus
    // after a preposition (إلى -1)
    std::u32string before = match.context.before();
    if (match.kind == Kind::SIGN && kCodeNames.contains(before)) {
      return U"";
    }
    if (match.kind == Kind::DIFFERENCE) { // 7 − 3: a subtraction, ناقص; سالب is the sign of one number
      auto joiner = PatternLanguage::read_joiner(match);
      return joiner == U"-" ? joiner : U" ناقص ";
    }
    if (match.kind == Kind::SIGN && kVariables.contains(before)) { // ص-1, (2 ص -1): a variable minus a number
      return (match.context.head().ends_with(U' ') ? U"" : U" ") + std::u32string(U"ناقص ");
    }
    if (match.kind == Kind::SIGN && !before.empty() && is_arabic_letter(before.back()) && !is_governor(before) &&
        !kParticles.contains(before) && before != U"و" && before != U"أي" && before != U"ال" && // خط ال -100
        !measured_after(match.context.tail())) {
      return std::nullopt;
    }
    if (numbers::is_model_code(match)) {
      return std::nullopt; // Boeing 737-800
    }
    // 0- 3 is a score only, read by its hyphen; RangeStartPattern reads other ranges typed so (10- 20)
    if (match.kind == Kind::RANGE && match.text == U"- ") {
      const auto& numbers = match.numbers;
      return scores(numbers[0], numbers[1], match) ? std::optional(joiners().score) : std::nullopt;
    }
    if (match.kind == Kind::RANGE && match.span.begin == match.numbers[0].span.begin) {
      return range_start(match);
    }
    if (match.kind == Kind::RANGE && match.span.end == match.numbers[1].span.end) { // 2003-07 (SeasonPattern)
      return read_range(match.numbers[0], match.numbers[1], match) + genitive(read_number(match.numbers[1], match));
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // بين 2012-2016: بين ألفين واثني عشر وألفين وستة عشر
    std::u32string between = match.context.before(2);
    if (kBetweenWords.contains(between.starts_with(U'و') ? between.substr(1) : between)) {
      return U" و";
    }
    return scores(from, to, match) ? joiners().score : joiners().range;
  }

private:
  // A range from its first number (see RangeStartPattern): من ألف وتسعمائة وخمسة عشر إلى; 25-28 أكتوبر, من الخامس
  // والعشرين إلى; 2005-06, من ألفين وخمسة إلى ألفين وستة
  std::u32string range_start(const Match& match) const {
    const Number& from = match.numbers[0];
    const Number& to = match.numbers[1];
    if (match.context.before() == U"غضون") { // See RangeStartPattern::within
      return U"ما بين " + genitive(read_number(from, match)) + U" و" + genitive(read_number(to, match));
    }
    std::u32string words = U"من " + genitive(read_number(from, match)) + joiners().range;
    auto after = first_words(match.context.tail(), 2);
    if (match.span.end == to.span.end && to.integer.size() > 2) {
      words += genitive(read_number(to, match)); // 1 000-2 000 (GroupedRangePattern)
    } else if (match.span.end == to.span.end) {
      uint64_t first = value(from), second = first - first % 100 + value(to);
      words += genitive(cardinal(second > first ? second : second + 100)); // 1999-00: into the next century
    } else if (after.size() > 1 && from.integer.size() <= 2 && value(from) >= 1 && value(from) <= 31 &&
               is_month(after[1])) {
      words = U"من " + ordinal(value(from), false, true) + joiners().range;
    }
    // Not after من itself, a word of about (بنحو 30-40, بنحو ثلاثين إلى أربعين) or of a time (عام 1940-1941), nor
    // after a noun من or إلى already leads to: من موسم 2023-2024, من موسم ألفين وثلاثة وعشرين إلى
    std::u32string before = match.context.before(), previous = match.context.before(2);
    bool led = before == U"من" || kAboutWords.contains(before) || kRangeWords.contains(before) || previous == U"من" ||
               previous == U"إلى" || previous == U"الى";
    return led ? words.substr(3) : words;
  }

  // A number as said in the nominative: 3.5: ثلاثة فاصلة خمسة; 3.25: ثلاثة فاصلة خمسة وعشرون; 3.05 digit by digit
  std::u32string spoken(const Number& number, const Match& match) const {
    if (!number.fraction.empty()) {
      const auto& fraction = number.fraction;
      std::u32string head = number.integer.empty() ? std::u32string(kOnes[0]) : cardinal(value(number));
      bool whole = fraction.size() <= 3 && fraction[0] != U'0';
      return head + U" فاصلة " + (whole ? cardinal(parse_value(fraction).value_or(0)) : digits(fraction));
    }
    // A long number is a code, unless it is an amount: 1234567 دولار; and so is a phone number (فاكس 5661894)
    auto n = parse_value(number.integer);
    bool counts = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    bool phone = number.integer.size() >= 5 && !number.grouped && kPhoneWords.contains(match.context.before());
    if (!n || phone || (is_spoken_digits(number, 8) && !(counts && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    // 7 ساعات: سبع ساعات; 15 نقطة: خمس عشرة نقطة; 1716 حالة: ألف وسبعمائة وست عشرة حالة; not a year, nor a
    // number a bracket parts from the noun (رقم 1306 (حالتان)
    std::u32string_view tail = match.context.tail();
    size_t next = tail.find_first_not_of(U' ');
    bool noun = next != std::u32string_view::npos && is_arabic_letter(tail[next]);
    std::u32string_view head = match.context.head();
    bool bracketed = head.substr(0, head.find_last_not_of(U' ') + 1).ends_with(U'(') && tail.starts_with(U')');
    return cardinal(*n, match.kind == Kind::NUMBER && *n >= 3 && !is_year(number) &&
                            ((noun && counts_feminine(match.context.after())) || (bracketed && counts_places(head))));
  }

  // An amount with its noun: خمسة كيلومترات, كيلومتر واحد, اثنان فاصلة خمسة كيلومتر
  std::u32string amount(const Number& number, const Match& match, const Noun& noun) const {
    auto n = parse_value(number.integer);
    if (!number.fraction.empty() || !n) {
      return spoken(number, match) + U" " + noun.one;
    }
    return measured(*n, noun);
  }

  // An amount with its scale: ثلاثة ملايين, مليونان, اثنان فاصلة خمسة مليار. A single group after a dot is a decimal
  // there (730.231 مليون), unless it is 000 (5.000 مليار).
  std::u32string scaled(const Number& number, const Match& match) const {
    const Noun& noun = kScales.at(std::u32string(match.scale));
    auto written = match.text.substr(number.span.begin - match.span.begin, number.span.end - number.span.begin);
    size_t dot = written.find(U'.');
    Number decimal = number;
    if (number.grouped && dot != std::u32string_view::npos && written.find_first_of(U".,", dot + 1) == written.npos &&
        !written.ends_with(U"000")) {
      decimal = {.integer = std::u32string(written.substr(0, dot)),
                 .fraction = std::u32string(written.substr(dot + 1))};
    }
    auto n = parse_value(decimal.integer);
    if (!decimal.fraction.empty() || !n) {
      return spoken(decimal, match) + U" " + noun.one;
    }
    return counted(*n, noun);
  }

  // A number after a noun it ranks, as an ordinal: الذكرى 61, الجولة الـ3, القرن 21; or after الساعة, as an hour:
  // الساعة 2, الساعة 1153 (11:53); nullopt for any other number
  static std::optional<std::u32string> ranked(const Number& number, const Match& match) {
    const Context& context = match.context;
    std::u32string before = context.before();
    std::u32string_view head = context.head();
    bool article = before == U"ال" || before == U"الـ";
    std::u32string noun = article ? context.before(2) : before;
    if (noun.starts_with(U"لل")) { // للقناة 12: القناة
      noun.replace(0, 2, U"ال");
    }
    if (noun.starts_with(U"وال") || noun.starts_with(U"فال") || noun.starts_with(U"بال")) { // بالموسم 2: الموسم
      noun = noun.substr(1);
    }
    auto n = parse_value(number.integer);
    if (match.kind != Kind::NUMBER || !number.fraction.empty() || !n) {
      return std::nullopt;
    }
    if (auto mark = list_mark(*n, context)) {
      return mark;
    }
    bool day_of_month = !article && number.integer.size() <= 2 && *n >= 1 && *n <= 31;
    if (day_of_month && is_month(context.after()) && !cardinal_day(context)) {
      return day(*n);
    }
    // A day after its weekday, with no noun after it to count: يومه الأربعاء 3, الثالث
    std::u32string next = context.after();
    if (day_of_month && kWeekdays.contains(before) && (next.empty() || !unicode::isalnum(next[0]))) {
      return ordinal(*n, false, true);
    }
    // A day with its من written: يوم 12 من نوفمبر, الاحد 29 من الشهر, 27 من نفس الشهر
    std::u32string of = context.after(2);
    if (day_of_month && context.after() == U"من" &&
        (is_month(of) || of == U"الشهر" || (of == U"نفس" && context.after(3) == U"الشهر"))) {
      return ordinal(*n, false, true);
    }
    // The article written before it: الـ21 -> الـحادية والعشرين
    auto bare = [&](std::u32string words) { return article ? words.substr(2) : words; };
    if (kClockWords.contains(noun)) {
      if (number.integer.size() <= 2 && *n <= 24) {
        return bare(std::u32string(kHours[*n]));
      }
      if (number.integer.size() == 4 && !number.grouped && *n / 100 <= 23 && *n % 100 <= 59) {
        return clock(*n / 100, *n % 100);
      }
      return std::nullopt;
    }
    if (*n > 99 || number.integer[0] == U'0') {
      return std::nullopt;
    }
    if (listed(context)) {
      return ordinal(*n, true, true);
    }
    // After a noun it ranks: الذكرى 61, الجولة الـ3; any other noun may count it (الدول الـ6)
    bool glued = !head.empty() && is_arabic_letter(head.back());
    bool nominative = kNominativeRankedNouns.contains(noun);
    bool feminine = kFeminineRankedNouns.contains(noun) || nominative;
    bool ranks = kRankedNouns.contains(noun) || feminine;
    if (ranks && (!article || glued || before == U"ال")) { // Also after a spaced article: الدورة ال 14
      return bare(ordinal(*n, feminine, !nominative));
    }
    // After its article with no noun after it to count, a rank too: الموافق الـ 27 من, الاجتماع الـ٢٤, in the feminine
    // after a feminine noun (المرتبة الـ 94); a day before its month (الـ24 أفريل); but not after a plural it counts
    // (الأعضاء الـ13, السنوات الـ 15), the round of دور الـ16, nor a percent (الـ 10 في المائة)
    std::u32string stem = noun.starts_with(U"ال") ? noun.substr(2) : noun;
    bool plural = stem.ends_with(U"ات") || stem.ends_with(U"ين") || stem.ends_with(U"ون") ||
                  std::ranges::any_of(kNouns, [&](const Noun& counted) { return counted.few == stem; });
    if (!article || !glued || plural || noun == U"دور" || context.after(2) == U"المائة") {
      return std::nullopt;
    }
    if (is_month(next)) {
      return bare(day(*n));
    }
    bool counted = !next.empty() && is_arabic_letter(next[0]) && !next.starts_with(U'ل') && !kParticles.contains(next);
    return counted ? std::nullopt : std::optional(bare(ordinal(*n, feminine || noun.ends_with(U'ة'), !nominative)));
  }

  // A number in a list of them after a plural it numbers, as a feminine ordinal: الأهداف 4 و5 و14, الرابعة والخامسة
  // والرابعة عشرة
  static bool listed(const Context& context) {
    auto is_number = [](std::u32string_view word) {
      word.remove_prefix(word.starts_with(U'و'));
      return !word.empty() && word.find_first_not_of(U"0123456789") == std::u32string_view::npos;
    };
    size_t i = 0, numbers = 0;
    auto words = words_until(
        context.head(),
        [&](const auto& window) {
          i = window.size();
          numbers = 0;
          if (i > 0 && window[i - 1] == U"و") { // و5: the و written onto it
            i--;
          }
          for (; i > 0 && is_number(window[i - 1]); i--) {
            numbers++;
          }
          return i > 0;
        },
        true);
    std::u32string after = context.after();
    // The numbers after it are read first, so the next one may be its ordinal already: 4 والخامسة
    bool more = after.size() > 1 && after.starts_with(U'و') &&
                (unicode::isdigit(after[1]) ||
                 std::ranges::find(kFeminineOrdinals, std::u32string_view(after).substr(1)) != kFeminineOrdinals.end());
    if (i == 0 || (numbers == 0 && !more)) {
      return false;
    }
    std::u32string_view noun = words[i - 1];
    return kListedPlurals.contains(std::u32string(noun.starts_with(U"وال") ? noun.substr(1) : noun));
  }

  // A reading in the case the words around it give it: the genitive after a preposition (في ألفين) or a noun in the
  // construct (لمدة تسعين), also for the second number of بين 5 و11; the construct state before a noun (ثلاثة عشر ألف
  // شخص), or when counting says so (51 مليون ريال); and the article of a prefix: الـ25 -> الـخمسة والعشرين
  static std::u32string cased(std::u32string words, const Match& match, bool counting = false) {
    const Context& context = match.context;
    std::u32string before = context.before(), after = context.after(), previous = context.before(2);
    bool second =
        before == U"و" && !previous.empty() && unicode::isdigit(previous[0]) && is_governor(context.before(3));
    bool article = before == U"ال" || before == U"الـ"; // خلال الـ24 ساعة: خلال الأربع والعشرين ساعة
    // A decimal stays nominative after a noun, as the corpus and its blind readers have it: نسبة اثنان فاصلة تسعة
    bool decimal = words.find(U" فاصلة ") != std::u32string::npos &&
                   (before == U"نسبة" || before == U"ونسبة" || before == U"مقابل" || kConstructNouns.contains(before));
    if ((is_governor(article ? previous : before) || second ||
         (match.kind == Kind::NUMBER && kConstructNouns.contains(before))) &&
        !decimal) {
      words = genitive(words);
    }
    bool noun = !after.empty() && is_arabic_letter(after[0]) && !after.starts_with(U'و') && !after.starts_with(U"ال") &&
                !kParticles.contains(after) && !kYearWords.contains(before);
    if (counting || noun) {
      words = construct(words);
    }
    bool definite =
        std::ranges::find(kProclitics, before) != kProclitics.end() &&
        (before.ends_with(U"ال") || before.ends_with(U"الـ") || before.ends_with(U"لل") || before.ends_with(U"للـ"));
    if (!definite) {
      return words;
    }
    std::vector<std::u32string> out;
    for (auto word : strings::split(words, U' ')) {
      // The و of واحد is its root, not and: الكيلومتر الواحد
      bool one = !out.empty() && (word == U"واحد" || word == U"واحدة");
      bool conjunction = !out.empty() && !one && word.starts_with(U'و') && !word.starts_with(U"وال");
      out.push_back(conjunction ? U"وال" + std::u32string(word.substr(1)) :
                    one         ? U"ال" + std::u32string(word) :
                                  std::u32string(word));
    }
    return join(out);
  }
};
} // namespace

const Language& language() {
  static const Arabic language;
  return language;
}

} // namespace verbalis::languages::ar
