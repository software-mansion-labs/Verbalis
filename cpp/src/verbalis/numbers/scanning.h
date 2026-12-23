#pragma once

#include "formats.h"
#include "match.h"

#include <verbalis/text/document.h>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

/**
 * Scanning numbers
 *
 * Written numbers at a position of a text, on top of the shared scanning in text/scan.h, and the shared steps of the
 * languages' readings: values of digits, digit-by-digit decisions, and the parts of codes.
 */
namespace verbalis::numbers {

using text::Span;

// The digits starting at a position, as a number.
Number digits_at(std::u32string_view text, size_t position);

/**
 * A written number at a position: 1,000.5 or 1 000,5 or 15.
 * @returns its possible readings, in the order a regex would try them: grouped first,
 *          each with and then without its fraction. Empty if no number starts there.
 */
std::vector<Number> numbers_at(std::u32string_view text, size_t position, std::u32string_view group,
                               std::u32string_view decimal);

// The value of a run of digits; nullopt if it is empty, too long to hold, or not all ASCII digits (18,8).
std::optional<uint64_t> parse_value(std::u32string_view digits);

// The value of a number's integer part; 0 if it has none or it is too long to hold.
uint64_t value(const Number& number);

// Whether a number is "1" as written, which counts a singular noun.
bool is_one(const Number& number);

// Whether an integer is read digit by digit: a leading zero, or a long code that is not a round amount.
bool is_spoken_digits(const Number& number, size_t longest);

/**
 * A day of a month written with a leading zero, without it: 05 de mayo, 04 juin; nullopt for any other number.
 * @param months lowercase.
 * @param of a word which may stand between the day and the month: "de".
 */
std::optional<Number> unpadded_day(const Number& number, const Match& match, std::span<const std::u32string> months,
                                   std::u32string_view of = U"");

// 23/09: a slashed day above 12 and a two-digit month, without a year, which no fraction or score is.
bool is_day_month(const Match& date);

/**
 * 677 900 123: a country's own phone number, three groups of three digits after spaces, the first starting with one
 * of first_digits; not a round amount (900 000 000), nor one a lowercase word after it counts (677 900 123 osób).
 */
bool is_national_phone(const Match& phone, std::u32string_view first_digits);

// Whether a value can be a year: from 1000 to 2100 by default.
bool is_year_value(uint64_t value, uint64_t from = 1000, uint64_t to = 2100);

// A score rather than a range: a range of at most three digits that drops or ties (3-1, 1-1), or follows an
// elided article (l'1-2), in a text with a word of sport (a prefix of sport_words). Not 3-15 años, nor 14-2b. A text
// with a word of a sport whose scores also rise (a prefix of rally_words: muro, canestri) makes any such range a score.
bool is_score(const Match& range, const text::Keys& sport_words, const text::Keys& rally_words = {});

// A model's code rather than a range: a capitalized name, then a first number of three or more digits which is not a
// year, and a second number which is shorter, round, or a year (Boeing 737-800, ISO 3166-2, GB 18030-2005; but
// Champions League 2020-2021, S. 155-178); not before a slash, which makes it a code (NKP 101-37/1).
bool is_model_code(const Match& range);

// The hyphen of a range of clock times, 8:00-16:30, whose numbers are the minutes of the first and the hours of the
// second; a dotted one (8.00-16.30) too if separators has the dot. Both times fit a clock and have two-digit minutes.
bool joins_clock_times(const Match& range, std::u32string_view separators = U":");

// Whether a word of the text around a match starts with one of the stems: a lasting table, whose address keys the
// words the context's index finds.
bool mentions(const text::Context& context, const text::Keys& stems);
bool mentions(const text::Context& context, text::Keys&& stems) = delete; // a temporary's address can recur

// Whether the word right before a match starts with one of the stems: trval 1:42 (see Notation::duration_cues)
bool follows_stem(const text::Context& context, const text::Keys& stems);

// A word as cues are matched: lowercase, without punctuation, and after an elision: "D'avance," -> "avance".
std::u32string bare_word(std::u32string_view word);

// The value of the digits of a code or phone number, or nullopt if they read digit by digit: a leading zero, more than
// longest digits, or too long to hold.
std::optional<uint64_t> code_value(std::u32string_view digits, size_t longest);

/**
 * Whether a degree sign, as a unit or an ordinal suffix, marks an ordinal (el 2° lugar, il 17° Meeting), not degrees (a 30°): one of a language's
 * articles before it, one of its nouns after it, or a name after it, which is not a compass point (33° Sur).
 */
bool is_ordinal_degree(const Match& unit, const std::unordered_set<std::u32string>& articles,
                       const std::unordered_set<std::u32string>& nouns);

// Whether a time's hours and minutes fit a clock: at most 24 and 59. An hour alone always fits.
bool fits_clock(const Match& time);

// The numerator and denominator of a fraction: its last two numbers (3 1/2 has its whole number first).
std::pair<uint64_t, uint64_t> fraction_of(const Match& fraction);

// The words of a fraction with its own words (1/2: half), or nullopt.
std::optional<std::u32string> named_fraction(const Fractions& fractions, const Match& fraction);

/**
 * Whether a fraction is written as one: after a whole number (3 1/2), with a binary denominator before an inch mark
 * (3/8"), or with a common denominator (to 10, 12, 16, 100, 1000) before one of a language's words (1/3 of). A bare
 * 3/4 may be a date, a score, or a rating.
 * @param words lowercase; a word with an apostrophe matches up to it (d', dell')
 */
bool is_marked_fraction(const Match& fraction, const std::unordered_set<std::u32string>& words);

// The suffix of a match with a space before it, to follow its reading; empty if the match has none.
std::u32string spaced_suffix(const Match& match);

// A value written as digits: 14 -> "14".
std::u32string to_digits(uint64_t value);

// The value of a Roman numeral written in its canonical form (XIX, not XVIIII), up to 3999; nullopt otherwise.
std::optional<uint64_t> roman_value(std::u32string_view numeral);

// What the words around a Roman numeral make it: the number of a name, or of a noun before or after it.
enum class RomanRole { NAME = 0, BEFORE, AFTER };

// The role of a Roman numeral match by a language's cues, or nullopt if nothing marks it as a number.
std::optional<RomanRole> roman_role(const Match& match, const RomanCues& cues);

// The parts of a code (MP3, H.264, F-16s, 6,3procent): digits with their decimals, ".digits", runs of other characters,
// and single apostrophes, dots and hyphens.
std::vector<std::u32string_view> code_parts(std::u32string_view code);

// Marks of minutes or feet; two of them, or one of kDoublePrimes, mark seconds or inches.
inline constexpr std::u32string_view kPrimes = U"'′’´";
inline constexpr std::u32string_view kDoublePrimes = U"\"″”";

// Currency signs written before an amount: $600, €5.
inline constexpr std::u32string_view kCurrencySigns = U"$£€¥₹₽₩₺₪₫฿₴₦₱¢";

// The quotation marks that may close a quotation right after an inch mark: 55"”.
inline constexpr std::u32string_view kClosingQuotes = U"\"”»";

// The length of a mark of seconds or inches at a position: 1 (", ″, ”), 2 ('', ’’), or 0 if none stands there.
size_t double_prime_at(std::u32string_view text, size_t position);

// Whether the double mark at a position right after a number (", ″, ”, '') marks inches or seconds rather than a
// quotation: a mark another quotation mark follows (55""), and the inches of feet and inches (5'5"); else only with no
// quotation open before it („7×7″ closes one) and, but for ″, no name before the number (27" monitor, but Redmi 7”).
bool is_inch_mark(std::u32string_view text, size_t position);

// Whether a double quotation is open before a position: its quotation marks counted, inch and seconds marks skipped.
bool in_double_quotation(std::u32string_view text, size_t position);

// Whether a number starting at a position is a temperature: a degree sign follows it, possibly after a space
// (15 °C, 7℃).
bool is_degrees_after(std::u32string_view text, size_t position);

/**
 * The character helpers and the substitution pass of the languages that scan their text by hand, a character at a
 * time (ja, zh, ko). A language may declare its own variant of one, which hides the shared one.
 */
namespace cjk {

// An ASCII or full-width digit.
inline bool is_digit(char32_t c) {
  return (c >= U'0' && c <= U'9') || (c >= U'０' && c <= U'９');
}

// An ASCII letter.
inline bool is_letter(char32_t c) {
  return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z');
}

// The character at i, or 0 past the end.
inline char32_t at(std::u32string_view s, size_t i) {
  return i < s.size() ? s[i] : 0;
}

// The nth character before i (the one right before it by default), or 0 before the start or past the end.
inline char32_t before(std::u32string_view s, size_t i, size_t n = 1) {
  return i >= n && i - n < s.size() ? s[i - n] : 0;
}

inline bool starts_with(std::u32string_view s, size_t i, std::u32string_view word) {
  return i <= s.size() && s.substr(i).starts_with(word);
}

inline bool is_one_of(char32_t c, std::u32string_view characters) {
  return c != 0 && characters.find(c) != std::u32string_view::npos;
}

// Length of the digit run starting at i.
size_t digits_at(std::u32string_view s, size_t i);

// A number can start at i: no letter, digit, point, or comma after a digit is written right before it.
bool free_before(std::u32string_view s, size_t i);

// A match at a position: its length, and the words in its place (nullopt to keep it as written).
struct Reading {
  size_t length;
  std::optional<std::u32string> words;
};

// One pass: replaces every reading left to right, like re.sub(). `read` returns the reading at a position, if any.
template <typename Read>
void substitute(text::Document& draft, Read read) {
  std::u32string_view text = draft.text();
  for (size_t i = 0; i < text.size();) {
    auto reading = read(text, i);
    if (!reading) {
      i++;
      continue;
    }
    if (reading->words) {
      draft.replace({i, i + reading->length}, std::move(*reading->words));
    }
    i += reading->length;
  }
  draft.commit();
}

} // namespace cjk

} // namespace verbalis::numbers
