#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::sk {

namespace {
using namespace text;
using namespace numbers;

size_t index(Case c) {
  return static_cast<size_t>(c);
}

bool direct(Case c) {
  return c == Case::NOMINATIVE || c == Case::ACCUSATIVE;
}

// 2, 3, 4, 22, 103: a count whose noun is a nominative plural (dva roky), not a genitive one (päť rokov)
bool few(uint64_t n) {
  return n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14);
}

// The column of kOnes and kTens for a case: päť, piatich, piatim, piatimi
size_t column(Case c) {
  switch (c) {
    case Case::GENITIVE:
    case Case::LOCATIVE:
      return 1;
    case Case::DATIVE:
      return 2;
    case Case::INSTRUMENTAL:
      return 3;
    default:
      return 0;
  }
}

// ------------------------
// ----- Number words -----
// ------------------------

// The form of a noun after a number: 1, 2-4 and 5+ in the nominative and accusative (but 22 like 5: dvadsaťdva rokov),
// the plural of the case otherwise, and the genitive singular after a decimal (dve celé päť percenta)
const std::u32string& form(const Noun& noun, uint64_t n, Case c, bool fraction = false) {
  if (fraction) {
    return noun.singular[index(Case::GENITIVE)];
  }
  if (n == 1) {
    return noun.singular[index(c)];
  }
  if (direct(c)) {
    return noun.plural[index(few(n) && n < 5 ? Case::NOMINATIVE : Case::GENITIVE)];
  }
  return noun.plural[index(c)];
}

// The gender a number takes from its noun: none in a compound before a genitive plural (dvadsaťdva eur)
std::optional<Gender> gender_for(const Noun& noun, uint64_t n, Case c) {
  return few(n) && n > 20 && direct(c) ? std::nullopt : std::optional(noun.gender);
}

std::u32string cardinal(uint64_t n, Case c = Case::NOMINATIVE, std::optional<Gender> g = std::nullopt);

// 1 to 19: after the hundreds, 1 is "jeden" (sto jeden)
std::u32string small(uint64_t n, Case c, std::optional<Gender> g, bool inside) {
  if (n == 1) {
    return std::u32string(inside && direct(c) ? U"jeden" :
                                                kOne[static_cast<size_t>(g.value_or(Gender::MASCULINE))][index(c)]);
  }
  if (n == 2 && direct(c) && g && *g != Gender::MASCULINE) {
    return U"dve";
  }
  if (n <= 4) {
    return std::u32string(kFew[n - 2][index(c)]);
  }
  return std::u32string(kOnes[n][column(c)]);
}

// The hundreds don't decline (do dvesto eur); the tens and ones do, written apart (do dvadsiatich piatich eur), but
// written as one word in the nominative and accusative and with 1 (dvadsaťpäť, s dvadsaťjeden bodmi)
std::u32string below_thousand(uint64_t n, Case c, std::optional<Gender> g, bool inside) {
  std::vector<std::u32string> words;
  uint64_t h = n / 100, r = n % 100;
  if (h) {
    words.emplace_back(kHundreds[h]);
  }
  uint64_t tens = r >= 20 ? r / 10 : 0, ones = r >= 20 ? r % 10 : r;
  if (tens && (direct(c) || ones == 1)) {
    words.push_back(std::u32string(kTens[tens][0]) + std::u32string(kCompoundOnes[ones]));
  } else if (tens) {
    words.emplace_back(kTens[tens][column(c)]);
    if (ones) {
      words.push_back(small(ones, c, g, true));
    }
  } else if (ones) {
    words.push_back(small(ones, c, g, inside || h));
  }
  return join(words);
}

// Millions and billions decline as nouns (do dvoch miliónov); thousands don't, joined to one word (dvetisíc)
std::u32string cardinal(uint64_t n, Case c, std::optional<Gender> g) {
  if (n == 0) {
    return std::u32string(kZero[index(c)]);
  }
  std::vector<std::u32string> parts;
  for (auto [scale, noun] :
       {std::pair{1000000000000ULL, &kTrillion}, {1000000000ULL, &kBillion}, {1000000ULL, &kMillion}}) {
    uint64_t q = n / scale;
    n %= scale;
    if (q) {
      parts.push_back(cardinal(q, c, gender_for(*noun, q, c)) + U" " + form(*noun, q, c)); // jeden milión
    }
  }
  if (uint64_t q = n / 1000; q) {
    std::u32string times = q == 1 ? U"" : below_thousand(q, Case::NOMINATIVE, Gender::FEMININE, false);
    parts.push_back(times + (strings::contains(times, U' ') ? U" tisíc" : U"tisíc"));
  }
  if (n %= 1000; n) {
    parts.push_back(below_thousand(n, c, g, !parts.empty()));
  }
  return join(parts);
}

// An ordinal word (in the masculine nominative) with the ending of a case and gender: druhý -> druhej, piaty -> piatej,
// tretí -> treťom
std::u32string inflected(std::u32string_view word, Case c, Gender g, bool plural) {
  char32_t last = word.back();
  size_t kind = last == U'ý' ? 0 : last == U'y' ? 1 : last == U'í' ? 2 : 3;
  std::u32string stem(word.substr(0, word.size() - 1));
  std::u32string_view ending = kOrdinalEndings[kind][plural ? 3 : static_cast<size_t>(g)][index(c)];
  if (kind == 2 && stem.ends_with(U't') && ending[0] == U'o') {
    stem.back() = U'ť';
  }
  return stem + std::u32string(ending);
}

std::u32string combining(uint64_t n);

// Every part of an ordinal declines: dvadsiateho ôsmeho, v štyridsiatom ôsmom
std::u32string ordinal(uint64_t n, Case c = Case::NOMINATIVE, Gender g = Gender::MASCULINE, bool plural = false) {
  if (n >= 1000000) {
    return cardinal(n); // ponytail: no ordinals of millions, which don't occur in text
  }
  std::vector<std::u32string> words;
  if (n >= 1000) {
    words.push_back(inflected((n < 2000 ? U"" : combining(n / 1000)) + U"tisíci", c, g, plural));
  }
  uint64_t h = n % 1000 / 100, r = n % 100;
  // 111. ročník: sto jedenásty, the hundreds a cardinal before the rest; 100. stý
  if (h) {
    words.push_back(r ? std::u32string(kHundreds[h]) : inflected(kOrdinalHundreds[h], c, g, plural));
  }
  if (r >= 20) {
    words.push_back(inflected(kOrdinalTens[r / 10], c, g, plural));
  }
  if (r % (r >= 20 ? 10 : 100) || words.empty()) {
    words.push_back(inflected(kOrdinalOnes[r >= 20 ? r % 10 : r], c, g, plural));
  }
  return join(words);
}

// The form of a number inside a compound word: päťročný, dvadsaťpäťročný, storočný, dvojdenný
std::u32string combining(uint64_t n) {
  if (n < 5) {
    return std::u32string(n ? kCombining[n] : U"nula");
  }
  std::u32string words = cardinal(n);
  std::erase(words, U' ');
  return words;
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kDigits[c - U'0']);
  }
  return join(words);
}

// 2,5: dve celé päť; 1,05: jedna celá nula päť; 0,4: nula celá štyri; 31,1: tridsaťjeden celých jedna; a
// longer fraction digit by digit. Past nula, every part declines in the case of a preposition: do dvoch celých
// piatich, pred dvoma celými piatimi, pred jednou celou deviatimi
std::u32string decimal(const Number& number, Case c = Case::NOMINATIVE) {
  uint64_t n = value(number);
  // Bluetooth 5.3, iOS 18.1: a dot marks a version, päť bodka tri
  if (number.decimal_mark == U'.') {
    const std::u32string& f = number.fraction;
    return cardinal(n) + U" bodka " + (f[0] == U'0' || f.size() > 3 ? digits(f) : cardinal(parse_value(f).value_or(0)));
  }
  if (direct(c) || n == 0) {
    c = Case::NOMINATIVE;
  }
  std::u32string_view whole = c == Case::INSTRUMENTAL ? (n == 1 ? U" celou" : U" celými") :
                              c == Case::DATIVE       ? (n == 1 ? U" celej" : U" celým") :
                              c != Case::NOMINATIVE   ? (n == 1 ? U" celej" : U" celých") :
                              n <= 1                  ? U" celá" :
                              n <= 4                  ? U" celé" :
                                                        U" celých";
  std::vector<std::u32string> words = {cardinal(n, c, Gender::FEMININE) + std::u32string(whole)};
  const std::u32string& fraction = number.fraction;
  if (fraction.size() > 3) {
    words.push_back(digits(fraction));
    return join(words);
  }
  size_t zeros = std::min(fraction.find_first_not_of(U'0'), fraction.size());
  words.insert(words.end(), zeros, U"nula");
  if (zeros < fraction.size()) {
    words.push_back(cardinal(parse_value(fraction).value_or(0), c, Gender::FEMININE));
  }
  return join(words);
}

// A number with the noun it counts, both in a case: dve koruny, do piatich kilometrov, dve celé päť percenta; a whole
// number of thousands as one number (5 tis. päťtisíc)
std::u32string amount(const Number& number, const Noun& noun, Case c) {
  if (!number.fraction.empty()) {
    // 10.5°, 12.7mm: a dot and one digit before a unit mark a decimal, not a version (desať celých päť; but
    // 802.11g)
    Number measured = number;
    measured.decimal_mark = number.fraction.size() == 1 ? U',' : number.decimal_mark;
    return decimal(measured, c) + U" " + form(noun, 0, c, true);
  }
  auto n = parse_value(number.integer);
  if (n && noun.singular[0] == U"tisíc" && *n < 1000000000) {
    return cardinal(*n * 1000, c);
  }
  std::u32string words =
      !n || is_spoken_digits(number, 7) ? digits(number.integer) : cardinal(*n, c, gender_for(noun, *n, c));
  return words + U" " + form(noun, value(number), c);
}

// -------------------
// ----- Context -----
// -------------------

std::u32string lower(std::u32string_view word) {
  return strings::to_lower(stripped(word));
}

// A written number: 13, 1,5, 2.000, -4, 09:00
bool is_numeral(std::u32string_view word) {
  if (!word.empty() && (word[0] == U'-' || word[0] == U'+' || word[0] == U'−')) {
    word.remove_prefix(1);
  }
  return !word.empty() && unicode::isdigit(word[0]) && std::ranges::all_of(word, [](char32_t c) {
    return unicode::isdigit(c) || c == U',' || c == U'.' || c == U':';
  });
}

// A word between a preposition and the number it governs: a particle (do takmer 2000) or an adjective agreeing with the
// number (za posledných 60 rokov, k jubilejnému 50. ročníku)
bool skipped(const std::u32string& word) {
  return kParticles.contains(word) || (word.size() > 3 && std::ranges::any_of(kAdjectiveEndings, [&](auto ending) {
                                         return word.ends_with(ending);
                                       }));
}

// The word governing the case of a number: the one before it, past skipped words and the earlier numbers it is listed
// with (medzi 13 a 9, od 5 do 10, v 17., 18. a 19. kole, v 17 rokoch a 37 dňoch)
std::u32string governor(const Context& context) {
  // A word opening a parenthesis ends the phrase: generácia Z (18 až 29 rokov)
  auto opens = [&](size_t k) {
    auto raw = last_words(context.head(), k);
    return k > 0 && raw.size() == k && raw[0].starts_with(U'(');
  };
  size_t k = 1;
  while (skipped(context.before(k)) && !opens(k)) {
    k++;
  }
  bool listed = kCoordinators.contains(context.before(k));
  if (listed && (is_numeral(context.before(k + 1)) || is_numeral(context.before(k + 2)))) {
    k += is_numeral(context.before(k + 1)) ? 2 : 3;
    while ((skipped(context.before(k)) || is_numeral(context.before(k))) && !opens(k)) {
      k++;
    }
  }
  return opens(k - 1) ? U"" : context.before(k);
}

// The word after a number, which it may count, past the end of a range it starts (2 až 3 hodiny); none after a
// punctuation mark, or before another number (a score: 3 1)
std::u32string next_word(const Context& context, bool written = false) {
  std::u32string_view tail = context.tail();
  if (!tail.empty() && strings::contains(text::kPunctuation, tail[0])) {
    return U"";
  }
  size_t i = 0;
  auto words = words_until(tail, [&](const auto& window) {
    i = 0;
    while (i + 1 < window.size() && (kCoordinators.contains(lower(window[i])) || lower(window[i]) == U"do") &&
           is_numeral(stripped(window[i + 1]))) {
      i += 2;
    }
    return i + 1 < window.size();
  });
  if (i >= words.size() || is_numeral(stripped(words[i]))) {
    return U"";
  }
  return written ? std::u32string(stripped(words[i])) : lower(words[i]);
}

// The gender of the unit a range ends in, when its end is read already: 1 až mínus štyri stupne Celzia
std::optional<Gender> range_unit(const Context& context) {
  static const auto units = [] {
    std::unordered_map<std::u32string, Gender> forms;
    for (const auto& [key, noun] : kUnits) {
      for (const auto* list : {&noun.singular, &noun.plural}) {
        for (const auto& form : *list) {
          forms.try_emplace(form.substr(0, form.find(U' ')), noun.gender);
        }
      }
    }
    return forms;
  }();
  auto words = first_words(context.tail(), 6);
  if (words.empty() || !kCoordinators.contains(lower(words[0]))) {
    return std::nullopt;
  }
  for (size_t i = 1; i < std::min<size_t>(words.size(), 6); ++i) {
    if (auto it = units.find(lower(words[i])); it != units.end()) {
      return it->second;
    }
  }
  return std::nullopt;
}

// The noun of kNouns a form belongs to, if every noun with that form has one gender and animacy: hráča (hráč)
const Noun* known(const std::u32string& form) {
  auto it = kNounsByForm.find(form);
  if (it == kNounsByForm.end() || std::ranges::any_of(it->second, [&](const Noun* noun) {
        return noun->gender != it->second[0]->gender || noun->animate != it->second[0]->animate;
      })) {
    return nullptr;
  }
  return it->second[0];
}

// The gender of the noun after a number, for 1 and 2 (jedna koruna, dve eurá), from kNouns, known stems and else its
// ending; none if nothing says it (jeden, dva)
std::optional<Gender> gender_of(std::u32string_view noun, Case c, bool one) {
  if (noun.size() < 3 || !unicode::isalpha(noun[0]) || kNotNouns.contains(std::u32string(noun))) {
    return std::nullopt;
  }
  if (const Noun* entry = known(std::u32string(noun))) {
    return entry->gender;
  }
  for (const auto& [stem, gender] : kNounStems) {
    if (noun.starts_with(stem)) {
      return gender;
    }
  }
  if (noun.ends_with(U"osť")) {
    return Gender::FEMININE;
  }
  char32_t last = noun.back();
  if (!direct(c)) { // jednej koruny, jednou hodinou; else jedného, jednému, jedným, jednom
    bool feminine = (c == Case::GENITIVE && (last == U'y' || last == U'e' || last == U'i')) ||
                    (c == Case::INSTRUMENTAL && noun.ends_with(U"ou"));
    return feminine ? Gender::FEMININE : Gender::MASCULINE;
  }
  if (!one) { // dve autá, dve miesta; dva roky
    return last == U'á' || last == U'a' || last == U'ä' ? Gender::NEUTER : Gender::MASCULINE;
  }
  if (last == U'a' || (c == Case::ACCUSATIVE && last == U'u')) {
    return Gender::FEMININE;
  }
  if (last == U'o' || last == U'e' || noun.ends_with(U"um")) {
    return Gender::NEUTER;
  }
  return unicode::isalpha(last) && !strings::contains(std::u32string_view(U"aáäeéiíoóôuúyý"), last) ?
             std::optional(Gender::MASCULINE) :
             std::nullopt;
}

// A noun that a number counts, which makes a year-like number a count: do 2000 eur, but od 2015 pôsobí
bool counts(std::u32string_view noun) {
  return kCountNouns.contains(std::u32string(noun)) ||
         (noun.size() > 3 && std::ranges::any_of(kCountEndings, [&](auto ending) { return noun.ends_with(ending); }));
}

// A year rather than a count: 2015, v roku 2022, but not 2000 eur
bool is_year(const Number& number, const Context& context, std::u32string_view noun) {
  bool year = number.integer.size() == 4 && !number.grouped && is_year_value(value(number));
  return kYearWords.contains(context.before()) || (year && !counts(noun));
}

// Whether a number is listed with a later one, right after it or after its noun: medzi 13 a 9, medzi 9 hodinami a 14
bool listed_after(const Context& context) {
  auto words = first_words(context.tail(), 2);
  return std::ranges::any_of(words | std::views::take(2),
                             [](auto word) { return kCoordinators.contains(lower(word)); });
}

bool ends_any(std::u32string_view word, std::initializer_list<std::u32string_view> endings) {
  return std::ranges::any_of(endings, [&](auto ending) { return word.ends_with(ending); });
}

// The case of a plain number, from the preposition before it: do piatich rokov, s dvadsiatimi bodmi, v piatich
// krajinách, na päť rokov
Case number_case(const Context& context, const Number& number, std::u32string_view noun) {
  std::u32string preposition = governor(context);
  auto it = kPrepositionCases.find(preposition);
  if (is_year(number, context, noun)) {
    return Case::NOMINATIVE; // v roku 2014, od 2015
  }
  if (it == kPrepositionCases.end()) {
    // Without a preposition, the case of the noun it counts: vyhovel 60 žiadostiam, vedie 60 percentami
    // (but viac ako 100 tisícom zákazníkov: the scale word agrees, not the number)
    bool many = value(number) != 1 && noun.size() > 3 && !noun.starts_with(U"tisíc") && !noun.starts_with(U"milión") &&
                !noun.starts_with(U"miliard");
    if (many && ends_any(noun, {U"om", U"ám", U"am", U"iam"})) {
      return Case::DATIVE;
    }
    if (many && noun.ends_with(U"mi")) {
      return Case::INSTRUMENTAL;
    }
    // respondentov starších 15 rokov: an adjective in the genitive after a noun in the genitive
    std::u32string previous = context.before();
    if (ends_any(previous, {U"ích", U"ých"}) && context.before(2).ends_with(U"ov")) {
      return Case::GENITIVE;
    }
    return Case::NOMINATIVE;
  }
  // patrí medzi 10 najlepších: among, but medzi 13 a 9 °C
  if (preposition == U"medzi" && context.before() == U"medzi" && !listed_after(context)) {
    return Case::ACCUSATIVE;
  }
  if (preposition == U"za") {
    return Case::ACCUSATIVE;
  }
  if (kAccusativePrepositions.contains(preposition)) {
    // v piatich krajinách, v jednom prípade, but na päť rokov, o tri body, na jednu hodinu; an adjective before a
    // noun in no locative plural is accusative (na 10 najlepších vtipov, o 25 nových básní, na 145 mŕtvych)
    bool adjective = ends_any(noun, {U"ých", U"ych", U"ích", U"ich"});
    bool plural = ends_any(noun, {U"och", U"ách", U"ach", U"iach"}) || (adjective && preposition != U"na");
    std::u32string second = strings::to_lower(context.after(2));
    bool locative = second.size() < 3 || ends_any(second, {U"och", U"ách", U"ach", U"iach", U"ých", U"ych"});
    plural = plural && !(adjective && (second.ends_with(U"ov") || !locative));
    bool singular = value(number) == 1 && !noun.empty() &&
                    strings::contains(std::u32string_view(U"eiu"), noun.back()) &&
                    !(noun.back() == U'u' && gender_of(noun, Case::ACCUSATIVE, true) == Gender::FEMININE);
    return plural || singular ? Case::LOCATIVE : Case::ACCUSATIVE;
  }
  return it->second;
}

// The case of an amount: v piatich percentách, o päť percent, po desiatich kilometroch, do piatich eur
Case amount_case(const Context& context) {
  std::u32string preposition = governor(context);
  auto it = kPrepositionCases.find(preposition);
  if (it == kPrepositionCases.end()) {
    return Case::NOMINATIVE;
  }
  if (preposition == U"na" || preposition == U"o" || preposition == U"za") {
    return Case::ACCUSATIVE;
  }
  return it->second;
}

// The case of a decimal: the case found only after its preposition or a number it is listed with (do 39,99 %,
// medzi 29,27 a 29,83 dňami), else the nominative (v zimných −6,5 °C, pred 100 000 až 1,8 mil. rokov)
Case decimal_case(const Context& context, Case c) {
  std::u32string word = context.before();
  return kPrepositionCases.contains(word) || (kCoordinators.contains(word) && word != U"až") ? c : Case::NOMINATIVE;
}

// The case of an amount of a number, a decimal's as decimal_case finds it
Case amount_case(const Context& context, const Number& number) {
  Case c = amount_case(context);
  return number.fraction.empty() ? c : decimal_case(context, c);
}

// The case of a clock time: o ôsmej, od deviatej, na ôsmu, pred siedmou
Case time_case(const Context& context) {
  std::u32string preposition = governor(context);
  auto it = kPrepositionCases.find(preposition);
  if (it == kPrepositionCases.end()) {
    return Case::NOMINATIVE;
  }
  return preposition == U"na" || preposition == U"za" ? Case::ACCUSATIVE : it->second;
}

// The case and gender an ordinal agrees with
struct Agreement {
  Case grammatical_case = Case::NOMINATIVE;
  Gender gender = Gender::MASCULINE;
  bool plural = false;
};

// The cases a word governs a noun in, likeliest first: v 13. minúte (locative), do 48. kola (genitive)
std::vector<Case> cases_after(const std::u32string& word) {
  if (word == U"v" || word == U"vo" || word == U"na" || word == U"o" || word == U"po") {
    return {Case::LOCATIVE, Case::ACCUSATIVE};
  }
  if (word == U"za") {
    return {Case::ACCUSATIVE, Case::INSTRUMENTAL};
  }
  if (auto it = kPrepositionCases.find(word); it != kPrepositionCases.end()) {
    return {it->second};
  }
  return {Case::NOMINATIVE, Case::GENITIVE, Case::ACCUSATIVE, Case::INSTRUMENTAL, Case::LOCATIVE, Case::DATIVE};
}

// The first of the likely cases that is possible, else the first possible one
Case pick(const std::vector<Case>& likely, std::initializer_list<Case> possible) {
  for (Case c : likely) {
    if (std::ranges::find(possible, c) != possible.end()) {
      return c;
    }
  }
  return *possible.begin();
}

// The forms of the nouns of kOrdinalNouns and of kYears, each with its case, gender and number
const std::unordered_map<std::u32string, std::vector<Agreement>>& ordinal_nouns() {
  static const auto forms = [] {
    std::unordered_map<std::u32string, std::vector<Agreement>> result;
    for (const Noun& noun : kOrdinalNouns) {
      for (size_t c = 0; c < 6; ++c) {
        result[noun.singular[c]].push_back({static_cast<Case>(c), noun.gender, false});
      }
    }
    for (size_t c = 0; c < 6; ++c) {
      result[kYears.plural[c]].push_back({static_cast<Case>(c), kYears.gender, true});
    }
    for (const Noun& noun : kPluralNouns) {
      for (size_t c = 0; c < 6; ++c) {
        result[noun.plural[c]].push_back({static_cast<Case>(c), noun.gender, true});
      }
    }
    return result;
  }();
  return forms;
}

// The case and gender of a noun after an ordinal: a known form, else its ending
Agreement noun_agreement(std::u32string_view noun, const std::vector<Case>& likely) {
  if (auto it = ordinal_nouns().find(std::u32string(noun)); it != ordinal_nouns().end()) {
    for (Case c : likely) {
      for (const Agreement& agreement : it->second) {
        if (agreement.grammatical_case == c) {
          return agreement;
        }
      }
    }
    return it->second.front();
  }
  using enum Case;
  if (noun.ends_with(U"ou")) {
    return {INSTRUMENTAL, Gender::FEMININE};
  }
  if (noun.ends_with(U"om")) {
    return {pick(likely, {INSTRUMENTAL, DATIVE}), Gender::MASCULINE};
  }
  if (noun.ends_with(U"ovi")) {
    return {DATIVE, Gender::MASCULINE};
  }
  // 41. tenista: a masculine noun in -a
  if (noun.ends_with(U"ista")) {
    return {NOMINATIVE, Gender::MASCULINE};
  }
  char32_t last = noun.empty() ? U' ' : noun.back();
  switch (last) {
    case U'a':
      return likely.front() == GENITIVE ? Agreement{GENITIVE, Gender::MASCULINE} :
                                          Agreement{NOMINATIVE, Gender::FEMININE};
    case U'o':
      return {pick(likely, {NOMINATIVE, ACCUSATIVE}), Gender::NEUTER};
    case U'y':
      return {GENITIVE, Gender::FEMININE};
    case U'i': // v 2. kvartáli
      return {pick(likely, {LOCATIVE, DATIVE, GENITIVE}), Gender::MASCULINE};
    case U'e':
      return {pick(likely, {LOCATIVE, DATIVE, GENITIVE}), Gender::FEMININE};
    case U'u': {
      // 122. hráčku, 17. bránku: a feminine accusative (but balíku); ročníku is known
      if (noun.size() > 3 && noun.ends_with(U"ku") &&
          !strings::contains(std::u32string_view(U"aáäeéiíoóôuúyý"), noun[noun.size() - 3])) {
        return {likely.size() > 2 ? ACCUSATIVE : pick(likely, {ACCUSATIVE, GENITIVE, LOCATIVE, DATIVE}),
                Gender::FEMININE};
      }
      Case c = pick(likely, {GENITIVE, LOCATIVE, DATIVE, ACCUSATIVE});
      return {c, c == ACCUSATIVE ? Gender::FEMININE : Gender::MASCULINE};
    }
    case U'í':
      return {pick(likely, {LOCATIVE, NOMINATIVE, GENITIVE, DATIVE, ACCUSATIVE}), Gender::NEUTER};
    default:
      return {pick(likely, {NOMINATIVE, ACCUSATIVE}), Gender::MASCULINE};
  }
}

// What an ordinal agrees with: the noun after it, or the adjective before that noun (1. slovenskej ligy), in the case
// its preposition allows; without one, after a noun it is a genitive (v priebehu 19. storočia)
Agreement agreement_of(const Context& context) {
  std::u32string preposition = governor(context);
  std::vector<Case> likely = cases_after(preposition);
  bool place = likely.front() == Case::LOCATIVE;
  std::u32string_view previous = preposition;
  // 70. rokov 13. storočia, začiatkom 20. storočia: after a noun, a genitive attribute
  bool attribute = !kPrepositionCases.contains(preposition) && previous.size() > 3 &&
                   (strings::contains(std::u32string_view(U"uyaei"), previous.back()) ||
                    ends_any(previous, {U"ch", U"ov", U"om"})) &&
                   !ends_any(previous, {U"la", U"lo", U"li", U"ly"});
  // Prišiel do Bratislavy. 1. kniha: a full stop ends the noun's phrase, as in Czech
  std::u32string_view head = context.head();
  while (!head.empty() && unicode::isspace(head.back())) {
    head.remove_suffix(1);
  }
  if (attribute && !head.ends_with(U'.')) {
    likely.insert(likely.begin(), Case::GENITIVE);
  }

  // The noun after it, past adjectives (na 22. ústrednej tankovej základni), of which one with a telling ending gives
  // the case (2. slovenského kola)
  using enum Case;
  static const std::vector<std::tuple<std::u32string_view, Case, Gender>> adjectives = {
      {U"ieho", GENITIVE, Gender::MASCULINE},   {U"ého", GENITIVE, Gender::MASCULINE},
      {U"eho", GENITIVE, Gender::MASCULINE},    {U"iemu", DATIVE, Gender::MASCULINE},
      {U"ému", DATIVE, Gender::MASCULINE},      {U"emu", DATIVE, Gender::MASCULINE},
      {U"ým", INSTRUMENTAL, Gender::MASCULINE}, {U"ym", INSTRUMENTAL, Gender::MASCULINE},
      {U"ím", INSTRUMENTAL, Gender::MASCULINE}, {U"om", LOCATIVE, Gender::MASCULINE},
      {U"ej", GENITIVE, Gender::FEMININE},      {U"ou", INSTRUMENTAL, Gender::FEMININE},
      {U"iu", ACCUSATIVE, Gender::FEMININE},    {U"ú", ACCUSATIVE, Gender::FEMININE},
      {U"ý", NOMINATIVE, Gender::MASCULINE},    {U"á", NOMINATIVE, Gender::FEMININE},
      {U"é", NOMINATIVE, Gender::NEUTER}};
  std::optional<Agreement> adjective;
  auto words = first_words(context.tail(), 3);
  for (size_t k = 0; k < std::min<size_t>(words.size(), 3); ++k) {
    std::u32string_view written = stripped(words[k]);
    std::u32string word = lower(written);
    if (word.empty() || !unicode::islower(written[0])) {
      break;
    }
    // A punctuation mark after a word ends the phrase: Prípadov 1. oddelenia, dokážu
    bool last = written.size() < words[k].size() && written.data() == words[k].data();
    if (!last && word.size() > 3 && !ordinal_nouns().contains(word)) {
      auto it = std::ranges::find_if(adjectives, [&](const auto& a) { return word.ends_with(std::get<0>(a)); });
      // -om is an adjective's locative after a preposition of place (v 14. sankčnom balíku), else a noun's instrumental
      if (it != adjectives.end() && (std::get<0>(*it) != U"om" || place)) {
        adjective = adjective.value_or(Agreement{std::get<1>(*it), std::get<2>(*it)});
        continue;
      }
      if (word.ends_with(U'í')) {
        continue; // a soft adjective says nothing of its case: 3. cudzí
      }
    }
    if (!adjective) {
      return noun_agreement(word, likely);
    }
    Agreement noun = noun_agreement(word, {adjective->grammatical_case});
    return {adjective->grammatical_case, adjective->gender == Gender::FEMININE ? Gender::FEMININE : noun.gender};
  }
  return adjective.value_or(noun_agreement(lower(context.after()), likely));
}

// The context of the ordinal a coordinated one shares its noun with: 12. a 13. apríla, od 10. do 12. mája, medzi 28. a
// 36. týždňom
std::optional<Context> coordinated(const Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  std::u32string_view text(head.data(), head.size() + context.text().size() + tail.size());
  auto words = first_words(tail, 5);
  static const std::unordered_set<std::u32string> joins = {U",",  U"a", U"až", U"do", U"alebo",
                                                           U"či", U"i", U"aj", U"-",  U"–"};
  // 3. útočnej a 25. samostatnej brigády: an adjective before the join
  size_t i = !words.empty() && words[0].size() > 3 &&
                     (words[0].ends_with(U'é') || words[0].ends_with(U'í') || words[0].ends_with(U"ej")) ?
                 1 :
                 0;
  if (words.size() < i + 3 || !joins.contains(std::u32string(words[i]))) {
    return std::nullopt;
  }
  // od soboty 8. do stredy 12. júna: a day of the week after the join
  size_t number = i + 1 + (kWeekdays.contains(lower(words[i + 1])) ? 1 : 0);
  if (number + 1 >= words.size() || words[number].size() < 2 || !words[number].ends_with(U'.') ||
      !std::ranges::all_of(words[number].substr(0, words[number].size() - 1), unicode::isdigit)) {
    return std::nullopt;
  }
  size_t begin = static_cast<size_t>(words[number].data() - text.data());
  return Context(text, {begin, begin + words[number].size()});
}

// 28. októbra, k 1. januáru: a day before the name of its month, in the case of that form of the month
std::optional<std::u32string> month_date(uint64_t day, const Context& context) {
  std::u32string next = lower(context.after());
  std::vector<Case> likely = cases_after(governor(context));
  if (likely.size() > 2) {
    likely.insert(likely.begin(), Case::GENITIVE); // 15. mája: pätnásteho mája
  }
  for (const auto& month : kMonths) {
    if (std::ranges::find(month, next) == month.end() || day < 1 || day > 31) {
      continue;
    }
    for (Case c : likely) {
      if (month[index(c)] == next) {
        return ordinal(day, c);
      }
    }
    return ordinal(day, static_cast<Case>(std::ranges::find(month, next) - month.begin()));
  }
  return std::nullopt;
}

// The dot of an abbreviation (hod., mld., min.) at the end of a sentence, which closes the sentence too
std::u32string closing_dot(std::u32string_view abbreviation, const Context& context) {
  return abbreviation.ends_with(U'.') && is_sentence_end(context.tail(), 0, true) ? U"." : U"";
}

// --------------------
// ----- Patterns -----
// --------------------

// 20.storočia, 1.marca: an ordinal glued to the word after it
class GluedOrdinalPattern : public Pattern {
public:
  GluedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position) || dot == position || dot + 3 >= text.size() || text[dot] != U'.' ||
        !std::all_of(text.begin() + dot + 1, text.begin() + dot + 4, unicode::islower)) {
      return std::nullopt;
    }
    return Match{
        .kind = Kind::ORDINAL, .span = {position, dot + 1}, .numbers = {digits_at(text, position)}, .suffix = U"."};
  }
};

// 02. marec 2015, 28. január 1964: a day before the nominative of its month, a date read in the genitive (druhého
// marca); after a preposition the nominative is an accusative (na 1. máj), which ordinals read
class NominativeMonthPattern : public Pattern {
public:
  NominativeMonthPattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position) || dot == position || dot - position > 2 || dot + 2 >= text.size() ||
        text[dot] != U'.' || text[dot + 1] != U' ') {
      return std::nullopt;
    }
    auto previous = last_words(text.substr(0, position), 1);
    if (!previous.empty() && kPrepositionCases.contains(lower(stripped(previous.back())))) {
      return std::nullopt;
    }
    for (size_t m = 0; m < kMonths.size(); ++m) {
      std::u32string_view name = kMonths[m][0];
      size_t end = dot + 2 + name.size();
      if (text.substr(dot + 2, name.size()) == name && (end == text.size() || !unicode::isalpha(text[end]))) {
        std::u32string month;
        for (char digit : std::to_string(m + 1)) {
          month += static_cast<char32_t>(digit);
        }
        return Match{.kind = Kind::DATE,
                     .span = {position, end},
                     .numbers = {digits_at(text, position), Number{.span = {dot + 2, end}, .integer = month}}};
      }
    }
    return std::nullopt;
  }
};

// 12.37.26 UT: a clock time with seconds written with dots, before a time zone. It is of the kind DATE, to come before
// the versions, and read_date reads it as a time.
class DottedSecondsPattern : public Pattern {
public:
  DottedSecondsPattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position > 0 && (unicode::isalnum(text[position - 1]) || text[position - 1] == U'.')) {
      return std::nullopt;
    }
    Match time{.kind = Kind::DATE, .separator = U':'};
    size_t end = position;
    for (size_t i = 0; i < 3; ++i) {
      if (i > 0 && (end >= text.size() || text[end] != U'.')) {
        return std::nullopt;
      }
      end += i > 0 ? 1 : 0;
      size_t length = digits_end(text, end) - end;
      if (length < (i == 0 ? 1 : 2) || length > 2) {
        return std::nullopt;
      }
      time.numbers.push_back(digits_at(text, end));
      end += length;
    }
    auto words = first_words(text.substr(end), 1);
    if (value(time.numbers[0]) > 23 || value(time.numbers[1]) > 59 || value(time.numbers[2]) > 59 ||
        end >= text.size() || text[end] != U' ' || words.empty() ||
        !kTimeZones.contains(std::u32string(stripped(words[0])))) {
      return std::nullopt;
    }
    time.span = {position, end};
    return time;
  }
};

// 1776 1831, 5 6 hodín, 3,4 4,2 %: two numbers of one shape, the second larger, apart by a space only, are a range
// whose dash was lost (but V roku 1940 1942 reads both years as written)
class SpacedRangePattern : public Pattern {
public:
  SpacedRangePattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto numeral = [](char32_t c) { return unicode::isdigit(c) || c == U','; };
    if (position == 0 || text[position] != U' ' || !numeral(text[position - 1])) {
      return std::nullopt;
    }
    size_t start = position, end = position + 1;
    while (start > 0 && numeral(text[start - 1])) {
      start--;
    }
    while (end < text.size() && numeral(text[end])) {
      end++;
    }
    std::u32string_view left = text.substr(start, position - start),
                        right = text.substr(position + 1, end - position - 1);
    // A whole number of 1, 2 or 4 digits on both sides, or a decimal on both
    auto shape = [](std::u32string_view s) -> std::optional<size_t> {
      size_t comma = s.find(U',');
      // Within what a double compares exactly, so std::stod below never throws
      if (s.empty() || s.size() > 15 || !unicode::isdigit(s.front()) || !unicode::isdigit(s.back()) ||
          (comma != std::u32string_view::npos && s.find(U',', comma + 1) != std::u32string_view::npos)) {
        return std::nullopt;
      }
      return comma == std::u32string_view::npos ? s.size() : 0;
    };
    auto value_of = [](std::u32string_view s) {
      std::string ascii;
      for (char32_t c : s) {
        ascii += c == U',' ? '.' : static_cast<char>(c);
      }
      return std::stod(ascii);
    };
    auto a = shape(left), b = shape(right);
    if (!a || a != b || *a == 3 || *a > 4 || value_of(right) <= value_of(left)) {
      return std::nullopt;
    }
    // Not a link of a chain of numbers, nor of a code (top 5 3D, 1/2 3, 10.5 6, 1 2 3)
    auto digit_at = [&](size_t i) { return i < text.size() && unicode::isdigit(text[i]); };
    if (start > 0 &&
        (unicode::isalnum(text[start - 1]) || strings::contains(std::u32string_view(U"-./:"), text[start - 1]) ||
         (text[start - 1] == U' ' && start > 1 && digit_at(start - 2)))) {
      return std::nullopt;
    }
    if (end < text.size() &&
        (unicode::isalnum(text[end]) || strings::contains(std::u32string_view(U"-/:"), text[end]) ||
         ((text[end] == U'.' || text[end] == U' ') && digit_at(end + 1)))) {
      return std::nullopt;
    }
    auto previous = last_words(text.substr(0, start), 1);
    if (!previous.empty() && lower(stripped(previous.back())) == U"roku") {
      return std::nullopt;
    }
    return Match{.kind = Kind::RANGE,
                 .span = {position, position + 1},
                 .numbers = {digits_at(text, start), digits_at(text, position + 1)}};
  }
};

// --------------------
// ----- Language -----
// --------------------

/**
 * Slovak numbers decline, so most readings first find the case a number takes: from the preposition before it (do
 * piatich rokov, s dvadsiatimi bodmi), and the gender of 1 and 2 from the noun after it (jedna koruna, dve eurá, dvaja
 * hráči). Ordinals are written with a dot and agree with the noun after them (v 48. kole, 17. novembra), and clock
 * hours after a preposition are feminine ordinals (o ôsmej tridsať).
 */
class Slovak final : public PatternLanguage {
public:
  Slovak() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<DatePattern>(kSlashDateFormat));
    add_pattern(std::make_unique<NominativeMonthPattern>());
    add_pattern(std::make_unique<SecondsPattern>());
    add_pattern(std::make_unique<DottedSecondsPattern>());
    add_pattern(std::make_unique<CoordinatePattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>(true, false));
    add_pattern(std::make_unique<GluedOrdinalPattern>());
    add_pattern(std::make_unique<SpacedRangePattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::NUMBER, kYearSuffixes, kYearFormat));
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<RomanPattern>(true));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    const Context& context = match.context;
    if (!number.fraction.empty()) {
      // -32.2, 501.2 sekúnd: a dot in a signed number, or one before the noun it counts, marks a decimal, not a version
      Number measured = number;
      std::u32string_view head = context.head();
      if (number.decimal_mark == U'.' && number.fraction.size() <= 2 &&
          ((!head.empty() && strings::contains(std::u32string_view(U"-−+"), head.back())) ||
           context.before() == U"mínus" || context.before() == U"plus" || known(lower(context.after())))) {
        measured.decimal_mark = U',';
      }
      return decimal(measured, decimal_case(context, number_case(context, measured, next_word(context))));
    }
    // ISBN 80-89160-02-6: every group digit by digit
    std::u32string_view head = context.head();
    size_t space = std::min(head.find_last_of(U' '), head.size());
    std::u32string_view chain = head.substr(space == head.size() ? 0 : space + 1);
    if (std::ranges::all_of(chain, [](char32_t c) { return unicode::isdigit(c) || c == U'-'; })) {
      auto words = last_words(head.substr(0, space == head.size() ? 0 : space), 1);
      if (!words.empty() && lower(words.back()) == U"isbn") {
        return digits(number.integer);
      }
    }
    // 2012-13, 2002–07: the end of a range of years, a whole year (dvetisíc dvanásť až dvetisíc trinásť)
    std::u32string start = context.before(2);
    bool after_year = number.integer.size() == 2 && context.before() == U"až" && start.size() == 4 &&
                      std::ranges::all_of(start, unicode::isdigit);
    auto first = after_year ? parse_value(start) : std::nullopt;
    if (first && is_year_value(*first, 1100, 2099) && value(number) > *first % 100) {
      return cardinal(*first / 100 * 100 + value(number));
    }
    if (!parse_value(number.integer) || is_spoken_digits(number, 7)) {
      return digits(number.integer);
    }
    uint64_t n = value(number);
    // ods. 1 písm. a), článok 3: a label after a noun of a citation, which counts nothing: odsek jeden
    if (match.kind == Kind::NUMBER && kCitationNouns.contains(context.before())) {
      return cardinal(n, Case::NOMINATIVE, Gender::MASCULINE);
    }
    if (const Noun* noun = counted(match)) {
      Case c = amount_case(context);
      return cardinal(n, c, gender_for(*noun, n, c));
    }
    // 4-2-3-1: a number in a chain of numbers counts nothing
    std::u32string_view tail = context.tail();
    // na 1:1, 0:1 zápas: a score, read already as "1 1", counts nothing either, and its 1 is a goal (jedna jedna,
    // nula jedna)
    auto next_to = [&](char32_t c) {
      return (head.size() > 1 && head.back() == c && unicode::isdigit(head[head.size() - 2])) ||
             (tail.size() > 1 && tail[0] == c && unicode::isdigit(tail[1]));
    };
    if (next_to(U' ')) {
      return n == 1 ? U"jedna" : cardinal(n);
    }
    if (next_to(U'-')) {
      return cardinal(n);
    }
    std::u32string noun = next_word(context);
    // okolo 7 hodiny: an hour, a feminine ordinal in the case of its noun
    // (but 7 1/2 hodiny: sedem a pol hodiny)
    if (auto hour = kHourNouns.find(noun);
        hour != kHourNouns.end() && n >= 5 && n <= 24 && !few(n) && match.kind != Kind::FRACTION) {
      return ordinal(n, hour->second, Gender::FEMININE);
    }
    Case c = number_case(context, number, noun);
    // 1 bojová loď: the noun a number counts may follow an adjective
    std::u32string counted_noun = noun;
    if (std::u32string second = lower(context.after(2));
        !known(noun) && known(second) &&
        std::ranges::any_of(kNounAdjectiveEndings, [&](auto ending) { return noun.ends_with(ending); })) {
      counted_noun = second;
    }
    // videl 1 hráča, mal 1 asistenciu: 1 takes the case its noun is in when the case found doesn't fit it
    const Noun* entry = known(counted_noun);
    if (entry && n == 1 && noun == lower(context.after()) && entry->singular[index(c)] != counted_noun) {
      for (Case k : {Case::ACCUSATIVE, Case::GENITIVE, Case::DATIVE, Case::LOCATIVE, Case::INSTRUMENTAL}) {
        if (entry->singular[index(k)] == counted_noun) {
          c = k;
          break;
        }
      }
    }
    // s náskokom 3 bodov: 2 to 4 before a genitive plural are in the genitive, as the noun shows
    if (entry && n >= 2 && n <= 4 && (c == Case::NOMINATIVE || c == Case::ACCUSATIVE) &&
        noun == lower(context.after()) && counted_noun == entry->plural[index(Case::GENITIVE)] &&
        counted_noun != entry->plural[index(Case::NOMINATIVE)] &&
        counted_noun != entry->plural[index(Case::ACCUSATIVE)]) {
      c = Case::GENITIVE;
    }
    // Living beings: videl jedného hráča, dvoch hráčov; dvaja hráči, but zomrelo dvoch ľudí
    if (entry && entry->animate && n >= 1 && n <= 4) { // but pre 0 hráčov: nula
      if (c == Case::ACCUSATIVE || (c == Case::NOMINATIVE && n >= 2 && counted_noun == entry->plural[1])) {
        c = Case::GENITIVE;
      } else if (c == Case::NOMINATIVE && n >= 2 && counted_noun == entry->plural[0]) {
        return std::u32string(kAnimate[n - 2]);
      }
    }
    // 1 až -4 °C: the gender of a unit after the range
    std::u32string written = next_word(context, true);
    std::optional<Gender> gender = kUnits.contains(written)       ? kUnits.at(written).gender :
                                   kCurrencies.contains(written)  ? kCurrencies.at(written).gender :
                                   is_year(number, context, noun) ? std::nullopt :
                                                                    gender_of(counted_noun, c, n == 1);
    // 1 až -4 °C, read already as "1 až mínus štyri stupne Celzia": the gender of the unit the range ends in
    if (auto unit = range_unit(context)) {
      gender = unit;
    }
    return cardinal(n, c, gender);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // šanca 1:2700, kurz 2,5:1: a ratio, jeden ku dvetisíc sedemsto; else a score, dva jeden
    if (match.kind == Kind::SCORE) {
      std::u32string_view tail = match.context.tail();
      uint64_t second = parse_value(tail.substr(0, digits_end(tail, 0))).value_or(0);
      bool odds = std::ranges::any_of(std::array{2, 3}, [&](size_t k) {
        return std::ranges::any_of(kRatioWords, [&](auto word) { return match.context.before(k).starts_with(word); });
      });
      bool ratio = odds || strings::contains(match.context.before(), U',') || second >= 100;
      return ratio ? U" ku " : joiners().score;
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  // 5ročný, 20násobok, 3x: a number glued to the lowercase word it makes
  std::u32string read_code(const Match& match) const override {
    std::u32string_view text = match.text;
    size_t end = digits_end(text, 0);
    std::u32string_view rest = text.substr(end);
    auto n = end > 0 && text[0] != U'0' ? parse_value(text.substr(0, end)) : std::nullopt;
    if (n && (rest.size() >= 3 || rest == U"x") && std::ranges::all_of(rest, unicode::islower)) {
      return glued(*n, rest);
    }
    // 15W: a number glued to its unit
    if (n && rest != U"s" && kUnits.contains(std::u32string(rest))) {
      return amount(Number{.integer = std::u32string(text.substr(0, end))}, kUnits.at(std::u32string(rest)),
                    Case::NOMINATIVE);
    }
    // 12,3palcový: a decimal glued to the word it makes, dvanásť celých tri palcový
    size_t comma = end, letters = digits_end(text, comma + 1);
    if (n && comma < text.size() && text[comma] == U',' && letters > comma + 1 && letters + 3 <= text.size() &&
        std::ranges::all_of(text.substr(letters), unicode::islower)) {
      Number number{.integer = std::u32string(text.substr(0, end)),
                    .fraction = std::u32string(text.substr(comma + 1, letters - comma - 1)),
                    .decimal_mark = U','};
      return decimal(number) + U" " + std::u32string(text.substr(letters));
    }
    return PatternLanguage::read_code(match);
  }

  std::u32string month_before_year(uint64_t month) const override { return std::u32string(kMonths[month - 1][0]); }

  std::optional<std::u32string> read_date(const Match& match) const override {
    if (match.numbers.size() == 4) {
      return read_date_range(match); // 21/11-18/12
    }
    // 28. 10. 2024: dvadsiateho ôsmeho októbra dvetisíc dvadsaťštyri; k 1. 1.: k prvému januáru
    if (match.separator == U':') {
      return read_time(match); // 12.37.26 UT, from DottedSecondsPattern
    }
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    std::u32string preposition = governor(match.context);
    auto it = kPrepositionCases.find(preposition);
    Case c = it == kPrepositionCases.end() || preposition == U"na" || it->second == Case::ACCUSATIVE ? Case::GENITIVE :
                                                                                                       it->second;
    std::vector<std::u32string> words = {ordinal(day, c), std::u32string(kMonths[month - 1][index(c)])};
    if (numbers.size() == 3) {
      words.push_back(cardinal(value(numbers[2])));
    }
    return join(words);
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 905 123 456 is a count, unless a leading zero or a word says it is a phone number (0800 123 456, volajte), or
    // it is a mobile one, from 9: 905 123 456
    if (match.kind == Kind::PHONE && !match.text.starts_with(U'0') && !kPhoneWords.contains(match.context.before()) &&
        (!is_national_phone(match, U"9") || next_to_amount(match))) {
      return std::nullopt;
    }
    std::vector<std::u32string> words;
    for (const auto& group : match.numbers) {
      std::u32string_view g = group.integer;
      size_t zeros = std::min(g.find_first_not_of(U'0'), g.size());
      words.insert(words.end(), zeros, U"nula");
      if (zeros < g.size()) {
        words.push_back(cardinal(parse_value(g.substr(zeros)).value_or(0)));
      }
    }
    return join(words);
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    if (match.numbers.size() == 3 && a >= b) {
      return std::nullopt; // 1 5/3: the whole number and the fraction read apart
    }
    // Seasons: 2023/24, 2011/2012 read as a range of two years
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    // 14/15 roční, 47/48 kg: two neighbouring numbers past 10 are a range
    if (years || (a >= 10 && b == a + 1 && second.size() <= 2)) {
      return cardinal(a) + U" až " + cardinal(a + 1);
    }
    // 1/2: jedna polovica, 2/3: dve tretiny, 5/8: päť osmín; 10/12 and the like: desať lomeno dvanásť. In the case of
    // its preposition (z 1/3: z jednej tretiny), and after a verb its object (predstavovalo 1/3: jednu tretinu; but
    // je 1/3, bola 1/3)
    if (a > 0 && a < b && b < kDenominators.size()) {
      Case c = amount_case(match.context);
      std::u32string verb = governor(match.context);
      static const std::unordered_set<std::u32string> be = {U"je",   U"sú",   U"bol",  U"bola", U"bolo",
                                                            U"boli", U"bude", U"budú", U"byť"};
      bool object = verb.size() > 2 && !be.contains(verb) && ends_any(verb, {U"l", U"la", U"lo", U"li", U"á", U"í"});
      if (c == Case::NOMINATIVE && object) {
        c = Case::ACCUSATIVE;
      }
      return cardinal(a, c, Gender::FEMININE) + U" " + form(kDenominators[b], a, c);
    }
    return cardinal(a) + U" lomeno " + cardinal(b);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    const auto& numbers = match.numbers;
    // 5 h: hours counted, not a clock time (za 2 h: za dve hodiny)
    if (numbers.size() == 1 && match.suffix == U"h") {
      return amount(numbers[0], kHour, amount_case(match.context, numbers[0]));
    }
    std::u32string w1 = match.context.before();
    // 14.30 only before h or hodín, after a word of time (o 14.30), or at a quarter (19.00, 22.30): otherwise a
    // number
    const std::u32string& minutes = numbers.size() > 1 ? numbers[1].integer : U"";
    bool quarter = minutes == U"00" || minutes == U"15" || minutes == U"30" || minutes == U"45";
    std::u32string next = lower(match.context.after());
    // od 9.00 do 19.00 hodín: the hour word after the end of a range serves both
    bool hour_word = kHourWords.contains(next) || ((next == U"do" || kCoordinators.contains(next)) &&
                                                   kHourWords.contains(lower(match.context.after(3))));
    if (match.separator == U'.' && match.suffix.empty() && !kTimeWords.contains(w1) && !quarter && !hour_word) {
      return std::nullopt;
    }
    // prehrali 20:16: a score, but o 20:15
    bool score = match.separator == U':' && match.suffix.empty() && minutes != U"00" && !kTimeWords.contains(w1) &&
                 mentions(match.context, kSportWords);
    if (!fits_clock(match) || score) {
      return std::nullopt;
    }
    Case c = time_case(match.context);
    uint64_t hours = value(numbers[0]);
    bool whole = numbers.size() == 1 || (numbers.size() == 2 && value(numbers[1]) == 0);
    // od 8.00 do 16.00: the start of a range of times
    auto after = first_words(match.context.tail(), 2);
    bool ranged = after.size() > 1 && (kCoordinators.contains(lower(after[0])) || lower(after[0]) == U"do") &&
                  is_numeral(stripped(after[1]));
    // je 14.30: štrnásť tridsať; after a preposition the hour is a feminine ordinal: o štrnástej tridsať, o jednej
    // o 0:00: o nultej hodine, the ordinal too
    std::u32string words = c == Case::NOMINATIVE ? cardinal(hours, c, Gender::FEMININE) :
                           hours == 1            ? std::u32string(kOne[1][index(c)]) :
                                                   ordinal(hours, c, Gender::FEMININE);
    std::u32string hour = c == Case::NOMINATIVE ? form(kHour, hours, c) : kHour.singular[index(c)];
    // 3. decembra 2014 06:30, 14. marec 2012, 11:30: a news item's time after its date, in hours and minutes
    std::u32string year = match.context.before(), month = match.context.before(2);
    bool dateline = c == Case::NOMINATIVE && year.size() == 4 && std::ranges::all_of(year, unicode::isdigit) &&
                    std::ranges::any_of(kMonths, [&](const auto& m) { return std::ranges::find(m, month) != m.end(); });
    if (whole) {
      if (!hour_word && !(c != Case::NOMINATIVE && ranged)) { // od ôsmej do šestnástej hodiny
        words += U" " + hour;
      }
    } else if ((!match.suffix.empty() || dateline) && numbers.size() == 2) {
      // 17:45 hod, o 08.50 h: sedemnásť hodín štyridsaťpäť minút, o ôsmej hodine päťdesiat minút
      uint64_t m = value(numbers[1]);
      words += U" " + hour + U" " + cardinal(m, Case::NOMINATIVE, Gender::FEMININE) + U" " +
               form(kMinute, m, Case::NOMINATIVE);
    } else if (c == Case::NOMINATIVE && numbers.size() == 3) {
      // v čase 15:15:19: pätnásť hodín pätnásť minút devätnásť sekúnd
      uint64_t m = value(numbers[1]), s = value(numbers[2]);
      words += U" " + hour + U" " + cardinal(m, c, Gender::FEMININE) + U" " + form(kMinute, m, c) + U" " +
               cardinal(s, c, Gender::FEMININE) + U" " + form(kSecond, s, c);
    } else {
      for (size_t i = 1; i < numbers.size(); ++i) {
        const auto& part = numbers[i].integer;
        words += U" " + (part[0] == U'0' ? digits(part) : cardinal(value(numbers[i])));
      }
    }
    return words + closing_dot(match.suffix, match.context);
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // 1980s, '80s, 90's: osemdesiate roky, v osemdesiatych rokoch; only a round number of tens (and 30s is seconds)
    uint64_t n = value(match.numbers[0]);
    bool apostrophe = match.text.find_first_of(U"'’") != std::u32string_view::npos;
    if (n % 10 != 0 || n % 100 == 0 ||
        (match.numbers[0].integer.size() < 4 && unicode::isdigit(match.text[0]) && !apostrophe)) {
      return std::nullopt;
    }
    // 90's rap, of the 1970s: with no preposition, a decade names a time of something, in the genitive
    auto cases = cases_after(governor(match.context));
    Case c = cases.size() > 1 && cases.front() == Case::NOMINATIVE ? Case::GENITIVE : cases.front();
    // v 90's rokoch: the noun written already, in its own case
    auto written = std::ranges::find(kYears.plural, lower(match.context.after()));
    if (written != kYears.plural.end()) {
      return ordinal(n % 100, static_cast<Case>(written - kYears.plural.begin()), kYears.gender, true);
    }
    return ordinal(n % 100, c, kYears.gender, true) + U" " + kYears.plural[index(c)];
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 49°12'30": štyridsaťdeväť stupňov dvanásť minút tridsať sekúnd
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      words.push_back(amount(match.numbers[i], i == 0 ? kDegree : i == 1 ? kMinute : kSecond, Case::NOMINATIVE));
    }
    return join(words);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    auto words = ordinal_reading(match);
    if (words && !match.context.tail().empty() && unicode::isalpha(match.context.tail()[0])) {
      *words += U" "; // 20.storočia
    }
    return words;
  }

  // The words of an ordinal, before the space a glued one takes
  std::optional<std::u32string> ordinal_reading(const Match& match) const {
    // 3. miesto, 23. februára; but "skončil 3. Potom" ends a sentence
    // 12. a 13. apríla, 17., 18. a 19. kole: the noun of the last of the list
    Context context = match.context;
    while (auto next = coordinated(context)) {
      context = *next;
    }
    auto words = first_words(context.tail(), 1);
    std::u32string_view next = words.empty() ? U"" : stripped(words[0]);
    uint64_t n = value(match.numbers[0]);
    // s. 8. ALF: a page number is a cardinal, its dot ending the sentence
    if (match.context.before() == U"strana") {
      return std::nullopt;
    }
    // 1. FC Košice, 1. SNP: an ordinal naming a club, before its abbreviation; but a year or an amount ending a
    // sentence stays a number: v roku 2024. USA
    if (n < 100 && next.size() >= 2 && std::ranges::all_of(next, unicode::isupper)) {
      return ordinal(n);
    }
    if (next.empty() || !unicode::islower(next[0])) {
      return std::nullopt;
    }
    if (auto date = month_date(n, context)) {
      return date;
    }
    // skončila 25. celkovo: a place after a verb of finishing agrees with its subject, in the gender of the verb
    std::u32string verb = context.before();
    if (verb.starts_with(U"skonči") && next == U"celkovo") {
      Gender g = verb.ends_with(U"la") ? Gender::FEMININE : verb.ends_with(U"lo") ? Gender::NEUTER : Gender::MASCULINE;
      return ordinal(n, Case::NOMINATIVE, g);
    }
    Agreement agreement = agreement_of(context);
    // 90. rokov: a decade, of tens only
    auto years = std::ranges::find(kYears.plural, lower(next));
    if (years != kYears.plural.end() && (n % 10 || n >= 100)) {
      return std::nullopt;
    }
    return ordinal(n, agreement.grammatical_case, agreement.gender, agreement.plural);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    // Karol IV., Karola IV.: Karol Štvrtý, Karola Štvrtého, in the case and gender of the name
    static const auto names = [] {
      std::unordered_map<std::u32string, std::pair<Case, Gender>> forms;
      for (const auto& [line, gender] : kRegnalNames) {
        auto words = strings::split(line, U' ');
        for (size_t c = 0; c < words.size(); ++c) {
          forms.try_emplace(std::u32string(words[c]), static_cast<Case>(c), gender);
        }
      }
      return forms;
    }();
    static const RomanCues cues = [] {
      RomanCues result;
      for (const auto& [form, agreement] : names) {
        result.names.insert(form);
      }
      result.before = kRomanBefore;
      return result;
    }();

    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, cues);
    // Jánom V. dopustiť: one letter after a common first name is an initial
    bool letter = match.numbers[0].span.end - match.numbers[0].span.begin == 1;
    // Matej I. Huňady, Štefan I. pravdepodobne: I. after a regnal name is no initial, unlike Ján V.
    auto before = last_words(match.context.head(), 1);
    std::u32string_view king = before.empty() ? U"" : stripped(before.back());
    bool first = n == 1 && !king.empty() && unicode::isupper(king[0]) && names.contains(match.context.before());
    if (first || (role == RomanRole::NAME && !(letter && kCommonNames.contains(match.context.before())))) {
      auto [c, gender] = names.at(match.context.before());
      std::u32string words = ordinal(n, c, gender);
      words[0] = unicode::toupper(words[0]);
      return words;
    }
    if (role == RomanRole::BEFORE) {
      // Bratislava V Bratislave: one letter before a capitalized word is the preposition
      std::u32string_view after = match.context.tail();
      after.remove_prefix(std::min(after.find_first_not_of(U' '), after.size()));
      if (letter && !match.text.ends_with(U'.') && !after.empty() && unicode::isupper(after[0])) {
        return std::nullopt;
      }
      // Tesla Model X: one letter after model names the model
      if (letter && match.context.before().starts_with(U"model")) {
        return std::nullopt;
      }
      return cardinal(n); // kapitola štyri
    }
    std::u32string previous = match.context.before();
    if (letter && kCommonNames.contains(previous)) {
      return std::nullopt;
    }
    bool dotted = match.text.ends_with(U'.') || match.context.tail().starts_with(U'.');
    // Felipeho VI., Hansa Adama II.: another regnal name, in the case of its ending
    std::u32string_view head = match.context.head();
    std::u32string_view name = head.substr(0, head.find_last_not_of(U' ') + 1);
    name = name.substr(name.find_last_of(U' ') + 1);
    // Rocky II, Šachta XVI: without its dot after a name, a cardinal (of I, V and X, but V or X alone, after a name of
    // at least three letters, not an abbreviation: Snapdragon X Elite, V hlave, ERM II)
    std::u32string_view numeral = match.text.substr(0, match.numbers[0].span.end - match.numbers[0].span.begin);
    std::u32string written = match.context.after(), next = strings::to_lower(written);
    bool named = name.size() >= 3 && unicode::isupper(name[0]) && unicode::islower(name.back()) &&
                 numeral.find_first_not_of(U"IVX") == std::u32string_view::npos && numeral != U"V" && numeral != U"X" &&
                 (written.empty() || !unicode::isupper(written[0]));
    if (!dotted && named) {
      return cardinal(n);
    }
    bool lowercase = !written.empty() && unicode::islower(written[0]);
    if (dotted && !letter && !name.empty() && unicode::isupper(name[0])) {
      // (a name in -a only before no lowercase word: Štefánika III. triedy is an order's class)
      bool consonant =
          unicode::islower(name.back()) && !strings::contains(std::u32string_view(U"aáäeéiíoóôuúyý"), name.back());
      // Mustafa III. sa, Aje II. alebo, Ramesse II.: a name in a vowel too, before a conjunction, sa, or the end
      bool loose = next.empty() || next == U"a" || next == U"sa" || next == U"alebo";
      std::optional<Case> c =
          previous.ends_with(U"ho") || (previous.ends_with(U'a') && !lowercase) ? std::optional(Case::GENITIVE) :
          previous.ends_with(U"ovi")                                            ? std::optional(Case::DATIVE) :
          previous.ends_with(U"om")                                             ? std::optional(Case::INSTRUMENTAL) :
                                      // Gregor VII. sa: a name in a consonant is a nominative (but Tatran II. liga)
              (consonant || loose) && !ordinal_nouns().contains(next) ? std::optional(Case::NOMINATIVE) :
                                                                        std::nullopt;
      if (c) {
        std::u32string words = ordinal(n, *c);
        words[0] = unicode::toupper(words[0]);
        return words;
      }
    }
    // XX. storočie, II. svetová vojna, V. zjazd: an ordinal agreeing with the lowercase word after it, with its dot, or
    // a known noun or a word of world (V. ročník, but V roku)
    if ((dotted && lowercase) || ((ordinal_nouns().contains(next) || next.starts_with(U"svetov")) && !letter)) {
      Agreement agreement = agreement_of(match.context);
      return ordinal(n, agreement.grammatical_case, agreement.gender, agreement.plural);
    }
    return std::nullopt;
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 25-ročný: dvadsaťpäťročný
    const Number& number = match.numbers[0];
    if (!number.fraction.empty() || !unicode::islower(match.suffix[0])) {
      return read_number(number, match) + U"-" + std::u32string(match.suffix);
    }
    return glued(value(number), match.suffix);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    const Number& number = match.numbers[0];
    if (number.fraction.empty() && number.integer.size() <= 2 && match.suffix.empty()) {
      if (auto date = month_date(value(number), match.context)) {
        return date; // Dňa 30 októbra: tridsiateho októbra
      }
    }
    std::u32string words = read_number(number, match);
    return match.suffix == U"r." ? words + U" roku" : words; // 2020 r.
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // 249,50 €: dvesto štyridsaťdeväť eur päťdesiat centov; 0,99 €: deväťdesiatdeväť centov; 3 mld. €: tri miliardy
    // eur
    const Noun& currency = kCurrencies.at(std::u32string(match.unit));
    Case written = amount_case(match.context, number), c = written;
    // vo výške 1,20 €: jedného eura dvadsiatich centov, but vo výške 50 eur
    if (std::u32string word = governor(match.context);
        !number.fraction.empty() && (word == U"výške" || word == U"výšku")) {
      c = Case::GENITIVE;
    }
    if (!match.scale.empty()) {
      return amount(number, kScales.at(std::u32string(match.scale)), written) + U" " +
             currency.plural[index(Case::GENITIVE)];
    }
    auto hundredth = kHundredths.find(std::u32string(match.unit));
    if (number.fraction.size() != 2 || hundredth == kHundredths.end()) {
      return amount(number, currency, written);
    }
    Number whole{.integer = number.integer, .grouped = number.grouped};
    Number cents{.integer = number.fraction};
    cents.integer.erase(0, cents.integer[0] == U'0' ? 1 : 0);
    if (value(whole) == 0) {
      return amount(cents, *hundredth->second, c);
    }
    std::u32string words = amount(whole, currency, c);
    return value(cents) ? words + U" " + amount(cents, *hundredth->second, c) : words;
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return amount(number, kScales.at(std::u32string(match.scale)), amount_case(match.context, number)) +
           closing_dot(match.scale, match.context);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return amount(number, kPercent, amount_case(match.context, number)) + spaced_suffix(match);
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    if (match.unit == U"x" && number.fraction.empty()) {
      return glued(value(number), match.unit); // 5x: five times, one word
    }
    // 12° ležiak, v 45° uhle: degrees before a noun are an adjective, dvanásťstupňový ležiak, v štyridsaťpäťstupňovom
    // uhle; by the forms of uhol, else by a noun in a consonant (a masculine nominative)
    static const std::unordered_map<std::u32string, std::u32string> angles = {
        {U"uhol", U"ý"}, {U"uhla", U"ého"},  {U"uhlu", U"ému"},   {U"uhle", U"om"},   {U"uhlom", U"ým"},
        {U"uhly", U"é"}, {U"uhlov", U"ých"}, {U"uhloch", U"ých"}, {U"uhlami", U"ými"}};
    // 28 600 s, 510 s): seconds only before punctuation, as s before a word or a number is the preposition, and s.
    // after a number of pages; but a time's seconds are seconds (trval 1:42.)
    std::u32string_view rest = match.context.tail();
    if (match.unit == U"s" && match.separator != U'′' && !rest.empty() && !strings::contains(std::u32string_view(U",;)"), rest[0])) {
      return std::nullopt;
    }
    std::u32string next = match.context.after();
    if (match.unit == U"°" && number.fraction.empty() && !next.empty() && unicode::islower(next[0])) {
      auto angle = angles.find(next);
      // 48° južnej šírky: an adjective in -ej is no noun
      bool consonant = next.size() >= 4 && !kNotNouns.contains(next) && !next.ends_with(U"ej") &&
                       std::ranges::all_of(next, unicode::isalpha) &&
                       !strings::contains(std::u32string_view(U"aáäeéiíoóôuúyý"), next.back());
      if (angle != angles.end() || consonant) {
        // pod 45° uhlom: the listed noun's ending first (stupňovým), then the nominative of an unlisted one
        return combining(value(number)) + U"stupňov" + (angle != angles.end() ? angle->second : U"ý");
      }
    }
    // vo výške 5 cm: piatich centimetrov (but v nadmorskej výške 579 m, vo výške asi 58°)
    bool height = match.context.before() == U"výške" && match.context.before(2) == U"vo";
    Case c = height && number.fraction.empty() ? Case::GENITIVE : amount_case(match.context, number);
    // trval 1:42: jednu minútu, the accusative of a time a verb of duration governs
    if (c == Case::NOMINATIVE && follows_stem(match.context, kNotation.duration_cues)) {
      c = Case::ACCUSATIVE;
    }
    return amount(number, kUnits.at(std::u32string(match.unit)), c) + closing_dot(match.unit, match.context);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // 3-1 in a text of sport is a score (tri jeden), any other a range (desať až pätnásť), as is one of an amount
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2;
    auto after = first_words(match.context.tail(), 2);
    std::u32string unit = after.size() > 1 ? std::u32string(stripped(after[1])) : U"";
    bool amount = match.kind != Kind::RANGE || (unit != U"s" && kUnits.contains(unit)) || kCurrencies.contains(unit) ||
                  unit == U"%";
    bool score = !amount && (is_score(match, kSportWords) || (small && mentions(match.context, kSportWords)));
    // Boeing 737-800, VDM 9-12176: after a name (a capitalized word, no preposition), a model's code, its hyphen kept
    // (a space would join 737 800 into one number)
    auto before = last_words(match.context.head(), 2); // ... Boeing 737, the range's joiner after its first number
    std::u32string_view name =
        before.size() < 2 || !unicode::isdigit(before.back()[0]) ? U"" : before[before.size() - 2];
    std::u32string_view tail = match.context.tail();
    // Sezóna 1930-1931: but two years, the second later, are a range after a name too
    bool years = from.integer.size() == 4 && to.integer.size() == 4 && value(from) < value(to);
    bool model = match.kind == Kind::RANGE && !years && name.size() >= 2 && unicode::isupper(name[0]) &&
                 std::ranges::all_of(name, unicode::isalpha) && !kPrepositionCases.contains(lower(name)) &&
                 !tail.substr(digits_end(tail, 0)).starts_with(U'/'); // NKP 101-37/1 reads as a code
    // od 8:00-16:30: od ôsmej do šestnástej tridsať; a range of clock times is no model's code
    if (joins_clock_times(match, U":.") && !mentions(match.context, kSportWords)) {
      return match.context.before(2) == U"od" ? U" do " : joiners().range;
    }
    return score ? joiners().score : model ? U"-" : joiners().range;
  }

private:
  // The noun an amount counts: its scale (3 mld. €), else its currency, unit or percent
  static const Noun* counted(const Match& match) {
    switch (match.kind) {
      case Kind::MONEY:
        return match.scale.empty() ? &kCurrencies.at(std::u32string(match.unit)) :
                                     &kScales.at(std::u32string(match.scale));
      case Kind::SCALE:
        return &kScales.at(std::u32string(match.scale));
      case Kind::PERCENT:
        return &kPercent;
      case Kind::UNIT:
        return &kUnits.at(std::u32string(match.unit));
      default:
        return nullptr;
    }
  }

  // A number joined to the word it makes: päťročný, dvadsaťnásobok; 3x, 2krát: trikrát, dvakrát; 5-tich: piatich
  static std::u32string glued(uint64_t n, std::u32string_view suffix) {
    if (suffix == U"x" || suffix == U"krát") {
      return n == 1 ? U"raz" : cardinal(n) + U"krát";
    }
    if (suffix == U"tich") {
      return cardinal(n, Case::GENITIVE);
    }
    return combining(n) + std::u32string(suffix);
  }
};
} // namespace

const Language& language() {
  static const Slovak language;
  return language;
}

} // namespace verbalis::languages::sk
