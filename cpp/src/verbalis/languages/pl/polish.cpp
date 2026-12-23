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
#include <iterator>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::pl {

namespace {
using namespace text;
using namespace numbers;

// Whether a number reads as a count or as an ordinal (years, days of a month, headings)
enum class Form { CARDINAL = 0, ORDINAL };

// Inflection of a number: its form, and the case and gender its words agree with
struct Inflection {
  Form form = Form::CARDINAL; // An ordinal for years, days of a month and headings
  Case grammatical_case = Case::NOMINATIVE;
  Gender gender = Gender::MASCULINE;
  bool plural = false; // lata 70., 18 urodziny: an ordinal in the plural
};

// What the words around a match say about reading its numbers: the inflection of its first number, and more
struct Cues : Inflection {
  Case amount_case = Case::NOMINATIVE; // The case of an amount (5 kg): of its number and its noun
  bool numbered = false;               // numerem 3x38: the "x" of a document number stands for a slash
};

size_t index(Case c) {
  return static_cast<size_t>(c);
}

bool starts_with_any(std::u32string_view word, const std::vector<std::u32string>& stems) {
  return std::ranges::any_of(stems, [word](const auto& stem) { return word.starts_with(stem); });
}

// A verb in the past tense: wyniósł, zostało
bool past_tense(std::u32string_view word) {
  return std::ranges::any_of(std::array<std::u32string_view, 5>{U"ł", U"ła", U"ło", U"li", U"ły"},
                             [word](auto ending) { return word.ends_with(ending); });
}

// ------------------------
// ----- Number words -----
// ------------------------

// The column of kCardinals: nominative and accusative, genitive and locative, dative, instrumental
size_t column(Case c) {
  switch (c) {
    case Case::NOMINATIVE:
    case Case::ACCUSATIVE:
      return 0;
    case Case::GENITIVE:
    case Case::LOCATIVE:
      return 1;
    case Case::DATIVE:
      return 2;
    default:
      return 3;
  }
}

// The form of a noun after a number: 1 / 2-4 / 5+ in the nominative, the plural of the case otherwise
const std::u32string& form(const Noun& noun, uint64_t n, Case c, bool fraction = false) {
  if (fraction) {
    return noun.singular[index(Case::GENITIVE)];
  }
  if (n == 1) {
    return noun.singular[index(c)];
  }
  if (c == Case::NOMINATIVE || c == Case::ACCUSATIVE) {
    bool few = n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14);
    return noun.plural[index(few ? Case::NOMINATIVE : Case::GENITIVE)];
  }
  return noun.plural[index(c)];
}

std::u32string below_thousand(uint64_t n, Case c, Gender g) {
  if (n == 0) {
    return std::u32string(kCardinals.at(0)[column(c)]);
  }

  uint64_t r = n % 100;
  std::vector<std::u32string> words;
  for (uint64_t part : {n - r, r < 20 ? r : r - r % 10, r < 20 ? 0 : r % 10}) {
    if (part == 1) {
      words.push_back(U"jeden"); // Inside a compound number "jeden" does not inflect
    } else if (part == 2 && g == Gender::FEMININE &&
               (c == Case::NOMINATIVE || c == Case::ACCUSATIVE || c == Case::INSTRUMENTAL)) {
      words.push_back(c == Case::INSTRUMENTAL ? U"dwiema" : U"dwie");
    } else if (part) {
      words.emplace_back(kCardinals.at(part)[column(c)]);
    }
  }
  return join(words);
}

std::u32string cardinal(uint64_t n, Case c = Case::NOMINATIVE, Gender g = Gender::MASCULINE) {
  if (n == 1) {
    return std::u32string(kOne[static_cast<size_t>(g)][index(c)]);
  }

  std::vector<std::u32string> parts;
  for (auto [scale, noun] : {std::pair{1000000000000ULL, &kTrillion},
                             {1000000000ULL, &kBillion},
                             {1000000ULL, &kMillion},
                             {1000ULL, &kThousand}}) {
    uint64_t q = n / scale;
    n %= scale;
    if (q) {
      parts.push_back(q == 1 ? form(*noun, q, c) : cardinal(q, c) + U" " + form(*noun, q, c));
    }
  }
  if (n || parts.empty()) {
    parts.push_back(below_thousand(n, c, g));
  }
  return join(parts);
}

// An ordinal stem with an adjective ending: drug + y -> drugi, trzec + a -> trzecia
std::u32string adjective(std::u32string_view stem, std::u32string_view ending) {
  std::u32string e(ending);
  if (stem.ends_with(U'g') || stem.ends_with(U'k')) {
    e = e[0] == U'y' ? U"i" + e.substr(1) : e[0] == U'e' ? U"i" + e : e;
  } else if (stem.ends_with(U'c')) {
    e = e[0] == U'y' ? U"i" + e.substr(1) : U"i" + e;
  }
  return std::u32string(stem) + e;
}

// The form of a number inside a compound: czterdziestopięcio(metrowe), stu(letni)
std::u32string combining(uint64_t n) {
  uint64_t h = n - n % 100, r = n % 100;
  if (h >= 1000) {
    return cardinal(n);
  }
  std::u32string words(h ? kCombining.at(h) : U"");
  if (r) {
    words += r < 20 || r % 10 == 0 ? std::u32string(kCombining.at(r)) :
                                     std::u32string(kCombining.at(r - r % 10)) + std::u32string(kCombining.at(r % 10));
  }
  return words;
}

// Only the last two parts inflect: dwa tysiące dwudziestym drugim, tysiąc osiemsetnym
std::u32string ordinal(uint64_t n, Case c = Case::NOMINATIVE, Gender g = Gender::MASCULINE, bool plural = false) {
  std::u32string_view e = kAdjectiveEndings[plural ? 3 : static_cast<size_t>(g)][index(c)];
  if (n == 0) {
    return adjective(kOrdinalStems.at(0), e); // o 0:30: o zerowej trzydzieści
  }

  uint64_t r = n % 100;
  if (r) {
    std::vector<std::u32string> words = {n - r ? cardinal(n - r) : U""};
    if (r < 20 || r % 10 == 0) {
      words.push_back(adjective(kOrdinalStems.at(r), e));
    } else {
      words.push_back(adjective(kOrdinalStems.at(r - r % 10), e));
      words.push_back(adjective(kOrdinalStems.at(r % 10), e));
    }
    return join(words);
  }

  uint64_t h = n % 1000;
  if (h) {
    std::vector<std::u32string> words = {n - h ? cardinal(n - h) : U"", adjective(kOrdinalStems.at(h), e)};
    return join(words);
  }

  uint64_t t = n / 1000;
  return adjective((t == 1 ? U"" : combining(t)) + U"tysięczn", e);
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(c == U'1' ? U"jeden" : kCardinals.at(c - U'0')[0]);
  }
  return join(words);
}

// -------------------
// ----- Context -----
// -------------------

// A noun's case, gender and number, guessed from its ending (as seen after an ordinal): sesji, sesję, roku
struct NounForm {
  Case grammatical_case = Case::NOMINATIVE;
  Gender gender = Gender::MASCULINE;
  bool plural = false;
  bool plural_only = false; // urodziny: never a form a count takes
};

// Whether a word is made only of given characters (and is not empty).
bool made_of(std::u32string_view word, std::u32string_view characters) {
  return !word.empty() && std::ranges::all_of(word, [&](char32_t c) { return strings::contains(characters, c); });
}

constexpr std::u32string_view kDigits = U"0123456789";

const std::unordered_set<std::u32string>& genitive_plurals() {
  static const std::unordered_set<std::u32string> forms = [] {
    std::unordered_set<std::u32string> result;
    for (const auto* table : {&kUnits, &kCurrencies, &kScales}) {
      for (const auto& [key, noun] : *table) {
        // Not one which is also a nominative (procent, euro): trzydzieści cztery procent
        if (noun.plural[index(Case::GENITIVE)] != noun.plural[index(Case::NOMINATIVE)]) {
          result.insert(noun.plural[index(Case::GENITIVE)]);
        }
      }
    }
    return result;
  }();
  return forms;
}

// A noun that a number counts: osób, metrów, złotych (as opposed to a verb, or nothing after a year)
bool counted(std::u32string_view word) {
  std::u32string w(word);
  return kCountNouns.contains(w) || genitive_plurals().contains(w) || word.ends_with(U"ów") || word.ends_with(U"ych") ||
         word.ends_with(U"ich");
}

// Drops what a number belongs to from the end of the words before it: a range or coordination it ends, its sign, a
// particle after its preposition, and the złote of an amount of grosze.
void drop_own(std::vector<std::u32string>& before) {
  auto range_start = [](std::u32string_view w) {
    return w.size() > 1 && unicode::isdigit(w[0]) && w.back() == U'-' &&
           made_of(w.substr(0, w.size() - 1), U"0123456789,. ");
  };
  while (!before.empty() && range_start(before.back())) {
    before.pop_back();
  }
  while (before.size() >= 2 && kConjunctions.contains(before.back()) &&
         made_of(before[before.size() - 2], U"0123456789,.")) {
    before.resize(before.size() - 2);
  }
  if (!before.empty() && kSigns.contains(before.back())) {
    before.pop_back(); // do minus siedmiu stopni, od +12°C
  }
  // do nawet siedmiuset, przez około cztery: the preposition before a particle governs the number
  if (before.size() >= 2 && kParticles.contains(before.back()) &&
      kPrepositionCases.contains(before[before.size() - 2])) {
    before.pop_back();
  }
  if (!before.empty() && kCurrencyWords.contains(before.back())) {
    before.pop_back();
    while (!before.empty() && made_of(before.back(), kDigits)) {
      before.pop_back();
    }
  }
}

/**
 * The words before a number within its clause (lowercased), and the first word after it, skipping a range
 * or coordination it belongs to (20-30, 3 a 368) and the złote of an amount of grosze (39 532 złotych 20 groszy).
 */
std::pair<std::vector<std::u32string>, std::u32string> surroundings(const Context& context) {
  std::u32string_view head = context.head();
  std::vector<std::u32string> before;
  // The window is long enough once a punctuation mark before a space opens the clause in it, or three words other
  // than punctuation stay past what drop_own drops
  words_until(
      head,
      [&](const auto& window) {
        auto closes = [&](size_t i) {
          return strings::contains(std::u32string_view(U",;:.!?"), window[i].back()) &&
                 (i + 1 < window.size() || unicode::isspace(head.back()));
        };
        size_t clause = window.size();
        while (clause > 0 && !closes(clause - 1)) {
          clause--;
        }
        before.clear();
        for (size_t i = clause; i < window.size(); ++i) {
          before.push_back(strings::to_lower(stripped(window[i])));
        }
        drop_own(before);
        return clause > 0 || std::ranges::count_if(before, [](const auto& w) { return !w.empty(); }) >= 3;
      },
      true);

  // The first word after, beyond the end of a range (-30)
  std::u32string next;
  std::u32string_view tail = context.tail();
  if (tail.empty() || !strings::contains(text::kPunctuation, tail[0])) {
    words_until(tail, [&](const auto& window) {
      for (auto word : window) {
        std::u32string_view w = stripped(word);
        if (!(w.size() > 1 && w[0] == U'-' && made_of(w.substr(1), U"0123456789,."))) {
          next = strings::to_lower(w);
          return true;
        }
      }
      return false;
    });
  }
  return {before, next};
}

// The context of the number this one continues after a comma (140 g mąki, 130 g mąki): both share a case.
std::optional<Context> enumerated(const Context& context) {
  std::u32string_view head = context.head();
  size_t end = head.find_last_not_of(U" \t\n\r");
  if (end == std::u32string_view::npos) {
    return std::nullopt;
  }
  // spośród 510 ocen i 68 recenzji: a conjunction, as a comma
  if (std::u32string w = context.before(); kListConjunctions.contains(w) && unicode::isalpha(head[end])) {
    end = end + 1 - w.size();
  } else if (head[end] != U',') {
    return std::nullopt;
  }

  // The last number before the comma, at most four words before it: one behind six whole words has too many after it
  std::u32string_view text = head.substr(0, end);
  std::optional<Span> number;
  for (size_t i = text.size(), words = 0; i > 0 && words < 6; i--) {
    if (unicode::isdigit(text[i - 1]) && is_clear_before(text, i - 1, U".,")) {
      number = Span{i - 1, digits_end(text, i - 1)};
      break;
    }
    if (unicode::isspace(text[i - 1]) && i < text.size() && !unicode::isspace(text[i])) {
      words++;
    }
  }
  if (!number || first_words(text.substr(number->end), 5).size() > 4) {
    return std::nullopt;
  }
  // A score or a range, which reads "6 do 0" by now, ends in the genitive of its "do", which the next one doesn't
  // share: 6:0, 7:6 (sześć do zera, siedem do sześciu)
  Context earlier(text, *number);
  if (earlier.before() == U"do" && made_of(earlier.before(2), kDigits)) {
    return std::nullopt;
  }
  return earlier;
}

// The case of a number governed by an amount noun, a genitive verb or a negation right before it.
std::optional<Case> governed(const std::vector<std::u32string>& before) {
  std::u32string w1 = before.empty() ? U"" : before.back();
  if (kGenitiveAdjectives.contains(w1)) {
    return Case::GENITIVE; // kolejnych dwudziestu siedmiu osób
  }
  for (const auto& stem : kAmountNouns) {
    std::u32string ending = w1.starts_with(stem) ? w1.substr(stem.size()) : U"-";
    // but a nominative opening its clause names the number: Kwota 5 mln euro, kara -200 punktów; and so does the
    // object of "mieć": ma długość 120 m
    bool subject = before.size() == 1 && (ending.empty() || ending == U"a");
    bool had = ending == U"ć" && before.size() >= 2 && kHaveVerbs.contains(before[before.size() - 2]);
    if (kNounEndings.contains(ending) && !subject && !had) {
      return Case::GENITIVE; // od kwoty trzystu tysięcy
    }
  }

  std::vector<std::u32string> window(before.end() - static_cast<std::ptrdiff_t>(std::min<size_t>(before.size(), 3)),
                                     before.end());
  std::vector<std::u32string> verbs;
  std::ranges::copy_if(window, std::back_inserter(verbs), [](const auto& w) { return !kClitics.contains(w); });
  if (!verbs.empty() && starts_with_any(verbs.back(), kGenitiveVerbs)) {
    return Case::GENITIVE; // potrzebowali stu czterdziestu gramów, brakuje nam trzech osób
  }

  // nie powinno przekraczać pięciu gramów, but not: nie jest to pięć, nie więcej niż pięć
  auto no = std::ranges::find(window, U"nie");
  if (no != window.end() && std::none_of(no + 1, window.end(), [](const auto& w) {
        return kCopulas.contains(w) || w == U"niż" || w == U"tylko";
      })) {
    return Case::GENITIVE;
  }
  return std::nullopt;
}

// The forms of the nouns of kOrdinalNouns: each form with its possible case, gender, and number
const std::unordered_map<std::u32string, std::vector<NounForm>>& ordinal_nouns() {
  static const auto forms = [] {
    std::unordered_map<std::u32string, std::vector<NounForm>> result;
    for (const auto& [gender, list] : kOrdinalNouns) {
      Noun n = noun(list);
      bool plural_only = n.singular == n.plural; // urodziny
      for (size_t c = 0; c < 6; ++c) {
        if (!plural_only) {
          result[n.singular[c]].push_back({static_cast<Case>(c), gender, false});
        }
        result[n.plural[c]].push_back({static_cast<Case>(c), gender, true, plural_only});
      }
    }
    return result;
  }();
  return forms;
}

// The cases a preposition gives a noun, in order of likelihood: w rundzie (locative), z miejsca (genitive)
std::vector<Case> preposition_cases(std::u32string_view preposition) {
  std::u32string p(preposition);
  if (kLocativePrepositions.contains(p)) {
    return {Case::LOCATIVE, Case::ACCUSATIVE};
  }
  if (p == U"przed" || p == U"nad" || p == U"pod" || p == U"między" || p == U"pomiędzy" || p == U"za") {
    return {Case::INSTRUMENTAL, Case::ACCUSATIVE};
  }
  if (auto it = kPrepositionCases.find(p); it != kPrepositionCases.end()) {
    return {it->second == Case::INSTRUMENTAL ? Case::GENITIVE : it->second, it->second}; // z miejsca, ze stron
  }
  return {Case::NOMINATIVE, Case::ACCUSATIVE, Case::GENITIVE, Case::LOCATIVE, Case::DATIVE, Case::INSTRUMENTAL};
}

NounForm noun_form(std::u32string_view word, std::u32string_view preposition) {
  // A known noun: the singular form its preposition makes likeliest, then the plural (w ramach fazy, not fazy)
  if (auto it = ordinal_nouns().find(std::u32string(word)); it != ordinal_nouns().end()) {
    for (bool plural : {false, true}) {
      for (Case c : preposition_cases(preposition)) {
        for (const NounForm& form : it->second) {
          if (form.grammatical_case == c && form.plural == plural) {
            return form;
          }
        }
      }
    }
    return it->second.front();
  }

  bool locative = kLocativePrepositions.contains(std::u32string(preposition));
  bool instrumental = preposition == U"z" || preposition == U"ze" || preposition == U"przed" || preposition == U"nad" ||
                      preposition == U"pod";

  const std::vector<std::pair<std::u32string_view, NounForm>> endings = {
      {U"ami", {Case::INSTRUMENTAL, Gender::MASCULINE, true}},
      {U"ach", {Case::LOCATIVE, Gender::MASCULINE, true}},
      {U"ych", {Case::GENITIVE, Gender::MASCULINE, true}},
      {U"ego", {Case::GENITIVE, Gender::MASCULINE}},
      {U"ej", {locative ? Case::LOCATIVE : Case::GENITIVE, Gender::FEMININE}},
      {U"im", {locative ? Case::LOCATIVE : Case::INSTRUMENTAL, Gender::MASCULINE}},
      {U"ów", {Case::GENITIVE, Gender::MASCULINE, true}},
      {U"iem", {Case::INSTRUMENTAL, Gender::MASCULINE}},
      {U"em", {Case::INSTRUMENTAL, Gender::MASCULINE}},
      {U"ym", {locative ? Case::LOCATIVE : Case::INSTRUMENTAL, Gender::MASCULINE}},
      {U"ą", {instrumental ? Case::INSTRUMENTAL : Case::ACCUSATIVE, Gender::FEMININE}},
      {U"ę", {Case::ACCUSATIVE, Gender::FEMININE}},
      {U"a", {Case::NOMINATIVE, Gender::FEMININE}},
      {U"i", {locative ? Case::LOCATIVE : Case::GENITIVE, Gender::FEMININE}},
      {U"y", {locative ? Case::LOCATIVE : Case::GENITIVE, Gender::FEMININE}},
      {U"u", {locative ? Case::LOCATIVE : Case::GENITIVE, Gender::MASCULINE}},
      {U"ie", {Case::LOCATIVE, Gender::MASCULINE}},
      {U"e", {Case::NOMINATIVE, Gender::NEUTER}},
      {U"o", {Case::NOMINATIVE, Gender::NEUTER}}};
  for (const auto& [ending, form] : endings) {
    if (word.ends_with(ending)) {
      return form;
    }
  }
  return {};
}

// The form, case and gender of a number from its context: an ordinal for years, days and headings.
Inflection inflection_of(const Context& context, uint64_t n, bool decimal, bool year_abbreviation = false,
                         bool grouped = false) {
  // 2.000 is no year: a year is never written with a group separator
  auto is_year = [grouped](uint64_t v, uint64_t from = 1000, uint64_t to = 2100) {
    return !grouped && is_year_value(v, from, to);
  };
  auto [before, next] = surroundings(context);
  std::u32string w1 = before.empty() ? U"" : before.back();
  std::u32string w2 = before.size() < 2 ? U"" : before[before.size() - 2];
  std::u32string w3 = before.size() < 3 ? U"" : before[before.size() - 3];
  std::u32string noun = year_abbreviation ? U"roku" : next; // 2020 r.
  // z 1831, 1848 i 1863 r.: each year of a list before "r." or "roku" is a year
  auto year_word = [](std::u32string_view w) { return w.size() == 4 && made_of(w, kDigits); };
  if (is_year(n) && noun != U"roku") {
    size_t i = 0;
    auto after = words_until(context.tail(), [&](const auto& window) {
      i = 0;
      while (i < window.size() && (year_word(stripped(window[i])) || stripped(window[i]).empty() ||
                                   kListConjunctions.contains(std::u32string(window[i])))) {
        i++;
      }
      return i + 6 <= window.size();
    });
    // The last year may be read already: 1863 r. (tysiąc osiemset sześćdziesiątego trzeciego roku)
    auto read_year = [&](size_t k) {
      for (size_t j = k; j < after.size() && j < k + 6; ++j) {
        std::u32string_view w = stripped(after[j]);
        if (w == U"roku" && j > k) {
          return true;
        }
        bool cardinal = w == U"tysiąc" || w == U"dwa" || w == U"tysiące" || w.ends_with(U"set") ||
                        w.ends_with(U"sta") || w == U"sto" || w == U"dwieście";
        if (!cardinal && !w.ends_with(U"ego") && !w.ends_with(U"ym")) {
          return false;
        }
      }
      return false;
    };
    if (i > 0 && i < after.size() && (after[i] == U"r." || stripped(after[i]) == U"roku" || read_year(i))) {
      noun = U"roku";
    }
  }

  // do lat 3, od lat 5: an age in the case of the preposition before "lat" (but z lat 1991-2020 are years)
  if (w1 == U"lat" && kPrepositionCases.contains(w2) && n < 100) {
    return {Form::CARDINAL, kPrepositionCases.at(w2)};
  }

  // lat 60 XX w., lat '80 i '90: a decade without its dot (an apostrophe alone is no word)
  std::vector<std::u32string> words;
  std::ranges::copy_if(before, std::back_inserter(words), [](const auto& w) { return !w.empty(); });
  size_t k = words.size();
  std::u32string decade = k >= 3 && kListConjunctions.contains(words[k - 1]) && made_of(words[k - 2], kDigits) ?
                              words[k - 3] :
                          k >= 1 ? words[k - 1] :
                                   U"";
  if (auto it = kDecadeWords.find(decade); it != kDecadeWords.end() && n % 10 == 0 && n >= 10 && n < 100 && !decimal) {
    return {Form::ORDINAL, it->second, Gender::MASCULINE, true};
  }

  // 1990-1994: the end of a range of years stays a cardinal, as its start (but od 2020 do 2022 reads ordinals)
  auto year = [](std::u32string_view w) { return w.size() == 4 && made_of(w, kDigits); };
  if (w1 == U"do" && year(w2) && is_year(n) && w3 != U"od" && noun != U"roku" && noun != U"r") {
    return {Form::CARDINAL, Case::NOMINATIVE};
  }

  // 1. Years, days and headings are ordinals
  // w roku 1995 roku: the second "roku" repeats the first
  bool locative = kLocativePrepositions.contains(w1) || (w1 == U"roku" && kLocativePrepositions.contains(w2));
  if ((noun == U"roku" || noun == U"rok" || noun == U"rokiem") && !decimal) {
    Case c = noun == U"rok"                                             ? Case::NOMINATIVE :
             noun == U"rokiem" || (year_abbreviation && w1 == U"przed") ? Case::INSTRUMENTAL :
             locative                                                   ? Case::LOCATIVE :
                                                                          Case::GENITIVE;
    return {Form::ORDINAL, c};
  }
  if (w1 == U"dnia") {
    return {Form::ORDINAL, Case::GENITIVE}; // z dnia 1.
  }
  if (auto hour = kHourWords.find(w1); hour != kHourWords.end() && n <= 24 && !decimal && !counted(noun)) {
    return {Form::ORDINAL, hour->second, Gender::FEMININE}; // o godzinie piętnastej
  }
  if ((w1 == U"między" || w1 == U"pomiędzy") && kHourWords.contains(w2) && n <= 24 && !decimal && !counted(noun)) {
    return {Form::ORDINAL, Case::INSTRUMENTAL, Gender::FEMININE}; // w godzinach między dziewiątą a jedenastą
  }
  if (w1 == U"o" && n <= 24 && !decimal && kTimesOfDay.contains(noun)) {
    return {Form::ORDINAL, Case::LOCATIVE, Gender::FEMININE}; // o 4 rano: o czwartej
  }
  // w (samym) roku 2016; but roku 76 pracowników counts
  if ((w1 == U"roku" || w1 == U"rok") && !counted(noun)) {
    bool w2_locative =
        kLocativePrepositions.contains(w2) || (w2.ends_with(U"ym") && kLocativePrepositions.contains(w3) && n >= 1000);
    return {Form::ORDINAL, w1 == U"rok" ? Case::NOMINATIVE : w2_locative ? Case::LOCATIVE : Case::GENITIVE};
  }
  // od pierwszego do piątego lipca: the first day of a range, before "do" and a day of a month
  // 23 i 24 sierpnia, 14, 15 września, z 17 na 18 sierpnia: the first of two days, too
  auto after = first_words(context.tail(), 3);
  std::u32string joiner = after.empty() ? U"" : strings::to_lower(stripped(after[0]));
  bool joined = joiner == U"do" || joiner == U"na" || kListConjunctions.contains(joiner) ||
                (joiner.empty() && context.tail().starts_with(U','));
  bool month_after_range =
      joined && after.size() >= 3 && made_of(stripped(after[1]), kDigits) &&
      std::ranges::find(kMonthsGenitive, strings::to_lower(stripped(after[2]))) != kMonthsGenitive.end();
  if ((std::ranges::find(kMonthsGenitive, noun) != kMonthsGenitive.end() || month_after_range) && n >= 1 && n <= 31) {
    // od pierwszego kwietnia, po pierwszym maja, przed dwudziestym czwartym grudnia, na szóstego grudnia, był
    // dwudziestego października; 11 listopada to Święto: a date opening its sentence before a copula is its subject
    bool subject = before.empty() && after.size() >= 2 && kCopulas.contains(strings::to_lower(stripped(after[1])));
    Case c = subject        ? Case::NOMINATIVE :
             w1 == U"po"    ? Case::LOCATIVE :
             w1 == U"przed" ? Case::INSTRUMENTAL :
                              Case::GENITIVE;
    return {Form::ORDINAL, c};
  }
  if (kMonthWords.contains(w1) && is_year(n)) {
    return {Form::ORDINAL, Case::GENITIVE};
  }
  // października 18, 2017: a day after its month, and the year after them
  auto written = last_words(context.head(), 2);
  auto month_at = [&](size_t back) {
    return written.size() >= back &&
           std::ranges::find(kMonthsGenitive, strings::to_lower(stripped(written[written.size() - back]))) !=
               kMonthsGenitive.end();
  };
  bool day_after_month = month_at(1) && n >= 1 && n <= 31 && context.tail().starts_with(U',');
  bool year_after_day =
      context.head().ends_with(U", ") && is_year(n) && month_at(2) && made_of(stripped(written.back()), kDigits);
  if (day_after_month || year_after_day) {
    return {Form::ORDINAL, Case::GENITIVE};
  }
  if (kPublicationPlaces.contains(w1) && is_year(n) && !counted(noun)) {
    return {Form::ORDINAL, Case::NOMINATIVE}; // Warszawa 1992, s. 98: a place and year of publication
  }
  // do końca sezonu 2009, przed sezonem 2009: a season named by its year, a cardinal, as in "w sezonie 2009"
  if (w1.starts_with(U"sezon") && is_year(n, 1900, 2100) && !decimal && !counted(noun)) {
    return {Form::CARDINAL, Case::NOMINATIVE};
  }
  // na jesień 2021!, lato 2019.: a year closing its sentence after a common noun names a season or a period (but not
  // wyniósł 1950.); after a capitalized name it is part of the name and stays a cardinal: Energy 2000., Euro 2020.,
  // and so does a year after a noun that "w" or "z" governs: w karnawale 2024?, z historii 2024?
  std::u32string last = written.empty() ? U"" : std::u32string(stripped(written.back()));
  bool verb = past_tense(last);
  std::u32string_view rest = context.tail();
  if (is_year(n, 1900, 2031) && !decimal && !w1.empty() && !last.empty() && unicode::isalpha(last.back()) &&
      !unicode::isupper(last[0]) && !verb && !kPrepositionCases.contains(w1) && !kCopulas.contains(w1) && w2 != U"w" &&
      w2 != U"we" && w2 != U"z" && w2 != U"ze" &&
      (rest.empty() ||
       (strings::contains(std::u32string_view(U".!?"), rest[0]) && (rest.size() == 1 || unicode::isspace(rest[1])))) &&
      !governed(before)) {
    return {Form::ORDINAL, Case::GENITIVE};
  }
  if ((w1 == U"w" || w1 == U"we") && is_year(n) && !genitive_plurals().contains(noun)) {
    return {Form::ORDINAL, Case::LOCATIVE};
  }
  if (auto it = kYearPrepositions.find(w1); it != kYearPrepositions.end() && is_year(n, 1900) && !counted(noun)) {
    return {Form::ORDINAL, it->second}; // od dwa tysiące dwudziestego do dwa tysiące dwudziestego drugiego
  }
  // art. 296 (artykuł dwieście dziewięćdziesiąty szósty), od równoleżnika 40° (czterdziestego stopnia): any number
  // names them; but a citation which goes on stays cardinal: art. 66 ust. 1, and so does a road chainage: w km 407
  std::u32string_view cited_tail = context.tail();
  auto cited_words = first_words(cited_tail.starts_with(U", ") ? cited_tail.substr(1) : cited_tail, 1);
  bool cited = (!cited_tail.empty() && !strings::contains(std::u32string_view(U" ),.;:"), cited_tail[0])) ||
               cited_tail.starts_with(U" §") ||
               (!cited_words.empty() && kCitationWords.contains(strings::to_lower(stripped(cited_words[0]))));
  bool numbered =
      (w1.starts_with(U"artyku") && !cited) || w1.starts_with(U"równoleżnik") || w1.starts_with(U"południk");
  if (((starts_with_any(w1, kOrdinalHeadings) && n < 100) || (numbered && !decimal)) && !counted(noun)) {
    NounForm heading = noun_form(w1, w2);
    return {Form::ORDINAL, heading.grammatical_case, heading.gender}; // w punkcie drugim, część druga
  }
  // w 4 lidze, na 6 kroku, 22 urodziny: before a form of a noun no count takes (a singular, or a noun with no
  // singular), a number is an ordinal agreeing with it, and before "ligi", which a count rarely takes (kolejce 4
  // ligi); but nr 4 turnieju is a label
  // 92 Dywizji: a capitalized name, even in a form a count also takes
  std::u32string written_next = context.after();
  bool name = !written_next.empty() && unicode::isupper(written_next[0]);
  if (auto it = ordinal_nouns().find(noun);
      it != ordinal_nouns().end() && n >= 2 && n < 1000 && !decimal && !w1.starts_with(kNumberStem) &&
      w1 != kNumberAbbreviation &&
      (name || noun == U"ligi" ||
       std::ranges::none_of(it->second, [](const NounForm& form) { return form.plural && !form.plural_only; }))) {
    NounForm form = noun_form(noun, w1);
    return {Form::ORDINAL, form.grammatical_case, form.gender, form.plural};
  }

  // 2. The case of a cardinal: from a preposition, a governing word or a number it continues
  Inflection result;
  if ((w1 == U"pod" || w1 == U"na") && kCallVerbs.contains(w2)) {
    result.grammatical_case = Case::NOMINATIVE; // zadzwoń pod sto dwanaście: a number to call
  } else if (auto it = kPrepositionCases.find(w1); it != kPrepositionCases.end()) {
    result.grammatical_case = it->second;
  } else if (auto complex = kComplexPrepositions.find(w1);
             complex != kComplexPrepositions.end() && complex->second == w2) {
    result.grammatical_case = Case::GENITIVE;
  } else if (auto governing = decimal || kCopulas.contains(noun) ? std::nullopt : governed(before)) {
    result.grammatical_case = *governing;
  } else if (auto earlier = enumerated(context)) {
    // Zginęło 7 cywilów, a 17: its count too, for a noun of men (but not a day: 24 sierpnia, 2013)
    // 2 chłopców i 3 dziewczynki, 1 kota i 2 psy: but a noun of men or of a living being makes only its own count
    // genitive, not one with a noun of its own
    Inflection first = inflection_of(*earlier, parse_value(earlier->text()).value_or(0), false);
    std::u32string earlier_noun = surroundings(*earlier).second;
    bool own_noun = noun.size() > 2 && !kVirileNouns.contains(noun) && !kPrepositionCases.contains(noun) &&
                    !past_tense(noun) &&
                    (kVirileNouns.contains(earlier_noun) || kAnimateGenitives.contains(earlier_noun));
    result.grammatical_case = first.form == Form::CARDINAL && !own_noun ?
                                  first.grammatical_case :
                                  inflection_of(*earlier, 0, false).grammatical_case;
  }

  // 3. The noun after it, as it agrees with the number, or with the end of the range it starts: 4-5 godzin agrees
  // with pięć, so cztery-pięć godzin
  std::u32string_view tail = context.tail();
  if (tail.size() > 1 && tail[0] == U'-' && unicode::isdigit(tail[1])) {
    size_t end = digits_end(tail, 1);
    n = parse_value(tail.substr(1, end - 1)).value_or(n);
    // w 80-95%: a locative, as w 10-15 proc.
    if ((w1 == U"w" || w1 == U"we") && result.grammatical_case == Case::ACCUSATIVE &&
        tail.substr(end).starts_with(U"%")) {
      result.grammatical_case = Case::LOCATIVE;
    }
  } else if ((w1 == U"w" || w1 == U"we") && result.grammatical_case == Case::ACCUSATIVE && tail.starts_with(U" do ")) {
    // The end may be read already: w 80-95% (do dziewięćdziesięciu pięciu procent)
    auto tail_words = first_words(tail.substr(4), 4);
    auto percent = std::ranges::find_if(tail_words, [](auto w) { return stripped(w) == U"procent"; });
    if (percent != tail_words.end() && percent - tail_words.begin() < 4 &&
        std::all_of(tail_words.begin(), percent,
                    [](auto w) { return made_of(w, U"abcdefghijklmnopqrstuwyząćęłńóśźż"); })) {
      result.grammatical_case = Case::LOCATIVE;
    }
  }
  bool few = n % 10 >= 2 && n % 10 <= 4 && (n % 100 < 12 || n % 100 > 14);
  bool nominative = result.grammatical_case == Case::NOMINATIVE || result.grammatical_case == Case::ACCUSATIVE;
  // na 2 równe części: the noun after an adjective; w 846 oficjalnych meczach: its case too
  bool adjective = noun.ends_with(U'e') || noun.ends_with(U"ych") || noun.ends_with(U"ich");
  std::u32string head_noun = adjective && after.size() >= 2 ? strings::to_lower(stripped(after[1])) : noun;
  std::u32string_view cased = noun.ends_with(U'e') ? noun : head_noun;
  if ((cased.ends_with(U"ami") || cased.ends_with(U"mi")) && cased.size() > 4) {
    result.grammatical_case = Case::INSTRUMENTAL;
  } else if (cased.ends_with(U"ach") && cased.size() > 4) {
    result.grammatical_case = Case::LOCATIVE;
  } else if (cased.ends_with(U"om") && cased.size() > 4 && !decimal) {
    result.grammatical_case = Case::DATIVE; // pomogliśmy czterem rodzinom
  } else if (nominative && n >= 2 && n % 1000 != 0 && kVirileNouns.contains(head_noun)) {
    result.grammatical_case = Case::GENITIVE; // piętnastu pracowników, but trzydzieści osiem milionów mieszkańców
  } else if (nominative && few && n < 1000 && !name && counted(noun) && !kSameInBothCases.contains(noun)) {
    result.grammatical_case = Case::GENITIVE; // trzech osób: the noun is genitive, so the number is too
  }

  // 1 miliarda zł, mam 1 kota: the genitive of a masculine noun in -a, as the noun says
  if (n == 1 && (kScaleGenitives.contains(noun) || kAnimateGenitives.contains(noun))) {
    result.grammatical_case = Case::GENITIVE;
  }
  // jedna godzina, jednej godziny, but jednego stopnia (a masculine genitive in -a); nr 1 na trawniku: but not a
  // preposition
  bool nominative_feminine = noun.ends_with(U'a') && noun.size() > 2 && !kPrepositionCases.contains(noun) &&
                             result.grammatical_case == Case::NOMINATIVE;
  bool genitive_feminine = (noun.ends_with(U'y') || noun.ends_with(U'i')) && result.grammatical_case == Case::GENITIVE;
  // mam 1 książkę: the accusative of a feminine noun
  bool accusative_feminine =
      noun.ends_with(U'ę') && noun.size() > 2 && !kNotFeminineInE.contains(noun) && !noun.ends_with(U"uję") &&
      (result.grammatical_case == Case::NOMINATIVE || result.grammatical_case == Case::ACCUSATIVE);
  if (((nominative_feminine || genitive_feminine || accusative_feminine) && n == 1) ||
      starts_with_any(head_noun, kFemininePlurals)) {
    result.gender = Gender::FEMININE;
    if (n == 1 && result.grammatical_case == Case::NOMINATIVE && noun.ends_with(U'ę')) {
      result.grammatical_case = Case::ACCUSATIVE; // mam 1 siostrę: jedną siostrę
    }
  } else if (noun == U"euro") {
    result.gender = Gender::NEUTER;
  }
  return result;
}

// The word governing a dot ordinal: the one before it, or before the first ordinal of "lat 50. i 60."
std::u32string ordinal_cue(const Context& context) {
  std::u32string w1 = context.before();
  auto head = last_words(context.head(), 2);
  if (kListConjunctions.contains(w1) && head.size() > 1) {
    std::u32string_view previous = head[head.size() - 2];
    if (previous.ends_with(U'.') && made_of(previous.substr(0, previous.size() - 1), kDigits)) {
      return context.before(3);
    }
  }
  return w1;
}

// The gender of a counted noun, for the number before it: dwie tony, dwa metry
Gender gender_of(const Noun& noun) {
  std::u32string_view nominative = noun.singular[index(Case::NOMINATIVE)];
  nominative = nominative.substr(0, nominative.find(U' ')); // stopień Celsjusza
  return nominative.ends_with(U'a') ? Gender::FEMININE : nominative == U"euro" ? Gender::NEUTER : Gender::MASCULINE;
}

// A decimal number in a case: dwa przecinek pięć, półtora, dwa i pół
std::u32string decimal(const Number& number, Case c, bool amount = false) {
  // 801.04, 4.0: a dotted code rather than a decimal (but 0.05 is a decimal, and so is 18.57 m)
  if (number.decimal_mark == U'.' && number.integer != U"0" && !amount &&
      (number.fraction.size() == 2 || number.fraction == U"0")) {
    uint64_t f = parse_value(number.fraction).value_or(0);
    return cardinal(value(number)) + U" " + (number.fraction[0] == U'0' ? digits(number.fraction) : cardinal(f));
  }

  bool zero = !number.integer.empty(); // .5 has no zero before its point
  if (number.integer == U"1" && number.fraction == U"5") {
    return U"półtora";
  }
  std::u32string head = zero ? cardinal(value(number), c) + U" " : U"";
  if (number.fraction == U"5" && value(number) > 0) {
    return head + U"i pół"; // dwa i pół, but zero przecinek pięć
  }
  if (number.fraction.size() > 3) {
    return head + U"przecinek " + digits(number.fraction); // dwa przecinek siedem jeden osiem dwa osiem
  }

  std::vector<std::u32string> words = {U"przecinek"};
  size_t zeros = number.fraction.find_first_not_of(U'0');
  words.insert(words.end(), std::min(zeros, number.fraction.size()), U"zero");
  if (zeros != std::u32string::npos) {
    words.push_back(cardinal(
        parse_value(number.fraction).value_or(0))); // its digits stay nominative: do trzydziestu pięciu przecinek jeden
  }
  return head + join(words);
}

// A number counting a noun, both in a case: pięćset dwadzieścia cztery kilometry
std::u32string amount(const Number& number, const Noun& noun, Case c) {
  std::u32string words;
  if (!number.fraction.empty()) {
    words = decimal(number, c, true);
  } else {
    auto n = parse_value(number.integer);
    words = !n || is_spoken_digits(number, 7) ? digits(number.integer) : cardinal(*n, c, gender_of(noun));
  }
  return words + U" " + form(noun, value(number), c, !number.fraction.empty());
}

bool is_zloty(std::u32string_view currency) {
  return currency == U"zł" || currency == U"PLN";
}

Cues cues_of(const Match& match) {
  const Context& context = match.context;
  Cues cues;

  switch (match.kind) {
    case Kind::DATE:
      cues.grammatical_case = kCopulas.contains(context.before()) ? Case::NOMINATIVE : Case::GENITIVE;
      return cues;

    case Kind::TIME: {
      // o osiemnastej trzydzieści: the hour is a feminine ordinal (godzina) in the case of the word before, or of the
      // word before the first time of "między 10:00 a 12:00"
      std::u32string w1 = context.before();
      std::u32string w2 = context.before(2);
      if (kConjunctions.contains(w1) && !w2.empty() && unicode::isdigit(w2.back()) &&
          (strings::contains(w2, U':') || strings::contains(w2, U'.'))) {
        w1 = context.before(3);
      }
      auto hour = kHourWords.find(w1);
      cues.grammatical_case = hour != kHourWords.end()                                      ? hour->second :
                              w1 == U"godzin"                                               ? Case::GENITIVE :
                              w1 == U"o" || w1 == U"po"                                     ? Case::LOCATIVE :
                              w1 == U"do" || w1 == U"od" || w1 == U"około" || w1 == U"koło" ? Case::GENITIVE :
                              w1 == U"przed" || w1 == U"między" || w1 == U"pomiędzy"        ? Case::INSTRUMENTAL :
                              w1 == U"na" || w1 == U"za"                                    ? Case::ACCUSATIVE :
                                                                                              Case::NOMINATIVE;
      return cues;
    }

    case Kind::ORDINAL: {
      // "29. sesji": an ordinal agreeing with the noun after it, the decade of "lat 70.", or a heading
      cues.form = Form::ORDINAL;
      std::u32string w1 = ordinal_cue(context);
      if (auto it = kDecadeWords.find(w1); it != kDecadeWords.end()) {
        cues.grammatical_case = it->second;
        cues.plural = true;
      } else if (starts_with_any(w1, kHeadings) && value(match.numbers[0]) < 100) {
        cues.grammatical_case = noun_form(w1, context.before(2)).grammatical_case; // Punkt 3., w punkcie 5.
      } else {
        // 21. najbardziej zakorkowanym: the word after an adverb of degree
        auto words = first_words(context.tail(), 3);
        size_t i = !words.empty() && kDegreeAdverbs.contains(strings::to_lower(stripped(words[0]))) ? 1 : 0;
        // 50. i 56. pozycję: the noun of the ordinal after
        if (words.size() > 2 && kListConjunctions.contains(strings::to_lower(words[0])) && words[1].ends_with(U'.') &&
            made_of(words[1].substr(0, words[1].size() - 1), kDigits)) {
          i = 2;
        }
        std::u32string word = words.size() > i ? strings::to_lower(stripped(words[i])) : U"";
        // na miejscu 884. w rankingu: with no noun after it, the ordinal agrees with the noun before it
        bool unnamed = word.empty() || kPrepositionCases.contains(word) || kConjunctions.contains(word);
        NounForm next =
            unnamed && ordinal_nouns().contains(w1) ? noun_form(w1, context.before(2)) : noun_form(word, w1);
        // został 11. kierowcą: an instrumental after a form of "zostać" or "być", in the gender of the verb
        std::u32string verb = kCopulas.contains(w1) || w1.starts_with(kBecomeStem) ? w1 : context.before(2);
        if (word.ends_with(U'ą') && (kCopulas.contains(verb) || verb.starts_with(kBecomeStem))) {
          next.grammatical_case = Case::INSTRUMENTAL;
          next.gender = verb.ends_with(U"ła") ? Gender::FEMININE :
                        verb.ends_with(U"ło") ? Gender::NEUTER :
                        verb.ends_with(U'ł')  ? Gender::MASCULINE :
                                                next.gender;
        }
        cues.grammatical_case = next.grammatical_case;
        cues.gender = next.gender;
        cues.plural = next.plural;
      }
      return cues;
    }

    case Kind::DIMENSION: {
      // numerem 3x38: a document number, where "x" stands for a slash
      std::u32string_view head = context.head();
      size_t digits = head.size();
      while (digits > 0 && unicode::isdigit(head[digits - 1])) {
        digits--;
      }
      size_t word_end = digits;
      while (word_end > 0 && unicode::isspace(head[word_end - 1])) {
        word_end--;
      }
      size_t word_begin = word_end;
      while (word_begin > 0 && unicode::isword(head[word_begin - 1])) {
        word_begin--;
      }
      std::u32string_view word = head.substr(word_begin, word_end - word_begin);
      cues.numbered =
          digits < head.size() && word_end < digits && (word.starts_with(kNumberStem) || word == kNumberAbbreviation);
      return cues;
    }

    default:
      break;
  }

  // A number: its own inflection (the start of a range for amounts), and the case of what it counts
  if (!match.numbers.empty()) {
    const Number& first = match.numbers.front();
    bool year_abbreviation = match.suffix == U"r.";
    static_cast<Inflection&>(cues) = first.fraction.empty() ?
                                         inflection_of(context, value(first), false, year_abbreviation, first.grouped) :
                                         inflection_of(context, 0, true, year_abbreviation);
    // do minus 0, do -0,5: zero after minus stays nominative (do minus zero)
    if (value(first) == 0 && context.before() == U"minus") {
      cues.grammatical_case = Case::NOMINATIVE;
    }

    const Number& last = match.numbers.back();
    bool grosze = match.kind == Kind::MONEY && match.scale.empty() && last.fraction.size() == 2 && is_zloty(match.unit);
    cues.amount_case = inflection_of(context, 0, !last.fraction.empty() && !grosze).grammatical_case;

    // w 10 m³, w 100 proc.: in an amount, locative; but w 10 min (within ten minutes) stays accusative
    std::u32string w1 = context.before();
    bool measure = match.kind == Kind::PERCENT || (match.kind == Kind::UNIT && !kTimeUnits.contains(match.unit));
    if ((w1 == U"w" || w1 == U"we") && measure && cues.amount_case == Case::ACCUSATIVE) {
      cues.amount_case = Case::LOCATIVE;
      // w 10-15 proc.: w dziesięciu do piętnastu procent, the start of the range too
      if (match.numbers.size() == 2 && cues.grammatical_case == Case::ACCUSATIVE) {
        cues.grammatical_case = Case::LOCATIVE;
      }
    }
  }
  return cues;
}

// lat 80.-90., latach 20. - 30.: a range of decades after a word for years. Its numbers are both decades.
// lat '90, w roku '89: two digits after an apostrophe, which the match takes in so it isn't left before the words
class ApostropheNumberPattern final : public Pattern {
public:
  ApostropheNumberPattern() : Pattern(Kind::NUMBER) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t end = position + 3;
    if (text[position] != U'\'' || (position > 0 && !unicode::isspace(text[position - 1])) ||
        digits_end(text, position + 1) != end ||
        (end < text.size() &&
         (unicode::isword(text[end]) || std::u32string_view(U"'-–/").find(text[end]) != std::u32string_view::npos))) {
      return std::nullopt;
    }
    // A quote, not a year: '99 Luftballons', liczba '12'
    size_t next = text.find(U'\'', end);
    if (next != std::u32string_view::npos && (next + 1 == text.size() || !unicode::isword(text[next + 1]))) {
      return std::nullopt;
    }
    return Match{.kind = Kind::NUMBER, .span = {position, end}, .numbers = {digits_at(text, position + 1)}};
  }
};

class DecadeRangePattern : public Pattern {
public:
  DecadeRangePattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U".,-") ||
        !kDecadeWords.contains(strings::to_lower(Context(text, {position, position}).before()))) {
      return std::nullopt;
    }
    size_t first = digits_end(text, position);
    if (first != position + 2 || first >= text.size() || text[first] != U'.') {
      return std::nullopt;
    }
    size_t dash = skip_space(text, first + 1);
    if (dash >= text.size() || (text[dash] != U'-' && text[dash] != U'–')) {
      return std::nullopt;
    }
    size_t second = skip_space(text, dash + 1), end = digits_end(text, second);
    if (end != second + 2 || end >= text.size() || text[end] != U'.') {
      return std::nullopt;
    }
    Number a = digits_at(text, position), b = digits_at(text, second);
    if (value(a) % 10 || value(b) % 10 || value(a) == 0 || value(b) == 0) {
      return std::nullopt;
    }
    // A dot closing both the decade and the sentence stays with the sentence; a century after it continues the
    // sentence (lat 80.-90. XX wieku)
    size_t next = skip_space(text, end + 1), roman = next;
    while (roman < text.size() && strings::contains(std::u32string_view(U"IVXLCDM"), text[roman])) {
      roman++;
    }
    bool century = roman > next && is_clear_after(text, roman);
    size_t span_end = is_sentence_end(text, end + 1, true) && !century ? end : end + 1;
    return Match{.kind = Kind::ORDINAL, .span = {position, span_end}, .numbers = {a, b}, .suffix = U"."};
  }
};

// z 10. Wojskowego Szpitala, 76. Rocznicy: a capitalized adjective, or a noun of kOrdinalNouns, after an ordinal
bool named_ordinal(std::u32string_view word) {
  std::u32string lower = strings::to_lower(word);
  return !word.empty() && unicode::isupper(word[0]) &&
         (ordinal_nouns().contains(lower) ||
          std::ranges::any_of(std::array{U"ego", U"ej", U"ym", U"im", U"ych", U"ich"},
                              [&](const char32_t* e) { return lower.ends_with(e); }));
}

// 76. Rocznicy: an ordinal before a capitalized word of a name, its dot no sentence's end
class NamedOrdinalPattern : public Pattern {
public:
  NamedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || dot == position || dot + 2 >= text.size() || text[dot] != U'.' ||
        text[dot + 1] != U' ') {
      return std::nullopt;
    }
    auto words = words_of(text.substr(dot + 2, 40));
    if (words.empty() || !named_ordinal(stripped(words[0]))) {
      return std::nullopt;
    }
    return Match{
        .kind = Kind::ORDINAL, .span = {position, dot + 1}, .numbers = {digits_at(text, position)}, .suffix = U"."};
  }
};

// 22 - letni, 10- latka: a compound of a number written with a spaced hyphen, before a stem of kCompoundStems
class SpacedCompoundPattern : public Pattern {
public:
  SpacedCompoundPattern() : Pattern(Kind::COMPOUND) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t end = digits_end(text, position);
    size_t hyphen = skip_space(text, end);
    if (!is_clear_before(text, position, U".,-") || end == position || hyphen >= text.size() || text[hyphen] != U'-') {
      return std::nullopt;
    }
    size_t word = skip_space(text, hyphen + 1);
    if (word == hyphen + 1 && hyphen == end) {
      return std::nullopt; // 22-letni is a compound of its own
    }
    size_t word_end = word;
    while (word_end < text.size() && unicode::isalpha(text[word_end])) {
      word_end++;
    }
    std::u32string_view suffix = text.substr(word, word_end - word);
    if (!starts_with_any(suffix, kCompoundStems)) {
      return std::nullopt;
    }
    return Match{
        .kind = Kind::COMPOUND, .span = {position, word_end}, .numbers = {digits_at(text, position)}, .suffix = suffix};
  }
};

// klasy I–III, w I-III kw.: a range of two Roman numerals
class RomanRangePattern : public Pattern {
public:
  RomanRangePattern() : Pattern(Kind::ROMAN) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!is_clear_before(text, position, U"'.-/")) {
      return std::nullopt;
    }
    auto numeral_at = [&](size_t at) -> std::optional<Number> {
      size_t end = at;
      while (end < text.size() && strings::contains(std::u32string_view(U"IVXLCDM"), text[end])) {
        end++;
      }
      std::u32string_view numeral = text.substr(at, end - at);
      auto value = roman_value(numeral);
      if (!value || (numeral.size() == 1 && numeral != U"I" && numeral != U"V" && numeral != U"X")) {
        return std::nullopt;
      }
      return Number{.span = {at, end}, .integer = to_digits(*value)};
    };
    auto from = numeral_at(position);
    if (!from) {
      return std::nullopt;
    }
    size_t dash = skip_space(text, from->span.end);
    if (dash >= text.size() || (text[dash] != U'-' && text[dash] != U'–')) {
      return std::nullopt;
    }
    auto to = numeral_at(skip_space(text, dash + 1));
    if (!to || !is_clear_after(text, to->span.end) || value(*to) <= value(*from)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::ROMAN, .span = {position, to->span.end}, .numbers = {*from, *to}};
  }
};

// 1/2 kg, 3/4 l: a fraction of a unit, read with the unit's genitive (pół kilograma, trzy czwarte litra)
class FractionUnitPattern : public Pattern {
public:
  FractionUnitPattern() : Pattern(Kind::FRACTION), units_(keys_of(kUnits)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t slash = digits_end(text, position);
    if (!is_clear_before(text, position, U".,/") || slash == position || slash >= text.size() || text[slash] != U'/') {
      return std::nullopt;
    }
    size_t end = digits_end(text, slash + 1);
    if (end == slash + 1) {
      return std::nullopt;
    }
    size_t unit = skip_space(text, end);
    for (auto key : keys_at(text, unit, units_)) {
      if (is_clear_after(text, unit + key.size())) {
        return Match{.kind = Kind::FRACTION,
                     .span = {position, unit + key.size()},
                     .numbers = {digits_at(text, position), digits_at(text, slash + 1)},
                     .unit = key,
                     .separator = U'/'};
      }
    }
    return std::nullopt;
  }

private:
  Keys units_;
};

// 04.02., 23.07-22.08, (2.01), 29.06: a day and a month of two digits (the day of one before a padded month),
// without a year: before a closing dot, as a range of two such dates (its numbers are then both days and months), in
// parentheses, or with a two-digit day and a zero-padded month
class YearlessDatePattern : public Pattern {
public:
  YearlessDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    // o godzinie 12.02: a time
    if (!is_clear_before(text, position, U".,-/") ||
        kHourWords.contains(strings::to_lower(Context(text, {position, position}).before()))) {
      return std::nullopt;
    }
    auto date_at = [&](size_t at) -> std::optional<std::pair<Number, Number>> {
      size_t dot = digits_end(text, at);
      if (dot == at || dot > at + 2 || dot + 3 > text.size() || text[dot] != U'.' ||
          digits_end(text, dot + 1) != dot + 3) {
        return std::nullopt;
      }
      Number day = digits_at(text, at), month = digits_at(text, dot + 1);
      bool padded = day.integer.size() == 2 || month.integer[0] == U'0'; // 4.02, but not the version 1.10
      if (value(day) < 1 || value(day) > 31 || value(month) < 1 || value(month) > 12 || !padded) {
        return std::nullopt;
      }
      return std::pair{day, month};
    };
    auto first = date_at(position);
    if (!first) {
      return std::nullopt;
    }
    size_t end = first->second.span.end;
    // o 17.05, od 8.05 do 17.05 (godz.): a time, unless a year follows (o 17.05 2020)
    Context around(text, {position, end});
    std::u32string cue = strings::to_lower(around.before()), next = around.after();
    bool year = next.size() == 4 && std::ranges::all_of(next, unicode::isdigit);
    if (value(first->first) <= 24 && !year &&
        (kClockWords.contains(cue) || ((cue == U"od" || cue == U"do") && mentions(around, kHourStems)))) {
      return std::nullopt;
    }
    // 23.07-22.08: a range
    if (end < text.size() && text[end] == U'-') {
      if (auto second = date_at(end + 1); second && is_clear_after(text, second->second.span.end) &&
                                          !is_digit_after(text, second->second.span.end, U".")) {
        return Match{.kind = Kind::DATE,
                     .span = {position, second->second.span.end},
                     .numbers = {first->first, first->second, second->first, second->second},
                     .separator = U'-'};
      }
      return std::nullopt;
    }
    // 04.02.: a closing dot, not followed by a year
    if (end < text.size() && text[end] == U'.' && !is_digit_after(text, end + 1) && is_clear_after(text, end + 1)) {
      size_t span_end = is_sentence_end(text, end + 1, true) ? end : end + 1;
      return Match{.kind = Kind::DATE,
                   .span = {position, span_end},
                   .numbers = {first->first, first->second},
                   .separator = U'.'};
    }
    // (21.11), 29.06
    bool parenthesized = position > 0 && text[position - 1] == U'(' && end < text.size() && text[end] == U')';
    bool padded = first->first.integer.size() == 2 && first->second.integer[0] == U'0';
    if ((parenthesized || padded) && is_clear_after(text, end) && !is_digit_after(text, end, U".,")) {
      return Match{
          .kind = Kind::DATE, .span = {position, end}, .numbers = {first->first, first->second}, .separator = U'.'};
    }
    return std::nullopt;
  }
};

// Jean18 listopada, 17stycznia, 24maja 2018: a day glued to the letters before it or to its month, the month in the
// genitive, and the year if written
class GluedDatePattern : public Pattern {
public:
  GluedDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t day_end = digits_end(text, position);
    if (day_end == position || day_end > position + 2 || (position > 0 && unicode::isdigit(text[position - 1]))) {
      return std::nullopt;
    }
    size_t month = skip_space(text, day_end);
    bool glued = (position > 0 && unicode::isalpha(text[position - 1])) || month == day_end;
    auto name = std::ranges::find_if(kMonthsGenitive, [&](auto m) {
      return text.substr(month).starts_with(m) && is_clear_after(text, month + m.size());
    });
    Number day = digits_at(text, position);
    if (!glued || name == kMonthsGenitive.end() || value(day) < 1 || value(day) > 31) {
      return std::nullopt;
    }
    size_t month_end = month + name->size();
    Match date{.kind = Kind::DATE,
               .span = {position, month_end},
               .numbers = {day, {.integer = to_digits(static_cast<uint64_t>(name - kMonthsGenitive.begin()) + 1)}},
               .separator = U' '};
    if (size_t year = skip_space(text, month_end);
        year > month_end && digits_end(text, year) == year + 4 && is_clear_after(text, year + 4)) {
      date.numbers.push_back(digits_at(text, year));
      date.span.end = year + 4;
    }
    return date;
  }
};

// Lipca'80, Grudnia '70: a month before a year of two digits after an apostrophe (lipca tysiąc dziewięćset
// osiemdziesiątego), the apostrophe included
class MonthYearPattern : public Pattern {
public:
  MonthYearPattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (position > 0 && unicode::isalpha(text[position - 1])) {
      return std::nullopt;
    }
    auto name = std::ranges::find_if(kMonthsGenitive,
                                     [&](auto m) { return strings::to_lower(text.substr(position, m.size())) == m; });
    if (name == kMonthsGenitive.end()) {
      return std::nullopt;
    }
    size_t year = position + name->size() + 1;
    if (year < text.size() && text[year - 1] == U' ') {
      year++;
    }
    if (year >= text.size() || text[year - 1] != U'\'' || digits_end(text, year) != year + 2 ||
        !is_clear_after(text, year + 2)) {
      return std::nullopt;
    }
    return Match{.kind = Kind::DATE,
                 .span = {position, year + 2},
                 .numbers = {{.integer = to_digits(static_cast<uint64_t>(name - kMonthsGenitive.begin()) + 1)},
                             digits_at(text, year)},
                 .separator = U'\''};
  }
};

// 10^-6, 2^10: the power of a number (only the caret and the exponent are matched), as a difference, which is matched
// before the sign of -6
class PowerPattern : public Pattern {
public:
  PowerPattern() : Pattern(Kind::DIFFERENCE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t digits = position + 1 < text.size() && text[position + 1] == U'-' ? position + 2 : position + 1;
    if (position == 0 || text[position] != U'^' || !unicode::isdigit(text[position - 1]) ||
        !is_digit_after(text, digits)) {
      return std::nullopt;
    }
    Number exponent = digits_at(text, digits);
    if (!is_clear_after(text, exponent.span.end)) {
      return std::nullopt;
    }
    return Match{
        .kind = Kind::DIFFERENCE, .span = {position, exponent.span.end}, .numbers = {exponent}, .separator = U'^'};
  }
};

// 1:17,66, 0:58,1: a race time of minutes, seconds and their decimal fraction (a score has no fraction)
class RaceTimePattern : public Pattern {
public:
  RaceTimePattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t colon = digits_end(text, position);
    if (!is_clear_before(text, position, U".,:") || colon == position || colon > position + 2 ||
        colon + 4 >= text.size() || text[colon] != U':' || digits_end(text, colon + 1) != colon + 3 ||
        text[colon + 3] != U',') {
      return std::nullopt;
    }
    size_t end = digits_end(text, colon + 4);
    Number seconds = digits_at(text, colon + 1);
    if (end == colon + 4 || end > colon + 7 || !is_clear_after(text, end) || is_digit_after(text, end, U".,:") ||
        value(seconds) > 59) {
      return std::nullopt;
    }
    seconds.span.end = end;
    seconds.fraction = std::u32string(text.substr(colon + 4, end - colon - 4));
    seconds.decimal_mark = U',';
    return Match{.kind = Kind::TIME,
                 .span = {position, end},
                 .numbers = {digits_at(text, position), seconds},
                 .separator = U','};
  }
};

// 5.VI, 5.VI.2024: a date with its month in Roman numerals
class RomanDatePattern : public Pattern {
public:
  RomanDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t day_end = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || day_end == position || day_end > position + 2 ||
        day_end >= text.size() || (text[day_end] != U'.' && text[day_end] != U' ')) {
      return std::nullopt;
    }
    size_t month = day_end + 1; // 5.VI, or 15 X
    size_t month_end = month;
    while (month_end < text.size() && strings::contains(std::u32string_view(U"IVX"), text[month_end])) {
      month_end++;
    }
    auto month_value = roman_value(text.substr(month, month_end - month));
    uint64_t day = value(digits_at(text, position));
    if (!month_value || *month_value > 12 || day < 1 || day > 31) {
      return std::nullopt;
    }
    // 15 X: after a space, not V or I alone (12 V is volts), nor an edition (15 X wyd.)
    std::u32string_view numeral = text.substr(month, month_end - month);
    if (text[day_end] == U' ' && (numeral == U"V" || numeral == U"I" || text.substr(month_end).starts_with(U" wyd"))) {
      return std::nullopt;
    }

    Match date{.kind = Kind::DATE,
               .numbers = {digits_at(text, position), {.span = {month, month_end}, .integer = to_digits(*month_value)}},
               .separator = U'.'};
    // With a year first (5.VI.2024), then without it (5.VI)
    if (month_end + 5 <= text.size() && text[month_end] == U'.' && digits_end(text, month_end + 1) == month_end + 5 &&
        is_clear_after(text, month_end + 5)) {
      date.numbers.push_back(digits_at(text, month_end + 1));
      date.span = {position, month_end + 5};
      return date;
    }
    if (!is_clear_after(text, month_end) || is_digit_after(text, month_end, U".")) {
      return std::nullopt;
    }
    date.span = {position, month_end};
    return date;
  }
};

// Grudnia '70, Lipca'80, w roku '00: a year of two digits after an apostrophe, read in full when the words before it
// make it a year (tysiąc dziewięćset siedemdziesiątego)
std::optional<std::u32string> apostrophe_year(const Number& number, const Match& match) {
  std::u32string_view head = match.context.head();
  // The apostrophe is in the match (lat '89), or glued before it (Lipca'80)
  size_t glued = head.ends_with(U'\'') ? 1 : 0;
  if (match.kind != Kind::NUMBER || match.numbers.size() != 1 || number.integer.size() != 2 ||
      !number.fraction.empty() || (glued == 0 && !match.context.text().starts_with(U'\'')) ||
      inflection_of(match.context, value(number), false).plural) {
    return std::nullopt; // lat '80 i '90: decades
  }
  uint64_t year = value(number) + (value(number) <= 30 ? 2000 : 1900);
  Span span = match.context.span();
  std::u32string_view text(head.data(), head.size() + match.context.text().size() + match.context.tail().size());
  Inflection inflection = inflection_of(Context(text, {span.begin - glued, span.end}), year, false);
  if (inflection.form != Form::ORDINAL) {
    return std::nullopt;
  }
  return ordinal(year, inflection.grammatical_case, inflection.gender);
}

// A number in the inflection its cues give it
std::u32string number_words(const Number& number, const Match& match) {
  if (auto year = apostrophe_year(number, match)) {
    return *year;
  }
  Cues cues = cues_of(match);
  if (!number.fraction.empty()) {
    return decimal(number, cues.grammatical_case);
  }

  auto n = parse_value(number.integer);
  // km 409+013: the metres of a road chainage drop their leading zeros (trzynaście), but 0+000 reads zero zero zero.
  // Earlier steps have written its words already: kilometra 409 plus 013
  auto written = last_words(match.context.head(), 3);
  size_t count = written.size();
  bool chainage = count > 2 && written[count - 1] == U"plus" && made_of(written[count - 2], kDigits) &&
                  written[count - 3].starts_with(U"kilometr");
  if (!n || (is_spoken_digits(number, 7) && !(chainage && *n > 0))) {
    return digits(number.integer);
  }
  if (cues.form == Form::ORDINAL) {
    return ordinal(*n, cues.grammatical_case, cues.gender, cues.plural);
  }
  return cardinal(*n, cues.grammatical_case, cues.gender);
}

// --------------------
// ----- Language -----
// --------------------

/**
 * Polish numbers inflect for case and gender, so most readings first find the case a number takes:
 * from the preposition before it (od pięciu), the noun after it (z trzema kolegami), a governing noun or verb
 * (od kwoty trzystu tysięcy), or the year and date patterns which make it an ordinal (w 1985 roku).
 */
class Polish final : public PatternLanguage {
public:
  Polish()
      : PatternLanguage({.characters = &kCharacters, .terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<SecondsPattern>());
    add_pattern(std::make_unique<YearlessDatePattern>());
    add_pattern(std::make_unique<GluedDatePattern>());
    add_pattern(std::make_unique<MonthYearPattern>());
    add_pattern(std::make_unique<RomanDatePattern>());
    add_pattern(std::make_unique<RaceTimePattern>());
    add_pattern(std::make_unique<PowerPattern>());
    add_pattern(std::make_unique<FractionUnitPattern>());
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{.cues = kPrimeCues, .heights = kHeightCues}));
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<DecadeRangePattern>());
    add_pattern(std::make_unique<ApostropheNumberPattern>());
    add_pattern(std::make_unique<SpacedCompoundPattern>());
    add_pattern(std::make_unique<NamedOrdinalPattern>());
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>(true, true));
    add_pattern(std::make_unique<SuffixPattern>(Kind::NUMBER, kYearSuffixes, kYearFormat));
    add_pattern(std::make_unique<RomanRangePattern>());
    add_pattern(std::make_unique<RomanPattern>(false, kCenturyAbbreviations));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // na wysokości 800-890 m: od ośmiuset do ośmiuset dziewięćdziesięciu metrów, the start of a range (whose "do"
    // the range has already written)
    bool from = kRangeNouns.contains(match.context.before()) && match.context.tail().starts_with(U" do ");
    return (from ? U"od " : U"") + number_words(number, match);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 6);
    return n ? cardinal(*n) : digits(text);
  }

  std::u32string month_before_year(uint64_t month) const override { return std::u32string(kMonths[month - 1]); }

  std::optional<std::u32string> read_date(const Match& match) const override {
    if (match.separator == U'\'') { // Lipca'80: '30 and earlier are 20xx
      uint64_t year = value(match.numbers[1]);
      return std::u32string(kMonthsGenitive[value(match.numbers[0]) - 1]) + U" " +
             ordinal(year + (year <= 30 ? 2000 : 1900), Case::GENITIVE);
    }
    // 23.07-22.08: dwudziestego trzeciego lipca do dwudziestego drugiego sierpnia
    if (match.numbers.size() == 4) {
      return ordinal(value(match.numbers[0]), cues_of(match).grammatical_case) + U" " +
             std::u32string(kMonthsGenitive[value(match.numbers[1]) - 1]) + U" do " +
             ordinal(value(match.numbers[2]), Case::GENITIVE) + U" " +
             std::u32string(kMonthsGenitive[value(match.numbers[3]) - 1]);
    }
    std::vector<std::u32string> words = {ordinal(value(match.numbers[0]), cues_of(match).grammatical_case),
                                         std::u32string(kMonthsGenitive[value(match.numbers[1]) - 1])};
    if (match.numbers.size() == 3) { // 5.VI has no year
      words.push_back(ordinal(value(match.numbers[2]), Case::GENITIVE));
    }
    if (!match.suffix.empty()) {
      words.push_back(U"roku");
    }
    return join(words);
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 600 123 456 is a count, unless a leading zero or a word says it is a phone number: 0800 123 456, numer, tel.,
    // zadzwoń pod; or it is a mobile one, from 5 to 8: 600 123 456
    std::u32string w1 = match.context.before();
    bool called = (w1 == U"pod" || w1 == U"na") && kCallVerbs.contains(match.context.before(2));
    if (match.kind == Kind::PHONE && match.separator == U' ' && !match.text.starts_with(U'0') &&
        !kPhoneWords.contains(w1) && !called && (!is_national_phone(match, U"5678") || next_to_amount(match))) {
      return std::nullopt;
    }
    // 31-123 Kraków: a postal code only before a capitalized town or after "kod"; else a range (20-300 zł)
    std::u32string town = match.context.after();
    bool postal = (!town.empty() && unicode::isupper(town[0])) || w1 == U"kod" || w1 == U"pocztowy";
    if (match.numbers.size() == 2 && match.numbers[0].integer.size() == 2 && !postal) {
      return std::nullopt;
    }

    // In groups: sześćset sto dwadzieścia trzy, a leading zero apart (020: zero dwadzieścia, 00: zero zero); a
    // longer one digit by digit
    std::vector<std::u32string> words;
    for (const auto& group : match.numbers) {
      std::u32string_view g = group.integer;
      if (g.size() > 3) {
        words.push_back(digits(g));
        continue;
      }
      size_t zeros = std::min(g.find_first_not_of(U'0'), g.size());
      words.insert(words.end(), zeros, U"zero");
      if (zeros < g.size()) {
        words.push_back(cardinal(parse_value(g.substr(zeros)).value_or(0)));
      }
    }
    return join(words);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    // 1:30:45: hours, minutes and seconds, as a time with primes reads them
    if (match.numbers.size() == 3) {
      Match duration = match;
      duration.unit = U"h";
      return read_primes(duration);
    }
    // 1:17,66: jedna minuta siedemnaście przecinek sześćdziesiąt sześć sekundy
    if (match.separator == U',') {
      std::u32string seconds = amount(match.numbers[1], kUnits.at(U"s"), Case::NOMINATIVE);
      return value(match.numbers[0]) == 0 ?
                 seconds :
                 amount(match.numbers[0], kUnits.at(U"min"), Case::NOMINATIVE) + U" " + seconds;
    }
    const auto& minutes = match.numbers[1].integer;
    bool round = minutes == U"00" || minutes == U"15" || minutes == U"30" || minutes == U"45";
    bool decimal = match.separator == U'.' && !round && !kTimeWords.contains(match.context.before());
    // prowadzenie 20:16: a score, read by its own pattern; but o 20:16, mecz (poniedziałek, 18:00)
    bool score = match.separator == U':' && match.suffix.empty() && minutes != U"00" &&
                 !kTimeWords.contains(match.context.before()) && mentions(match.context, kSportWords);
    if (!fits_clock(match) || decimal || score) {
      return std::nullopt;
    }

    // 8:00 do 16:30, as read_range writes 8:00-16:30: od ósmej do szesnastej trzydzieści
    Case c = cues_of(match).grammatical_case;
    std::u32string_view tail = match.context.tail();
    size_t mark = digits_end(tail, 4);
    bool start = tail.starts_with(U" do ") && mark > 4 && mark <= 6 && mark < tail.size() &&
                 (tail[mark] == U':' || tail[mark] == U'.') && is_digit_after(tail, mark + 1) &&
                 !kPrepositionCases.contains(match.context.before()) && match.context.before(2) != U"od";
    std::u32string hours =
        (start ? U"od " : U"") + ordinal(value(match.numbers[0]), start ? Case::GENITIVE : c, Gender::FEMININE);
    if (value(match.numbers[1]) == 0) {
      return hours;
    }
    return hours + U" " + (minutes[0] == U'0' ? digits(minutes) : cardinal(value(match.numbers[1])));
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    // klasy I–III: a range, both ends agreeing with the noun
    bool range = match.numbers.size() == 2;
    auto first = roman_ordinal(value(match.numbers[0]), match, range);
    if (!range || !first) {
      return first;
    }
    auto second = roman_ordinal(value(match.numbers[1]), match, true);
    return second ? std::optional(*first + U"-" + *second) : std::nullopt;
  }

private:
  // A Roman numeral as an ordinal; one of several (a range, or a list) agrees with a plural noun in the singular:
  // Rozdziały II, IV i VI (drugi, czwarty i szósty)
  std::optional<std::u32string> roman_ordinal(uint64_t n, const Match& match, bool range) const {
    if (kRomanModels.contains(match.context.before())) {
      return cardinal(n); // Mark II: dwa
    }
    // w XX czy XXI wieku, Rozdziały II, IV i VI: a numeral of a list takes the word before the first (lowercased: xix)
    auto numeral = [](const std::u32string& w) { return !w.empty() && made_of(w, U"ivxlcdm-–"); };
    size_t k = 1;
    while (k < 8 && (numeral(match.context.before(k)) ||
                     (kConjunctions.contains(match.context.before(k)) && numeral(match.context.before(k + 1))))) {
      k++;
    }
    std::u32string previous = match.context.before(k);
    auto bare = [](auto w) { return !stripped(w).empty(); };
    auto after =
        words_until(match.context.tail(), [&](const auto& window) { return std::ranges::any_of(window, bare); });
    auto word = std::ranges::find_if(after, bare);
    bool several = range || k > 1 || (word != after.end() && roman_value(stripped(*word)));

    // XIX w.: dziewiętnastego wieku, w dziewiętnastym wieku; opening its sentence or clause, osiemnasty wiek
    std::u32string next = strings::to_lower(match.context.after());
    bool century_after = kConjunctions.contains(next) && roman_value(match.context.after(2)) &&
                         match.context.tail().find(U" w.") != std::u32string_view::npos &&
                         strings::to_lower(match.context.after(3)) == U"w";
    if (match.suffix == U"w." || century_after) {
      if (previous.empty()) {
        return ordinal(n, Case::NOMINATIVE) + (century_after ? U"" : U" wiek");
      }
      Case c = kLocativePrepositions.contains(previous) ? Case::LOCATIVE : Case::GENITIVE;
      return ordinal(n, c) + (century_after ? U"" : U" wieku"); // XIX i XX w.: the noun once, after the second
    }

    // Jan Paweł drugi, Jana Pawła drugiego, Elżbiety drugiej: the case of the name
    static const auto names = [] {
      std::vector<std::tuple<std::u32string, Case, Gender>> forms;
      for (const auto& [line, gender] : kRegnalNames) {
        auto words = strings::split(line, U' ');
        for (size_t c = 0; c < words.size(); ++c) {
          forms.emplace_back(std::u32string(words[c]), static_cast<Case>(c), gender);
        }
      }
      return forms;
    }();
    static const RomanCues name_cues = [] {
      RomanCues cues;
      for (const auto& [form, c, gender] : names) {
        cues.names.insert(form);
      }
      return cues;
    }();
    if (roman_role(match, name_cues)) {
      for (const auto& [form, c, gender] : names) {
        if (form == previous) {
          return ordinal(n, c, gender);
        }
      }
    }

    // XXI wieku, II wojna, w II połowie; rozdział czwarty, w rozdziale czwartym: agreeing with its noun, after it first
    auto gender_of = [](std::u32string_view noun) -> std::optional<Gender> {
      for (const auto& [form, gender] : kRomanNouns) {
        bool prefix = form.ends_with(U'-');
        if (prefix ? noun.starts_with(form.substr(0, form.size() - 1)) : noun == form) {
          return gender;
        }
      }
      return std::nullopt;
    };
    // A locative in -e after its preposition (w rozdziale, na piętrze), and the -ej of an adjective noun (Rzeczypospolitej)
    auto form_of = [](std::u32string_view noun, const std::u32string& preposition) {
      NounForm form = noun_form(noun, preposition);
      bool locative = kLocativePrepositions.contains(preposition);
      if (noun.ends_with(U"ej")) { // II Rzeczypospolitej
        form.grammatical_case = locative ? Case::LOCATIVE : Case::GENITIVE;
      } else if (form.grammatical_case == Case::NOMINATIVE && noun.ends_with(U'e') && locative) {
        form.grammatical_case = Case::LOCATIVE;
      }
      return form;
    };
    // XIX i XX wieku: the first of two numerals shares the noun of the second; XIX Ogólnopolskiego Festiwalu: the
    // noun after an adjective
    size_t a = kConjunctions.contains(next) && roman_value(match.context.after(2)) ? 3 : 1;
    next = strings::to_lower(match.context.after(a));
    if (!gender_of(next) && std::ranges::any_of(std::array{U"ego", U"ej", U"ym", U"im", U"ych", U"ich"},
                                                [&](const char32_t* e) { return next.ends_with(e); })) {
      next = strings::to_lower(match.context.after(a + 1));
    }
    if (auto gender = gender_of(next)) {
      NounForm noun = form_of(next, previous);
      return ordinal(n, noun.grammatical_case, *gender, noun.plural && !several);
    }
    std::u32string_view head = match.context.head();
    size_t last = head.size();
    while (last > 0 && unicode::isspace(head[last - 1])) {
      last--;
    }
    if (auto gender = gender_of(previous); gender && (k > 1 || (last > 0 && unicode::isalpha(head[last - 1])))) {
      NounForm noun = form_of(previous, match.context.before(k + 1));
      return ordinal(n, noun.grammatical_case, *gender, noun.plural && !several);
    }
    return std::nullopt;
  }

public:
  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // An ordinal agrees with the noun after it: "29. sesji", but "Punkt 3. Dalej" ends a sentence
    std::u32string w1 = ordinal_cue(match.context);
    auto words = first_words(match.context.tail(), 1);
    std::u32string_view next = words.empty() ? U"" : stripped(words[0]);
    bool heading = starts_with_any(w1, kHeadings) && value(match.numbers[0]) < 100;
    // lat 70.: a decade; but "do lat 3." counts years (do lat trzech)
    uint64_t n = value(match.numbers[0]);
    bool decade = kDecadeWords.contains(w1) && n % 10 == 0 && n >= 10 && n < 100;
    if (kDecadeWords.contains(w1) && !decade) {
      return std::nullopt;
    }
    if (!decade && !heading && !named_ordinal(next) && (next.empty() || !unicode::islower(next[0]))) {
      return std::nullopt;
    }

    Cues cues = cues_of(match);
    std::u32string reading = ordinal(n, cues.grammatical_case, cues.gender, cues.plural);
    if (match.numbers.size() == 2) {
      reading += U"-" + ordinal(value(match.numbers[1]), cues.grammatical_case, cues.gender, cues.plural); // 80.-90.
    }
    return reading;
  }

  std::optional<std::u32string> read_compound(const Match& match) const override {
    const Number& number = match.numbers[0];
    if (!number.fraction.empty()) {
      return read_number(number, match) + U"-" + std::u32string(match.suffix);
    }

    // lat 70-tych: siedemdziesiątych - the first gender and case taking the ending of the suffix
    if (auto it = kOrdinalSuffixes.find(std::u32string(match.suffix)); it != kOrdinalSuffixes.end()) {
      for (size_t g = 0; g < kAdjectiveEndings.size(); ++g) {
        for (size_t c = 0; c < kAdjectiveEndings[g].size(); ++c) {
          if (kAdjectiveEndings[g][c] == it->second) {
            Gender gender = g == 3 ? Gender::MASCULINE : static_cast<Gender>(g);
            return ordinal(value(number), static_cast<Case>(c), gender, g == 3);
          }
        }
      }
    }

    // 45-metrowe: czterdziestopięciometrowe
    return combining(value(number)) + std::u32string(match.suffix);
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    if (match.suffix != U"r.") {
      return read_number(match.numbers[0], match);
    }
    // przed 1999 r.: przed tysiąc dziewięćset dziewięćdziesiątym dziewiątym rokiem
    bool instrumental = cues_of(match).grammatical_case == Case::INSTRUMENTAL;
    return read_number(match.numbers[0], match) + (instrumental ? U" rokiem" : U" roku");
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    const Noun& currency = kCurrencies.at(std::u32string(match.unit));
    Case c = amount_case(match);
    if (!match.scale.empty()) {
      // $80 miliardów dolarów: the currency named again after the scale is said once
      std::u32string named = currency.plural[index(Case::GENITIVE)];
      bool again = strings::to_lower(match.context.after()) == named;
      return amount(number, kScales.at(std::u32string(match.scale)), c) + (again ? U"" : U" " + named);
    }

    // dwanaście złotych dziewięćdziesiąt dziewięć groszy; 5,00 zł pięć złotych; 0,99 zł dziewięćdziesiąt dziewięć
    // groszy; 3,50 € trzy euro pięćdziesiąt centów
    // A price per unit keeps its unit for the end: 5,96 zł/m² pięć złotych dziewięćdziesiąt sześć groszy za metr
    std::u32string unit(match.unit.substr(0, match.unit.find(U'/')));
    std::u32string per = currency.singular[0].substr(kCurrencies.at(unit).singular[0].size());
    const Noun* hundredth = is_zloty(unit) ? &kGrosz : kCents.contains(unit) ? &kCent : nullptr;
    if (number.fraction.size() == 2 && hundredth) {
      uint64_t cents = parse_value(number.fraction).value_or(0);
      Number whole{.integer = number.integer, .grouped = number.grouped};
      std::u32string small = cardinal(cents, c) + U" " + form(*hundredth, cents, c);
      if (value(whole) == 0 && cents) {
        return small + per;
      }
      return amount(whole, kCurrencies.at(unit), c) + (cents ? U" " + small : U"") + per;
    }
    return amount(number, currency, c);
  }

  // The case of an amount, or of the end of its range after "do": 4-5 proc. cztery do pięciu procent
  Case amount_case(const Match& match) const {
    if (match.numbers.size() == 2 && read_range(match.numbers[0], match.numbers[1], match) == U" do ") {
      return Case::GENITIVE;
    }
    return cues_of(match).amount_case;
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return amount(number, kScales.at(std::u32string(match.scale)), amount_case(match));
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return amount(number, kPercent, amount_case(match)) + spaced_suffix(match);
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    const Noun& unit = kUnits.at(std::u32string(match.unit));
    // od równoleżnika 40°: an ordinal names the unit (czterdziestego stopnia)
    Cues cues = cues_of(match);
    std::u32string w1 = strings::to_lower(match.context.before());
    bool line = w1.starts_with(U"równoleżnik") || w1.starts_with(U"południk");
    if (line && cues.form == Form::ORDINAL && match.numbers.size() == 1 && number.fraction.empty()) {
      return ordinal(value(number), cues.grammatical_case) + U" " + unit.singular[index(cues.grammatical_case)];
    }
    return amount(number, unit, amount_case(match));
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    // Only where it divides a noun after it (2/3 głosów), after "ułamek", or after a whole number: 10/12 may be a
    // house number, and 7/10 a score
    auto [a, b] = fraction_of(match);
    // w sezonie 2010/2011, rozgrywki 2007/08: a season of two years, dwa tysiące siedem do dwa tysiące osiem
    if (match.numbers.size() == 2 && match.unit.empty() && match.numbers[0].integer.size() == 4 && a >= 1900 &&
        a < 2100) {
      uint64_t next = match.numbers[1].integer.size() == 2 ? a / 100 * 100 + b : b;
      if (match.numbers[1].integer.size() == 2 && next < a) {
        next += 100; // 1999/00: the next century
      }
      if (next == a + 1 && (match.numbers[1].integer.size() == 2 || match.numbers[1].integer.size() == 4)) {
        return cardinal(a) + U" do " + cardinal(next);
      }
    }
    // 1/2 kg pół kilograma, 3/4 l trzy czwarte litra: a unit's genitive after the fraction
    if (!match.unit.empty()) {
      if (b < 2 || a == 0 || a >= b) {
        return std::nullopt;
      }
      Case c = fraction_case(match.context);
      bool direct = c == Case::NOMINATIVE || c == Case::ACCUSATIVE;
      const std::u32string& unit = kUnits.at(std::u32string(match.unit)).singular[index(Case::GENITIVE)];
      return (a == 1 && b == 2 && direct ? U"pół" : fraction_words(a, b, c)) + U" " + unit;
    }
    // ulica Marszałkowska 10/12: a house number, dziesięć łamane przez dwanaście
    // (ulica Nowy Świat 15/17: a name of up to three words)
    bool street = std::ranges::any_of(std::array{2, 3, 4},
                                      [&](size_t k) { return kStreetWords.contains(match.context.before(k)); });
    if (match.numbers.size() == 2 && street) {
      return cardinal(a) + U" łamane przez " + cardinal(b);
    }
    std::u32string next = strings::to_lower(match.context.after());
    bool month = std::ranges::find(kMonthsGenitive, next) != kMonthsGenitive.end(); // 3/4 maja: two days
    bool noun = !next.empty() && unicode::isalpha(next[0]) && !kFractionStops.contains(next) && !month;
    bool compared = match.context.before() == U"niż" && !kFractionStops.contains(next); // większy niż 1/2
    bool quantity = kFractionAdverbs.contains(match.context.before()) || kParticles.contains(match.context.before());
    // 3/4, 1/2.: a fraction of one digit over one digit is one on its own too (not 3/4 maja, 2/3 dni)
    bool small = match.numbers.size() == 2 && match.numbers[0].integer.size() == 1 && b <= 9 && !month &&
                 !kFractionStops.contains(next);
    bool marked = match.numbers.size() == 3 || match.context.before().starts_with(U"ułam") || compared || noun ||
                  quantity || small; // większy niż 1/2
    std::u32string_view head = match.context.head();
    bool decimal = head.size() >= 2 && head.back() == U',' && unicode::isdigit(head[head.size() - 2]); // 10,8/12 V
    bool common = b <= 10 || b == 12 || b == 16 || b == 20 || b == 100 || b == 1000;
    if (a == 0 || a >= b || !common || !marked || decimal) {
      return std::nullopt;
    }

    // pół szklanki; jedna trzecia, dwie trzecie, pięć ósmych; około jednej piątej, w jednej czwartej finału
    Case c = fraction_case(match.context);
    // meczu 1/8 finału, na 1/8 finału: the name of a round, a genitive unless a preposition gives it a case
    if (next == U"finału" && (c == Case::NOMINATIVE || c == Case::ACCUSATIVE)) {
      c = match.context.before() == U"na" ? Case::LOCATIVE : Case::GENITIVE;
    }
    bool direct = c == Case::NOMINATIVE || c == Case::ACCUSATIVE;
    if (a == 1 && b == 2 && noun && direct) {
      return U"pół";
    }
    return fraction_words(a, b, c);
  }

  std::optional<std::u32string> read_mixed_fraction(const Match& match) const override {
    if (match.numbers.size() == 2) {
      return read_fraction(match);
    }
    // 1 1/2: półtorej godziny, półtora roku (a feminine noun's genitive ends in -y or -i); 2 1/2 roku: dwa i pół
    // roku; 3 3/4 mili: trzy i trzy czwarte mili
    auto [a, b] = fraction_of(match);
    uint64_t whole = value(match.numbers[0]);
    if (a >= b) {
      return std::nullopt;
    }
    if (whole == 1 && a == 1 && b == 2) {
      std::u32string next = match.context.after();
      return next.ends_with(U'y') || next.ends_with(U'i') ? U"półtorej" : U"półtora";
    }
    Case c = fraction_case(match.context);
    return cardinal(whole, c) + U" i " + (a == 1 && b == 2 ? U"pół" : fraction_words(a, b, c));
  }

private:
  // 8'22": osiem minut dwadzieścia dwie sekundy; 5'5": pięć stóp pięć cali
  // trwał 1:42, przez 1'30": jedną minutę, the accusative of a time a verb or a preposition governs; po 48:12 minutach:
  // the locative of its word, with "i" before the seconds
  std::u32string read_prime(const Number& number, Prime unit, const Match& match) const override {
    Number whole{.integer = to_digits(value(number))};
    if (match.kind == Kind::TIME && match.text.ends_with(U"minutach")) {
      return (unit == Prime::SECOND ? U"i " : U"") + amount(whole, kPrimeUnits.at(unit), Case::LOCATIVE);
    }
    bool accusative = match.kind == Kind::TIME && (fraction_case(match.context) == Case::ACCUSATIVE ||
                                                   follows_stem(match.context, kNotation.duration_cues));
    return amount(whole, kPrimeUnits.at(unit), accusative ? Case::ACCUSATIVE : Case::NOMINATIVE);
  }
  std::optional<std::u32string> read_prime_fraction(std::u32string_view digits, const Match& /*match*/) const override {
    return cardinal(parse_value(digits).value_or(0));
  }

  // The case of a fraction, from the word before it: około jednej piątej, w jednej czwartej, zjadł jedną szóstą
  static Case fraction_case(const Context& context) {
    std::u32string before = context.before();
    if (kFractionAdverbs.contains(before) || kParticles.contains(before)) {
      before = context.before(2); // o ponad jedną czwartą: an adverb of quantity leaves the case to the word before it
    }
    if (before == U"w" || before == U"we") {
      return Case::LOCATIVE;
    }
    if (auto it = kPrepositionCases.find(before); it != kPrepositionCases.end()) {
      return it->second;
    }
    // An object after a verb: zjadł, wypił, dodaj, kup
    bool past = before.size() > 2 && before.ends_with(U'ł');
    return past || kImperatives.contains(before) ? Case::ACCUSATIVE : Case::NOMINATIVE;
  }

  // a/b in a case: jedna trzecia, dwie trzecie, pięć ósmych, jednej piątej, dwóch trzecich
  static std::u32string fraction_words(uint64_t a, uint64_t b, Case c) {
    bool direct = c == Case::NOMINATIVE || c == Case::ACCUSATIVE;
    bool few = a % 10 >= 2 && a % 10 <= 4 && (a % 100 < 12 || a % 100 > 14);
    Case denominator = a == 1 || few || !direct ? c : Case::GENITIVE;
    return cardinal(a, c, Gender::FEMININE) + U" " + ordinal(b, denominator, Gender::FEMININE, a != 1);
  }

public:
  std::optional<std::u32string> read_joiner(const Match& match) const override {
    // 10^-6: dziesięć do minus szóstej (potęgi)
    if (match.separator == U'^') {
      return U" do " + std::u32string(match.text.find(U'-') == std::u32string_view::npos ? U"" : U"minus ") +
             ordinal(value(match.numbers[0]), Case::GENITIVE, Gender::FEMININE);
    }
    if (match.kind == Kind::DIMENSION) {
      // 5 × 3 = 15, oblicz 5 × 3: a product; 60 × 35 cm, wymiary 20 × 30: a dimension
      static const std::unordered_set<std::u32string> math = {U"oblicz", U"policz", U"ile", U"pomnóż", U"wynik"};
      bool product = match.context.after(2) == U"=" || math.contains(match.context.before(2));
      if (product && match.text.find(U'×') != std::u32string_view::npos) {
        return U" razy ";
      }
      return cues_of(match).numbered ? U" przez " : U" na ";
    }
    // 1990 - 1994: a spaced dash between numbers is a range, unless an equation follows (5 - 3 = 2)
    if (match.kind == Kind::DIFFERENCE && match.text == U" - " && match.context.after(2) != U"=") {
      return U" do ";
    }
    // 1 maja -26 września, 34%-36%: a dash before a number after a month or a percent ends a range, not a sign
    if (match.kind == Kind::SIGN) {
      std::u32string_view head = match.context.head();
      bool month = std::ranges::find(kMonthsGenitive, match.context.before()) != kMonthsGenitive.end();
      if (month || head.ends_with(U'%')) {
        return head.ends_with(U' ') ? U"do " : U" do ";
      }
    }
    return PatternLanguage::read_joiner(match);
  }

  // 15-20%, 20-300 zł, 1990-1994, 9:00-17:00: piętnaście do dwudziestu procent ("do" gives the end its case). But a
  // range of hours (w godzinach 12-16: dwunasta-szesnasta), or before a noun written to agree with its end (2-3 minuty:
  // dwie-trzy minuty), keeps its hyphen.
  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    // between clock times "a" (między ósmą a szesnastą), after another preposition the hyphen (o ósmej-szesnasta)
    if (std::u32string w = match.context.before(2);
        joins_clock_times(match, U":.") && !mentions(match.context, kSportWords)) {
      return w == U"między" || w == U"pomiędzy"         ? U" a " :
             w == U"od" || !kPrepositionCases.contains(w) ? U" do " : // read_time says "od" before the start
                                                            U"-";
    }
    // A range of hours: dziewiąta-siedemnasta
    std::u32string_view head = match.context.head();
    size_t start = head.size();
    while (start > 0 && unicode::isdigit(head[start - 1])) {
      start--;
    }
    if (kHourWords.contains(match.context.before(2)) || (start > 0 && head[start - 1] == U':')) {
      return U"-";
    }
    auto year = [](const Number& n) { return n.integer.size() == 4 && is_year_value(value(n)); };
    auto after = first_words(match.context.tail(), 2);
    std::u32string noun =
        after.size() >= 2 && made_of(stripped(after[0]), U"0123456789,.") && after[0] == stripped(after[0]) ?
            std::u32string(stripped(after[1])) :
            U"";
    bool counted = !noun.empty() && unicode::islower(noun[0]) && !kUnits.contains(noun) && !kCurrencies.contains(noun);
    // na poziomie 300-400 nowych zakażeń: a range in a case, read with "do"
    Case c = cues_of(match).grammatical_case;
    bool direct = c == Case::NOMINATIVE || c == Case::ACCUSATIVE;
    return counted && direct && !(year(from) && year(to)) ? U"-" : U" do ";
  }
};
} // namespace

const Language& language() {
  static const Polish language;
  return language;
}

} // namespace verbalis::languages::pl
