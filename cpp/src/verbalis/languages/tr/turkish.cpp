#include "constants.h"

#include <verbalis/languages/language.h>
#include <verbalis/numbers/scanning.h>
#include <verbalis/text/context.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace verbalis::languages::tr {

namespace {
using namespace text;
using namespace numbers;

// -------------------------------
// ----- Suffixes and harmony -----
// -------------------------------

constexpr std::u32string_view kVowels = U"aeıioöuü";
constexpr std::u32string_view kHighVowels = U"ıiuü";

bool is_vowel(char32_t c) {
  return strings::contains(kVowels, c);
}

bool is_high(char32_t c) {
  return strings::contains(kHighVowels, c);
}

/**
 * Words with a suffix after them, the suffix said as the words make it: its vowels by vowel harmony and its first d or
 * c voiceless after a voiceless consonant (üç + de: üçte, kırk + i: kırkı, on + te: onda). Dört and çeyrek soften
 * before a vowel: dördü, çeyreği.
 */
std::u32string harmonized(std::u32string words, std::u32string suffix) {
  if (suffix.empty()) {
    return words;
  }
  if (words.ends_with(U"dört") && is_vowel(suffix[0])) {
    words.back() = U'd';
  } else if (words.ends_with(U"çeyrek") && is_vowel(suffix[0])) {
    words.back() = U'ğ'; // çeyreğini
  }
  bool voiceless = strings::contains(std::u32string_view(U"çfhkpsşt"), words.back());
  if (suffix[0] == U'd' || suffix[0] == U't') {
    suffix[0] = voiceless ? U't' : U'd';
  } else if (suffix[0] == U'c' || suffix[0] == U'ç') {
    suffix[0] = voiceless ? U'ç' : U'c';
  }

  auto vowel = std::find_if(words.rbegin(), words.rend(), is_vowel);
  // saat takes front vowels: kilovatsaate
  char32_t last = words.ends_with(U"saat") ? U'e' : vowel == words.rend() ? U'e' : *vowel;
  // The ki of 2023'teki keeps its vowel, which then leads what follows: altıdakiler, ondakini
  for (size_t i = 0; i < suffix.size(); ++i) {
    if (i >= 2 && suffix[i - 1] == U'k' && suffix[i] == U'i' && (suffix[i - 2] == U'a' || suffix[i - 2] == U'e')) {
      last = U'i';
      continue;
    }
    bool front = strings::contains(std::u32string_view(U"eiöü"), last);
    bool round = strings::contains(std::u32string_view(U"oöuü"), last);
    if (suffix[i] == U'e' || suffix[i] == U'a') {
      suffix[i] = front ? U'e' : U'a';
    } else if (is_high(suffix[i])) {
      suffix[i] = front ? (round ? U'ü' : U'i') : (round ? U'u' : U'ı');
    }
    if (is_vowel(suffix[i])) {
      last = suffix[i];
    }
  }
  return words + suffix;
}

/**
 * Words with a suffix written after a number with an apostrophe (2023'te, 5'e, %40'ı), said after its words. The
 * suffix was written for the words its writer had in mind, so its buffer letter is redone too: 12,50 TL'ye is on iki
 * lira elli kuruşa, 2'e is ikiye.
 */
std::u32string attach(const std::u32string& words, std::u32string suffix) {
  if (words.empty() || suffix.empty()) {
    return words + suffix;
  }
  if (is_vowel(words.back()) && is_vowel(suffix[0])) {
    if (suffix.size() == 2 && is_high(suffix[0]) && suffix[1] == U'n') {
      suffix.insert(0, 1, U'n'); // 'in: ikinin
    } else if (suffix.size() > 2 && is_high(suffix[0]) && suffix[1] == U'n') {
      suffix.insert(0, 1, U's'); // 'ini, 'inde: ikisini, ikisinde
    } else if (suffix == U"er" || suffix == U"ar") {
      suffix.insert(0, 1, U'ş'); // ikişer
    } else {
      suffix.insert(0, 1, U'y'); // ikiye, ikiyi
    }
  } else if (!is_vowel(words.back()) && suffix.size() > 1) {
    bool genitive = suffix[0] == U'n' && is_high(suffix[1]) && suffix.size() > 2 && suffix[2] == U'n';
    bool buffered = suffix[0] == U'y' || genitive || (suffix[0] == U's' && is_high(suffix[1])) ||
                    (suffix[0] == U'ş' && (suffix[1] == U'e' || suffix[1] == U'a'));
    if (buffered) {
      suffix.erase(0, 1); // 'ye, 'nin, 'si, 'şer after a consonant: kuruşa, beşin, kuruşu, beşer
    }
  }
  return harmonized(words, suffix);
}

// The suffix written after a match with an apostrophe (see SuffixedPattern): the te of 2023'te; empty if none
std::u32string apostrophe_suffix(const Match& match) {
  size_t apostrophe = match.text.rfind(U'\'');
  return apostrophe == std::u32string_view::npos ? U"" : std::u32string(match.text.substr(apostrophe + 1));
}

// The length of an ordinal ending at the start of a suffix: the inci of 21'inci and 21'incisi, the nci of 2'nci
size_t ordinal_ending(std::u32string_view suffix) {
  size_t n = !suffix.empty() && is_high(suffix[0]) ? 1 : 0;
  bool ordinal = suffix.substr(n, 2) == U"nc" && n + 2 < suffix.size() && is_high(suffix[n + 2]);
  return ordinal ? n + 3 : 0;
}

// ------------------------
// ----- Number words -----
// ------------------------

// TDK spelling: words apart (iki bin yirmi dört), and no "bir" before yüz and bin (yüz, bin, bin bir)
std::u32string cardinal(uint64_t n) {
  if (n < 10) {
    return std::u32string(kOnes[n]);
  }
  if (n < 100) {
    return std::u32string(kTens[n / 10]) + (n % 10 ? U" " + cardinal(n % 10) : U"");
  }
  if (n < 1000) {
    return (n < 200 ? U"" : cardinal(n / 100) + U" ") + U"yüz" + (n % 100 ? U" " + cardinal(n % 100) : U"");
  }
  if (n < 1000000) {
    return (n < 2000 ? U"" : cardinal(n / 1000) + U" ") + U"bin" + (n % 1000 ? U" " + cardinal(n % 1000) : U"");
  }
  for (auto [scale, name] : {std::tuple{1000000000000000000ULL, U"kentilyon"},
                             std::tuple{1000000000000000ULL, U"katrilyon"}, std::tuple{1000000000000ULL, U"trilyon"},
                             std::tuple{1000000000ULL, U"milyar"}, std::tuple{1000000ULL, U"milyon"}}) {
    if (n >= scale) {
      uint64_t r = n % scale;
      return cardinal(n / scale) + U" " + name + (r ? U" " + cardinal(r) : U"");
    }
  }
  return U"";
}

// birinci, ikinci, üçüncü, dördüncü, altıncı, yirminci
std::u32string ordinal(uint64_t n) {
  std::u32string words = cardinal(n);
  return harmonized(words, is_vowel(words.back()) ? U"nci" : U"inci");
}

std::u32string digits(std::u32string_view text) {
  std::vector<std::u32string> words;
  for (char32_t c : text) {
    words.emplace_back(kOnes[c - U'0']);
  }
  return join(words);
}

// ikinci: İkinci, with the dotted capital I
std::u32string capitalized(std::u32string words) {
  words[0] = words[0] == U'i' ? U'İ' : unicode::toupper(words[0]);
  return words;
}

// --------------------
// ----- Patterns -----
// --------------------

// %40, % 3,5: a percent sign before its number
class PercentBeforePattern : public Pattern {
public:
  PercentBeforePattern() : Pattern(Kind::PERCENT) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (text[position] != U'%') {
      return std::nullopt;
    }
    for (auto& number :
         numbers_at(text, skip_space(text, position + 1), kNotation.group_separators, kNotation.decimal_separators)) {
      if (is_clear_after(text, number.span.end)) {
        return Match{.kind = Kind::PERCENT, .span = {position, number.span.end}, .numbers = {number}};
      }
    }
    return std::nullopt;
  }
};

// 2.tayin, 1.Lig'den: an ordinal of up to three digits with a dot and no space before its word
class GluedOrdinalPattern : public Pattern {
public:
  GluedOrdinalPattern() : Pattern(Kind::ORDINAL) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    size_t dot = digits_end(text, position);
    if (!is_clear_before(text, position, U".,") || dot == position || dot > position + 3 || dot + 1 >= text.size() ||
        text[dot] != U'.' || !unicode::isalpha(text[dot + 1])) {
      return std::nullopt;
    }
    return Match{
        .kind = Kind::ORDINAL, .span = {position, dot + 1}, .numbers = {digits_at(text, position)}, .suffix = U"."};
  }
};

/**
 * A match of a base pattern with the suffix written after it with an apostrophe: 2023'te, %40'ı, 12,50 TL'ye. The
 * base sees the text up to the apostrophe, and its match must end there; the reading says the suffix (see attach).
 */
class SuffixedPattern : public Pattern {
public:
  // @param kind the kind it runs with, if not the base's: before codes take 2023'te
  explicit SuffixedPattern(std::unique_ptr<Pattern> base, std::optional<Kind> kind = std::nullopt)
      : Pattern(kind.value_or(base->kind())), base_(std::move(base)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override {
    if (!unicode::isdigit(text[position]) && text[position] != U'%') {
      return std::nullopt;
    }
    // ponytail: looks 40 characters ahead for the apostrophe; a longer amount (rare) goes without its suffix
    size_t apostrophe = position + 1;
    while (apostrophe < std::min(text.size(), position + 40) &&
           !(text[apostrophe] == U'\'' && apostrophe + 1 < text.size() && unicode::islower(text[apostrophe + 1]))) {
      apostrophe++;
    }
    if (apostrophe >= std::min(text.size(), position + 40)) {
      return std::nullopt;
    }
    auto found = base_->match(text.substr(0, apostrophe), position);
    if (!found || found->span.end != apostrophe) {
      return std::nullopt;
    }
    size_t end = apostrophe + 1;
    while (end < text.size() && unicode::isalpha(text[end])) {
      end++;
    }
    found->span.end = end;
    return found;
  }

private:
  std::unique_ptr<Pattern> base_;
};

// --------------------
// ----- Language -----
// --------------------

class Turkish final : public PatternLanguage {
public:
  Turkish() : PatternLanguage({.terms = &kTerms, .symbols = &kSymbols}, kNotation, kJoiners) {
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<DatePattern>(kDateFormat)));
    add_pattern(std::make_unique<DatePattern>(kDateFormat));
    add_pattern(std::make_unique<PrimePattern>(kNotation, PrimeFormat{}));
    add_pattern(std::make_unique<DatePattern>(numbers::kSlashDateFormat));
    for (const auto& format : kPhoneFormats) {
      add_pattern(std::make_unique<PhonePattern>(format));
    }
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<FractionPattern>()));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<TimePattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<MoneyPattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<ScalePattern>(kNotation)));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<PercentBeforePattern>()));
    add_pattern(std::make_unique<PercentBeforePattern>());
    add_pattern(std::make_unique<SignPattern>(Keys{U"%"})); // -%5: eksi yüzde beş
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<UnitPattern>(kNotation)));
    add_pattern(std::make_unique<OrdinalRangePattern>());
    add_pattern(std::make_unique<DotOrdinalPattern>());
    add_pattern(std::make_unique<GluedOrdinalPattern>());
    add_pattern(std::make_unique<RomanPattern>(true));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<NumberPattern>(kNotation), Kind::ORDINAL));
    add_pattern(std::make_unique<SuffixedPattern>(std::make_unique<CodePattern>(kNotation)));
  }

protected:
  std::u32string read_number(const Number& number, const Match& match) const override {
    // 6,631 and 19,086: a comma before three digits groups thousands, as in English, but not in a percent or before
    // a scale (yüzde 1,125, 1,125 milyar)
    if (number.decimal_mark == U',' && number.fraction.size() == 3 && !number.grouped && !number.integer.empty() &&
        number.integer.size() <= 3 && number.integer[0] != U'0' && match.kind != Kind::PERCENT &&
        match.kind != Kind::SCALE) {
      return cardinal(value(number) * 1000 + parse_value(number.fraction).value_or(0));
    }
    // 3,5 and 3.5: üç virgül beş; 1,25: bir virgül yirmi beş; 1,05 and longer decimals digit by digit
    if (!number.fraction.empty()) {
      std::u32string head = number.integer.empty() ? U"sıfır" : cardinal(value(number));
      const auto& fraction = number.fraction;
      bool whole = fraction.size() <= 2 && fraction[0] != U'0';
      return head + U" virgül " + (whole ? cardinal(parse_value(fraction).value_or(0)) : digits(fraction));
    }

    // A long number is a code, unless it is an amount: 18880 TL
    auto n = parse_value(number.integer);
    bool amount = match.kind == Kind::MONEY || match.kind == Kind::UNIT || match.kind == Kind::PERCENT ||
                  match.kind == Kind::SCALE;
    if (!n || (is_spoken_digits(number, 5) && !(amount && number.integer[0] != U'0'))) {
      return digits(number.integer);
    }
    return cardinal(*n);
  }

  std::optional<std::u32string> read_phone(const Match& match) const override {
    // 0262 318 23 38: sıfır iki yüz altmış iki, üç yüz on sekiz, yirmi üç, otuz sekiz; a group of four after the area
    // code digit by digit: 0533 602 0646, ... altı yüz iki sıfır altı dört altı
    std::vector<std::u32string> words;
    for (size_t i = 0; i < match.numbers.size(); ++i) {
      const std::u32string& group = match.numbers[i].integer;
      if (i == 0 && group.size() == 4 && group[0] == U'0' && group[1] != U'0') {
        words.push_back(U"sıfır " + cardinal(value(match.numbers[i])));
      } else {
        words.push_back(group.size() == 4 ? digits(group) : read_code_digits(group));
      }
    }
    return join(words);
  }

  std::u32string read_code_digits(std::u32string_view text) const override {
    auto n = code_value(text, 4);
    return n ? cardinal(*n) : digits(text);
  }

  std::u32string read_code(const Match& match) const override {
    // F1'den: F birden; but 5G'ye keeps its suffix as written, after a letter said by its name
    std::u32string suffix = apostrophe_suffix(match);
    if (suffix.empty()) {
      return PatternLanguage::read_code(match);
    }
    Match code = match;
    code.text = match.text.substr(0, match.text.size() - suffix.size() - 1);
    std::u32string words = PatternLanguage::read_code(code);
    return unicode::isdigit(code.text.back()) ? attach(words, suffix) : words + U"'" + suffix;
  }

  std::optional<std::u32string> read_plain(const Match& match) const override {
    // 21'inci: yirmi birinci; 3'üncüsü: üçüncüsü; 2023'te: iki bin yirmi üçte
    const Number& number = match.numbers[0];
    std::u32string suffix = apostrophe_suffix(match);
    // 06 Haziran: altı Haziran
    if (auto day = unpadded_day(number, match, kMonthKeys)) {
      return attach(cardinal(value(*day)), suffix);
    }
    if (size_t ending = ordinal_ending(suffix); ending && number.fraction.empty()) {
      return attach(ordinal(value(number)), suffix.substr(ending));
    }
    return attach(read_number(number, match), suffix);
  }

  std::u32string month_before_year(uint64_t month) const override { return kMonths[month - 1]; }

  std::optional<std::u32string> read_date(const Match& match) const override {
    // 15.07.2016: on beş Temmuz iki bin on altı
    const auto& numbers = match.numbers;
    uint64_t day = value(numbers[0]), month = value(numbers[1]);
    bool yearless = numbers.size() == 2 && match.separator == U'/'; // 23/09, without a year (see DatePattern)
    if ((numbers.size() < 3 && !yearless) || day < 1 || day > 31 || month < 1 || month > 12) {
      return std::nullopt;
    }
    std::u32string words = cardinal(day) + U" " + kMonths[month - 1];
    if (numbers.size() == 4) { // 21/11-18/12: yirmi bir Kasım ile on sekiz Aralık
      words += joiners().range + cardinal(value(numbers[2])) + U" " + kMonths[value(numbers[3]) - 1];
    } else if (!yearless) {
      words += U" " + cardinal(value(numbers[2]));
    }
    return attach(words, apostrophe_suffix(match));
  }

  std::optional<std::u32string> read_fraction(const Match& match) const override {
    auto [a, b] = fraction_of(match);
    if (match.numbers.size() == 3 && a >= b) {
      return std::nullopt; // 1 5/3: the whole number and the fraction read apart
    }
    std::u32string suffix = apostrophe_suffix(match);
    if (auto words = named_fraction(kFractions, match)) {
      return attach(*words, suffix);
    }

    // Seasons: 2023/24, 2023/2024 read as two years
    size_t count = match.numbers.size();
    const auto& first = match.numbers[count - 2].integer;
    const auto& second = match.numbers[count - 1].integer;
    bool years = first.size() == 4 && is_year_value(a, 1900, 2099) &&
                 ((second.size() == 2 && b == (a + 1) % 100) || (second.size() == 4 && b == a + 1));
    // Seasons, and days before a month: 2023/24, 6/7 Eylül, altı yedi Eylül
    bool month = std::ranges::find(kMonths, match.context.after()) != kMonths.end();
    if (a == 7 && b == 24 && match.numbers.size() == 2) {
      return attach(U"yedi gün yirmi dört saat", suffix); // 7/24: round the clock
    }
    if (years || month) {
      return attach(cardinal(a) + U" " + cardinal(b), suffix);
    }
    // 2/3: üçte iki; 24/7 and the like: yirmi dört bölü yedi. A fraction's lone vowel is its possessive, a part of a
    // whole: 2/3'ü (üçte ikisi)
    if (a < b && b <= 100) {
      if (suffix.size() == 1 && is_high(suffix[0])) {
        suffix.insert(0, 1, U's');
      }
      return attach(harmonized(cardinal(b), U"de") + U" " + cardinal(a), suffix);
    }
    return attach(cardinal(a) + U" bölü " + cardinal(b), suffix);
  }

  std::optional<std::u32string> read_time(const Match& match) const override {
    if (match.numbers.size() == 3 || !fits_clock(match)) {
      return std::nullopt;
    }
    // 14.30 only with a word of time or a case suffix (14.30'da), or on the hour (22.00): yüzde 17.31 is a decimal,
    // and so is the 2.01 of 2.01'lik
    std::u32string suffix = apostrophe_suffix(match);
    // 07.30 with a leading zero, and 13.45 starting or ending a range of times (13.45-14.15), are times too
    const std::u32string& hour = match.numbers[0].integer;
    std::u32string_view tail = match.context.tail(), head = match.context.head();
    tail.remove_prefix(tail.starts_with(U" ile ") ? 5 : tail.starts_with(U'-') ? 1 : 0);
    head.remove_suffix(head.ends_with(U" ile ") ? 5 : head.ends_with(U'-') ? 1 : 0);
    size_t hours = digits_end(tail, 0), dot = head.size() < 4 ? 0 : head.size() - 3, first = dot;
    while (first > 0 && unicode::isdigit(head[first - 1])) {
      first--;
    }
    bool range = (hours > 0 && hours <= 2 && hours < tail.size() && tail[hours] == U'.' &&
                  digits_end(tail, hours + 1) == hours + 3) ||
                 (dot > first && dot - first <= 2 && head[dot] == U'.' && digits_end(head, dot + 1) == head.size() &&
                  is_clear_before(head, first, U".,"));
    bool cued = kTimeWords.contains(match.context.before()) || kTimeWordsAfter.contains(match.context.after()) ||
                (!suffix.empty() && suffix[0] != U'l') || (hour.size() == 2 && hour[0] == U'0') || range ||
                (match.numbers[1].integer == U"00" && match.context.before() != U"yüzde");
    if (match.separator == U'.' && !cued) {
      return std::nullopt;
    }
    // saat 14.30: on dört otuz; 09.05: dokuz sıfır beş; 14.00: on dört
    std::u32string words = cardinal(value(match.numbers[0]));
    if (match.numbers.size() == 2 && value(match.numbers[1]) > 0) {
      uint64_t minutes = value(match.numbers[1]);
      words += (minutes < 10 ? U" sıfır " : U" ") + cardinal(minutes);
    }
    return attach(words, suffix);
  }

  std::optional<std::u32string> read_ordinal(const Match& match) const override {
    // yüzde 38. Aralık sonunda: a sentence ending before a month, read as the number
    if (std::ranges::find(kMonths, match.context.after()) != kMonths.end()) {
      return cardinal(value(match.numbers[0]));
    }
    // sayfa 158. Etiyopya, yüzde 4. Program: a page or a percent ends the sentence, its dot kept
    if (std::u32string before = match.context.before(); before == U"sayfa" || before == U"yüzde") {
      return cardinal(value(match.numbers[0])) + U".";
    }
    // 19. yüzyıl: on dokuzuncu yüzyıl; 2.tayin: ikinci tayin
    std::u32string words = ordinal(value(match.numbers[0]));
    std::u32string_view tail = match.context.tail();
    return !tail.empty() && unicode::isalpha(tail[0]) ? words + U" " : words;
  }

  std::optional<std::u32string> read_roman(const Match& match) const override {
    uint64_t n = value(match.numbers[0]);
    auto role = roman_role(match, kRomanCues);
    // II. Abdülhamid'in, XIII. yüzyıldan: the word before its suffix
    std::u32string next = match.context.after();
    std::u32string bare = strings::to_lower(next.substr(0, next.find(U'\'')));
    if (!role && (kRomanCues.after.contains(bare) || bare.starts_with(U"yüzyıl"))) {
      role = RomanRole::AFTER;
    }
    auto before = last_words(match.context.head(), 1);
    const Span& numeral = match.numbers[0].span;
    // (of I, V and X only: Washington DC, Size XL are letters)
    bool titled = !before.empty() && unicode::isupper(before.back()[0]) && numeral.end - numeral.begin > 1 &&
                  match.text.substr(0, numeral.end - numeral.begin).find_first_not_of(U"IVX") == std::u32string::npos &&
                  !match.text.ends_with(U'.') && !match.context.tail().starts_with(U'.');
    if (!role && titled) {
      return attach(cardinal(n), apostrophe_suffix(match)); // Liberterra II, GTA VI
    }
    // ... teşvik edilen II.: a text cut after a numeral of two or more letters, before its name or noun
    std::u32string_view tail = match.context.tail();
    if (!role && numeral.end - numeral.begin > 1 && tail.starts_with(U'.') && is_sentence_end(tail, 1)) {
      return ordinal(n);
    }
    if (!role) {
      return std::nullopt;
    }
    switch (*role) {
      case RomanRole::NAME: // Elizabeth II: Elizabeth İkinci
        return capitalized(ordinal(n));
      case RomanRole::AFTER: // II. Abdülhamid: İkinci Abdülhamid; XIX. yüzyıl: on dokuzuncu yüzyıl
        return !next.empty() && unicode::isupper(next[0]) ? capitalized(ordinal(n)) : ordinal(n);
      default:
        return cardinal(n); // Bölüm III: bölüm üç
    }
  }

  std::optional<std::u32string> read_money(const Number& number, const Match& match) const override {
    // 12,50 TL: on iki lira elli kuruş; 0,99 $: doksan dokuz sent; 2,5 milyon TL: iki virgül beş milyon lira
    const std::u32string& noun = kCurrencies.at(std::u32string(match.unit));
    std::u32string suffix = apostrophe_suffix(match);
    if (!match.scale.empty()) {
      return attach(scaled(number, match) + U" " + noun, suffix);
    }
    Number amount = number;
    if (amount.fraction.size() == 1) {
      amount.fraction += U'0';
    }
    auto cent = kCents.find(noun);
    if (amount.fraction.size() != 2 || cent == kCents.end()) {
      return attach(read_number(number, match) + U" " + noun, suffix);
    }
    uint64_t cents = parse_value(amount.fraction).value_or(0);
    if (value(amount) == 0) {
      return attach(cardinal(cents) + U" " + cent->second, suffix);
    }
    std::u32string words = cardinal(value(amount)) + U" " + noun;
    return attach(cents ? words + U" " + cardinal(cents) + U" " + cent->second : words, suffix);
  }

  std::optional<std::u32string> read_scale(const Number& number, const Match& match) const override {
    return attach(scaled(number, match), apostrophe_suffix(match));
  }

  std::optional<std::u32string> read_percent(const Number& number, const Match& match) const override {
    return attach(U"yüzde " + read_number(number, match), apostrophe_suffix(match)); // %40'ı: yüzde kırkı
  }

  std::optional<std::u32string> read_unit(const Number& number, const Match& match) const override {
    std::u32string words = read_number(number, match) + U" " + kUnits.at(std::u32string(match.unit));
    return attach(words, apostrophe_suffix(match));
  }

  std::u32string read_range(const Number& from, const Number& to, const Match& match) const override {
    if (match.context.before(2) == U"iso") {
      return U" "; // ISO 9001-2008: dokuz bin bir iki bin sekiz
    }
    // A season, as 2012/13: 2012-13, iki bin on iki on üç
    if (from.integer.size() == 4 && to.integer.size() == 2 && is_year_value(value(from), 1900, 2099) &&
        value(to) == (value(from) + 1) % 100) {
      return U" ";
    }
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is a falling pair with a
    // suffix (1-0'lık), and a pair before ile, which a range can't take: 2-1 ile tur atladı
    bool small = from.integer.size() <= 2 && to.integer.size() <= 2;
    std::u32string_view tail = match.context.tail(); // From read_amount, the span covers both numbers: €100-150.
    std::u32string_view after = tail.substr(std::min(to.integer.size(), tail.size()));
    bool suffixed = after.starts_with(U'\'') && value(to) <= value(from);
    bool score = is_score(match, kSportWords) ||
                 (small && (suffixed || after.starts_with(U" ile ") || mentions(match.context, kSportWords)));
    return score ? joiners().score : joiners().range;
  }

private:
  // An amount with its scale: üç milyon, bir virgül beş milyar; 1 bin is bin
  std::u32string scaled(const Number& number, const Match& match) const {
    const std::u32string& scale = kScales.at(std::u32string(match.scale));
    if (scale == U"bin" && is_one(number) && number.fraction.empty()) {
      return scale;
    }
    return read_number(number, match) + U" " + scale;
  }
};
} // namespace

const Language& language() {
  static const Turkish language;
  return language;
}

} // namespace verbalis::languages::tr
