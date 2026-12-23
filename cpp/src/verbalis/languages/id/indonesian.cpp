#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace verbalis::languages::id {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// Words apart, with "se-" for one ten, hundred, and thousand: sebelas, seratus dua puluh satu, seribu, but satu juta
std::u32string cardinal(uint64_t n) {
  auto rest = [](uint64_t r) { return r ? U" " + cardinal(r) : U""; };
  if (n < 10) {
    return std::u32string(kOnes[n]);
  }
  if (n < 20) {
    return n == 10 ? U"sepuluh" : n == 11 ? U"sebelas" : std::u32string(kOnes[n - 10]) + U" belas";
  }
  if (n < 100) {
    return std::u32string(kOnes[n / 10]) + U" puluh" + rest(n % 10);
  }
  if (n < 1000) {
    return (n < 200 ? U"seratus" : cardinal(n / 100) + U" ratus") + rest(n % 100);
  }
  if (n < 1000000) {
    return (n < 2000 ? U"seribu" : cardinal(n / 1000) + U" ribu") + rest(n % 1000);
  }
  for (auto [scale, name] : kLargeScales) {
    if (n >= scale) {
      return cardinal(n / scale) + U" " + std::u32string(name) + rest(n % scale);
    }
  }
  return U"";
}

// pertama, kedua, kesebelas, kedua puluh satu, keseratus
std::u32string ordinal(uint64_t n) {
  return n == 1 ? U"pertama" : U"ke" + cardinal(n);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// Whether a word is a clock time written with a dot or a colon: 19.00, 08:30
bool is_clock(std::u32string_view word) {
  size_t mark = word.find_first_of(U".:");
  return mark != std::u32string_view::npos && mark > 0 && mark <= 2 && word.size() - mark == 3 &&
         std::ranges::all_of(word.substr(0, mark), unicode::isdigit) &&
         std::ranges::all_of(word.substr(mark + 1), unicode::isdigit);
}

// ke-21, ke-III: an ordinal written as "ke-" and digits or a Roman numeral. Its number holds the value.
class KeOrdinalPattern : public Pattern {
public:
  KeOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto ke = text.substr(position, 3);
    if (!is_clear_before(text, position) || (ke != U"ke-" && ke != U"Ke-")) {
      return std::nullopt;
    }
    size_t start = position + 3, end = digits_end(text, start);
    Number number = digits_at(text, start);
    if (end == start) {
      while (end < text.size() && std::u32string_view(U"IVXLCDM").find(text[end]) != std::u32string_view::npos) {
        end++;
      }
      auto n = roman_value(text.substr(start, end - start));
      if (!n) {
        return std::nullopt;
      }
      number = {.span = {start, end}, .integer = to_digits(*n)};
    }
    // Not ke-1.000 nor ke-2,5
    if (end == start || !is_clear_after(text, end) || is_digit_after(text, end, U".,")) {
      return std::nullopt;
    }
    return Match{.kind = Kind::ORDINAL, .span = {position, end}, .numbers = {number}};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Indonesian final : public PatternLanguage {
public:
  Indonesian() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<CoordinatePattern>(keys_of(kCompass)));
    add_pattern(std::make_unique<PrefixedMoneyPattern>(kNotation, kCurrencyWords));
    add_pattern(std::make_unique<SignPattern>(kCurrencyWords)); // -Rp 50.000
    add_pattern(std::make_unique<KeOrdinalPattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::ORDINAL, kOrdinalSuffixes));
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<RomanPattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 700,000 Yuan, $3,300: a comma before three digits groups thousands, as English writes them, before 000 or in a
    // foreign currency
    bool foreign = match.kind == Kind::MONEY && kCurrencies.at(std::u32string(match.unit)) != U"rupiah";
    if (number.decimal_mark == U',' && number.fraction.size() == 3 && !number.integer.empty() &&
        number.integer.size() <= 3 && (number.fraction == U"000" || foreign)) {
      return cardinal(value(number) * 1000 + *parse_value(number.fraction));
    }
    // 3,5: tiga koma lima; decimals digit by digit: 1,25: satu koma dua lima; 43,00: empat puluh tiga
    if (!number.fraction.empty() && number.fraction != U"00") {
      return (number.integer.empty() ? U"nol" : cardinal(value(number))) + U" koma " + digits(number.fraction);
    }
    // 0.242: no group follows a lone 0, so its dot is a decimal point (nol koma dua empat dua)
    if (number.grouped && number.integer.size() == 4 && number.integer[0] == U'0') {
      return U"nol koma " + digits(std::u32string_view(number.integer).substr(1));
    }
    // A long number is a code (NIK 3201234567), unless it is an amount: 1500000 rupiah
    auto n = parse_value(number.integer);
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    if (!n || (is_spoken_digits(number, 6) && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    return cardinal(*n);
  }

  std::u32string read_code_letters(std::u32string_view letters) const override {
    // Galaxy A50s: the s of a model, said as its letter
    return letters == U"s" ? U"es" : std::u32string(letters);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 17/8/1945: tujuh belas Agustus seribu sembilan ratus empat puluh lima
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 4) { // 21/11-18/12: dua puluh satu November sampai delapan belas Desember
      return cardinal(day) + U" " + kMonths[month - 1] + joiners().range + cardinal(value(numbers[2])) + U" " +
             kMonths[value(numbers[3]) - 1];
    }
    if (numbers.size() == 2 && match.separator == U'/') { // 23/09, without a year (see DatePattern)
      return cardinal(day) + U" " + kMonths[month - 1];
    }
    if (numbers.size() < 3 || day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    return cardinal(day) + U" " + kMonths[month - 1] + U" " + cardinal(value(numbers[2]));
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
    // Sabtu (18/11), Rabu siang (11/10): a day and a month in parentheses, or after a day of the week
    const Context& context = match.context;
    bool parenthesized = context.head().ends_with(U'(') && context.tail().starts_with(U')');
    bool weekday = kWeekdays.contains(context.before()) || kWeekdays.contains(context.before(2));
    if (match.numbers.size() == 2 && (parenthesized || weekday) && a >= 1 && a <= 31 && b >= 1 && b <= 12) {
      return cardinal(a) + U" " + kMonths[b - 1];
    }
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    // UU Nomor 12/2011: a law's number and its year
    if (first.size() <= 3 && second.size() == 4 && is_year_value(b, 1900, 2100)) {
      return cardinal(a) + U" tahun " + cardinal(b);
    }
    // Seasons: 2023/2024, 2023/24 read as two years
    if (first.size() == 4 && is_year_value(a, 1900, 2099) &&
        ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1))) {
      return cardinal(a) + U" " + cardinal(b);
    }
    // 2/3: dua pertiga, 1/5: seperlima; 7/12: tujuh per dua belas
    if (a < b && b <= 10) {
      return (a == 1 ? U"se" : cardinal(a) + U" ") + U"per" + cardinal(b);
    }
    return cardinal(a) + U" per " + cardinal(b);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3) {
      return std::nullopt;
    }
    // 14.30 only after pukul, before WIB, or in a span of such times: otherwise a number (14.300 is grouped)
    // s.d. reads sampai dengan, two words: 08.30 s.d. 12.30 WIB
    const Context& context = match.context;
    bool spelled_before = context.before() == U"dengan" && context.before(2) == U"sampai";
    bool spelled_after =
        strings::to_lower(context.after()) == U"sampai" && strings::to_lower(context.after(2)) == U"dengan";
    bool cued = kTimeWords.contains(context.before()) || kTimeZones.contains(strings::to_lower(context.after())) ||
                (kRangeWords.contains(context.before()) && is_clock(context.before(2))) ||
                (spelled_before && is_clock(context.before(3))) ||
                ((kRangeWords.contains(strings::to_lower(context.after())) || spelled_after) &&
                 kTimeZones.contains(strings::to_lower(context.after(spelled_after ? 4 : 3))));
    if (match.numbers.size() == 2 && (!fits_clock(match) || (match.separator == U'.' && !cued))) {
      return std::nullopt;
    }
    // pukul delapan tiga puluh, pukul sembilan belas, pukul tujuh nol lima
    std::u32string words = cardinal(value(match.numbers[0]));
    uint64_t minutes = match.numbers.size() == 2 ? value(match.numbers[1]) : 0;
    if (minutes > 0) {
      words += minutes < 10 ? U" nol " + cardinal(minutes) : U" " + cardinal(minutes);
    }
    return words;
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 7°27'30" LS: tujuh derajat dua puluh tujuh menit tiga puluh detik Lintang Selatan
    static constexpr std::array<std::u32string_view, 3> kParts = {U" derajat", U" menit", U" detik"};
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      const Number& number = match.numbers[i];
      words.push_back((number.fraction.empty() ? cardinal(value(number)) : read_number(number, match)) +
                      std::u32string(kParts[i]));
    }
    if (!match.suffix.empty()) {
      words.push_back(kCompass.at(std::u32string(match.suffix)));
    }
    return join(words);
  }

  std::u32string read_code(const Match& match) const override {
    // sahabat2: a word written twice (sahabat-sahabat)
    if (match.text.size() > 2 && match.text.ends_with(U'2') &&
        std::ranges::all_of(match.text.substr(0, match.text.size() - 1), unicode::islower)) {
      std::u32string word(match.text.substr(0, match.text.size() - 1));
      return word + U"-" + word;
    }
    // 30 September-7 Oktober: the hyphen after a month is a span of days
    size_t hyphen = match.text.find(U'-');
    auto day = hyphen == std::u32string_view::npos ? std::nullopt : code_value(match.text.substr(hyphen + 1), 2);
    if (day && std::ranges::find(kMonths, match.text.substr(0, hyphen)) != kMonths.end()) {
      return std::u32string(match.text.substr(0, hyphen)) + joiners().range + cardinal(*day);
    }
    return PatternLanguage::read_code(match);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // ke-21: kedua puluh satu; Ke-3: Ketiga
    std::u32string words = ordinal(value(match.numbers[0]));
    if (match.text.starts_with(U'K')) {
      words[0] = unicode::toupper(words[0]);
    }
    return words;
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // 1990-an: seribu sembilan ratus sembilan puluhan; 30-an: tiga puluhan; only a round number of tens
    // An English s after a year (1840s) or with an apostrophe ('80s, 70's): Axon 10s and cotton combed 30s are not
    uint64_t n = value(match.numbers[0]);
    bool english = match.suffix == U"s" && n < 1000 && match.text.find_first_of(U"'’") == std::u32string_view::npos;
    if (n % 10 != 0 || n == 0 || english) {
      return std::nullopt;
    }
    return cardinal(n) + U"an";
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, kRomanCues);
    if (!role) {
      // Jalan Palapa XI, PTPN VII, tahap I hingga III: a numeral of I, V, and X is a number; a lone I only before a
      // word in lower case (posko I ditempatkan), not as an initial (AKP I Made, berinisial M dan I, 28)
      std::u32string_view tail = match.context.tail();
      size_t next = tail.find_first_not_of(U' ');
      bool lone = match.text == U"I" && next > 0 && next != std::u32string_view::npos && unicode::islower(tail[next]);
      bool plain = match.text.size() > 1 && match.text.find_first_not_of(U"IVX") == std::u32string_view::npos;
      return plain || lone ? std::optional(cardinal(n)) : std::nullopt;
    }
    if (*role == RomanRole::NAME) { // Elizabeth Kedua, Perang Dunia Kedua
      std::u32string words = ordinal(n);
      words[0] = unicode::toupper(words[0]);
      return words;
    }
    // abad XXI: abad kedua puluh satu; bab III: bab tiga
    return match.context.before() == U"abad" ? ordinal(n) : cardinal(n);
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // Rp 10.000: sepuluh ribu rupiah; Rp 1,5 triliun: satu koma lima triliun rupiah
    std::u32string words = read_number(number, match);
    if (!match.scale.empty()) {
      words += U" " + kScales.at(std::u32string(match.scale));
    }
    return words + U" " + kCurrencies.at(std::u32string(match.unit));
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" " + kScales.at(std::u32string(match.scale));
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" persen";
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    // 1 4x slot: a code after a number, not "kali"
    std::u32string previous = match.context.before();
    if (match.unit == U"x" && !previous.empty() && std::ranges::all_of(previous, unicode::isdigit)) {
      return std::nullopt;
    }
    return read_number(number, match) + U" " + kUnits.at(std::u32string(match.unit));
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // covid -19, menit ke -32: a hyphen set apart from its word, said as nothing (covid sembilan belas, ke tiga puluh
    // dua)
    if (match.kind == Kind::SIGN && kSpacedHyphenWords.contains(match.context.before())) {
      return U"";
    }
    // Rp 10.000-20.000: the range of an amount, read with its currency, as $10-20
    if (match.kind == Kind::RANGE || match.kind == Kind::DIFFERENCE) {
      std::u32string_view head = match.context.head();
      head = head.substr(0, head.find_last_not_of(U"0123456789.,") + 1);
      if (head.ends_with(U' ')) {
        head.remove_suffix(1);
      }
      for (std::u32string_view currency : kCurrencyWords) {
        if (head.ends_with(currency) &&
            (head.size() == currency.size() || !unicode::isalnum(head[head.size() - currency.size() - 1]))) {
          return std::nullopt;
        }
      }
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // A pair of goals in a text of sport is a score, as is "skor 2-1"; but 2-3 hari, 10-12 Oktober, 50-60% is a span
    // The word before the range is before(2): before(1) is its first number
    // What follows the second number, glued (15km, 60%) or as the next word (15 km, 12 Oktober)
    std::u32string second = match.context.after();
    size_t glued = second.find_first_not_of(U"0123456789");
    std::u32string unit = glued != std::u32string::npos ? second.substr(glued) : match.context.after(2);
    bool span = kSpanNouns.contains(strings::to_lower(unit)) || unit == U"%" || kUnits.contains(unit) ||
                std::ranges::find(kMonths, unit) != kMonths.end();
    bool small = match.kind == Kind::RANGE && from.integer.size() <= 2 && to.integer.size() <= 2 && !span;
    // Amounts (50-60 persen) are never scores
    bool score = (match.kind == Kind::RANGE && is_score(match, kSportWords)) ||
                 (small && (mentions(match.context, kSportWords) || match.context.before(2) == U"skor"));
    return score ? joiners().score : joiners().range;
  }
};
} // namespace

const Language& language() {
  static const Indonesian language;
  return language;
}

} // namespace verbalis::languages::id
