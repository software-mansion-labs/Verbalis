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
#include <vector>

namespace verbalis::languages::ro {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// How a number agrees with what it counts. One and two (and the numbers ending in them) take the gender of their
// noun: un an, o zi, doi ani, două zile, două kilograme. A number alone counts as masculine (unu, doi); a day before
// its month reads 1 as întâi (întâi iunie), and an hour is feminine but for ora unu.
enum class Form { ALONE = 0, MASCULINE, FEMININE, NEUTER, DAY, HOUR };

Form form_of(Gender gender) {
  return gender == Gender::MASCULINE ? Form::MASCULINE : gender == Gender::FEMININE ? Form::FEMININE : Form::NEUTER;
}

// Whether two is două: before a feminine noun, and a neuter one, whose plural is feminine
bool feminine_plural(Form form) {
  return form == Form::FEMININE || form == Form::NEUTER || form == Form::HOUR;
}

// "de" before the noun from 20 on, unless the last two digits are 01-19: douăzeci de lei, o sută cinci lei
bool takes_de(uint64_t n) {
  return n >= 20 && (n % 100 == 0 || n % 100 >= 20);
}

std::u32string below_hundred(uint64_t n, Form form) {
  if (n == 2) {
    return feminine_plural(form) ? U"două" : U"doi";
  }
  if (n == 12) {
    return feminine_plural(form) ? U"douăsprezece" : U"doisprezece";
  }
  if (n < 20) {
    return std::u32string(kOnes[n]);
  }
  std::u32string tens(kTens[n / 10]);
  return n % 10 ? tens + U" și " + below_hundred(n % 10, form) : tens;
}

std::u32string below_thousand(uint64_t n, Form form) {
  if (n < 100) {
    return below_hundred(n, form);
  }
  std::u32string head = n < 200 ? U"o sută" : below_hundred(n / 100, Form::FEMININE) + U" sute";
  return n % 100 ? head + U" " + below_hundred(n % 100, form) : head;
}

std::u32string count(uint64_t n, const Noun& noun);

// A number with 1 as unu, as inside a larger one: o sută unu, douăzeci și unu de ani
std::u32string whole(uint64_t n, Form form) {
  for (const auto& [scale, noun] : kScaleNouns) {
    if (n >= scale) {
      uint64_t rest = n % scale;
      return count(n / scale, noun) + (rest ? U" " + whole(rest, form) : U"");
    }
  }
  return below_thousand(n, form);
}

std::u32string cardinal(uint64_t n, Form form = Form::ALONE) {
  if (n == 1) {
    switch (form) {
      case Form::MASCULINE:
      case Form::NEUTER:
        return U"un";
      case Form::FEMININE:
        return U"o";
      case Form::DAY:
        return U"întâi";
      default:
        return U"unu";
    }
  }
  return whole(n, form);
}

// A number with the noun it counts: un leu, doi lei, douăzeci de lei, două milioane, o sută cinci lei
std::u32string count(uint64_t n, const Noun& noun) {
  return cardinal(n, form_of(noun.gender)) + (takes_de(n) ? U" de " : U" ") + (n == 1 ? noun.one : noun.many);
}

// al doilea, al treilea, al optulea, al douăzeci și unulea, al o sutălea; after "al", so 1 is întâilea
std::u32string masculine_ordinal(uint64_t n) {
  if (n == 1) {
    return U"întâilea";
  }
  std::u32string words = whole(n, Form::ALONE);
  if (words.ends_with(U"mie")) {
    return words.substr(0, words.size() - 1) + U"ilea"; // o miilea
  }
  char32_t last = words.back();
  bool vowel = last == U'e' || last == U'ă' || last == U'i' || last == U'u';
  return words + (vowel ? U"lea" : U"ulea");
}

// a doua, a treia, a patra, a cincea, a opta, a douăzeci și una, a o suta, a o mia; after "a", so 1 is întâia
std::u32string feminine_ordinal(uint64_t n) {
  if (n == 1) {
    return U"întâia";
  }
  std::u32string words = whole(n, Form::FEMININE);
  auto cut = [&](size_t k, std::u32string_view ending) {
    return words.substr(0, words.size() - k) + std::u32string(ending);
  };
  if (words.ends_with(U"mie") || words.ends_with(U"mii") || words.ends_with(U"sute")) {
    return cut(1, U"a"); // a o mia, a două mia, a două suta
  }
  if (words.ends_with(U"ci")) {
    return cut(1, U"ea"); // a cincea, a douăzecea
  }
  switch (words.back()) {
    case U'ă':
    case U'u':
      return cut(1, U"a"); // a doua, a noua, a o suta, a patra, a douăzeci și una
    case U'i':
    case U'e':
      return words + U"a"; // a treia, a șasea, a zecea
    default:
      return words + U"a"; // a opta
  }
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// A decimal, its integer counted alone (doi virgulă cinci; trei virgulă paisprezece; zero virgulă zero cinci), or in
// the form of its noun when it ends in 2: două virgulă cinci miliarde
std::u32string decimal(const Number& number, Form form = Form::ALONE) {
  std::u32string head =
      number.integer.empty() ? U"zero" : cardinal(value(number), value(number) % 10 == 2 ? form : Form::ALONE);
  const auto& fraction = number.fraction;
  bool whole_fraction = fraction.size() <= 3 && fraction[0] != U'0';
  return head + U" virgulă " + (whole_fraction ? cardinal(parse_value(fraction).value_or(0)) : digits(fraction));
}

// -------------------
// ----- Context -----
// -------------------

// A word as the tables hold it: lowercase, with the comma below of DOOM3 (ș, ț) in place of a cedilla (ş, ţ)
std::u32string normalized(std::u32string_view word) {
  std::u32string out = strings::to_lower(word);
  for (char32_t& c : out) {
    c = c == U'ş' ? U'ș' : c == U'ţ' ? U'ț' : c;
  }
  return out;
}

bool is_month(const std::u32string& word) {
  return std::ranges::find(kMonths, word) != kMonths.end();
}

// The gender of a noun after a number, from the table or, if guess, from its ending: a plural in -e or -uri is
// feminine or neuter (două zile, două locuri), as are -ări, -ăți, -ții, -ii, -iuni (două țări); a singular in -ă is
// feminine (o casă)
std::optional<Gender> gender_of(const std::u32string& word, bool singular, bool guess) {
  if (auto it = kNouns.find(word); it != kNouns.end()) {
    return it->second;
  }
  if (!guess || word.size() < 3 || kStopWords.contains(word) ||
      !std::ranges::all_of(word, [](char32_t c) { return unicode::islower(c); })) {
    return std::nullopt;
  }
  if (singular) {
    return word.ends_with(U'ă') ? std::optional(Gender::FEMININE) : std::nullopt;
  }
  if (word.ends_with(U'e') || word.ends_with(U"uri")) {
    return Gender::NEUTER;
  }
  for (std::u32string_view ending : {U"ări", U"ăți", U"ții", U"ii", U"iuni"}) {
    if (word.ends_with(ending)) {
      return Gender::FEMININE;
    }
  }
  return std::nullopt;
}

// The form of a number by the words around it: the noun it counts (2 zile, 20 de lei, 2-3 zile, 2 sau 3 ani), the
// month of a day (1 iunie), an hour (ora 2), or a noun it names (locul 2)
Form cues_of(const Match& match, uint64_t n) {
  std::u32string previous = normalized(match.context.before());
  if (kHourWords.contains(previous)) {
    return Form::HOUR;
  }
  // A noun with its article names the number after it: locul 2, pilonul 2, Sectorului 2
  if (kNumberedNouns.contains(previous) || previous.ends_with(U"ul") || previous.ends_with(U"lui")) {
    return Form::ALONE;
  }
  // a câștigat cu 2-1 aseară: one after another number, as a score reads it (doi-unu), counts no noun
  std::u32string_view head = match.context.head();
  if (n == 1 && head.size() > 1 && (head.back() == U'-' || head.back() == U':') &&
      unicode::isdigit(head[head.size() - 2])) {
    return Form::ALONE;
  }
  if (is_month(normalized(match.context.after()))) {
    return Form::DAY;
  }
  std::u32string noun;
  for (size_t k = 1; k <= 5 && noun.empty(); ++k) {
    std::u32string word = match.context.after(k);
    if (word.empty()) {
      break;
    }
    bool number = std::ranges::all_of(word, [](char32_t c) { return unicode::isdigit(c) || c == U'.' || c == U','; });
    bool joiner = word == U"–" || word == U"-" || word == U"și" || word == U"sau";
    // Adjectives before a noun agree with it: 2 noi cazuri
    bool adjective = word == U"noi" || word == U"mari" || word == U"mici";
    // 1 counts the noun right after it; a larger number may stand before another one (2-3 zile, 2 sau 3 ani)
    if (word == U"de" || (n != 1 && (number || joiner || adjective))) {
      continue;
    }
    if (!unicode::islower(word[0])) {
      break;
    }
    noun = normalized(word);
  }
  if (noun.empty()) {
    return Form::ALONE;
  }
  // A year counts nothing but a noun of the table: în 2022 echipa
  const Number& number = match.numbers[0];
  bool year = number.integer.size() == 4 && !number.grouped && is_year_value(n) && match.context.after() != U"de";
  auto gender = gender_of(noun, n == 1, !year);
  return gender ? form_of(*gender) : Form::ALONE;
}

// --------------------
// ----- Patterns -----
// --------------------

// '90, ’80 after anii or anilor: a decade (anii nouăzeci); elsewhere '90 is the minute of a match
class DecadePattern final : public Pattern {
public:
  DecadePattern() : Pattern(Kind::DECADE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position + 3 > text.size() || (text[position] != U'\'' && text[position] != U'’')) {
      return std::nullopt;
    }
    size_t end = digits_end(text, position + 1);
    if (end != position + 3 || text[end - 1] != U'0' || !is_clear_after(text, end)) {
      return std::nullopt;
    }
    auto words = last_words(text.substr(0, position), 1);
    if (words.empty() || !kDecadeWords.contains(strings::to_lower(words.back()))) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end}, .numbers = {digits_at(text, position + 1)}};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Romanian final : public PatternLanguage {
public:
  Romanian() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<SecondsPattern>());
    add_pattern(std::make_unique<CoordinatePattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<SuffixPattern>(Kind::ORDINAL, kOrdinalSuffixes));
    add_pattern(std::make_unique<RomanOrdinalPattern>(kOrdinalSuffixes));
    add_pattern(std::make_unique<DecadePattern>());
    add_pattern(std::make_unique<RomanPattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    if (number.fraction == U"00") {
      return cardinal(value(number)); // 43,00: patruzeci și trei
    }
    // 200,000 de militari: a thousands comma, as in English
    if (number.fraction == U"000" && number.decimal_mark == U',' && !number.grouped) {
      uint64_t n = value(number) * 1000;
      return cardinal(n, form_in(match, n));
    }
    if (!number.fraction.empty()) {
      return decimal(number, form_in(match, value(number)));
    }
    // A long number is a code (cod poștal 010011, CNP), unless it is an amount: 15000 de euro
    auto n = parse_value(number.integer);
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE || match.context.after() == U"de";
    if (!n || (is_spoken_digits(number, 5) && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    return cardinal(*n, form_in(match, *n));
  }

  // +961 76 775 503: plus nouă șase unu
  std::u32string read_country_code(std::u32string_view text) const override { return digits(text); }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    const Number& number = match.numbers[0];
    auto n = parse_value(number.integer);
    // 21.06. ending a cut text: a day and its month
    if (n && number.decimal_mark == U'.' && number.fraction.size() == 2 && match.context.tail() == U"." &&
        !kTimeWords.contains(normalized(match.context.before()))) {
      uint64_t month = parse_value(number.fraction).value_or(0);
      if (*n >= 1 && *n <= 31 && month >= 1 && month <= 12) {
        return cardinal(*n, Form::DAY) + U" " + kMonths[month - 1];
      }
    }
    if (!n || !number.fraction.empty()) {
      return read_number(number, match);
    }
    // 112, the number of emergencies: a sunat la 112, unu unu doi
    std::u32string previous = normalized(match.context.before());
    bool emergency = previous == U"la" || previous == U"prin" || previous == U"apelul" || previous == U"urgență";
    if (*n == 112 && emergency && cues_of(match, *n) == Form::ALONE) {
      return digits(number.integer);
    }
    // 100 metri, 11.600 metri pătrați: "de" where the text leaves it out, but not after a year (în 2021 luni)
    std::u32string next = match.context.after();
    bool year = number.integer.size() == 4 && !number.grouped && is_year_value(*n);
    bool noun = !next.empty() && unicode::islower(next[0]) && kNouns.contains(normalized(next));
    return read_number(number, match) + (takes_de(*n) && noun && !year ? U" de" : U"");
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 14.04.2022: paisprezece aprilie două mii douăzeci și doi; 1.12.1918: întâi decembrie
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 4) { // 21/11-18/12: douăzeci și unu noiembrie – optsprezece decembrie
      return cardinal(day, Form::DAY) + U" " + kMonths[month - 1] + joiners().range +
             cardinal(value(numbers[2]), Form::DAY) + U" " + kMonths[value(numbers[3]) - 1];
    }
    if (numbers.size() == 2 && match.separator == U'/') { // 23/09, without a year (see DatePattern)
      return cardinal(day, Form::DAY) + U" " + kMonths[month - 1];
    }
    if (numbers.size() < 3 || day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    return cardinal(day, Form::DAY) + U" " + kMonths[month - 1] + U" " + cardinal(value(numbers[2]));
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
    // Legea nr. 55/2020, OUG 114/2018: numărul cincizeci și cinci din două mii douăzeci
    std::u32string previous = normalized(match.context.before());
    if (match.numbers.size() == 2 && kActWords.contains(previous)) {
      return cardinal(a) + U" din " + cardinal(b);
    }
    // 21/22 mai: two days of one month, one after the other; în noaptea de 25/26 februarie: și
    if (match.numbers.size() == 2 && a >= 1 && a <= 31 && b >= 1 && b <= 31 &&
        is_month(normalized(match.context.after()))) {
      bool night = kNightWords.contains(normalized(match.context.before(2)));
      return cardinal(a, Form::DAY) + (night ? U" și " : U" ") + cardinal(b, Form::DAY);
    }
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }
    // Seasons and school years: 2022/2023, 2023/24
    size_t count_of = match.numbers.size();
    const auto& first = match.numbers[count_of - 2].integer;
    const auto& second = match.numbers[count_of - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    if (years) {
      return cardinal(a) + joiners().range + cardinal(b);
    }
    // 3/5: trei cincimi; 1/10: o zecime; 21/100: douăzeci și unu de sutimi
    if (auto it = kDenominators.find(b); a < b && it != kDenominators.end()) {
      return count(a, it->second);
    }
    return cardinal(a) + U" pe " + cardinal(b); // 50/7: cincizeci pe șapte
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    const auto& numbers = match.numbers;
    std::u32string previous = normalized(match.context.before());
    if (numbers.size() == 3) {
      // ora 14:30:15 is a clock; 2:05:30 a duration: două ore, cinci minute și treizeci de secunde
      uint64_t h = value(numbers[0]), m = value(numbers[1]), s = value(numbers[2]);
      if (m > 59 || s > 59) {
        return std::nullopt;
      }
      std::u32string seconds = s ? U" și " + count(s, kUnits.at(U"s")) : U"";
      if (kHourWords.contains(previous)) {
        return hour(h, m) + seconds;
      }
      std::vector<std::u32string> parts;
      if (h) {
        parts.push_back(count(h, kUnits.at(U"h")));
      }
      if (m) {
        parts.push_back(count(m, kUnits.at(U"min")));
      }
      std::u32string words = join(parts, U", ");
      return words.empty() ? count(s, kUnits.at(U"s")) : words + seconds;
    }
    // 14.30 only after ora or la: otherwise a number (14.300 is grouped), and la 3.50 lei is money
    std::u32string next = match.context.after();
    bool dot = match.separator == U'.';
    if (numbers.size() == 2 && (!fits_clock(match) || (dot && (!kTimeWords.contains(previous) ||
                                                               kCurrencies.contains(next) || kUnits.contains(next))))) {
      return std::nullopt;
    }
    return hour(value(numbers[0]), numbers.size() == 2 ? value(numbers[1]) : 0);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // al 2-lea, al XIX-lea: al doilea; a 2-a, a III-a: a doua
    uint64_t n = value(match.numbers[0]);
    return match.suffix == U"-lea" ? masculine_ordinal(n) : feminine_ordinal(n);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, kRomanCues);
    // Pilonul II, mark II, locul II: a numeral of two letters or more up to XX is the cardinal anywhere else (not XXX)
    std::u32string_view numeral = match.text;
    if (!role && n <= 20 && numeral.size() >= 2 && numeral.find_first_not_of(U"IVX") == std::u32string_view::npos) {
      return cardinal(n);
    }
    if (!role) {
      return std::nullopt;
    }
    switch (*role) {
      case RomanRole::NAME: // Carol I: Carol întâi; Carol II: Carol al doilea; Elisabeta II: Elisabeta a doua
        if (n == 1) {
          return U"întâi";
        }
        return kFeminineNames.contains(match.context.before()) ? U"a " + feminine_ordinal(n) :
                                                                 U"al " + masculine_ordinal(n);
      case RomanRole::BEFORE: // secolul douăzeci, Liga întâi, capitolul trei
        return n == 1 ? U"întâi" : cardinal(n);
      default:
        return std::nullopt;
    }
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    return n ? std::optional(cardinal(n)) : std::nullopt; // anii '90: anii nouăzeci
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // 5 lei, 20 lei: cinci lei, douăzeci de lei; 12,50 lei: doisprezece lei și cincizeci de bani; 5 mil. euro:
    // cinci milioane de euro
    const Noun& currency = kCurrencies.at(std::u32string(match.unit));
    if (!match.scale.empty()) {
      return scaled(number, match) + U" de " + currency.many;
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    auto cent = kCents.find(currency.one);
    auto n = parse_value(amount.integer.empty() ? U"0" : amount.integer);
    if (!n || (!amount.fraction.empty() && (amount.fraction.size() != 2 || cent == kCents.end()))) {
      return read_number(number, match) + U" " + currency.many; // 20,5 CHF: virgulă cinci, as written
    }
    uint64_t cents = parse_value(amount.fraction).value_or(0);
    if (cents == 0) {
      return count(*n, currency);
    }
    std::u32string words = count(cents, cent->second);
    return *n ? count(*n, currency) + U" și " + words : words;
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return scaled(number, match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" la sută"; // doi la sută, douăzeci la sută
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    if (match.unit == U"s" && match.context.tail().starts_with(U'-')) {
      return std::nullopt; // 1844 s-au: the pronoun s- (se) before a verb, not seconds
    }
    std::u32string words = counted(number, match, kUnits.at(std::u32string(match.unit)));
    // 5x: de cinci ori, but o dată
    return match.unit == U"x" && !words.starts_with(U"o ") ? U"de " + words : words;
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 45°30': patruzeci și cinci de grade treizeci de minute
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      words.push_back(count(value(match.numbers[i]), kUnits.at(i == 0 ? U"°" : i == 1 ? U"min" : U"s")));
    }
    return join(words);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // A pair of goals in a text of sport is a score (a câștigat cu 2-1); the word before the range is before(2),
    // since before(1) is its first number
    std::u32string previous = normalized(match.context.before(2));
    std::u32string unit = normalized(match.context.after(2));
    bool time = previous == U"anii" || kTimeNouns.contains(unit) || kNouns.contains(unit) || is_month(unit);
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2 && !time;
    bool score = is_score(match, kSportWords) || (small && (mentions(match.context, kSportWords) || previous == U"cu" ||
                                                            previous == U"scorul" || previous == U"scor"));
    return score ? joiners().score : joiners().range;
  }

private:
  // The form of a number in its match: by its unit, currency, or scale, or by the words around a plain number
  static Form form_in(const Match& match, uint64_t n) {
    switch (match.kind) {
      case Kind::UNIT:
        return form_of(kUnits.at(std::u32string(match.unit)).gender);
      case Kind::MONEY:
        return form_of(match.scale.empty() ? kCurrencies.at(std::u32string(match.unit)).gender :
                                             kScales.at(std::u32string(match.scale)).gender);
      case Kind::SCALE:
        return form_of(kScales.at(std::u32string(match.scale)).gender);
      case Kind::NUMBER:
        return cues_of(match, n);
      default:
        return Form::ALONE;
    }
  }

  // ora două, ora unu, ora paisprezece și treizeci, ora nouă și cinci minute
  static std::u32string hour(uint64_t h, uint64_t m) {
    std::u32string words = cardinal(h, Form::HOUR);
    if (m == 0) {
      return words;
    }
    return words + U" și " + (m < 10 ? count(m, kUnits.at(U"min")) : cardinal(m, Form::NEUTER));
  }

  // A number with a noun: two kilometers, douăzeci de kilometri; a decimal takes no "de" (doi virgulă cinci kilometri)
  std::u32string counted(const Number& number, const Match& match, const Noun& noun) const {
    // 2,00 kg reads as 2 kg: două kilograme, douăzeci de kilograme
    auto n = parse_value(number.integer);
    if (!n || number.fraction.find_first_not_of(U'0') != std::u32string::npos) {
      return read_number(number, match) + U" " + noun.many;
    }
    return count(*n, noun);
  }

  // An amount with its scale: trei milioane, doi virgulă cinci miliarde, douăzeci de mii
  std::u32string scaled(const Number& number, const Match& match) const {
    return counted(number, match, kScales.at(std::u32string(match.scale)));
  }
};
} // namespace

const Language& language() {
  static const Romanian language;
  return language;
}

} // namespace verbalis::languages::ro
