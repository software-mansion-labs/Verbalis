#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

namespace verbalis::languages::sv {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// Svenska skrivregler: one word below a million (tvåtusenfemhundra), miljon and miljard as nouns after it
// (två miljoner trehundratusen). The count of a million is en, as before any common noun (en miljon). A hundred or
// a thousand with more after it counts ett (etthundrafemtio, ettusentvåhundra), alone it doesn't (hundra, tusen).
std::u32string cardinal(uint64_t n) {
  if (n < 20) {
    return std::u32string(kOnes[n]);
  }
  if (n < 100) {
    return std::u32string(kTens[n / 10]) + (n % 10 ? std::u32string(kOnes[n % 10]) : U"");
  }
  if (n < 1000) {
    return (n < 200 ? U"" : cardinal(n / 100)) + (n > 100 && n < 200 ? U"etthundra" : U"hundra") +
           (n % 100 ? cardinal(n % 100) : U"");
  }
  if (n < 1000000) {
    return (n < 2000 ? U"" : cardinal(n / 1000)) + (n > 1000 && n < 2000 ? U"ettusen" : U"tusen") +
           (n % 1000 ? cardinal(n % 1000) : U"");
  }
  for (auto [scale, one, many] :
       {std::tuple{1000000000000000000ULL, U"triljon", U"triljoner"},
        std::tuple{1000000000000000ULL, U"biljard", U"biljarder"}, std::tuple{1000000000000ULL, U"biljon", U"biljoner"},
        std::tuple{1000000000ULL, U"miljard", U"miljarder"}, std::tuple{1000000ULL, U"miljon", U"miljoner"}}) {
    if (n >= scale) {
      uint64_t count = n / scale, r = n % scale;
      std::u32string words = count == 1 ? std::u32string(U"en ") + one : cardinal(count) + U" " + many;
      return words + (r ? U" " + cardinal(r) : U"");
    }
  }
  return U"";
}

// A count before a noun: en krona, ett kilo, två kronor
std::u32string counted(const std::u32string& words, std::u32string_view noun) {
  if (words != U"ett") {
    return words;
  }
  return kNeuter.contains(std::u32string(noun)) ? U"ett" : U"en";
}

// 1100-1999 in hundreds (nittonhundraåttiofem); later years read like cardinals (tvåtusentjugofyra)
std::u32string year(uint64_t n) {
  if (n >= 1100 && n <= 1999) {
    return cardinal(n / 100) + U"hundra" + (n % 100 ? cardinal(n % 100) : U"");
  }
  return cardinal(n);
}

// första, tredje, tjugonde, tjugoförsta, hundrade, tusende, miljonte
std::u32string ordinal(uint64_t n) {
  std::u32string words = cardinal(n);
  uint64_t r = n % 100 < 20 ? n % 100 : n % 10;
  if (n < 20 || r > 0) {
    return words.substr(0, words.size() - kOnes[r].size()) + std::u32string(kOrdinalOnes[r]);
  }
  if (words.ends_with(U'o')) {
    return words + U"nde"; // tjugonde
  }
  return words + (words.ends_with(U"on") || words.ends_with(U"rd") ? U"te" : U"de"); // hundrade, tusende, miljonte
}

// The parts of a whole: en tredjedel, tre fjärdedelar, en åttondel
std::u32string part(uint64_t a, uint64_t b) {
  std::u32string name = ordinal(b);
  if (name.ends_with(U"onde")) {
    name.resize(name.size() - 2);
  }
  std::u32string count = cardinal(a);
  return (count == U"ett" ? U"en" : count) + U" " + name + (a == 1 ? U"del" : U"delar");
}

// The name of a number, as of a bus line or a playing card: ettan, tvåan, femman, nian, tjugan
std::u32string named(uint64_t n) {
  std::u32string words = cardinal(n);
  if (words.ends_with(U'a') || words.ends_with(U'o')) {
    words.pop_back();
  } else if (words.ends_with(U'm')) {
    words += U'm';
  }
  return words + U"an";
}

// Whether a number is a day of a month: den 17 maj, den 20 till den 30 april, den 17 och 19, 4-6 september
bool is_day(const Context& context) {
  std::u32string next = context.after();
  // The range reads first: 4 till 6 september, or 4-6 september between scores
  bool scored = next.size() > 1 && (next[0] == U'-' || next[0] == U'–') && unicode::isdigit(next[1]);
  bool joined = (next == U"till" || next == U"och") && unicode::isdigit(context.after(2)[0]);
  if (kMonthWords.contains(strings::to_lower(context.after(scored ? 2 : joined ? 3 : 1)))) {
    return true;
  }
  // den 20, den 17 och 19, but not den 20 bästa, nor är den 9
  bool after_den =
      (context.before() == U"den" && !kCopulas.contains(context.before(2))) ||
      (context.before() == U"och" && unicode::isdigit(context.before(2)[0]) && context.before(3) == U"den");
  return after_den &&
         (next.empty() || !unicode::islower(next[0]) || next == U"till" || next == U"och" || next == U"respektive");
}

// A clock time: 13.00, 9:30
bool is_clock_end(std::u32string_view text) {
  size_t n = text.size();
  return n >= 4 && unicode::isdigit(text[n - 1]) && unicode::isdigit(text[n - 2]) &&
         (text[n - 3] == U'.' || text[n - 3] == U':') && unicode::isdigit(text[n - 4]);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// --------------------
// ----- Patterns -----
// --------------------

// 2.13,81, 12.50,79: a race time, minutes and seconds with their hundredths. Its numbers are the minutes and the
// seconds, with the hundredths as their fraction.
class RaceTimePattern : public Pattern {
public:
  RaceTimePattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,:")) {
      return std::nullopt;
    }
    size_t dot = digits_end(text, position);
    if (dot == position || dot > position + 2 || dot + 1 >= text.size() || text[dot] != U'.' || text[dot + 1] > U'5') {
      return std::nullopt;
    }
    size_t comma = digits_end(text, dot + 1);
    if (comma != dot + 3 || comma >= text.size() || text[comma] != U',') {
      return std::nullopt;
    }
    size_t end = digits_end(text, comma + 1);
    if (end == comma + 1 || end > comma + 3 || !is_clear_after(text, end) || is_digit_after(text, end, U".,:")) {
      return std::nullopt;
    }
    Number seconds = digits_at(text, dot + 1);
    seconds.fraction = text.substr(comma + 1, end - comma - 1);
    seconds.decimal_mark = U',';
    seconds.span.end = end;
    return Match{.kind = Kind::TIME,
                 .span = {position, end},
                 .numbers = {digits_at(text, position), seconds},
                 .separator = U'.'};
  }
};

// 1.42.27: a race time in hours, minutes and seconds. Ordered with the versions it would otherwise be read as (3.8.10),
// so that read_time sees it first; one it leaves is read as a version.
class HoursPattern : public Pattern {
public:
  HoursPattern() : Pattern(Kind::VERSION) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,:") || digits_end(text, position) != position + 1) {
      return std::nullopt;
    }
    std::vector<Number> numbers = {digits_at(text, position)};
    size_t end = position + 1;
    for (int i = 0; i < 2; ++i) {
      if (end + 3 > text.size() || text[end] != U'.' || text[end + 1] > U'5' || digits_end(text, end + 1) != end + 3) {
        return std::nullopt;
      }
      numbers.push_back(digits_at(text, end + 1));
      end += 3;
    }
    if (!is_clear_after(text, end) || is_digit_after(text, end, U".,:")) {
      return std::nullopt;
    }
    return Match{.kind = Kind::TIME, .span = {position, end}, .numbers = numbers, .separator = U'.'};
  }
};

// 25:26 kronor, 1:44 kr: kronor and öre written with a colon. Its number holds the öre as its fraction.
class ColonPricePattern : public Pattern {
public:
  ColonPricePattern() : Pattern(Kind::MONEY) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,:")) {
      return std::nullopt;
    }
    size_t colon = digits_end(text, position);
    if (colon == position || colon >= text.size() || text[colon] != U':' || digits_end(text, colon + 1) != colon + 3) {
      return std::nullopt;
    }
    std::vector<Number> amounts = {price_at(text, position, colon)};
    // 1:02–1:04 kronor: a range of prices, its hyphen already read as till
    size_t end = colon + 3;
    for (std::u32string_view joiner : {U"-", U"–", U" till "}) {
      if (text.substr(end).starts_with(joiner)) {
        size_t from = end + joiner.size(), to = digits_end(text, from);
        if (to > from && to < text.size() && text[to] == U':' && digits_end(text, to + 1) == to + 3) {
          amounts.push_back(price_at(text, from, to));
          end = to + 3;
        }
        break;
      }
    }
    size_t start = skip_space(text, end);
    for (auto currency : keys_at(text, start, kKronor)) {
      if (start > end && is_clear_after(text, start + currency.size())) {
        return Match{
            .kind = Kind::MONEY, .span = {position, start + currency.size()}, .numbers = amounts, .unit = currency};
      }
    }
    return std::nullopt;
  }

private:
  // The kronor before a colon and the öre after it, as the fraction
  static Number price_at(std::u32string_view text, size_t position, size_t colon) {
    Number amount = digits_at(text, position);
    amount.fraction = text.substr(colon + 1, 2);
    amount.decimal_mark = U':';
    amount.span.end = colon + 3;
    return amount;
  }
};

// --------------------
// ----- Language -----
// --------------------

class Swedish final : public PatternLanguage {
public:
  Swedish() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<RaceTimePattern>());
    add_pattern(std::make_unique<HoursPattern>());
    add_pattern(std::make_unique<ColonPricePattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<SuffixPattern>(Kind::ORDINAL, kOrdinalSuffixes));
    add_pattern(std::make_unique<SuffixPattern>(Kind::COMPOUND, kColonSuffixes));
    add_pattern(std::make_unique<RomanPattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 1:02 in 1:02–1:04 kronor: en krona och två öre
    if (number.decimal_mark == U':' && !number.fraction.empty()) {
      uint64_t kronor = value(number), ore = parse_value(number.fraction).value_or(0);
      std::u32string words = counted(cardinal(kronor), U"krona") + (kronor == 1 ? U" krona" : U" kronor");
      return ore ? words + U" och " + cardinal(ore) + U" öre" : words;
    }
    // 3,5: tre komma fem; 1,25: ett komma tjugofem; 1,05 and longer decimals digit by digit
    if (!number.fraction.empty()) {
      std::u32string head = number.integer.empty() ? U"noll" : cardinal(value(number));
      const auto& fraction = number.fraction;
      bool whole = fraction.size() <= 2 && fraction[0] != U'0';
      return head + U" komma " + (whole ? cardinal(parse_value(fraction).value_or(0)) : digits(fraction));
    }

    // A long number is a code (postnummer 11122, orgnr 5560000000), unless it is an amount: 18880 kronor
    auto n = parse_value(number.integer);
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    if (!n || (is_spoken_digits(number, 5) && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    // år 1985, 1985 var: a year; 1500 kronor: an amount
    if (number.integer.size() == 4 && !number.grouped && !amount) {
      return year(*n);
    }
    return cardinal(*n);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    const Number& number = match.numbers[0];
    const Context& context = match.context;
    uint64_t n = value(number);
    bool whole = number.fraction.empty() && number.integer.size() <= 2 && number.integer[0] != U'0';
    if (whole && n >= 1 && n <= 31 && is_day(context)) {
      return ordinal(n);
    }
    // 1177, the health care line: elva sjuttiosju (but år 1177)
    if (number.integer == U"1177" && context.before() != U"år") {
      return U"elva sjuttiosju";
    }
    // STOCKHOLM 20230127: den tjugosjunde januari tvåtusentjugotre
    if (number.integer.size() == 8 && !number.grouped) {
      uint64_t y = n / 10000, m = n / 100 % 100, d = n % 100;
      if (y >= 1900 && y <= 2099 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
        return U"den " + ordinal(d) + U" " + kMonths[m - 1] + U" " + year(y);
      }
    }
    // ringde 112: ett ett två; but ringde 10 gånger counts
    std::u32string counted_word = context.after();
    if (context.before().starts_with(U"ring") && !(!counted_word.empty() && unicode::islower(counted_word[0]))) {
      return digits(number.integer);
    }
    // 1 Tessalonikerbrevet: första
    std::u32string book = context.after();
    if (n >= 1 && n <= 5 && std::ranges::any_of(kBooks, [&](const auto& b) { return book.ends_with(b); })) {
      return ordinal(n);
    }
    // till minst 03, klockan 06, klockan 21 och 06: an hour
    bool hour = context.before() == U"minst" || context.before() == U"till" || context.before() == U"klockan" ||
                (context.before() == U"och" && context.before(3) == U"klockan");
    if (number.integer.size() == 2 && number.integer[0] == U'0' && number.fraction.empty() && hour) {
      return cardinal(n);
    }
    // 1 hund, 1 procent: en; 1 år: ett. Not after a name or a noun which it numbers (Polestar 1, division 1)
    std::u32string next = context.after();
    auto head = last_words(context.head(), 1);
    auto previous = head.empty() ? std::u32string_view() : head.back();
    bool counts = previous.empty() || (unicode::isspace(context.head().back()) && unicode::islower(previous[0]) &&
                                       !kNumbered.contains(std::u32string(previous)));
    if (number.integer == U"1" && number.fraction.empty() && counts && !next.empty() && unicode::islower(next[0]) &&
        !kNotNouns.contains(next)) {
      return counted(U"ett", next);
    }
    return read_number(number, match);
  }

  std::u32string read_code(const Match& match) const override {
    // 1 januari–14 augusti: a range of dates, not a code
    auto parts = code_parts(match.text);
    if (parts.size() == 3 && kMonthWords.contains(strings::to_lower(parts[0])) && unicode::isdigit(parts[2][0]) &&
        kMonthWords.contains(strings::to_lower(match.context.after()))) {
      uint64_t day = parse_value(parts[2]).value_or(0);
      if (day >= 1 && day <= 31) {
        return std::u32string(parts[0]) + joiners().range + ordinal(day);
      }
    }
    return PatternLanguage::read_code(match);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    const Context& context = match.context;
    // covid -19, våren -23, Cheva -37: a year or a model, not a negative number
    auto words = last_words(context.head(), 1);
    auto name = words.empty() ? std::u32string_view() : stripped(words.back());
    bool named = !name.empty() && unicode::isupper(name[0]) && context.after().size() == 2;
    // but a temperature is below zero: I januari -15 grader, Stockholm -10 °C
    std::u32string_view tail = context.tail();
    size_t end = digits_end(tail, 0);
    if (end + 1 < tail.size() && (tail[end] == U',' || tail[end] == U'.') && unicode::isdigit(tail[end + 1])) {
      end = digits_end(tail, end + 1);
    }
    end = skip_space(tail, end);
    bool temperature = (end < tail.size() && tail[end] == U'°') || tail.substr(end).starts_with(U"grader") ||
                       tail.substr(end).starts_with(U"minusgrader");
    if (match.kind == Kind::SIGN && (kYearWords.contains(context.before()) || named) && !temperature) {
      return U"";
    }
    // 25:26 kronor, 1:02 till 1:04 kronor: kronor and öre, read as money
    bool priced = kKronorWords.contains(context.after(2)) ||
                  (context.after(2) == U"till" && kKronorWords.contains(context.after(4)));
    if (match.kind == Kind::SCORE && priced) {
      return std::nullopt;
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 17/5 2024, 2024-05-17: den sjuttonde maj tvåtusentjugofyra
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 4) { // 21/11-18/12: tjugoförsta november till artonde december
      return ordinal(day) + U" " + kMonths[month - 1] + joiners().range + ordinal(value(numbers[2])) + U" " +
             kMonths[value(numbers[3]) - 1];
    }
    bool yearless = numbers.size() == 2 && match.separator == U'/'; // 23/09 (see DatePattern)
    if ((numbers.size() < 3 && !yearless) || day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    std::u32string words =
        (match.context.before() == U"den" ? U"" : U"den ") + ordinal(day) + U" " + kMonths[month - 1];
    return yearless ? words : words + U" " + year(value(numbers[2]));
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 30 000-40 000: the groups of a number, not a phone number
    auto head = match.context.head();
    if (head.size() >= 2 && unicode::isspace(head.back()) && unicode::isdigit(head[head.size() - 2])) {
      return std::nullopt;
    }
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
    // på 1/2, till och med 17/2: a date after a preposition, before punctuation, even where it could be a half
    auto tail = match.context.tail();
    bool closed = tail.empty() || (!unicode::isalnum(tail[0]) && tail[0] != U' ') ||
                  (tail.size() > 1 && tail[0] == U' ' && !unicode::islower(tail[1]));
    bool day_and_month = match.numbers.size() == 2 && a != b && a >= 1 && a <= 31 && b >= 1 && b <= 12;
    // med only as till och med: En ökning med 1/2. is a half
    std::u32string preposition = match.context.before();
    bool dated =
        kDatePrepositions.contains(preposition) && (preposition != U"med" || match.context.before(2) == U"och");
    if (day_and_month && closed && dated) {
      return U"den " + ordinal(a) + U" " + kMonths[b - 1];
    }
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }

    // DN 28/3, den 13/9, (25/1): a day and its month; but LT 8/8 reads as written, and so does Karl XII, 2/3
    auto head = last_words(match.context.head(), 2);
    auto previous = head.empty() ? std::u32string_view() : stripped(head.back());
    bool paper = previous.size() >= 2 && std::ranges::all_of(previous, unicode::isupper) && !roman_value(previous);
    // A date in parentheses after a name or a title: "Så mycket bättre" (21/10), but radio (6/4) reads as written
    auto written = match.context.head();
    bool opened = !written.empty() && written.back() == U'(';
    if (opened && head.size() >= 2) {
      auto raw = head[head.size() - 2];
      auto word = stripped(raw);
      opened = word.empty() || !unicode::islower(word[0]) || raw.back() == U'"' || raw.back() == U'”';
    }
    bool cued = paper || opened || kDateWords.contains(match.context.before());
    // LT 12/12: den tolfte december
    if (match.numbers.size() == 2 && paper && a == b && b >= 1 && b <= 12) {
      return U"den " + ordinal(a) + U" " + kMonths[b - 1];
    }
    if (match.numbers.size() == 2 && cued && a != b && a >= 1 && a <= 31 && b >= 1 && b <= 12) {
      return (match.context.before() == U"den" ? U"" : U"den ") + ordinal(a) + U" " + kMonths[b - 1];
    }
    // ledare 3/9, radio (6/4): with no word to cue it, a date alone before punctuation reads with den; but a half, a
    // third or a quarter is a fraction: 3/4, Han åt 1/4.
    bool simple = a < b && b <= 4;
    if (match.numbers.size() == 2 && closed && !paper && !simple && match.context.before() != U"och" && a != b &&
        a >= 1 && a <= 31 && b >= 1 && b <= 12) {
      return U"den " + ordinal(a) + U" " + kMonths[b - 1];
    }

    // Seasons: 2023/24, 2011/2012 read as two years with till, 23/24 as two numbers; 50/50 as femtio-femtio
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    if (years) {
      return year(a) + U" till " + (second.size() == 2 ? cardinal(b) : year(b));
    }
    if (first.size() == 2 && second.size() == 2 && (b == a + 1 || a == b)) {
      return cardinal(a) + (a == b ? U"-" : U" ") + cardinal(b);
    }

    // 2/3: två tredjedelar, 1/5: en femtedel; 24/7 and the like: tjugofyra delat med sju
    if (a < b && b <= 20 && a > 0) {
      return part(a, b);
    }
    return cardinal(a) + U" delat med " + cardinal(b);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3) {
      return hours(match);
    }
    // 2.13,81: två minuter och tretton komma åttioett sekunder
    const Number& seconds = match.numbers.back();
    if (!seconds.fraction.empty()) {
      return minutes(match.numbers[0], seconds, match);
    }
    // 25:26 kronor: kronor and öre, read as money
    std::u32string next = match.context.after();
    bool priced = kKronorWords.contains(next) || (next == U"till" && kKronorWords.contains(match.context.after(3)));
    if (match.separator == U':' && priced) {
      return std::nullopt;
    }
    // 14.30 only after klockan, vid, till and the like, or before till and another time (13.00-17.30, whose hyphen
    // reads till first): otherwise a number (14.300 is grouped)
    bool cued = kTimeWords.contains(match.context.before()) ||
                (match.context.after() == U"till" && is_clock_end(match.context.after(2)));
    bool dot = match.separator == U'.';
    // 4.21 efter täten: fyra och tjugoett, minutes and seconds behind
    if (dot && !cued && match.numbers.size() == 2 && (next == U"efter" || next == U"före" || next == U"bakom") &&
        match.numbers[1].integer[0] < U'6') {
      return cardinal(value(match.numbers[0])) + U" och " + cardinal(value(match.numbers[1]));
    }
    // mål 18.59, 1.53 in i förlängningen, 7.56 per match: minutes and seconds of play in a text of sport
    bool played = match.numbers.size() == 2 && match.numbers[0].integer[0] != U'0' &&
                  match.numbers[1].integer != U"00" && match.numbers[1].integer[0] < U'6';
    if (dot && !cued && played && mentions(match.context, kSportWords)) {
      return minutes(match.numbers[0], match.numbers[1], match);
    }
    // börjar 13.45: a clock time, with two digits for the hour
    bool clock = dot && match.numbers.size() == 2 && match.numbers[0].integer.size() == 2;
    if (match.numbers.size() == 2 && (!fits_clock(match) || (dot && match.suffix.empty() && !cued && !clock))) {
      return std::nullopt;
    }
    // vid klockan fjorton och trettio, nio och fem, tjugo; but vid fjorton trettio-tiden, nio noll fem-tiden, and
    // klockan tio till tolv och trettio
    auto tail = match.context.tail();
    bool around = !match.suffix.empty() || (tail.size() > 1 && tail[0] == U'-' && unicode::isalpha(tail[1]));
    std::u32string before = match.context.before();
    bool said = before == U"klockan" || before == U"till" || before == U"och";
    std::u32string words = (dot && !around && !said ? U"klockan " : U"") + cardinal(value(match.numbers[0]));
    if (match.numbers.size() == 2) {
      uint64_t minutes = value(match.numbers[1]);
      if (minutes > 0) {
        words += (!around ? U" och " : minutes < 10 ? U" noll " : U" ") + cardinal(minutes);
      }
    }
    return words;
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    return ordinal(value(match.numbers[0]));
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 30-åring: trettioåring; 1990-talet: nittonhundranittiotalet; but 5G-nätet keeps its hyphen
    const Number& number = match.numbers[0];
    if (match.suffix == U":s") {
      return cardinal(value(number)) + U"s"; // Teater 23:s: tjugotres
    }
    if (match.suffix.starts_with(U':')) {
      return named(value(number)) + std::u32string(match.suffix.substr(3)); // 21:an, 21:ans: tjugoettan, tjugoettans
    }
    std::u32string words = !number.fraction.empty()         ? read_number(number, match) :
                           match.suffix.starts_with(U"tal") ? year(value(number)) :
                                                              cardinal(value(number));
    if (!unicode::islower(match.suffix[0])) {
      return words + U"-" + std::u32string(match.suffix);
    }
    // 21-tiden: tjugoettiden, never three of a letter in a row
    bool tripled = words.size() >= 2 && words.back() == match.suffix[0] && words[words.size() - 2] == match.suffix[0];
    return words + std::u32string(match.suffix.substr(tripled ? 1 : 0));
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, kRomanCues);
    if (!role) {
      // ÖSS II, SC Freiburg II, Helldivers II: a second team or a sequel after its name
      auto words = last_words(match.context.head(), 1);
      auto previous = words.empty() ? std::u32string_view() : stripped(words.back());
      if ((match.text == U"II" || match.text == U"III") && !previous.empty() && unicode::isupper(previous[0])) {
        return cardinal(n);
      }
      return std::nullopt;
    }
    switch (*role) {
      case RomanRole::
          NAME: { // Karl den tolfte; a king's first and second end in e: Gustav den andre, Kristina den första
        std::u32string words = ordinal(n);
        if (!kQueens.contains(match.context.before()) && (words.ends_with(U"första") || words.ends_with(U"andra"))) {
          words.back() = U'e';
        }
        return U"den " + words;
      }
      case RomanRole::AFTER:
        return ordinal(n);
      default:
        return cardinal(n); // kapitel tre
    }
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // 249,50 kr: tvåhundrafyrtionio kronor och femtio öre; 0,50 kr: femtio öre; 2,5 miljoner kronor: två komma fem
    // miljoner kronor
    const Forms& noun = kCurrencies.at(std::u32string(match.unit));
    if (!match.scale.empty()) {
      return scaled(number, match) + U" " + noun.many;
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    auto cent = kCents.find(noun.many);
    if (amount.fraction.size() != 2 || cent == kCents.end()) {
      return with_noun(number, match, noun); // 2,5 MSEK: två komma fem miljoner kronor
    }
    uint64_t cents = parse_value(amount.fraction).value_or(0);
    if (value(amount) == 0) {
      return cardinal(cents) + U" " + cent->second;
    }
    amount.fraction.clear();
    std::u32string words = with_noun(amount, match, noun);
    if (!cents) {
      return words;
    }
    return words + U" och " + cardinal(cents) + U" " + cent->second;
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return scaled(number, match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return counted(read_number(number, match), U"procent") + U" procent";
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    return with_noun(number, match, kUnits.at(std::u32string(match.unit)));
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // till 17.05-18.00: a range of clock times, never a score
    if (is_clock_end(match.context.head())) {
      return joiners().range;
    }
    // (753372-176800): two codes read digit by digit, joined by a hyphen, not a range
    if (from.integer.size() >= 5 && to.integer.size() >= 5 && is_spoken_digits(from, 5) && is_spoken_digits(to, 5)) {
      return U" bindestreck ";
    }
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is one before a hyphen
    // and a noun: 5-0-segern
    std::u32string next = match.context.after();
    size_t dash = next.find_first_of(U"-–");
    bool compound = dash != std::u32string::npos && dash + 1 < next.size() && unicode::isalpha(next[dash + 1]);
    // The match is the hyphen alone: before(2) is the word before the range, after(2) the word after it. 2-0 mot
    // Fagersanna, vann med 5-0., det blev 2-0 i paus
    const Context& context = match.context;
    std::u32string following = context.after(2);
    bool scored =
        following == U"mot" ||
        (kScoreVerbs.contains(context.before(2)) && (following.empty() || kAfterScores.contains(following))) ||
        following == U"i";
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2;
    bool score = is_score(match, kSportWords) || (small && (compound || scored || mentions(context, kSportWords)));
    // Pairs of small numbers in parentheses read with mot, every pair of a list alike: (1–2), ett mot två; (2–0, 0–1),
    // två mot noll, noll mot ett
    auto opened = context.head();
    size_t open = opened.find_last_of(U'(');
    // and only where the pair closes the parentheses or the list: (10-15 minuter) is a range
    std::u32string_view rest = context.tail().substr(std::min(to.integer.size(), context.tail().size()));
    bool listed = open != std::u32string_view::npos &&
                  opened.find_first_not_of(U"0123456789 ,-–", open + 1) == std::u32string_view::npos &&
                  (rest.starts_with(U')') || rest.starts_with(U','));
    // but the half-time or period scores after a final score read as it does: 1–7 (0–3), ett-sju (noll-tre)
    size_t last = listed && open > 0 ? opened.find_last_not_of(U' ', open - 1) : std::u32string_view::npos;
    if (small && listed && last != std::u32string_view::npos && unicode::isdigit(opened[last])) {
      return joiners().score;
    }
    if (small && listed) {
      return U" mot ";
    }
    // Basketball scores read with mot: 85–65, åttiofem mot sextiofem
    if (mentions(context, kBasket)) {
      return U" mot ";
    }
    return score ? joiners().score : joiners().range;
  }

private:
  // rekordtiden 3.28.18, i mål på 1.42.27: tre timmar tjugoåtta minuter och arton sekunder, the time of a race
  static std::optional<std::u32string> hours(const Match& match) {
    std::u32string before = match.context.before();
    if (match.separator != U'.' || match.numbers[0].integer == U"0" ||
        !(before.ends_with(U"tiden") || before.ends_with(U"rekordet") || mentions(match.context, kSportWords))) {
      return std::nullopt;
    }
    uint64_t h = value(match.numbers[0]), m = value(match.numbers[1]), s = value(match.numbers[2]);
    return counted(cardinal(h), U"timme") + (h == 1 ? U" timme " : U" timmar ") + counted(cardinal(m), U"minut") +
           (m == 1 ? U" minut och " : U" minuter och ") + counted(cardinal(s), U"sekund") +
           (s == 1 ? U" sekund" : U" sekunder");
  }

  // Minutes and seconds: två minuter och tretton komma åttioett sekunder, en minut och åtta sekunder
  std::u32string minutes(const Number& whole, const Number& seconds, const Match& match) const {
    Number second = seconds;
    if (second.integer.size() > 1 && second.integer[0] == U'0') {
      second.integer.erase(0, 1); // 1.08,13: åtta
    }
    std::u32string words = with_noun(whole, match, {U"minut", U"minuter"});
    return words + U" och " + with_noun(second, match, {U"sekund", U"sekunder"}); // 18.01: en sekund
  }

  // An amount with its noun: en kilometer, ett kilo, tre komma fem kilo
  std::u32string with_noun(const Number& number, const Match& match, const Forms& noun) const {
    std::u32string words = read_number(number, match);
    // 1,1 miljarder: en komma en miljarder, 0,1 °C: noll komma en grad Celsius, a decimal ending in one says en
    // before a common noun, with a scale in the plural
    if (!number.fraction.empty() && words.ends_with(U" ett") && !kNeuter.contains(noun.one)) {
      if (words.starts_with(U"ett ")) {
        words.replace(0, 3, U"en");
      }
      words.replace(words.size() - 3, 3, U"en");
      bool scale = kScales.contains(std::u32string(noun.one.substr(0, noun.one.find(U' '))));
      return words + U" " + (scale ? noun.many : noun.one);
    }
    bool one = is_one(number) && number.fraction.empty();
    return (one ? counted(words, noun.one) : words) + U" " + (one ? noun.one : noun.many);
  }

  // An amount with its scale: tre miljoner, en komma fem miljarder, en miljon
  std::u32string scaled(const Number& number, const Match& match) const {
    return with_noun(number, match, kScales.at(std::u32string(match.scale)));
  }
};
} // namespace

const Language& language() {
  static const Swedish language;
  return language;
}

} // namespace verbalis::languages::sv
