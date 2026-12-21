#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

namespace verbalis::languages::da {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// "og" before the part below a hundred: to hundrede og femogtyve, to tusind og fire
std::u32string cardinal(uint64_t n);

// 30.100: tredive tusind et hundrede
std::u32string rest(uint64_t r) {
  return r == 0 ? U"" : (r < 100 ? U" og " : r == 100 ? U" et " : U" ") + cardinal(r);
}

// Dansk Sprognævn: the units before the vigesimal tens (enogtyve, nioghalvfems); et before hundrede and tusind
// with more after them (et hundrede og fem, et tusind og to), but a round hundrede or tusind is bare
std::u32string cardinal(uint64_t n) {
  if (n < 20) {
    return std::u32string(kOnes[n]);
  }
  if (n < 100) {
    return (n % 10 ? std::u32string(kOnes[n % 10]) + U"og" : U"") + std::u32string(kTens[n / 10]);
  }
  if (n < 1000) {
    return (n == 100 ? U"" : n < 200 ? U"et " : cardinal(n / 100) + U" ") + U"hundrede" + rest(n % 100);
  }
  if (n < 1000000) {
    return (n == 1000 ? U"" : n < 2000 ? U"et " : cardinal(n / 1000) + U" ") + U"tusind" + rest(n % 1000);
  }
  for (auto [scale, one, many] :
       {std::tuple{1000000000000000000ULL, U"trillion", U"trillioner"},
        std::tuple{1000000000000000ULL, U"billiard", U"billiarder"},
        std::tuple{1000000000000ULL, U"billion", U"billioner"}, std::tuple{1000000000ULL, U"milliard", U"milliarder"},
        std::tuple{1000000ULL, U"million", U"millioner"}}) {
    if (n >= scale) {
      uint64_t q = n / scale;
      return cardinal(q) + U" " + (q == 1 ? one : many) + rest(n % scale);
    }
  }
  return U"";
}

// 1100-1999 in hundreds (nitten hundrede og femogfirs); later years read like cardinals (to tusind og fireogtyve)
std::u32string year(uint64_t n) {
  if (n >= 1100 && n <= 1999) {
    return cardinal(n / 100) + U" hundrede" + rest(n % 100);
  }
  return cardinal(n);
}

// første, tredje, enogtyvende, tredivte, hundrede og første, tusinde
std::u32string ordinal(uint64_t n) {
  if (n < 20) {
    return std::u32string(kOrdinalOnes[n]);
  }
  if (n < 100) {
    return (n % 10 ? std::u32string(kOnes[n % 10]) + U"og" : U"") + std::u32string(kOrdinalTens[n / 10]);
  }
  if (uint64_t r = n % 100) {
    return cardinal(n - r) + U" og " + ordinal(r);
  }
  std::u32string words = cardinal(n);
  if (words.ends_with(U"tusind")) {
    return words + U"e";
  }
  for (std::u32string_view scale : {U"million", U"milliard"}) {
    if (size_t at = words.rfind(scale); at != std::u32string::npos && words.find(U' ', at) == std::u32string::npos) {
      return words.substr(0, at) + std::u32string(scale) + U"te";
    }
  }
  return words; // hundrede
}

// 80: firserne; 1990: nittenhalvfemserne; 2000: totusinderne; 2010: to tusind og tierne
std::optional<std::u32string> decade(uint64_t n) {
  if (n % 10 != 0) {
    return std::nullopt;
  }
  if (n < 100) {
    return std::u32string(kDecades[n / 10]);
  }
  if (n >= 1100 && n <= 1999 && n % 100 != 0) {
    return cardinal(n / 100) + std::u32string(kDecades[n % 100 / 10]);
  }
  if (n == 2000) {
    return U"totusinderne";
  }
  if (n > 2000 && n < 2100) {
    return U"to tusind og " + std::u32string(kDecades[n % 100 / 10]);
  }
  return std::nullopt;
}

// A glued s: 1970s and 60s are decades (tresserne); Fox 10s, REMA 1000s, TV 2's a name's genitive (tis, tusinds,
// to's), with its apostrophe
std::u32string glued_s(uint64_t n, std::u32string_view text) {
  bool round = (n >= 20 && n < 100) || (n >= 1100 && n < 2100 && n % 100 != 0);
  auto words = decade(n);
  bool apostrophe = text.size() >= 2 && !unicode::isdigit(text[text.size() - 2]);
  return round && words ? *words : cardinal(n) + std::u32string(text.substr(text.size() - (apostrophe ? 2 : 1)));
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// 05 in a time or a phone number: nul fem
std::u32string padded(std::u32string_view text) {
  uint64_t n = parse_value(text).value_or(0);
  return text.size() == 2 && text[0] == U'0' ? U"nul " + cardinal(n) : cardinal(n);
}

// 43861448, 3529 9660: a phone number in pairs, syvogtyve otteoghalvtreds; 02 as nul to
std::u32string pairs(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (size_t i = 0; i < text.size(); i += 2) {
    words.push_back(padded(text.substr(i, 2)));
  }
  return join(words);
}

// A 1 next to a hyphen and another number in a text of sport: vandt 2-1, to-et
bool in_score(const Match& match) {
  std::u32string_view head = match.context.head(), tail = match.context.tail();
  bool left = head.size() >= 2 && head.back() == U'-' && unicode::isdigit(head[head.size() - 2]);
  bool right = tail.size() >= 2 && tail[0] == U'-' && unicode::isdigit(tail[1]);
  return (left || right) && mentions(match.context, kSportWords);
}

// A word that counts an amount, which makes 2.50 or 3.20 a decimal: kr., kroner, meter, procent
bool is_amount_word(const std::u32string& word) {
  auto named = [&](const auto& table) {
    return std::ranges::any_of(table, [&](const auto& entry) {
      const Forms& forms = entry.second;
      return entry.first == word || forms.one == word || forms.many == word;
    });
  };
  return named(kUnits) || named(kScales) || kCurrencies.contains(word) || word == U"procent";
}

// The month a word starts with, lowercased: Juli-bevægelsen
bool is_month(std::u32string_view word) {
  std::u32string lower = strings::to_lower(word);
  return std::ranges::any_of(kMonths, [&](const auto& month) { return lower.starts_with(month); });
}

// The letters a text starts with
std::u32string_view letters_of(std::u32string_view text) {
  size_t end = 0;
  while (end < text.size() && unicode::isalpha(text[end])) {
    end++;
  }
  return text.substr(0, end);
}

// Saw II, Venøsund II, KZ VIII: a numeral of two letters or more right after a capitalized word, which neither
// starts the sentence (Men VI er) nor is written in capitals (GÅR VI) nor ends a full name (Robert Griffin III)
bool after_title(const Match& match) {
  std::u32string_view numeral = letters_of(match.text);
  auto words = last_words(match.context.head(), 2);
  if (numeral.size() < 2 || numeral.find_first_not_of(U"IVX") != std::u32string_view::npos || words.size() < 2) {
    return false;
  }
  std::u32string_view name = words.back(), before = words[words.size() - 2];
  bool capitals = name.size() >= 3 && std::ranges::none_of(name, [](char32_t c) { return unicode::islower(c); });
  return stripped(name) == name && unicode::isupper(name[0]) && !capitals && !stripped(before).empty() &&
         !unicode::isupper(stripped(before)[0]) && !strings::contains(U".!?:", before.back());
}

// --------------------
// ----- Patterns -----
// --------------------

// 24.februar, 3.g'erne, 1.-pladsen, (d. 26.): an ordinal with its dot, followed by no space
class GluedOrdinalPattern : public Pattern {
public:
  GluedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position, U".,-/") || dot == position || dot - position > 3 || dot + 1 >= text.size() ||
        text[dot] != U'.') {
      return std::nullopt;
    }
    char32_t next = text[dot + 1];
    if (!unicode::isalpha(next) && next != U'-' && next != U')') {
      return std::nullopt;
    }
    Match ordinal;
    ordinal.kind = Kind::ORDINAL;
    // 16.-delsfinalen, 1.-pladsen: the hyphen goes, as the ordinal joins the noun
    bool joined = next == U'-' && dot + 2 < text.size() && unicode::isalpha(text[dot + 2]);
    ordinal.span = {position, dot + (joined ? 2 : 1)};
    ordinal.numbers = {digits_at(text, position)};
    ordinal.suffix = joined ? U".-" : U".";
    return ordinal;
  }
};

// 23/11-2014: a day and a month with a slash, then a hyphen before the year
class SlashDashDatePattern : public Pattern {
public:
  SlashDashDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t day_end = digits_end(text, position);
    if (!is_clear_before(text, position, U".,-/") || day_end == position || day_end > position + 2 ||
        day_end + 1 >= text.size() || text[day_end] != U'/') {
      return std::nullopt;
    }
    size_t month_end = digits_end(text, day_end + 1);
    if (month_end == day_end + 1 || month_end > day_end + 3 || month_end + 1 >= text.size() ||
        text[month_end] != U'-' || digits_end(text, month_end + 1) != month_end + 5 ||
        !is_clear_after(text, month_end + 5) || is_digit_after(text, month_end + 5, U".,/-")) {
      return std::nullopt;
    }
    Match date{.kind = Kind::DATE,
               .span = {position, month_end + 5},
               .numbers = {digits_at(text, position), digits_at(text, day_end + 1), digits_at(text, month_end + 1)},
               .separator = U'/'};
    return date;
  }
};

// 06.07.16, 15.9.02, den 29.4., den 15.2 1989: a date with dots and a short year or none. A version (10.4.11) or a
// time (klokken 23.05.) is written so too, so the date needs a part with a leading zero or den before it.
class DottedDatePattern : public DatePattern {
public:
  DottedDatePattern() : DatePattern(kDottedDateFormat) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto date = DatePattern::match(text, position);
    if (!date) {
      return std::nullopt;
    }
    auto words = last_words(text.substr(0, position), 1);
    bool after_den = !words.empty() && strings::to_lower(words.back()) == U"den";
    bool zero = std::ranges::any_of(date->numbers, [&](const Number& n) { return text[n.span.begin] == U'0'; });
    auto next = first_words(text.substr(date->span.end), 1);
    bool amount = !next.empty() && is_amount_word(strings::to_lower(stripped(next[0]))); // den 2.5 meter
    if (date->numbers.size() == 2 ? !after_den || amount : !zero) {
      return std::nullopt;
    }
    // den 29.4. blev: the dot closing the month goes with it, unless it ends the sentence
    size_t end = date->span.end;
    if (date->numbers.size() == 2 && end + 2 < text.size() && text[end] == U'.' && text[end + 1] == U' ' &&
        unicode::islower(text[end + 2])) {
      date->span.end++;
    }
    return date;
  }
};

// 1990 94 var, fra 1814 31 af: a range of years whose dash was lost, a year and the higher end of its decade or
// century, as one number; not before an amount (i 2015 20 procent) or an ordinal (i 2014 25. år)
class SpacedYearRangePattern : public Pattern {
public:
  SpacedYearRangePattern() : Pattern(Kind::NUMBER) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t space = position + 4, end = position + 7;
    if (!is_clear_before(text, position, U".,/-") || digits_end(text, position) != space || end > text.size() ||
        text[space] != U' ' || digits_end(text, space + 1) != end) {
      return std::nullopt;
    }
    uint64_t from = parse_value(text.substr(position, 4)).value_or(0);
    uint64_t to = parse_value(text.substr(space + 1, 2)).value_or(0);
    auto next = first_words(text.substr(end), 1);
    if (from < 1000 || from > 2099 || to <= from % 100 || !is_clear_after(text, end) ||
        (end < text.size() && text[end] == U'.') ||
        (!next.empty() && is_amount_word(strings::to_lower(stripped(next[0]))))) {
      return std::nullopt;
    }
    return Match{.kind = Kind::NUMBER,
                 .span = {position, end},
                 .numbers = {digits_at(text, position), digits_at(text, space + 1)}};
  }
};

// ISBN 87-00-35610-7: the digits and hyphens after ISBN, said digit by digit
class IsbnPattern : public Pattern {
public:
  IsbnPattern() : Pattern(Kind::CODE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    std::u32string_view head = text.substr(0, position);
    if (!head.ends_with(U"ISBN ") && !head.ends_with(U"ISBN: ")) {
      return std::nullopt;
    }
    size_t end = position, count = 0;
    for (; end < text.size() && (unicode::isdigit(text[end]) || text[end] == U'-'); end++) {
      count += unicode::isdigit(text[end]) ? 1 : 0;
    }
    end += end < text.size() && text[end] == U'X' ? 1 : 0; // A check digit of 10
    while (end > position && text[end - 1] == U'-') {
      end--;
    }
    if (count < 10 || !unicode::isdigit(text[position]) || !is_clear_after(text, end)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::CODE, .span = {position, end}};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Danish final : public PatternLanguage {
public:
  Danish() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<IsbnPattern>());
    add_pattern(std::make_unique<SlashDashDatePattern>());
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<DottedDatePattern>());
    add_pattern(std::make_unique<SpacedYearRangePattern>());
    add_pattern(std::make_unique<CoordinatePattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>(true, true));
    add_pattern(std::make_unique<GluedOrdinalPattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<RomanPattern>(false, kRomanSuffixes));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 35,345 siddepladser, $31,956: a comma before three digits after 10 or more groups thousands, the English way
    const auto& fraction = number.fraction;
    if (fraction.size() == 3 && number.decimal_mark == U',' && !number.grouped && number.integer.size() >= 2 &&
        number.integer.size() <= 3 && number.integer[0] != U'0' && match.scale.empty()) {
      return cardinal(value(number) * 1000 + parse_value(fraction).value_or(0));
    }
    // 3,5: tre komma fem; 1,25: en komma femogtyve; 1,05 and longer decimals digit by digit
    if (!number.fraction.empty()) {
      std::u32string head = number.integer.empty() ? U"nul" : cardinal(value(number));
      bool whole = fraction.size() <= 2 && fraction[0] != U'0';
      return head + U" komma " + (whole ? cardinal(parse_value(fraction).value_or(0)) : digits(fraction));
    }

    // A long number is a code, unless it is an amount: 18880 kr.
    auto n = parse_value(number.integer);
    // 2007-08: the end of a range of years, after the range's joiner
    auto before = last_words(match.context.head(), 2);
    bool year_end = number.integer.size() == 2 && before.size() >= 2 && before.back() == U"til" &&
                    before[before.size() - 2].size() == 4 && digits_end(before[before.size() - 2], 0) == 4;
    // klokken 00, kl. 07: an hour
    if (n && (year_end || (number.integer.size() <= 2 && match.context.before() == U"klokken"))) {
      return cardinal(*n);
    }
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    // 43861448: eight digits on their own are a phone number
    if (number.integer.size() == 8 && !number.grouped && !amount) {
      return pairs(number.integer);
    }
    if (!n || (is_spoken_digits(number, 5) && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    // i 1985: a year; 1500 kr.: an amount; klokken (cirka) 1630: a time
    if (number.integer.size() == 4 && !number.grouped && !amount) {
      std::u32string previous = match.context.before();
      bool clock = previous == U"klokken" || (kAbout.contains(previous) && match.context.before(2) == U"klokken");
      uint64_t hours = *n / 100, minutes = *n % 100;
      if (clock && hours <= 24 && minutes <= 59) {
        return cardinal(hours) + (minutes ? U" " + padded(number.integer.substr(2)) : U"");
      }
      // 1947-1950, 1997-98: a year in a range in two halves, nitten syvogfyrre til nitten halvtreds; the hyphen
      // reads til by now, but "fra 1870 til 1897" is written so and reads whole
      auto year_digits = [](const std::u32string& word, size_t size) {
        return word.size() == size && digits_end(word, 0) == size;
      };
      std::u32string next = match.context.after(2);
      bool range =
          (match.context.after() == U"til" && (year_digits(next, 4) || year_digits(next, 2)) && previous != U"fra") ||
          (previous == U"til" && year_digits(match.context.before(2), 4) && match.context.before(3) != U"fra");
      if (range && *n >= 1100 && *n <= 1999 && *n % 100 >= 10) {
        return cardinal(*n / 100) + U" " + cardinal(*n % 100);
      }
      return year(*n);
    }
    // et år, et kilo, to-et; en mand, en krone
    if (*n == 1) {
      bool neuter = match.kind == Kind::UNIT ? kNeuter.contains(kUnits.at(std::u32string(match.unit)).one) :
                                               kNeuter.contains(match.context.after()) || in_score(match);
      return neuter ? U"et" : U"en";
    }
    return cardinal(*n);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    // DR1: DR et
    auto n = code_value(text, 4);
    return n == 1 ? U"et" : n ? cardinal(*n) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 17.05.2024: syttende maj to tusind og fireogtyve
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 4) { // 21/11-18/12: enogtyvende november til attende december
      return ordinal(day) + U" " + kMonths[month - 1] + joiners().range + ordinal(value(numbers[2])) + U" " +
             kMonths[value(numbers[3]) - 1];
    }
    if (day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    std::u32string date = ordinal(day) + U" " + std::u32string(kMonths[month - 1]);
    return numbers.size() == 2 ? date : date + U" " + year(value(numbers[2]));
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 12 34 56 78: tolv fireogtredive seksoghalvtreds otteoghalvfjerds; 3529 9660 in pairs as well
    std::vector<std::u32string> words;
    for (const auto& group : match.numbers) {
      words.push_back(pairs(group.integer));
    }
    return join(words);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    if (match.numbers.size() == 2) { // 1990 94: nitten hundrede og halvfems til fireoghalvfems
      return year(value(match.numbers[0])) + joiners().range + cardinal(value(match.numbers[1]));
    }
    // 11-18. april: the start of a range of days is an ordinal too, before the range's joiner and the ordinal
    // (but "1. januar 2014 til 31. december" ends a date with a year, which is no day)
    auto after = first_words(match.context.tail(), 3);
    const Number& first = match.numbers[0];
    bool day = first.fraction.empty() && first.integer.size() <= 2 && value(first) >= 1 && value(first) <= 31;
    if (day && after.size() >= 3 && after[0] == U"til" && !unicode::isdigit(after[1][0]) &&
        is_month(stripped(after[2])) && stripped(after[2]).size() >= 3) {
      return ordinal(value(match.numbers[0]));
    }
    // tlf. 114: a short number to call, digit by digit
    std::u32string previous = match.context.before();
    if ((previous == U"telefon" || previous == U"tlf") && match.numbers[0].fraction.empty() &&
        !match.numbers[0].grouped && match.numbers[0].integer.size() <= 4) {
      return digits(match.numbers[0].integer);
    }
    // d. 18 november: a day without its dot
    uint64_t n = value(match.numbers[0]);
    if (kDayWords.contains(previous) && n >= 1 && n <= 31 && match.numbers[0].fraction.empty() && !after.empty() &&
        is_month(stripped(after[0])) && stripped(after[0]).size() >= 3) {
      return ordinal(n);
    }
    return read_number(match.numbers[0], match);
  }

  std::u32string read_code(const Match& match) const override {
    std::u32string_view text = match.text;
    // ISBN 87-00-35610-7: otte syv nul nul ..., but not a code with letters (ISBN 4-6Halvlegy)
    if (match.context.before() == U"isbn") {
      std::u32string written(text);
      std::erase(written, U'-');
      bool ten = written.ends_with(U'X');
      std::u32string_view body = std::u32string_view(written).substr(0, written.size() - (ten ? 1 : 0));
      if (std::ranges::all_of(body, unicode::isdigit)) {
        return digits(body) + (ten ? U" X" : U"");
      }
    }
    // 1-0-sejr, 2-1-sejren: a score before the noun it describes, with et for 1
    size_t first = digits_end(text, 0);
    size_t second =
        first > 0 && first <= 2 && first < text.size() && text[first] == U'-' ? digits_end(text, first + 1) : 0;
    bool score = second > first + 1 && second <= first + 3 && second < text.size() && text[second] == U'-' &&
                 letters_of(text.substr(second + 1)).size() == text.size() - second - 1 &&
                 unicode::islower(text.back());
    if (!score) {
      return PatternLanguage::read_code(match);
    }
    auto goals = [](std::u32string_view digits) {
      uint64_t n = parse_value(digits).value_or(0);
      return n == 1 ? std::u32string(U"et") : cardinal(n);
    };
    return goals(text.substr(0, first)) + U"-" + goals(text.substr(first + 1, second - first - 1)) + U" " +
           std::u32string(text.substr(second + 1));
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    size_t count = match.numbers.size();
    if (count == 3 && a >= b) {
      return std::nullopt; // 1 5/3: the whole number and the fraction read apart
    }
    // den 17/5, fra 28/3, 12/12, JP 6/12: a day and a month; but 1/2 is a half after anything but den, and 24/7 all
    // the time
    bool day = count == 2 && a >= 1 && a <= 31 && b >= 1 && b <= 12;
    std::u32string previous = match.context.before();
    auto named = named_fraction(kFractions, match);
    if (day && (named ? kDayWords.contains(previous) : kDateWords.contains(previous) || a >= b || b > 10)) {
      return ordinal(a) + U" " + kMonths[b - 1];
    }
    if (named) {
      return kNeuter.contains(match.context.after()) && *named == U"en halv" ? U"et halvt" : *named; // et halvt år
    }

    // Seasons: 2023/24 as two years, 2014/2015 and 16/17 as a range
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = (first.size() == 4 && is_year_value(a, 1900, 2099) &&
                  ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1))) ||
                 (first.size() == 2 && second.size() == 2 && b == a + 1);
    if (years) {
      bool range = first.size() == second.size();
      return (first.size() == 2 ? cardinal(a) : year(a)) + (range ? U" til " : U" ") +
             (second.size() == 2 ? cardinal(b) : year(b));
    }

    // 1/3: en tredjedel, 2/3: to tredjedele; 24/7 and the like: fireogtyve skråstreg syv
    if (a < b && b >= 3 && b <= 10) {
      return a == 1 ? U"en " + ordinal(b) + U"del" : cardinal(a) + U" " + ordinal(b) + U"dele";
    }
    // BYtrafik 4/1970: an issue and its year
    bool year_after = second.size() == 4 && is_year_value(b, 1100, 2099);
    return cardinal(a) + U" skråstreg " + (year_after ? year(b) : cardinal(b));
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3) {
      return std::nullopt;
    }
    // 14.30 is a time, as a decimal has a comma, but not in an amount: 2.50 kr., 3.20 meter, $1.50
    if (match.numbers.size() == 2) {
      std::u32string_view head = match.context.head();
      bool currency = !head.empty() && kCurrencies.contains(std::u32string(1, head.back()));
      if (!fits_clock(match) || match.numbers[1].integer.size() != 2 ||
          (match.separator == U'.' && (currency || is_amount_word(match.context.after())))) {
        return std::nullopt;
      }
    }
    // klokken fjorten tredive, syv nul fem, tyve
    std::u32string words = cardinal(value(match.numbers[0]));
    if (match.numbers.size() == 2 && value(match.numbers[1]) > 0) {
      words += U" " + padded(match.numbers[1].integer);
    }
    return words;
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    std::u32string previous = match.context.before();
    std::u32string_view tail = match.context.tail();
    if (match.suffix == U".-") {
      return ordinal(n);
    }
    // Glued: 24.februar, 3.g'erne, 8.c, (d. 26.); but 20.-21. stays
    if (match.text.ends_with(U'.') && !tail.empty() && !unicode::isspace(tail[0]) && tail[0] != U'.' &&
        tail[0] != U',') {
      if (tail[0] == U'-') {
        return std::nullopt;
      }
      if (tail[0] == U')') {
        return kDayWords.contains(previous) ? std::optional(ordinal(n) + U".") : std::nullopt; // (d. 26.)
      }
      std::u32string_view word = letters_of(tail);
      bool grade = word.size() == 1 && unicode::islower(word[0]); // 3.g, 8.c: a school year and its class
      return grade || is_month(word) ? std::optional(ordinal(n) + U" ") : std::nullopt;
    }

    // 3. plads, 17. maj, 26. Juli-bevægelsen; but "i 2023. Han" ends a sentence; "fredag den 5." closes one with
    // an ordinal; Christian 8.: Christian den ottende
    auto words = first_words(tail, 1);
    std::u32string_view next = words.empty() ? U"" : stripped(words[0]);
    bool word = !next.empty() &&
                (unicode::islower(next[0]) || kOrdinalNouns.contains(strings::to_lower(next)) || is_month(next));
    if (!word && (!next.empty() || !kDayWords.contains(previous))) {
      return std::nullopt;
    }
    // 2. kvartal: andet before a neuter noun
    if (n == 2 && kNeuter.contains(strings::to_lower(next))) {
      return U"andet";
    }
    return (kRomanCues.names.contains(previous) ? U"den " : U"") + ordinal(n);
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 45-årig: femogfyrreårig; 1-årig: etårig; 1800-tallet: attenhundredetallet; but 5G-net keeps its hyphen
    const Number& number = match.numbers[0];
    if (!number.fraction.empty()) {
      return read_number(number, match) + U"-" + std::u32string(match.suffix);
    }
    uint64_t n = value(number);
    if (number.integer.size() == 4 && match.suffix.starts_with(U"tal")) {
      std::u32string words = year(n);
      std::erase(words, U' ');
      return words + std::u32string(match.suffix);
    }
    // 1910-erne: nittentierne, as 1910'erne
    if (match.suffix == U"erne" || match.suffix == U"ernes") {
      if (auto words = decade(n)) {
        return match.suffix == U"ernes" ? *words + U"s" : *words;
      }
    }
    std::u32string words = n == 1 ? U"et" : cardinal(n);
    return words + (unicode::islower(match.suffix[0]) ? U"" : U"-") + std::u32string(match.suffix);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    std::u32string regnal = ordinal(n);
    regnal[0] = unicode::toupper(regnal[0]);
    regnal += match.suffix.empty() ? U"" : U"s"; // Christian IX's Palæ: Christian den Niendes Palæ
    // Frederik den IX: the article is written
    if (match.context.before() == U"den" && kRomanCues.names.contains(match.context.before(2))) {
      return regnal;
    }
    // "Arvingerne II": a title's sequel, of I, V and X; but "Christian IV" is a king, and "X", "CV" letters
    auto role = roman_role(match, kRomanCues);
    std::u32string_view tail = match.context.tail();
    if (!tail.empty() && tail[0] == U'"' && n > 1) {
      if (kRomanCues.names.contains(match.context.before())) {
        return U"den " + regnal;
      }
      if (match.text.size() >= 2 && match.text.find_first_not_of(U"IVX") == std::u32string_view::npos) {
        return cardinal(n);
      }
    }
    if (!role) {
      return after_title(match) ? std::optional(cardinal(n) + (match.suffix.empty() ? U"" : U"s")) : std::nullopt;
    }
    switch (*role) {
      case RomanRole::NAME: // Christian den Fjerde
        return U"den " + regnal;
      case RomanRole::AFTER:
        return ordinal(n);
      default:
        return cardinal(n) + (match.suffix.empty() ? U"" : U"s"); // kapitel fire
    }
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    return money(number, match) + closing_dot(match);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return scaled(number, match) + closing_dot(match);
  }

  std::u32string money(const Number& number, const Match& match) const {
    // 249,50 kr.: to hundrede og niogfyrre kroner og halvtreds øre; 2,5 mio. kr.: to komma fem millioner kroner
    const Currency& currency = kCurrencies.at(std::u32string(match.unit));
    if (!match.scale.empty()) {
      return scaled(number, match) + U" " + currency.name.many;
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    bool one = is_one(amount) && amount.fraction.find_first_not_of(U'0') == std::u32string::npos;
    if (amount.fraction.size() != 2 || currency.cents.empty()) {
      return read_number(number, match) + U" " +
             (one && number.fraction.empty() ? currency.name.one : currency.name.many);
    }
    uint64_t cents = parse_value(amount.fraction).value_or(0);
    if (value(amount) == 0 && cents) { // 0,50 kr.: halvtreds øre, but 0,00 kr.: nul kroner
      return (cents == 1 ? U"en" : cardinal(cents)) + U" " + currency.cents;
    }
    Number whole = amount;
    whole.fraction.clear();
    // 1,50 kr.: en krone og halvtreds øre, the crown counted by the whole part
    std::u32string words = read_number(whole, match) + U" " + (is_one(whole) ? currency.name.one : currency.name.many);
    return cents ? words + U" og " + (cents == 1 ? U"en" : cardinal(cents)) + U" " + currency.cents : words;
  }

  std::optional<std::u32string> read_mixed_fraction(const Match& match) const override {
    // 2 1/2 år: to og et halvt år
    auto words = PatternLanguage::read_mixed_fraction(match);
    std::u32string_view half = joiners().half;
    if (words && words->ends_with(half) && kNeuter.contains(match.context.after())) {
      return words->substr(0, words->size() - half.size()) + U" og et halvt";
    }
    return words;
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" procent";
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    // 60s, TV 2s: no seconds, which Danish writes apart (10 s, 10 sek.)
    if (match.unit == U"s" && number.fraction.empty() && !number.grouped && !strings::contains(match.text, U' ')) {
      return glued_s(value(number), match.text);
    }
    const Forms& unit = kUnits.at(std::u32string(match.unit));
    bool one = is_one(number) && number.fraction.empty();
    return read_number(number, match) + U" " + (one ? unit.one : unit.many) + closing_dot(match); // 5 sek. Han
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 78° 9′ 30″: otteoghalvfjerds grader ni minutter tredive sekunder
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      const Forms& forms = kUnits.at(i == 0 ? U"°" : i == 1 ? U"min" : U"s");
      uint64_t n = value(match.numbers[i]);
      // et minut, et sekund: neuter, unlike en grad
      std::u32string amount = n == 1 && kNeuter.contains(forms.one) ? U"et" : cardinal(n);
      words.push_back(amount + U" " + (n == 1 ? forms.one : forms.many));
    }
    return join(words);
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // 90'erne: halvfemserne; 1990'erne: nittenhalvfemserne; 00'erne: nullerne; 80'ernes: firsernes
    uint64_t n = value(match.numbers[0]);
    if (match.suffix == U"s") {
      return glued_s(n, match.text);
    }
    auto words = decade(n);
    return words && match.suffix == U"ernes" ? *words + U"s" : words;
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is "et 0-4-nederlag"
    std::u32string_view head = match.context.head();
    size_t start = head.size() - std::min(from.integer.size(), head.size());
    bool glued = start > 0 && strings::contains(U".,:", head[start - 1]); // 0,1-0,2 and 16.30-18 are no scores
    std::u32string_view tail = match.context.tail();
    std::u32string_view compound = tail.substr(std::min(to.integer.size(), tail.size()));
    auto words = compound.starts_with(U'-') ? first_words(compound.substr(1), 1) : std::vector<std::u32string_view>{};
    std::u32string noun = words.empty() ? U"" : bare_word(words[0]);
    bool sport =
        std::ranges::any_of(kSportWords, [&](const auto& stem) { return !noun.empty() && noun.starts_with(stem); });
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2 && !glued;
    // A falling pair of goals is a score anywhere: på 2-1, med 0-0; but a 7-7 ordning is a range
    bool falling = value(to) < value(from) || (value(from) == 0 && value(to) == 0);
    bool score = is_score(match, kSportWords) || (small && (sport || mentions(match.context, kSportWords) || falling));
    if (score) {
      return joiners().score;
    }
    // mellem 15-19 år: mellem femten og nitten; the match is the hyphen, so the word before the range is before(2)
    return match.context.before(2) == U"mellem" ? U" og " : joiners().range;
  }

private:
  // The dot of kr. or mio. that also ends the sentence, which the amount took with it
  static std::u32string closing_dot(const Match& match) {
    return match.text.ends_with(U'.') && is_sentence_end(match.context.tail(), 0, true) ? U"." : U"";
  }

  // An amount with its scale: tre millioner, en milliard, en komma fem milliarder
  std::u32string scaled(const Number& number, const Match& match) const {
    const Forms& scale = kScales.at(std::u32string(match.scale));
    bool one = is_one(number) && number.fraction.empty();
    return read_number(number, match) + U" " + (one ? scale.one : scale.many);
  }
};
} // namespace

const Language& language() {
  static const Danish language;
  return language;
}

} // namespace verbalis::languages::da
