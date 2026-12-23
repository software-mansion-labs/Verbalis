#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::cs {

namespace {
using namespace text;
using namespace numbers;

size_t index(Case c) {
  return static_cast<size_t>(c);
}

bool direct(Case c) {
  return c == Case::NOMINATIVE || c == Case::ACCUSATIVE;
}

// 2, 3, 4, 22, 103: a count whose noun is a nominative plural (dva roky), not a genitive one (pět let)
bool few(uint64_t n) {
  return n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14);
}

// ------------------------
// ----- Number words -----
// ------------------------

// The form of a noun after a number: 1, 2-4 and 5+ in the nominative and accusative (but 22 like 5: dvacet dva korun,
// except tisíce), the plural of the case otherwise, and the genitive singular after a decimal (dvě celé pět procenta)
const std::u32string& form(const Noun& noun, uint64_t n, Case c, bool fraction = false) {
  if (fraction) {
    return noun.singular[index(Case::GENITIVE)];
  }
  if (n == 1) {
    return noun.singular[index(c)];
  }
  if (direct(c)) {
    return noun.plural[index(few(n) && (n < 5 || &noun == &kThousand) ? Case::NOMINATIVE : Case::GENITIVE)];
  }
  return noun.plural[index(c)];
}

// The gender a number takes from its noun: none before a genitive plural after 22 and the like (dvacet dva korun)
std::optional<Gender> gender_for(const Noun& noun, uint64_t n, Case c) {
  return few(n) && n > 20 && direct(c) && &noun != &kThousand ? std::nullopt : std::optional(noun.gender);
}

std::u32string cardinal(uint64_t n, Case c = Case::NOMINATIVE, std::optional<Gender> g = std::nullopt);

// 1 to 19: inside a larger number, 1 is "jedna" in every gender and case (dvacet jedna let), and 2 is "dva" (dvacet
// dva korun)
std::u32string small(uint64_t n, Case c, std::optional<Gender> g, bool inside) {
  if (n == 1) {
    // dvaceti jedné korun: inside a number, 1 declines with a feminine noun
    bool declines = !inside || (g == Gender::FEMININE && !direct(c));
    return std::u32string(declines ? kOne[static_cast<size_t>(g.value_or(Gender::FEMININE))][index(c)] : U"jedna");
  }
  if (n == 2 && direct(c) && g && *g != Gender::MASCULINE && !inside) {
    return U"dvě";
  }
  if (n <= 4) {
    return std::u32string(kFew[n - 2][index(c)]);
  }
  return std::u32string(kOnes[n][direct(c) ? 0 : 1]);
}

// dvě stě, tři sta, pět set; dvou set, dvěma stům, dvěma sty, dvou stech
std::u32string hundreds(uint64_t h, Case c) {
  std::u32string_view noun = c == Case::DATIVE       ? U"stům" :
                             c == Case::INSTRUMENTAL ? U"sty" :
                             c == Case::LOCATIVE     ? U"stech" :
                             !direct(c) || h >= 5    ? U"set" :
                             h == 2                  ? U"stě" :
                                                       U"sta";
  return cardinal(h, c, Gender::FEMININE) + U" " + std::u32string(noun);
}

std::u32string below_thousand(uint64_t n, Case c, std::optional<Gender> g, bool inside) {
  std::vector<std::u32string> words;
  uint64_t h = n / 100, r = n % 100;
  if (h) {
    // při sto osmdesáti, k sto šedesáti: 100 before more stays "sto" where it alone is "stu"
    bool sto = r && (c == Case::DATIVE || c == Case::LOCATIVE);
    words.push_back(h == 1 ? std::u32string(sto ? kHundred[0] : kHundred[index(c)]) : hundreds(h, c));
  }
  uint64_t tens = r >= 20 ? r / 10 : 0, ones = r >= 20 ? r % 10 : r;
  if (tens) {
    words.emplace_back(kTens[tens][direct(c) ? 0 : 1]);
  }
  if (ones) {
    words.push_back(small(ones, c, g, inside || h || tens));
  }
  return join(words);
}

// Every part of a number declines: do dvou tisíc pěti set korun, s dvaceti pěti body
std::u32string cardinal(uint64_t n, Case c, std::optional<Gender> g) {
  if (n == 0) {
    return std::u32string(kZero[index(c)]);
  }
  std::vector<std::u32string> parts;
  for (auto [scale, noun] : {std::pair{1000000000000ULL, &kTrillion},
                             {1000000000ULL, &kBillion},
                             {1000000ULL, &kMillion},
                             {1000ULL, &kThousand}}) {
    uint64_t q = n / scale;
    n %= scale;
    if (q) {
      // tisíc, but jeden milion, jeden bilion
      parts.push_back(q == 1 && noun != &kMillion && noun != &kTrillion ?
                          form(*noun, 1, c) :
                          cardinal(q, c, gender_for(*noun, q, c)) + U" " + form(*noun, q, c));
    }
  }
  if (n) {
    parts.push_back(below_thousand(n, c, g, !parts.empty()));
  }
  return join(parts);
}

// A year: from 1400 to 1999 in hundreds, devatenáct set třicet devět; else as a number, dva tisíce dvanáct, tisíc
// tři sta čtyřicet šest
std::u32string year(uint64_t n) {
  if (n >= 1400 && n < 2000) {
    return cardinal(n / 100) + U" set" + (n % 100 ? U" " + cardinal(n % 100) : U"");
  }
  return cardinal(n);
}

// An ordinal word (in the masculine nominative) with the ending of a case and gender: druhý -> druhé, třetí -> třetí
std::u32string inflected(std::u32string_view word, Case c, Gender g, bool plural) {
  bool soft = word.ends_with(U'í');
  std::u32string stem(word.substr(0, word.size() - 1));
  if (plural && g != Gender::NEUTER && direct(c)) {
    return stem + (soft ? U"í" : U"é"); // třicáté narozeniny, but šedesátá léta
  }
  return stem + std::u32string(kOrdinalEndings[soft ? 1 : 0][plural ? 3 : static_cast<size_t>(g)][index(c)]);
}

std::u32string combining(uint64_t n);

// Every part of an ordinal declines: dvacátého osmého, ve čtyřicátém osmém
std::u32string ordinal(uint64_t n, Case c = Case::NOMINATIVE, Gender g = Gender::MASCULINE, bool plural = false) {
  if (n >= 1000000) {
    return cardinal(n); // ponytail: no ordinals of millions, which don't occur in text
  }
  std::vector<std::u32string> words;
  if (n >= 1000) {
    words.push_back(inflected((n < 2000 ? U"" : combining(n / 1000)) + U"tisící", c, g, plural));
  }
  uint64_t h = n % 1000 / 100, r = n % 100;
  // 111. ročník: sto jedenáctý, the hundreds a cardinal before the rest; 100. stý
  if (h) {
    words.push_back(r ? below_thousand(h * 100, Case::NOMINATIVE, std::nullopt, false) :
                        inflected(kOrdinalHundreds[h], c, g, plural));
  }
  if (r >= 20) {
    words.push_back(inflected(kOrdinalTens[r / 10], c, g, plural));
  }
  if (r % (r >= 20 ? 10 : 100) || words.empty()) {
    words.push_back(inflected(kOrdinalOnes[r >= 20 ? r % 10 : r], c, g, plural));
  }
  return join(words);
}

// The form of a number inside a compound word: pětiletý, pětadvacetiletý, stoletý, dvoudenní
std::u32string combining(uint64_t n) {
  if (n < 5) {
    return std::u32string(n ? kCombining[n] : U"nula");
  }
  if (n == 100 || n == 1000) {
    return n == 100 ? U"sto" : U"tisíci";
  }
  // 21 to 99 the other way round, as one word: jednadvacetiletý, třiačtyřicetiletý
  if (uint64_t r = n % 10; n > 20 && n < 100 && r) {
    return std::u32string(kDigits[r]) + (r == 1 ? U"" : U"a") + std::u32string(kTens[n / 10][1]);
  }
  std::u32string words = cardinal(n, Case::GENITIVE);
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

// 2,5: dvě celé pět; 1,05: jedna celá nula pět; 0,4: nula celá čtyři; 31,1: třicet jedna celá jedna; a
// longer fraction digit by digit. In the genitive, dative, locative, and instrumental every part declines: kolem
// dvanácti celých pěti, k šesti celým devíti, s osmdesáti osmi celými padesáti pěti
std::u32string decimal(const Number& number, Case c = Case::NOMINATIVE, bool version = false) {
  uint64_t n = value(number);
  // Bluetooth 5.3, iOS 18.1: a version, pět tečka tři
  if (number.decimal_mark == U'.' && version) {
    const std::u32string& f = number.fraction;
    return cardinal(n) + U" tečka " + (f[0] == U'0' || f.size() > 3 ? digits(f) : cardinal(parse_value(f).value_or(0)));
  }
  c = c == Case::ACCUSATIVE || n == 0 ? Case::NOMINATIVE : c; // do nula celá nula pět
  bool one = n <= 1 || (n % 10 == 1 && n % 100 != 11);
  std::u32string_view whole = c == Case::INSTRUMENTAL ? (one ? U" celou" : U" celými") :
                              c == Case::NOMINATIVE   ? (one    ? U" celá" :
                                                         few(n) ? U" celé" :
                                                                  U" celých") :
                              one                     ? U" celé" :
                              c == Case::DATIVE       ? U" celým" :
                                                        U" celých";
  // dvacet dvě celé: the whole part agrees with celá, inside a larger number too
  std::u32string integer = cardinal(n, c, Gender::FEMININE);
  if (c == Case::NOMINATIVE && integer.ends_with(U" dva")) {
    integer.replace(integer.size() - 3, 3, U"dvě");
  }
  std::vector<std::u32string> words = {integer + std::u32string(whole)};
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

// 8,5 roku: osm a půl, before a noun of kHalves in its genitive singular; 0,5 libry: půl
std::optional<std::u32string> half(const Number& number, std::u32string_view noun, Case c) {
  auto it = kHalves.find(std::u32string(noun.substr(0, noun.find(U' '))));
  if (number.fraction != U"5" || it == kHalves.end()) {
    return std::nullopt;
  }
  uint64_t n = value(number);
  return n == 0 ? U"půl" : cardinal(n, c, it->second) + U" a půl";
}

// A number with the noun it counts, both in a case: dvě koruny, do pěti kilometrů, dvě celé pět procenta
std::u32string amount(const Number& number, const Noun& noun, Case c) {
  if (!number.fraction.empty()) {
    const std::u32string& counted = form(noun, 0, c, true);
    return half(number, counted, c).value_or(decimal(number, c)) + U" " + counted;
  }
  auto n = parse_value(number.integer);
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
    return unicode::isdigit(c) || c == U',' || c == U'.' || c == U':' || c == U'/';
  });
}

// A word between a preposition and the number it governs: a particle (do téměř 2000) or an adjective agreeing with the
// number (za posledních 60 let, k jubilejnímu 50. ročníku)
bool skipped(const std::u32string& word) {
  return kParticles.contains(word) || (word.size() > 3 && std::ranges::any_of(kAdjectiveEndings, [&](auto ending) {
                                         return word.ends_with(ending);
                                       }));
}

// The word governing the case of a number: the one before it, past skipped words and the earlier numbers it is listed
// with (mezi 13 a 9, od 5 do 10, v 17., 18. a 19. patře, v 17 letech a 37 dnech)
std::u32string governor(const Context& context) {
  // A word opening a parenthesis ends the phrase: generace Z (18 až 29 let)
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
  // se asi 2 km: "se" before a word without a sibilant is the reflexive pronoun (but se zhruba 20 lidmi)
  std::u32string next = k > 1 ? context.before(k - 1) : U"";
  if (context.before(k) == U"se" && !next.empty() && !is_numeral(next) &&
      !strings::contains(std::u32string_view(U"sšzž"), next[0])) {
    return U"";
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

// The gender of the unit a range ends in, when its end is read already: 1 až minus čtyři stupně Celsia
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

// The noun of kNouns a form belongs to, if every noun with that form has one gender and animacy: hráče (hráč), but
// not dílu (díl, dílo)
const Noun* known(const std::u32string& form) {
  auto it = kNounsByForm.find(form);
  if (it == kNounsByForm.end() || std::ranges::any_of(it->second, [&](const Noun* noun) {
        return noun->gender != it->second[0]->gender || noun->animate != it->second[0]->animate;
      })) {
    return nullptr;
  }
  return it->second[0];
}

// The gender of the noun after a number, for 1 and 2 (jedna koruna, dvě eura), from kNouns, known stems and else its
// ending; none if nothing says it (jedna, dva)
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
  if (noun.ends_with(U"ost")) {
    return Gender::FEMININE;
  }
  char32_t last = noun.back();
  if (!direct(c)) { // jedné koruny, jednou hodinou; else jednoho, jednomu, jedním, jednom
    bool feminine =
        (c == Case::GENITIVE && (last == U'y' || last == U'i')) || (c == Case::INSTRUMENTAL && noun.ends_with(U"ou"));
    return feminine ? Gender::FEMININE : Gender::MASCULINE;
  }
  if (!one) { // dvě eura, dvě století; dva roky
    return last == U'a' || last == U'í' ? Gender::NEUTER : Gender::MASCULINE;
  }
  if (last == U'a' || last == U'e' || (c == Case::ACCUSATIVE && last == U'u')) {
    return Gender::FEMININE;
  }
  if (last == U'o' || last == U'í' || noun.ends_with(U"um")) {
    return Gender::NEUTER;
  }
  return unicode::isalpha(last) && !strings::contains(std::u32string_view(U"aeiouyáéíóúůýě"), last) ?
             std::optional(Gender::MASCULINE) :
             std::nullopt;
}

// A noun that a number counts, which makes a year-like number a count: do 2000 korun, but od 2015 působí
bool counts(std::u32string_view noun) {
  return kCountNouns.contains(std::u32string(noun)) ||
         std::ranges::any_of(kCountEndings, [&](auto ending) { return noun.ends_with(ending); });
}

// A year rather than a count: 2015, v roce 2022, but not 2000 korun
bool is_year(const Number& number, const Context& context, std::u32string_view noun) {
  bool year = number.integer.size() == 4 && !number.grouped && is_year_value(value(number));
  return kYearWords.contains(context.before()) || (year && !counts(noun));
}

// Whether a number is listed with a later one, right after it or after its noun: mezi 13 a 9, mezi 9 hodinami a 14
// (the later one may be read already: mezi 13 až devíti stupni)
bool listed_after(const Context& context) {
  auto words = first_words(context.tail(), 2);
  return std::ranges::any_of(words | std::views::take(2),
                             [](auto word) { return kCoordinators.contains(lower(word)); });
}

// až po 20-30 °C: "po" after "až" is "up to", with an accusative (but po 30 kusech)
bool up_to(const Context& context) {
  for (size_t k = 1; k < 5; ++k) {
    if (context.before(k) == U"po") {
      return context.before(k + 1) == U"až";
    }
  }
  return false;
}

// The case of a plain number, from the preposition before it: do pěti let, s dvaceti body, v pěti zemích, v pět hodin
Case number_case(const Context& context, const Number& number, std::u32string_view noun) {
  std::u32string preposition = governor(context);
  // kromě toho se 37: "se" before a number not said with a sibilant is the reflexive pronoun, unless an instrumental
  // follows (se sedmi, se 42 pasažéry)
  bool instrumental = noun.ends_with(U'y') || noun.ends_with(U"mi");
  if (preposition == U"se" && !instrumental &&
      !strings::contains(std::u32string_view(U"sšzž"), cardinal(value(number))[0])) {
    preposition.clear();
  }
  // na dobu 4 let: 2 to 4 before "let", not "roky", is a genitive
  if (noun == U"let" && value(number) >= 2 && value(number) <= 4) {
    return Case::GENITIVE;
  }
  auto it = kPrepositionCases.find(preposition);
  if (is_year(number, context, noun)) {
    return Case::NOMINATIVE; // v roce 2014, od 2015
  }
  if (it == kPrepositionCases.end()) {
    // Without a preposition, the case of the noun it counts: vyhověl 60 žádostem, vede 60 procenty
    // (but více než 100 tisícům zákazníkům: the scale word agrees, not the number)
    bool many = value(number) != 1 && noun.size() > 3 && !noun.starts_with(U"tisíc") && !noun.starts_with(U"milion") &&
                !noun.starts_with(U"miliard");
    if (many && (noun.ends_with(U"ům") || noun.ends_with(U"ám") ||
                 (noun.size() > 4 && noun.ends_with(U"em") && !kCountNouns.contains(std::u32string(noun))))) {
      return Case::DATIVE;
    }
    if (many && (noun.ends_with(U"ami") || noun.ends_with(U"emi") || kInstrumentals.contains(std::u32string(noun)))) {
      return Case::INSTRUMENTAL;
    }
    // přičtení 20 bodů, vytvoření 200 míst: after a verbal noun, the genitive of a count (but vedení 3:1)
    std::u32string previous = context.before();
    if ((previous.ends_with(U"ení") || previous.ends_with(U"ání")) && noun.size() > 2 && noun != U"krát") {
      return Case::GENITIVE;
    }
    // respondentů starších 15 let: an adjective in the genitive after a noun in the genitive
    if ((previous.ends_with(U"ích") || previous.ends_with(U"ých")) && context.before(2).ends_with(U"ů")) {
      return Case::GENITIVE;
    }
    return Case::NOMINATIVE;
  }
  // patří mezi 10 nejlepších: among, but mezi 13 a 9 °C
  if (preposition == U"mezi" && context.before() == U"mezi" && !listed_after(context)) {
    return Case::ACCUSATIVE;
  }
  if (preposition == U"za" || (preposition == U"po" && up_to(context))) {
    return Case::ACCUSATIVE;
  }
  if (kAccusativePrepositions.contains(preposition)) {
    // v pěti zemích, v jednom případě, but v pět hodin, na dva roky, na jednu hodinu
    bool plural = noun.ends_with(U"ech") || noun.ends_with(U"ích") || noun.ends_with(U"ách") ||
                  (noun.ends_with(U"ých") && preposition != U"na"); // o 170 zraněných, but na 145 mrtvých
    // na 10 nejbrutálnějších vtípků, o 25 nových básní: an adjective before a noun in no locative plural (but -ích
    // may be the noun itself: ve 13 krajích)
    bool adjective = noun.ends_with(U"ých") || noun.ends_with(U"ích");
    std::u32string second = strings::to_lower(context.after(2));
    bool locative = second.size() < 3 || std::ranges::any_of(std::array{U"ech", U"ích", U"ách", U"ých"},
                                                             [&](auto end) { return second.ends_with(end); });
    plural = plural && !(adjective && (second.ends_with(U"ů") || (noun.ends_with(U"ých") && !locative)));
    bool singular = value(number) == 1 && !noun.empty() &&
                    strings::contains(std::u32string_view(U"ěeiu"), noun.back()) &&
                    !(noun.back() == U'u' && gender_of(noun, Case::ACCUSATIVE, true) == Gender::FEMININE);
    // v 51 ze 153: one part of a whole, in the locative
    bool part = (noun == U"z" || noun == U"ze") && preposition.starts_with(U'v');
    return plural || singular || part ? Case::LOCATIVE : Case::ACCUSATIVE;
  }
  return it->second;
}

// The case of an amount: v pěti procentech, o pět procent, po deseti kilometrech, do pěti korun
Case amount_case(const Context& context) {
  std::u32string preposition = governor(context);
  auto it = kPrepositionCases.find(preposition);
  if (it == kPrepositionCases.end()) {
    return Case::NOMINATIVE;
  }
  // od -2,5 °C po 2,5 °C: "po" ending a range is "up to", with an accusative
  bool range_end = preposition == U"po" &&
                   (up_to(context) || std::ranges::any_of(std::views::iota(size_t{2}, size_t{9}),
                                                          [&](size_t k) { return context.before(k) == U"od"; }));
  if (preposition == U"na" || preposition == U"o" || preposition == U"za" || range_end) {
    return Case::ACCUSATIVE;
  }
  return it->second;
}

// The case of a clock time: ve čtrnáct třicet, od devíti hodin, k osmi hodinám
Case time_case(const Context& context) {
  std::u32string preposition = governor(context);
  auto it = kPrepositionCases.find(preposition);
  if (it == kPrepositionCases.end()) {
    return Case::NOMINATIVE;
  }
  return kAccusativePrepositions.contains(preposition) ? Case::ACCUSATIVE : it->second; // v jednu patnáct
}

// The case and gender an ordinal agrees with
struct Agreement {
  Case grammatical_case = Case::NOMINATIVE;
  Gender gender = Gender::MASCULINE;
  bool plural = false;
};

// The cases a word governs a noun in, likeliest first: ve 13. minutě (locative), do 48. kola (genitive)
std::vector<Case> cases_after(const std::u32string& word) {
  if (word == U"v" || word == U"ve" || word == U"na" || word == U"o" || word == U"po") {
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
      result[kYears.plural[c]].push_back({static_cast<Case>(c), Gender::NEUTER, true});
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
    return {pick(likely, {INSTRUMENTAL, ACCUSATIVE}), Gender::FEMININE};
  }
  if (noun.ends_with(U"em") || noun.ends_with(U"ím")) {
    return {INSTRUMENTAL, Gender::MASCULINE};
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
    case U'i':
      return {pick(likely, {GENITIVE, LOCATIVE, DATIVE}), Gender::FEMININE};
    case U'e':
    case U'ě':
      return {pick(likely, {LOCATIVE, DATIVE, GENITIVE}), Gender::FEMININE};
    case U'u': {
      // 122. hráčku, 17. branku: a feminine accusative (but balíku); ročníku is known
      if (noun.size() > 3 && noun.ends_with(U"ku") &&
          !strings::contains(std::u32string_view(U"aeiouyáéíóúůýě"), noun[noun.size() - 3])) {
        return {likely.size() > 2 ? ACCUSATIVE : pick(likely, {ACCUSATIVE, GENITIVE, LOCATIVE, DATIVE}),
                Gender::FEMININE};
      }
      Case c = pick(likely, {GENITIVE, LOCATIVE, DATIVE, ACCUSATIVE});
      return {c, c == ACCUSATIVE ? Gender::FEMININE : Gender::MASCULINE};
    }
    case U'í':
      return {pick(likely, {NOMINATIVE, GENITIVE, LOCATIVE, DATIVE, ACCUSATIVE}), Gender::NEUTER};
    default:
      return {pick(likely, {NOMINATIVE, ACCUSATIVE}), Gender::MASCULINE};
  }
}

// What an ordinal agrees with: the noun after it, or the adjective before that noun (1. české ligy), in the case its
// preposition allows; without one, after a noun it is a genitive (v průběhu 19. století)
Agreement agreement_of(const Context& context) {
  std::u32string preposition = governor(context);
  std::vector<Case> likely = cases_after(preposition);
  std::u32string_view previous = preposition;
  // 70. let 13. století, počátkem 20. století: after a noun, a genitive attribute
  // v prvním desetiletí 21. století: a noun in -letí is no adjective
  bool attribute = previous == U"let" || previous.ends_with(U"letí") ||
                   (!kPrepositionCases.contains(preposition) && previous.size() > 3 &&
                    (strings::contains(std::u32string_view(U"uyaěeiůň"), previous.back()) ||
                     previous.ends_with(U"ch") || previous.ends_with(U"em")) &&
                    !previous.ends_with(U"la") && !previous.ends_with(U"lo") && !previous.ends_with(U"li") &&
                    !previous.ends_with(U"ly"));
  // Moravy a Slezska. 1. vyd.: a full stop ends the noun's phrase
  std::u32string_view head = context.head();
  while (!head.empty() && unicode::isspace(head.back())) {
    head.remove_suffix(1);
  }
  if (attribute && !head.ends_with(U'.')) {
    likely.insert(likely.begin(), Case::GENITIVE);
  }

  // The noun after it, past adjectives (na 22. ústřední tankové základně), of which one with a telling ending gives the
  // case (2. českého kola)
  using enum Case;
  static const std::vector<std::tuple<std::u32string_view, Case, Gender>> adjectives = {
      {U"ého", GENITIVE, Gender::MASCULINE}, {U"ému", DATIVE, Gender::MASCULINE},
      {U"ém", LOCATIVE, Gender::MASCULINE},  {U"ým", INSTRUMENTAL, Gender::MASCULINE},
      {U"ího", GENITIVE, Gender::MASCULINE}, {U"ímu", DATIVE, Gender::MASCULINE},
      {U"ím", LOCATIVE, Gender::MASCULINE},  {U"ý", NOMINATIVE, Gender::MASCULINE},
      {U"á", NOMINATIVE, Gender::FEMININE}};
  std::optional<Agreement> adjective;
  // 11. samostatné gardové brigády, ve 4. cenové: an adjective in -é is no feminine nominative or accusative
  bool soft_e = false;
  Agreement oblique{pick(likely, {GENITIVE, LOCATIVE, DATIVE}), Gender::FEMININE};
  auto words = first_words(context.tail(), 3);
  for (size_t k = 0; k < std::min<size_t>(words.size(), 3); ++k) {
    std::u32string_view written = stripped(words[k]);
    std::u32string word = lower(written);
    if (word.empty() || !unicode::islower(written[0])) {
      break;
    }
    // A punctuation mark after a word ends the phrase: Případů 1. oddělení, dokáží
    bool last = written.size() < words[k].size() && written.data() == words[k].data();
    if (!last && word.size() > 3 && !ordinal_nouns().contains(word)) {
      auto it = std::ranges::find_if(adjectives, [&](const auto& a) { return word.ends_with(std::get<0>(a)); });
      if (it != adjectives.end()) {
        // v 14. sankčním balíku: -ím is a locative after a preposition of place, else an instrumental
        Case c = std::get<0>(*it) == U"ím" && std::ranges::find(likely, LOCATIVE) == likely.end() ? INSTRUMENTAL :
                                                                                                    std::get<1>(*it);
        adjective = adjective.value_or(Agreement{c, std::get<2>(*it)});
        continue;
      }
      if (word.ends_with(U'é') || word.ends_with(U'í')) {
        soft_e = soft_e || word.ends_with(U'é');
        continue;
      }
    }
    if (!adjective) {
      if (soft_e && word.size() <= 3) {
        return oblique;
      }
      Agreement noun = noun_agreement(word, likely);
      bool direct_feminine = noun.gender == Gender::FEMININE && !noun.plural && direct(noun.grammatical_case);
      return soft_e && direct_feminine ? oblique : noun;
    }
    Agreement noun = noun_agreement(word, {adjective->grammatical_case});
    return {adjective->grammatical_case, adjective->gender == Gender::FEMININE ? Gender::FEMININE : noun.gender};
  }
  return adjective.value_or(soft_e ? oblique : noun_agreement(lower(context.after()), likely));
}

// The context of the ordinal a coordinated one shares its noun with: 12. a 13. dubna, od 10. do 12. května, mezi 28. a
// 36. týdnem
std::optional<Context> coordinated(const Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  std::u32string_view text(head.data(), head.size() + context.text().size() + tail.size());
  auto words = first_words(tail, 5);
  static const std::unordered_set<std::u32string> joins = {U",", U"a", U"až", U"do", U"nebo", U"či", U"i", U"-", U"–"};
  // 3. útočné a 25. samostatné brigády: an adjective before the join
  size_t i = !words.empty() && words[0].size() > 3 && (words[0].ends_with(U'é') || words[0].ends_with(U'í')) ? 1 : 0;
  if (words.size() < i + 3 || !joins.contains(std::u32string(words[i]))) {
    return std::nullopt;
  }
  // od soboty 8. do středy 12. června: a day of the week after the join
  size_t number = i + 1 + (kWeekdays.contains(lower(words[i + 1])) ? 1 : 0);
  if (number + 1 >= words.size() || words[number].size() < 2 || !words[number].ends_with(U'.') ||
      !std::ranges::all_of(words[number].substr(0, words[number].size() - 1), unicode::isdigit)) {
    return std::nullopt;
  }
  size_t begin = static_cast<size_t>(words[number].data() - text.data());
  return Context(text, {begin, begin + words[number].size()});
}

// 28. října, k 1. lednu: a day before the name of its month, in the case of that form of the month
std::optional<std::u32string> month_date(uint64_t day, const Context& context) {
  std::u32string next = lower(context.after());
  std::vector<Case> likely = cases_after(governor(context));
  if (likely.size() > 2) {
    likely.insert(likely.begin(), Case::GENITIVE); // 15. září: patnáctého září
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

// -------------------
// ----- Pattern -----
// -------------------

const Keys kEnglishCurrencies = {U"US$", U"$", U"£"};
const Keys kUnitKeys = keys_of(kUnits);
const Keys kScaleKeys = [] {
  Keys keys = keys_of(kScales);
  std::ranges::copy(keys_of(kScaleWords), std::back_inserter(keys));
  return keys;
}();

// 15.století, 9.místo: an ordinal glued to the word after it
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

// 12,'000: thousands after a comma and an apostrophe, dvanáct tisíc
class CommaApostrophePattern : public Pattern {
public:
  CommaApostrophePattern() : Pattern(Kind::NUMBER) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t comma = digits_end(text, position);
    if (!is_clear_before(text, position) || comma == position || comma - position > 3 ||
        !text.substr(comma).starts_with(U",'") || digits_end(text, comma + 2) != comma + 5) {
      return std::nullopt;
    }
    std::u32string integer(text.substr(position, comma - position));
    integer += text.substr(comma + 2, 3);
    return Match{.kind = Kind::NUMBER,
                 .span = {position, comma + 5},
                 .numbers = {Number{.span = {position, comma + 5}, .integer = integer, .grouped = true}}};
  }
};

// $104,000, $126,924.49, $15.5bn, £60 milionů: a dollar or pound amount with English comma groups, or with a scale
// written out after it. Other amounts are left to the generic patterns.
class EnglishMoneyPattern : public Pattern {
public:
  EnglishMoneyPattern() : Pattern(Kind::MONEY) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position)) {
      return std::nullopt;
    }
    // 12,15$ miliard: the currency after a number, and a scale after both
    for (const Number& number : numbers_at(text, position, kNotation.group_separators, kNotation.decimal_separators)) {
      size_t sign = skip_space(text, number.span.end);
      for (auto currency : keys_at(text, sign, kEnglishCurrencies)) {
        size_t scale = skip_space(text, sign + currency.size());
        for (auto key : keys_at(text, scale, kScaleKeys)) {
          if (scale > sign + currency.size() && is_clear_after(text, scale + key.size())) {
            return Match{.kind = Kind::MONEY,
                         .span = {position, scale + key.size()},
                         .numbers = {number},
                         .unit = currency,
                         .scale = key};
          }
        }
      }
    }
    for (auto currency : keys_at(text, position, kEnglishCurrencies)) {
      size_t start = skip_space(text, position + currency.size());
      std::vector<Number> numbers;
      for (const Number& number : numbers_at(text, start, U",", U".")) {
        if (number.grouped) {
          numbers.push_back(number);
        }
      }
      std::ranges::copy(numbers_at(text, start, kNotation.group_separators, kNotation.decimal_separators),
                        std::back_inserter(numbers));
      for (const Number& number : numbers) {
        Match money{.kind = Kind::MONEY, .span = {position, number.span.end}, .numbers = {number}, .unit = currency};
        size_t scale = skip_space(text, number.span.end);
        for (auto key : keys_at(text, scale, kScaleKeys)) {
          if (is_clear_after(text, scale + key.size())) {
            money.scale = key;
            money.span.end = scale + key.size();
            break;
          }
        }
        if ((number.grouped && number.decimal_mark != U',') || !money.scale.empty()) {
          return money;
        }
        // $2 –$200: a range of two amounts, each with its currency
        size_t dash = skip_space(text, number.span.end);
        size_t next =
            dash < text.size() && (text[dash] == U'-' || text[dash] == U'–') ? skip_space(text, dash + 1) : text.size();
        if (number.fraction.empty() && text.substr(next).starts_with(currency) &&
            is_digit_after(text, next + currency.size())) {
          Number to = digits_at(text, next + currency.size());
          if (is_clear_after(text, to.span.end)) {
            return Match{.kind = Kind::MONEY,
                         .span = {position, to.span.end},
                         .numbers = {number, to},
                         .unit = currency,
                         .separator = U'-'};
          }
        }
      }
    }
    return std::nullopt;
  }
};

// 10 −8, 10−2: a negative power of ten, with a minus sign (not a hyphen), matched whole as a difference with the
// separator ^; its numbers are the ten and the exponent
class PowerPattern : public Pattern {
public:
  PowerPattern() : Pattern(Kind::DIFFERENCE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position) || !text.substr(position).starts_with(U"10")) {
      return std::nullopt;
    }
    size_t minus = position + 2 < text.size() && text[position + 2] == U' ' ? position + 3 : position + 2;
    if (minus >= text.size() || text[minus] != U'−' || !is_digit_after(text, minus + 1)) {
      return std::nullopt;
    }
    Number exponent = digits_at(text, minus + 1);
    if (exponent.integer.size() > 2 || !is_clear_after(text, exponent.span.end)) {
      return std::nullopt;
    }
    Match power{.kind = Kind::DIFFERENCE,
                .span = {position, exponent.span.end},
                .numbers = {digits_at(text, position), exponent},
                .separator = U'^'};
    // 10 −2 Torr: the unit after it, in the genitive singular (deset na minus druhou torru)
    size_t unit = skip_space(text, exponent.span.end);
    for (auto key : keys_at(text, unit, kUnitKeys)) {
      if (unit > exponent.span.end && is_clear_after(text, unit + key.size())) {
        power.span.end = unit + key.size();
        power.unit = key;
        break;
      }
    }
    return power;
  }
};

// (†84): the age someone died at, matched whole as a difference with the separator †
class DeathAgePattern : public Pattern {
public:
  DeathAgePattern() : Pattern(Kind::DIFFERENCE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!text.substr(position).starts_with(U"(†") || !is_digit_after(text, position + 2)) {
      return std::nullopt;
    }
    Number age = digits_at(text, position + 2);
    size_t end = age.span.end;
    if (age.integer.size() > 3 || value(age) > 120 || end >= text.size() || text[end] != U')') {
      return std::nullopt;
    }
    return Match{.kind = Kind::DIFFERENCE, .span = {position, end + 1}, .numbers = {age}, .separator = U'†'};
  }
};

// až –8 °C: a dash apart from the number after a preposition is its minus sign (normalized to "až - 8")
class SpacedSignPattern : public Pattern {
public:
  SpacedSignPattern() : Pattern(Kind::SIGN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (text[position] != U'-' || position < 2 || text[position - 1] != U' ' || position + 2 >= text.size() ||
        text[position + 1] != U' ' || !unicode::isdigit(text[position + 2])) {
      return std::nullopt;
    }
    size_t start = position - 1;
    while (start > 0 && unicode::isalpha(text[start - 1])) {
      start--;
    }
    std::u32string word = strings::to_lower(text.substr(start, position - 1 - start));
    if (!kSignPrepositions.contains(word)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::SIGN, .span = {position, position + 2}};
  }
};

// --------------------
// ----- Language -----
// --------------------

/**
 * Czech numbers decline, so most readings first find the case a number takes: from the preposition before it (do pěti
 * let, s dvaceti body), and the gender of 1 and 2 from the noun after it (jedna koruna, dvě eura). Ordinals are written
 * with a dot and agree with the noun after them (ve 48. kole, 23. února).
 */
class Czech final : public PatternLanguage {
public:
  Czech() : PatternLanguage({.characters = &kCharacters, .terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    add_pattern(std::make_unique<DatePattern>(kSlashDateFormat));
    add_pattern(std::make_unique<CoordinatePattern>());
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>(true, false));
    add_pattern(std::make_unique<GluedOrdinalPattern>());
    add_pattern(std::make_unique<SuffixPattern>(Kind::NUMBER, kYearSuffixes, kYearFormat));
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<RomanPattern>(true));
    add_pattern(std::make_unique<EnglishMoneyPattern>());
    add_pattern(std::make_unique<CommaApostrophePattern>());
    add_pattern(std::make_unique<PowerPattern>());
    add_pattern(std::make_unique<DeathAgePattern>());
    add_pattern(std::make_unique<SpacedSignPattern>());
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    const Context& context = match.context;
    // 45085/4-1109: after the dash of a code, read as "pomlčka" already, digit by digit (jedna jedna nula devět)
    std::u32string_view code_head = match.context.head();
    if (number.fraction.empty() && code_head.ends_with(U" pomlčka ") &&
        code_head.substr(0, code_head.size() - 9).rfind(U" lomeno ") != std::u32string_view::npos &&
        code_head.substr(0, code_head.size() - 9)
                .find(U' ', code_head.substr(0, code_head.size() - 9).rfind(U" lomeno ") + 8) ==
            std::u32string_view::npos) {
      return digits(number.integer);
    }
    if (!number.fraction.empty()) {
      // Bluetooth 5.3, verze 2.0, doi:10.1038: a dot after a name, "verze", or glued to a word marks a version; else
      // it is a decimal point, as in plocha 1.61 m or Hodnocení: 4.9
      std::u32string_view head = context.head();
      std::u32string_view previous = head.substr(0, head.find_last_not_of(U' ') + 1);
      previous = previous.substr(previous.find_last_of(U' ') + 1);
      bool version = (!head.empty() && head.back() != U' ') ||
                     (!previous.ends_with(U':') && std::ranges::any_of(previous, unicode::isupper)) ||
                     previous.starts_with(U"verz");
      // 8,5 a 5,5 roku: past the later number, read already (osm a půl a pět a půl roku)
      std::u32string noun = next_word(context);
      auto words = first_words(context.tail(), 6);
      if (!words.empty() && kCoordinators.contains(lower(words[0]))) {
        for (auto word : words | std::views::take(6)) {
          if (kHalves.contains(lower(stripped(word)))) {
            noun = lower(stripped(word));
            break;
          }
        }
      }
      if (auto halved = number.decimal_mark == U'.' && version ?
                            std::nullopt :
                            half(number, noun, number_case(context, number, noun))) {
        return *halved;
      }
      return decimal(number, Case::NOMINATIVE, version);
    }
    // ISBN 80-86517-64-0: each part of a book's number, digit by digit
    std::u32string_view code = context.head();
    code = code.substr(0, code.find_last_not_of(U"0123456789-") + 1);
    if (code.substr(0, code.find_last_not_of(U" :") + 1).ends_with(U"ISBN")) {
      return digits(number.integer);
    }
    // 2012-13, 2004–08: the end of a range of years, a whole year (dva tisíce dvanáct až dva tisíce třináct); v letech
    // 1921 - 1922: the end of a range of years in hundreds, in hundreds too
    std::u32string start = context.before(2);
    size_t digits_count = number.integer.size();
    bool after_year = (digits_count == 2 || digits_count == 4) && context.before() == U"až" && start.size() == 4 &&
                      std::ranges::all_of(start, unicode::isdigit);
    auto first = after_year ? parse_value(start) : std::nullopt;
    if (first && is_year_value(*first, 1100, 2099) && digits_count == 2 && value(number) > *first % 100) {
      return year(*first / 100 * 100 + value(number));
    }
    if (first && digits_count == 4 && *first >= 1100 && value(number) > *first && value(number) < 2000 &&
        (*first >= 1700 || kYearWords.contains(context.before(3)))) {
      return year(value(number));
    }
    if (!parse_value(number.integer) || is_spoken_digits(number, 7)) {
      return digits(number.integer);
    }
    uint64_t n = value(number);
    if (const Noun* noun = counted(match)) {
      Case c = amount_case(context);
      return cardinal(n, c, gender_for(*noun, n, c));
    }
    // 4-2-3-1: a number in a chain of numbers counts nothing
    std::u32string_view head = context.head(), tail = context.tail();
    // na 1:1, 0:1 zápas: a score, read already as "1 1", counts nothing either (jedna jedna, nula jedna)
    auto next_to = [&](char32_t c) {
      return (head.size() > 1 && head.back() == c && unicode::isdigit(head[head.size() - 2])) ||
             (tail.size() > 1 && tail[0] == c && unicode::isdigit(tail[1]));
    };
    if (next_to(U'-') || next_to(U' ') || kLabelNouns.contains(context.before())) {
      return cardinal(n);
    }
    std::u32string noun = next_word(context);
    // Kolem 7 hodiny: an hour, a feminine ordinal in the case of its noun
    // (but 7 1/2 hodiny counts hours: sedm a půl, as in Slovak)
    if (auto hour = kHourNouns.find(noun);
        hour != kHourNouns.end() && n >= 5 && n <= 24 && !few(n) && match.kind != Kind::FRACTION) {
      return ordinal(n, hour->second, Gender::FEMININE);
    }
    Case c = number_case(context, number, noun);
    // v roce 1939: a year from 1100 to 1999 in hundreds, devatenáct set třicet devět (but 1200 britských lodí, 1623
    // žádostí, 1500 jich: counts, unless "roce" or a month names it a year: v roce 1966 jich, v červenci 1949 větší).
    // A year before 1700 that nothing names reads as a number: Přemysl Otakar II. (tisíc dvě stě třicet tři)
    std::u32string previous = context.before();
    bool named = kYearWords.contains(previous) || std::ranges::any_of(kMonths, [&](const auto& month) {
                   return std::ranges::find(month, previous) != month.end();
                 });
    if (n >= 1100 && n < 2000 && is_year(number, context, noun) &&
        (named || (n >= 1700 && !skipped(noun) && !noun.ends_with(U'í') && noun != U"jich"))) {
      return year(n);
    }
    // 1 bitevní loď: the noun a number counts may follow an adjective
    std::u32string counted_noun = noun;
    if (std::u32string second = lower(context.after(2));
        !known(noun) && known(second) &&
        std::ranges::any_of(kNounAdjectiveEndings, [&](auto ending) { return noun.ends_with(ending); })) {
      counted_noun = second;
    }
    // viděl 1 hráče, měl 1 asistenci: 1 takes the case its noun is in when the case found doesn't fit it, and a
    // living being's accusative (jednoho)
    const Noun* entry = known(counted_noun);
    if (entry && n == 1 && noun == lower(context.after()) && entry->singular[index(c)] != counted_noun) {
      for (Case k : {Case::ACCUSATIVE, Case::GENITIVE, Case::DATIVE, Case::LOCATIVE, Case::INSTRUMENTAL}) {
        if (entry->singular[index(k)] == counted_noun) {
          c = k;
          break;
        }
      }
    }
    if (entry && entry->animate && n == 1 && c == Case::ACCUSATIVE) {
      c = Case::GENITIVE;
    }
    // 1 až -4 °C: the gender of a unit after the range
    std::u32string written = next_word(context, true);
    std::optional<Gender> gender = kUnits.contains(written)       ? kUnits.at(written).gender :
                                   kCurrencies.contains(written)  ? kCurrencies.at(written).gender :
                                   is_year(number, context, noun) ? std::nullopt :
                                                                    gender_of(counted_noun, c, n == 1);
    // 1 až -4 °C, read already as "1 až minus čtyři stupně Celsia": the gender of the unit the range ends in
    if (auto unit = range_unit(context)) {
      gender = unit;
    }
    return cardinal(n, c, gender);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // šance 1:2700, kurz 2,5:1: a ratio, jedna ku dvěma tisícům sedmi stům; else a score, dva jedna
    if (match.kind == Kind::SCORE) {
      std::u32string_view tail = match.context.tail();
      uint64_t second = parse_value(tail.substr(0, digits_end(tail, 0))).value_or(0);
      bool odds = std::ranges::any_of(std::array{2, 3}, [&](size_t k) {
        return std::ranges::any_of(kRatioWords, [&](auto word) { return match.context.before(k).starts_with(word); });
      });
      bool ratio = odds || strings::contains(match.context.before(), U',') || second >= 100;
      return ratio ? U" ku " : joiners().score;
    }
    if (match.separator == U'†') {
      // matku (†67): zemřela, by the ending of the word before (dceru, herečky); else zemřel
      std::u32string before = match.context.before();
      bool feminine = before.ends_with(U'u') || before.ends_with(U'y');
      uint64_t age = value(match.numbers[0]);
      return std::u32string(feminine ? U"(zemřela" : U"(zemřel") + U" ve věku " +
             (age == 1 ? U"jednoho roku" : cardinal(age, Case::GENITIVE) + U" let") + U")";
    }
    if (match.separator == U'^') {
      std::u32string words = U"deset na minus " + ordinal(value(match.numbers[1]), Case::ACCUSATIVE, Gender::FEMININE);
      return match.unit.empty() ? words :
                                  words + U" " + kUnits.at(std::u32string(match.unit)).singular[index(Case::GENITIVE)];
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  // 5letý, 20násobek, 3x: a number glued to the lowercase word it makes
  std::u32string read_code(const Match& match) const override {
    std::u32string_view text = match.text;
    size_t end = digits_end(text, 0);
    std::u32string_view rest = text.substr(end);
    auto n = end > 0 && text[0] != U'0' ? parse_value(text.substr(0, end)) : std::nullopt;
    if (n && (rest.size() >= 3 || rest == U"x") && std::ranges::all_of(rest, unicode::islower)) {
      return glued(*n, rest);
    }
    // 15W: a number glued to its unit; an s only as below (1900s is no seconds)
    if (n && rest != U"s" && kUnits.contains(std::u32string(rest))) {
      return amount(Number{.integer = std::u32string(text.substr(0, end))}, kUnits.at(std::u32string(rest)),
                    Case::NOMINATIVE);
    }
    // 5s, (20s), 30s před: seconds, before a comma, semicolon, closing parenthesis, or lowercase word (but not in a
    // name: T430s,)
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    if (n && rest == U"s" && (head.empty() || !unicode::isalnum(head.back())) && !tail.empty() &&
        (strings::contains(std::u32string_view(U",;)"), tail[0]) ||
         (tail.size() > 1 && tail[0] == U' ' && unicode::islower(tail[1])))) {
      return amount(Number{.integer = std::u32string(text.substr(0, end))}, kSecond, Case::NOMINATIVE);
    }
    // 12,3palcovou: a decimal glued to the word it makes, dvanáct celých tři palcovou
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
    // 28. 10. 2024: dvacátého osmého října dva tisíce dvacet čtyři; k 1. 1.: k prvnímu lednu
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    // narodil se 14.8.1985: "se" before a date is the reflexive pronoun
    std::u32string preposition = governor(match.context);
    auto it = kPrepositionCases.find(preposition);
    Case c = it == kPrepositionCases.end() || preposition == U"na" || preposition == U"se" ||
                     it->second == Case::ACCUSATIVE ?
                 Case::GENITIVE :
                 it->second;
    std::vector<std::u32string> words = {ordinal(day, c), std::u32string(kMonths[month - 1][index(c)])};
    if (numbers.size() == 3) {
      words.push_back(cardinal(value(numbers[2])));
    }
    return join(words);
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 777 123 456 is a count, unless a leading zero or a word says it is a phone number (0800 123 456, volejte), or
    // it is a mobile one, from 6 to 7: 777 123 456
    if (match.kind == Kind::PHONE && !match.text.starts_with(U'0') && !kPhoneWords.contains(match.context.before()) &&
        (!is_national_phone(match, U"67") || next_to_amount(match))) {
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
    if (years) {
      return year(a) + U" až " + year(a + 1);
    }
    // 1/2: jedna polovina, 2/3: dvě třetiny, 5/8: pět osmin; 10/12 and the like: deset lomeno dvanáct. In the case of
    // its preposition (z 1/3: z jedné třetiny), and after a verb its object (představovalo 1/3: jednu třetinu; but
    // je 1/3, byla 1/3). The numbers of a code are no fraction: PA 1/4, TATRA 17/31, III/43328
    std::u32string_view head = match.context.head();
    std::u32string_view word = head.substr(0, head.find_last_not_of(U' ') + 1);
    word = word.substr(word.find_last_of(U' ') + 1);
    bool glued = !head.empty() && (unicode::isalnum(head.back()) || head.back() == U'-' || head.back() == U'.');
    // D 1/2: a single capital letter inside a sentence marks a code too
    bool letter = word.size() == 1 && unicode::isupper(word[0]) && last_words(head, 2).size() > 1;
    bool code = count == 2 && (glued || letter || std::ranges::count_if(word, unicode::isupper) >= 2);
    // se 6/7 in a text of sport: a score out of the games played, šest ze sedmi
    std::u32string by = governor(match.context);
    if (count == 2 && a < b && (by == U"se" || by == U"s") && mentions(match.context, kSportWords)) {
      std::u32string total = cardinal(b, Case::GENITIVE);
      bool sibilant = strings::contains(std::u32string_view(U"sšzž"), total[0]) || total.starts_with(U"dv");
      return cardinal(a) + (sibilant ? U" ze " : U" z ") + total;
    }
    if (!code && a > 0 && a < b && b < kDenominators.size()) {
      Case c = amount_case(match.context);
      std::u32string verb = governor(match.context);
      static const std::unordered_set<std::u32string> be = {U"je",   U"jsou", U"byl",  U"byla",  U"bylo",
                                                            U"byli", U"byly", U"bude", U"budou", U"být"};
      bool object = verb.size() > 2 && !be.contains(verb) &&
                    std::ranges::any_of(std::array{U"l", U"la", U"lo", U"li", U"ly", U"á", U"í"},
                                        [&](auto end) { return verb.ends_with(end); });
      if (c == Case::NOMINATIVE && object) {
        c = Case::ACCUSATIVE;
      }
      return cardinal(a, c, Gender::FEMININE) + U" " + form(feminine(kDenominators[b]), a, c);
    }
    // 21/1971 Sb.: lomeno and a year, devatenáct set sedmdesát jedna; a code or a house number, lomeno: MAS 49/56,
    // Karmelitská 28/7; a part with a leading zero digit by digit, with lomítko: 9/01 (devět lomítko nula jedna)
    auto zero = [](const std::u32string& text) { return text.size() > 1 && text[0] == U'0'; };
    auto part = [&](const std::u32string& text) {
      return zero(text) ? digits(text) : cardinal(parse_value(text).value_or(0));
    };
    if (second.size() == 4 && is_year_value(b, 1100, 2099)) {
      return part(first) + U" lomeno " + year(b);
    }
    return part(first) + (zero(first) || zero(second) ? U" lomítko " : U" lomeno ") + part(second);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    const auto& numbers = match.numbers;
    // Lukáš Sedlák (7:33, 1+0, +1, 2 střely): a player's time on the ice, in minutes and seconds
    std::u32string_view tail = match.context.tail();
    if (match.separator == U':' && numbers.size() == 2 && match.context.head().ends_with(U'(') &&
        tail.starts_with(U',') && tail.substr(0, tail.find(U')')).find(U"střel") != std::u32string_view::npos) {
      static const Noun second = feminine(U"sekund");
      uint64_t s = value(numbers[1]);
      return amount(numbers[0], kUnits.at(U"min"), Case::NOMINATIVE) + U" " +
             cardinal(s, Case::NOMINATIVE, gender_for(second, s, Case::NOMINATIVE)) + U" " +
             form(second, s, Case::NOMINATIVE);
    }
    std::u32string w1 = match.context.before();
    // 14.30 only before hod. or hodin, after a word of time (ve 14.30), or at a quarter (19.00, 22.30): otherwise a
    // number
    const std::u32string& minutes = numbers.size() > 1 ? numbers[1].integer : U"";
    bool quarter = minutes == U"00" || minutes == U"15" || minutes == U"30" || minutes == U"45";
    std::u32string next = lower(match.context.after());
    auto hour = [](std::u32string_view word) { return word == U"hodin" || word == U"hod"; };
    // od 9:00 do 19:00 hodin: the hour word after the end of a range serves both
    bool hour_word =
        hour(next) || ((next == U"do" || kCoordinators.contains(next)) && hour(lower(match.context.after(3))));
    if (match.separator == U'.' && match.suffix.empty() && !kTimeWords.contains(w1) && !quarter && !hour_word) {
      return std::nullopt;
    }
    // prohráli 20:16: a score, but ve 20:15
    bool score = match.separator == U':' && match.suffix.empty() && minutes != U"00" && !kTimeWords.contains(w1) &&
                 mentions(match.context, kSportWords);
    if (!fits_clock(match) || score) {
      return std::nullopt;
    }
    // ve čtrnáct třicet, od devíti hodin, ve dvě hodiny
    Case c = time_case(match.context);
    uint64_t hours = value(numbers[0]);
    bool whole = numbers.size() == 1 || (numbers.size() == 2 && value(numbers[1]) == 0);
    // před 7:00, mezi 9:00 a 14:00: an hour in the instrumental is an ordinal (před sedmou hodinou, mezi devátou a
    // čtrnáctou hodinou)
    if (whole && !hour_word && c == Case::INSTRUMENTAL) {
      return ordinal(hours, c, Gender::FEMININE) + (listed_after(match.context) ? U"" : U" hodinou");
    }
    // od dvaceti jedné: the 1 of an hour declines
    std::u32string words = hours > 20 && hours % 10 == 1 && !direct(c) ?
                               cardinal(hours - 1, c) + U" " + std::u32string(kOne[1][index(c)]) :
                               cardinal(hours, c, Gender::FEMININE);
    if (whole) {
      return hour_word ? words : words + U" " + form(kHour, hours, c); // (16.00 hodin)
    }
    for (size_t i = 1; i < numbers.size(); ++i) {
      const auto& part = numbers[i].integer;
      words += U" " + (part[0] == U'0' ? digits(part) : cardinal(value(numbers[i]), c, Gender::FEMININE));
    }
    return words;
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    // 1980s, '80s: osmdesátá léta, v osmdesátých letech; only a round number of tens (and 30s is seconds)
    uint64_t n = value(match.numbers[0]);
    if (n % 10 != 0 || n % 100 == 0 || (match.numbers[0].integer.size() < 4 && unicode::isdigit(match.text[0]))) {
      return std::nullopt;
    }
    Case c = cases_after(governor(match.context)).front();
    return ordinal(n % 100, c, Gender::NEUTER, true) + U" " + kYears.plural[index(c)];
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 49°12'30": čtyřicet devět stupňů dvanáct minut třicet vteřin
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      words.push_back(amount(match.numbers[i], i == 0 ? kDegree : i == 1 ? kMinute : kArcSecond, Case::NOMINATIVE));
    }
    return join(words);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    auto words = ordinal_reading(match);
    if (words && !match.context.tail().empty() && unicode::isalpha(match.context.tail()[0])) {
      *words += U" "; // 15.století
    }
    return words;
  }

  // The words of an ordinal, before the space a glued one takes
  std::optional<std::u32string> ordinal_reading(const Match& match) const {
    // 3. místo, 23. února; but "skončil 3. Pak" ends a sentence
    // 12. a 13. dubna, 17., 18. a 19. patře: the noun of the last of the list
    Context context = match.context;
    while (auto next = coordinated(context)) {
      context = *next;
    }
    auto words = first_words(context.tail(), 1);
    std::u32string_view next = words.empty() ? U"" : stripped(words[0]);
    uint64_t n = value(match.numbers[0]);
    // 1. FC Slovácko, fotoklub 1. ČKFA: an ordinal naming a club, before its abbreviation; but a year or an amount
    // ending a sentence stays a number: v roce 2024. USA, cena 500. DPH
    if (n < 100 && next.size() >= 2 && std::ranges::all_of(next, unicode::isupper)) {
      return ordinal(n);
    }
    if (next.empty() || !unicode::islower(next[0])) {
      return std::nullopt;
    }
    if (auto date = month_date(n, context)) {
      return date;
    }
    // skončila 25. celkově: a place after a verb of finishing agrees with its subject, in the gender of the verb
    std::u32string verb = context.before();
    if (verb.starts_with(U"skonči") && next.ends_with(U'ě')) {
      Gender g = verb.ends_with(U"la") ? Gender::FEMININE : verb.ends_with(U"lo") ? Gender::NEUTER : Gender::MASCULINE;
      return ordinal(n, Case::NOMINATIVE, g);
    }
    Agreement agreement = agreement_of(context);
    // 90. let: a decade, of tens only
    auto years = std::ranges::find(kYears.plural, lower(next));
    if (years != kYears.plural.end() && (n % 10 || n >= 100)) {
      return std::nullopt;
    }
    return ordinal(n, agreement.grammatical_case, agreement.gender, agreement.plural);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    // Karel IV., Karla IV.: Karel Čtvrtý, Karla Čtvrtého, in the case and gender of the name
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
    bool letter = match.numbers[0].span.end - match.numbers[0].span.begin == 1;
    std::u32string previous = match.context.before();
    bool dotted = match.text.ends_with(U'.') || match.context.tail().starts_with(U'.');
    std::u32string_view head = match.context.head();
    std::u32string_view name = head.substr(0, head.find_last_not_of(U' ') + 1);
    name = name.substr(name.find_last_of(U' ') + 1);
    // Janem V. dopustit: one letter after a common first name is an initial; but I and X start no Czech surname, so
    // after a regnal name they are its number, before a capital too (Jiří I., Lva X. Raffaelovy); V is its number
    // only before no capital (Filip V. zde, but Jiří V. Novák)
    std::u32string following = match.context.after();
    bool numbered = letter && (match.text[0] != U'V' || following.empty() || !unicode::isupper(following[0])) &&
                    dotted && !name.empty() && unicode::isupper(name[0]) && names.contains(previous);
    if ((role == RomanRole::NAME && !(letter && kCommonNames.contains(previous))) || numbered) {
      auto [c, gender] = names.at(previous);
      std::u32string words = ordinal(n, c, gender);
      words[0] = unicode::toupper(words[0]);
      return words;
    }
    if (role == RomanRole::BEFORE) {
      return cardinal(n); // kapitola čtyři
    }
    if (letter && kCommonNames.contains(previous)) {
      return std::nullopt;
    }
    // Felipeho VI., Hanse Adama II.: another regnal name, in the case of its ending
    // Řepy II, Docentovi II, Šachta XVI: without its dot after a name, a cardinal (of I, V and X, but V or X alone,
    // after a name of at least three letters, not an abbreviation: Snapdragon X Elite, V hlavě, ERM II)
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
      // (a name in -a only before no lowercase word: Masaryka III. třídy is an order's class)
      std::optional<Case> c = previous.ends_with(U"ho") || (previous.ends_with(U'a') && !lowercase) ?
                                  std::optional(Case::GENITIVE) :
                              previous.ends_with(U"ovi") ? std::optional(Case::DATIVE) :
                              previous.ends_with(U"em")  ? std::optional(Case::INSTRUMENTAL) :
                                                           std::nullopt;
      if (c) {
        std::u32string words = ordinal(n, *c);
        words[0] = unicode::toupper(words[0]);
        return words;
      }
    }
    // XX. století, II. světová válka, V. sjezd: an ordinal agreeing with the lowercase word after it, with its dot, or
    // a known noun or a word of world (V. ročník, but V roce)
    if ((dotted && lowercase) || ((ordinal_nouns().contains(next) || next.starts_with(U"světov")) && !letter)) {
      Agreement agreement = agreement_of(match.context);
      return ordinal(n, agreement.grammatical_case, agreement.gender, agreement.plural);
    }
    // I. Úvod: a heading's number at the start of a line, before a capital (but V. and X. may be initials)
    size_t last = head.find_last_not_of(U' ');
    if (dotted && (last == std::u32string_view::npos || head[last] == U'\n') && !written.empty() &&
        unicode::isupper(written[0]) && numeral != U"V" && numeral != U"X") {
      std::u32string words = ordinal(n);
      words[0] = unicode::toupper(words[0]);
      return words;
    }
    return std::nullopt;
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 25-letý: dvacetipětiletý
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
        return date; // Dne 30 října: třicátého října
      }
    }
    std::u32string words = read_number(number, match);
    return match.suffix == U"r." ? words + U" roku" : words; // 2020 r.
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // 249,50 Kč: dvě stě čtyřicet devět korun padesát haléřů; 0,99 €: devadesát devět centů; 3 mld. Kč: tři miliardy
    // korun
    const Noun& currency = kCurrencies.at(std::u32string(match.unit));
    Case c = amount_case(match.context);
    if (!match.scale.empty()) {
      auto scale = kScales.find(std::u32string(match.scale));
      const Noun& noun = scale != kScales.end() ? scale->second : kScaleWords.at(std::u32string(match.scale));
      return amount(number, noun, c) + U" " + currency.plural[index(Case::GENITIVE)];
    }
    auto hundredth = kHundredths.find(std::u32string(match.unit));
    if (number.fraction.size() != 2 || hundredth == kHundredths.end()) {
      return amount(number, currency, c);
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
    return amount(number, kScales.at(std::u32string(match.scale)), amount_case(match.context));
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return amount(number, kPercent, amount_case(match.context)) + spaced_suffix(match);
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    if (match.unit == U"x" && number.fraction.empty()) {
      return glued(value(number), match.unit); // 5x: five times, one word
    }
    // pod -10 °C: below a temperature, an instrumental (but pod 150 dolarů)
    Case c = match.unit.starts_with(U'°') && governor(match.context) == U"pod" ? Case::INSTRUMENTAL :
                                                                                 amount_case(match.context);
    // trval 1:42: jednu minutu, the accusative of a time a verb of duration governs
    if (c == Case::NOMINATIVE && follows_stem(match.context, kNotation.duration_cues)) {
      c = Case::ACCUSATIVE;
    }
    return amount(number, kUnits.at(std::u32string(match.unit)), c);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // 3-1 in a text of sport is a score (tři jedna), any other a range (deset až patnáct), as is one of an amount
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2;
    auto after = first_words(match.context.tail(), 2);
    std::u32string unit = after.size() > 1 ? std::u32string(stripped(after[1])) : U"";
    bool amount = match.kind != Kind::RANGE || kUnits.contains(unit) || kCurrencies.contains(unit) || unit == U"%";
    bool score = !amount && (is_score(match, kSportWords) || (small && mentions(match.context, kSportWords)));
    if (!score && match.kind == Kind::RANGE && after_code(match.context.head())) {
      return U" pomlčka "; // 45085/4-1109
    }
    // od $2 –$200: od dvou do dvou set dolarů
    return score ? joiners().score : governor(match.context) == U"od" ? U" do " : joiners().range;
  }

private:
  // 45085/4: a number after a slash and a number of three or more digits, ending a head, marks a code (1/6 is a
  // fraction)
  static bool after_code(std::u32string_view head) {
    size_t start = head.size();
    while (start > 0 && unicode::isdigit(head[start - 1])) {
      start--;
    }
    size_t before = start > 0 ? start - 1 : 0;
    while (before > 0 && unicode::isdigit(head[before - 1])) {
      before--;
    }
    return start < head.size() && start > 1 && head[start - 1] == U'/' && start - 1 - before >= 3;
  }

  // The noun an amount counts: its scale (3 mld. Kč), else its currency, unit or percent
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

  // A number joined to the word it makes: pětiletý, dvacetinásobek; 3x, 2krát: třikrát, dvakrát; 5-ti: pěti
  static std::u32string glued(uint64_t n, std::u32string_view suffix) {
    if (suffix == U"x" || suffix == U"krát") {
      return n == 1 ? U"jednou" : cardinal(n) + U"krát";
    }
    if (suffix == U"ti") {
      return cardinal(n, Case::GENITIVE);
    }
    return combining(n) + std::u32string(suffix);
  }
};
} // namespace

const Language& language() {
  static const Czech language;
  return language;
}

} // namespace verbalis::languages::cs
