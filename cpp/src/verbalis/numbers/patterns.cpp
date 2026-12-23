#include "patterns.h"
#include "scanning.h"

#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>
#include <iterator>

namespace verbalis::numbers {

using namespace text;


namespace {

// Whether a number follows numbers with these one-letter units, nearest first: in 1h 5m 10s, the 10 follows "mh" (its s
// is seconds then) and the 5 follows "h" (its m is minutes then)
bool follows_units(std::u32string_view text, size_t position, std::u32string_view units) {
  size_t i = position;
  for (char32_t unit : units) {
    if (i < 2 || text[i - 1] != U' ' || text[i - 2] != unit) {
      return false;
    }
    i -= 2;
    size_t end = i;
    while (i > 0 && unicode::isdigit(text[i - 1])) {
      i--;
    }
    if (i == end) {
      return false;
    }
  }
  return true;
}

// What may not stand right before a number, besides letters and digits.
constexpr std::u32string_view kNumberBoundaries = U".,";

// What may not stand right before an amount: also a hyphen, as in i9-14900K.
constexpr std::u32string_view kAmountBoundaries = U".,-";

// Currencies written before an amount, as a sign (kCurrencySigns) or an ISO code: $600-700 and USD 600 - 700 are the
// range of an amount, read with its currency
constexpr std::array<std::u32string_view, 18> kCurrencyCodes = {U"EUR", U"USD", U"GBP", U"PLN", U"CHF", U"CZK",
                                                                U"JPY", U"CNY", U"INR", U"RUB", U"SEK", U"NOK",
                                                                U"DKK", U"HUF", U"CAD", U"AUD", U"BRL", U"MXN"};

// Letters that stand for a variable before a minus: x-1
constexpr std::u32string_view kVariables = U"ijkntxyz";

// Time zones, acronyms whose hyphen signs the number after them: GMT -4
constexpr std::array<std::u32string_view, 2> kTimeZones = {U"GMT", U"UTC"};

// Value of a short run of digits (a day, a month or an hour).
int small_value(std::u32string_view digits) {
  int value = 0;
  for (char32_t c : digits) {
    value = value * 10 + static_cast<int>(c - U'0');
  }
  return value;
}

// The numbers of an amount at a position - a range (10-15) or a single number - in the order a regex tries them.
std::vector<std::vector<Number>> amounts_at(std::u32string_view text, size_t position, const Notation& notation) {
  std::vector<std::vector<Number>> amounts;
  if (!is_clear_before(text, position, kAmountBoundaries)) {
    return amounts;
  }

  auto firsts = numbers_at(text, position, notation.group_separators, notation.decimal_separators);
  for (const Number& first : firsts) {
    size_t hyphen = first.span.end;
    if (hyphen < text.size() && text[hyphen] == U'-') {
      for (Number last : numbers_at(text, hyphen + 1, notation.group_separators, notation.decimal_separators)) {
        amounts.push_back({first, std::move(last)});
      }
    }
  }
  for (const Number& number : firsts) {
    amounts.push_back({number});
  }

  // .5 kg: a fraction without its integer part
  bool apart = position == 0 || unicode::isspace(text[position - 1]); // not a sentence dot: (jury).1° Lugar
  if (firsts.empty() && apart && text[position] == U'.' && strings::contains(notation.decimal_separators, U'.') &&
      is_digit_after(text, position + 1)) {
    size_t end = digits_end(text, position + 1);
    amounts.push_back({{.span = {position, end},
                        .fraction = std::u32string(text.substr(position + 1, end - position - 1)),
                        .decimal_mark = U'.'}});
  }
  return amounts;
}

// Keys of a single capital letter (W, V), or all the others.
Keys single_letters(const Keys& keys, bool single) {
  Keys selected;
  std::ranges::copy_if(keys, std::back_inserter(selected), [single](const auto& key) {
    return (key.size() == 1 && key[0] >= U'A' && key[0] <= U'Z') == single;
  });
  return selected;
}

// An amount with the units it is counted by after slashes, from per: the /h of 5 km/h, the /m²/an of 125 kWh/m²/an
Match with_per(std::u32string_view text, Match match, const Keys& per) {
  size_t end = match.span.end;
  while (end + 1 < text.size() && text[end] == U'/') {
    auto keys = keys_at(text, end + 1, per);
    auto key = std::ranges::find_if(keys, [&](auto unit) { return is_clear_after(text, end + 1 + unit.size()); });
    if (key == keys.end()) {
      break;
    }
    end += 1 + key->size();
  }
  if (end > match.span.end) {
    match.suffix = text.substr(match.span.end + 1, end - match.span.end - 1);
    // A dot closing both the unit and the text stays with the text: 19,99 €/mies.
    match.span.end = match.suffix.ends_with(U'.') && is_sentence_end(text, end) ? end - 1 : end;
  }
  return match;
}
} // namespace

// ----------------------------
// ----- Generic patterns -----
// ----------------------------

std::optional<Match> YearMonthPattern::match(std::u32string_view text, size_t position) const {
  size_t hyphen = digits_end(text, position);
  if (!is_clear_before(text, position, U".,-/") || hyphen != position + 4 || hyphen >= text.size() ||
      text[hyphen] != U'-') {
    return std::nullopt;
  }
  size_t end = digits_end(text, hyphen + 1);
  if (end != hyphen + 3 || !is_clear_after(text, end) || is_digit_after(text, end, U".-/")) {
    return std::nullopt;
  }
  Number year = digits_at(text, position), month = digits_at(text, hyphen + 1);
  if (!is_year_value(value(year)) || value(month) < 1 || value(month) > 12 || value(month) > value(year) % 100) {
    return std::nullopt;
  }
  return Match{.kind = Kind::DATE, .span = {position, end}, .numbers = {year, month}, .separator = U'-'};
}

namespace {
// The currencies written before an amount: symbols, and ISO codes (EUR 560; Euro 560 is a name)
Keys prefix_currencies(const Notation& notation) {
  Keys currencies;
  std::ranges::copy_if(notation.currencies, std::back_inserter(currencies), [](const auto& currency) {
    return !std::ranges::all_of(currency, unicode::isalpha) ||
           (currency.size() == 3 && std::ranges::all_of(currency, unicode::isupper));
  });
  return currencies;
}
} // namespace

std::vector<std::unique_ptr<Pattern>> generic_patterns(const Notation& notation) {
  std::vector<std::unique_ptr<Pattern>> patterns;
  patterns.push_back(std::make_unique<IsoDatePattern>());
  patterns.push_back(std::make_unique<YearMonthPattern>());
  patterns.push_back(std::make_unique<InternationalPhonePattern>());
  for (const auto& format : kSpacedPhoneFormats) {
    patterns.push_back(std::make_unique<PhonePattern>(format));
  }
  patterns.push_back(std::make_unique<VersionPattern>(notation));
  patterns.push_back(std::make_unique<EquationMinusPattern>());
  patterns.push_back(std::make_unique<DifferencePattern>());
  patterns.push_back(std::make_unique<SumPattern>());
  patterns.push_back(std::make_unique<SeasonPattern>(notation));
  if (!strings::contains(notation.group_separators, U' ')) {
    patterns.push_back(std::make_unique<GroupedRangePattern>());
  }
  patterns.push_back(std::make_unique<PercentRangePattern>(notation));
  patterns.push_back(std::make_unique<RangePattern>(notation.code_cues));
  patterns.push_back(std::make_unique<DimensionPattern>(notation));
  patterns.push_back(std::make_unique<SignPattern>(prefix_currencies(notation)));
  patterns.push_back(std::make_unique<RatingPattern>(notation));
  if (notation.fractions) {
    patterns.push_back(std::make_unique<FractionPattern>());
  }
  patterns.push_back(std::make_unique<DurationCuePattern>(notation));
  patterns.push_back(std::make_unique<TimePattern>(notation));
  if (!notation.time_suffixes.empty()) {
    patterns.push_back(std::make_unique<HourPattern>(notation));
  }
  patterns.push_back(std::make_unique<ScorePattern>());
  patterns.push_back(std::make_unique<PrefixedMoneyPattern>(notation));
  patterns.push_back(std::make_unique<MoneyPattern>(notation));
  patterns.push_back(std::make_unique<ScalePattern>(notation));
  patterns.push_back(std::make_unique<PercentPattern>(notation));
  patterns.push_back(std::make_unique<UnitPattern>(notation));
  patterns.push_back(std::make_unique<CompoundPattern>(notation));
  patterns.push_back(std::make_unique<SpacedCodePattern>());
  patterns.push_back(std::make_unique<HyphenCodePattern>(notation));
  patterns.push_back(std::make_unique<CodePattern>(notation));
  patterns.push_back(std::make_unique<NumberPattern>(notation));
  return patterns;
}

size_t phone_end(std::u32string_view text, size_t position, bool after_plus) {
  if (after_plus) {
    std::u32string phone = U"+" + std::u32string(text.substr(position));
    auto match = InternationalPhonePattern().match(phone, 0);
    return match ? position + match->span.end - 1 : position;
  }
  for (const auto& format : kSpacedPhoneFormats) {
    if (auto phone = PhonePattern(format).match(text, position)) {
      return phone->span.end;
    }
  }
  return position;
}

std::optional<Match> IsoDatePattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U".,/-") || digits_end(text, position) != position + 4) {
    return std::nullopt;
  }

  // YYYY-MM-DD, with months and days of one or two digits
  std::vector<Number> parts = {digits_at(text, position)};
  for (size_t p = position + 4; parts.size() < 3;) {
    size_t end = digits_end(text, p + 1);
    if (p >= text.size() || text[p] != U'-' || end == p + 1 || end > p + 3) {
      return std::nullopt;
    }
    parts.push_back(digits_at(text, p + 1));
    p = end;
  }

  size_t end = parts[2].span.end;
  int month = small_value(parts[1].integer), day = small_value(parts[2].integer);
  if (!is_clear_after(text, end) || is_digit_after(text, end, U".,/-") || month < 1 || month > 12 || day < 1 ||
      day > 31) {
    return std::nullopt;
  }
  return Match{
      .kind = Kind::DATE, .span = {position, end}, .numbers = {parts[2], parts[1], parts[0]}, .separator = U'-'};
}

bool is_version_word(std::u32string_view word, const Notation& notation) {
  std::u32string key(word);
  return kVersionNames.contains(key) || notation.versions.contains(key);
}

std::optional<Match> VersionPattern::match(std::u32string_view text, size_t position) const {
  // v1.2.3: a v standing alone before the number
  bool prefixed = position > 0 && (text[position - 1] == U'v' || text[position - 1] == U'V') &&
                  is_clear_before(text, position - 1, kNumberBoundaries);
  if (!(prefixed || is_clear_before(text, position, kNumberBoundaries)) || !unicode::isdigit(text[position])) {
    return std::nullopt;
  }

  std::vector<Number> parts = {digits_at(text, position)};
  while (parts.back().span.end + 1 < text.size() && text[parts.back().span.end] == U'.' &&
         unicode::isdigit(text[parts.back().span.end + 1])) {
    parts.push_back(digits_at(text, parts.back().span.end + 1));
  }

  size_t end = parts.back().span.end;
  // A two-part one needs a word before it, and no suffix after it (Windows 3.1'e reads as a number)
  bool suffixed = end < text.size() && (text[end] == U'\'' || text[end] == U'’');
  bool cued = parts.size() == 2 && !suffixed &&
              (prefixed || is_version_word(text::Context(text, {position, end}).before(), notation_));
  if ((parts.size() < 3 && !cued) || !is_clear_after(text, end)) {
    return std::nullopt;
  }

  // 1.000.000 is a number, also where a dot is the decimal mark: no number has two
  bool thousands = parts[0].integer.size() <= 3 && std::all_of(parts.begin() + 1, parts.end(), [](const Number& part) {
                     return part.integer.size() == 3;
                   });
  if (thousands) {
    return std::nullopt;
  }
  return Match{
      .kind = Kind::VERSION, .span = {prefixed ? position - 1 : position, end}, .numbers = parts, .separator = U'.'};
}

namespace {
// Whether a currency is written right before the number starting at a position: $600, € 3, USD 600
bool after_currency(std::u32string_view text, size_t start) {
  size_t sign = start > 0 && text[start - 1] == U' ' ? start - 1 : start;
  if (sign > 0 && strings::contains(kCurrencySigns, text[sign - 1])) {
    return true;
  }
  return sign < start && sign >= 3 && (sign == 3 || !unicode::isalnum(text[sign - 4])) &&
         std::ranges::find(kCurrencyCodes, text.substr(sign - 3, 3)) != kCurrencyCodes.end();
}

// The start of the digits that end at a position: the 600 of $600-700
size_t digits_start(std::u32string_view text, size_t end) {
  while (end > 0 && unicode::isdigit(text[end - 1])) {
    end--;
  }
  return end;
}
} // namespace

std::optional<Match> DifferencePattern::match(std::u32string_view text, size_t position) const {
  // A minus sign between numbers, spaced or not, is always a minus, never a range: 7 − 3, 7−3
  if (size_t sign = skip_space(text, position), number = skip_space(text, sign + 1);
      position > 0 && unicode::isdigit(text[position - 1]) && sign < text.size() && text[sign] == U'−' &&
      number < text.size() && unicode::isdigit(text[number])) {
    return Match{.kind = Kind::DIFFERENCE, .span = {position, number}, .separator = U'-'};
  }
  if (position == 0 || position + 3 >= text.size() || text.substr(position, 3) != U" - " ||
      !unicode::isdigit(text[position - 1]) || !unicode::isdigit(text[position + 3]) ||
      after_currency(text, digits_start(text, position))) {
    return std::nullopt;
  }
  return Match{.kind = Kind::DIFFERENCE, .span = {position, position + 3}, .separator = U'-'};
}

std::optional<Match> EquationMinusPattern::match(std::u32string_view text, size_t position) const {
  if (position == 0 || text[position] != U'-' || !unicode::isdigit(text[position - 1])) {
    return std::nullopt;
  }
  size_t number = skip_space(text, position + 1);
  size_t end = digits_end(text, number);
  if (end == number || skip_space(text, end) >= text.size() || text[skip_space(text, end)] != U'=') {
    return std::nullopt;
  }
  return Match{.kind = Kind::DIFFERENCE, .span = {position, number}, .separator = U'-'};
}

std::optional<Match> SumPattern::match(std::u32string_view text, size_t position) const {
  if (position == 0 || !unicode::isdigit(text[position - 1])) {
    return std::nullopt;
  }
  size_t plus = position;
  while (plus < text.size() && unicode::isspace(text[plus])) {
    plus++;
  }
  size_t end = plus + 1;
  while (end < text.size() && unicode::isspace(text[end])) {
    end++;
  }
  if (plus >= text.size() || text[plus] != U'+' || end >= text.size() || !unicode::isdigit(text[end])) {
    return std::nullopt;
  }
  return Match{.kind = Kind::SUM, .span = {position, end}, .separator = U'+'};
}


namespace {
bool is_code_part(char32_t c) {
  return unicode::isdigit(c) || unicode::is_latin(c);
}

// A code of hyphenated groups starting at a position (see HyphenCodePattern): its end, and whether a group has letters
std::optional<std::pair<size_t, bool>> hyphen_code_at(std::u32string_view text, size_t position, const Keys& cues) {
  if (position >= text.size() || !is_code_part(text[position]) || !is_clear_before(text, position, U"'.,-/:")) {
    return std::nullopt;
  }

  // The groups, and whether a hyphen joins two digits, as in a range
  std::vector<std::u32string_view> groups;
  bool linked = false;
  size_t end = position;
  for (;;) {
    size_t start = end;
    while (end < text.size() && is_code_part(text[end])) {
      end++;
    }
    groups.push_back(text.substr(start, end - start));
    if (end + 1 >= text.size() || text[end] != U'-' || !is_code_part(text[end + 1])) {
      break;
    }
    linked |= unicode::isdigit(text[end - 1]) && unicode::isdigit(text[end + 1]);
    end++;
  }
  std::u32string_view last = groups.back();
  bool word = std::ranges::none_of(last, unicode::isdigit) &&
              std::ranges::any_of(last, [](char32_t c) { return unicode::isalpha(c) && !unicode::isupper(c); });
  if (!linked || word || !is_clear_after(text, end) || is_digit_after(text, end, U".,/:")) {
    return std::nullopt;
  }

  // A capital starting a group, or before a digit: CS-, V2, 9Q2
  bool letters = std::ranges::any_of(groups, [](std::u32string_view group) {
    for (size_t i = 0; i < group.size(); ++i) {
      if (unicode::is_latin(group[i]) && unicode::isupper(group[i]) &&
          (i == 0 || (i + 1 < group.size() && unicode::isdigit(group[i + 1])))) {
        return true;
      }
    }
    return false;
  });
  if (letters || groups.size() >= 3) {
    return std::pair{end, letters};
  }
  std::u32string_view first = groups[0], second = groups[1];
  if (!std::ranges::all_of(first, unicode::isdigit) || !std::ranges::all_of(second, unicode::isdigit)) {
    return std::nullopt;
  }
  // The word before: #2026-77, number 2026-77; but a cue doesn't make a span of years a code: case 2019-2020
  size_t before = position > 0 && unicode::isspace(text[position - 1]) ? position - 1 : position, start = before;
  while (start > 0 && !unicode::isspace(text[start - 1])) {
    start--;
  }
  // A cue of five letters or more also takes its inflected forms, as all but its last letter start them: číslem (číslo)
  std::u32string bare = bare_word(text.substr(start, before - start));
  bool cued = (position > 0 && text[position - 1] == U'#') || std::ranges::any_of(cues, [&bare](const auto& cue) {
                return bare == cue || (cue.size() >= 5 && bare.starts_with(cue.substr(0, cue.size() - 1)));
              });
  bool years = is_year_value(parse_value(first).value_or(0)) && is_year_value(parse_value(second).value_or(0));
  if ((second.size() >= 3 && second[0] == U'0' && first[0] != U'0') || (cued && first.size() >= 3 && !years)) {
    return std::pair{end, false};
  }
  return std::nullopt;
}
} // namespace

std::optional<Match> HyphenCodePattern::match(std::u32string_view text, size_t position) const {
  // One with letters is left to CodePattern, which reads the letters around it too
  auto code = hyphen_code_at(text, position, cues_);
  if (!code || code->second) {
    return std::nullopt;
  }
  Match match{.kind = Kind::CODE, .span = {position, code->first}, .separator = U'-'};
  for (size_t p = position; p < code->first; p = match.numbers.back().span.end + 1) {
    match.numbers.push_back(digits_at(text, p));
    if (match.numbers.back().span.end != code->first && text[match.numbers.back().span.end] != U'-') {
      return std::nullopt; // Not only digits: 12-34-56a
    }
  }
  return match;
}

std::optional<Match> RangePattern::match(std::u32string_view text, size_t position) const {
  // (a caller may ask at the end of the text: 4 و5 و14)
  if (position == 0 || position >= text.size() || !unicode::isdigit(text[position - 1])) {
    return std::nullopt;
  }

  // A hyphen (normalization writes dashes between numbers as one: 2020 – 2022)
  size_t end = position + 1;
  if (text[position] != U'-' || !is_digit_after(text, end)) {
    return std::nullopt;
  }

  // The digits on both sides
  size_t start = position;
  while (start > 0 && unicode::isdigit(text[start - 1])) {
    start--;
  }
  // Not a link of a chain of numbers or single letters: 4-1-4-1, b-c-1-5-b, but 14-29-jährigen
  auto link = [&](size_t letter, size_t outer) {
    return unicode::isdigit(text[letter]) ||
           (unicode::isalpha(text[letter]) && (outer >= text.size() || !unicode::isalnum(text[outer])));
  };
  size_t after = digits_end(text, end);
  if (after_currency(text, start)) {
    return std::nullopt; // $600-700 million: the range of an amount, read by PrefixedMoneyPattern
  }
  // Nor a hyphen of a code, which HyphenCodePattern or CodePattern reads: CS-2026-0813, Nr. 2026-0417
  size_t token = start;
  while (token > 0 && (is_code_part(text[token - 1]) || text[token - 1] == U'-')) {
    token--;
  }
  while (token < start && !is_code_part(text[token])) {
    token++;
  }
  if (auto code = hyphen_code_at(text, token, cues_); code && code->first > position) {
    return std::nullopt;
  }
  if ((start > 1 && text[start - 1] == U'-' && link(start - 2, start - 2 > 0 ? start - 3 : text.size())) ||
      (after + 1 < text.size() && text[after] == U'-' && link(after + 1, after + 2))) {
    return std::nullopt;
  }
  return Match{.kind = Kind::RANGE,
               .span = {position, end},
               .numbers = {digits_at(text, start), digits_at(text, end)},
               .separator = U'-'};
}

PercentRangePattern::PercentRangePattern(const Notation& notation) : Pattern(Kind::RANGE), notation_(notation) {}

std::optional<Match> PercentRangePattern::match(std::u32string_view text, size_t position) const {
  size_t end = text.substr(position).starts_with(U" - ") ? position + 3 : position + 1;
  if (position < 2 || text[position - 1] != U'%' || (end == position + 1 && text[position] != U'-')) {
    return std::nullopt;
  }
  // The number before the %, with its fraction: 2,5%
  size_t last = text[position - 2] == U' ' ? position - 2 : position - 1, start = digits_start(text, last);
  if (start >= 2 && strings::contains(notation_.decimal_separators, text[start - 1]) &&
      unicode::isdigit(text[start - 2])) {
    start = digits_start(text, start - 1);
  }
  // The second a percentage too, which no equals sign follows (5% - 3% = 2%)
  auto percent = [&](const Number& n) {
    size_t mark = skip_space(text, n.span.end), next = skip_space(text, mark + 1);
    return mark < text.size() && text[mark] == U'%' && (next >= text.size() || text[next] != U'=');
  };
  for (const Number& from : numbers_at(text, start, U"", notation_.decimal_separators)) {
    for (const Number& to : numbers_at(text, end, U"", notation_.decimal_separators)) {
      if (from.span.end == last && percent(to)) {
        return Match{.kind = Kind::RANGE, .span = {position, end}, .numbers = {from, to}, .separator = U'-'};
      }
    }
  }
  return std::nullopt;
}

std::optional<Match> SeasonPattern::match(std::u32string_view text, size_t position) const {
  size_t mark = position + 4;
  if (!is_clear_before(text, position, U".,-/") || digits_end(text, position) != mark || mark >= text.size() ||
      (text[mark] != U'-' && text[mark] != U'/') || digits_end(text, mark + 1) != mark + 3 ||
      !is_clear_after(text, mark + 3) || is_digit_after(text, mark + 3, U".,-/:")) {
    return std::nullopt;
  }
  Number from = digits_at(text, position), to = digits_at(text, mark + 1);
  uint64_t year = value(from), a = year % 100, b = value(to);
  bool century = a == 99 && b == 0;
  bool later = to.integer[0] == U'0' && b > a; // 2005-06, 2003-07
  if (!is_year_value(year) || !(century || later)) {
    return std::nullopt;
  }
  uint64_t full = year - a + b + (century ? 100 : 0);
  to.integer = to_digits(short_ && !century ? b : full);
  return Match{.kind = Kind::RANGE, .span = {mark, mark + 3}, .numbers = {from, to}, .separator = text[mark]};
}

std::optional<Match> GroupedRangePattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U".,-")) {
    return std::nullopt;
  }
  auto from = numbers_at(text, position, U" ", U"");
  if (from.empty() || !from[0].grouped || from[0].span.end >= text.size() || text[from[0].span.end] != U'-') {
    return std::nullopt;
  }
  auto to = numbers_at(text, from[0].span.end + 1, U" ", U"");
  if (to.empty() || !to[0].grouped || !is_clear_after(text, to[0].span.end) ||
      is_digit_after(text, to[0].span.end, U".,-")) {
    return std::nullopt;
  }
  return Match{.kind = Kind::RANGE, .span = {position, to[0].span.end}, .numbers = {from[0], to[0]}, .separator = U'-'};
}

DimensionPattern::DimensionPattern(const Notation& notation)
    : Pattern(Kind::DIMENSION), units_(single_letters(notation.units, false)), signs_(notation.dimension_signs) {}

std::optional<Match> DimensionPattern::match(std::u32string_view text, size_t position) const {
  // A number on the left, possibly followed by a unit: 3x4, 3 m x 4
  size_t number_end = 0;
  if (position > 0 && unicode::isdigit(text[position - 1])) {
    number_end = position;
  } else if (position > 1 && strings::contains(kDoublePrimes, text[position - 1]) &&
             unicode::isdigit(text[position - 2])) {
    number_end = position; // 19’07” x 19’07”: after inches
  } else {
    for (const auto& unit : units_) {
      if (position < unit.size() || text.substr(position - unit.size(), unit.size()) != unit) {
        continue;
      }
      size_t start = position - unit.size();
      start = start > 0 && unicode::isspace(text[start - 1]) ? start - 1 : start;
      if (start > 0 && unicode::isdigit(text[start - 1])) {
        number_end = start;
        break;
      }
    }
  }

  // Not a hexadecimal number: 0x1F
  if (number_end == 0 || (text[number_end - 1] == U'0' && is_clear_before(text, number_end - 1))) {
    return std::nullopt;
  }

  size_t x = skip_space(text, position);
  if (x >= text.size() || !strings::contains(signs_, text[x])) {
    return std::nullopt;
  }
  size_t end = skip_space(text, x + 1);
  if (!is_digit_after(text, end)) {
    return std::nullopt;
  }
  return Match{.kind = Kind::DIMENSION, .span = {position, end}, .separator = U'x'};
}

std::optional<Match> FractionPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U"./")) {
    return std::nullopt;
  }

  // 3 1/2, -4 1/3, 1 5/3: a whole number of up to three digits, possibly signed, a space, and a fraction
  size_t whole = text[position] == U'-' ? position + 1 : position;
  size_t whole_end = digits_end(text, whole);
  if (whole_end > whole && whole_end <= whole + 3 && text[whole] != U'0' && is_clear_before(text, position, U"./-:,") &&
      whole_end + 1 < text.size() && text[whole_end] == U' ') {
    if (auto fraction = simple(text, whole_end + 1);
        fraction && fraction->numbers[0].integer[0] != U'0' && value(fraction->numbers[1]) > 1) {
      fraction->span.begin = position;
      fraction->numbers.insert(fraction->numbers.begin(), digits_at(text, whole));
      return fraction;
    }
  }
  return simple(text, position);
}

std::optional<Match> FractionPattern::simple(std::u32string_view text, size_t position) {
  size_t slash = digits_end(text, position);
  if (slash == position || slash >= text.size() || text[slash] != U'/') {
    return std::nullopt;
  }

  size_t end = digits_end(text, slash + 1);
  if (end == slash + 1 || !is_clear_after(text, end, U"/") || is_digit_after(text, end, U".,")) {
    return std::nullopt;
  }
  return Match{.kind = Kind::FRACTION,
               .span = {position, end},
               .numbers = {digits_at(text, position), digits_at(text, slash + 1)},
               .separator = U'/'};
}

std::optional<Match> RatingPattern::match(std::u32string_view text, size_t position) const {
  if (text[position] != U'/' || position < 3 || !unicode::isdigit(text[position - 1])) {
    return std::nullopt;
  }
  // A decimal before the slash: 4,2 or 4.5
  size_t fraction = position;
  while (fraction > 0 && unicode::isdigit(text[fraction - 1])) {
    fraction--;
  }
  size_t whole = fraction - 1;
  if (fraction < 2 || !strings::contains(decimals_, text[whole]) || !unicode::isdigit(text[whole - 1])) {
    return std::nullopt;
  }
  while (whole > 0 && unicode::isdigit(text[whole - 1])) {
    whole--;
  }
  if (!is_clear_before(text, whole, U".,/")) {
    return std::nullopt;
  }
  // 5, 10, 20, or 100 after it
  size_t end = digits_end(text, position + 1);
  std::u32string_view denominator = text.substr(position + 1, end - position - 1);
  if ((denominator != U"5" && denominator != U"10" && denominator != U"20" && denominator != U"100") ||
      !is_clear_after(text, end, U"/") || is_digit_after(text, end, U".,")) {
    return std::nullopt;
  }
  return Match{.kind = Kind::RATING, .span = {position, position + 1}, .separator = U'/'};
}

std::optional<Match> SignPattern::match(std::u32string_view text, size_t position) const {
  if (text[position] != U'-' && text[position] != U'−') {
    return std::nullopt;
  }
  // x-1: a variable, a letter standing alone (but A-1, F-16, e-2008, u-238 are names)
  bool variable = position > 0 && strings::contains(kVariables, text[position - 1]) &&
                  is_clear_before(text, position - 1, U".-'") &&
                  is_clear_after(text, digits_end(text, position + 1), U"-");
  // 1.5e-3: the exponent of a number in scientific notation (not a range of ordinals: 10e-11e)
  size_t mantissa = position > 1 ? digits_start(text, position - 1) : position;
  if (mantissa > 1 && strings::contains(U".,", text[mantissa - 1]) && unicode::isdigit(text[mantissa - 2])) {
    mantissa = digits_start(text, mantissa - 1);
  }
  bool exponent =
      position > 1 && mantissa < position - 1 && (text[position - 1] == U'e' || text[position - 1] == U'E') &&
      is_clear_before(text, mantissa, kNumberBoundaries) && is_clear_after(text, digits_end(text, position + 1));
  // -€5, -$ 50: before an amount
  size_t number = position + 1;
  if (number < text.size() && strings::contains(kCurrencySigns, text[number])) {
    number = skip_space(text, number + 1);
  } else if (auto prefixes = keys_at(text, number, prefixes_); !prefixes.empty()) {
    number = skip_space(text, number + prefixes[0].size());
  }
  if (!(variable || exponent || is_clear_before(text, position, kNumberBoundaries)) || !is_digit_after(text, number) ||
      joins(text, position)) {
    return std::nullopt;
  }
  return Match{.kind = Kind::SIGN, .span = {position, position + 1}};
}

bool SignPattern::joins(std::u32string_view text, size_t position) {
  size_t end = position - 1;
  if (position < 2 || text[end] != U' ' || !unicode::isalpha(text[end - 1])) {
    return false;
  }
  size_t start = end;
  while (start > 0 && unicode::isalpha(text[start - 1])) {
    start--;
  }
  std::u32string_view word = text.substr(start, end - start);
  bool acronym = word.size() >= 2 && std::ranges::all_of(word, unicode::isupper) &&
                 std::ranges::find(kTimeZones, word) == kTimeZones.end();

  size_t digits = digits_end(text, position + 1);
  uint64_t n = parse_value(text.substr(position + 1, digits - position - 1)).value_or(0);
  bool year = digits == position + 5 && is_year_value(n, 1900, 2099) && !is_digit_after(text, digits, U".,");

  // A closing hyphen ends a word, after a space, before the sentence ends: -2015 a 2017-
  bool pair = false;
  bool spaced = false;
  for (size_t i = digits; i < text.size() && !pair; ++i) {
    if ((text[i] == U'.' || text[i] == U'!' || text[i] == U'?') && !is_digit_after(text, i + 1)) {
      break;
    }
    spaced = spaced || text[i] == U' ';
    pair = spaced && text[i] == U'-' && unicode::isword(text[i - 1]) && is_clear_after(text, i + 1);
  }
  return acronym || year || pair;
}

TimePattern::TimePattern(const Notation& notation)
    : Pattern(Kind::TIME),
      separators_(notation.time_separators),
      suffixes_(notation.time_suffixes),
      measures_(single_letters(notation.units, false)) {
  measures_.push_back(U"min");
}

std::optional<Match> TimePattern::match(std::u32string_view text, size_t position) const {
  size_t hours_end = digits_end(text, position);
  if (!(is_clear_before(text, position, kNumberBoundaries) || after_suffix(text, position)) || hours_end == position ||
      hours_end > position + 2 || hours_end >= text.size()) {
    return std::nullopt;
  }

  // A separator (18:30, 18.30), or an "h" with optional spaces around it (18h30, 18 h 30); a glued one in every
  // language (12h30)
  char32_t separator = 0;
  size_t minutes = hours_end + 1;
  bool spaced = strings::contains(separators_, U'h');
  if (text[hours_end] != U'h' && strings::contains(separators_, text[hours_end])) {
    separator = text[hours_end];
  } else if (size_t h = skip_space(text, hours_end);
             h < text.size() && text[h] == U'h' && (spaced || (h == hours_end && is_digit_after(text, h + 1)))) {
    separator = U'h';
    minutes = spaced ? skip_space(text, h + 1) : h + 1;
  }
  // 2h11'13": hours and minutes of a duration, which PrimePattern reads
  if (separator == 0 || digits_end(text, minutes) < minutes + 2 ||
      (separator == U'h' && !spaced && minutes + 2 < text.size() && strings::contains(kPrimes, text[minutes + 2]))) {
    return std::nullopt;
  }

  Match time{.kind = Kind::TIME,
             .numbers = {digits_at(text, position),
                         {.span = {minutes, minutes + 2}, .integer = std::u32string(text.substr(minutes, 2))}},
             .separator = separator};

  // With a suffix first (10:30 pm), then without it. An h glued to the minutes makes a dotted time a clock time, as
  // 10h00 (10.00h).
  size_t suffix = skip_space(text, minutes + 2);
  bool glued_h = suffix == minutes + 2 && suffix < text.size() && text[suffix] == U'h' && separator != U':';
  for (auto key : keys_at(text, suffix, suffixes_)) {
    if (ends_at(text, suffix + key.size(), true)) {
      time.span = {position, suffix + key.size()};
      time.suffix = key;
      time.separator = glued_h && key == U"h" ? U'h' : separator;
      return time;
    }
  }
  if (ends_at(text, minutes + 2)) {
    time.span = {position, minutes + 2};
    return time;
  }
  // 10:00h, 10.00h: an h glued to the minutes closes the time
  if (separator != U'h' && suffix == minutes + 2 && suffix < text.size() && text[suffix] == U'h' &&
      is_clear_after(text, suffix + 1) && !is_digit_after(text, suffix + 1, U".,:")) {
    time.span = {position, suffix + 1};
    time.separator = glued_h ? U'h' : separator;
    return time;
  }
  return std::nullopt;
}

bool TimePattern::after_suffix(std::u32string_view text, size_t position) const {
  if (position == 0 || text[position - 1] != U',') {
    return false;
  }
  return std::ranges::any_of(suffixes_, [&](auto key) {
    return key.size() < position && text.substr(position - 1 - key.size(), key.size()) == key;
  });
}

bool TimePattern::ends_at(std::u32string_view text, size_t position, bool suffixed) const {
  // à 10:32Ce qui: a capital right after the minutes starts the next sentence, glued on as scraped text has it (a
  // lowercase letter is a unit: 10:32h)
  bool glued = !suffixed && position < text.size() && unicode::isupper(text[position]);
  if (!(is_clear_after(text, position) || glued) || (!suffixed && is_digit_after(text, position, U".,:"))) {
    return false;
  }
  for (size_t start : {position, skip_space(text, position)}) {
    for (auto key : keys_at(text, start, measures_)) {
      if (is_clear_after(text, start + key.size())) {
        return false;
      }
    }
  }
  return true;
}

HourPattern::HourPattern(const Notation& notation) : Pattern(Kind::TIME), suffixes_(notation.time_suffixes) {}

std::optional<Match> HourPattern::match(std::u32string_view text, size_t position) const {
  size_t hours_end = digits_end(text, position);
  if (!is_clear_before(text, position, kNumberBoundaries) || hours_end == position || hours_end > position + 2) {
    return std::nullopt;
  }

  // 4F-8H-2Q: no hour in a code, whose group beside it across a hyphen is no hour (but 9h-17h and 9-17h are hours)
  auto hour_at = [&](size_t start) {
    size_t digits = digits_end(text, start);
    auto keys = keys_at(text, digits, suffixes_);
    size_t end = digits + (keys.empty() ? 0 : keys[0].size());
    return digits > start && (end >= text.size() || !unicode::isalnum(text[end]));
  };
  size_t group = position > 0 ? position - 1 : 0;
  while (group > 0 && !unicode::isspace(text[group - 1]) && text[group - 1] != U'-') {
    group--;
  }
  if (position >= 2 && text[position - 1] == U'-' && unicode::isdigit(text[group]) && !hour_at(group)) {
    return std::nullopt;
  }
  size_t suffix = skip_space(text, hours_end);
  for (auto key : keys_at(text, suffix, suffixes_)) {
    size_t end = suffix + key.size();
    if (end + 1 < text.size() && text[end] == U'-' && unicode::isdigit(text[end + 1]) && !hour_at(end + 1)) {
      continue;
    }
    if (is_clear_after(text, suffix + key.size())) {
      return Match{.kind = Kind::TIME,
                   .span = {position, suffix + key.size()},
                   .numbers = {digits_at(text, position)},
                   .suffix = key};
    }
  }
  return std::nullopt;
}

std::optional<Match> ScorePattern::match(std::u32string_view text, size_t position) const {
  if (position == 0 || text[position] != U':' || !unicode::isdigit(text[position - 1]) ||
      !is_digit_after(text, position + 1)) {
    return std::nullopt;
  }
  return Match{.kind = Kind::SCORE, .span = {position, position + 1}, .separator = U':'};
}

PrefixedMoneyPattern::PrefixedMoneyPattern(const Notation& notation, const Keys& words)
    : Pattern(Kind::MONEY), notation_(notation), currencies_(words), per_(keys_of(notation.per)) {
  std::ranges::copy(prefix_currencies(notation), std::back_inserter(currencies_));
}

std::optional<Match> PrefixedMoneyPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position)) {
    return std::nullopt;
  }

  for (auto currency : keys_at(text, position, currencies_)) {
    // EUR/USD 1,08 is a currency pair
    size_t start = skip_space(text, position + currency.size());
    auto numbers = numbers_at(text, start, notation_.group_separators, notation_.decimal_separators);
    if (numbers.empty() ||
        (position > 0 && text[position - 1] == U'/' && std::ranges::all_of(currency, unicode::isalpha))) {
      continue;
    }

    // An optional range (USD 600-700) and scale after the amount: $1.5 million
    Match money{
        .kind = Kind::MONEY, .span = {position, numbers[0].span.end}, .numbers = {numbers[0]}, .unit = currency};
    size_t hyphen = numbers[0].span.end;
    bool spaced = text.substr(hyphen, 3) == U" - ";
    if ((spaced || (hyphen < text.size() && text[hyphen] == U'-')) && is_digit_after(text, hyphen + (spaced ? 3 : 1))) {
      auto last = numbers_at(text, hyphen + (spaced ? 3 : 1), notation_.group_separators, notation_.decimal_separators);
      if (!last.empty()) {
        money.numbers.push_back(last[0]);
        money.span.end = last[0].span.end;
      }
    }
    size_t scale = skip_space(text, money.span.end);
    for (auto key : keys_at(text, scale, notation_.scales)) {
      if (is_clear_after(text, scale + key.size())) {
        money.scale = key;
        money.span.end = scale + key.size();
        break;
      }
    }
    return with_per(text, money, per_);
  }
  return std::nullopt;
}

MoneyPattern::MoneyPattern(const Notation& notation)
    : Pattern(Kind::MONEY), notation_(notation), per_(keys_of(notation.per)) {}

std::optional<Match> MoneyPattern::match(std::u32string_view text, size_t position) const {
  for (auto& numbers : amounts_at(text, position, notation_)) {
    size_t end = numbers.back().span.end;

    // The currency, after an optional scale: 3 mln zł, 50$
    auto currency_at = [&](size_t start, std::u32string_view scale) -> std::optional<Match> {
      for (auto currency : keys_at(text, start, notation_.currencies)) {
        if (is_clear_after(text, start + currency.size())) {
          return with_per(text,
                          {.kind = Kind::MONEY,
                           .span = {position, start + currency.size()},
                           .numbers = numbers,
                           .unit = currency,
                           .scale = scale},
                          per_);
        }
      }
      return std::nullopt;
    };

    size_t scale = skip_space(text, end);
    for (auto key : keys_at(text, scale, notation_.scales)) {
      if (auto money = currency_at(skip_space(text, scale + key.size()), key)) {
        return money;
      }
    }
    if (auto money = currency_at(skip_space(text, end), U"")) {
      return money;
    }
  }
  return std::nullopt;
}

ScalePattern::ScalePattern(const Notation& notation) : Pattern(Kind::SCALE), notation_(notation) {}

std::optional<Match> ScalePattern::match(std::u32string_view text, size_t position) const {
  for (auto& numbers : amounts_at(text, position, notation_)) {
    size_t scale = skip_space(text, numbers.back().span.end);
    for (auto key : keys_at(text, scale, notation_.scales)) {
      if (is_clear_after(text, scale + key.size())) {
        return Match{.kind = Kind::SCALE, .span = {position, scale + key.size()}, .numbers = numbers, .scale = key};
      }
    }
  }
  return std::nullopt;
}

PercentPattern::PercentPattern(const Notation& notation) : Pattern(Kind::PERCENT), notation_(notation) {}

std::optional<Match> PercentPattern::match(std::u32string_view text, size_t position) const {
  for (auto& numbers : amounts_at(text, position, notation_)) {
    size_t percent = skip_space(text, numbers.back().span.end);
    if (percent >= text.size() || text[percent] != U'%') {
      continue;
    }

    // Letters right after it belong to it: 8%ige
    size_t end = percent + 1;
    while (end < text.size() && unicode::isword(text[end])) {
      end++;
    }
    return Match{.kind = Kind::PERCENT,
                 .span = {position, end},
                 .numbers = numbers,
                 .suffix = text.substr(percent + 1, end - percent - 1)};
  }
  return std::nullopt;
}

namespace {
// Whether a number from `position` and the ″ right after it are inches, as PrimePattern reads a lone 18″: not the
// seconds of coordinates (43°39′38″), nor a number of four digits (Sport 2024″), nor a decimal with a trailing zero or
// more than two places (20.00″), nor a number whose mark closes a quotation (“Halo Wars 2″)
bool is_inches(std::u32string_view text, size_t position, const Number& number) {
  size_t previous = position > 0 && unicode::isspace(text[position - 1]) ? position - 1 : position;
  bool coordinate = previous > 0 && (unicode::isdigit(text[previous - 1]) || text[previous - 1] == U'°' ||
                                     strings::contains(kPrimes, text[previous - 1]));
  return !coordinate && number.integer.size() <= 3 && number.fraction.size() <= 2 && !number.fraction.ends_with(U'0') &&
         is_inch_mark(text, number.span.end);
}
} // namespace

UnitPattern::UnitPattern(const Notation& notation)
    : Pattern(Kind::UNIT),
      notation_(notation),
      letters_(single_letters(notation.units, true)),
      per_(keys_of(notation.per)) {
  notation_.units = single_letters(notation.units, false);
}

std::optional<Match> UnitPattern::match(std::u32string_view text, size_t position) const {
  for (auto& numbers : amounts_at(text, position, notation_)) {
    size_t end = numbers.back().span.end;

    auto unit_at = [&](size_t start, const Keys& units) -> std::optional<Match> {
      for (auto unit : keys_at(text, start, units)) {
        size_t unit_end = start + unit.size();
        if (!is_clear_after(text, unit_end, U"'") || (unit == U"″" && !is_inches(text, position, numbers.back()))) {
          continue;
        }
        // 1980s, '80s: a decade, not seconds (nor pages, Icelandic s.)
        const Number& n = numbers.back();
        bool apostrophe = position > 0 && strings::contains(kPrimes, text[position - 1]);
        if ((unit == U"s" || unit == U"s.") && start == end && numbers.size() == 1 && n.fraction.empty() &&
            n.integer.ends_with(U'0') && (n.integer.size() == 4 || (n.integer.size() == 2 && apostrophe))) {
          continue;
        }
        if (unit == U"s" && !notation_.whole_seconds && n.fraction.empty() && !follows_units(text, position, U"mh")) {
          continue;
        }
        // b: 35 h: 44: a letter before a colon and a number is a label; Lexus UX 250h: a letter glued to the number of
        // a model, after its capitals
        if (unit.size() == 1 && unicode::islower(unit[0])) {
          bool label =
              unit_end < text.size() && text[unit_end] == U':' && is_digit_after(text, skip_space(text, unit_end + 1));
          size_t word_end = position > 0 && text[position - 1] == U' ' ? position - 1 : 0, word = word_end;
          while (word > 0 && unicode::isupper(text[word - 1])) {
            word--;
          }
          bool model = start == end && word_end >= word + 2 && is_clear_before(text, word);
          if (label || model) {
            continue;
          }
        }
        // 1h 5m 10s: an m after hours is minutes, read as the language's min
        bool minutes = unit == U"m" && std::ranges::find(notation_.units, U"min") != notation_.units.end() &&
                       follows_units(text, position, U"h") && (unit_end == text.size() || text[unit_end] == U' ');
        // A dot closing both the unit and the text stays with the text: 5 Min.
        if (unit.ends_with(U'.') && is_sentence_end(text, unit_end)) {
          unit_end--;
        }
        return with_per(text,
                        {.kind = Kind::UNIT,
                         .span = {position, unit_end},
                         .numbers = numbers,
                         .unit = minutes ? std::u32string_view(U"min") : unit},
                        per_);
      }
      return std::nullopt;
    };

    // A unit after an optional space (5 kg, 5kg), or a single letter after a space (230 V)
    for (size_t start : {skip_space(text, end), end}) {
      if (auto unit = unit_at(start, notation_.units)) {
        return unit;
      }
    }
    if (end < text.size() && unicode::isspace(text[end])) {
      if (auto unit = unit_at(end + 1, letters_)) {
        return unit;
      }
    }
  }
  return std::nullopt;
}

CompoundPattern::CompoundPattern(const Notation& notation) : Pattern(Kind::COMPOUND), notation_(notation) {}

std::optional<Match> CompoundPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, kAmountBoundaries)) {
    return std::nullopt;
  }

  for (auto& number : numbers_at(text, position, notation_.group_separators, notation_.decimal_separators)) {
    size_t hyphen = number.span.end;
    if (hyphen + 1 >= text.size() || text[hyphen] != U'-' || !unicode::is_latin(text[hyphen + 1])) {
      continue;
    }
    size_t end = hyphen + 1;
    while (end < text.size() && unicode::is_latin(text[end])) {
      end++;
    }
    return Match{.kind = Kind::COMPOUND,
                 .span = {position, end},
                 .numbers = {number},
                 .suffix = text.substr(hyphen + 1, end - hyphen - 1)};
  }
  return std::nullopt;
}

std::optional<Match> SpacedCodePattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position)) {
    return std::nullopt;
  }
  auto code_char = [](char32_t c) { return unicode::isdigit(c) || (c >= U'A' && c <= U'Z'); };
  std::vector<std::u32string_view> groups;
  size_t end = position;
  while (end < text.size() && code_char(text[end])) {
    size_t start = end;
    while (end < text.size() && code_char(text[end])) {
      end++;
    }
    groups.push_back(text.substr(start, end - start));
    if (end + 1 >= text.size() || text[end] != U' ' || !code_char(text[end + 1])) {
      break;
    }
    end++;
  }
  if (groups.size() < 3) {
    return std::nullopt;
  }
  auto digits = [](std::u32string_view group) { return std::ranges::all_of(group, unicode::isdigit); };
  auto mixed = [&digits](std::u32string_view group) {
    return !digits(group) && std::ranges::any_of(group, unicode::isdigit);
  };
  bool grouped = groups[0].size() <= 3 &&
                 std::all_of(groups.begin() + 1, groups.end(), [](auto group) { return group.size() == 3; });
  bool lettered = groups.size() >= 4 && std::ranges::any_of(groups, mixed) && std::ranges::any_of(groups, digits);
  bool numeric = groups.size() >= 3 && std::ranges::all_of(groups, digits) && !grouped &&
                 std::ranges::any_of(groups, [](auto group) { return group.size() >= 3 && group[0] == U'0'; });
  if (!is_clear_after(text, end) || std::ranges::any_of(groups, [](auto group) { return group.size() > 6; }) ||
      !(lettered || numeric)) {
    return std::nullopt;
  }
  return Match{.kind = Kind::CODE, .span = {position, end}, .separator = U' '};
}

std::optional<Match> CodePattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U"'.-")) {
    return std::nullopt;
  }

  // A token of word characters, apostrophes, dots and hyphens, with both a digit and a Latin letter
  size_t start = text[position] == U'.' ? position + 1 : position;
  // A decimal comma after the number starting it, so the code takes the whole decimal: 6,3procent; only letters
  // follow its decimals, to the end of the code and of a list (not 18,33b-37, 610,640C,620NCP)
  auto decimal_comma = [&](size_t i) {
    if (text[i] != U',' || !strings::contains(notation_.decimal_separators, U',') || i <= start ||
        digits_end(text, start) != i || !is_digit_after(text, i + 1)) {
      return false;
    }
    size_t letters = digits_end(text, i + 1), end = letters;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    return end > letters &&
           (end == text.size() || !(unicode::isword(text[end]) || text[end] == U'\'' || text[end] == U'-' ||
                                    ((text[end] == U'.' || text[end] == U',') && is_digit_after(text, end + 1))));
  };
  bool digit = false, letter = false;
  for (size_t i = start; i < text.size() && (unicode::isword(text[i]) || text[i] == U'\'' || text[i] == U'.' ||
                                             text[i] == U'-' || decimal_comma(i));
       ++i) {
    digit |= unicode::isdigit(text[i]);
    letter |= unicode::is_latin(text[i]);
  }
  if (!digit || !letter || start >= text.size() || !unicode::isword(text[start])) {
    return std::nullopt;
  }

  // A dot only continues it before a digit: H.264
  size_t end = start + 1;
  while (end < text.size() && (unicode::isword(text[end]) || text[end] == U'\'' || text[end] == U'-' ||
                               (text[end] == U'.' && is_digit_after(text, end + 1)) || decimal_comma(end))) {
    end++;
  }
  return Match{.kind = Kind::CODE, .span = {position, end}};
}

NumberPattern::NumberPattern(const Notation& notation) : Pattern(Kind::NUMBER), notation_(notation) {}

std::optional<Match> NumberPattern::match(std::u32string_view text, size_t position) const {
  // 1,5, $1,5 where a comma is no decimal mark: the 5 is a number of its own
  bool listed = position >= 1 && text[position - 1] == U',' && !strings::contains(notation_.decimal_separators, U',');
  if (!is_clear_before(text, position, kNumberBoundaries) && !listed) {
    return std::nullopt;
  }

  for (auto& number : numbers_at(text, position, notation_.group_separators, notation_.decimal_separators)) {
    if (is_clear_after(text, number.span.end)) {
      return Match{.kind = Kind::NUMBER, .span = number.span, .numbers = {number}};
    }
  }

  // .5: a fraction without its integer part
  if (text[position] == U'.' && strings::contains(notation_.decimal_separators, U'.') &&
      is_digit_after(text, position + 1)) {
    size_t end = digits_end(text, position + 1);
    if (is_clear_after(text, end)) {
      Number number{.span = {position, end},
                    .fraction = std::u32string(text.substr(position + 1, end - position - 1)),
                    .decimal_mark = U'.'};
      return Match{.kind = Kind::NUMBER, .span = number.span, .numbers = {number}};
    }
  }
  return std::nullopt;
}

// ---------------------------------
// ----- Configurable patterns -----
// ---------------------------------

DatePattern::DatePattern(DateFormat format) : Pattern(Kind::DATE), format_(std::move(format)) {}

std::optional<Match> DatePattern::match(std::u32string_view text, size_t position) const {
  // A letter may touch the date (complete() checks its year)
  bool glued = position > 0 && unicode::isalpha(text[position - 1]);
  size_t day_end = digits_end(text, position);
  if ((!glued && !is_clear_before(text, position, format_.boundaries)) || day_end == position ||
      day_end > position + 2 || day_end >= text.size() || !strings::contains(format_.separators, text[day_end])) {
    return std::nullopt;
  }

  char32_t separator = text[day_end];
  size_t month = format_.spaced ? skip_space(text, day_end + 1) : day_end + 1;
  size_t month_end = digits_end(text, month);
  Number month_number = digits_at(text, month);
  if (month_end == month && !format_.months.empty()) {
    // 23/Ago/2013: the name of the month, or its first three letters or more
    while (month_end < text.size() && unicode::isalpha(text[month_end])) {
      month_end++;
    }
    std::u32string name = strings::to_lower(text.substr(month, month_end - month));
    auto it = std::ranges::find_if(format_.months, [&](const auto& m) { return m.starts_with(name); });
    if (name.size() < 3 || it == format_.months.end()) {
      return std::nullopt;
    }
    month_number = {.span = {month, month_end},
                    .integer = to_digits(static_cast<uint64_t>(it - format_.months.begin()) + 1)};
  } else if (month_end == month || month_end > month + 2) {
    return std::nullopt;
  }

  Match date{.kind = Kind::DATE, .numbers = {digits_at(text, position), month_number}, .separator = separator};
  int d = small_value(date.numbers[0].integer), m = small_value(date.numbers[1].integer);
  if (d < 1 || d > 31 || m < 1 || m > 12) {
    return std::nullopt;
  }
  date.span.begin = position;

  // A closing separator always follows the month (1.5.), otherwise only before a year (12/05/2024)
  bool closed = month_end < text.size() && text[month_end] == separator;
  if (format_.closing_separator && !closed) {
    return std::nullopt;
  }

  // With a year first, then (if allowed) without it
  if (closed) {
    // 7. 6. 2019: a spaced date may also have a space before a four-digit year
    size_t year = month_end + 1;
    if (format_.spaced && digits_end(text, skip_space(text, year)) == skip_space(text, year) + 4) {
      year = skip_space(text, year);
    }
    size_t length = digits_end(text, year) - year;
    if (length == 4 || (length == 2 && format_.short_year)) {
      Match dated = date;
      dated.numbers.push_back(digits_at(text, year));
      std::u32string& digits = dated.numbers.back().integer;
      if (length == 2 && (small_value(digits) < format_.year_pivot || format_.full_years)) {
        digits.insert(0, small_value(digits) < format_.year_pivot ? U"20" : U"19");
      }
      if (auto result = complete(text, dated, year + length)) {
        return result;
      }
    }
  }
  // A named month needs no year: (19.ago)
  bool named = !unicode::isdigit(text[month]);
  if (format_.year_required && !named) {
    size_t dash = skip_space(text, month_end);
    // 23/09, and 01/07 before a word and 30/09 (01/07 to 30/09): a day above 12 tells a date apart from a fraction;
    // but not after an acronym, which names a model (DLAK 23/12)
    size_t acronym_end = position > 0 && text[position - 1] == U' ' ? position - 1 : position, acronym = acronym_end;
    while (acronym > 0 && unicode::isupper(text[acronym - 1])) {
      acronym--;
    }
    bool coded = acronym_end - acronym >= 2 && (acronym == 0 || !unicode::isalpha(text[acronym - 1]));
    if (format_.day_first && separator == U'/' && (dash == text.size() || text[dash] != U'-') && !coded) {
      size_t word = dash;
      while (word < text.size() && unicode::isalpha(text[word])) {
        word++;
      }
      bool padded = day_end == position + 2 && month_end == month + 2 && dash > month_end && word > dash;
      auto to = padded ? match(text, skip_space(text, word)) : std::nullopt;
      return is_day_month(date) || (to && is_day_month(*to)) ? complete(text, date, month_end) : std::nullopt;
    }
    // 21/11-18/12: a range of days of months needs no year. Its numbers are both days and months. Only with
    // slashes (3.5-5.6 is decimals), in order, and with a day above its month (1/6-1/3 is fractions).
    if (separator != U'/' || dash == text.size() || text[dash] != U'-') {
      return std::nullopt;
    }
    size_t day = skip_space(text, dash + 1);
    size_t to_day_end = digits_end(text, day);
    if (to_day_end == day || to_day_end > day + 2 || to_day_end >= text.size() || text[to_day_end] != separator) {
      return std::nullopt;
    }
    size_t to_month_end = digits_end(text, to_day_end + 1);
    int to_d = small_value(text.substr(day, to_day_end - day));
    int to_m = small_value(text.substr(to_day_end + 1, to_month_end - to_day_end - 1));
    if (to_month_end == to_day_end + 1 || to_month_end > to_day_end + 3 || to_d < 1 || to_d > 31 || to_m < 1 ||
        to_m > 12 || to_m * 100 + to_d <= m * 100 + d || (d <= m && to_d <= to_m)) {
      return std::nullopt;
    }
    date.numbers.push_back(digits_at(text, day));
    date.numbers.push_back(digits_at(text, to_day_end + 1));
    return complete(text, date, to_month_end);
  }
  return complete(text, date, format_.closing_separator ? month_end + 1 : month_end);
}

std::optional<Match> DatePattern::complete(std::u32string_view text, Match date, size_t position) const {
  // Letters may touch a date with a four-digit year (as written), on either side: Amora01/09/2015, 04/08/2006L'UE
  bool full_year = date.numbers.size() == 3 && date.numbers[2].span.end - date.numbers[2].span.begin == 4;
  if (!full_year && date.span.begin > 0 && unicode::isalpha(text[date.span.begin - 1])) {
    return std::nullopt;
  }

  // An abbreviation after the year: 2024 r.
  if (date.numbers.size() == 3) {
    size_t suffix = skip_space(text, position);
    for (auto key : keys_at(text, suffix, format_.suffixes)) {
      size_t end = suffix + key.size();
      if (is_clear_after(text, end) && !is_digit_after(text, end, format_.boundaries)) {
        // A dot closing both the abbreviation and the sentence stays with the sentence
        date.suffix = key;
        date.span.end = key.ends_with(U'.') && is_sentence_end(text, end, true) ? end - 1 : end;
        return date;
      }
    }
  }

  bool letter = full_year && position < text.size() && unicode::isalpha(text[position]);
  if ((!is_clear_after(text, position) && !letter) || is_digit_after(text, position, format_.boundaries)) {
    return std::nullopt;
  }
  date.span.end = position;
  return date;
}

std::optional<Match> InternationalPhonePattern::match(std::u32string_view text, size_t position) const {
  if (text[position] != U'+' || !is_clear_before(text, position)) {
    return std::nullopt;
  }

  // 1. The country code: one to three digits
  Number country = digits_at(text, position + 1);
  if (country.integer.empty() || country.integer.size() > 3) {
    return std::nullopt;
  }
  Match phone{.kind = Kind::INTERNATIONAL_PHONE, .numbers = {country}};
  size_t end = country.span.end, length = country.integer.size();

  // 2. Groups of digits, each after a space, a hyphen or a dot, or in parentheses: +44 (0)20 7946-0958
  for (bool closed = false; end < text.size();) {
    size_t next = strings::contains(std::u32string_view(U" -."), text[end]) ? end + 1 : end;
    bool parenthesized = next < text.size() && text[next] == U'(';
    Number group = digits_at(text, next + parenthesized);
    size_t group_end = group.span.end;
    if (group.integer.empty() || (next == end && !parenthesized && !closed) ||
        (parenthesized && (group_end >= text.size() || text[group_end] != U')'))) {
      break;
    }
    phone.numbers.push_back(group);
    end = group_end + parenthesized;
    length += group.integer.size();
    closed = parenthesized; // (0)20: a group may follow a closing parenthesis directly
  }

  // 3. A whole number: 8 to 15 digits, as numbering plans allow
  if (phone.numbers.size() < 2 || length < 8 || length > 15 || !is_clear_after(text, end) ||
      is_digit_after(text, end, U".,")) {
    return std::nullopt;
  }
  phone.span = {position, end};
  return phone;
}

PhonePattern::PhonePattern(PhoneFormat format) : Pattern(Kind::PHONE), format_(std::move(format)) {}

std::optional<Match> PhonePattern::match(std::u32string_view text, size_t position) const {
  // Nor the rest of a number: the 000 000 of 1 000 000, the 000 428 of 0,000 428
  bool rest = position >= 2 && unicode::isdigit(text[position - 2]) &&
              strings::contains(std::u32string_view(U" .,"), text[position - 1]);
  if (!is_clear_before(text, position, format_.boundaries) || rest) {
    return std::nullopt;
  }

  // With its optional prefix first (1-555-...), then without it
  if (!format_.prefix.empty() && text.substr(position).starts_with(format_.prefix)) {
    if (auto phone = groups_at(text, position, position + format_.prefix.size())) {
      return phone;
    }
  }
  return groups_at(text, position, position);
}

std::optional<Match> PhonePattern::groups_at(std::u32string_view text, size_t start, size_t position) const {
  Match phone{.kind = Kind::PHONE};

  // (555) 123-4567: the parenthesis opens the first group
  bool parenthesized = format_.parenthesized;
  if (parenthesized) {
    if (position >= text.size() || text[position] != U'(') {
      return std::nullopt;
    }
    position++;
  }

  for (size_t i = 0; i < format_.groups.size(); ++i) {
    // The separator before a group, which a closing parenthesis replaces
    bool after_parenthesis = i == 1 && parenthesized;
    if (i > 0 && !after_parenthesis && position < text.size() &&
        strings::contains(format_.separators, text[position])) {
      phone.separator = phone.separator ? phone.separator : text[position];
      position++;
    } else if (i > 0 && !after_parenthesis && !format_.optional_separators) {
      return std::nullopt;
    }
    if (i == 0 && format_.leading_zero && (position >= text.size() || text[position] != U'0')) {
      return std::nullopt;
    }

    // Without separators, a run of digits splits into groups of their longest length
    auto [shortest, longest] = format_.groups[i];
    size_t length = digits_end(text, position) - position;
    length = format_.optional_separators ? std::min(length, longest) : length;
    if (length < shortest || length > longest) {
      return std::nullopt;
    }
    phone.numbers.push_back(
        {.span = {position, position + length}, .integer = std::u32string(text.substr(position, length))});
    position += length;

    if (i == 0 && parenthesized) {
      if (position >= text.size() || text[position] != U')') {
        return std::nullopt;
      }
      position = skip_space(text, position + 1);
      if (position < text.size() && text[position] == U'-') {
        position++; // (123)-123-5678
      }
    }
  }

  if (!is_clear_after(text, position, format_.closing) || is_digit_after(text, position, U".,")) {
    return std::nullopt;
  }
  phone.span = {start, position};
  return phone;
}

SuffixPattern::SuffixPattern(Kind kind, Keys suffixes, SuffixFormat format)
    : Pattern(kind), suffixes_(std::move(suffixes)), format_(std::move(format)) {}

std::optional<Match> SuffixPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, format_.boundaries)) {
    return std::nullopt;
  }

  // '90s: an apostrophe before the digits
  size_t digits = format_.apostrophes && text[position] == U'\'' ? position + 1 : position;
  size_t end = digits_end(text, digits);
  if (end == digits) {
    return std::nullopt;
  }

  // 90's, 1 º: an apostrophe or a space before the suffix
  size_t suffix = end;
  if (format_.apostrophes && suffix < text.size() && text[suffix] == U'\'') {
    suffix++;
  }
  if (format_.space) {
    suffix = skip_space(text, suffix);
  }

  for (auto key : keys_at(text, suffix, suffixes_)) {
    size_t suffix_end = suffix + key.size();
    if (format_.word_end && !is_clear_after(text, suffix_end)) {
      continue;
    }
    // A dot closing both the suffix and the sentence stays with the sentence: 2020 r.
    if (format_.sentence_dot && key.ends_with(U'.') && is_sentence_end(text, suffix_end, true)) {
      suffix_end--;
    }
    return Match{.kind = kind(), .span = {position, suffix_end}, .numbers = {digits_at(text, digits)}, .suffix = key};
  }
  return std::nullopt;
}

std::optional<Match> SecondsPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, loose_ ? U".,:" : U".,")) {
    return std::nullopt;
  }
  Match time{.kind = Kind::TIME, .separator = U':'};
  size_t end = position;
  for (size_t i = 0; i < 3; ++i) {
    if (i > 0) {
      if (end >= text.size() || text[end] != U':') {
        return std::nullopt;
      }
      end++;
    }
    size_t length = digits_end(text, end) - end;
    if (length < (i == 0 ? 1 : 2) || length > 2) {
      return std::nullopt;
    }
    time.numbers.push_back(digits_at(text, end));
    end += length;
  }
  if (!is_clear_after(text, end) || is_digit_after(text, end, U".,:") || (!loose_ && value(time.numbers[2]) > 59)) {
    return std::nullopt;
  }
  time.span = {position, end};
  size_t word = skip_space(text, end);
  for (auto key : keys_at(text, word, suffixes_)) {
    if (is_clear_after(text, word + key.size())) {
      time.span.end = word + key.size();
      time.suffix = key;
      break;
    }
  }
  return time;
}

namespace {
// Whether a single mark of minutes or feet stands at a position.
bool prime_at(std::u32string_view text, size_t position) {
  return position < text.size() && strings::contains(kPrimes, text[position]) && double_prime_at(text, position) == 0;
}

// Whether a single quotation is open before a position, so that a mark there closes it ('Hera Pheri 3') rather than
// follows a number; an apostrophe within a word (l'homme) is no quote. Double quotations: in_double_quotation.
bool in_single_quotation(std::u32string_view text, size_t position) {
  int open = 0;
  for (size_t i = 0; i < position; ++i) {
    char32_t c = text[i];
    bool spaced = i == 0 || unicode::isspace(text[i - 1]) || text[i - 1] == U'(';
    bool word = i + 1 < text.size() && unicode::isalnum(text[i + 1]);
    if (c == U'‘' || (strings::contains(std::u32string_view(U"'’´"), c) && spaced && word)) {
      open++;
    } else if (strings::contains(std::u32string_view(U"'’′´"), c) && !spaced && !word && open > 0) {
      open--;
    }
  }
  return open > 0;
}

// The text around a number from `begin` to `end`: from `before` words ahead of it to `after` words past its end,
// where its cues stand.
std::u32string_view around(std::u32string_view text, size_t begin, size_t end, int before, int after) {
  for (int spaces = 0; begin > 0 && spaces < before; --begin) {
    spaces += unicode::isspace(text[begin - 1]) ? 1 : 0;
  }
  for (int spaces = 0; end < text.size() && spaces < after; ++end) {
    spaces += unicode::isspace(text[end]) ? 1 : 0;
  }
  return text.substr(begin, end - begin);
}
} // namespace

std::optional<Match> DurationCuePattern::match(std::u32string_view text, size_t position) const {
  if (cues_.empty() || !is_clear_before(text, position, U".,:/-")) {
    return std::nullopt;
  }
  Match time{.kind = Kind::TIME, .separator = U'′'};
  size_t end = position;
  for (size_t i = 0; i < 3 && (i == 0 || (end + 1 < text.size() && text[end] == U':')); ++i) {
    size_t start = i == 0 ? end : end + 1, digits = digits_end(text, start);
    if (digits == start || (i == 0 ? digits - start > 2 : digits - start != 2)) {
      return std::nullopt;
    }
    size_t first = start;
    while (first + 1 < digits && text[first] == U'0') {
      first++;
    }
    time.numbers.push_back(digits_at(text, first));
    end = digits;
  }
  size_t count = time.numbers.size();
  if (count < 2 || is_digit_after(text, end, U".,:") || !is_clear_after(text, end) ||
      std::any_of(time.numbers.begin() + 1, time.numbers.end(), [](const Number& n) { return value(n) > 59; })) {
    return std::nullopt;
  }
  // 48:12 Minuten: minutes and seconds, with their word
  size_t next = skip_space(text, end);
  auto minutes = count == 2 ? keys_at(text, next, minutes_) : std::vector<std::u32string_view>{};
  bool unit = !minutes.empty() && is_clear_after(text, next + minutes[0].size());
  // dauerte 1:42, 48:12 long: a cue right before it, or among the two words after it short of a mark; but not trvat do
  // 13:00 (until), nor 9:14 SEČ (trval 5 hodin)
  auto cue = [this](std::u32string_view word) {
    std::u32string bare = bare_word(word);
    return std::ranges::any_of(cues_, [&bare](const auto& cue) { return bare.starts_with(cue); });
  };
  auto before = last_words(text.substr(0, position), 4);
  bool spaced = position > 0 && unicode::isspace(text[position - 1]) && !before.empty();
  bool cued = spaced && cue(before.back());
  // duur van 3:47: a phrase's cue among the three words before its link
  for (size_t p = 0; spaced && !cued && p < phrases_.size(); ++p) {
    auto words = strings::split(phrases_[p], U' ');
    if (!unicode::isalnum(before.back().back()) || !bare_word(before.back()).starts_with(words[1])) {
      continue;
    }
    for (size_t i = before.size() - 1; i-- > 0 && unicode::isalnum(before[i].back()) && !cued;) {
      std::u32string bare = bare_word(before[i]);
      if (bare != words[0] && bare.starts_with(words[1])) {
        break;
      }
      cued = bare == words[0];
    }
  }
  for (auto word : first_words(text.substr(end), 2)) {
    if (cued || !unicode::isalnum(word.front())) {
      break;
    }
    cued = cue(word);
    if (!unicode::isalnum(word.back())) {
      break;
    }
  }
  if (!unit && !cued) {
    return std::nullopt;
  }
  time.unit = count == 3 ? U"h" : U"min";
  while (time.numbers.size() > 1 && value(time.numbers.back()) == 0) {
    time.numbers.pop_back();
  }
  // 48:12 Min. später: the abbreviation's dot is the word's, unless it also ends the sentence
  size_t stop = unit ? next + minutes[0].size() : end;
  if (unit && stop < text.size() && text[stop] == U'.' && !is_sentence_end(text, stop + 1, true)) {
    stop++;
  }
  time.span = {position, stop};
  return time;
}

std::optional<Match> HourRangePattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U".,:-/")) {
    return std::nullopt;
  }
  Match range{.kind = Kind::TIME, .suffix = U"h", .separator = U'-'};
  size_t end = position;
  for (size_t i = 0; i < 2; i++) {
    size_t digits = digits_end(text, end);
    if (digits == end || digits - end > 2 || value(digits_at(text, end)) > 24) {
      return std::nullopt;
    }
    range.numbers.push_back(digits_at(text, end));
    bool hour = digits < text.size() && text[digits] == U'h';
    end = digits + (hour ? 1 : 0);
    // 9h-17h, 9-17h: the second hour has its h
    if (i == 0 ? end >= text.size() || text[end] != U'-' : !hour) {
      return std::nullopt;
    }
    end += i == 0 ? 1 : 0;
  }
  if (!is_clear_after(text, end)) {
    return std::nullopt;
  }
  range.span = {position, end};
  return range;
}

std::optional<Match> CoordinatePattern::match(std::u32string_view text, size_t position) const {
  size_t degrees_end = digits_end(text, position);
  if (!is_clear_before(text, position, kNumberBoundaries) || degrees_end == position || degrees_end > position + 3 ||
      degrees_end >= text.size() || text[degrees_end] != U'°') {
    return std::nullopt;
  }
  size_t minutes = skip_space(text, degrees_end + 1);
  size_t minutes_end = digits_end(text, minutes);
  if (minutes_end == minutes || minutes_end > minutes + 2 ||
      small_value(text.substr(minutes, minutes_end - minutes)) > 59 || !prime_at(text, minutes_end)) {
    return std::nullopt;
  }
  Match coordinate{
      .kind = Kind::TIME, .numbers = {digits_at(text, position), digits_at(text, minutes)}, .separator = U'°'};
  // A compass letter at a position, after an optional space: N, V
  auto compass_at = [&](size_t at) -> std::u32string_view {
    size_t start = skip_space(text, at);
    for (auto key : keys_at(text, start, compass_)) {
      if (is_clear_after(text, start + key.size())) {
        return key;
      }
    }
    return {};
  };
  size_t end = minutes_end + 1;
  size_t seconds = skip_space(text, end);
  size_t seconds_end = digits_end(text, seconds);
  Number second = digits_at(text, seconds);
  // 46,13" or 10.2": seconds with a fraction, before their mark
  if (seconds_end + 1 < text.size() && (text[seconds_end] == U',' || text[seconds_end] == U'.') &&
      unicode::isdigit(text[seconds_end + 1]) && double_prime_at(text, digits_end(text, seconds_end + 1)) > 0) {
    second.decimal_mark = text[seconds_end];
    second.span.end = digits_end(text, seconds_end + 1);
    second.fraction = text.substr(seconds_end + 1, second.span.end - seconds_end - 1);
  }
  size_t mark = double_prime_at(text, second.span.end);
  if (seconds_end > seconds && seconds_end <= seconds + 2 && (mark > 0 || !compass_at(seconds_end).empty())) {
    coordinate.numbers.push_back(second);
    end = second.span.end + mark;
  }
  if (auto compass = compass_at(end); !compass.empty()) {
    coordinate.suffix = compass;
    end = skip_space(text, end) + compass.size();
  }
  coordinate.span = {position, end};
  return coordinate;
}

std::optional<Match> PrimePattern::match(std::u32string_view text, size_t position) const {
  // Not within a number (39 404'', 7:00", RJ-116", R$5,00"), nor the minutes or seconds of coordinates: 43°39'38",
  // 19°01' 29", 134° 41′26″
  size_t previous = position > 0 && unicode::isspace(text[position - 1]) ? position - 1 : position;
  bool follows = previous > 0 && (unicode::isdigit(text[previous - 1]) || text[previous - 1] == U'°' ||
                                  strings::contains(kPrimes, text[previous - 1]));
  if (!is_clear_before(text, position, U".,:-'’′´°$€£") || follows) {
    return std::nullopt;
  }
  size_t end = digits_end(text, position);
  if (end == position || end - position > 3) {
    return std::nullopt;
  }
  Match time{.kind = Kind::TIME, .numbers = {digits_at(text, position)}, .separator = U'′'};
  auto ending = [&](size_t at, std::u32string_view unit) -> std::optional<Match> {
    // Not before another mark or a hyphen: 20"', 1/4-20"-Gewinde; but after feet or two or three numbers, a mark may
    // close an open quotation: "I'm 5'5"", she said; “and 6'”
    bool marked = at < text.size() && (strings::contains(kPrimes, text[at]) ||
                                       strings::contains(kDoublePrimes, text[at]) || text[at] == U'-');
    bool closes = (time.numbers.size() > 1 || unit == U"ft") && at < text.size() &&
                  strings::contains(kClosingQuotes, text[at]) && is_clear_after(text, at + 1) &&
                  in_double_quotation(text, position);
    if (!closes && (!is_clear_after(text, at) || is_digit_after(text, at, U".,") || marked)) {
      return std::nullopt;
    }
    time.span = {position, at};
    time.unit = unit;
    return time;
  };

  // 2h11'13", 2h 30': hours and minutes, and maybe seconds
  if (end < text.size() && text[end] == U'h') {
    size_t minutes = skip_space(text, end + 1);
    size_t minutes_end = digits_end(text, minutes);
    if (minutes_end == minutes || minutes_end - minutes > 2 || !prime_at(text, minutes_end)) {
      return std::nullopt;
    }
    time.numbers.push_back(digits_at(text, minutes));
    end = minutes_end + 1;
    size_t seconds_end = digits_end(text, end);
    if (seconds_end - end == 2 && double_prime_at(text, seconds_end)) {
      time.numbers.push_back(digits_at(text, end));
      end = seconds_end + double_prime_at(text, seconds_end);
    } else if (!cued(text, cues_)) {
      return std::nullopt; // 10h15' may be a clock time
    }
    return ending(end, U"h");
  }

  // 3'16", 1'27"23, 5'9", 18' 7.75", 26'8: minutes and seconds, or feet and inches
  if (prime_at(text, end)) {
    size_t second = skip_space(text, end + 1);
    for (const Number& number : numbers_at(text, second, U"", decimals_)) {
      size_t mark = double_prime_at(text, number.span.end);
      size_t after = number.span.end + mark;
      size_t fraction_end = digits_end(text, after);
      // Digits right after the seconds are their fraction, and make it a time even in feet: 1'27"23
      bool timed = mark && number.fraction.empty() && fraction_end > after && fraction_end - after <= 3;
      // Mam 5'5" wzrostu: feet and inches by a word of height, unless the text is about time
      bool height = !feet_ && mark && number.fraction.empty() && value(number) < 12 && !cued(text, cues_) &&
                    cued(around(text, position, number.span.end + mark, 8, 4), heights_);
      // 5'30": no inches, so minutes and seconds
      bool no_inches = mark && number.fraction.empty() && value(number) >= 12;
      bool marked = mark && number.integer.size() <= 2 && value(number) < (feet_ && !timed && !no_inches ? 12 : 60);
      // 26'8 x 17'5: inches without their mark
      bool bare = feet_ && !mark && second == end + 1 && number.fraction.empty() && number.integer.size() <= 2 &&
                  value(number) < 12 && !prime_at(text, number.span.end);
      if (!marked && !bare) {
        continue;
      }
      time.numbers.push_back(number);
      if (timed) {
        time.numbers.back().fraction = text.substr(after, fraction_end - after);
        time.numbers.back().span.end = fraction_end;
        return ending(fraction_end, U"min");
      }
      if ((feet_ || height) && !no_inches) {
        return ending(after, U"ft");
      }
      if (!number.fraction.empty() || !(no_inches || cued(text, cues_))) {
        return std::nullopt;
      }
      return ending(after, U"min");
    }
    // 400': feet, unless the mark closes a quotation
    if (in_single_quotation(text, end)) {
      return std::nullopt;
    }
    if (!feet_) {
      // durante más de 10': minutes, by a cue among the three words before it or after it
      return cued(around(text, position, end + 1, 4, 4), minutes_) ? ending(end + 1, U"min") : std::nullopt;
    }
    time.kind = Kind::UNIT;
    return ending(end + 1, U"ft");
  }

  // 23"42: seconds and their fraction; 18'', 5.7": inches, or seconds in a text about time
  for (const Number& number : numbers_at(text, position, U"", decimals_)) {
    size_t mark = double_prime_at(text, number.span.end);
    // Inches have up to two decimals, without a trailing zero: 5.7", but 20.00" and 3.500" are no inches
    if (!mark || !inches_ || number.fraction.size() > 2 || number.fraction.ends_with(U'0')) {
      continue;
    }
    time.numbers = {number};
    size_t after = number.span.end + mark;
    size_t fraction_end = digits_end(text, after);
    if (fraction_end > after) {
      if (feet_ || !number.fraction.empty() || fraction_end - after > 3) {
        return std::nullopt;
      }
      time.numbers[0].fraction = text.substr(after, fraction_end - after);
      time.numbers[0].span.end = fraction_end;
      return ending(fraction_end, U"s");
    }
    // „telewizor 55"”: inches, then the mark that closes the quotation
    if (after < text.size() && strings::contains(kClosingQuotes, text[after]) && is_clear_after(text, after + 1)) {
      time.kind = Kind::UNIT;
      time.span = {position, after};
      time.unit = U"″";
      return time;
    }
    if (!is_inch_mark(text, number.span.end)) {
      return std::nullopt; // the mark closes a quotation: "Halo Wars 2", Redmi 7”
    }
    // 23″ de retard, sous les 49″: a cue among the eight words before it or the three after it
    if (number.fraction.empty() && cued(around(text, position, after, 8, 4), cues_)) {
      return ending(after, U"s");
    }
    time.kind = Kind::UNIT;
    return ending(after, U"″");
  }
  return std::nullopt;
}

bool PrimePattern::cued(std::u32string_view text, const std::unordered_set<std::u32string>& cues) {
  return std::ranges::any_of(words_of(text), [&cues](auto word) {
    return cues.contains(bare_word(word)); // d'avance
  });
}

std::optional<Match> RomanOrdinalPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position)) {
    return std::nullopt;
  }
  size_t end = position;
  while (end < text.size() && strings::contains(std::u32string_view(U"IVXLCDM"), text[end])) {
    end++;
  }
  std::u32string_view numeral = text.substr(position, end - position);
  auto value = roman_value(numeral);
  if (!value || (numeral.size() == 1 && numeral != U"I" && numeral != U"V" && numeral != U"X")) {
    return std::nullopt;
  }
  for (auto suffix : keys_at(text, end, suffixes_)) {
    if (is_clear_after(text, end + suffix.size())) {
      return Match{.kind = Kind::ORDINAL,
                   .span = {position, end + suffix.size()},
                   .numbers = {{.span = {position, end}, .integer = to_digits(*value)}},
                   .suffix = suffix};
    }
  }
  return std::nullopt;
}

std::optional<Match> GroupedOrdinalPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U".,")) {
    return std::nullopt;
  }
  for (const Number& number : numbers_at(text, position, group_separators_, U"")) {
    if (!number.grouped) {
      continue;
    }
    for (auto key : keys_at(text, number.span.end, suffixes_)) {
      if (is_clear_after(text, number.span.end + key.size())) {
        return Match{.kind = Kind::ORDINAL,
                     .span = {position, number.span.end + key.size()},
                     .numbers = {number},
                     .suffix = key};
      }
    }
  }
  return std::nullopt;
}

std::optional<Match> RomanPattern::match(std::u32string_view text, size_t position) const {
  if (!is_clear_before(text, position, U"'.-/")) {
    return std::nullopt;
  }
  size_t end = position;
  while (end < text.size() && strings::contains(std::u32string_view(U"IVXLCDM"), text[end])) {
    end++;
  }
  // Not a part of a longer word or code (XX-lecie, CD-ROM, MXene), unless a suffix follows: Iº is a letter
  bool marked = !keys_at(text, end, suffixes_).empty();
  if (end == position || (!is_clear_after(text, end, U"'-/") && !marked)) {
    return std::nullopt;
  }
  std::u32string_view numeral = text.substr(position, end - position);
  auto value = roman_value(numeral);
  if (!value || (numeral.size() == 1 && numeral != U"I" && numeral != U"V" && numeral != U"X")) {
    return std::nullopt;
  }

  Match roman{.kind = Kind::ROMAN,
              .span = {position, end},
              .numbers = {{.span = {position, end}, .integer = to_digits(*value)}}};
  if (dot_ && end < text.size() && text[end] == U'.' && !is_sentence_end(text, end + 1)) {
    roman.span.end = end + 1;
    roman.suffix = U".";
    return roman;
  }

  // XIX w.: a dot closing both the suffix and the sentence stays with the sentence
  size_t suffix = skip_space(text, end);
  for (auto key : keys_at(text, suffix, suffixes_)) {
    size_t suffix_end = suffix + key.size();
    if (is_clear_after(text, suffix_end)) {
      roman.span.end = key.ends_with(U'.') && is_sentence_end(text, suffix_end, true) ? suffix_end - 1 : suffix_end;
      roman.suffix = key;
      return roman;
    }
  }
  return roman;
}

std::optional<Match> OrdinalRangePattern::match(std::u32string_view text, size_t position) const {
  size_t dot = digits_end(text, position);
  auto marks = keys_at(text, dot, marks_);
  if (!is_clear_before(text, position) || dot == position || dot - position > 2 || marks.empty()) {
    return std::nullopt;
  }
  // Normalize leaves a dash after a dot spaced: 17.–18. is 17. - 18. here
  size_t second = dot + marks[0].size();
  for (std::u32string_view part : {U" ", U"-", U" "}) {
    if (std::u32string_view(text).substr(second).starts_with(part)) {
      second += part.size();
    } else if (part == U"-") {
      return std::nullopt;
    }
  }
  size_t end = digits_end(text, second);
  auto last = keys_at(text, end, marks_);
  if (end == second || end - second > 2 || last.empty()) {
    return std::nullopt;
  }
  return Match{.kind = Kind::ORDINAL,
               .span = {position, end + last[0].size()},
               .numbers = {digits_at(text, position), digits_at(text, second)},
               .suffix = marks[0],
               .separator = U'-'};
}

DotOrdinalPattern::DotOrdinalPattern(bool before_punctuation, bool sentence_dot)
    : Pattern(Kind::ORDINAL), before_punctuation_(before_punctuation), sentence_dot_(sentence_dot) {}

std::optional<Match> DotOrdinalPattern::match(std::u32string_view text, size_t position) const {
  size_t dot = digits_end(text, position);
  if (!is_clear_before(text, position, kNumberBoundaries) || dot == position || dot >= text.size() ||
      text[dot] != U'.') {
    return std::nullopt;
  }

  // Followed by a word, or (optionally) by a comma or the end of the text
  size_t next = dot + 1;
  while (next < text.size() && unicode::isspace(text[next])) {
    next++;
  }
  bool word = next > dot + 1 && next < text.size();
  bool punctuation = before_punctuation_ && (dot + 1 == text.size() || text[dot + 1] == U',');
  if (!word && !punctuation) {
    return std::nullopt;
  }
  size_t end = sentence_dot_ && is_sentence_end(text, dot + 1, true) ? dot : dot + 1;
  return Match{.kind = Kind::ORDINAL, .span = {position, end}, .numbers = {digits_at(text, position)}, .suffix = U"."};
}

} // namespace verbalis::numbers
