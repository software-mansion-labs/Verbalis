#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace verbalis::languages::fi {

namespace {
using namespace text;
using namespace numbers;

// ------------------------
// ----- Number words -----
// ------------------------

// The cases a number is said in; a number agrees with the noun it counts: kolmessa talossa, viidellä prosentilla
enum class Case {
  NOMINATIVE = 0,
  GENITIVE,
  PARTITIVE,
  INESSIVE,
  ELATIVE,
  ILLATIVE,
  ADESSIVE,
  ABLATIVE,
  ALLATIVE,
  ESSIVE,
  TRANSLATIVE
};

bool is_vowel(char32_t c) {
  return strings::contains(U"aeiouyäö", c);
}

// A word in a case: kahdessa, kahteen, asteeseen
std::u32string form(const Word& word, Case c) {
  std::u32string weak(word.weak), strong(word.strong);
  std::u32string a = word.partitive.back() == U'a' ? U"a" : U"ä";
  switch (c) {
    case Case::NOMINATIVE:
      return std::u32string(word.nominative);
    case Case::GENITIVE:
      return weak + U"n";
    case Case::PARTITIVE:
      return std::u32string(word.partitive);
    case Case::INESSIVE:
      return weak + U"ss" + a;
    case Case::ELATIVE:
      return weak + U"st" + a;
    case Case::ILLATIVE: {
      // A stem ending in a long vowel takes -seen: asteeseen
      size_t n = strong.size();
      bool tense = n >= 2 && strong[n - 1] == strong[n - 2] && is_vowel(strong[n - 1]);
      return strong + (tense ? U"seen" : std::u32string(1, strong.back()) + U"n");
    }
    case Case::ADESSIVE:
      return weak + U"ll" + a;
    case Case::ABLATIVE:
      return weak + U"lt" + a;
    case Case::ALLATIVE:
      return weak + U"lle";
    case Case::ESSIVE:
      return strong + U"n" + a;
    case Case::TRANSLATIVE:
      return weak + U"ksi";
  }
  return U"";
}

// What a multiplier counts: the partitive after one above 1 in the nominative (kaksikymmentä), else its own case
std::u32string counted(const Word& word, uint64_t multiplier, Case c) {
  return form(word, c == Case::NOMINATIVE && multiplier > 1 ? Case::PARTITIVE : c);
}

// The Kielitoimisto spelling: one word up to a million (tuhatyhdeksänsataaseitsemäntoista), every part in the case
// (kahdessakymmenessäviidessä)
std::u32string cardinal(uint64_t n, Case c) {
  if (n <= 10) {
    return form(kOnes[n], c);
  }
  if (n < 20) {
    return form(kOnes[n - 10], c) + U"toista";
  }
  if (n < 100) {
    return cardinal(n / 10, c) + counted(kOnes[10], n / 10, c) + (n % 10 ? cardinal(n % 10, c) : U"");
  }
  if (n < 1000) {
    return (n < 200 ? U"" : cardinal(n / 100, c)) + counted(kHundred, n / 100, c) +
           (n % 100 ? cardinal(n % 100, c) : U"");
  }
  if (n < 1000000) {
    return (n < 2000 ? U"" : cardinal(n / 1000, c)) + counted(kThousand, n / 1000, c) +
           (n % 1000 ? cardinal(n % 1000, c) : U"");
  }
  for (const auto& [scale, word] : kLargeScales) {
    if (n >= scale) {
      uint64_t q = n / scale, r = n % scale;
      return (q == 1 ? U"" : cardinal(q, c) + U" ") + counted(word, q, c) + (r ? U" " + cardinal(r, c) : U"");
    }
  }
  return U"";
}

// kolmas, kahdeskymmenesensimmäinen, sadas; `last` if it ends the number, where 1 and 2 are ensimmäinen and toinen
std::u32string ordinal(uint64_t n, Case c, bool last = true) {
  if (n <= 10) {
    return form(n == 1 && !last ? kOneth : n == 2 && !last ? kTwoth : kOrdinalOnes[n], c);
  }
  if (n < 20) {
    return ordinal(n - 10, c, false) + U"toista";
  }
  if (n < 100) {
    return ordinal(n / 10, c, false) + form(kOrdinalOnes[10], c) + (n % 10 ? ordinal(n % 10, c) : U"");
  }
  if (n < 1000) {
    return (n < 200 ? U"" : ordinal(n / 100, c, false)) + form(kHundredth, c) + (n % 100 ? ordinal(n % 100, c) : U"");
  }
  if (n < 1000000) {
    return (n < 2000 ? U"" : ordinal(n / 1000, c, false)) + form(kThousandth, c) +
           (n % 1000 ? ordinal(n % 1000, c) : U"");
  }
  if (n < 1000000000) {
    uint64_t q = n / 1000000, r = n % 1000000;
    return (q == 1 ? U"" : ordinal(q, c, false) + U" ") + form(kMillionth, c) + (r ? U" " + ordinal(r, c) : U"");
  }
  return cardinal(n, c);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0'].nominative);
  }
  return join(words);
}

// ----------------
// ----- Case -----
// ----------------

// The case ending written after a colon: the ssa of 3:ssa, the n of 5 km:n; empty if none
std::u32string colon_suffix(const Match& match) {
  size_t colon = match.text.rfind(U':');
  if (colon == std::u32string_view::npos || colon + 1 == match.text.size() ||
      !std::ranges::all_of(match.text.substr(colon + 1), unicode::isalpha)) {
    return U"";
  }
  return strings::to_lower(match.text.substr(colon + 1));
}

// Whether a written ending marks an ordinal: 24:s, 50:nneksi, 3:nteen, 1:nen, 1:sen
bool is_ordinal_suffix(std::u32string_view suffix) {
  return suffix == U"s" || suffix.starts_with(U"nne") || suffix.starts_with(U"nte") || suffix == U"nen" ||
         suffix.starts_with(U"se");
}

/**
 * The case of an ending: the ssa of kolmessa or of 3:ssa. Endings of more than one case are left to the nominative
 * (the -sta of the elative is also the partitive of ihmistä), but for the ones written after a colon, which only mark
 * a case.
 * @param written an ending written after a colon, or a whole word.
 */
Case ending_case(std::u32string_view word, bool written) {
  auto ends = [&](std::u32string_view back, std::u32string_view front) {
    return word.ends_with(back) || word.ends_with(front);
  };
  size_t n = word.size();
  // A case with a possessive ending: oppilaalleen, syöttöpisteellään, kodissaan; not an illative
  if (!written && word.ends_with(U"lleen")) {
    return Case::ALLATIVE;
  }
  if (!written && ends(U"llaan", U"llään")) {
    return Case::ADESSIVE;
  }
  if (!written && ends(U"ssaan", U"ssään")) {
    return Case::INESSIVE;
  }
  // The genitive of a word in -e: joukkueen, alueen; its illative is alueeseen
  if (!written && ends(U"ueen", U"yeen")) {
    return Case::GENITIVE;
  }
  if (ends(U"ssa", U"ssä")) {
    return Case::INESSIVE;
  }
  if (ends(U"lla", U"llä")) {
    return Case::ADESSIVE;
  }
  if (word.ends_with(U"lle")) {
    return Case::ALLATIVE;
  }
  if (word.ends_with(U"ksi")) {
    return Case::TRANSLATIVE;
  }
  if (written && ends(U"sta", U"stä")) {
    return Case::ELATIVE;
  }
  if (written && ends(U"lta", U"ltä")) {
    return Case::ABLATIVE;
  }
  if (written && (ends(U"na", U"nä") && !ends(U"nna", U"nnä"))) {
    return Case::ESSIVE;
  }
  if (written && (ends(U"a", U"ä"))) {
    return Case::PARTITIVE; // 40:ää, 3:tta
  }
  if (word.ends_with(U'n') && (n == 1 || is_vowel(word[n - 2]))) {
    // kertaan, asteeseen: a long vowel before the n; kerran, euron: a short one; not a passive verb (kerrotaan,
    // otettiin, nähtiin, julkaistiin)
    bool passive = !written && (ends(U"taan", U"tään") || ends(U"daan", U"dään") || ends(U"ttiin", U"htiin") ||
                                word.ends_with(U"stiin"));
    bool illative = ((n >= 3 && word[n - 2] == word[n - 3]) || word.ends_with(U"seen")) && !passive;
    if (illative && (written || n >= 6)) {
      return Case::ILLATIVE;
    }
    if (!illative && !passive && (written || n >= 5)) {
      return Case::GENITIVE;
    }
  }
  return Case::NOMINATIVE;
}

// The forms of the counted nouns (kNouns), each with its case
const std::unordered_map<std::u32string, Case>& noun_forms() {
  static const std::unordered_map<std::u32string, Case> forms = [] {
    std::unordered_map<std::u32string, Case> result;
    for (const Word& noun : kNouns) {
      for (int c = 0; c <= static_cast<int>(Case::TRANSLATIVE); ++c) {
        result.emplace(form(noun, static_cast<Case>(c)), static_cast<Case>(c));
      }
    }
    return result;
  }();
  return forms;
}

// The case of a counted noun or a compound of one: prosentista, neliömetrillä; nullopt for another word
std::optional<Case> noun_case(std::u32string_view word) {
  const auto& forms = noun_forms();
  // The longest form the word ends in, of at least four letters unless it is the whole word
  for (size_t start = 0; start < word.size(); ++start) {
    auto found = forms.find(std::u32string(word.substr(start)));
    if (found != forms.end() && (start == 0 || word.size() - start >= 4)) {
      return found->second;
    }
  }
  return std::nullopt;
}

/**
 * The case of the word after a number, which it agrees with: kolmessa talossa, viidellä prosentilla. A word with a
 * capital, or one which is not counted (klo 12 mennessä), leaves the number in the nominative, as does one in the
 * partitive (viisi prosenttia).
 */
Case word_case(const std::u32string& word) {
  if (word.empty() || !std::ranges::all_of(word, unicode::isalpha) || !unicode::islower(word[0]) ||
      kNotCounted.contains(word)) {
    return Case::NOMINATIVE;
  }
  if (auto c = noun_case(word)) {
    return *c == Case::PARTITIVE ? Case::NOMINATIVE : *c; // viisi prosenttia
  }
  return ending_case(word, false);
}

// Whether a match is a year said as a name, in the nominative: vuonna 2022, kesällä 2021
bool is_year(const Match& match) {
  const Number& number = match.numbers[0];
  std::u32string previous = match.context.before();
  return number.integer.size() == 4 && number.fraction.empty() && !number.grouped && is_year_value(value(number)) &&
         std::ranges::any_of(kYearCues, [&](const auto& cue) { return previous.starts_with(cue); });
}

// A year without a cue, also said in the nominative: 1961 juosten, 1790 kirjasen; but not a count: 1500 euron
bool is_bare_year(const Match& match) {
  const Number& number = match.numbers[0];
  return number.integer.size() == 4 && number.fraction.empty() && !number.grouped && is_year_value(value(number)) &&
         !noun_case(strings::to_lower(match.context.after()));
}

// Whether the k-th word after a date says it is a start, from which the day is said: 16.3. alkaen, kuudennestatoista
bool starts_from(const Match& match, size_t k) {
  std::u32string word = match.context.after(k);
  return word == U"alkaen" || word == U"lähtien";
}

// Whether a match is an amount written with a symbol or an abbreviation: 5 km, 10 %, 3 €
bool is_symbolic(const Match& match) {
  return match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT;
}

// A measure before the noun it describes, in the genitive: 38 € lahjakortin, 600 °C lämpötilassa, 120° koloihin
bool is_attribute(const Match& match) {
  std::u32string next = match.context.after();
  // 5 % vähennys, 80 € talletus: a noun in the nominative right after it, which the measure describes; not 84 cm
  // (korkeus)
  std::u32string_view tail = match.context.tail();
  if (next.size() >= 5 && std::ranges::all_of(next, unicode::isalpha) && tail.starts_with(U' ') &&
      tail.substr(1).starts_with(next) && (next.ends_with(U"us") || next.ends_with(U"ys") || next.ends_with(U"ös"))) {
    return true;
  }
  // A count of things (2 kpl, 191 as.) is not a measure
  if (match.kind == Kind::PERCENT || match.unit == U"kpl" || match.unit == U"as." || next.size() < 5 ||
      !std::ranges::all_of(next, unicode::isalpha) || !unicode::islower(next[0]) || kNotCounted.contains(next) ||
      noun_case(next)) {
    return false;
  }
  Case c = ending_case(next, false);
  return c == Case::GENITIVE || c == Case::INESSIVE || c == Case::ILLATIVE || c == Case::ADESSIVE;
}

/**
 * The case a match is said in: the ending written after a colon (3:ssa, 5 km:n), else, but for an amount written with
 * a symbol, the case of the word after it (kolmessa talossa); nominative after a label (kello 12) and for a year.
 */
Case case_of(const Match& match) {
  if (auto suffix = colon_suffix(match); !suffix.empty()) {
    return suffix == U"nen" ? Case::NOMINATIVE : ending_case(suffix, true);
  }
  // 155,24 eurosta: a sum written with the word euro is in the case of the word
  if (match.kind == Kind::MONEY && !kCurrencies.contains(std::u32string(match.unit))) {
    return word_case(std::u32string(match.unit));
  }
  if (is_symbolic(match) && is_attribute(match)) {
    return Case::GENITIVE;
  }
  // A club's year is part of its name: Pallo -65 ry:n, kuusikymmentäviisi rekisteröidyn yhdistyksen
  if (is_symbolic(match) || kLabels.contains(match.context.before()) ||
      (match.kind == Kind::NUMBER && (is_year(match) || is_bare_year(match))) ||
      match.context.after().starts_with(U"rekisteröi")) {
    return Case::NOMINATIVE;
  }
  // 54 eri maassa: eri does not inflect
  std::u32string next = match.context.after();
  Case c = word_case(next == U"eri" ? match.context.after(2) : next);
  // 887 reservin upseeria: a genitive which is not counted describes the counted word after it, in the partitive
  std::u32string counted = match.context.after(2);
  if (match.kind == Kind::NUMBER && c == Case::GENITIVE && !noun_case(next) && counted.size() >= 4 &&
      unicode::islower(counted[0]) && ending_case(counted, true) == Case::PARTITIVE && !kNotCounted.contains(counted)) {
    return Case::NOMINATIVE;
  }
  return c;
}

/**
 * The 80s, Rollin 40s, MNet 20's: a decade written in English, said in English after "the" or a name; joka 30s and
 * 40 s are seconds.
 */
std::optional<std::u32string> english_decade(const Match& match) {
  const Number& number = match.numbers[0];
  uint64_t n = value(number);
  auto words = last_words(match.context.head(), 2);
  // A name, not the first word of a sentence: Juoksi 40s.
  size_t k = words.size();
  bool name = k >= 2 && unicode::isupper(words[k - 1][0]) && !strings::contains(U".!?:", words[k - 2].back());
  bool english = name || (k >= 1 && words.back() == U"the");
  if (!english || match.numbers.size() != 1 || number.integer.size() != 2 || !number.fraction.empty() || n < 20 ||
      n % 10 != 0 || match.text.find(U' ') != std::u32string_view::npos) {
    return std::nullopt;
  }
  return std::u32string(kEnglishDecades[n / 10 - 2]);
}

// --------------------
// ----- Patterns -----
// --------------------

/**
 * A match of a base pattern with a case ending written after it with a colon: 3:ssa, 21,4 %:n, III:n; and a percent
 * sign joined to a noun by a hyphen: 5 %-yksikköä. The base sees the text up to the colon, and its match must end
 * there; the reading says the case (see case_of).
 */
class SuffixedPattern : public Pattern {
public:
  explicit SuffixedPattern(std::unique_ptr<Pattern> base) : Pattern(base->kind()), base_(std::move(base)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    // ponytail: looks 40 characters ahead for the colon; a longer amount (rare) goes without its ending
    size_t limit = std::min(text.size(), position + 40), colon = position + 1;
    auto marked = [&](size_t i) {
      return i + 1 < text.size() && unicode::islower(text[i + 1]) &&
             (text[i] == U':' || (text[i] == U'-' && text[i - 1] == U'%'));
    };
    while (colon < limit && !marked(colon)) {
      colon++;
    }
    if (colon >= limit) {
      return std::nullopt;
    }
    auto found = base_->match(text.substr(0, colon), position);
    if (!found || found->span.end != colon) {
      return std::nullopt;
    }
    size_t end = colon + 1;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    found->span.end = end;
    return found;
  }

private:
  std::unique_ptr<Pattern> base_;
};

// Whether a word is the capitalized name of a military unit: Jääkärirykmentistä, Hävittäjälaivueeseen
bool is_troop(std::u32string_view word) {
  std::u32string lower = strings::to_lower(word);
  return !word.empty() && unicode::isupper(word[0]) &&
         std::ranges::any_of(kTroops, [&](auto stem) { return lower.find(stem) != std::u32string::npos; });
}

// 6. Jääkärirykmentistä: an ordinal before the name of a unit, whose capital doesn't start a sentence
class TroopOrdinalPattern : public Pattern {
public:
  TroopOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto found = base_.match(text, position);
    if (!found || found->numbers[0].integer.size() > 3) {
      return std::nullopt;
    }
    size_t start = found->span.end;
    while (start < text.size() && unicode::isspace(text[start])) {
      start++;
    }
    size_t end = start;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    return is_troop(text.substr(start, end - start)) ? found : std::nullopt;
  }

private:
  DotOrdinalPattern base_;
};

// A range of amounts, taken before the generic range pattern takes its hyphen: 5–10 km, 10-15 %
class AmountRangePattern : public Pattern {
public:
  explicit AmountRangePattern(std::unique_ptr<Pattern> base) : Pattern(Kind::RANGE), base_(std::move(base)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto found = base_->match(text, position);
    return found && found->numbers.size() == 2 ? found : std::nullopt;
  }

private:
  std::unique_ptr<Pattern> base_;
};

// The units of a duration: 1.14.21, yksi tunti neljätoista minuuttia kaksikymmentäyksi sekuntia
inline constexpr std::array<std::u32string_view, 3> kDurationUnits = {U"h", U"min", U"s"};

// The separators of groups in a range: 30 000–50 000
inline constexpr std::u32string_view kSpaces = U" \u00a0\u202f";

// A whole range of numbers, both said in their cases (viidestä kymmeneen); maybe with an ending: 1–1:een
class WholeRangePattern : public Pattern {
public:
  WholeRangePattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!unicode::isdigit(text[position]) || !is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    // 30 000–50 000: numbers in groups, of which RangePattern takes only the digits next to the hyphen
    Number from = numbers_at(text, position, kSpaces, U"").front();
    size_t dash = from.span.end;
    std::optional<Match> range;
    if (from.grouped && dash + 1 < text.size() && text[dash] == U'-' && unicode::isdigit(text[dash + 1])) {
      range = Match{
          .kind = Kind::RANGE, .numbers = {from, numbers_at(text, dash + 1, kSpaces, U"").front()}, .separator = U'-'};
    } else {
      range = RangePattern().match(text, digits_end(text, position));
      if (!range || range->numbers[0].span.begin != position) {
        return std::nullopt;
      }
    }
    size_t end = range->numbers[1].span.end;
    // 1,5-2,5: a decimal is left to the generic range
    if (end < text.size() && (text[end] == U',' || text[end] == U'.') && is_digit_after(text, end + 1)) {
      return std::nullopt;
    }
    // 13–19-vuotiaat, 1970–90-luvuilla: the first number and the hyphen, the second left to the compound
    if (end < text.size() && text[end] == U'-') {
      range->span = {position, range->numbers[1].span.begin};
      return range;
    }
    if (end + 1 < text.size() && text[end] == U':' && unicode::islower(text[end + 1])) {
      end++;
      while (end < text.size() && unicode::isalpha(text[end])) {
        end++;
      }
    }
    // 13. heinäkuuta 1935 – 2. toukokuuta 2009: the dot of the day, which its ordinal says, goes with it
    if (end + 1 < text.size() && text[end] == U'.' && text[end + 1] == U' ') {
      auto after = first_words(text.substr(end + 1), 1);
      if (!after.empty() && after[0].ends_with(U"kuuta")) {
        end++;
      }
    }
    if (!is_clear_after(text, end)) {
      return std::nullopt;
    }
    range->span = {position, end};
    return range;
  }
};

// A clock time in a case: kahdeksan kolmekymmentä, kahdeksan nolla viisi, viisitoista
std::u32string clock(const std::vector<Number>& numbers, Case c) {
  std::vector<std::u32string> words = {cardinal(value(numbers[0]), c)};
  for (size_t i = 1; i < numbers.size(); ++i) {
    uint64_t n = value(numbers[i]);
    if (n > 0 || i == 2) {
      words.push_back((n < 10 ? form(kOnes[0], c) + U" " : U"") + cardinal(n, c));
    }
  }
  return join(words);
}

/**
 * 8:00–16:30, kello 8.30–13: a range of clock times, both said in their cases (kahdeksasta kuuteentoista
 * kolmeenkymmeneen). A RANGE match with the separator of its times; its numbers are the hours and minutes of the
 * first, then those of the second. A dotted time is a time only after kello, as in read_time.
 */
class TimeRangePattern : public Pattern {
public:
  TimeRangePattern() : Pattern(Kind::RANGE), time_(kNotation) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto from = time_.match(text, position);
    if (!from || !from->suffix.empty() || !fits_clock(*from) || from->span.end + 1 >= text.size() ||
        text[from->span.end] != U'-') {
      return std::nullopt;
    }
    std::u32string before = Context(text, from->span).before();
    if (from->separator == U'.' && before != U"kello" && before != U"klo") {
      return std::nullopt;
    }
    size_t start = from->span.end + 1;
    auto to = time_.match(text, start);
    if (!to || to->separator != from->separator || !to->suffix.empty()) {
      // kello 8.30–13: a whole hour
      size_t end = digits_end(text, start);
      if (end == start || end > start + 2) {
        return std::nullopt;
      }
      to = Match{.kind = Kind::TIME, .span = {start, end}, .numbers = {digits_at(text, start)}};
    }
    size_t end = to->span.end;
    if (!fits_clock(*to) || value(to->numbers[0]) > 24 || !is_clear_after(text, end) ||
        is_digit_after(text, end, U".,:") || (end < text.size() && text[end] == U':')) {
      return std::nullopt;
    }
    std::vector<Number> numbers = from->numbers;
    numbers.insert(numbers.end(), to->numbers.begin(), to->numbers.end());
    return Match{.kind = Kind::RANGE, .span = {position, end}, .numbers = numbers, .separator = from->separator};
  }

private:
  TimePattern time_;
};

/**
 * A sum written with the word euro and its cents, said as euros and cents in the case of the word: 155,24 eurosta,
 * sadastaviidestäkymmenestäviidestä eurosta kahdestakymmenestäneljästä sentistä. A MONEY match whose unit is the word.
 */
class EuroWordPattern : public Pattern {
public:
  EuroWordPattern() : Pattern(Kind::MONEY) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto found = number_.match(text, position);
    if (!found || found->numbers.size() != 1 || found->numbers[0].fraction.size() != 2 ||
        found->span.end + 1 >= text.size() || text[found->span.end] != U' ') {
      return std::nullopt;
    }
    size_t start = found->span.end + 1, end = start;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    std::u32string_view word = text.substr(start, end - start);
    if (!word.starts_with(U"euro") || !noun_case(word)) {
      return std::nullopt;
    }
    found->kind = Kind::MONEY;
    found->span.end = end;
    found->unit = word;
    return found;
  }

private:
  NumberPattern number_{kNotation};
};

// 1.51,76: a race time, minutes and seconds with their hundredths. A TIME match with the separator ','.
class RaceTimePattern : public Pattern {
public:
  RaceTimePattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || dot == position || dot > position + 2 || dot >= text.size() ||
        text[dot] != U'.' || digits_end(text, dot + 1) != dot + 3 || dot + 3 >= text.size() || text[dot + 3] != U',') {
      return std::nullopt;
    }
    size_t end = digits_end(text, dot + 4);
    if (end < dot + 5 || end > dot + 6 || !is_clear_after(text, end) || is_digit_after(text, end, U".,")) {
      return std::nullopt;
    }
    Number seconds{.span = {dot + 1, end},
                   .integer = std::u32string(text.substr(dot + 1, 2)),
                   .fraction = std::u32string(text.substr(dot + 4, end - dot - 4)),
                   .decimal_mark = U','};
    return Match{.kind = Kind::TIME,
                 .span = {position, end},
                 .numbers = {digits_at(text, position), seconds},
                 .separator = U','};
  }
};

// 6,7/10: a decimal score out of 5, 10, 20, or 100, kuusi pilkku seitsemän kymmenestä. A FRACTION match.
class DecimalScorePattern : public Pattern {
public:
  DecimalScorePattern() : Pattern(Kind::FRACTION) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t mark = digits_end(text, position);
    if (!is_clear_before(text, position, U".,/") || mark == position || mark >= text.size() ||
        (text[mark] != U',' && text[mark] != U'.')) {
      return std::nullopt;
    }
    size_t slash = digits_end(text, mark + 1);
    if (slash == mark + 1 || slash >= text.size() || text[slash] != U'/') {
      return std::nullopt;
    }
    size_t end = digits_end(text, slash + 1);
    std::u32string_view total = text.substr(slash + 1, end - slash - 1);
    if ((total != U"5" && total != U"10" && total != U"20" && total != U"100") || !is_clear_after(text, end, U"/") ||
        is_digit_after(text, end, U".,")) {
      return std::nullopt;
    }
    Number score{.span = {position, slash},
                 .integer = std::u32string(text.substr(position, mark - position)),
                 .fraction = std::u32string(text.substr(mark + 1, slash - mark - 1)),
                 .decimal_mark = U','};
    return Match{.kind = Kind::FRACTION, .span = {position, end}, .numbers = {score, digits_at(text, slash + 1)}};
  }
};

// --------------------
// ----- Language -----
// --------------------

class Finnish final : public PatternLanguage {
public:
  Finnish() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<DatePattern>(kSlashDateFormat));
    add_pattern(std::make_unique<CoordinatePattern>(keys_of(kCompass)));
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    // Ranges of amounts, with or without an ending, then of numbers
    auto amounts = [] {
      std::vector<std::unique_ptr<Pattern>> patterns;
      patterns.push_back(std::make_unique<MoneyPattern>(kNotation));
      patterns.push_back(std::make_unique<ScalePattern>(kNotation));
      patterns.push_back(std::make_unique<PercentPattern>(kNotation));
      patterns.push_back(std::make_unique<UnitPattern>(kNotation));
      return patterns;
    };
    for (auto& pattern : amounts()) {
      add_pattern(std::make_unique<AmountRangePattern>(std::make_unique<SuffixedPattern>(std::move(pattern))));
    }
    for (auto& pattern : amounts()) {
      add_pattern(std::make_unique<AmountRangePattern>(std::move(pattern)));
    }
    add_pattern(std::make_unique<TimeRangePattern>());
    add_pattern(std::make_unique<WholeRangePattern>());
    add_pattern(std::make_unique<RaceTimePattern>());
    add_pattern(std::make_unique<DecimalScorePattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<TimePattern>(kNotation)));
    for (auto& pattern : amounts()) {
      add_pattern(std::make_unique<SuffixedPattern>(std::move(pattern)));
    }
    add_pattern(std::make_unique<TroopOrdinalPattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>(false, true));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<RomanPattern>()));
    add_pattern(std::make_unique<RomanPattern>(false, kTiers));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<CodePattern>(kNotation)));
    add_pattern(std::make_unique<EuroWordPattern>());
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<NumberPattern>(kNotation)));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // The first number of a range of amounts is said from: viidestä kymmeneen kilometriä
    Case c = case_of(match);
    bool start = match.numbers.size() == 2 && match.kind != Kind::VERSION && number.span.begin == match.numbers[0].span.begin &&
                 number.span.end == match.numbers[0].span.end;
    return spoken(number, start && c == Case::NOMINATIVE ? Case::ELATIVE : c, match);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n, Case::NOMINATIVE) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    if (match.numbers.size() == 4) {
      return read_date_range(match); // 21/11-18/12
    }
    // 6.12.1917: kuudes joulukuuta tuhatyhdeksänsataaseitsemäntoista; but kello 9.10.
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() > 3 || day < 1 || day > 31 || month < 1 || month > 12 ||
        kLabels.contains(match.context.before())) {
      return std::nullopt;
    }
    std::u32string words =
        ordinal(day, starts_from(match, 1) ? Case::ELATIVE : Case::NOMINATIVE) + U" " + kMonths[month - 1] + U"ta";
    return numbers.size() == 3 ? words + U" " + cardinal(value(numbers[2]), Case::NOMINATIVE) : words;
  }

  std::optional<std::u32string> read_decade(const Match& match) const override { return english_decade(match); }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // Not the groups after a number's first: the 000–400 000 of 300 000–400 000 €
    std::u32string_view head = match.context.head();
    if (head.size() >= 2 && head.back() == U' ' && unicode::isdigit(head[head.size() - 2])) {
      return std::nullopt;
    }
    std::u32string all;
    for (const auto& group : match.numbers) {
      all += group.integer;
    }
    return digits(all);
  }

  // +358: plus kolme viisi kahdeksan, digit by digit as the number after it
  std::u32string read_country_code(std::u32string_view text) const override { return digits(text); }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    if (!match.numbers[0].fraction.empty()) {
      return spoken(match.numbers[0], Case::NOMINATIVE, match) + U" " + cardinal(b, Case::ELATIVE); // 6,7/10
    }
    if (match.numbers.size() == 3 && a >= b) {
      return std::nullopt; // 1 5/3: the whole number and the fraction read apart
    }
    if (auto words = named_fraction(kFractions, match)) {
      return *words;
    }
    // Seasons: 2022/23, 2022/2023
    const auto& first = match.numbers[match.numbers.size() - 2].integer;
    const auto& second = match.numbers.back().integer;
    if (first.size() == 4 && is_year_value(a, 1900, 2099) &&
        ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1))) {
      return cardinal(a, Case::NOMINATIVE) + U" " + cardinal(b, Case::NOMINATIVE);
    }
    // A score out of a total: 6/10, kuusi kymmenestä; (9/16), yhdeksän kuudestatoista; 5/5 and (2/4), a small total
    // which is no fraction; 0/1, nolla yhdestä; not a model: 4/12 PS
    std::u32string next = match.context.after();
    bool enclosed = match.context.head().ends_with(U'(') && match.context.tail().starts_with(U')');
    if (match.numbers.size() == 2 && a <= b && (a == 0 || (a > 1 && (b >= 8 || a == b || enclosed))) && b < 1000 &&
        (next.empty() || !unicode::isupper(next[0]))) {
      return cardinal(a, Case::NOMINATIVE) + U" " + cardinal(b, Case::ELATIVE);
    }
    // 2/3: kaksi kolmasosaa, 1/5: viidesosa; before a noun in a case but the genitive (which belongs to the noun after
    // it: 2/3 saaren väestöstä), in the genitive: 2/3 enemmistöllä, kahden kolmasosan enemmistöllä
    if (a < b && (b <= 10 || b == 100 || b == 1000)) {
      Case c = case_of(match);
      c = c == Case::NOMINATIVE || c == Case::GENITIVE ? Case::NOMINATIVE : Case::GENITIVE;
      std::u32string part = ordinal(b, Case::NOMINATIVE, false);
      return a == 1 ? part + form(kPart, c) :
                      cardinal(a, c) + U" " + part + form(kPart, c == Case::NOMINATIVE ? Case::PARTITIVE : c);
    }
    return cardinal(a, Case::NOMINATIVE) + U" kautta " + cardinal(b, Case::NOMINATIVE);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    // A race time, or a time after ajassa or ajalla, is a duration: 13.16,4, kolmetoista minuuttia kuusitoista pilkku
    // neljä sekuntia; ajassa 9.55
    std::u32string before = match.context.before();
    if (match.separator == U',' || before == U"ajassa" || before == U"ajalla") { // but Bussi ajaa 14:30
      std::vector<std::u32string> words;
      size_t first = 3 - match.numbers.size();
      for (size_t i = 0; i < match.numbers.size(); ++i) {
        const Number& n = match.numbers[i];
        bool one = is_one(n) && n.fraction.empty();
        words.push_back(
            (n.fraction.empty() ? cardinal(value(n), Case::NOMINATIVE) : spoken(n, Case::NOMINATIVE, match)) + U" " +
            form(kUnits.at(std::u32string(kDurationUnits[first + i])), one ? Case::NOMINATIVE : Case::PARTITIVE));
      }
      return join(words);
    }
    // 8.30 only after kello: otherwise a number
    bool dot = match.separator == U'.';
    if (match.numbers.size() == 2 &&
        (!fits_clock(match) || (dot && match.context.before() != U"kello" && match.context.before() != U"klo"))) {
      return std::nullopt;
    }
    // kello 23.00:een, kahteenkymmeneenkolmeen
    return clock(match.numbers, colon_suffix(match).empty() ? Case::NOMINATIVE : case_of(match));
  }

  std::u32string read_code(const Match& match) const override {
    // F1:n, BA.2:een: the code, its last number in the case (F yhden, BA kahteen); MLB:hen as written
    std::u32string suffix = colon_suffix(match);
    if (suffix.empty()) {
      return PatternLanguage::read_code(match);
    }
    Match code = match;
    code.text = match.text.substr(0, match.text.rfind(U':'));
    size_t start = code.text.size();
    while (start > 0 && unicode::isdigit(code.text[start - 1])) {
      start--;
    }
    auto n = start < code.text.size() ? code_value(code.text.substr(start), 4) : std::nullopt;
    if (!n || start == 0 || is_ordinal_suffix(suffix)) {
      return PatternLanguage::read_code(code) + U":" + suffix;
    }
    code.text = code.text.substr(0, start);
    return PatternLanguage::read_code(code) + U" " +
           (*n == 1 ? form(kOne, case_of(match)) : cardinal(*n, case_of(match)));
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // 3. sijalla: kolmannella sijalla; a sentence's dot (vuonna 2022. Seuraava) is left to the number
    const Number& number = match.numbers[0];
    if (number.integer.size() > 3) {
      return std::nullopt;
    }
    // A place is an ordinal in the case of sija, also ending a sentence: sijalle 25. Seppälä, sijalla 16.
    std::u32string previous = match.context.before();
    if (previous.starts_with(U"sija") && kLabels.contains(previous)) {
      return ordinal(value(number), previous == U"sija" ? Case::NOMINATIVE : ending_case(previous, true));
    }
    // A page's dot ends its reference, and a web address starts a new sentence: s. 294. ja, voitti 206. http://
    if (!match.text.ends_with(U'.') || kLabels.contains(previous) || match.context.after().starts_with(U"http")) {
      return std::nullopt;
    }
    // 6. Jääkärirykmentistä: kuudennesta, in the case of the unit
    if (std::u32string next = match.context.after(); is_troop(next)) {
      return ordinal(value(number), ending_case(strings::to_lower(next), true));
    }
    // 3. kesäkuuta alkaen, 1. tammikuuta 2006 lähtien: kolmannesta kesäkuuta
    std::u32string year = match.context.after(2);
    bool dated = match.context.after().ends_with(U"kuuta") &&
                 (starts_from(match, 2) ||
                  (year.size() == 4 && std::ranges::all_of(year, unicode::isdigit) && starts_from(match, 3)));
    return ordinal(value(number), dated ? Case::ELATIVE : case_of(match));
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 1990-luvulla: tuhatyhdeksänsataayhdeksänkymmentäluvulla; 5-vuotias: viisivuotias; but 5G-verkko
    const Number& number = match.numbers[0];
    std::u32string words =
        number.fraction.empty() ? cardinal(value(number), Case::NOMINATIVE) : spoken(number, Case::NOMINATIVE, match);
    // A version is said with piste: 0.9-alkuiset, 2,1-versiossa, kaksi piste yksi -versiossa
    if (!number.fraction.empty() && unicode::islower(match.suffix[0]) &&
        (number.decimal_mark == U'.' || match.suffix.starts_with(U"versio"))) {
      if (size_t at = words.find(U" pilkku "); at != std::u32string::npos) {
        words.replace(at, 8, U" piste ");
      }
      return words + U" -" + std::u32string(match.suffix);
    }
    if (!unicode::islower(match.suffix[0])) {
      return words + U"-" + std::u32string(match.suffix);
    }
    // A compound ends in a stem: 1800-luvulla, tuhatkahdeksansataluvulla; 2000-luku, kaksituhatluku; 10-minuuttinen,
    // kymmenminuuttinen; 90-vuotispäivä, yhdeksänkymmenvuotispäivä
    if (words.ends_with(U"sataa")) {
      words.pop_back();
    } else if (words.ends_with(U"tuhatta") || words.ends_with(U"kymmenen") ||
               (words.ends_with(U"kymmentä") && match.suffix.starts_with(U"vuotis"))) {
      words.resize(words.size() - 2);
    }
    return words + std::u32string(match.suffix);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    if (match.suffix.starts_with(U'-')) {
      std::u32string tier(match.suffix.substr(1));
      return ordinal(n, word_case(tier)) + U" " + tier; // III-divisioonan: kolmannen divisioonan
    }
    auto role = roman_role(match, kRomanCues);
    std::u32string suffix = colon_suffix(match);
    if (!role) {
      // A title's number after a name is a count: Guitar Hero II, Pentium III, kaksi, kolme; Meridian I:ssä, yhdessä;
      // not III-divisioona nor Norjassa XXXVI vuoristoarmeijakunnaksi
      auto words = last_words(match.context.head(), 1);
      std::u32string_view tail = match.context.tail(), letters = match.text.substr(0, match.text.find(U':'));
      // A valence in a chemical's name: rauta(III)oksidi, rauta(kolme)oksidi
      if (match.context.head().ends_with(U'(') && tail.starts_with(U')')) {
        return cardinal(n, Case::NOMINATIVE);
      }
      bool title = n <= 20 && !words.empty() && unicode::isupper(words.back()[0]) &&
                   std::ranges::all_of(words.back(), unicode::isalpha) &&
                   (letters.size() >= 2 || !suffix.empty() || words.back() == U"Legio") &&
                   std::ranges::all_of(letters, [](char32_t c) { return strings::contains(U"IVX", c); }) &&
                   (tail.empty() || tail[0] != U'-');
      return title ? std::optional(cardinal(n, suffix.empty() ? Case::NOMINATIVE : case_of(match))) : std::nullopt;
    }
    // Malcolm X is the activist's letter: the kings Malcolm go to IV
    if (*role == RomanRole::NAME && match.context.before() == U"malcolm" && n > 4) {
      return std::nullopt;
    }
    switch (*role) {
      case RomanRole::NAME: // Kustaa III: Kustaa kolmas; Kustaa III:n: Kustaa kolmannen
        return ordinal(n, suffix.empty() ? Case::NOMINATIVE : case_of(match));
      case RomanRole::AFTER: // II maailmansodan: toisen maailmansodan
        return ordinal(n, case_of(match));
      default:
        return cardinal(n, Case::NOMINATIVE); // osa kolme
    }
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    // 24:s: kahdeskymmenesneljäs; 50:nneksi: viidenneksikymmenenneksi
    // A place: sijoittui takaa-ajossa 43:ksi, neljänneksikymmenenneksikolmanneksi
    auto words = last_words(match.context.head(), 3);
    auto placing = [](std::u32string_view w) {
      return w.starts_with(U"sijoitt") || w.starts_with(U"nous") || w.starts_with(U"kiri") || w.starts_with(U"putos") ||
             w.starts_with(U"pudo");
    };
    bool placed = std::any_of(words.size() > 3 ? words.end() - 3 : words.begin(), words.end(), placing);
    if (std::u32string suffix = colon_suffix(match); is_ordinal_suffix(suffix) || (suffix == U"ksi" && placed)) {
      return ordinal(value(match.numbers[0]), case_of(match));
    }
    // TV 1:ssä: TV ykkösessä
    if (value(match.numbers[0]) == 1 && !colon_suffix(match).empty() && !words.empty() && words.back().size() >= 2 &&
        std::ranges::all_of(words.back(), unicode::isupper)) {
      return form(kOne, case_of(match));
    }
    // A service number, a country code or a book's number is said digit by digit: hätänumeroon 112, suuntanumerosta
    // +212, ISBN 951-0-20163-4
    const Number& number = match.numbers[0];
    std::u32string previous = match.context.before(match.context.before() == U"+" ? 2 : 1);
    if (((previous.find(U"numero") != std::u32string::npos && !previous.starts_with(U"numero")) ||
         previous == U"isbn") &&
        number.fraction.empty() && number.integer.size() <= 4) {
      return digits(number.integer);
    }
    return read_number(number, match);
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    auto known = kCurrencies.find(std::u32string(match.unit));
    const Word& currency = known != kCurrencies.end() ? known->second : kCurrencies.at(U"€");
    Case c = case_of(match);
    if (!match.scale.empty()) {
      // 2,5 milj. €: kaksi pilkku viisi miljoonaa euroa
      return amount(number, match, kScales.at(std::u32string(match.scale))) + U" " +
             form(currency, c == Case::NOMINATIVE ? Case::PARTITIVE : c);
    }
    // 5,50 €: viisi euroa viisikymmentä senttiä; 0,99 €: yhdeksänkymmentäyhdeksän senttiä
    Number whole = number;
    if (whole.fraction.size() == 1) {
      whole.fraction += U'0';
    }
    bool cents = currency.nominative == U"euro" || currency.nominative == U"dollari";
    if (whole.fraction.size() != 2 || !cents || match.numbers.size() == 2) {
      return amount(number, match, currency);
    }
    Number units = whole,
           hundredths = {.integer = whole.fraction[0] == U'0' ? whole.fraction.substr(1) : whole.fraction};
    units.fraction.clear();
    if (value(units) == 0) {
      return amount(hundredths, match, kCent);
    }
    std::u32string words = amount(units, match, currency);
    return value(hundredths) == 0 ? words : words + U" " + amount(hundredths, match, kCent);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return amount(number, match, kScales.at(std::u32string(match.scale)));
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    // 5 %-yksikköä: viisi prosenttiyksikköä; the number agrees with the compound
    size_t hyphen = match.text.find(U"%-");
    if (hyphen != std::u32string_view::npos) {
      std::u32string rest(match.text.substr(hyphen + 2));
      // 5-10 %-yksikköä: viidestä kymmeneen, the last number of a range said to, as in amount()
      Case c = word_case(rest);
      return spoken(number, match.numbers.size() == 2 && c == Case::NOMINATIVE ? Case::ILLATIVE : c, match) + U" " +
             std::u32string(kPercent.nominative) + rest;
    }
    return amount(number, match, kPercent);
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    if (match.unit == U"s") {
      if (auto words = english_decade(match)) {
        return words;
      }
    }
    // A section is an ordinal: 5 §:ssä, viidennessä pykälässä
    if (match.unit == U"§" && match.numbers.size() == 1 && number.fraction.empty()) {
      Case c = case_of(match);
      return ordinal(value(number), c) + U" " + form(kUnits.at(U"§"), c);
    }
    // Degrees before a compass point: 4°W, neljä astetta läntistä pituutta
    if (match.unit.size() > 1 && match.unit[0] == U'°' && kCompass.contains(std::u32string(1, match.unit.back()))) {
      return amount(number, match, kUnits.at(U"°")) + U" " + kCompass.at(std::u32string(1, match.unit.back()));
    }
    const Word& noun = kUnits.at(std::u32string(match.unit));
    bool celsius = match.unit != U"°" && noun.nominative == U"aste" && case_of(match) != Case::NOMINATIVE;
    // A range of degrees which lost its dash, not a group of thousands: 550 600 °C:n, viidensadanviidenkymmenen
    // kuudensadan celsiusasteen
    size_t space = match.text.find(U' ');
    if (noun.nominative == U"aste" && number.grouped && number.fraction.empty() && (space == 2 || space == 3) &&
        number.integer.size() == space + 3) {
      Match range = match;
      range.numbers = {{.integer = number.integer.substr(0, space)}, {.integer = number.integer.substr(space)}};
      if (value(range.numbers[1]) > value(range.numbers[0])) {
        Case c = case_of(match);
        return spoken(range.numbers[0], c == Case::NOMINATIVE ? Case::ELATIVE : c, match) + U" " +
               amount(range.numbers[1], range, celsius ? kCelsius : noun);
      }
    }
    return amount(number, match, celsius ? kCelsius : noun);
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 70°49′S: seitsemänkymmentä astetta neljäkymmentäyhdeksän minuuttia eteläistä leveyttä
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      uint64_t n = value(match.numbers[i]);
      const Word& unit = kUnits.at(i == 0 ? U"°" : i == 1 ? U"min" : U"s");
      words.push_back(cardinal(n, Case::NOMINATIVE) + U" " + form(unit, n == 1 ? Case::NOMINATIVE : Case::PARTITIVE));
    }
    if (!match.suffix.empty()) {
      words.push_back(kCompass.at(std::u32string(match.suffix)));
    }
    return join(words);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // A whole range (WholeRangePattern): 5–10 vuotta, viidestä kymmeneen vuotta; 5–10 prosentilla, viidellä
    // kymmenellä prosentilla; a score, 3–1, kolme-yksi
    if (match.kind == Kind::SIGN && (is_short_year(match) || is_day_range(match))) {
      return U"";
    }
    // A scale is a ratio: 1:50 000, yksi suhde viisikymmentätuhatta
    std::u32string_view head = match.context.head();
    if (match.kind == Kind::SCORE && head.ends_with(U'1') &&
        (head.size() == 1 || !unicode::isdigit(head[head.size() - 2])) && digits_end(match.context.tail(), 0) >= 3) {
      return U" suhde ";
    }
    if (numbers::is_model_code(match)) {
      return std::nullopt; // Boeing 737-800
    }
    if (match.kind != Kind::RANGE || !unicode::isdigit(match.text[0])) {
      return PatternLanguage::read_joiner(match);
    }
    // A range of times (TimeRangePattern): kahdeksasta kuuteentoista kolmeenkymmeneen
    if (match.numbers.size() > 2) {
      return clock({match.numbers.begin(), match.numbers.begin() + 2}, Case::ELATIVE) + U" " +
             clock({match.numbers.begin() + 2, match.numbers.end()}, Case::ILLATIVE);
    }
    const Number &from = match.numbers[0], &to = match.numbers[1];
    // From a date to a date: 13. heinäkuuta 1935 – 2. toukokuuta 2009, a year, then a day
    auto next = first_words(match.context.tail(), 2);
    if ((next.size() >= 2 && next[0] == U"." && next[1].ends_with(U"kuuta")) ||
        (match.text.ends_with(U'.') && !next.empty() && next[0].ends_with(U"kuuta"))) {
      return cardinal(value(from), Case::NOMINATIVE) + U" – " + ordinal(value(to), Case::NOMINATIVE);
    }
    // 13–19-vuotiaat: kolmetoista yhdeksäntoistavuotiaat; 2–0-voitto: kaksi nollavoitto (a hyphen would join the
    // compound to a code)
    if (match.text.back() == U'-') {
      return spoken(from, Case::NOMINATIVE, match) + joiners().range;
    }
    Case c = case_of(match);
    // A score with an ending says both in its case: 2–0:aan, kahteen–nollaan
    if (is_score(match)) {
      return spoken(from, colon_suffix(match).empty() ? Case::NOMINATIVE : c, match) + joiners().score +
             spoken(to, c, match);
    }
    // Years are names: vuosina 2015–2016, Tokiossa 1930–1933 sekä, 1951–53; so are pages: s. 29–30, sivu
    // kaksikymmentäyhdeksän kolmekymmentä (but kello 8–16, kahdeksasta kuuteentoista)
    std::u32string previous = match.context.before();
    bool label = kLabels.contains(previous) && previous != U"kello" && previous != U"klo";
    if ((is_year_range(match) || label) && colon_suffix(match).empty()) {
      return cardinal(value(from), Case::NOMINATIVE) + U" " + cardinal(value(to), Case::NOMINATIVE);
    }
    bool nominative = c == Case::NOMINATIVE;
    return spoken(from, nominative ? Case::ELATIVE : c, match) + U" " +
           spoken(to, nominative ? Case::ILLATIVE : c, match);
  }

  std::u32string read_range(const Number& /*from*/, const Number& /*to*/, const Match& match) const override {
    // 50%-70% (numbers::PercentRangePattern): a dash apart from the words, between percentages that take no case here
    if (match.context.head().ends_with(U'%')) {
      return U" - ";
    }
    return match.kind == Kind::RANGE && is_score(match) ? joiners().score : joiners().range;
  }

private:
  /**
   * A score rather than a range: small numbers which drop or tie (6–0, äänin 12–6: ranges rise), or in a text of
   * sport; not after a label (kello 22–6) nor before a counted noun (5–10 vuotta).
   */
  static bool is_score(const Match& match) {
    const Number &from = match.numbers[0], &to = match.numbers[1];
    std::u32string next = match.context.after();
    // The word before a hyphen-only range is before(2): before(1) is its first number
    std::u32string previous = match.context.before(unicode::isdigit(match.text[0]) ? 1 : 2);
    return from.integer.size() <= 2 && to.integer.size() <= 2 && from.fraction.empty() && to.fraction.empty() &&
           (value(to) <= value(from) || mentions(match.context, kSportWords)) && !kLabels.contains(previous) &&
           !noun_case(strings::to_lower(next));
  }

  // The dash between days, not a minus: 20. -25. maaliskuuta, kahdeskymmenes kahdeskymmenesviides
  static bool is_day_range(const Match& match) {
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    size_t to = digits_end(tail, 0);
    return head.size() >= 3 && head.ends_with(U". ") && unicode::isdigit(head[head.size() - 3]) && to > 0 &&
           to < tail.size() && tail[to] == U'.';
  }

  /**
   * The hyphen of a year written short after a word, not a minus: Loimu -79:n, Baana -22 -harjoitus,
   * -40-luvuilla, Pallo -65 ry:n, vuodesta -99. Two digits, then an ending, a compound, a name, or ry; or after a
   * word of years.
   */
  static bool is_short_year(const Match& match) {
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    auto words = last_words(head, 1);
    if (head.empty() || head.back() != U' ' || words.empty() || !std::ranges::all_of(words.back(), unicode::isalpha) ||
        digits_end(tail, 0) != 2 || tail.size() < 4) {
      return false;
    }
    // Not a temperature: -5:n ja -15:n asteen
    char32_t after = tail[2];
    // ry, which the terms step has already said: Pallo -65 rekisteröidyn yhdistyksen
    bool club = tail.substr(3).starts_with(U"rekisteröi");
    return (after == U':' && !noun_case(strings::to_lower(match.context.after(2)))) || after == U'-' ||
           (after == U' ' && (unicode::isupper(tail[3]) || tail[3] == U'-' || club)) ||
           words.back().starts_with(U"vuo");
  }

  /**
   * A range of years, said in the nominative: after a word of years, or before a word which is not a count (1500–2000
   * millimetriä) nor välisenä, which takes the cases.
   */
  static bool is_year_range(const Match& match) {
    const Number &from = match.numbers[0], &to = match.numbers[1];
    uint64_t a = value(from), b = value(to);
    bool years = from.integer.size() == 4 && from.fraction.empty() && to.fraction.empty() && is_year_value(a) &&
                 ((to.integer.size() == 4 && is_year_value(b) && b > a) || (to.integer.size() == 2 && b > a % 100));
    if (!years || is_year(match)) {
      return years;
    }
    std::u32string next = match.context.after();
    bool partitive = next.size() >= 5 && unicode::islower(next[0]) && (next.ends_with(U'a') || next.ends_with(U'ä')) &&
                     !kNotCounted.contains(next);
    return !partitive && !noun_case(strings::to_lower(next));
  }

  /**
   * A number in a case: kolme, kolmessa, kolme pilkku viisi, kolmessa pilkku viidessä. A long number is a code
   * (postinumero 00100), unless it is an amount: 18880 euroa.
   */
  static std::u32string spoken(const Number& number, Case c, const Match& match) {
    if (number.fraction == U"00") {
      return cardinal(value(number), c);
    }
    if (!number.fraction.empty()) {
      // The whole number agrees, zero too: nollan pilkku viiden prosentin; so does a decimal zero: pilkku nollasta
      std::u32string head = cardinal(value(number), c);
      const auto& fraction = number.fraction;
      bool whole = fraction == U"0" || (fraction.size() <= 2 && fraction[0] != U'0');
      // A version is said with piste: työnimellä 2.0, DOS 3.31; but 2.8 mg/l
      auto words = last_words(match.context.head(), 1);
      bool caps = !words.empty() && std::ranges::any_of(words.back(), unicode::isupper) &&
                  std::ranges::none_of(words.back(), unicode::islower);
      bool version = number.decimal_mark == U'.' && match.kind == Kind::NUMBER && (fraction == U"0" || caps);
      return head + (version ? U" piste " : U" pilkku ") +
             (whole ? cardinal(parse_value(fraction).value_or(0), c) : digits(fraction));
    }
    auto n = parse_value(number.integer);
    bool amount = is_symbolic(match) || match.kind == Kind::SCALE;
    // Five digits after or before a word in lower case are a count: äänioikeutettuja 16695, 68010 ei; but not after an
    // area code (0800 90022 tai)
    auto head_words = last_words(match.context.head(), 1);
    std::u32string next = match.context.after();
    bool after_word = !head_words.empty() && std::ranges::all_of(head_words.back(), unicode::islower);
    bool before_word =
        !next.empty() && unicode::islower(next[0]) && (head_words.empty() || head_words.back()[0] != U'0');
    // and so are five digits as the whole text: 16695, as in German
    bool alone = match.context.head().empty() && match.context.tail().empty();
    bool count = number.integer.size() == 5 && (after_word || before_word || alone);
    if (!n || (is_spoken_digits(number, 5) && !((amount || count) && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    return cardinal(*n, c);
  }

  /**
   * An amount with the noun it counts, both in its case: viisi kilometriä, yksi kilometri, viidellä kilometrillä. The
   * last number of a range is said to: viidestä kymmeneen kilometriä.
   */
  std::u32string amount(const Number& number, const Match& match, const Word& noun) const {
    Case c = case_of(match);
    bool range = match.numbers.size() == 2;
    // kesti 1:42: yhden minuutin, the accusative (a genitive) of one after a verb of duration (but kesto 1:42)
    static const Keys kVerbs = {U"kesti", U"kestä"};
    if (c == Case::NOMINATIVE && is_one(number) && !range && follows_stem(match.context, kVerbs)) {
      c = Case::GENITIVE;
    }
    std::u32string words = spoken(number, range && c == Case::NOMINATIVE ? Case::ILLATIVE : c, match);
    bool one = is_one(number) && number.fraction.empty() && !range;
    return words + U" " + form(noun, c != Case::NOMINATIVE ? c : one ? Case::NOMINATIVE : Case::PARTITIVE);
  }
};
} // namespace

const Language& language() {
  static const Finnish language;
  return language;
}

} // namespace verbalis::languages::fi
