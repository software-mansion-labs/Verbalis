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

namespace verbalis::languages::nb {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// Språkrådet's spelling: one word below a hundred (tjueen), hundre and tusen apart (to hundre, tre tusen), and "og"
// before the last part below a hundred (to hundre og tre, tusen og fem). A hundred at the start of a number drops its
// "ett" (hundre); inside one, it keeps it (to tusen ett hundre, sju millioner ett hundre tusen). A thousand keeps it
// always (ett tusen fem hundre). One million is
// stressed: én million, as is one before a decimal comma (én komma fem).
std::u32string cardinal(uint64_t n, bool leading = true) {
  if (n < 20) {
    return std::u32string(kOnes[n]);
  }
  if (n < 100) {
    return std::u32string(kTens[n / 10]) + (n % 10 ? std::u32string(kOnes[n % 10]) : U"");
  }
  // The rest of a number after its head: "og" before a part below a hundred
  auto rest = [](uint64_t r) { return r == 0 ? U"" : (r < 100 ? U" og " : U" ") + cardinal(r, false); };
  if (n < 1000) {
    std::u32string head = n >= 200 ? cardinal(n / 100) + U" hundre" : (leading ? U"hundre" : U"ett hundre");
    return head + rest(n % 100);
  }
  if (n < 1000000) {
    std::u32string head = n >= 2000 ? cardinal(n / 1000, leading) + U" tusen" : U"ett tusen";
    return head + rest(n % 1000);
  }
  for (auto [scale, one, many] :
       {std::tuple{1000000000000000000ULL, U"trillion", U"trillioner"},
        std::tuple{1000000000000000ULL, U"billiard", U"billiarder"},
        std::tuple{1000000000000ULL, U"billion", U"billioner"}, std::tuple{1000000000ULL, U"milliard", U"milliarder"},
        std::tuple{1000000ULL, U"million", U"millioner"}}) {
    if (n >= scale) {
      uint64_t count = n / scale;
      return (count == 1 ? std::u32string(U"én ") + one : cardinal(count, leading) + U" " + many) + rest(n % scale);
    }
  }
  return U"";
}

// 1100-1999 in hundreds, as said: nittenåttifem, nittenhundre, nitten hundre og fem, and before 1900 atten hundre og
// nittifire. A decade keeps the short form (attennittitallet), as does a clock time. Later years read like cardinals
// (to tusen og nitten), which news readers say as often as tjuenitten and which need no rule for 2000-2009.
std::u32string year(uint64_t n, bool short_form = false) {
  if (n >= 1100 && n <= 1999) {
    uint64_t r = n % 100;
    std::u32string century = cardinal(n / 100);
    if (r == 0) {
      return century + U"hundre";
    }
    return r < 10 || (n < 1900 && !short_form) ? century + U" hundre og " + cardinal(r) : century + cardinal(r);
  }
  return cardinal(n);
}

// første, tredje, tjuende, tjueførste, hundre og andre, hundrede, tusende, millionte
std::u32string ordinal(uint64_t n) {
  std::u32string words = cardinal(n);
  uint64_t r = n % 100;
  if (r == 0 && n > 0) {
    if (words.ends_with(U"hundre") || words.ends_with(U"tusen")) {
      return words + U"de";
    }
    return (words.ends_with(U"er") ? words.substr(0, words.size() - 2) : words) + U"te";
  }
  if (r >= 20 && r % 10 == 0) {
    return words + (words.ends_with(U'e') ? U"nde" : U"ende"); // tjuende, trettiende
  }
  uint64_t last = r < 20 ? r : r % 10;
  return words.substr(0, words.size() - kOnes[last].size()) + std::u32string(kOrdinalOnes[last]);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// A clock time: klokka ett, fjorten tretti, åtte null fem, tjue
std::u32string clock(uint64_t hours, uint64_t minutes) {
  std::u32string words = hours == 1 ? U"ett" : cardinal(hours);
  return minutes == 0 ? words : words + (minutes < 10 ? U" null " : U" ") + cardinal(minutes);
}

// Words with the dot ending a match (26.02., 50 kr.) again when it also closes a sentence: before a capital or the end
std::u32string closed(std::u32string words, const Match& match) {
  auto next = first_words(match.context.tail(), 1);
  return match.text.ends_with(U'.') && (next.empty() || unicode::isupper(next[0][0])) ? words + U"." : words;
}

// A number as the first part of a compound: 25-åringen, tjuefemåringen; 1990-tallet, nittennittitallet; 1000-meter,
// tusenmeter
std::u32string joined(std::u32string words) {
  if (words.starts_with(U"ett tusen")) {
    words.erase(0, 4);
  }
  std::erase(words, U' ');
  return words;
}

// --------------------
// ----- Patterns -----
// --------------------

// 3.-plass, 10.trinn, 2.november: an ordinal whose dot a hyphen or a word follows without a space
class JoinedOrdinalPattern : public Pattern {
public:
  JoinedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || dot == position || dot - position > 3 || dot + 1 >= text.size() ||
        text[dot] != U'.' || (text[dot + 1] != U'-' && !unicode::islower(text[dot + 1]))) {
      return std::nullopt;
    }
    size_t end = text[dot + 1] == U'-' ? dot + 2 : dot + 1;
    Match found;
    found.kind = Kind::ORDINAL;
    found.span = {position, end};
    found.numbers = {digits_at(text, position)};
    found.suffix = text.substr(dot, end - dot);
    return found;
  }
};

// --------------------
// ----- Language -----
// --------------------

class Norwegian final : public PatternLanguage {
public:
  Norwegian() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat)); // 23/09: without a closing slash
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<CoordinatePattern>(keys_of(kCompass)));
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<PrefixedMoneyPattern>(kNotation, kPrefixCurrencies));
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>());
    add_pattern(std::make_unique<JoinedOrdinalPattern>());
    add_pattern(std::make_unique<RomanPattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 3,5: tre komma fem; 1,25: én komma tjuefem; 1,05 and longer decimals digit by digit
    if (!number.fraction.empty()) {
      std::u32string head = number.integer.empty() ? U"null" : (value(number) == 1 ? U"én" : cardinal(value(number)));
      const auto& fraction = number.fraction;
      bool whole = fraction.size() <= 2 && fraction[0] != U'0';
      return head + U" komma " + (whole ? cardinal(parse_value(fraction).value_or(0)) : digits(fraction));
    }

    auto n = parse_value(number.integer);
    size_t size = number.integer.size();
    // klokka 1800, klokken 07, klokka 1, kl 00: hours and minutes; atten, sju, ett, null
    uint64_t hours = size == 4 ? n.value_or(0) / 100 : n.value_or(0), minutes = size == 4 ? n.value_or(0) % 100 : 0;
    bool clock_time = n && match.kind == Kind::NUMBER && size != 3 && size <= 4 &&
                      kClockWords.contains(match.context.before()) && hours <= 24 && minutes < 60;
    if (clock_time) {
      return clock(hours, minutes);
    }

    // 1924-27, 1903-05: the end of a range of years, said in full (nitten hundre og fem). The range's joiner is
    // already in the text: 1924 til 27
    std::u32string_view head = match.context.head();
    size_t start = head.size() - std::min(head.size(), joiners().range.size() + 4);
    if (n && size == 2 && match.kind == Kind::NUMBER && head.ends_with(joiners().range) &&
        digits_end(head, start) == start + 4 && is_clear_before(head, start, U".,")) {
      uint64_t from = parse_value(head.substr(start, 4)).value_or(0);
      if (is_year_value(from, 1100, 2099) && *n > from % 100) {
        return year(from / 100 * 100 + *n);
      }
    }

    // ISBN 82-03-22114-9: åtte to-null tre-to to en en fire-ni; a group of two digits or more digit by digit
    size_t run = head.size();
    while (run > 0 && (unicode::isdigit(head[run - 1]) || head[run - 1] == U'-')) {
      run--;
    }
    if (size >= 2 && match.kind == Kind::NUMBER && head.substr(0, run).ends_with(U"ISBN ")) {
      return digits(number.integer);
    }

    // A long number is a code (kontonummer 12345678, Vinter-OL 20185), unless it is an amount; but five digits after
    // a word in lowercase count: 13300 mennesker
    // and so do five digits before one, even after a capitalized first word: Over 13300 mennesker
    auto preceding = last_words(head, 1);
    bool named = !preceding.empty() && std::ranges::any_of(preceding.back(), unicode::isupper);
    std::u32string next = match.context.after();
    bool counting = size == 5 && !next.empty() && unicode::islower(next[0]);
    bool code = is_spoken_digits(number, 5) && (size >= 6 || (named && !counting) || number.integer[0] == U'0');
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    if (!n || (code && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    // Rema 1000: a name says tusen
    if (*n == 1000 && named && match.kind != Kind::MONEY) {
      return U"tusen";
    }
    // i 1985, 1985 var: a year; 1500 kroner: an amount
    // 1843 after i, fra, ca., or alone in parentheses: atten hundre og førtitre; but "pressekonferanse 1330" may be a
    // time, trettentretti
    if (size == 4 && !number.grouped && !amount) {
      std::u32string before = match.context.before();
      bool enclosed = head.ends_with(U'(') && match.context.tail().starts_with(U')');
      bool clock = *n % 100 < 60 && !kYearWords.contains(before) && !enclosed;
      bool label = kSlashWords.contains(before) || before.ends_with(U"nummer"); // bnr: 1586, femtenåttiseks
      // 1254 deltakere, med 1680 innbyggere: a count before a plural noun, but not a year (mai 1865 stryker)
      std::u32string after = match.context.after();
      bool count = match.kind == Kind::NUMBER && *n % 100 != 0 && (before == U"og" || !kYearWords.contains(before)) &&
                   std::ranges::find(kMonths, before) == kMonths.end() && after.size() >= 5 &&
                   unicode::islower(after[0]) && (after.ends_with(U"er") || after.ends_with(U"ere"));
      if (count) {
        return cardinal(*n);
      }
      return year(*n, match.kind == Kind::COMPOUND || match.kind == Kind::DECADE || clock || label);
    }
    // 1 år: ett år
    if (*n == 1 && match.kind == Kind::NUMBER && kNeuterNouns.contains(match.context.after())) {
      return U"ett";
    }
    // fikk 1, linje 1, -1: a one said alone is stressed; not in a score or a range (2-1, 1-3, 2 1), nor in a name
    // (Ligue 1)
    std::u32string_view tail = match.context.tail();
    bool alone = !head.ends_with(U'-') && !head.ends_with(U'–') && !tail.starts_with(U'-') && !tail.starts_with(U'–') &&
                 !head.ends_with(joiners().range) && !tail.starts_with(joiners().range) &&
                 (preceding.empty() || !unicode::isdigit(preceding.back().back()));
    if (*n == 1 && match.kind == Kind::NUMBER && number.integer == U"1" && alone && !named) {
      return U"én";
    }
    return cardinal(*n);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    // Rema 1000s: a name's thousand is tusen
    auto n = code_value(text, 4);
    return n ? (*n == 1000 ? U"tusen" : cardinal(*n)) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 17.05.2024: syttende mai to tusen og tjuefire; 26.02.: tjuesjette februar; but 6-4-10 is a score
    const auto& numbers = match.numbers;
    if (numbers.size() == 4) { // 21/11-18/12 is left to the slashes
      return std::nullopt;
    }
    if (numbers.size() == 3 && match.separator != U'.' && numbers[2].span.end - numbers[2].span.begin == 2) {
      return std::nullopt;
    }
    std::u32string words = ordinal(value(numbers[0])) + U" " + kMonths[value(numbers[1]) - 1];
    if (numbers.size() == 3) {
      return words + U" " + year(value(numbers[2]));
    }
    // klokka 10.11.: a time
    if (fits_clock(match) && kTimeWords.contains(match.context.before())) {
      return std::nullopt;
    }
    return closed(words, match);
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
    // tirsdag 6/11, den 21/10, (28/8), 20/4 2018: a date
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    bool enclosed = head.ends_with(U'(') && tail.starts_with(U')') && a > 12;
    bool dated = kWeekdays.contains(match.context.before()) || match.context.before() == U"den" || enclosed ||
                 (tail.size() >= 5 && tail[0] == U' ' && digits_end(tail, 1) == 5 && is_clear_after(tail, 5));
    if (match.numbers.size() == 2 && dated && a >= 1 && a <= 31 && b >= 1 && b <= 12) {
      return ordinal(a) + U" " + kMonths[b - 1];
    }
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }

    // Seasons: 2018/19, 2011/2012 read as a range of years
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    if (years) {
      return year(a) + U" til " + year(a + 1);
    }
    // 88/89, 96/97: a season in two digits, åttiåtte til åttini
    if (count == 2 && first.size() == 2 && second.size() == 2 && b == (a + 1) % 100) {
      return cardinal(a) + U" til " + cardinal(b);
    }

    // fikk 5/5, gav spillet 10/10, med 8/10: a rating, fem av fem; but med 1/10 av is a fraction
    bool rated = kRatingWords.contains(match.context.before()) || kRatingWords.contains(match.context.before(2));
    if (count == 2 && a <= b && (b == 5 || b == 6 || b == 10) && rated && match.context.after() != U"av") {
      return cardinal(a) + U" av " + cardinal(b);
    }
    // 49/51: a split of a hundred, førtini femtien
    if (count == 2 && a + b == 100) {
      return cardinal(a) + U" " + cardinal(b);
    }
    // sak 6/15, gnr 26/51: numbered, seks skråstrek femten
    if (kSlashWords.contains(match.context.before())) {
      return cardinal(a) + U" skråstrek " + cardinal(b);
    }
    // 2/3: to tredjedeler, 1/5: en femtedel, 1/50: en femtiendedel; 83/142: åttitre skråstrek hundre og førtito
    if (a < b && b > 2 && (b <= 20 || (a == 1 && b % 10 == 0 && b < 100))) {
      return cardinal(a) + U" " + ordinal(b) + (a == 1 ? U"del" : U"deler");
    }
    return cardinal(a) + U" skråstrek " + cardinal(b);
  }

  std::optional<std::u32string> read_mixed_fraction(const Match& match) const override {
    // 1 1/2 år: halvannet år; 1 1/2 time: halvannen time
    bool one_and_a_half = match.numbers.size() == 3 && value(match.numbers[0]) == 1 && !match.text.starts_with(U'-') &&
                          fraction_of(match) == std::pair<uint64_t, uint64_t>{1, 2};
    if (one_and_a_half) {
      return kNeuterNouns.contains(match.context.after()) ? U"halvannet" : U"halvannen";
    }
    return PatternLanguage::read_mixed_fraction(match);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3) {
      return std::nullopt;
    }
    // 14.30 and 08.00 are times, as is 8.30 after klokka, fra, or the like; but 22.46 minutter is a duration
    if (match.numbers.size() == 2 && match.separator == U'.') {
      bool hours = match.numbers[0].integer.size() == 2 || kTimeWords.contains(match.context.before());
      if (!hours || kDurationWords.contains(match.context.after())) {
        return std::nullopt;
      }
    }
    if (!fits_clock(match)) {
      return std::nullopt;
    }
    return clock(value(match.numbers[0]), match.numbers.size() == 2 ? value(match.numbers[1]) : 0);
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 86°34'N: åttiseks grader trettifire minutter nord
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      const Forms& unit = kUnits.at(i == 0 ? U"°" : i == 1 ? U"min" : U"sek");
      // 46,13": førtiseks komma en tre sekunder, the decimal kept
      const Number& number = match.numbers[i];
      bool one = is_one(number) && number.fraction.empty();
      // (a whole number as a cardinal: 80°05', åtti grader fem minutter)
      std::u32string amount = number.fraction.empty() ? cardinal(value(number)) : read_number(number, match);
      words.push_back(amount + U" " + (one ? unit.one : unit.many));
    }
    if (!match.suffix.empty()) {
      words.push_back(kCompass.at(std::u32string(match.suffix)));
    }
    return join(words);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // 3.-plass, 10.trinn: tredje plass, tiende trinn; 12.- til: tolvte til
    std::u32string_view tail = match.context.tail();
    bool glued = !tail.empty() && unicode::isalpha(tail[0]);
    // but 15.mai stays as written, unless a year follows: 18.november 1962, attende november
    auto month = std::ranges::find_if(kMonths, [&](const auto& name) { return tail.starts_with(name); });
    if (glued && month != kMonths.end()) {
      size_t year = month->size() + 1;
      bool dated = tail.size() > year && tail[year - 1] == U' ' && digits_end(tail, year) == year + 4 &&
                   is_clear_after(tail, year + 4);
      if (!dated) {
        return std::nullopt;
      }
    }
    if (match.suffix == U".-" || glued) {
      return ordinal(value(match.numbers[0])) + (glued ? U" " : U"");
    }
    // "i 2019. Det", "klokka 15. Bussen": a sentence end, not an ordinal; "17. mai", "3. plass", "den 165. Rørosmartnan"
    // are
    auto words = first_words(tail, 1);
    std::u32string_view next = words.empty() ? U"" : words[0];
    bool article = kArticles.contains(match.context.before());
    if (next.empty() || !unicode::isalpha(next[0]) || (!unicode::islower(next[0]) && !article) ||
        (match.numbers[0].integer.size() > 3 && !article) || kClockWords.contains(match.context.before())) {
      // but den 1000. kunden: tusende
      return std::nullopt;
    }
    return value(match.numbers[0]) == 1000 ? U"tusende" : ordinal(value(match.numbers[0])); // den 1000. kunden
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // '70s, 90's, 1950s-tallet: syttitallet, nittitallet, nittenfemtitallet; but Rema 1000s is a genitive
    uint64_t n = value(match.numbers[0]);
    size_t size = match.numbers[0].integer.size();
    if (n % 10 != 0 || n == 0 || (size != 2 && size != 4) ||
        (match.suffix == U"s" && !strings::contains(match.text, U'\''))) {
      return std::nullopt;
    }
    return joined(size == 2 ? cardinal(n) : year(n, true)) + U"tallet";
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 25-åringen: tjuefemåringen; 1990-tallet: nittennittitallet; but 5G-nettet keeps its hyphen
    const Number& number = match.numbers[0];
    // i 19.30-tiden: i nitten tretti-tiden
    bool time = number.decimal_mark == U'.' && number.fraction.size() == 2 && value(number) <= 24 &&
                parse_value(number.fraction).value_or(60) < 60 && match.suffix.starts_with(U"tid");
    if (time) {
      return clock(value(number), parse_value(number.fraction).value_or(0)) + U"-" + std::u32string(match.suffix);
    }
    // 09-tiden: nitiden; 0830-tiden: åtte tretti-tiden
    if (match.suffix.starts_with(U"tid") && number.fraction.empty() && number.integer.size() == 2 &&
        value(number) <= 24) {
      return cardinal(value(number)) + std::u32string(match.suffix);
    }
    if (match.suffix.starts_with(U"tid") && number.fraction.empty() && number.integer.size() == 4 &&
        value(number) / 100 <= 24 && value(number) % 100 < 60) {
      return clock(value(number) / 100, value(number) % 100) + U"-" + std::u32string(match.suffix);
    }
    std::u32string words = read_number(number, match);
    if (!unicode::islower(match.suffix[0])) {
      return words + U"-" + std::u32string(match.suffix);
    }
    return joined(words) + std::u32string(match.suffix);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, kRomanCues);
    if (!role) {
      // Bastø VI, DNB Norge IV: a name's number, said as a cardinal; not a word in capitals (NÅ VI)
      auto head = last_words(match.context.head(), 1);
      bool name = match.text.size() >= 2 && !head.empty() && unicode::isupper(head.back()[0]) &&
                  !std::ranges::all_of(head.back(), unicode::isupper) &&
                  match.text.find_first_not_of(U"IVX") == std::u32string_view::npos; // not DC, XL, CV
      return name ? std::optional(cardinal(n)) : std::nullopt;
    }
    switch (*role) {
      case RomanRole::NAME: // Harald den femte
        return U"den " + ordinal(n);
      case RomanRole::AFTER:
        return ordinal(n);
      default:
        return cardinal(n); // kapittel tre
    }
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // $1,8 til $2 millioner: the end's scale and currency count for the start, én komma åtte til to millioner dollar
    auto next = first_words(match.context.tail(), 3);
    if (match.scale.empty() && next.size() >= 3 && next[0] == U"til" &&
        std::ranges::any_of(next[1], unicode::isdigit) && kScales.contains(std::u32string(stripped(next[2])))) {
      return read_number(number, match);
    }
    // $3 milliarder dollar: the currency said once
    std::u32string words = money(number, match);
    const std::u32string& noun = kCurrencies.at(std::u32string(match.unit)).noun.many;
    if (match.context.after() == noun && words.ends_with(U" " + noun)) {
      words.resize(words.size() - noun.size() - 1);
    }
    return closed(words, match);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return closed(scaled(number, match), match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" prosent";
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    const Forms& unit = kUnits.at(std::u32string(match.unit));
    bool one = is_one(number) && number.fraction.empty();
    std::u32string amount = one && kNeuterNouns.contains(unit.one) ? U"ett" : read_number(number, match); // ett minutt
    return closed(amount + U" " + (one ? unit.one : unit.many), match);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is one joined to a noun
    // of sport: en 1-0-seier. A range of goals never falls nor ties: 2-2, 7–3. Not 75–80 prosent, nor 1,46-1,50
    if (match.kind != Kind::RANGE) {
      return joiners().range;
    }
    // § 11-15: a section, elleve femten; before(2) passes the range's own first number
    if (match.context.before(2) == U"§" || match.context.before(2) == U"paragraf") {
      return U" ";
    }
    // klokka 8.30-10: a range of times
    std::u32string_view head = match.context.head();
    bool time =
        head.size() > from.integer.size() && strings::contains(U".,:", head[head.size() - from.integer.size() - 1]);
    bool small =
        from.integer.size() <= 2 && to.integer.size() <= 2 && from.fraction.empty() && to.fraction.empty() && !time;
    std::u32string_view tail = match.context.tail();
    tail = tail.substr(std::min(to.integer.size(), tail.size())); // From read_amount, the span covers both numbers
    bool noun = tail.starts_with(U'-') && !keys_at(tail, 1, kScoreNouns).empty();
    bool falls = value(to) <= value(from);
    auto after = first_words(tail, 1);
    bool counted = !after.empty() && kRangeNouns.contains(std::u32string(stripped(after[0]))); // 2-3 uker.
    bool sport = !counted && mentions(match.context, kSportWords);
    // (Manchester United - Atlético Madrid 0-1): two teams before it in parentheses
    size_t open = head.rfind(U'(');
    bool fixture = open != std::u32string_view::npos && head.find(U')', open) == std::u32string_view::npos &&
                   head.find(U" - ", open) != std::u32string_view::npos;
    bool score = is_score(match, kSportWords) || (small && (falls || noun || sport || fixture));
    return score ? joiners().score : joiners().range;
  }

private:
  // 249,50 kr: to hundre og førtini kroner og femti øre; 0,50 kr: femti øre; 2,5 mill. kr: to komma fem millioner
  // kroner
  std::u32string money(const Number& number, const Match& match) const {
    const Currency& currency = kCurrencies.at(std::u32string(match.unit));
    if (!match.scale.empty()) {
      return scaled(number, match) + U" " + currency.noun.many;
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    bool one = is_one(amount) && amount.fraction.empty();
    if (amount.fraction.size() != 2) {
      bool neuter = one && kNeuterNouns.contains(currency.noun.one); // £1: ett pund
      return (neuter ? U"ett" : read_number(amount, match)) + U" " + (one ? currency.noun.one : currency.noun.many);
    }
    uint64_t hundredths = parse_value(amount.fraction).value_or(0);
    std::u32string_view hundredth = currency.hundredth;
    if (value(amount) == 0 && !hundredth.empty()) {
      return cardinal(hundredths) + U" " + std::u32string(hundredth);
    }
    bool neuter = value(amount) == 1 && kNeuterNouns.contains(currency.noun.one);
    std::u32string words = (neuter ? U"ett" : cardinal(value(amount))) + U" " +
                           (value(amount) == 1 ? currency.noun.one : currency.noun.many);
    if (hundredths == 0) {
      return words;
    }
    return words + U" og " + cardinal(hundredths) + (hundredth.empty() ? U"" : U" " + std::u32string(hundredth));
  }

  // An amount with its scale: tre millioner, én million, én komma fem milliarder
  std::u32string scaled(const Number& number, const Match& match) const {
    const Forms& scale = kScales.at(std::u32string(match.scale));
    bool one = is_one(number) && number.fraction.empty();
    // 1,0 million: én komma null million
    bool singular = number.integer == U"1" && number.fraction.find_first_not_of(U'0') == std::u32string::npos;
    return (one ? U"én" : read_number(number, match)) + U" " + (singular ? scale.one : scale.many);
  }
};
} // namespace

const Language& language() {
  static const Norwegian language;
  return language;
}

} // namespace verbalis::languages::nb
