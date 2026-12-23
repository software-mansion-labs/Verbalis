#include "language.h"

#include <verbalis/numbers/scanning.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>

namespace verbalis::languages {

using text::Context;
using text::digits_end;
using text::is_clear_after;
using text::is_clear_before;
using text::join;
using text::keys_at;
using text::skip_space;
using text::WordIndex;
namespace strings = text::strings;
using numbers::code_parts;
namespace unicode = text::unicode;

PatternLanguage::PatternLanguage(Tables tables, const Notation& notation, Joiners joiners)
    : Language([&] {
        tables.units = &notation.units; // The notations are the languages' constants, which outlive them
        tables.per = &notation.per;
        return tables;
      }()),
      joiners_(std::move(joiners)),
      per_(notation.per),
      decimals_(notation.decimal_separators),
      notation_(notation),
      currencies_(notation.currencies),
      amounts_(notation.currencies) {
  amounts_.insert(amounts_.end(), notation.units.begin(), notation.units.end());
  amounts_.push_back(U"%");
  for (auto& pattern : numbers::generic_patterns(notation)) {
    patterns_.push_back({std::move(pattern), true});
  }
}

void PatternLanguage::add_pattern(std::unique_ptr<Pattern> pattern) {
  // After every pattern of an earlier kind, and every pattern of its own kind which is not generic
  Kind kind = pattern->kind();
  auto it = std::ranges::find_if(patterns_, [kind](const Entry& entry) {
    return entry.pattern->kind() > kind || (entry.pattern->kind() == kind && entry.generic);
  });
  patterns_.insert(it, {std::move(pattern), false});
}

void PatternLanguage::read_numbers(Document& document) const {
  // A draft rewritten by each pattern in turn: later patterns see the words of earlier ones
  Document draft(document.text());

  for (const auto& [pattern, generic] : patterns_) {
    std::u32string_view text = draft.text();
    WordIndex index(text);

    for (size_t position = 0; position < text.size();) {
      auto match = pattern->match(text, position);
      if (!match) {
        position++;
        continue;
      }
      // A unit is never the words of an earlier pattern: the Dutch minus of 7 − 3 (zeven min drie) isn't minutes
      if (match->kind == Kind::UNIT && draft.written({match->span.end - match->unit.size(), match->span.end})) {
        position = match->span.end;
        continue;
      }
      match->text = text.substr(match->span.begin, match->span.end - match->span.begin);
      match->context = Context(text, match->span, &index);

      if (auto words = read_match(*match); words && *words != match->text) {
        draft.replace(match->span, std::move(*words));
      }
      position = match->span.end;
    }
    draft.commit();
  }

  // Each change of the draft is an edit of the document
  for (auto& [span, words] : draft.changes()) {
    document.replace(span, std::move(words));
  }
}

bool PatternLanguage::counts_amount(const Match& match) const {
  // 11.08: digits, a decimal mark, digits
  std::u32string_view text = match.text;
  size_t mark = digits_end(text, 0);
  if (mark == 0 || mark == text.size() || !strings::contains(decimals_, text[mark]) ||
      digits_end(text, mark + 1) != text.size() || mark + 1 == text.size()) {
    return false;
  }
  return next_to_amount(match);
}

bool PatternLanguage::next_to_amount(const Match& match) const {
  std::u32string_view head = match.context.head(), tail = match.context.tail();
  size_t start = skip_space(tail, 0);
  for (auto key : keys_at(tail, start, amounts_)) {
    if (is_clear_after(tail, start + key.size())) {
      return true;
    }
  }
  if (!head.empty() && unicode::isspace(head.back())) {
    head.remove_suffix(1);
  }
  return std::ranges::any_of(currencies_, [&](const auto& currency) {
    return head.ends_with(currency) && is_clear_before(head, head.size() - currency.size());
  });
}

std::optional<std::u32string> PatternLanguage::read_match(const Match& match) const {
  if ((match.kind == Kind::DATE || match.kind == Kind::TIME) && counts_amount(match)) {
    return std::nullopt;
  }
  switch (match.kind) {
    case Kind::DATE: {
      // Node 20.11: a version, not a date (see VersionPattern)
      if (match.numbers.size() == 2 && match.separator == U'.' &&
          numbers::is_version_word(match.context.before(), notation_)) {
        return std::nullopt;
      }
      // 2020-05: the month, and the year, which the numbers read after it as they read May 2020
      if (match.separator == U'-' && match.numbers.size() == 2 && match.numbers[0].integer.size() == 4) {
        std::u32string month = month_before_year(numbers::value(match.numbers[1]));
        return month.empty() ? std::nullopt : std::optional(month + U" " + match.numbers[0].integer);
      }
      // Amora01/09/2015: words apart from the letters they touch
      auto words = read_date(match);
      std::u32string_view head = match.context.head(), tail = match.context.tail();
      if (words && !head.empty() && unicode::isalpha(head.back())) {
        words->insert(0, U" ");
      }
      if (words && !tail.empty() && unicode::isalpha(tail.front())) {
        words->push_back(U' ');
      }
      return words;
    }
    case Kind::INTERNATIONAL_PHONE:
      return read_international_phone(match);
    case Kind::PHONE:
      return read_phone(match);
    case Kind::VERSION: // v1.2.3: the v as written, apart from the words
      return unicode::isdigit(match.text[0]) ? read_version(match) :
                                               std::u32string{match.text[0], U' '} + read_version(match);
    case Kind::DIFFERENCE:
    case Kind::SUM:
    case Kind::RANGE:
    case Kind::DIMENSION:
    case Kind::SIGN:
    case Kind::RATING:
    case Kind::SCORE:
      return read_joiner(match);
    case Kind::FRACTION:
      return read_mixed_fraction(match);
    case Kind::TIME: {
      if (match.separator != U'°') {
        return match.separator == U'′' ? read_primes(match) : read_time(match);
      }
      // 86°34'N: words apart from the letter after them
      auto words = read_coordinate(match);
      if (words && !match.context.tail().empty() && unicode::isalpha(match.context.tail()[0])) {
        words->push_back(U' ');
      }
      return words;
    }
    case Kind::MONEY:
      return read_amount(match, &PatternLanguage::read_money);
    case Kind::SCALE:
      return read_amount(match, &PatternLanguage::read_scale);
    case Kind::PERCENT:
      return read_amount(match, &PatternLanguage::read_percent);
    case Kind::UNIT:
      return read_amount(match, &PatternLanguage::read_unit);
    case Kind::ORDINAL:
      return match.numbers.size() == 2 ? read_ordinal_range(match) : read_ordinal(match);
    case Kind::DECADE:
      return read_decade(match);
    case Kind::ROMAN:
      return read_roman(match);
    case Kind::COMPOUND:
      return read_compound(match);
    case Kind::CODE: {
      // INV-2026-144: each group of a code of three or more apart, with a pause between them; but not in a name with
      // lowercase letters (SARS-CoV-2). A spaced code (numbers::SpacedCodePattern) reads its digits one by one.
      bool spaced = match.separator == U' ';
      if (match.numbers.empty() && (spaced || (std::ranges::count(match.text, U'-') >= 2 &&
                                               std::ranges::none_of(match.text, unicode::islower)))) {
        std::vector<std::u32string> words;
        for (auto part : text::strings::split(match.text, spaced ? U' ' : U'-')) {
          size_t begin = match.span.begin + (part.data() - match.text.data());
          Match group = match;
          group.span = {begin, begin + part.size()};
          group.text = part;
          group.separator = 0;
          if (spaced && std::ranges::all_of(part, unicode::isdigit)) {
            std::vector<std::u32string> digits;
            for (char32_t digit : part) {
              digits.push_back(read_code_digits(std::u32string(1, digit)));
            }
            words.push_back(join(digits));
          } else {
            words.push_back(read_code(group));
          }
        }
        return join(words, U", ");
      }
      if (match.numbers.empty()) {
        return read_code(match);
      }
      // 2026-118-4409 (numbers::HyphenCodePattern): each group apart, as a number of its own, with a pause between
      std::vector<std::u32string> words;
      for (const Number& number : match.numbers) {
        Match group{.kind = Kind::NUMBER,
                    .span = number.span,
                    .text = match.text.substr(number.span.begin - match.span.begin, number.integer.size()),
                    .numbers = {number},
                    .context = match.context.at(number.span)};
        words.push_back(read_plain(group).value_or(number.integer));
      }
      return join(words, U", ");
    }
    case Kind::NUMBER:
      return read_plain(match);
  }
  return std::nullopt;
}

// ----------------------------
// ----- Default readings -----
// ----------------------------

std::optional<std::u32string> PatternLanguage::read_date(const Match& match) const {
  return read_each(match);
}

std::optional<std::u32string> PatternLanguage::read_phone(const Match& match) const {
  std::vector<std::u32string> words;
  for (const auto& group : match.numbers) {
    words.push_back(read_code_digits(group.integer));
  }
  return join(words);
}

std::optional<std::u32string> PatternLanguage::read_fraction(const Match& match) const {
  Match fraction = match;
  fraction.numbers.erase(fraction.numbers.begin(), fraction.numbers.end() - 2);
  return read_each(fraction);
}

std::optional<std::u32string> PatternLanguage::read_mixed_fraction(const Match& match) const {
  if (match.numbers.size() == 2) {
    return read_fraction(match);
  }
  // 3 1/2: three and a half; 3 3/4: three and three quarters; -4 1/3: minus four and one third
  std::u32string whole = read_number(match.numbers[0], match);
  if (match.text.starts_with(U'-')) {
    whole = joiners_.minus + U" " + whole;
  }
  if (numbers::fraction_of(match) == std::pair<uint64_t, uint64_t>{1, 2} && !joiners_.half.empty()) {
    return whole + joiners_.half;
  }
  auto fraction = read_fraction(match);
  if (!fraction) {
    return std::nullopt;
  }
  return whole + (joiners_.fraction.empty() ? U" " : joiners_.fraction) + *fraction;
}

std::optional<std::u32string> PatternLanguage::read_time(const Match& match) const {
  return read_each(match);
}

std::optional<std::u32string> PatternLanguage::read_primes(const Match& match) const {
  return join(prime_words(match));
}

std::u32string PatternLanguage::read_prime(const Number& number, Prime unit, const Match& match) const {
  static constexpr std::array<std::u32string_view, 5> kSymbols = {U"h", U"min", U"s", U"ft", U"″"};
  std::u32string_view symbol = kSymbols[static_cast<size_t>(unit)];
  if (std::ranges::find(*tables().units, symbol) != tables().units->end()) {
    std::u32string written =
        number.integer + (number.fraction.empty() ? U"" : U"," + number.fraction) + U" " + std::u32string(symbol);
    Match measure = match;
    measure.kind = Kind::UNIT;
    measure.text = written;
    measure.numbers = {number};
    measure.unit = symbol;
    if (auto words = read_unit(number, measure)) {
      return *words;
    }
  }
  return read_number(number, match);
}

std::vector<std::u32string> PatternLanguage::prime_words(const Match& match) const {
  // A time counts on from the unit of its first number: 2h11'13" from hours, 1'27"23 from minutes, 23"42 seconds
  size_t first = match.unit == U"h" ? 0 : match.unit == U"min" ? 1 : 2;
  std::vector<std::u32string> words;
  for (size_t i = 0; i < match.numbers.size(); ++i) {
    Prime unit = match.unit == U"ft" ? (i == 0 ? Prime::FOOT : Prime::INCH) : static_cast<Prime>(first + i);
    words.push_back(read_prime(match.numbers[i], unit, match));
  }
  const std::u32string& fraction = match.numbers.back().fraction;
  if (auto tail = fraction.empty() ? std::nullopt : read_prime_fraction(fraction, match)) {
    words.push_back(*tail);
  }
  return words;
}

std::optional<std::u32string> PatternLanguage::read_ordinal(const Match& match) const {
  return read_number(match.numbers[0], match);
}

std::optional<std::u32string> PatternLanguage::read_ordinal_range(const Match& match) const {
  Match first = match, second = match;
  first.numbers.pop_back();
  second.numbers.erase(second.numbers.begin());
  auto from = read_ordinal(first), to = read_ordinal(second);
  if (!from || !to) {
    return std::nullopt;
  }
  if (from->ends_with(U'.')) {
    from->pop_back(); // A dot a reading keeps for the sentence it closes closes only the second
  }
  return *from + joiners_.range + *to;
}

std::optional<std::u32string> PatternLanguage::read_decade(const Match& match) const {
  return read_number(match.numbers[0], match);
}

std::optional<std::u32string> PatternLanguage::read_roman(const Match& /*match*/) const {
  return std::nullopt;
}

std::optional<std::u32string> PatternLanguage::read_compound(const Match& match) const {
  return read_number(match.numbers[0], match) + U"-" + std::u32string(match.suffix);
}

std::optional<std::u32string> PatternLanguage::read_plain(const Match& match) const {
  return read_number(match.numbers[0], match);
}

std::optional<std::u32string> PatternLanguage::read_money(const Number& amount, const Match& match) const {
  return with_word(amount, match, match.unit);
}

std::optional<std::u32string> PatternLanguage::read_scale(const Number& amount, const Match& match) const {
  return with_word(amount, match, match.scale);
}

std::optional<std::u32string> PatternLanguage::read_percent(const Number& amount, const Match& match) const {
  return with_word(amount, match, U"%");
}

std::optional<std::u32string> PatternLanguage::read_unit(const Number& amount, const Match& match) const {
  return with_word(amount, match, match.unit);
}

std::optional<std::u32string> PatternLanguage::read_joiner(const Match& match) const {
  switch (match.kind) {
    case Kind::DIFFERENCE: {
      // 5 - 3 = 2 is a minus, but 1993 - 1996 a range, read by the range pattern
      std::u32string_view tail = match.context.tail();
      bool equation = tail.substr(text::skip_space(tail, text::digits_end(tail, 0))).starts_with(U'=');
      return match.text == U" - " && !equation ? U"-" : U" " + joiners_.minus + U" ";
    }
    case Kind::SUM:
      return U" " + joiners_.plus + U" ";
    case Kind::RANGE: {
      if (numbers::is_model_code(match)) {
        return std::nullopt; // Boeing 737-800: a model's code keeps its hyphen
      }
      const auto& [from, to] = std::tie(match.numbers[0], match.numbers[1]);
      if (match.span.end == to.span.end && match.span.begin != from.span.begin) {
        // 2005-06 (numbers::SeasonPattern): the joiner of the range up to its mark, with the full year, then the year
        std::u32string_view head = match.context.head(), tail = match.context.tail();
        std::u32string_view text(head.data(), head.size() + match.text.size() + tail.size());
        Match range = match;
        range.span = {match.span.begin, match.span.begin + 1};
        range.text = text.substr(range.span.begin, 1);
        range.context = match.context.at(range.span);
        uint64_t year = numbers::value(from), full = year - year % 100 + numbers::value(to) % 100;
        range.numbers[1].integer = numbers::to_digits(full <= year ? full + 100 : full);
        return range_joiner(from, range.numbers[1], range) + read_number(to, match);
      }
      std::u32string joiner = range_joiner(from, to, match);
      // A range whose span takes its numbers (1 000-2 000) reads them too
      return match.span.begin == from.span.begin ? read_number(from, match) + joiner + read_number(to, match) : joiner;
    }
    case Kind::DIMENSION:
      return U" " + joiners_.by + U" ";
    case Kind::SIGN: {
      // x-1: apart from the variable before it
      std::u32string_view head = match.context.head();
      return (!head.empty() && unicode::isalpha(head.back()) ? U" " : U"") + joiners_.minus + U" ";
    }
    case Kind::SCORE:
      return joiners_.score;
    case Kind::RATING:
      return joiners_.rating.empty() ? std::nullopt : std::optional(U" " + joiners_.rating + U" ");
    default:
      return std::nullopt; // Not a joiner
  }
}

std::u32string PatternLanguage::read_range(const Number& /*from*/, const Number& /*to*/, const Match& /*match*/) const {
  return joiners_.range;
}

std::u32string PatternLanguage::range_joiner(const Number& from, const Number& to, const Match& match) const {
  std::u32string joiner = read_range(from, to, match);
  // In place of one spaced word, not the hyphen a code keeps, nor the "a dos mil" of 2022-23
  bool spoken = joiner.size() > 2 && joiner.front() == U' ' && joiner.find(U' ', 1) == joiner.size() - 1;
  auto between = joiners_.between.find(match.context.at(from.span).before());
  return spoken && between != joiners_.between.end() ? between->second : joiner;
}

// ---------------------------
// ----- Shared readings -----
// ---------------------------

std::optional<std::u32string> PatternLanguage::read_date_range(const Match& match) const {
  Match from = match, to = match;
  from.numbers = {match.numbers[0], match.numbers[1]};
  to.numbers = {match.numbers[2], match.numbers[3]};
  auto first = read_date(from), second = read_date(to);
  if (!first || !second) {
    return std::nullopt;
  }
  return *first + joiners_.range + *second;
}

std::u32string PatternLanguage::read_each(const Match& match, std::u32string_view separator) const {
  std::vector<std::u32string> words;
  for (const auto& number : match.numbers) {
    words.push_back(read_number(number, match));
  }
  return join(words, separator);
}

std::u32string PatternLanguage::read_version(const Match& match) const {
  // 1.2.3.4 is an address, read with dots; 1.2.3 a version, read with points
  return read_each(match, U" " + (match.numbers.size() == 4 ? joiners_.dot : joiners_.point) + U" ");
}

std::u32string PatternLanguage::with_word(const Number& amount, const Match& match, std::u32string_view word) const {
  return read_number(amount, match) + U" " + std::u32string(word);
}

std::optional<std::u32string> PatternLanguage::read_international_phone(const Match& match) const {
  // plus forty-eight, then the groups as the language reads a phone number
  Match groups = match;
  groups.numbers.erase(groups.numbers.begin());
  groups.text = match.text.substr(groups.numbers.front().span.begin - match.span.begin);
  auto words = read_phone(groups);
  if (!words) {
    return std::nullopt;
  }
  return joiners_.plus + U" " + read_country_code(match.numbers[0].integer) + U" " + *words;
}

std::u32string PatternLanguage::read_code(const Match& match) const {
  // Letters stay, digit runs read as numbers: MP3, COVID-19, L'A380, F-16s
  std::vector<std::u32string> out;
  bool glue = false;
  std::u32string_view previous;

  for (auto part : code_parts(match.text)) {
    if (part == U"'" && !out.empty()) {
      out.back() += part; // L'A380
      glue = true;
      continue;
    }

    std::optional<std::u32string> word;
    if (part == U"-" || part == U".") {
      word = std::nullopt;
    } else if (unicode::isdigit(part.front()) && part.find_first_of(U".,") == std::u32string_view::npos) {
      word = read_code_digits(part);
    } else if (part.front() == U'.' && !out.empty()) {
      word = read_code_digits(part.substr(1)); // H.264
    } else if (unicode::isdigit(part.back())) {
      // 2.5 inside a code, 6,3 starting it, or .5 starting it
      size_t dot = part.find_first_of(U".,");
      Number number{.integer = std::u32string(part.substr(0, dot)),
                    .fraction = std::u32string(part.substr(dot + 1)),
                    .decimal_mark = part[dot]};
      word = read_number(number, match);
    } else if (bool after_digits = !previous.empty() && unicode::isdigit(previous.back());
               auto words = part == U"s" && after_digits ? plural(out.back()) : std::nullopt) {
      out.back() = *words; // F-16s
    } else {
      word = read_code_letters(part);
    }

    if (word) {
      if (glue && !out.empty()) {
        out.back() += *word;
      } else {
        out.push_back(*word);
      }
    }
    glue = false;
    previous = part;
  }
  return join(out);
}

std::optional<std::u32string> PatternLanguage::read_amount(const Match& match, Amount reading) const {
  Number last = match.numbers.back();

  // A unit reads its number without leading zeros: 05 km
  while (match.kind == Kind::UNIT && last.integer.size() > 1 && last.integer[0] == U'0') {
    last.integer.erase(0, 1);
  }

  auto words = (this->*reading)(last, match);

  // 12 €/kg, 125 kWh/m²/an: what the amount is counted by, from the language's Notation::per
  if (words && (match.kind == Kind::MONEY || match.kind == Kind::UNIT) && !per_.empty()) {
    for (auto unit : text::strings::split(match.suffix, U'/')) {
      *words += U" " + per_.at(std::u32string(unit));
    }
  }
  if (!words || match.numbers.size() == 1) {
    return words;
  }
  return read_number(match.numbers[0], match) + range_joiner(match.numbers[0], last, match) + *words;
}

} // namespace verbalis::languages
