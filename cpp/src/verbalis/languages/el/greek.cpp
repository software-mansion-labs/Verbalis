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

namespace verbalis::languages::el {

namespace {
using namespace text;
using namespace numbers;

// The gender and case a number agrees with: τρεις άνδρες, τριών χωρών, τρία παιδιά
struct Inflection {
  Gender gender = Gender::NEUTER;
  Case grammatical_case = Case::NOMINATIVE;
};

// The column of a Noun's forms: nominative, accusative, genitive
size_t slot(Case c) {
  return c == Case::GENITIVE ? 2 : c == Case::ACCUSATIVE ? 1 : 0;
}

// A word in a gender and case, from its forms by gender (masculine, feminine, neuter) and slot: μισή, την, μιάμιση
std::u32string form_of(const std::array<std::array<std::u32string_view, 3>, 3>& forms, Inflection f) {
  return std::u32string(forms[static_cast<size_t>(f.gender)][slot(f.grammatical_case)]);
}

// A word as the tables hold it: lowercase, with a final sigma (ΤΗΣ: της), without an ano teleia (μέρες·: μέρες)
std::u32string normalized(std::u32string_view word) {
  while (!word.empty() && (word.back() == U'\u0387' || word.back() == U'\u00B7')) {
    word.remove_suffix(1);
  }
  std::u32string out = strings::to_lower(word);
  if (!out.empty() && out.back() == U'σ') {
    out.back() = U'ς';
  }
  return out;
}

// Whether a number's integer part is empty or fits 18 digits, so its words can say it: longer ones are read digit by digit
bool fits(const Number& number) {
  return number.integer.empty() || parse_value(number.integer);
}

// Whether a day exists in a month: not 30/02 or 31/04
bool is_day_of(uint64_t day, uint64_t month) {
  return month >= 1 && month <= 12 && day >= 1 && day <= kDays[month - 1];
}

// A Greek letter, accented or not; not the ano teleia (U+0387) inside the range
bool is_greek(char32_t c) {
  return c >= U'Ά' && c <= U'ώ' && c != U'\u0387';
}

// A word without its accents, as all-caps Greek writes it: ΜΑΡΤΙΟΥ, μαρτιου for μαρτίου
std::u32string unaccented(std::u32string_view word) {
  static constexpr std::u32string_view kAccented = U"άέήίόύώΐΰϊϋ", kPlain = U"αεηιουωιυιυ";
  std::u32string out(word);
  for (char32_t& c : out) {
    if (size_t i = kAccented.find(c); i != std::u32string_view::npos) {
      c = kPlain[i];
    }
  }
  return out;
}

// A Greek numeral with its keraia or a Roman one, maybe in a list: Γ', ΙΕ΄, β',, IV; not the article ο
bool is_numeral(std::u32string_view word) {
  if (word.ends_with(U',')) {
    word.remove_suffix(1);
  }
  if (!word.empty() && strings::contains(kKeraias, word.back())) {
    word.remove_suffix(1);
    return !word.empty() && word.size() <= 3 &&
           std::ranges::all_of(word, [](char32_t c) { return kGreekNumerals.contains(unicode::toupper(c)); });
  }
  return !word.empty() && word.size() <= 6 &&
         std::ranges::all_of(word, [](char32_t c) { return strings::contains(U"IVXLCDM", c); });
}

bool is_joining(std::u32string_view word) {
  return word == U"και" || word == U"ή";
}

// A table of words keyed by the words without their accents, which all-caps text matches: ΑΝΔΡΕΣ, ΜΑΡΤΙΟΥ
template <typename Table>
Table unaccented_keys(const Table& table) {
  Table out;
  for (const auto& entry : table) {
    if constexpr (requires { entry.first; }) {
      out.emplace(unaccented(entry.first), entry.second);
    } else {
      out.insert(unaccented(entry));
    }
  }
  return out;
}
const auto& unaccented_nouns() {
  static const auto table = unaccented_keys(kNouns);
  return table;
}
const auto& unaccented_months() {
  static const auto table = unaccented_keys(kMonthWords);
  return table;
}

// ------------------------
// ----- Number words -----
// ------------------------

std::u32string_view one(Inflection f) {
  size_t i = slot(f.grammatical_case);
  switch (f.gender) {
    case Gender::MASCULINE:
      return std::array<std::u32string_view, 3>{U"ένας", U"έναν", U"ενός"}[i];
    case Gender::FEMININE:
      return std::array<std::u32string_view, 3>{U"μία", U"μία", U"μίας"}[i];
    default:
      return i == 2 ? U"ενός" : U"ένα";
  }
}

// 3, 4, 13, and 14 in a gender and case: τρεις, τρία, τριών
std::u32string declined(std::u32string_view head, uint64_t n, Inflection f) {
  bool four = n % 10 == 4;
  std::u32string out(head);
  if (f.grammatical_case == Case::GENITIVE) {
    return out + (four ? U"τεσσάρων" : U"τριών");
  }
  if (f.gender == Gender::NEUTER) {
    return out + (four ? U"τέσσερα" : U"τρία");
  }
  return out + (four ? U"τέσσερις" : head.empty() ? U"τρεις" : U"τρείς");
}

std::u32string below_hundred(uint64_t n, Inflection f) {
  if (n == 1) {
    return std::u32string(one(f));
  }
  if (n == 3 || n == 4) {
    return declined(U"", n, f);
  }
  if (n == 13 || n == 14) {
    return declined(U"δεκα", n, f);
  }
  if (n < 20) {
    return std::u32string(kOnes[n]);
  }
  std::u32string tens(kTens[n / 10]);
  return n % 10 ? tens + U" " + below_hundred(n % 10, f) : tens;
}

// διακόσιοι, διακόσιους, διακόσιες, διακόσια, διακοσίων; χίλιοι, ..., χιλίων
std::u32string hundreds(std::u32string_view stem, std::u32string_view genitive, Inflection f) {
  if (f.grammatical_case == Case::GENITIVE) {
    return std::u32string(genitive) + U"ων";
  }
  std::u32string out(stem);
  switch (f.gender) {
    case Gender::MASCULINE:
      return out + (f.grammatical_case == Case::ACCUSATIVE ? U"ους" : U"οι");
    case Gender::FEMININE:
      return out + U"ες";
    default:
      return out + U"α";
  }
}

std::u32string below_thousand(uint64_t n, Inflection f) {
  uint64_t h = n / 100, rest = n % 100;
  if (h == 0) {
    return below_hundred(rest, f);
  }
  std::u32string head = h == 1 ? (rest ? U"εκατόν" : U"εκατό") : hundreds(kHundreds[h], kHundredsGenitive[h], f);
  return rest ? head + U" " + below_hundred(rest, f) : head;
}

std::u32string count(uint64_t n, const Noun& noun, Case c);

std::u32string whole(uint64_t n, Inflection f) {
  for (const auto& [scale, noun] : kScaleNouns) {
    if (n >= scale) {
      uint64_t rest = n % scale;
      return count(n / scale, noun, f.grammatical_case) + (rest ? U" " + whole(rest, f) : U"");
    }
  }
  if (n >= 1000) {
    uint64_t k = n / 1000, rest = n % 1000;
    std::u32string head = k == 1 ? hundreds(U"χίλι", U"χιλί", f) : count(k, kThousands, f.grammatical_case);
    return rest ? head + U" " + below_thousand(rest, f) : head;
  }
  return below_thousand(n, f);
}

std::u32string cardinal(uint64_t n, Inflection f = {}) {
  return n == 0 ? std::u32string(kOnes[0]) : whole(n, f);
}

// A number with the noun it counts: ένας τόνος, τρεις τόνους, τριών χιλιάδων
std::u32string count(uint64_t n, const Noun& noun, Case c) {
  return cardinal(n, {noun.gender, c}) + U" " + std::u32string((n == 1 ? noun.one : noun.many)[slot(c)]);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// An ordinal with an ending as written after its digits: 21ος εικοστός πρώτος, 13ου δέκατου τρίτου; nullopt from 10000
std::optional<std::u32string> ordinal(uint64_t n, std::u32string_view ending) {
  auto it = kOrdinalEndings.find(std::u32string(ending));
  if (n == 0 || n >= 10000 || it == kOrdinalEndings.end()) {
    return std::nullopt;
  }
  auto [plain, stressed] = it->second;
  std::vector<std::u32string> parts;
  if (n >= 1000) {
    parts.push_back(std::u32string(kOrdinalThousands[n / 1000]) + std::u32string(stressed));
  }
  if (uint64_t h = n / 100 % 10) {
    parts.push_back(std::u32string(kOrdinalHundreds[h]) + std::u32string(stressed));
  }
  uint64_t rest = n % 100;
  if (rest >= 1 && rest <= 12) {
    parts.push_back(std::u32string(kOrdinalOnes[rest]) + std::u32string(plain));
  } else if (rest) {
    uint64_t t = rest / 10, u = rest % 10;
    parts.push_back(std::u32string(kOrdinalTens[t]) + std::u32string(t == 1 ? plain : stressed));
    if (u) {
      parts.push_back(std::u32string(kOrdinalOnes[u]) + std::u32string(plain));
    }
  }
  return join(parts);
}

// The ending of an ordinal in a gender and case: πρώτος, πρώτο, πρώτου; πρώτη, πρώτης; πρώτο, πρώτου
std::u32string_view ending_of(Inflection f) {
  size_t i = slot(f.grammatical_case);
  switch (f.gender) {
    case Gender::MASCULINE:
      return std::array<std::u32string_view, 3>{U"ος", U"ο", U"ου"}[i];
    case Gender::FEMININE:
      return std::array<std::u32string_view, 3>{U"η", U"η", U"ης"}[i];
    default:
      return i == 2 ? U"ου" : U"ο";
  }
}

// The fraction of a decimal: a whole number, with its leading zeros as μηδέν (0,05: μηδέν πέντε)
std::u32string decimals(std::u32string_view fraction) {
  size_t zeros = fraction.find_first_not_of(U'0');
  if (zeros == std::u32string_view::npos) {
    return digits(fraction);
  }
  auto n = parse_value(fraction.substr(zeros));
  std::u32string rest = n ? cardinal(*n) : digits(fraction.substr(zeros));
  return zeros ? digits(fraction.substr(0, zeros)) + U" " + rest : rest;
}

// The day of a date: feminine, but the first is πρώτη
std::u32string day(uint64_t n) {
  return n == 1 ? U"πρώτη" : cardinal(n, {Gender::FEMININE});
}

// A word made with a number: 45χρονος σαρανταπεντάχρονος, 3ήμερο τριήμερο, 24ωρο εικοσιτετράωρο
std::optional<std::u32string> compound(uint64_t n, std::u32string_view rest, bool stressed) {
  if (n >= 100 && n < 1000 && n % 100 == 0 && rest.starts_with(U"άρ")) {
    return std::u32string(kHundredsBeforeAri[n / 100]) + std::u32string(rest); // κατοστάρι
  }
  if (n == 0 || n >= 100) {
    return std::nullopt;
  }
  std::u32string head;
  uint64_t t = n / 10, u = n % 10;
  if (!stressed && n < kLearnedOnes.size()) {
    head = std::u32string(n == 5 && rest.starts_with(U"ήμερ") ? U"πενθ" : kLearnedOnes[n]);
  } else if (stressed && (n == 2 || n == 3)) {
    head = n == 2 ? U"δί" : U"τρί";
  } else {
    head = n < 20 ? std::u32string(kCombiningOnes[n]) :
           u == 0 ? std::u32string(kCombiningTens[t]) :
                    std::u32string(kCombiningTensBefore[t]) + std::u32string(kCombiningOnes[u]);
    if (!stressed) { // σαρανταπενταετής: without the stress, which the rest carries
      char32_t& last = head.back();
      last = last == U'ά' ? U'α' : last == U'ό' ? U'ο' : last;
    }
  }
  if (rest.starts_with(U"άρ")) { // πενηντάρι, δεκάρι: the stress is the rest's
    head.pop_back();
    if (n == 2 || n == 3) {
      head = n == 2 ? U"δυ" : U"τρι"; // δυάρι, τριάρι
    }
  }
  return head + std::u32string(rest);
}

// -------------------
// ----- Context -----
// -------------------

bool is_month(std::u32string_view word) {
  std::u32string w = normalized(word);
  return kMonthWords.contains(w) || unaccented_months().contains(w);
}

bool is_number_word(std::u32string_view word) {
  return !word.empty() && std::ranges::all_of(word, [](char32_t c) {
    return unicode::isdigit(c) || c == U'.' || c == U',' || c == U'%' || c == U'+' || c == U'-' || c == U'−';
  }) && std::ranges::any_of(word, [](char32_t c) { return unicode::isdigit(c); });
}

bool is_joiner(std::u32string_view word) {
  return word == U"-" || word == U"–" || word == U"έως" || word == U"ως" || word == U"ή" || word == U"και" ||
         word == U"μέχρι" || word == U"/" || word == U"με";
}

// The gender of a word after a number, from the table or its ending; nullopt if it doesn't look like a noun or an
// adjective. One counts a singular (μία ώρα, ένας μήνας), the others a plural (ώρες, μήνες).
std::optional<Gender> gender_of(const std::u32string& word, bool singular) {
  if (auto it = kNouns.find(word); it != kNouns.end()) {
    return it->second;
  }
  if (auto it = unaccented_nouns().find(word); it != unaccented_nouns().end()) {
    return it->second; // ΑΝΔΡΕΣ
  }
  if (word.size() < 2 || kStopWords.contains(word) || !std::ranges::all_of(word, is_greek)) {
    return std::nullopt;
  }
  auto ends = [&](std::initializer_list<std::u32string_view> endings) {
    return std::ranges::any_of(endings, [&](auto e) { return word.ends_with(e); });
  };
  if (ends({U"οι", U"οί", U"ους", U"ούς", U"είς"}) || (ends({U"τες", U"τές"}) && !singular)) {
    return Gender::MASCULINE;
  }
  if (singular) {
    if (ends({U"ος", U"ός", U"ας", U"άς", U"ης", U"ής"})) {
      return Gender::MASCULINE;
    }
    if (ends({U"α", U"ά", U"η", U"ή"})) {
      return Gender::FEMININE;
    }
    return ends({U"ο", U"ό", U"ι", U"ί", U"μα"}) ? std::optional(Gender::NEUTER) : std::nullopt;
  }
  if (ends({U"ες", U"ές", U"εις"})) {
    return Gender::FEMININE;
  }
  return ends({U"α", U"ά", U"η", U"ων", U"ών"}) ? std::optional(Gender::NEUTER) : std::nullopt;
}

// The case a word's ending gives it, if it tells: -ων genitive, -ους accusative, -οι nominative
std::optional<Case> case_of(const std::u32string& word, Gender gender, bool singular) {
  auto ends = [&](std::initializer_list<std::u32string_view> endings) {
    return std::ranges::any_of(endings, [&](auto e) { return word.ends_with(e); });
  };
  if (ends({U"ων", U"ών"})) {
    return Case::GENITIVE;
  }
  if (gender == Gender::MASCULINE) {
    if (ends({U"ους", U"ούς"}) || (singular && ends({U"ο", U"ό", U"α", U"ά", U"η", U"ή", U"έ"}))) {
      return Case::ACCUSATIVE;
    }
    if (ends({U"ου", U"ού"})) {
      return Case::GENITIVE;
    }
    if (ends({U"οι", U"οί"}) || (singular && ends({U"ος", U"ός", U"ας", U"άς", U"ης", U"ής"}))) {
      return Case::NOMINATIVE;
    }
  }
  if (singular && gender == Gender::FEMININE && ends({U"ας", U"άς", U"ης", U"ής"})) {
    return Case::GENITIVE;
  }
  if (singular && gender == Gender::NEUTER && ends({U"ου", U"ού", U"ους", U"ατος"})) {
    return Case::GENITIVE;
  }
  return std::nullopt;
}

// A word of a code or of a number already read, which stands between a number and its article: των Fiat A.74 840 hp
bool is_code_word(std::u32string_view word) {
  return std::ranges::any_of(word,
                             [](char32_t c) { return unicode::isdigit(c) || (c < 0x250 && unicode::isalpha(c)); }) ||
         std::ranges::find(kOnes, word) != kOnes.end() || std::ranges::find(kTens, word) != kTens.end();
}

// How far case_before looks back: over a modifier and a sign (σε περίπου +3), over the first number and its unit to the
// μεταξύ of a pair (μεταξύ +2 °C και +5), and over a name and its codes (των Fiat A.74 R.C.38 840 hp)
constexpr size_t kModifierReach = 3, kPairReach = 5, kCodeReach = 8;

// The word before a number past modifiers and signs, and its distance: των περίπου τριών, έως και 3 °C, έως +12 °C,
// μεταξύ +2°C; but σε ύψους +115μ. keeps the sign
std::pair<std::u32string, size_t> cue_before(const Match& match) {
  std::u32string previous = normalized(match.context.before());
  size_t k = 1;
  for (; k <= kModifierReach; ++k) {
    std::u32string second = normalized(match.context.before(k + 1));
    bool sign = kSignWords.contains(previous) &&
                (kAccusativeWords.contains(second) || kGenitivePrepositions.contains(second) || is_joining(second));
    if (!kModifierWords.contains(previous) && !sign && !(previous == U"και" && second == U"έως")) {
      break;
    }
    previous = second;
  }
  return {previous, k};
}

// μεταξύ +2°C και +5°C: the second number of a μεταξύ is in its genitive too
bool after_between(const Match& match, size_t k) {
  for (size_t j = k + 1; j <= k + kPairReach; ++j) {
    std::u32string word = normalized(match.context.before(j));
    if (word == U"μεταξύ") {
      return true;
    }
    if (word.empty() || kGenitiveWords.contains(word) || kGenitivePrepositions.contains(word) ||
        kAccusativeWords.contains(word)) {
      return false;
    }
  }
  return false;
}

// The case of a number by the word before it, where its noun doesn't tell
Case case_before(const Match& match) {
  auto [previous, k] = cue_before(match);
  if (previous == U"και" && after_between(match, k)) {
    return Case::GENITIVE;
  }
  // των Fiat A.74 R.C.38 840 hp: an amount after a name and its codes, in the case of their article
  for (size_t j = k; match.kind == Kind::UNIT && is_code_word(previous) && j < k + kCodeReach;) {
    previous = normalized(match.context.before(++j));
  }
  if (kGenitiveWords.contains(previous) || kGenitivePrepositions.contains(previous) || previous == U"τού" ||
      kMeasureNouns.contains(previous)) {
    return Case::GENITIVE;
  }
  return kAccusativeWords.contains(previous) ? Case::ACCUSATIVE : Case::NOMINATIVE;
}

// A four-digit year: το 2024, του 1821, years stay neuter
bool is_year(const Number& number) {
  return number.integer.size() == 4 && !number.grouped && number.fraction.empty() &&
         is_year_value(value(number), 1000, 2100);
}

// A day before its month, maybe in a range: 15 Μαρτίου, 1-3 Ιουνίου
bool is_day(const Match& match, uint64_t n) {
  if (n < 1 || n > 31 || match.numbers[0].integer.size() > 2 || !match.numbers[0].fraction.empty()) {
    return false;
  }
  for (size_t k = 1; k <= 4; ++k) {
    std::u32string word = match.context.after(k);
    if (word.empty() || !(is_number_word(word) || is_joiner(word))) {
      return is_month(word);
    }
  }
  return false;
}

// The inflection of a number by the words around it: the noun it counts (or an adjective agreeing with it), else the
// article before it; a number alone, or one that names something (άρθρο 4), is neuter
Inflection cues_of(const Match& match, uint64_t n) {
  std::u32string previous = normalized(match.context.before());
  if (kNumberedNouns.contains(previous)) {
    return {};
  }
  if (is_day(match, n)) {
    return {Gender::FEMININE};
  }
  bool hours = previous == U"ώρα" || previous == U"ώρες"; // ώρα 3: τρεις, unless a noun after says otherwise
  // 1-10%, 1 έως δέκα τοις εκατό: a range of percentages, neuter
  for (size_t k = 1; k <= 6; ++k) {
    std::u32string word = match.context.after(k);
    if (word.find(U'%') != std::u32string::npos || word == U"τοις") {
      return {};
    }
    if (k > 1 && !is_number_word(word) && !is_joiner(word) && word.find_first_of(U"αεηιουω") == std::u32string::npos) {
      break;
    }
  }
  // από 1 έως 3 μέρες: a number before a joiner and another number counts the plural noun after them
  bool singular = n == 1, joined = false;
  std::optional<Gender> gender;
  std::u32string noun;
  for (size_t k = 1; k <= 4 && !gender; ++k) {
    std::u32string word = match.context.after(k);
    // ΠΑΟΚ, but not ΜΕΡΕΣ or ΜΑΡΤΙΟΥ: an all-caps word is a name unless it reads as a noun or a month
    bool name = word.size() > 1 && unicode::isupper(word[0]) && unicode::isupper(word[1]) &&
                !gender_of(unaccented(normalized(word)), singular) && !is_month(word);
    if (word.empty() || !unicode::isalpha(word[0]) || name) {
      if (is_joiner(word) || (is_number_word(word) && (!singular || joined))) {
        joined = true;
        singular = false;
        continue;
      }
      break;
    }
    noun = normalized(word);
    if (is_joiner(noun)) {
      joined = true;
      singular = false;
      continue;
    }
    gender = gender_of(noun, singular);
    if (!gender) {
      break;
    }
  }
  if (hours && !gender) {
    return {Gender::FEMININE};
  }
  const Number& number = match.numbers[0];
  if (is_year(number) && match.kind == Kind::NUMBER) {
    bool year = kYearWords.contains(previous) || is_month(previous) || !gender || !kNouns.contains(noun);
    if (year) {
      return {};
    }
  }
  if (!gender) {
    auto it = kArticles.find(previous);
    return {it == kArticles.end() ? Gender::NEUTER : it->second, case_before(match)};
  }
  auto c = case_of(noun, *gender, singular);
  return {*gender, c ? *c : case_before(match)};
}

// The inflection of a number in its match: by its unit, currency, or scale, or by the words around a plain number
Inflection inflection_in(const Match& match, uint64_t n) {
  switch (match.kind) {
    case Kind::UNIT:
      return {kUnits.at(std::u32string(match.unit)).gender, case_before(match)};
    case Kind::MONEY:
      return {match.scale.empty() ? kCurrencies.at(std::u32string(match.unit)).gender :
                                    kScales.at(std::u32string(match.scale)).gender,
              case_before(match)};
    case Kind::SCALE:
      return {kScales.at(std::u32string(match.scale)).gender, case_before(match)};
    case Kind::NUMBER:
      return cues_of(match, n);
    default:
      return {};
  }
}

// --------------------
// ----- Patterns -----
// --------------------

// Β΄, ΙΕ΄, ΣΤ΄: a Greek numeral written with a keraia
class GreekNumeralPattern final : public Pattern {
public:
  GreekNumeralPattern() : Pattern(Kind::ROMAN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position)) {
      return std::nullopt;
    }
    size_t end = position;
    while (end < text.size() && (unicode::isupper(text[end]) || unicode::islower(text[end])) && end - position < 3) {
      end++;
    }
    if (end == position || end >= text.size() || !strings::contains(kKeraias, text[end]) ||
        !is_clear_after(text, end + 1) ||
        (end == position + 1 && strings::contains(kApostrophes, text[end]) && elided(text, position))) {
      return std::nullopt;
    }
    std::u32string_view letters = text.substr(position, end - position);
    auto n = value_of(letters);
    if (!n) {
      return std::nullopt;
    }
    return Match{.kind = kind(),
                 .span = {position, end + 1},
                 .numbers = {{.span = {position, end}, .integer = to_digits(*n)}},
                 .suffix = U"΄"};
  }

  // Μ' αρέσει, θ' ανέβω: a letter with an apostrophe is an elided word, unless a word before it numbers it: a
  // lowercase one after a list word (περίπτωση β'), an uppercase one before anything but a lowercase word, or after an
  // article, a numbered noun, or a name (η Β' εθνική, Κτίριο Β' του, Φίλιππος Β' ο Μακεδών)
  // Β', Γ' και Δ', περίπτωση α' και β': a later item of a list of numerals takes the cue of the list
  static bool elided(std::u32string_view text, size_t position) {
    auto words = words_until(
        text.substr(0, position),
        [](const auto& window) {
          return std::ranges::any_of(window, [](auto word) { return !is_numeral(word) && !is_joining(word); });
        },
        true);
    bool listed = false;
    while (!words.empty() && (is_numeral(words.back()) || is_joining(words.back()))) {
      listed = listed || is_numeral(words.back());
      words.pop_back();
    }
    std::u32string_view word = words.empty() ? U"" : words.back();
    std::u32string previous = normalized(word);
    if (unicode::islower(text[position])) {
      return !kListWords.contains(previous);
    }
    if (listed) {
      return false;
    }
    auto next = words_of(text.substr(position + 2, 4));
    bool joined = !next.empty() && is_joining(next[0]); // Β' και Γ'
    bool lowercase_next =
        position + 3 < text.size() && text[position + 2] == U' ' && unicode::islower(text[position + 3]) && !joined;
    return lowercase_next && (word.empty() || unicode::islower(word[0])) && !kArticles.contains(previous) &&
           !kNumberedThings.contains(previous) && !kGroupWords.contains(previous) && !kListWords.contains(previous);
  }

  // The value of the letters of a Greek numeral, largest first (ΚΓ΄ 23, ΣΤ΄ 6); a lowercase letter alone is an item
  // of a list, kept for its name (β΄)
  static std::optional<uint64_t> value_of(std::u32string_view letters) {
    std::u32string upper;
    for (char32_t c : letters) {
      upper += unicode::toupper(c);
    }
    if (upper.ends_with(U"ΣΤ")) {
      upper.replace(upper.size() - 2, 2, U"Ϛ");
    }
    uint64_t total = 0, last = UINT64_MAX;
    for (char32_t c : upper) {
      auto it = kGreekNumerals.find(c);
      if (it == kGreekNumerals.end() || it->second >= last) {
        return std::nullopt;
      }
      last = it->second;
      total += it->second;
    }
    return total;
  }
};

// 45χρονος, 3ήμερο, 24ωρο, 2πλάσιο: digits glued to a Greek word of age, time, or multiples
class CompoundWordPattern final : public Pattern {
public:
  CompoundWordPattern() : Pattern(Kind::COMPOUND) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    size_t end = digits_end(text, position);
    if (end == position || end - position > 3) {
      return std::nullopt;
    }
    size_t word = end;
    while (word < text.size() && is_greek(text[word])) {
      word++;
    }
    std::u32string_view rest = text.substr(end, word - end);
    bool stem = std::ranges::any_of(kCompoundStems, [&](const auto& entry) { return rest.starts_with(entry.first); });
    if (!stem || !is_clear_after(text, word) || (end - position == 3 && !rest.starts_with(U"άρ"))) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, word}, .numbers = {digits_at(text, position)}, .suffix = rest};
  }
};

// '80, ’90s, ᾽90s: a decade, or a short year; read as the number (του ογδόντα)
class DecadePattern final : public Pattern {
public:
  DecadePattern() : Pattern(Kind::DECADE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position + 3 > text.size() || !strings::contains(kDecadeMarks, text[position]) ||
        !is_clear_before(text, position, U"0123456789")) {
      return std::nullopt;
    }
    size_t end = digits_end(text, position + 1);
    if (end != position + 3) {
      return std::nullopt;
    }
    size_t stop = end < text.size() && text[end] == U's' ? end + 1 : end;
    if (!is_clear_after(text, stop, kDecadeMarks)) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, stop}, .numbers = {digits_at(text, position + 1)}};
  }
};

// στο 8', στο 41′: the minute of a match, a neuter ordinal; 15’ λεπτών: minutes
class MinutePattern final : public Pattern {
public:
  MinutePattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,:'’′")) {
      return std::nullopt;
    }
    size_t end = digits_end(text, position);
    if (end == position || end - position > 3 || end >= text.size() || !strings::contains(kPrimes, text[end]) ||
        !is_clear_after(text, end + 1, U"'’′0123456789\"″")) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end + 1}, .numbers = {digits_at(text, position)}, .suffix = U"'"};
  }
};

// 14ου-15ου, 1ος-3ος: a range of ordinals with their endings
class EndingRangePattern final : public Pattern {
public:
  EndingRangePattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    size_t end = digits_end(text, position);
    if (end == position) {
      return std::nullopt;
    }
    for (auto first : keys_at(text, end, kOrdinalSuffixes)) {
      size_t dash = end + first.size();
      if (dash + 1 >= text.size() || (text[dash] != U'-' && text[dash] != U'–')) {
        continue;
      }
      size_t second = digits_end(text, dash + 1);
      if (second == dash + 1) {
        continue;
      }
      for (auto suffix : keys_at(text, second, kOrdinalSuffixes)) {
        if (is_clear_after(text, second + suffix.size())) {
          return Match{.kind = kind(),
                       .span = {position, second + suffix.size()},
                       .numbers = {digits_at(text, position), digits_at(text, dash + 1)},
                       .suffix = suffix};
        }
      }
    }
    return std::nullopt;
  }
};

// ΑΝΤ1, Κ19, αντι-Μ2: a token of Greek letters and digits, a code as CodePattern reads one in Latin letters
class GreekCodePattern final : public Pattern {
public:
  GreekCodePattern() : Pattern(Kind::CODE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U"'.-") || !unicode::isword(text[position])) {
      return std::nullopt;
    }
    bool digit = false, greek = false;
    size_t end = position;
    while (end < text.size() && (unicode::isword(text[end]) ||
                                 (text[end] == U'-' && end + 1 < text.size() && unicode::isword(text[end + 1])))) {
      digit |= unicode::isdigit(text[end]);
      greek |= is_greek(text[end]);
      end++;
    }
    if (!digit || !greek) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end}};
  }
};

// R.C.38, P.V.3: Latin initials, each with its dot, and a number, a code
class InitialsCodePattern final : public Pattern {
public:
  InitialsCodePattern() : Pattern(Kind::CODE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".")) {
      return std::nullopt;
    }
    size_t end = position;
    while (end + 1 < text.size() && text[end] >= U'A' && text[end] <= U'Z' && text[end + 1] == U'.') {
      end += 2;
    }
    size_t digits = digits_end(text, end);
    if (end - position < 4 || digits == end || !is_clear_after(text, digits) || is_digit_after(text, digits, U".,")) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, digits}};
  }
};

// The number at a position, with a decimal part after a dot or a comma: 2,5 in 2,5e6, 09.02 in 2:09.02
Number decimal_at(std::u32string_view text, size_t position) {
  Number number = digits_at(text, position);
  size_t mark = number.span.end;
  if (mark + 1 < text.size() && (text[mark] == U'.' || text[mark] == U',') && unicode::isdigit(text[mark + 1])) {
    number.decimal_mark = text[mark];
    number.span.end = digits_end(text, mark + 1);
    number.fraction = text.substr(mark + 1, number.span.end - mark - 1);
  }
  return number;
}

// 2:09.02, 1:02:03.5: a race time, its seconds with a decimal part; read by read_time
class RaceTimePattern final : public Pattern {
public:
  RaceTimePattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,:")) {
      return std::nullopt;
    }
    std::vector<Number> numbers = {digits_at(text, position)};
    if (numbers[0].integer.empty() || numbers[0].integer.size() > 2) {
      return std::nullopt;
    }
    for (size_t at = numbers[0].span.end; numbers.size() < 3 && at < text.size() && text[at] == U':';) {
      Number next = decimal_at(text, at + 1);
      if (next.integer.size() != 2 || value(next) > 59 || next.fraction == U"000") {
        return std::nullopt; // 2:75.3; 1:50.000, a thousands group
      }
      numbers.push_back(next);
      if (!next.fraction.empty()) {
        break;
      }
      at = next.span.end;
    }
    size_t end = numbers.back().span.end;
    if (numbers.size() < 2 || numbers.back().fraction.empty() || !is_clear_after(text, end, U":") ||
        is_digit_after(text, end, U".,:") || (numbers.size() == 2 && value(numbers[0]) > 59)) {
      return std::nullopt;
    }
    // κλίμακα 1:50.000: a map's scale, a ratio
    auto words = last_words(text.substr(0, position), 1);
    if (!words.empty() && normalized(words.back()).starts_with(U"κλίμακ")) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end}, .numbers = numbers, .separator = U':'};
  }
};

// 1.5e-3, 2,5e6, 1e-5: a number in scientific notation. Its kind is PHONE, the one kind before SIGN with a reading a
// language can override: signs would take the minus of its exponent. read_phone tells it by its "e", which no phone
// number has.
class ScientificPattern final : public Pattern {
public:
  ScientificPattern() : Pattern(Kind::PHONE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,")) {
      return std::nullopt;
    }
    Number mantissa = decimal_at(text, position);
    size_t e = mantissa.span.end;
    if (mantissa.integer.empty() || e >= text.size() || (text[e] != U'e' && text[e] != U'E')) {
      return std::nullopt;
    }
    size_t digits = e + 1;
    if (digits < text.size() && strings::contains(U"-−+", text[digits])) {
      digits++;
    }
    Number exponent = digits_at(text, digits);
    if (exponent.integer.empty() || exponent.integer.size() > 3 || !is_clear_after(text, exponent.span.end)) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, exponent.span.end}, .numbers = {mantissa, exponent}};
  }
};

// ISBN 0-679-77663-X: the digits of a book number, a code read digit by digit (see read_code)
class IsbnPattern final : public Pattern {
public:
  IsbnPattern() : Pattern(Kind::CODE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position < 5 || text.substr(position - 5, 5) != U"ISBN " || !unicode::isdigit(text[position])) {
      return std::nullopt;
    }
    size_t end = position;
    while (end < text.size() &&
           (unicode::isdigit(text[end]) || (text[end] == U'-' && end + 1 < text.size() &&
                                            (unicode::isdigit(text[end + 1]) || text[end + 1] == U'X')))) {
      end++;
    }
    end += end < text.size() && text[end] == U'X' ? 1 : 0;
    if (!is_clear_after(text, end)) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end}};
  }
};

// ΜΠΕΛΑ -6,34%, ΟΠΑΠ-0,31%: a stock's change after its ticker, a minus; SignPattern takes a capital word before a
// hyphen for a code (ABC -6)
class TickerSignPattern final : public Pattern {
public:
  TickerSignPattern() : Pattern(Kind::SIGN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (text[position] != U'-' || position < 3) {
      return std::nullopt;
    }
    size_t end = position - (text[position - 1] == U' ' ? 1 : 0);
    size_t start = end;
    while (start > 0 && is_greek(text[start - 1]) && unicode::isupper(text[start - 1])) {
      start--;
    }
    Number number = decimal_at(text, position + 1);
    size_t percent = number.span.end;
    if (end - start < 2 || (start > 0 && unicode::isalpha(text[start - 1])) || number.integer.empty() ||
        percent >= text.size() || text[percent] != U'%') {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, position + 1}};
  }
};

// 35C, -63,5C, 150W, 220V: a unit of one letter glued to its number, which the unit pattern takes only after a space;
// read_unit reads a C only as a temperature
class GluedUnitPattern final : public Pattern {
public:
  GluedUnitPattern() : Pattern(Kind::UNIT) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    Number number = decimal_at(text, position);
    size_t end = number.span.end;
    if (!is_clear_before(text, position, U".,") || number.integer.empty() || end >= text.size() ||
        !strings::contains(U"CWV", text[end]) || !is_clear_after(text, end + 1)) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end + 1}, .numbers = {number}, .unit = text.substr(end, 1)};
  }
};

// την 1.35΄, στις 08:00΄: a clock time marked with a prime after its minutes
class PrimedClockPattern final : public Pattern {
public:
  PrimedClockPattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    Number hours = digits_at(text, position);
    size_t mark = hours.span.end;
    if (!is_clear_before(text, position, U".,:") || hours.integer.empty() || hours.integer.size() > 2 ||
        mark + 3 >= text.size() || (text[mark] != U'.' && text[mark] != U':')) {
      return std::nullopt;
    }
    Number minutes = digits_at(text, mark + 1);
    size_t end = minutes.span.end;
    if (minutes.integer.size() != 2 || end >= text.size() || (text[end] != U'΄' && text[end] != U'′') ||
        !is_clear_after(text, end + 1) || value(hours) > 24 || value(minutes) > 59) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end + 1}, .numbers = {hours, minutes}, .separator = U':'};
  }
};

// στην 9 η θέση, η 1 η γέννηση: an ordinal with its ending written apart, after a feminine article and before a
// lowercase word; 7 η Κεντρική (a date) and Wrestlemania 29 η Team stay numbers
class SpacedEndingPattern final : public Pattern {
public:
  SpacedEndingPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    Number number = digits_at(text, position);
    size_t end = number.span.end;
    if (number.integer.empty() || number.integer.size() > 3 || !text.substr(end).starts_with(U" η ") ||
        end + 3 >= text.size() || !unicode::islower(text[end + 3]) || position < 2 || text[position - 1] != U' ') {
      return std::nullopt;
    }
    auto words = last_words(text.substr(0, position - 1), 1);
    std::u32string article = words.empty() ? U"" : normalized(words.back());
    if (!kFeminineArticles.contains(article)) {
      return std::nullopt;
    }
    return Match{.kind = kind(), .span = {position, end + 2}, .numbers = {number}, .suffix = U"η"};
  }
};

// 10€-20€, €10-€20, -5%–-2%, -5°C–-2°C, 5% - 3% = 2%: the dash between two amounts with their units, a range (its
// separator "–"), or a minus in an equation ("="); read by read_range
class QuantityRangePattern final : public Pattern {
public:
  explicit QuantityRangePattern(const Notation& notation) : Pattern(Kind::RANGE), notation_(notation) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t end = text.substr(position).starts_with(U" - ") ? position + 3 : position + 1;
    if (position == 0 || (end == position + 1 && text[position] != U'-')) {
      return std::nullopt;
    }
    // Before: a number with its unit or %, or a currency sign and a number
    size_t last = position;
    bool unit = false;
    if (auto key = unit_before(text, last)) {
      unit = true;
      last -= key->size();
      if (last > 0 && text[last - 1] == U' ') {
        last--;
      }
    }
    if (last == 0 || !unicode::isdigit(text[last - 1])) {
      return std::nullopt;
    }
    size_t start = last;
    while (start > 0 && (unicode::isdigit(text[start - 1]) || ((text[start - 1] == U',' || text[start - 1] == U'.') &&
                                                               start > 1 && unicode::isdigit(text[start - 2])))) {
      start--;
    }
    // After: a sign, a currency sign, a number; $100-150 is PrefixedMoneyPattern's
    size_t at = end;
    bool sign = at < text.size() && (text[at] == U'-' || text[at] == U'−');
    at += sign ? 1 : 0;
    bool currency = at < text.size() && strings::contains(kCurrencySigns, text[at]);
    at += currency ? 1 : 0;
    if (!(unit || currency || sign) || at >= text.size() || !unicode::isdigit(text[at])) {
      return std::nullopt;
    }
    Number to = decimal_at(text, at);
    // An equation: a = after the second amount and its unit
    size_t after = to.span.end;
    after = after < text.size() && text[after] == U' ' ? after + 1 : after;
    if (auto key = unit_after(text, after)) {
      after += key->size();
    }
    after = skip_space(text, after);
    bool equation = after < text.size() && text[after] == U'=';
    return Match{.kind = kind(),
                 .span = {position, end},
                 .numbers = {digits_at(text, start), to},
                 .separator = equation ? U'=' : U'–'};
  }

private:
  // The unit, currency, or % ending right before a position
  std::optional<std::u32string_view> unit_before(std::u32string_view text, size_t position) const {
    if (text[position - 1] == U'%') {
      return U"%";
    }
    std::optional<std::u32string_view> longest;
    for (const auto* keys : {&notation_.units, &notation_.currencies}) {
      for (const auto& key : *keys) {
        if (key.size() <= position && text.substr(position - key.size(), key.size()) == key &&
            (!longest || key.size() > longest->size())) {
          longest = key;
        }
      }
    }
    return longest;
  }

  // The unit, currency, or % starting at a position
  std::optional<std::u32string_view> unit_after(std::u32string_view text, size_t position) const {
    if (position < text.size() && text[position] == U'%') {
      return U"%";
    }
    std::optional<std::u32string_view> longest;
    for (const auto* keys : {&notation_.units, &notation_.currencies}) {
      for (auto key : keys_at(text, position, *keys)) {
        if (!longest || key.size() > longest->size()) {
          longest = key;
        }
      }
    }
    return longest;
  }

  const Notation& notation_;
};

// --------------------
// ----- Language -----
// --------------------

class Greek final : public PatternLanguage {
public:
  Greek() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols, .signs = true}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<SpacedEndingPattern>());
    add_pattern(std::make_unique<ScientificPattern>());
    add_pattern(std::make_unique<InitialsCodePattern>());
    add_pattern(std::make_unique<IsbnPattern>());
    add_pattern(std::make_unique<QuantityRangePattern>(kNotation));
    add_pattern(std::make_unique<RaceTimePattern>());
    add_pattern(std::make_unique<PrimedClockPattern>());
    add_pattern(std::make_unique<GluedUnitPattern>());
    add_pattern(std::make_unique<TickerSignPattern>());
    add_pattern(std::make_unique<SecondsPattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<MinutePattern>());
    add_pattern(std::make_unique<EndingRangePattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::ORDINAL, kOrdinalSuffixes));
    add_pattern(std::make_unique<DecadePattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, Keys{U"s"}));
    add_pattern(std::make_unique<GreekNumeralPattern>());
    add_pattern(std::make_unique<RomanPattern>());
    add_pattern(std::make_unique<CompoundWordPattern>());
    add_pattern(std::make_unique<GreekCodePattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 45,000: a thousands comma after up to three digits
    if (number.fraction == U"000" && number.decimal_mark == U',' && !number.grouped && !number.integer.empty() &&
        number.integer.size() <= 3) {
      uint64_t n = value(number) * 1000;
      return cardinal(n, inflection_in(match, n));
    }
    // 2.0, 4,00%: zero decimals are read too, but not cents (10,00 €) nor an hour (10.00-16.00)
    bool zeros = number.fraction.size() <= 2 && match.kind != Kind::MONEY &&
                 !(number.decimal_mark == U'.' && number.fraction == U"00");
    if (!number.fraction.empty() &&
        (number.fraction.find_first_not_of(U'0') != std::u32string::npos || !fits(number) || zeros)) {
      uint64_t n = value(number);
      std::u32string head = number.integer.empty() ? std::u32string(kOnes[0]) :
                            !fits(number)          ? digits(number.integer) :
                                                     cardinal(n, inflection_in(match, n));
      return head + U" κόμμα " + decimals(number.fraction);
    }
    auto n = parse_value(number.integer);
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    // από 07 έως 17, 09.00-18.00: a padded end of a range, read without its zero
    std::u32string_view tail = match.context.tail();
    bool ranged = number.integer.size() == 2 && number.integer[0] == U'0' &&
                  (kRangeWords.contains(normalized(match.context.before())) ||
                   kRangeWords.contains(normalized(match.context.after())) ||
                   (!tail.empty() && strings::contains(U"-–", tail[0]) && is_digit_after(tail, 1)));
    if (!n || (is_spoken_digits(number, 6) && !(amount && number.integer[0] != U'0') && !ranged)) {
      return digits(number.integer);
    }
    return cardinal(*n, inflection_in(match, *n));
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::u32string read_code(const Match& match) const override {
    // ISBN 0-679-77663-X: μηδέν έξι επτά … X
    if (match.context.head().ends_with(U"ISBN ")) {
      std::vector<std::u32string> words;
      for (char32_t c : match.text) {
        if (c != U'-') {
          words.push_back(unicode::isdigit(c) ? std::u32string(kOnes[c - U'0']) : std::u32string(1, c));
        }
      }
      return join(words);
    }
    // R.C.38: R.C. τριάντα οκτώ, the initials with their dots
    size_t digits = match.text.find_first_of(U"0123456789");
    if (digits != std::u32string_view::npos && digits >= 4 && match.text[digits - 1] == U'.' &&
        unicode::isupper(match.text[0])) {
      return std::u32string(match.text.substr(0, digits)) + U" " + read_code_digits(match.text.substr(digits));
    }
    return PatternLanguage::read_code(match);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    const Number& number = match.numbers[0];
    auto n = parse_value(number.integer);
    // 03 Οκτωβρίου, 1-3 Ιουνίου: a day
    if (n && is_day(match, *n)) {
      return day(*n);
    }
    return read_number(number, match);
  }

  std::u32string month_before_year(uint64_t month) const override {
    return month >= 1 && month <= 12 ? strings::to_lower(kMonths[month - 1]) : U"";
  }

  std::optional<std::u32string> read_date(const Match& match) const override {
    const auto& numbers = match.numbers;
    uint64_t d = value(numbers[0]), month = value(numbers[1]);
    if (!is_day_of(d, month)) {
      return slashed(match); // 30/02/2024: no such day
    }
    std::u32string words = day(d) + U" " + kMonths[month - 1];
    if (numbers.size() == 4) { // 21/11-18/12
      uint64_t d2 = value(numbers[2]), m2 = value(numbers[3]);
      if (!is_day_of(d2, m2)) {
        return slashed(match);
      }
      return words + joiners().range + day(d2) + U" " + kMonths[m2 - 1];
    }
    return numbers.size() < 3 ? words : words + U" " + cardinal(value(numbers[2]));
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 1.5e-3: ένα κόμμα πέντε επί δέκα στην μείον τρίτη
    if (size_t e = match.text.find_first_of(U"eE"); e != std::u32string_view::npos) {
      auto power = ordinal(value(match.numbers[1]), U"η");
      if (!power) {
        return std::nullopt;
      }
      bool minus = strings::contains(U"-−", match.text[e + 1]);
      return read_number(match.numbers[0], match) + U" επί δέκα στην " + (minus ? U"μείον " : U"") + *power;
    }
    std::u32string all;
    for (const auto& group : match.numbers) {
      all += group.integer;
    }
    return digits(all);
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    size_t size = match.numbers.size();
    const Number& second = match.numbers[size - 1];
    std::u32string previous = normalized(match.context.before());
    // ν. 4412/2016: the law and its year, read with "του"
    bool law = kLawWords.contains(previous);
    if (size == 2 && is_year(second) && law) {
      return cardinal(a) + U" του " + cardinal(b);
    }
    // 2023/2024, σεζόν 2023/24: a season of two years in a row, a range
    const Number& first = match.numbers[size - 2];
    bool season = is_year(first) &&
                  ((second.integer.size() == 4 && b == a + 1) || (second.integer.size() == 2 && b == (a + 1) % 100));
    if (size == 2 && season) {
      return cardinal(a) + joiners().range + cardinal(b);
    }
    if (size == 2 && is_year(second) && a > 12) {
      return cardinal(a) + U" του " + cardinal(b);
    }
    // 5/5 εντός παιδιάς, 7/24 εύστοχα σουτ: shots made of shots taken, read with "στα"
    if (size == 2 && a <= b && b < 100 && mentions(match.context, kShotWords)) {
      return cardinal(a) + U" στα " + cardinal(b);
    }
    // (2/12), την Πέμπτη 2/12, από τις 15/06: a day and its month
    std::u32string_view head = match.context.head();
    bool parenthesized = !head.empty() && head.back() == U'(';
    bool dated = parenthesized || kWeekdays.contains(previous) || previous == U"τις" || previous == U"στις" ||
                 previous == U"την" || previous == U"στην" || previous == U"έως" || previous == U"από";
    if (size == 2 && dated && is_day_of(a, b)) {
      return day(a) + U" " + kMonths[b - 1];
    }
    if (size == 2 && dated && a >= 1 && a <= 31 && b >= 1 && b <= 12) {
      return slashed(match); // την Πέμπτη 31/4: no such day
    }
    if (size == 3 && a >= b) {
      return std::nullopt;
    }
    // 1/2 φλιτζάνι: μισό, agreeing with its noun (μισή ώρα)
    if (size == 2 && a == 1 && b == 2) {
      return half(cues_of(match, 1));
    }
    // 1/3 ένα τρίτο, 2/3 δύο τρίτα: the numerator neuter, the denominator a neuter ordinal
    if (a < b && b < 2000) {
      return cardinal(a) + U" " + *ordinal(b, a == 1 ? U"ο" : U"α");
    }
    return std::nullopt;
  }

  std::optional<std::u32string> read_mixed_fraction(const Match& match) const override {
    // 1 1/2 ώρα: μιάμιση ώρα, ενάμιση χρόνο; 3 1/2 ώρες: τρεις και μισή
    if (match.numbers.size() == 3 && fraction_of(match) == std::pair<uint64_t, uint64_t>{1, 2} &&
        !match.text.starts_with(U'-')) {
      uint64_t whole = value(match.numbers[0]);
      Inflection f = cues_of(match, whole);
      if (whole == 1) {
        return form_of(kOneAndHalf, f);
      }
      return cardinal(whole, f) + U" και " + half({f.gender, Case::NOMINATIVE});
    }
    return PatternLanguage::read_mixed_fraction(match);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    const auto& numbers = match.numbers;
    std::u32string previous = normalized(match.context.before());
    // 2:09.02: δύο λεπτά εννέα κόμμα μηδέν δύο δευτερόλεπτα; 1:02:03.5 with its hours
    if (!numbers.back().fraction.empty()) {
      const Number& s = numbers.back();
      std::u32string seconds =
          cardinal(value(s)) + U" κόμμα " + decimals(s.fraction) + U" " + std::u32string(kSecond.many[0]);
      std::u32string minutes = count(value(numbers[numbers.size() - 2]), kMinute, Case::NOMINATIVE);
      return (numbers.size() == 3 ? count(value(numbers[0]), kHour, Case::NOMINATIVE) + U" " : U"") + minutes + U" " +
             seconds;
    }
    if (numbers.size() == 3) {
      // 2:01:35, a duration: δύο ώρες ένα λεπτό και τριάντα πέντε δευτερόλεπτα; στις 14:30:15, a clock
      uint64_t h = value(numbers[0]), m = value(numbers[1]), s = value(numbers[2]);
      if (m > 59 || s > 59) {
        return std::nullopt;
      }
      if (kHourWords.contains(previous) && h <= 24) {
        return hour(h, m) + (s ? U" και " + cardinal(s) : U""); // στις 99:10:10: a duration
      }
      std::vector<std::u32string> parts;
      if (h) {
        parts.push_back(count(h, kHour, Case::NOMINATIVE));
      }
      if (m) {
        parts.push_back(count(m, kMinute, Case::NOMINATIVE));
      }
      std::u32string seconds = count(s, kSecond, Case::NOMINATIVE);
      return parts.empty() ? seconds : s ? join(parts) + U" και " + seconds : join(parts);
    }
    // 10.30 only after στις or ώρα: otherwise a decimal (στα 10.30 ευρώ)
    if (numbers.size() == 2 && (!fits_clock(match) || (match.separator == U'.' && !kTimeWords.contains(previous)))) {
      return std::nullopt;
    }
    return hour(value(numbers[0]), numbers.size() == 2 ? value(numbers[1]) : 0);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    if (match.suffix == U"'") {
      // 15’ λεπτών: minutes, read with their noun; στο 8': the eighth minute
      if (normalized(match.context.after()).starts_with(U"λεπτ")) {
        return cardinal(n, {Gender::NEUTER, case_before(match)});
      }
      return ordinal(n, U"ο");
    }
    return ordinal(n, match.suffix);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    std::u32string previous = normalized(match.context.before());
    std::u32string next = noun_after(match);
    // κατηγορία III ή IV: the second numeral of a pair numbers the noun before the first, read or not
    std::u32string owner = previous;
    for (size_t k = 2; (previous == U"και" || previous == U"ή") && k <= 4; ++k) {
      std::u32string word = normalized(match.context.before(k));
      if (kRomanNumbered.contains(word) || kNumberedThings.contains(word)) {
        owner = word;
        break;
      }
    }
    bool keraia = match.suffix == U"΄";
    // παρ. β΄: a lowercase letter numbers an item of a list, read by its name
    if (keraia && unicode::islower(match.text[0])) {
      auto it = kLetterNames.find(match.text[0]);
      return match.text.size() == 2 && it != kLetterNames.end() ? std::optional(std::u32string(it->second)) :
                                                                  std::nullopt;
    }
    // Κάρολος Γ΄: Κάρολος ο Τρίτος; του Καρόλου Γ΄: του Καρόλου του Τρίτου; Αλβέρτος II: Αλβέρτος ο Δεύτερος
    if (kRegnalNames.contains(previous) || after_name(match)) {
      Inflection f = regnal(match);
      auto words = ordinal(n, ending_of(f));
      if (!words) {
        return std::nullopt;
      }
      return form_of(kRegnalArticles, f) + U" " + capitalized(*words);
    }
    if (kArticles.contains(previous) || previous == U"τού" || previous == U"των") {
      // ο Β΄ Παγκόσμιος Πόλεμος, της Γ΄ Λυκείου, το Α΄ εξάμηνο: an ordinal agreeing with the article and noun
      Inflection f = agreement(match);
      auto words = ordinal(n, ending_of(f));
      if (words && !next.empty() && unicode::isupper(next[0])) {
        return capitalized(*words);
      }
      return words;
    }
    if (!keraia) {
      // μέρη: I. Allegro, II. Andante: a numbered part, a neuter ordinal; not after a Latin name (EXPRESS VI.) nor
      // before an initial (I. J. Good)
      std::u32string_view tail = match.context.tail();
      bool part = tail.starts_with(U'.') &&
                  (tail.size() == 1 || (tail.size() > 2 && tail[1] == U' ' && unicode::isupper(tail[2]) &&
                                        (tail.size() == 3 || tail[3] != U'.')));
      if (part && owner == previous && (previous.empty() || std::ranges::all_of(previous, [](char32_t c) {
                                          return !unicode::isalpha(c) || is_greek(c);
                                        }))) {
        return ordinal(n, U"ο");
      }
      // Άρθρο XXIX, κατηγορία III: a Roman numeral after a noun it numbers
      if (auto it = kRomanNumbered.find(owner); it != kRomanNumbered.end()) {
        return ordinal(n, ending_of({it->second}));
      }
      if (auto words = numbered(match, n, owner)) {
        return words;
      }
      if (normalized(next).starts_with(U"αιών")) { // XX αιώνας
        return ordinal(n, ending_of({Gender::MASCULINE,
                                     case_of(normalized(next), Gender::MASCULINE, true).value_or(Case::NOMINATIVE)}));
      }
      return std::nullopt;
    }
    // Β΄ Παγκόσμιος, Α΄ εξάμηνο: by the noun after it; Κτίριο Β΄: by the noun before it; ΠΑΟΚ Β΄ stays a letter
    if (next.empty() || !unicode::isalpha(next[0])) {
      return numbered(match, n, owner);
    }
    Inflection f = agreement(match);
    auto words = ordinal(n, ending_of(f));
    return words && unicode::isupper(next[0]) ? capitalized(*words) : words;
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    return cardinal(value(match.numbers[0])); // του '80: του ογδόντα
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    std::u32string_view rest = match.suffix;
    auto it = std::ranges::find_if(kCompoundStems, [&](const auto& entry) { return rest.starts_with(entry.first); });
    if (it == kCompoundStems.end()) {
      return std::nullopt; // 8-bit: not a Greek compound
    }
    return compound(value(match.numbers[0]), rest, it->second);
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    const Noun& currency = kCurrencies.at(std::u32string(match.unit));
    Case c = case_before(match);
    if (!match.scale.empty()) {
      return scaled(number, match) + U" " + std::u32string(currency.many[slot(c)]);
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    auto cent = kCents.find(currency.one[0]);
    auto n = parse_value(amount.integer.empty() ? U"0" : amount.integer);
    bool cents = amount.fraction.size() == 2 && cent != kCents.end();
    // 1,47 ευρώ, with the word written: ένα κόμμα σαράντα επτά ευρώ; 1,47€: ένα ευρώ και σαράντα επτά λεπτά
    bool written = unicode::isalpha(match.unit[0]);
    if (!n || amount.fraction == U"000" || (!amount.fraction.empty() && (!cents || written))) {
      return read_number(number, match) + U" " + std::u32string(currency.many[slot(c)]);
    }
    uint64_t hundredths = parse_value(amount.fraction).value_or(0);
    if (hundredths == 0) {
      return count(*n, currency, c);
    }
    std::u32string words = count(hundredths, cent->second, c);
    return *n ? count(*n, currency, c) + U" και " + words : words;
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    // μήκος 59,7 εκ., 52×31 εκ., 50 εκ. μήκος: centimetres before a length word, or in a text of lengths or after a
    // dimension; else millions, as with 5 εκ. ευρώ, 5 εκ. κατοίκους, or Με 1,21 εκ., where the readers read millions
    std::u32string next = normalized(match.context.after());
    bool length_after = std::ranges::any_of(kLengthWords, [&](auto stem) { return next.starts_with(stem); });
    if ((match.scale == U"εκ." || match.scale == U"εκ") &&
        (length_after || ((normalized(match.context.before()) == U"επί" || mentions(match.context, kLengthWords)) &&
                          !gender_of(next, false)))) {
      return counted(number, match, kCentimetre);
    }
    return scaled(number, match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return read_number(number, match) + U" τοις εκατό";
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    const Noun* noun = &kUnits.at(std::u32string(match.unit));
    std::u32string_view tail = match.context.tail();
    if ((match.unit == U"R" || match.unit == U"Ρ") && tail.size() > 1 && tail[0] == U'.' && unicode::isalpha(tail[1])) {
      return std::nullopt; // R.C.40: a code, not Richter
    }
    if (match.unit == U"K" && match.text.find(U' ') == std::u32string_view::npos) {
      return std::nullopt; // 4K: a resolution; 273 K is Kelvin
    }
    // τα 70s: a decade, τα εβδομήντα; σε 30s: seconds; στα ᾽90s is DecadePattern's, with its apostrophe
    uint64_t tens = value(number);
    bool glued = match.text.find(U' ') == std::u32string_view::npos;
    std::u32string_view head = match.context.head();
    if (match.unit == U"s" && glued && number.fraction.empty() && tens >= 10 && tens < 100 && tens % 10 == 0) {
      if (!head.empty() && strings::contains(kDecadeMarks, head.back())) {
        return std::nullopt;
      }
      if (kDecadeWords.contains(normalized(match.context.before()))) {
        return cardinal(tens);
      }
    }
    // -5C, στους 35C, θερμοκρασίες 35C: Celsius after a sign or the degrees' στους, or in a text of temperatures;
    // Class 3C is a code, 3 C a letter
    std::u32string previous = normalized(match.context.before());
    if (match.unit == U"C" && (!glued || !(kSignWords.contains(previous) || previous == U"στους" ||
                                           mentions(match.context, kTemperatureWords)))) {
      return std::nullopt;
    }
    // στις 6μ., στις 12μ.: μετά μεσημβρίας, το μεσημέρι
    if (match.unit == U"μ." && kTimeWords.contains(normalized(match.context.before()))) {
      uint64_t h = value(number);
      return hour(h, 0) + (h == 12 ? U" το μεσημέρι" : U" μετά μεσημβρίας");
    }
    // 30° βαθμούς: the word is written; 180° in a text of angles: μοίρες
    if (match.unit == U"°") {
      if (normalized(match.context.after()).starts_with(U"βαθμ")) {
        return read_number(number, match);
      }
      // 125°, 360°: an angle, unless a temperature (40° Κελσίου, η θερμοκρασία 30°)
      std::u32string next = normalized(match.context.after());
      if (!next.starts_with(U"κελσ") && !next.starts_with(U"φαρεν") && !mentions(match.context, kTemperatureWords)) {
        noun = &kAngle;
      }
    }
    return counted(number, match, *noun);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // κλίμακα 1:50.000: ένα προς πενήντα χιλιάδες, a map's scale
    if (match.kind == Kind::SCORE && normalized(match.context.before(2)).starts_with(U"κλίμακ")) {
      return U" προς ";
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // QuantityRangePattern: 5% - 3% = 2%, a minus; 10€-20€, a range
    if (match.separator == U'=') {
      return U" " + joiners().minus + U" ";
    }
    if (match.separator == U'–') {
      return joiners().range;
    }
    // νίκη με 2-1: a score; the word before the range is before(2), since before(1) is its first number
    std::u32string previous = normalized(match.context.before(2));
    bool small = from.integer.size() <= 3 && to.integer.size() <= 3 && from.fraction.empty() && to.fraction.empty();
    std::u32string next = normalized(match.context.after(2));
    std::u32string_view tail = match.context.tail();
    size_t digits = 0;
    while (digits < tail.size() && unicode::isdigit(tail[digits])) {
      digits++;
    }
    bool counted =
        is_month(next) || next == U"%" || gender_of(next, false).has_value() ||
        (digits < tail.size() && (tail[digits] == U'%' || (tail[digits] == U',' && is_digit_after(tail, digits + 1))));
    // (30 Μαΐου 1839 - 24 Μαρτίου 1923): two dates, the dash between them silent
    if (is_year(from) && value(to) <= 31 && is_month(next)) {
      return U" - ";
    }
    // (0-2), (128-124), (11-25 στο 8’): a score in parentheses; but years (527-565 μ.Χ.)
    std::u32string_view head = match.context.head();
    size_t open = head.size() - std::min(head.size(), from.integer.size());
    bool points = (from.integer.size() <= 2 && to.integer.size() <= 2) || value(from) >= value(to);
    bool parenthesized = points && open > 0 && head[open - 1] == U'(' &&
                         (digits == tail.size() || tail[digits] == U')' || tail[digits] == U' ');
    bool score =
        is_score(match, kSportWords) || (small && !counted &&
                                         ((from.integer.size() <= 2 && to.integer.size() <= 2 &&
                                           (kScoreWords.contains(previous) || mentions(match.context, kSportWords))) ||
                                          parenthesized));
    if (score && to.integer.size() == 3) {
      return U" - "; // (128-124): apart, or the two read as one grouped number
    }
    return score ? joiners().score : joiners().range;
  }

private:
  // ώρα μία, στις τρεις, στις δεκατρείς και τριάντα: hours feminine, minutes neuter
  static std::u32string hour(uint64_t h, uint64_t m) {
    std::u32string words = cardinal(h == 0 ? 12 : h, {Gender::FEMININE});
    return m ? words + U" και " + cardinal(m) : words;
  }

  // A number with its noun: τρία χιλιόμετρα, ένας τόνος; a decimal takes the plural (δύο κόμμα πέντε τόνοι)
  std::u32string counted(const Number& number, const Match& match, const Noun& noun) const {
    Case c = case_before(match);
    auto n = parse_value(number.integer);
    if (!n || number.fraction.find_first_not_of(U'0') != std::u32string::npos) {
      return read_number(number, match) + U" " + std::u32string(noun.many[slot(c)]);
    }
    // 3,0 °C, 2,0 δισ. ευρώ: zero decimals are read; not 5.00 km, written like an hour
    if (!number.fraction.empty() && number.fraction.size() <= 2 &&
        !(number.decimal_mark == U'.' && number.fraction == U"00")) {
      return cardinal(*n, inflection_in(match, *n)) + U" κόμμα " + decimals(number.fraction) + U" " +
             std::u32string(noun.many[slot(c)]);
    }
    return count(*n, noun, c);
  }

  // An amount with its scale: τρία εκατομμύρια, δύο κόμμα πέντε δισεκατομμύρια, εξήντα χιλιάδες
  std::u32string scaled(const Number& number, const Match& match) const {
    return counted(number, match, kScales.at(std::u32string(match.scale)));
  }

  // Whether a capitalized Greek name stands right before a numeral (Ρογήρος Β΄, Χάακον III), not a noun that numbers
  // it (Κτίριο Β΄, Όμιλος Β΄, Παγκόσμιος Πόλεμος II) nor an acronym (ΠΑΟΚ Β΄)
  static bool after_name(const Match& match) {
    std::u32string_view head = match.context.head();
    if (head.empty() || head.back() != U' ') {
      return false;
    }
    auto words = last_words(head, 1);
    std::u32string_view word = words.empty() ? U"" : words.back();
    std::u32string lower = normalized(word);
    return word.size() >= 3 && unicode::isupper(word[0]) && std::ranges::all_of(word, is_greek) &&
           std::ranges::all_of(word.substr(1), [](char32_t c) { return unicode::islower(c); }) &&
           !kNumberedNouns.contains(lower) && !kGroupWords.contains(lower) && !kNumberedThings.contains(lower) &&
           !kArticles.contains(lower) && !kStopWords.contains(lower);
  }

  // Κτίριο Β΄, Παγκόσμιος Πόλεμος II, όροφος II: an ordinal after the Greek noun it numbers (its word), agreeing with
  // it; not after a noun of a group (Όμιλος Β΄), a name, or an acronym (ΠΑΟΚ Β΄)
  static std::optional<std::u32string> numbered(const Match& match, uint64_t n, const std::u32string& word) {
    std::u32string_view head = match.context.head();
    if (head.empty() || head.back() != U' ' || !kNumberedThings.contains(word)) {
      return std::nullopt;
    }
    auto gender = gender_of(word, true);
    if (!gender) {
      return std::nullopt;
    }
    return ordinal(n, ending_of({*gender, case_of(word, *gender, true).value_or(Case::NOMINATIVE)}));
  }

  // 30/02/2024, not a date: τριάντα κάθετος δύο κάθετος δύο χιλιάδες είκοσι τέσσερα, the slash as G16.1 reads it
  std::u32string slashed(const Match& match) const {
    std::u32string words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      words += (i == 0                              ? U"" :
                i == 2 && match.numbers.size() == 4 ? joiners().range :
                                                      U" κάθετος ") +
               cardinal(value(match.numbers[i])); // 21/11-31/11: two days, a range
    }
    return words;
  }

  // The inflection of a regnal name before its numeral: Κάρολος, του Καρόλου, τον Κάρολο; Ελισάβετ
  static Inflection regnal(const Match& match) {
    std::u32string name = normalized(match.context.before());
    std::u32string article = normalized(match.context.before(2));
    Gender gender = kFeminineNames.contains(name) ? Gender::FEMININE : Gender::MASCULINE;
    if (article == U"του" || article == U"τού" || article == U"της") {
      return {gender, Case::GENITIVE};
    }
    if (article == U"τον" || article == U"την" || article == U"στον" || article == U"στην") {
      return {gender, Case::ACCUSATIVE};
    }
    if (article == U"ο" || article == U"η") {
      return {gender, Case::NOMINATIVE};
    }
    if (gender == Gender::MASCULINE && (name.ends_with(U"ου") || name.ends_with(U"η"))) {
      return {gender, Case::GENITIVE};
    }
    if (gender == Gender::MASCULINE && (name.ends_with(U"ο") || name.ends_with(U"α"))) {
      return {gender, Case::ACCUSATIVE};
    }
    return {gender, Case::NOMINATIVE};
  }

  // The inflection of an ordinal by the article before it and the word after it: του Β΄ Παγκοσμίου, η Γ΄ Λυκείου
  static Inflection agreement(const Match& match) {
    std::u32string previous = normalized(match.context.before());
    std::u32string next = normalized(noun_after(match));
    auto it = kArticles.find(previous);
    std::optional<Gender> gender = gender_of(next, true);
    if (it != kArticles.end() && previous != U"του") {
      gender = it->second;
    }
    if (kSchools.contains(next)) {
      gender = Gender::FEMININE; // Γ΄ Δημοτικού: the third τάξη of the school
      if (it == kArticles.end()) {
        return {Gender::FEMININE, Case::NOMINATIVE};
      }
    }
    Gender g = gender.value_or(Gender::NEUTER);
    if (previous == U"του" || previous == U"τού" || previous == U"της" || previous == U"των") {
      return {g, Case::GENITIVE};
    }
    if (it != kArticles.end() && previous != U"ο" && previous != U"η" && previous != U"το") {
      return {g, Case::ACCUSATIVE}; // τον Α΄, την Β΄, στο Α΄
    }
    return {g, it != kArticles.end() ? Case::NOMINATIVE : case_of(next, g, true).value_or(Case::NOMINATIVE)};
  }

  // Β' και Γ' Εθνικής, Β', Γ' και Δ' Εθνικής: the noun after a list of numerals, which all agree with it
  static std::u32string noun_after(const Match& match) {
    bool listed = false;
    auto words = words_until(match.context.tail(), [](const auto& window) {
      return std::ranges::any_of(
          window, [](auto word) { return !is_numeral(word) && !is_joining(word) && !stripped(word).empty(); });
    });
    for (auto word : words) {
      if (is_numeral(word)) {
        listed = true;
      } else if (!is_joining(word) && !stripped(word).empty()) {
        return listed ? std::u32string(stripped(word)) : match.context.after();
      }
    }
    return match.context.after();
  }

  // μισός, μισή, μισό in a gender and case
  static std::u32string half(Inflection f) { return form_of(kHalves, f); }

  static std::u32string capitalized(std::u32string words) {
    bool start = true;
    for (char32_t& c : words) {
      if (start) {
        c = unicode::toupper(c);
      }
      start = c == U' ';
    }
    return words;
  }
};
} // namespace

const Language& language() {
  static const Greek language;
  return language;
}

} // namespace verbalis::languages::el
