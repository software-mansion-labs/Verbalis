#pragma once

#include "formats.h"
#include "match.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::numbers {

using text::Keys;

// Recognizes one kind of numeric expression at a given position of a text.
class Pattern {
public:
  explicit Pattern(Kind kind) : kind_(kind) {}
  virtual ~Pattern() = default;

  Kind kind() const { return kind_; }

  /**
   * Matches the expression starting at given position, if there is one.
   * @param text the text, as rewritten by the patterns before.
   * @param position where the expression has to start.
   */
  virtual std::optional<Match> match(std::u32string_view text, size_t position) const = 0;

private:
  Kind kind_;
};

/**
 * Patterns of numeric expressions
 *
 * Generic patterns are added for every language and read its Notation.
 * Configurable patterns (dates, phones, suffixes) are added by each language with its own format.
 */

// ----------------------------
// ----- Generic patterns -----
// ----------------------------

// The generic patterns of a language.
std::vector<std::unique_ptr<Pattern>> generic_patterns(const Notation& notation);

// 2003-03: a year and its month; not a range of years, whose end is later (2003-04)
class YearMonthPattern : public Pattern {
public:
  YearMonthPattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};
// Where a phone number of the generic forms that starts at a position ends: the digits after a plus, which the
// symbols may have said already (+48 123 456 789), or a leading zero and groups after spaces (0800 123 456); the
// position if none does. For the languages without patterns.
size_t phone_end(std::u32string_view text, size_t position, bool after_plus);

// 2024-05-12: an ISO date. Its numbers are ordered as day, month, year.
class IsoDatePattern : public Pattern {
public:
  IsoDatePattern() : Pattern(Kind::DATE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// Whether a word before a number makes a two-part number a version: Node 20.11, Version 2.4 (see Notation::versions).
bool is_version_word(std::u32string_view word, const Notation& notation);

// 3.8.10, 10.0.0.51, and v2.4 or Node 20.11 after a version word; a chain of thousands groups (1.000.000) is left to
// numbers.
class VersionPattern : public Pattern {
public:
  explicit VersionPattern(const Notation& notation) : Pattern(Kind::VERSION), notation_(notation) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

// The " - " of 5 - 3, and the minus sign of 7 − 3 and 7−3.
class DifferencePattern : public Pattern {
public:
  DifferencePattern() : Pattern(Kind::DIFFERENCE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// The "-" of 1-2=5 or 1- 2 = 5: the minus of an equation, not a range.
class EquationMinusPattern : public Pattern {
public:
  EquationMinusPattern() : Pattern(Kind::DIFFERENCE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// The "+" of 2 + 2 or 90+6, with the spaces around it.
class SumPattern : public Pattern {
public:
  SumPattern() : Pattern(Kind::SUM) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

/**
 * CS-2026-0813, 2026-118-4409, Nr. 2026-0417: groups of digits and Latin letters joined by hyphens, which make a code
 * rather than a range: a group that starts with a capital or has one before a digit (HP-V2-114, ORD-9Q2-77L), three
 * groups or more, or two groups of digits whose second has a leading zero and three digits or more, or whose first has
 * three digits or more after a "#" or a cue word (Notation::code_cues); not a token that a word closes
 * (14-29-jährigen), which stays a range. RangePattern leaves the hyphens of every such code; this one matches a code of
 * digits only, whose numbers are its groups, and leaves one with letters to CodePattern.
 */
class HyphenCodePattern : public Pattern {
public:
  explicit HyphenCodePattern(const Notation& notation) : Pattern(Kind::CODE), cues_(notation.code_cues) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys cues_;
};

// The "-" of 10-15 and 2020-2022. Its numbers are the digits on both sides.
class RangePattern : public Pattern {
public:
  // @param code_cues see Notation::code_cues: a range is never the hyphen of a code (see HyphenCodePattern)
  explicit RangePattern(Keys code_cues = {}) : Pattern(Kind::RANGE), cues_(std::move(code_cues)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys cues_;
};

// The "-" or " - " of 50%-70% and 50 % - 70 %: a range of percentages, not the sign of the second (but 5% -3% and
// 5%, -3% are). Its numbers are the percentages on both sides.
class PercentRangePattern : public Pattern {
public:
  explicit PercentRangePattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

// 2005-06, 1999/00: a year and a short later year which a range or a fraction would read as written (zero six, zero
// zero): one with a leading zero, or the next one into the next century. Its span takes the mark and the short year; its second number is the full year (2006, 2000), or with
// Notation::short_seasons the short one without its leading zero (6), but the full year into the next century (2000).
class SeasonPattern : public Pattern {
public:
  explicit SeasonPattern(const Notation& notation) : Pattern(Kind::RANGE), short_(notation.short_seasons) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  bool short_;
};

// 1 000-2 000: a range of two numbers grouped by spaces, in a language whose numbers aren't (see generic_patterns),
// which would read 000 digit by digit. Its span takes both numbers.
class GroupedRangePattern : public Pattern {
public:
  GroupedRangePattern() : Pattern(Kind::RANGE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// The "x" of 1920x1080, or of 3 m x 4 m (the units are left to UnitPattern).
class DimensionPattern : public Pattern {
public:
  explicit DimensionPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys units_;
  std::u32string signs_;
};

// 3/4, and 3 1/2: its numbers are then the whole number, the numerator, and the denominator.
class FractionPattern : public Pattern {
public:
  FractionPattern() : Pattern(Kind::FRACTION) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  // A fraction without a whole number: 3/4
  static std::optional<Match> simple(std::u32string_view text, size_t position);
};

// 14:30:05: hours, minutes, and seconds
class SecondsPattern : public Pattern {
public:
  /**
   * @param suffixes words which may follow it, after an optional space, as part of it: 02:02:23 Uhr.
   * @param loose takes seconds above 59, but no time right after a colon.
   */
  explicit SecondsPattern(Keys suffixes = {}, bool loose = false)
      : Pattern(Kind::TIME), suffixes_(std::move(suffixes)), loose_(loose) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys suffixes_;
  bool loose_;
};

/**
 * 1'27"23, 2h11'13", 23"42, 5'9", 18'': a time or a length written with prime marks.
 *
 * A time is a TIME match with the separator ′. Its unit is the unit of its first number, "h", "min", or "s", and each
 * number after it counts the next one; the digits after the seconds mark (23"42) are the fraction of the seconds.
 * Feet and inches (5'9") are a TIME match of the unit "ft". A lone number of inches (18'') is a UNIT match of the
 * unit ″, and of feet (400'), of "ft".
 */
class PrimePattern : public Pattern {
public:
  PrimePattern(const Notation& notation, PrimeFormat format)
      : Pattern(Kind::TIME),
        decimals_(notation.decimal_separators),
        inches_(std::ranges::find(notation.units, U"″") != notation.units.end()),
        cues_(std::move(format.cues)),
        feet_(format.feet),
        minutes_(std::move(format.minutes)),
        heights_(std::move(format.heights)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  // Whether a word of a text is one of the cues
  static bool cued(std::u32string_view text, const std::unordered_set<std::u32string>& cues);

  std::u32string decimals_;
  bool inches_; // Whether the language reads inches (a lone 18″)
  std::unordered_set<std::u32string> cues_;
  bool feet_;
  std::unordered_set<std::u32string> minutes_;
  std::unordered_set<std::u32string> heights_;
};

/**
 * 1:42, 2:03:45, 48:12 Minuten: minutes and seconds, or hours, minutes and seconds, which a duration cue among the
 * two words before or after makes a duration (Notation::duration_cues), or a word for minutes right after it
 * (Notation::minute_words), which it takes. A TIME match with the separator ′, as PrimePattern makes; numbers which
 * are zero at its end are left out, and leading zeros dropped: 2:05:00 is two hours five minutes.
 */
class DurationCuePattern : public Pattern {
public:
  explicit DurationCuePattern(const Notation& notation)
      : Pattern(Kind::TIME),
        cues_(notation.duration_cues),
        phrases_(notation.duration_phrases),
        minutes_(notation.minute_words) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys cues_;
  Keys phrases_;
  Keys minutes_;
};

// 9h-17h, 9-17h: a range of whole hours, a TIME match with the separator '-' and the numbers of its two hours
class HourRangePattern : public Pattern {
public:
  HourRangePattern() : Pattern(Kind::TIME) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// 07°19', 43°39'38": degrees with minutes, and maybe seconds. A TIME match with the separator °: its numbers are the
// degrees, the minutes, and the seconds.
class CoordinatePattern : public Pattern {
public:
  /**
   * @param compass letters which may follow it, after an optional space, as its suffix (39°29'43N); seconds before one
   * need no ″.
   */
  explicit CoordinatePattern(Keys compass = {}) : Pattern(Kind::TIME), compass_(std::move(compass)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys compass_;
};

// XIXe, XIIवीं: an ordinal written in Roman numerals, with a suffix; one letter only if it is I, V or X.
class RomanOrdinalPattern : public Pattern {
public:
  explicit RomanOrdinalPattern(Keys suffixes) : Pattern(Kind::ORDINAL), suffixes_(std::move(suffixes)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys suffixes_;
};

// 1,000th, 1.000.º, 1 001.ᵉʳ: an ordinal of a grouped number
class GroupedOrdinalPattern : public Pattern {
public:
  GroupedOrdinalPattern(Keys suffixes, std::u32string group_separators)
      : Pattern(Kind::ORDINAL), suffixes_(std::move(suffixes)), group_separators_(std::move(group_separators)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys suffixes_;
  std::u32string group_separators_;
};

// The "/" of 4,2/5 and 4.5/10: a rating, a decimal out of 5, 10, 20, or 100.
class RatingPattern : public Pattern {
public:
  explicit RatingPattern(const Notation& notation) : Pattern(Kind::RATING), decimals_(notation.decimal_separators) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  std::u32string decimals_;
};

// The minus of -5.
class SignPattern : public Pattern {
public:
  // @param prefixes what may stand between the minus and the number, with a space or not: -R$ 50, -%5
  explicit SignPattern(Keys prefixes = {}) : Pattern(Kind::SIGN), prefixes_(std::move(prefixes)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys prefixes_;

  /**
   * Whether a hyphen after a word and a space joins the number to the word rather than signs it: after an acronym
   * (COVID -19, but GMT -4), before a year (Enhogar -2016), or opening a dash pair (por décimo -1.000 euros la serie-).
   */
  static bool joins(std::u32string_view text, size_t position);
};

// 18:30, 10.30 pm, 21h30: hours and minutes, with an optional suffix.
class TimePattern : public Pattern {
public:
  explicit TimePattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  // Whether a comma before a position follows a suffix: 11:20AM,2:40PM
  bool after_suffix(std::u32string_view text, size_t position) const;
  // Whether a time may end at a position: not a longer number, nor a measure (1.30 min), unless a suffix closes it
  bool ends_at(std::u32string_view text, size_t position, bool suffixed = false) const;

  std::u32string separators_;
  Keys suffixes_;
  Keys measures_;
};

// 7pm, 18 Uhr, 21h: an hour marked by its suffix.
class HourPattern : public Pattern {
public:
  explicit HourPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys suffixes_;
};

// The ":" of 2:1.
class ScorePattern : public Pattern {
public:
  ScorePattern() : Pattern(Kind::SCORE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// $5, EUR 560, € 1,5 million: a currency symbol or code before an amount.
class PrefixedMoneyPattern : public Pattern {
public:
  // @param words currencies written as words which also precede an amount: USD 5
  explicit PrefixedMoneyPattern(const Notation& notation, const Keys& words = {});

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
  Keys currencies_; // Symbols and codes, not words
  Keys per_;
};

// 50$, 12,99 zł, 10-15 €, 3 mln zł: an amount, possibly a range, followed by its currency.
class MoneyPattern : public Pattern {
public:
  explicit MoneyPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
  Keys per_;
};

// 3 mln, 500k, 1.5 million
class ScalePattern : public Pattern {
public:
  explicit ScalePattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

// 20%, 10-15 %, 8%ige
class PercentPattern : public Pattern {
public:
  explicit PercentPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

// 5 kg, 10-15 km, 230 V; a unit of a single capital letter only after a space.
class UnitPattern : public Pattern {
public:
  explicit UnitPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
  Keys letters_; // Units of a single capital letter (W, V)
  Keys per_;
};

// 21-year-old, 45-metrowe: a number joined to a word by a hyphen.
class CompoundPattern : public Pattern {
public:
  explicit CompoundPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

/**
 * 1Z 999 AA1 01 2345 6784, 20 4471 0092: a code of groups of digits and capitals between single spaces, read group by
 * group (a CODE match with the separator ' '): four groups or more, with one that mixes letters and digits and one of
 * digits only, or three groups or more of digits, with one of three digits or more that has a leading zero, which
 * neither a number grouped by spaces (1 430 000) nor a phone number in pairs (44 97 03) is.
 */
class SpacedCodePattern : public Pattern {
public:
  SpacedCodePattern() : Pattern(Kind::CODE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// MP3, A380, COVID-19, H.264: a token mixing letters and digits. A number starting it keeps its decimal comma, where
// the notation has one: 6,3procent.
class CodePattern : public Pattern {
public:
  explicit CodePattern(const Notation& notation) : Pattern(Kind::CODE), notation_(notation) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

// 42, 1 000,5, .5: any other number.
class NumberPattern : public Pattern {
public:
  explicit NumberPattern(const Notation& notation);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Notation notation_;
};

// ---------------------------------
// ----- Configurable patterns -----
// ---------------------------------

// A numeric date. Its numbers are ordered as day, month and year (if written).
class DatePattern : public Pattern {
public:
  explicit DatePattern(DateFormat format);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  // The date without (zero) or with its year, if it starts and ends at a valid position
  std::optional<Match> complete(std::u32string_view text, Match date, size_t position) const;

  DateFormat format_;
};

// +48 600 123 456, +1 (555) 123-4567: a phone number with a country code. Its numbers are the code, then the groups.
class InternationalPhonePattern : public Pattern {
public:
  InternationalPhonePattern() : Pattern(Kind::INTERNATIONAL_PHONE) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;
};

// A phone number. Its numbers are its groups of digits.
class PhonePattern : public Pattern {
public:
  explicit PhonePattern(PhoneFormat format);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  // The phone number starting with its first group at a position
  std::optional<Match> groups_at(std::u32string_view text, size_t start, size_t position) const;

  PhoneFormat format_;
};

// Digits followed by a suffix from a table.
class SuffixPattern : public Pattern {
public:
  SuffixPattern(Kind kind, Keys suffixes, SuffixFormat format = {});

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys suffixes_;
  SuffixFormat format_;
};

// A Roman numeral as a word of its own: VIII, XXI, IV.; one letter only if it is I, V or X. Its number holds its value.
// Whether it is a number, and how it reads, is left to the reading (see roman_role): CD and MX are mostly not.
class RomanPattern : public Pattern {
public:
  /**
   * @param dot also takes a dot closing it, as German ordinals do (Ludwig XIV. regierte), unless the text ends there.
   * @param suffixes words which may follow it, after an optional space, as part of it: XIX w.
   */
  explicit RomanPattern(bool dot = false, Keys suffixes = {})
      : Pattern(Kind::ROMAN), dot_(dot), suffixes_(std::move(suffixes)) {}
  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  bool dot_;
  Keys suffixes_;
};

// 3.-4., 17. - 18.: a range of two ordinals of one or two digits. Its separator is '-'.
class OrdinalRangePattern : public Pattern {
public:
  // @param marks what follows each number, its suffix: the dot, or 1.º-3.º
  explicit OrdinalRangePattern(Keys marks = {U"."}) : Pattern(Kind::ORDINAL), marks_(std::move(marks)) {}

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  Keys marks_;
};

// 3. Platz, 55. sesję: an ordinal written as digits with a dot, followed by a word.
class DotOrdinalPattern : public Pattern {
public:
  /**
   * @param before_punctuation also before a comma or at the end of the text: lat 70., Punkt 3.
   * @param sentence_dot leaves the dot to a sentence it also closes.
   */
  explicit DotOrdinalPattern(bool before_punctuation = false, bool sentence_dot = false);

  std::optional<Match> match(std::u32string_view text, size_t position) const override;

private:
  bool before_punctuation_;
  bool sentence_dot_;
};

} // namespace verbalis::numbers
