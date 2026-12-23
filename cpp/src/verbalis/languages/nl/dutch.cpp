#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

namespace verbalis::languages::nl {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// The Taalunie spelling: one word up to duizend, a space after it (tweeduizend vierhonderd), and a trema where two
// vowels meet (tweeëntwintig). "een" is the form inside a word; alone, or as the last word of a number (tweeduizend
// één), the number is één (see said).
std::u32string said(uint64_t n);

std::u32string cardinal(uint64_t n) {
  if (n < 20) {
    return std::u32string(kOnes[n]);
  }
  if (n < 100) {
    if (n % 10 == 0) {
      return std::u32string(kTens[n / 10]);
    }
    std::u32string one(kOnes[n % 10]);
    return one + (one.ends_with(U'e') ? U"ën" : U"en") + std::u32string(kTens[n / 10]);
  }
  if (n < 1000) {
    return (n < 200 ? U"" : cardinal(n / 100)) + U"honderd" + (n % 100 ? cardinal(n % 100) : U"");
  }
  if (n < 1000000) {
    return (n < 2000 ? U"" : cardinal(n / 1000)) + U"duizend" + (n % 1000 ? U" " + said(n % 1000) : U"");
  }
  for (auto [scale, name] : {std::tuple{1000000000000000000ULL, U"triljoen"},
                             std::tuple{1000000000000000ULL, U"biljard"}, std::tuple{1000000000000ULL, U"biljoen"},
                             std::tuple{1000000000ULL, U"miljard"}, std::tuple{1000000ULL, U"miljoen"}}) {
    if (n >= scale) {
      uint64_t r = n % scale;
      return cardinal(n / scale) + U" " + name + (r ? U" " + said(r) : U"");
    }
  }
  return U"";
}

// A number said on its own: één, stressed, unlike the article een
std::u32string said(uint64_t n) {
  return n == 1 ? U"één" : cardinal(n);
}

// 1100-1999 in hundreds (negentienhonderdnegenennegentig); later years read like cardinals
std::u32string year(uint64_t n) {
  if (n >= 1100 && n <= 1999) {
    return cardinal(n / 100) + U"honderd" + (n % 100 ? cardinal(n % 100) : U"");
  }
  return said(n);
}

// eerste, derde, achtste, twintigste, honderdeerste, duizendste
std::u32string ordinal(uint64_t n) {
  std::u32string words = cardinal(n);
  uint64_t r = n % 100;
  if (n < 20 || (r > 0 && r < 20)) {
    return words.substr(0, words.size() - kOnes[r].size()) + std::u32string(kOrdinalOnes[r]);
  }
  return words + U"ste";
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// jaren '90, uit '85: a year of two digits after an apostrophe, which is not said; not a quote the next apostrophe
// closes ('10 procent'), nor '80s and '50/60, which SuffixPattern and the ranges read
class ShortYearPattern final : public Pattern {
public:
  ShortYearPattern() : Pattern(Kind::DECADE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t end = position + 3;
    if (text[position] != U'\'' ||
        (position > 0 && !unicode::isspace(text[position - 1]) && text[position - 1] != U'(') ||
        digits_end(text, position + 1) != end ||
        (end < text.size() && (unicode::isword(text[end]) || text[end] == U'\'' || text[end] == U'/'))) {
      return std::nullopt;
    }
    // The next apostrophe, if it closes a word
    size_t next = text.find(U'\'', end);
    if (next != std::u32string_view::npos && (next + 1 == text.size() || !unicode::isword(text[next + 1]))) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DECADE, .span = {position, end}, .numbers = {digits_at(text, position + 1)}};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Dutch final : public PatternLanguage {
public:
  Dutch() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<CoordinatePattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<SuffixPattern>(Kind::ORDINAL, kOrdinalSuffixes));
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<ShortYearPattern>());
    add_pattern(std::make_unique<RomanPattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 3,5: drie komma vijf; 2,1: twee komma één; 1,25: één komma vijfentwintig; 1,05 and longer decimals digit by digit
    if (number.fraction == U"00") {
      return said(value(number)); // 43,00: drieënveertig
    }
    if (!number.fraction.empty()) {
      std::u32string head = number.integer.empty() ? U"nul" : said(value(number));
      const auto& fraction = number.fraction;
      bool whole = fraction.size() <= 2 && fraction[0] != U'0';
      // x.0 next to a name in capitals is a version: Polo GTI 2.0, de 2.0 VTEC; but 4.0 liter
      auto head_words = last_words(match.context.head(), 1), tail_words = first_words(match.context.tail(), 1);
      bool named = (!head_words.empty() && std::ranges::any_of(head_words.back(), unicode::isupper)) ||
                   (!tail_words.empty() && std::ranges::any_of(tail_words.front(), unicode::isupper));
      bool version = number.decimal_mark == U'.' && fraction == U"0" && match.kind == Kind::NUMBER && named;
      return head + (version ? U" punt " : U" komma ") +
             (whole ? said(parse_value(fraction).value_or(0)) : digits(fraction));
    }

    // A long number is a code (postcode 1012, KvK 12345678), unless it is an amount: 18880 euro
    auto n = parse_value(number.integer);
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    // Five digits after a word in lower case, or opening the sentence before one, are a count: zijn 16695 exemplaren,
    // pagina 32197, 16695 exemplaren; not HD 26965
    auto head_words = last_words(match.context.head(), 1);
    std::u32string next = match.context.after();
    bool counted =
        number.integer.size() == 5 && (head_words.empty() ? !next.empty() && unicode::islower(next[0]) :
                                                            std::ranges::all_of(head_words.back(), unicode::islower));
    if (!n || (is_spoken_digits(number, 5) && !((amount || counted) && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    // in 1985, 1985 was: a year; 1500 euro: an amount
    if (number.integer.size() == 4 && !number.grouped && !amount) {
      return year(*n);
    }
    return said(*n);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? said(*n) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 21-03-2024: eenentwintig maart tweeduizend vierentwintig
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 4) { // 21/11-18/12: eenentwintig november tot achttien december
      return said(day) + U" " + kMonths[month - 1] + joiners().range + said(value(numbers[2])) + U" " +
             kMonths[value(numbers[3]) - 1];
    }
    if (numbers.size() == 2 && match.separator == U'/') { // 23/09, without a year (see DatePattern)
      return said(day) + U" " + kMonths[month - 1];
    }
    if (numbers.size() < 3 || day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    return said(day) + U" " + kMonths[month - 1] + U" " + year(value(numbers[2]));
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    std::u32string all;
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
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }
    // jaren 70/80, jaren '50/60: zeventig en tachtig; 2/3 dagen: twee tot drie dagen
    bool decades = match.context.before() == U"jaren" || match.context.before(2) == U"jaren";
    if (decades && a % 10 == 0 && b == a + 10) {
      return cardinal(a) + U" en " + cardinal(b);
    }
    if (b == a + 1 && kTimeNouns.contains(match.context.after())) {
      return said(a) + U" tot " + said(b);
    }

    // Seasons and school years: 2023/24, 2011/2012, 21/22 read as two years
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    if (years || (first.size() == 2 && second.size() == 2 && b == a + 1)) {
      return year(a) + U" " + (second.size() == 2 ? cardinal(b) : year(b));
    }

    // 2/3: twee derde, 1/5: een vijfde; 50/7: vijftig gedeeld door zeven
    if (a < b && b <= 20) {
      return cardinal(a) + U" " + ordinal(b);
    }
    return said(a) + U" gedeeld door " + said(b);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3) {
      return std::nullopt;
    }
    // 14.30 only before uur or after om: otherwise a number (14.300 is grouped)
    bool dot = match.separator == U'.';
    if (match.numbers.size() == 2 &&
        (!fits_clock(match) ||
         (dot && match.suffix.empty() && !kTimeWords.contains(match.context.before()) && !range_to_time(match)))) {
      return std::nullopt;
    }
    // 9.30 tot 10.00 uur, 19.00-21.00 uur: the start of a range says uur only with its minutes
    uint64_t minutes = match.numbers.size() == 2 ? value(match.numbers[1]) : 0;
    if (dot && match.suffix.empty() && minutes == 0 && range_to_time(match)) {
      return said(value(match.numbers[0]));
    }
    // veertien uur dertig, twintig uur
    std::u32string words = said(value(match.numbers[0])) + U" uur";
    if (match.numbers.size() == 2 && value(match.numbers[1]) > 0) {
      words += U" " + cardinal(value(match.numbers[1]));
    }
    return words;
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // S 580e, a model after a code in capitals: S vijfhonderdtachtig e
    auto head = last_words(match.context.head(), 1);
    bool code = !head.empty() && std::ranges::all_of(head.back(), unicode::isupper);
    if (code && match.suffix == U"e") {
      return said(value(match.numbers[0])) + U" e";
    }
    return ordinal(value(match.numbers[0]));
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 69-jarige: negenenzestigjarige; 4-kamerappartement: vierkamerappartement; but 5G-netwerk keeps its hyphen
    const Number& number = match.numbers[0];
    std::u32string words = number.fraction.empty() ? cardinal(value(number)) : read_number(number, match);
    return words + (unicode::islower(match.suffix[0]) ? U"" : U"-") + std::u32string(match.suffix);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, kRomanCues);
    if (!role) {
      return std::nullopt;
    }
    switch (*role) {
      case RomanRole::NAME: { // Willem de Derde, but Willem II is a football club: Willem twee
        if (n == 2 && match.context.before() == U"willem" && match.context.before(2) != U"koning") {
          return said(n);
        }
        std::u32string words = ordinal(n);
        words[0] = unicode::toupper(words[0]);
        return U"de " + words;
      }
      case RomanRole::AFTER: // de XIXe eeuw, de XIX eeuw
        return ordinal(n);
      default:
        return said(n); // hoofdstuk drie
    }
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // € 5,50: vijf euro vijftig; € 0,99: negenennegentig cent; € 2,5 miljoen: twee komma vijf miljoen euro
    std::u32string noun = kCurrencies.at(std::u32string(match.unit));
    if (!match.scale.empty()) {
      return scaled(number, match) + U" " + noun;
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    if (amount.fraction.size() != 2) {
      return read_number(amount, match) + U" " + noun;
    }
    uint64_t cents = parse_value(amount.fraction).value_or(0);
    bool has_cents = noun == U"euro" || noun == U"dollar";
    if (value(amount) == 0 && has_cents) {
      return said(cents) + U" cent";
    }
    std::u32string words = said(value(amount)) + U" " + noun;
    return cents ? words + U" " + cardinal(cents) : words;
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return scaled(number, match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" procent";
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    // 1 4x slot: a code after a number, not "keer"
    std::u32string previous = match.context.before();
    if (match.unit == U"x" && !previous.empty() && std::ranges::all_of(previous, unicode::isdigit)) {
      return std::nullopt;
    }
    // 5 min 3 = 2: the minus of an equation (5 - 3 = 2), not minutes
    std::u32string_view tail = match.context.tail();
    size_t operand = skip_space(tail, 0), end = skip_space(tail, digits_end(tail, operand));
    if (match.unit == U"min" && is_digit_after(tail, operand) && end < tail.size() && tail[end] == U'=') {
      return std::nullopt;
    }
    const Forms& unit = kUnits.at(std::u32string(match.unit));
    bool one = is_one(number) && number.fraction.empty();
    return read_number(number, match) + U" " + (one ? unit.one : unit.many);
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 07°19': zeven graden negentien minuten
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      const Forms& forms = kUnits.at(i == 0 ? U"°" : i == 1 ? U"min" : U"s");
      const Number& number = match.numbers[i];
      uint64_t n = value(number);
      bool whole = number.fraction.empty(); // 46,13": zesenveertig komma dertien seconden
      words.push_back((whole ? said(n) : read_number(number, match)) + U" " +
                      (n == 1 && whole ? forms.one : forms.many));
    }
    return join(words);
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // 60er jaren: zestiger jaren; 1980s, '80s: jaren tachtig; only a round number of tens
    uint64_t n = value(match.numbers[0]);
    if (match.suffix.empty()) {
      return cardinal(n); // jaren '90: negentig
    }
    if (n % 10 != 0 || (match.suffix == U"s" && n % 100 == 0)) {
      return std::nullopt;
    }
    if (match.suffix == U"s") {
      return U"jaren " + cardinal(n % 100);
    }
    return (n < 100 ? cardinal(n) : year(n)) + U"er";
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is "de 2-0"
    // The word before the range is before(2): before(1) is its first number
    std::u32string previous = match.context.before(2);
    // 2-2-gelijkspel, 3-1-overwinning: a word of sport after a hyphen
    static const char compound = 0; // The key of the test of a word of sport after a hyphen
    bool sport_noun = match.context.any_word(&compound, [](std::u32string_view word) {
      size_t hyphen = word.rfind(U'-');
      std::u32string rest = hyphen == std::u32string_view::npos ? U"" : strings::to_lower(word.substr(hyphen + 1));
      return !rest.empty() &&
             std::ranges::any_of(kSportWords, [&](const auto& stem) { return rest.starts_with(stem); });
    });
    // 10-20 jaar, 10-18 februari, jaren 80-90: a span of time, even in a text of sport
    std::u32string unit = strings::to_lower(match.context.after(2));
    bool time = previous == U"jaren" || kTimeNouns.contains(unit) || std::ranges::find(kMonths, unit) != kMonths.end();
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2 && !time;
    bool score = is_score(match, kSportWords) ||
                 (small && (mentions(match.context, kSportWords) || sport_noun || cued(from, to, previous, unit)));
    return score ? joiners().score : joiners().range;
  }

private:
  // voor de 3-0, met 2-1: after de or met, a score, unless a rising pair counts a plural noun: met 2-3 personen, de
  // 10-15 deelnemers
  static bool cued(const Number& from, const Number& to, const std::u32string& previous, const std::u32string& noun) {
    bool falls = value(to) <= value(from);
    bool plural = noun.size() > 2 && (noun.ends_with(U"en") || noun.ends_with(U's'));
    return (previous == U"de" || previous == U"met") && (falls || !plural);
  }

  // 9.30 tot 10.00 uur, 19.00-21.00 uur: a clock time followed by a range to a time in hours
  static bool range_to_time(const Match& match) {
    auto words = first_words(match.context.tail(), 3);
    size_t i = !words.empty() && words[0] == U"tot" ? 1 : 0;
    if (i + 1 >= words.size()) {
      return false;
    }
    std::u32string_view end = words[i];
    if (i == 0 && !end.starts_with(U'-')) {
      return false;
    }
    end.remove_prefix(i == 0 ? 1 : 0);
    size_t dot = end.find(U'.');
    bool clock = dot != std::u32string_view::npos && dot > 0 && end.size() - dot == 3 &&
                 std::ranges::all_of(end.substr(0, dot), unicode::isdigit) &&
                 std::ranges::all_of(end.substr(dot + 1), unicode::isdigit);
    return clock && stripped(words[i + 1]) == U"uur";
  }

  // An amount with its scale: drie miljoen, één komma vijf miljard
  std::u32string scaled(const Number& number, const Match& match) const {
    return read_number(number, match) + U" " + kScales.at(std::u32string(match.scale)).many;
  }
};
} // namespace

const Language& language() {
  static const Dutch language;
  return language;
}

} // namespace verbalis::languages::nl
