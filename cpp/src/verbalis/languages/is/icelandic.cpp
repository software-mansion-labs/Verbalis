#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace verbalis::languages::is {

namespace {
using namespace text;
using namespace numbers;

// What the words around a match say about reading its numbers
struct Cues {
  Case grammatical_case = Case::NOMINATIVE; // Given by the preposition before, or the form of the noun after
  Gender gender = Gender::NEUTER;           // Of the noun after; neuter when counting bare (eitt, tvö)
  bool counted = false;                     // A known noun follows: 1945 íbúar counts, árið 1945 is a year
};

// ------------------------
// ----- Number words -----
// ------------------------

size_t index(Case c) {
  return static_cast<size_t>(c);
}

size_t index(Gender g) {
  return static_cast<size_t>(g);
}

// 21, 101 and 1001 take the singular (tuttugu og einn dagur); 11 doesn't
bool singular(uint64_t n) {
  return n % 10 == 1 && n % 100 != 11;
}

// A form of a noun after a number: tvær krónur, einni krónu
std::u32string form(const Noun& noun, Case c, bool one) {
  return std::u32string(noun.forms[(one ? 0 : 4) + index(c)]);
}

// 1 to 19 or a ten; 1 to 4 agree with their noun
std::u32string word(uint64_t n, Case c, Gender g) {
  if (n >= 1 && n <= 4) {
    return std::u32string(kInflected[n - 1][index(c)][index(g)]);
  }
  return std::u32string(n < 20 ? kOnes[n] : kTens[n / 10]);
}

// "og" before the last part: tuttugu og einn, eitt hundrað og fimm, tvö þúsund tuttugu og fjögur
std::u32string joined(const std::vector<std::u32string>& parts) {
  std::u32string words;
  for (size_t i = 0; i < parts.size(); i++) {
    words += (i == 0 ? U"" : i + 1 == parts.size() ? U" og " : U" ") + parts[i];
  }
  return words;
}

std::u32string counted(uint64_t n, Case c, Gender g);

// The parts of a number; only the last agrees with the noun, the others count hundreds, thousands, and millions
void push_parts(std::vector<std::u32string>& parts, uint64_t n, Case c, Gender g) {
  static const std::array<std::pair<uint64_t, const Noun*>, 2> scales = {
      {{1000000000, &kMilliard}, {1000000, &kMillion}}};
  for (auto [scale, noun] : scales) {
    if (n >= scale) {
      parts.push_back(counted(n / scale, Case::NOMINATIVE, noun->gender) + U" " +
                      form(*noun, Case::NOMINATIVE, singular(n / scale)));
      n %= scale;
    }
  }
  if (n >= 1000) {
    parts.push_back(counted(n / 1000, Case::NOMINATIVE, Gender::NEUTER) + U" þúsund");
    n %= 1000;
  }
  if (n >= 100) {
    parts.push_back(std::u32string(kOnes[n / 100]) + (n < 200 ? U" hundrað" : U" hundruð"));
    n %= 100;
  }
  if (n == 0) {
    return;
  }
  if (n < 20 || n % 10 == 0) {
    parts.push_back(word(n, c, g));
  } else {
    parts.push_back(std::u32string(kTens[n / 10]));
    parts.push_back(word(n % 10, c, g));
  }
}

// eitt þúsund og fimm hundruð, tuttugu og tveimur; inside a larger number, 100-199 keep eitt (sextíu og sex milljónir
// eitt hundrað sjötíu og níu þúsund)
std::u32string counted(uint64_t n, Case c, Gender g) {
  if (n == 0) {
    return std::u32string(kOnes[0]);
  }
  std::vector<std::u32string> parts;
  push_parts(parts, n, c, g);
  return joined(parts);
}

// A number said alone starts bare at 100-199: hundrað og fimm, hundrað þúsund
std::u32string bare(std::u32string words) {
  if (words.starts_with(U"eitt hundrað")) {
    words.erase(0, 5);
  }
  return words;
}

std::u32string cardinal(uint64_t n, Case c = Case::NOMINATIVE, Gender g = Gender::NEUTER) {
  return bare(counted(n, c, g));
}

// 1100-1999 in hundreds (nítján hundruð áttatíu og fimm); others as neuter cardinals (tvö þúsund tuttugu og fjögur)
std::u32string year(uint64_t n) {
  if (n >= 1100 && n <= 1999) {
    std::vector<std::u32string> parts = {cardinal(n / 100) + U" hundruð"};
    push_parts(parts, n % 100, Case::NOMINATIVE, Gender::NEUTER);
    return joined(parts);
  }
  return cardinal(n);
}

// The weak ending of an ordinal: fyrsti, fyrsta (oblique masculine, feminine, neuter), fyrstu (oblique feminine)
std::u32string_view ending(Case c, Gender g) {
  bool nominative = c == Case::NOMINATIVE;
  return g == Gender::MASCULINE && nominative ? U"i" : g == Gender::FEMININE && !nominative ? U"u" : U"a";
}

// A weak stem with its ending; -ast- turns to -ust- before u: tuttugasta, tuttugustu, hundruðustu
std::u32string weak(std::u32string_view stem, Case c, Gender g) {
  std::u32string_view end = ending(c, g);
  std::u32string words(stem);
  if (end == U"u" && words.ends_with(U"ast")) {
    words.replace(words.size() - 3, 3, U"ust");
    if (words.ends_with(U"hundraðust")) {
      words.replace(words.size() - 10, 10, U"hundruðust");
    }
  }
  return words + std::u32string(end);
}

// An ordinal below 20, or of a ten: þriðji, annarri, tuttugasta
std::u32string ordinal_word(uint64_t n, Case c, Gender g) {
  if (n == 2) {
    return std::u32string(kAnnar[index(c)][index(g)]);
  }
  return weak(n < 20 ? kOrdinalStems[n] : kOrdinalTens[n / 10], c, g);
}

// tuttugasti og fyrsti, hundraðasta, eitt hundrað og fimmti
std::u32string ordinal(uint64_t n, Case c, Gender g) {
  uint64_t r = n % 100;
  std::vector<std::u32string> parts;
  if (r == 0 && n > 0) {
    if (n % 1000 == 0 && n < 1000000) { // 2000.: tvö þúsundasta
      std::u32string thousandth = weak(U"þúsundast", c, g);
      return n == 1000 ? thousandth : cardinal(n / 1000, Case::NOMINATIVE, Gender::NEUTER) + U" " + thousandth;
    }
    uint64_t hundreds = n / 100 % 10;
    push_parts(parts, n - hundreds * 100, Case::NOMINATIVE, Gender::NEUTER);
    parts.push_back((hundreds == 1 ? U"" : std::u32string(kOnes[hundreds]) + U" ") + weak(U"hundraðast", c, g));
    return bare(joined(parts));
  }
  push_parts(parts, n - r, Case::NOMINATIVE, Gender::NEUTER);
  if (r < 20 || r % 10 == 0) {
    parts.push_back(ordinal_word(r, c, g));
  } else {
    parts.push_back(ordinal_word(r - r % 10, c, g));
    parts.push_back(ordinal_word(r % 10, c, g));
  }
  return bare(joined(parts));
}

// Digit by digit, counting in the masculine: HD einn núll einn átta núll, komma núll einn
std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.push_back(word(c - U'0', Case::NOMINATIVE, Gender::MASCULINE));
  }
  return join(words);
}

// -------------------
// ----- Context -----
// -------------------

// A written form of a known noun: its gender, and the cases it can be in the singular and in the plural (bits by Case)
struct Form {
  Gender gender;
  std::array<unsigned, 2> cases = {0, 0};
};

// The forms of the known nouns
const std::unordered_map<std::u32string, Form>& noun_forms() {
  static const std::unordered_map<std::u32string, Form> forms = [] {
    std::unordered_map<std::u32string, Form> table;
    for (const Noun& noun : kNouns) {
      for (size_t i = 0; i < noun.forms.size(); i++) {
        auto it = table.try_emplace(std::u32string(noun.forms[i]), Form{noun.gender}).first;
        if (it->second.gender == noun.gender) {
          it->second.cases[i / 4] |= 1U << (i % 4);
        }
      }
    }
    return table;
  }();
  return forms;
}

// The form of a known noun a word is or, with ends, ends in (hljóðversplötur, þéttbýlisstaðir), from four letters on;
// with ends, also without a definite article: á 20. öldinni, tuttugustu
const Form* find_noun(std::u32string_view word, bool ends) {
  std::u32string lower = strings::to_lower(word);
  for (size_t start = 0; start == 0 || (ends && start + 4 <= lower.size()); start++) {
    if (auto it = noun_forms().find(lower.substr(start)); it != noun_forms().end()) {
      return &it->second;
    }
  }
  for (const auto& article : kArticles) {
    if (ends && lower.size() > article.size() + 2 && lower.ends_with(article)) {
      if (auto it = noun_forms().find(lower.substr(0, lower.size() - article.size())); it != noun_forms().end()) {
        return &it->second;
      }
    }
  }
  return nullptr;
}

// A number as a word, or an amount after a currency sign: 13, 1.4, 2,5, €10.4m
bool is_number(std::u32string_view word) {
  size_t sign = !word.empty() && strings::contains(U"€$£", word[0]) ? 1 : 0;
  return word.size() > sign && unicode::isdigit(word[sign]);
}

// A word of a number said: fjórar, tuttugu og fimm, hundruð
bool number_word(std::u32string_view word) {
  static const std::unordered_set<std::u32string_view> words = [] {
    std::unordered_set<std::u32string_view> table(kOnes.begin(), kOnes.end());
    table.insert(kTens.begin() + 2, kTens.end());
    for (const auto& by_case : kInflected) {
      for (const auto& by_gender : by_case) {
        table.insert(by_gender.begin(), by_gender.end());
      }
    }
    table.insert({U"og", U"komma", U"hundrað", U"hundruð", U"þúsund"});
    return table;
  }();
  return words.contains(word);
}

// A word which may be an adjective before a noun: óbyggðar (eyjar), aðrir, kjörnum, stigahæsti
bool adjective(std::u32string_view word) {
  static const std::array<std::u32string_view, 6> endings = {U"ðar", U"ðir", U"rir", U"num", U"sti", U"ari"};
  // sinnum is not one: 4 sinnum 100 m
  return word.size() > 4 && word != U"sinnum" &&
         std::ranges::any_of(endings, [&](auto end) { return word.ends_with(end); });
}

// A comparative before "en": stærri, meira, dýpra, minna
bool comparative(std::u32string_view word) {
  return word.ends_with(U"ri") || word.ends_with(U"ra") || word == U"minna";
}

// The noun an amount counts: its unit, currency, scale, or prósent
const Noun* amount_noun(const Match& match) {
  switch (match.kind) {
    case Kind::UNIT:
      return &kUnits.at(std::u32string(match.unit));
    case Kind::MONEY:
      return match.scale.empty() ? &kCurrencies.at(std::u32string(match.unit)) :
                                   &kScales.at(std::u32string(match.scale));
    case Kind::SCALE:
      return &kScales.at(std::u32string(match.scale));
    case Kind::PERCENT:
      return &kPercent;
    default:
      return nullptr;
  }
}

Cues cues_of(const Match& match) {
  const Context& context = match.context;
  Cues cues;

  // The word before the first of two linked numbers, and the noun after the second: frá 12. eða 13. öld, 5 til 10 daga
  // The minus of a negative number is said already, and skipped after a copula or in a range: var -1 °C, mínus ein
  // gráða; að -16 til -24°C, mínus tuttugu og fjórum gráðum
  size_t back = context.before() == U"mínus" ? 2 : 1;
  std::u32string before = context.before(back);
  if (kLinks.contains(before) && is_number(context.before(back + 1))) {
    back += context.before(back + 2) == U"mínus" ? 3 : 2;
    before = context.before(back);
  } else if (back == 2 && !kCopulas.contains(before) && !before.empty()) {
    before = U"mínus";
  }
  // An amount read before this number has its words already: 4 til sex kílómetrar (from 4-6 km)
  size_t at = 1;
  bool said = false; // The second number is said already
  if (kLinks.contains(context.after()) && is_number(context.after(2))) {
    at = 3;
  } else if (kLinks.contains(context.after())) {
    for (size_t k = 2; k < 8 && number_word(strings::to_lower(context.after(k))); k++) {
      at = k + 1;
      said = true;
    }
  }
  std::u32string next = context.after(at);

  // A measure or a price, or the start of a range of one: 1 til 1,6 mm
  bool measure = match.kind == Kind::UNIT || match.kind == Kind::MONEY;
  // A code (20.000rd) has no numbers of its own
  bool one = match.kind == Kind::ORDINAL ||
             (!match.numbers.empty() && match.numbers.back().fraction.empty() && singular(value(match.numbers.back())));
  // The cases the noun after can be in, as counted by the number
  unsigned cases = 0;
  // A singular genitive doesn't follow a plural number: 2.333 manns counts people, in the neuter
  auto count = [&](const Form& form) {
    unsigned other = one ? form.cases[1] : form.cases[0] & ~(1U << index(Case::GENITIVE));
    cases = form.cases[one ? 0 : 1] ? form.cases[one ? 0 : 1] : other;
    cues.gender = cases ? form.gender : Gender::NEUTER;
    return cases != 0;
  };
  std::u32string lower = strings::to_lower(next);
  // The noun a compound ends in counts only below 100: 4 hljóðversplötur
  bool ends = match.kind == Kind::ORDINAL || (!match.numbers.empty() && value(match.numbers.back()) < 100);
  if (const Noun* amount = amount_noun(match)) {
    cues.gender = amount->gender;
    // $30 milljónir: a scale written in full gives the case, as a noun after the number would
    if (auto scale = noun_forms().find(std::u32string(match.scale));
        !match.scale.empty() && scale != noun_forms().end()) {
      count(scale->second);
      measure = false;
    }
  } else if (auto unit = kUnits.find(next); unit != kUnits.end()) {
    cues.gender = unit->second.gender;
    measure = true;
  } else if (const Form* noun = find_noun(next, ends)) {
    // A known noun itself makes a count, not a year (1945 íbúar); one it ends (1600 félagsmenn) doesn't
    // but not one after a number said, which may count something else: árið 1760 og fjörutíu og tvö prósent
    cues.counted = count(*noun) && noun_forms().contains(lower) && !said;
  } else if (const Form* later = adjective(lower) ? find_noun(context.after(at + 1), ends) : nullptr) {
    count(*later); // 44 óbyggðar eyjar, 18. stigahæsti leikmaður
  } else if (!one && match.kind == Kind::NUMBER && lower.size() > 4 && lower.ends_with(U"um") && lower != U"sinnum") {
    cases = 1U << index(Case::DATIVE); // An unknown word in -um is a dative plural: 34 fallbyssum, fjórum; not 3 sinnum
  }

  // What follows a unit: a measure alone after er is nominative (er 3 m (10 fet)), one before a word accusative (er 7 km
  // suður, 28 km langur)
  auto rest = words_of(context.tail());
  std::u32string after_unit = rest.empty() ? U"" : strings::to_lower(rest[0]);
  if (!after_unit.empty() && strings::contains(kPunctuation, after_unit[0])) {
    after_unit.resize(1);
  }
  // A percent alone is a measure too (með 7,34%, við 43,2% í), but one before a noun keeps the case of a count (með
  // 5,5% atkvæða)
  if (match.kind == Kind::PERCENT && (kClosing.contains(after_unit) || kPrepositions.contains(after_unit))) {
    measure = true;
  }

  // A preposition gives its case, but after í, á, með and the like a measure or a price is accusative (við 20 °C), and
  // the noun's form decides between dative, accusative, and genitive (í 20 löndum, í 3 daga, á 4 ára fresti, í 2.
  // sæti). Without one, the noun's form decides, nominative first (2 menn fóru), and a measure or a price is mostly an
  // object: kostar tvo dollara, er tvo metra langur.
  static const std::vector<Case> oblique = {Case::DATIVE, Case::ACCUSATIVE, Case::GENITIVE};
  static const std::vector<Case> plain = {Case::NOMINATIVE, Case::ACCUSATIVE, Case::DATIVE, Case::GENITIVE};
  // Ég á 1 hest: á after a subject is the verb eiga, not the preposition
  bool verb = before == U"á" && kSubjectPronouns.contains(match.context.before(2));
  auto preposition = verb ? kPrepositions.end() : kPrepositions.find(before);
  bool either = preposition != kPrepositions.end() && kEitherCase.contains(before);
  auto first = [&](const std::vector<Case>& order, Case otherwise) {
    auto found = std::ranges::find_if(order, [&](Case c) { return (cases >> index(c)) & 1U; });
    return found == order.end() ? otherwise : *found;
  };
  // A noun which can't be in the preposition's case follows something else: þar af 24 milljónir
  bool fits = preposition == kPrepositions.end() || cases == 0 || ((cases >> index(preposition->second)) & 1U);
  bool unit = measure && match.kind == Kind::UNIT;
  // A dimension after a measure: 3 m að hæð, 2 sm í þvermál
  bool dimension = rest.size() > 1 && kDimensions.contains(strings::to_lower(stripped(rest[1])));
  // A genitive noun before a measure or another noun measures it: 53 metra djúpur, 3-4 daga ferð; not a scale (1,5
  // milljarða króna)
  bool scale = std::ranges::any_of(std::array{&kThousand, &kMillion, &kMilliard}, [&](const Noun* noun) {
    return std::ranges::find(noun->forms, lower) != noun->forms.end();
  });
  std::u32string measured = strings::to_lower(stripped(context.after(at + 1)));
  bool genitive =
      cases == 1U << index(Case::GENITIVE) || cases == (1U << index(Case::GENITIVE) | 1U << index(Case::ACCUSATIVE));
  if (genitive && !scale && !measured.empty() &&
      (find_noun(measured, true) ||
       std::ranges::any_of(kMeasureWords, [&](const auto& stem) { return measured.starts_with(stem); }))) {
    cues.grammatical_case = Case::GENITIVE;
  } else if (unit && !rest.empty() && noun_forms().contains(strings::to_lower(stripped(rest[0])))) {
    cues.grammatical_case = Case::GENITIVE; // í -66 kg flokki: sextíu og sex kílóa flokki
  } else if (unit && context.head().ends_with(U'(') && after_unit == U")") {
    cues.grammatical_case = Case::NOMINATIVE; // Hátún (747 m): sjö hundruð fjörutíu og sjö metrar
  } else if (preposition != kPrepositions.end() && !either && fits) {
    cues.grammatical_case = preposition->second;
  } else if (unit && !either &&
             std::ranges::any_of(kMeasureWords, [&](const auto& stem) { return after_unit.starts_with(stem); })) {
    cues.grammatical_case = Case::GENITIVE; // 2 sm langt: tveggja sentímetra
  } else if (unit && before == U"að" &&
             (kClosing.contains(after_unit) || ((after_unit == U"í" || after_unit == U"á") && dimension))) {
    cues.grammatical_case = Case::DATIVE; // allt að 125 cm.: hundrað tuttugu og fimm sentímetrum; að 50 sm í þvermál
  } else if (unit && before == U"en" && comparative(context.before(2))) {
    cues.grammatical_case = Case::NOMINATIVE; // stærri en 66 cm: sextíu og sex sentímetrar
  } else if (unit && kCopulas.contains(before) &&
             (kClosing.contains(after_unit) || ((after_unit == U"að" || after_unit == U"á") && dimension))) {
    cues.grammatical_case = Case::NOMINATIVE; // Laukurinn er 2 sm, oft...: tveir sentímetrar; er 3 m að hæð
  } else if (unit && (kCopulas.contains(before) || before.empty()) && amount_noun(match)->forms == kDegree.forms) {
    cues.grammatical_case = Case::NOMINATIVE; // var -1 °C frost: mínus ein gráða frost
  } else if (measure) {
    cues.grammatical_case = Case::ACCUSATIVE;
  } else if (either && before == U"fyrir" && scale) {
    cues.grammatical_case = Case::ACCUSATIVE; // A price: fyrir 51 milljón, fimmtíu og eina milljón
  } else if (either) {
    cues.grammatical_case = first(oblique, preposition->second);
  } else {
    cues.grammatical_case = first(plain, Case::NOMINATIVE);
  }
  return cues;
}

// Whether a month follows a number, or the second of two linked numbers: 10 maí, 10 til 11 janúar
bool month_after(const Match& match) {
  std::u32string next = strings::to_lower(match.context.after());
  if (kLinks.contains(next) && is_number(match.context.after(2))) {
    next = strings::to_lower(match.context.after(3));
  }
  return std::ranges::find(kMonths, next) != kMonths.end();
}

bool capitalized(std::u32string_view word) {
  return !word.empty() && unicode::isupper(word[0]);
}

// A regnal number after a name, in the case of the word before the name: Kristján níundi, eftir Kristján níunda,
// Elísabet önnur
std::u32string regnal(const Match& match, uint64_t n) {
  std::u32string name = match.context.before();
  auto preposition = kPrepositions.find(match.context.before(2));
  Case c = preposition == kPrepositions.end() ? Case::NOMINATIVE : preposition->second;
  // dóttir Hinriks 3.: a name in the genitive, unless its s belongs to it (Magnús, Jóhannes, Ptolemajos); frá
  // Júlíusi II: in the dative
  static const std::array<std::u32string_view, 4> nominative_s = {U"us", U"es", U"ús", U"ás"};
  bool genitive_s = name.ends_with(U's') && !kNominativeNames.contains(name) &&
                    std::ranges::none_of(nominative_s, [&](auto end) { return name.ends_with(end); });
  if (genitive_s || name.ends_with(U"usar") || name.ends_with(U"esar")) { // Ottos, Filippusar, Jóhannesar
    c = Case::GENITIVE;
  } else if (name.ends_with(U'i')) {
    c = Case::DATIVE;
  }
  Gender g = kFeminineNames.contains(name) ? Gender::FEMININE : Gender::MASCULINE;
  return ordinal(n, c, g);
}

// $20,000 dollara, £850 milljónir breskra punda: the currency named in words after a price, which says it already
bool currency_after(const Match& match) {
  auto currency = [](const std::u32string& word) {
    return word.starts_with(U"bandaríkjadal") || std::ranges::any_of(kCurrencies, [&](const auto& entry) {
             return std::ranges::find(entry.second.forms, word) != entry.second.forms.end();
           });
  };
  return currency(strings::to_lower(match.context.after())) || currency(strings::to_lower(match.context.after(2)));
}

// 14 þús. Beinir, 3 ma. kr.: the dot of an abbreviation also closes a sentence, or the text
std::u32string closing(const Match& match) {
  auto tail = words_of(match.context.tail());
  return match.text.ends_with(U'.') && (tail.empty() || capitalized(tail[0])) ? U"." : U"";
}

// --------------------
// ----- Patterns -----
// --------------------

// 7.október, 11.öld: an ordinal glued to the word after its dot, a month or a known noun
class GluedOrdinalPattern : public Pattern {
public:
  GluedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || dot == position || dot - position > 3 || dot + 1 >= text.size() ||
        text[dot] != U'.' || !unicode::isalpha(text[dot + 1])) {
      return std::nullopt;
    }
    size_t stop = dot + 1;
    while (stop < text.size() && unicode::isalpha(text[stop])) {
      stop++;
    }
    std::u32string word = strings::to_lower(text.substr(dot + 1, stop - dot - 1));
    if (std::ranges::find(kMonths, word) == kMonths.end() && !find_noun(word, true)) {
      return std::nullopt;
    }
    return Match{
        .kind = Kind::ORDINAL, .span = {position, dot + 1}, .numbers = {digits_at(text, position)}, .suffix = U"."};
  }
};

// 3.-4., 17. - 18.: a range of two ordinals, read with "til"
class OrdinalRangePattern : public Pattern {
public:
  OrdinalRangePattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position) || dot == position || dot - position > 2 || dot >= text.size() ||
        text[dot] != U'.') {
      return std::nullopt;
    }
    // Normalize leaves a dash after a dot spaced: 17.–18. is 17. - 18. here
    size_t second = dot + 1;
    for (std::u32string_view part : {U" ", U"-", U" "}) {
      if (std::u32string_view(text).substr(second).starts_with(part)) {
        second += part.size();
      } else if (part == U"-") {
        return std::nullopt;
      }
    }
    size_t end = digits_end(text, second);
    if (end == second || end - second > 2 || end >= text.size() || text[end] != U'.') {
      return std::nullopt;
    }
    return Match{.kind = Kind::ORDINAL,
                 .span = {position, end + 1},
                 .numbers = {digits_at(text, position), digits_at(text, second)},
                 .suffix = U"."};
  }
};

// ISBN 0-00-219037-0: groups of digits after ISBN, read digit by digit as a phone is
class IsbnPattern : public Pattern {
public:
  IsbnPattern() : Pattern(Kind::PHONE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!text.substr(0, position).ends_with(U"ISBN ")) {
      return std::nullopt;
    }
    Match match{.kind = Kind::PHONE, .span = {position, position}};
    for (size_t start = position;; start = match.span.end + 1) {
      if (digits_end(text, start) == start) {
        return std::nullopt;
      }
      match.numbers.push_back(digits_at(text, start));
      match.span.end = match.numbers.back().span.end;
      if (match.span.end + 1 >= text.size() || text[match.span.end] != U'-' ||
          !unicode::isdigit(text[match.span.end + 1])) {
        return is_clear_after(text, match.span.end) ? std::optional(match) : std::nullopt;
      }
    }
  }
};

// '50: a year written as an apostrophe and its last two digits
class ApostropheYearPattern : public Pattern {
public:
  ApostropheYearPattern() : Pattern(Kind::DECADE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position) || text[position] != U'\'') {
      return std::nullopt;
    }
    Number year = digits_at(text, position + 1);
    if (year.integer.size() != 2 || !is_clear_after(text, year.span.end)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DECADE, .span = {position, year.span.end}, .numbers = {year}};
  }
};

// 15 ½–14 ½: a range of two halves, whose dash the fraction pattern would leave between them
class HalfRangePattern : public Pattern {
public:
  HalfRangePattern() : Pattern(Kind::FRACTION) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    std::u32string_view half = U" 1/2";
    size_t first = digits_end(text, position);
    if (!is_clear_before(text, position) || first == position || first - position > 3 ||
        !text.substr(first).starts_with(half)) {
      return std::nullopt;
    }
    size_t dash = skip_space(text, first + half.size());
    if (dash >= text.size() || (text[dash] != U'-' && text[dash] != U'–')) {
      return std::nullopt;
    }
    size_t second = skip_space(text, dash + 1);
    size_t end = digits_end(text, second);
    if (end == second || end - second > 3 || !text.substr(end).starts_with(half) ||
        !is_clear_after(text, end + half.size())) {
      return std::nullopt;
    }
    return Match{.kind = Kind::FRACTION,
                 .span = {position, end + half.size()},
                 .numbers = {digits_at(text, position), digits_at(text, second)},
                 .suffix = U"½"};
  }
};

// 3·10^20, 3 × 10²⁰: a number in scientific notation, matched whole as a difference, which no other pattern takes
// before it; its numbers are the multiplier and the exponent, its separator the caret
class ScientificPattern : public Pattern {
public:
  ScientificPattern() : Pattern(Kind::DIFFERENCE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    static constexpr std::u32string_view superscripts = U"⁰¹²³⁴⁵⁶⁷⁸⁹";
    Number multiplier = digits_at(text, position);
    if (!is_clear_before(text, position) || multiplier.integer.empty()) {
      return std::nullopt;
    }
    size_t times = skip_space(text, multiplier.span.end);
    size_t ten = times < text.size() && strings::contains(U"·×⋅", text[times]) ? skip_space(text, times + 1) : times;
    if (ten == times || !text.substr(ten).starts_with(U"10")) {
      return std::nullopt;
    }
    // The exponent after a caret, or in superscript digits, which it takes as plain ones
    size_t at = ten + 2;
    bool caret = at < text.size() && text[at] == U'^';
    at += caret ? 1 : 0;
    bool negative = at < text.size() && strings::contains(caret ? std::u32string_view(U"-−") : U"⁻", text[at]);
    at += negative ? 1 : 0;
    Number exponent{.span = {at, at}};
    for (; exponent.span.end < text.size(); exponent.span.end++) {
      char32_t c = text[exponent.span.end];
      size_t digit = superscripts.find(c);
      if (caret ? !unicode::isdigit(c) : digit == std::u32string_view::npos) {
        break;
      }
      exponent.integer.push_back(caret ? c : U'0' + static_cast<char32_t>(digit));
    }
    if (exponent.integer.empty() || !is_clear_after(text, exponent.span.end)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DIFFERENCE,
                 .span = {position, exponent.span.end},
                 .numbers = {multiplier, exponent},
                 .suffix = negative ? U"-" : U"",
                 .separator = U'^'};
  }
};

// €10.4m - €10.9m: a dash between two amounts after a currency sign, a range read with its spaces
class MoneyRangePattern : public Pattern {
public:
  MoneyRangePattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    auto sign = [&](size_t at) {
      return at + 1 < text.size() && strings::contains(U"€$£", text[at]) && unicode::isdigit(text[at + 1]);
    };
    size_t dash = skip_space(text, position);
    if (position == 0 || unicode::isspace(text[position - 1]) || dash >= text.size() ||
        (text[dash] != U'-' && text[dash] != U'–')) {
      return std::nullopt;
    }
    size_t word = position;
    while (word > 0 && !unicode::isspace(text[word - 1])) {
      word--;
    }
    size_t end = skip_space(text, dash + 1);
    if (!sign(word) || !sign(end)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::RANGE, .span = {position, end}};
  }
};

// á árunum 1991 2007: two years after a word of a span, a range whose dash was lost
class YearSpanPattern : public Pattern {
public:
  YearSpanPattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    static const std::unordered_set<std::u32string> spans = {U"árin", U"áranna", U"árunum", U"árabilið"};
    if (text[position] != U' ' || position < 5 || digits_end(text, position + 1) != position + 5 ||
        !is_clear_after(text, position + 5) || digits_end(text, position - 4) != position) {
      return std::nullopt;
    }
    Context context(text, {position - 4, position});
    if (!is_clear_before(text, position - 4) || !spans.contains(strings::to_lower(context.before()))) {
      return std::nullopt;
    }
    return Match{.kind = Kind::RANGE,
                 .span = {position, position + 1},
                 .numbers = {digits_at(text, position - 4), digits_at(text, position + 1)},
                 .separator = U'-'};
  }
};

// 4 €m, 4–6 €m: a scale glued after the currency, which the money pattern takes only before it (4m €)
class ScaledCurrencyPattern : public Pattern {
public:
  ScaledCurrencyPattern() : Pattern(Kind::MONEY), money_(kNotation) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    // The money pattern reads the text cut before the scale, which it then takes: 4 € + m
    for (size_t end = position + 1; end < text.size() && end < position + 24; end++) {
      for (std::u32string_view scale : {std::u32string_view(U"m"), std::u32string_view(U"bn")}) {
        if (!text.substr(end).starts_with(scale) || !is_clear_after(text, end + scale.size()) ||
            unicode::isalnum(text[end - 1])) {
          continue;
        }
        auto money = money_.match(text.substr(0, end), position);
        if (money && money->span.end == end && money->scale.empty()) {
          money->scale = scale;
          money->span.end += scale.size();
          return money;
        }
      }
    }
    return std::nullopt;
  }

private:
  MoneyPattern money_;
};

// --------------------
// ----- Language -----
// --------------------

// 12,000 dollara, $2,500: a comma grouping thousands, as in English (but 0,000 is a decimal)
bool thousands_comma(const Number& number, const Match& match) {
  return (number.fraction == U"000" || (number.fraction.size() == 3 && match.unit == U"$")) &&
         number.decimal_mark == U',' && !number.integer.empty() && value(number) > 0;
}

// The whole number a thousands comma groups
Number whole_of(Number number) {
  number.integer += number.fraction;
  number.fraction.clear();
  number.grouped = true;
  return number;
}

class Icelandic final : public PatternLanguage {
public:
  Icelandic() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<IsbnPattern>());
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<CoordinatePattern>(keys_of(kCompass)));
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<GluedOrdinalPattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>(true, true));
    add_pattern(std::make_unique<SuffixPattern>(Kind::ORDINAL, kOrdinalSuffixes));
    add_pattern(std::make_unique<SuffixPattern>(Kind::DECADE, kDecadeSuffixes, kDecadeFormat));
    add_pattern(std::make_unique<ApostropheYearPattern>());
    add_pattern(std::make_unique<HalfRangePattern>());
    add_pattern(std::make_unique<ScientificPattern>());
    add_pattern(std::make_unique<MoneyRangePattern>());
    add_pattern(std::make_unique<ScaledCurrencyPattern>());
    add_pattern(std::make_unique<YearSpanPattern>());
    add_pattern(std::make_unique<RomanPattern>(true));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    Cues cues = cues_of(match);
    if (thousands_comma(number, match)) {
      return read_number(whole_of(number), match);
    }
    // 3,5: þrír komma fimm (milljarðar), both parts agreeing with the noun (um eina komma fjórar milljónir, tveir komma
    // tveir karlmenn); 1,05 and longer decimals digit by digit
    if (!number.fraction.empty()) {
      std::u32string head = number.integer.empty() ? std::u32string(kOnes[0]) :
                                                     cardinal(value(number), cues.grammatical_case, cues.gender);
      const auto& fraction = number.fraction;
      bool whole = fraction.size() <= 2 && fraction[0] != U'0';
      return head + U" komma " +
             (whole ? cardinal(parse_value(fraction).value_or(0), cues.grammatical_case, cues.gender) :
                      digits(fraction));
    }

    // A long number is a code (kennitala, 5551234), unless it is an amount: 18880 kr., 17500 manns
    auto n = parse_value(number.integer);
    bool counts = amount_noun(match) != nullptr;
    bool amount = counts || find_noun(stripped(match.context.after()), false);
    if (!n || (is_spoken_digits(number, 5) && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    // 10 maí, 10-11 janúar: a day without its dot, tíunda maí
    if (match.kind == Kind::NUMBER && *n >= 1 && *n <= 31 && month_after(match)) {
      return ordinal(*n, Case::ACCUSATIVE, Gender::MASCULINE);
    }
    // árið 1985, frá 1985: a year; 1985 íbúar, 1500 kr., 1460 manns: an amount
    if (number.integer.size() == 4 && !number.grouped && !counts && !cues.counted &&
        strings::to_lower(match.context.after()) != U"manns") {
      return year(*n);
    }
    return cardinal(*n, cues.grammatical_case, cues.gender);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 17.06.1944: sautjánda júní nítján hundruð fjörutíu og fjögur
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    if (numbers.size() == 4) { // 21/11-18/12: tuttugasta og fyrsta nóvember til átjánda desember
      return ordinal(day, Case::ACCUSATIVE, Gender::MASCULINE) + U" " + kMonths[month - 1] + joiners().range +
             ordinal(value(numbers[2]), Case::ACCUSATIVE, Gender::MASCULINE) + U" " + kMonths[value(numbers[3]) - 1];
    }
    if (numbers.size() < 3 || day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    return ordinal(day, Case::ACCUSATIVE, Gender::MASCULINE) + U" " + kMonths[month - 1] + U" " +
           year(value(numbers[2]));
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 500-5500 kílómetra, 500-1000 km, 500-1000 kr.: a range of what a noun or unit counts, not a phone
    std::u32string after = match.context.after();
    if (strings::contains(match.text, U'-') &&
        (noun_forms().contains(after) || kUnits.contains(strings::to_lower(after)) ||
         kUnits.contains(strings::to_lower(after) + U".") || kCurrencies.contains(after) ||
         kCurrencies.contains(after + U"."))) {
      return std::nullopt;
    }
    // ISBN 0-00-219037-0: núll bandstrik núll núll bandstrik ...
    if (match.context.before() == U"isbn") {
      std::vector<std::u32string> groups;
      for (const auto& group : match.numbers) {
        groups.push_back(digits(group.integer));
      }
      return join(groups, U" bandstrik ");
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
    // ¼ alone is a noun, as the blind readers say it: minna en fjórðungur, um fjórðung af
    if (match.numbers.size() == 2 && a == 1 && b == 4) {
      return form(kQuarter, cues_of(match).grammatical_case, true);
    }
    // auk 2/3, til ¾, með 2/3: in the case of a preposition before it, tveggja þriðju
    auto preposition = kPrepositions.find(match.context.before());
    Case c = preposition == kPrepositions.end() || (a == 1 && b == 2) ? Case::NOMINATIVE : preposition->second;
    if (auto words = c == Case::NOMINATIVE ? named_fraction(kFractions, match) : std::nullopt) {
      return *words;
    }

    // Seasons: 2023/24, 2011/2012 read as two years
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    if (years) {
      return year(a) + U" " + (second.size() == 2 ? cardinal(b) : year(b));
    }
    // 09/10: a season by its two short years, núll níu tíu
    if (first.size() == 2 && second.size() == 2 && b == (a + 1) % 100) {
      auto short_year = [](const std::u32string& digits, uint64_t n) {
        return (digits[0] == U'0' ? U"núll " : U"") + cardinal(n);
      };
      return short_year(first, a) + U" " + short_year(second, b);
    }

    // 1/5: einn fimmti, 2/5: tveir fimmtu; 24/7 and the like: tuttugu og fjórir deilt með sjö
    if (a >= 1 && a < b && b < 20) { // but 0/2: núll deilt með tvö
      return a == 1 ? cardinal(1, c, Gender::MASCULINE) + U" " + ordinal_word(b, c, Gender::MASCULINE) :
                      cardinal(a, c, Gender::MASCULINE) + U" " + std::u32string(kOrdinalStems[b]) + U"u";
    }
    return cardinal(a) + U" deilt með " + cardinal(b);
  }

  std::optional<std::u32string> read_mixed_fraction(const Match& match) const override {
    // 2½ ríkisdal: tvo og hálfan ríkisdal; hálfur agrees with a known noun after, as an adjective, and a plural one in
    // the dative takes the plural (fimm og hálfum milljónum)
    if (match.suffix == U"½") { // fimmtán og hálfur til fjórtán og hálfur
      return cardinal(value(match.numbers[0]), Case::NOMINATIVE, Gender::MASCULINE) + joiners().half + joiners().range +
             cardinal(value(match.numbers[1]), Case::NOMINATIVE, Gender::MASCULINE) + joiners().half;
    }
    auto words = PatternLanguage::read_mixed_fraction(match);
    Cues cues = cues_of(match);
    if (!words || !words->ends_with(joiners().half) || !cues.counted) {
      return words;
    }
    bool plural = cues.grammatical_case == Case::DATIVE && !singular(value(match.numbers[0]));
    std::u32string_view half = plural ? U"hálfum" : kHalf[index(cues.grammatical_case)][index(cues.gender)];
    return words->substr(0, words->size() - kHalf[0][0].size()) + std::u32string(half);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3) {
      return std::nullopt;
    }
    // 14.30 only after klukkan or the like: otherwise a number (14.300 is grouped)
    bool dot = match.separator == U'.';
    if (match.numbers.size() == 2 &&
        (!fits_clock(match) || (dot && match.suffix.empty() && !kTimeWords.contains(match.context.before())))) {
      return std::nullopt;
    }
    // fjórtán þrjátíu, níu núll fimm, tuttugu
    std::u32string words = cardinal(value(match.numbers[0]));
    if (match.numbers.size() == 2 && value(match.numbers[1]) > 0) {
      uint64_t minutes = value(match.numbers[1]);
      words += (minutes < 10 ? U" núll " : U" ") + cardinal(minutes);
    }
    return words;
  }

  std::optional<std::u32string> read_coordinate(const Match& match) const override {
    // 39°29'43N: þrjátíu og níu gráður tuttugu og níu mínútur fjörutíu og þrjár sekúndur norður
    static const std::array<const Noun*, 3> nouns = {&kDegree, &kMinute, &kSecondNoun};
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); i++) {
      uint64_t n = value(match.numbers[i]);
      words.push_back(cardinal(n, Case::NOMINATIVE, Gender::FEMININE) + U" " +
                      form(*nouns[i], Case::NOMINATIVE, singular(n)));
    }
    if (!match.suffix.empty()) {
      words.push_back(kCompass.at(std::u32string(match.suffix)));
    }
    return join(words);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // 7.október: apart from the word it is glued to
    std::u32string_view rest = match.context.tail();
    auto words = ordinal_of(match);
    return words && !rest.empty() && unicode::isalpha(rest[0]) ? *words + U" " : words;
  }

  std::optional<std::u32string> ordinal_of(const Match& match) const {
    uint64_t n = value(match.numbers[0]);
    // 3.-4. (a date), 1.-7. bekk, 17. - 18.: in the noun's case after, as a day without one
    if (match.numbers.size() == 2) {
      Cues cues = cues_of(match);
      bool noun = cues.counted || find_noun(stripped(match.context.after()), true);
      Case c = noun ? cues.grammatical_case : Case::ACCUSATIVE;
      Gender g = noun ? cues.gender : Gender::MASCULINE;
      return ordinal(n, c, g) + joiners().range + ordinal(value(match.numbers[1]), c, g);
    }
    // A dot left to the sentence it closes is not part of the match: 9. Nóvember.
    std::u32string_view rest = match.context.tail();
    auto tail = words_of(rest.starts_with(U'.') ? rest.substr(1) : rest);
    std::u32string_view next = tail.empty() ? U"" : tail[0];
    bool month = std::ranges::find(kMonths, strings::to_lower(stripped(next))) != kMonths.end();

    // Before a comma or the end, only the first of a list (6., 7. og 10. ágúst) or a regnal number after a name:
    // Kristján 9., Elísabet 2.; not árið 1933.
    if (!next.empty() && next[0] == U',' && tail.size() > 1 && is_number(tail[1]) && tail[1].ends_with(U'.')) {
      return ordinal(n, Case::ACCUSATIVE, Gender::MASCULINE);
    }
    // After a capitalized word and a space (not UTF-8.): a name, which a small number is the regnal number of
    std::u32string_view before = match.context.head();
    auto head = words_of(before);
    // but a heading's number: Kafli 2. (kafli tvö)
    bool name = !head.empty() && capitalized(head.back()) && before.ends_with(U' ') && n < 30 &&
                !kRomanCues.before.contains(strings::to_lower(stripped(head.back())));
    if (next.empty() || strings::contains(kPunctuation, next[0])) {
      return name ? std::optional(regnal(match, n)) : std::nullopt;
    }
    // 1933. Hann: the end of a sentence, but Róberts 2. Frakkakonungs, 1. Mósebók, 18. Aldar; 5. 6. 7.: a list
    bool noun = n < 100 && find_noun(stripped(next), true);
    if (unicode::isdigit(next[0]) || (capitalized(next) && !month && !noun)) {
      bool regal = kRomanCues.names.contains(match.context.before()) && !unicode::isdigit(next[0]);
      return regal ? std::optional(regnal(match, n)) : std::nullopt;
    }
    // 17. júní: sautjánda júní; but a date heading an item of a list is nominative: * 1. apríl - ..., fyrsti apríl
    if (month) {
      bool item = !head.empty() && head.back() == U"*";
      return ordinal(n, item ? Case::NOMINATIVE : Case::ACCUSATIVE, Gender::MASCULINE);
    }
    // Ólafur 5. og Þórður: a regnal number, unless it numbers a noun
    Cues cues = cues_of(match);
    if (!cues.counted && kRomanCues.names.contains(match.context.before())) {
      return regnal(match, n);
    }
    return ordinal(n, cues.grammatical_case, cues.gender);
  }

  std::optional<std::u32string> read_decade(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    // '50: nítján hundruð og fimmtíu; but a name keeps its number (Þýskaland '83)
    if (match.suffix.empty()) {
      auto head = words_of(match.context.head());
      return !head.empty() && capitalized(head.back()) ? std::nullopt :
                                                         std::optional(year(n < 30 ? 2000 + n : 1900 + n));
    }
    // 1980s, '80s: níunda áratugarins, í kringum níunda áratuginn; only the tens of the 1900s
    if (n % 10 != 0 || n % 100 == 0 || (n >= 100 && n / 100 != 19)) {
      return std::nullopt;
    }
    auto preposition = kPrepositions.find(match.context.before());
    Case c = preposition == kPrepositions.end() ? Case::GENITIVE : preposition->second;
    return ordinal(n % 100 / 10 + 1, c, Gender::MASCULINE) + U" " + std::u32string(kDecade[index(c)]);
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    // 16-liða úrslit: sextán liða; 4-liða: fjögurra liða; but 5G-net keeps its hyphen
    const Number& number = match.numbers[0];
    if (!number.fraction.empty() || !unicode::islower(match.suffix[0])) {
      return read_number(number, match) + U"-" + std::u32string(match.suffix);
    }
    return cardinal(value(number), Case::GENITIVE) + U" " + std::u32string(match.suffix);
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    // Árið 1897 (MDCCCXCVII í rómverskum tölum), Árið 46 (XLVI): a year again, in Roman numerals, after its digits
    std::u32string_view head = match.context.head();
    std::u32string_view tail = match.context.tail();
    if (head.ends_with(U" (") && head.size() > 2 && unicode::isdigit(head[head.size() - 3]) &&
        (tail.starts_with(U")") || tail.starts_with(U" í rómverskum"))) {
      return year(n);
    }
    auto role = roman_role(match, kRomanCues);
    if (!role) {
      // Boyz II Men, Apple II: after a capitalized word which is no known name, a title's number
      auto head_words = words_of(head);
      bool title = !head_words.empty() && head.ends_with(U' ') && capitalized(head_words.back()) &&
                   unicode::isalpha(head_words.back().back()) &&
                   match.numbers[0].span.end - match.numbers[0].span.begin > 1 && !tail.starts_with(U'.') &&
                   match.text.find_first_not_of(U"IVX") == std::u32string_view::npos; // not DC, XL, CV
      return title ? std::optional(cardinal(n)) : std::nullopt;
    }
    return *role == RomanRole::NAME ? regnal(match, n) : cardinal(n); // Kristján níundi, kafli þrjú
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // 1.500 kr.: eitt þúsund og fimm hundruð krónur; 3 ma. kr.: þrír milljarðar króna; 500 þús. kr.: fimm hundruð
    // þúsund krónur
    const Noun& currency = kCurrencies.at(std::u32string(match.unit));
    Case c = cues_of(match).grammatical_case;
    if (currency_after(match)) {
      return (match.scale.empty() ? read_number(number, match) : scaled(number, match, c)) + closing(match);
    }
    if (match.scale.empty()) {
      return with_noun(number, match, currency, c) + closing(match);
    }
    const Noun& scale = kScales.at(std::u32string(match.scale));
    bool thousand = scale.forms[0] == kThousand.forms[0];
    return scaled(number, match, c) + U" " + form(currency, thousand ? c : Case::GENITIVE, false) + closing(match);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    // 3-4 milljónir: a scale written in full is a noun, read with its number; only a price takes it in (30 milljónir $),
    // or its plural (5,2 milljón manna: milljónir); M and m only in a price (€50M, €4m; 4 m is metres)
    if (match.scale == U"M" || match.scale == U"m") {
      return std::nullopt;
    }
    if (noun_forms().contains(std::u32string(match.scale))) {
      // Only before a genitive: 5,2 milljón manna, 50 milljón króna; but 360 milljón atkvæðum and 600 milljón
      // íslenskar krónur stay as written. í 27 milljón króna viðskiptum: an amount before a noun, in the genitive
      const Context& context = match.context;
      auto noun = noun_forms().find(strings::to_lower(context.after()));
      bool genitive = noun != noun_forms().end() && ((noun->second.cases[1] >> index(Case::GENITIVE)) & 1U);
      if (!genitive) {
        return std::nullopt;
      }
      bool attribute = strings::to_lower(context.after(2)).ends_with(U"um");
      auto scale = plural_scale(number, match, attribute ? Case::GENITIVE : cues_of(match).grammatical_case);
      return scale ? std::optional(read_number(number, match) + U" " + *scale) : std::nullopt;
    }
    return with_noun(number, match, kScales.at(std::u32string(match.scale)), cues_of(match).grammatical_case) +
           closing(match);
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return with_noun(number, match, kPercent, cues_of(match).grammatical_case);
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    const Noun& noun = kUnits.at(std::u32string(match.unit));
    Case c = cues_of(match).grammatical_case;
    // við 200°C hita: a measure of heat in the genitive singular, tvö hundruð gráðu hita
    if (noun.forms == kDegree.forms && c == Case::GENITIVE && strings::to_lower(match.context.after()) == U"hita") {
      return read_number(number, match) + U" " + form(noun, c, true);
    }
    return with_noun(number, match, noun, c) + closing(match);
  }

  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // 25. -28.: no sign but the dash of a range of ordinals, which the ordinal range pattern reads
    std::u32string_view head = match.context.head(), tail = match.context.tail();
    if (match.kind == Kind::SIGN && head.ends_with(U". ") && head.size() > 2 &&
        unicode::isdigit(head[head.size() - 3]) && digits_end(tail, 0) < tail.size() &&
        tail[digits_end(tail, 0)] == U'.') {
      return std::u32string(match.text);
    }
    // 7 ½ -14 ½: likewise the dash of a range of halves, which the half range pattern reads
    if (match.kind == Kind::SIGN && head.ends_with(U"1/2 ")) {
      return std::u32string(match.text);
    }
    // 3·10^20: þrisvar sinnum tíu í tuttugasta veldi
    if (match.separator == U'^') {
      static const std::array<std::u32string_view, 5> times = {U"", U"einu sinni", U"tvisvar sinnum", U"þrisvar sinnum",
                                                               U"fjórum sinnum"};
      uint64_t n = value(match.numbers[0]);
      return (n >= 1 && n < times.size() ? std::u32string(times[n]) : cardinal(n) + U" sinnum") + U" tíu í " +
             (match.suffix.empty() ? U"" : U"mínus ") + ordinal(value(match.numbers[1]), Case::DATIVE, Gender::NEUTER) +
             U" veldi";
    }
    if (match.kind == Kind::RANGE && match.numbers.empty()) {
      return joiners().range; // €10.4m - €10.9m
    }
    return PatternLanguage::read_joiner(match);
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score; but not a range of what a noun
    // counts (30-35%, 80-90 metrar)
    // A dash alone is the match: its second number is the word after it
    std::u32string next(stripped(match.context.after(match.kind == Kind::RANGE ? 2 : 1)));
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2 && !amount_noun(match) && !find_noun(next, false);
    bool score = is_score(match, kSportWords) || (small && mentions(match.context, kSportWords));
    return score ? joiners().score : joiners().range;
  }

private:
  // An amount with its scale: written in full, as written (tuttugu milljónir); abbreviated, in a case (þrjá milljarða)
  std::u32string scaled(const Number& number, const Match& match, Case c) const {
    std::u32string scale(match.scale);
    return noun_forms().contains(scale) ?
               read_number(number, match) + U" " + plural_scale(number, match, c).value_or(scale) :
               with_noun(number, match, kScales.at(scale), c);
  }

  // A scale written in the singular after more than one: 4,5 milljón krónur, fjórar komma fimm milljónir; but it
  // agrees with the last number said: nítján komma fimmtíu og einn milljarð
  static std::optional<std::u32string> plural_scale(const Number& number, const Match& match, Case c) {
    const Noun& noun = kScales.at(std::u32string(match.scale));
    bool written_singular =
        std::ranges::find(noun.forms.begin(), noun.forms.begin() + 4, match.scale) != noun.forms.begin() + 4;
    const auto& fraction = number.fraction;
    bool one = fraction.empty() ?
                   singular(value(number)) :
                   fraction.size() <= 2 && fraction[0] != U'0' && singular(parse_value(fraction).value_or(0));
    if (!written_singular || one) {
      return std::nullopt;
    }
    return form(noun, c, false);
  }

  // A number and the noun it counts, in the noun's gender and a case: tveir kílómetrar, einni krónu
  std::u32string with_noun(const Number& number, const Match& match, const Noun& noun, Case c) const {
    // $1,001: one thousand and one, which takes the singular
    Number whole = thousands_comma(number, match) ? whole_of(number) : number;
    bool one = whole.fraction.empty() && singular(value(whole));
    return read_number(number, match) + U" " + form(noun, c, one);
  }
};
} // namespace

const Language& language() {
  static const Icelandic language;
  return language;
}

} // namespace verbalis::languages::is
