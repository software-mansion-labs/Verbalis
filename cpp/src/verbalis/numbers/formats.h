#pragma once

#include <verbalis/text/scan.h>

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::numbers {

using text::Keys;

// How a numeric date is written in a language: 12.05.2024, 12/05/24, 1. 5.
struct DateFormat {
  std::u32string separators = U"/";   // Between its parts: the same one twice in a date
  std::u32string boundaries = U".,/"; // Besides letters, what may not precede it (or a digit after it)
  bool year_required = true;
  bool day_first = true;  // Without a year, a slashed day above 12 and its month are a date: 23/09 (see is_day_month)
  bool short_year = true; // Two-digit years: 12/05/24
  bool closing_separator = false; // A separator also closes the month: 1.5. and 1.5.2024
  bool spaced = false;            // An optional space after the day: 12. 5.
  Keys suffixes{};                // Abbreviations after the year: 2024 r.
  // A two-digit year below the pivot is in the 2000s (24: 2024); one from it on is in the 1900s (98: 1998) with
  // full_years, and stays as written (98) without
  int year_pivot = 30;
  bool full_years = false;
  // The names of the months, lowercase: a month may be written as its name or its first three letters or more, in
  // any case (23/Ago/2013, 06-jun-2012)
  std::vector<std::u32string> months{};
};

// 12/05/20, 12/05/2020: with slashes, the day first, and a year of two or four digits; for the languages whose own
// format leaves it (dots only, or no two-digit year, so that 1.2.22 and 7-9-13 stay as they are)
inline const DateFormat kSlashDateFormat = {.boundaries = U".,/-"};

// How a phone number is written: its groups of digits and what separates them.
struct PhoneFormat {
  std::vector<std::pair<size_t, size_t>> groups; // Length range of each group of digits
  std::u32string separators = U"-";
  bool optional_separators = false; // 0612345678 as well as 06 12 34 56 78
  std::u32string prefix{};          // An optional literal start: "1-"
  bool parenthesized = false;       // The first group in parentheses, then an optional space: (555) 123-4567
  bool leading_zero = false;
  std::u32string boundaries = U"-"; // Besides letters, what may not stand right before it
  std::u32string closing = U"-";    // Besides letters, what may not stand right after it
};

// 0800 123 456, 06 12 34 56 78: a leading zero, then two to four more groups after spaces; a phone number in every
// language, after its own formats. The longest first, so that no shorter one takes the start of a longer number.
inline const std::vector<PhoneFormat> kSpacedPhoneFormats = [] {
  std::vector<PhoneFormat> formats;
  for (size_t groups = 5; groups >= 3; --groups) {
    PhoneFormat format{.groups = {{2, 5}}, .separators = U" ", .leading_zero = true};
    format.groups.resize(groups, {2, 4});
    formats.push_back(format);
  }
  return formats;
}();

// How a suffix marks a number: 21st, 1 º, 90's, 2020 r.
struct SuffixFormat {
  bool space = false;                // An optional space before the suffix
  bool word_end = true;              // No word character may follow the suffix
  bool apostrophes = false;          // '90s, 90's: optional apostrophes before the number and the suffix
  std::u32string boundaries = U".,"; // Besides letters, what may not stand right before the number
  bool sentence_dot = false;         // A dot closing the suffix is left to a sentence it also closes
};

// How a language reads numbers written with prime marks: 3'16", 5'9", 23″ (see PrimePattern).
struct PrimeFormat {
  // Lowercase words of a text which make its minutes and seconds (3'16") and a lone 23″ a time; without one, they are
  // left as written and a lone 23″ is inches.
  std::unordered_set<std::u32string> cues{};
  bool feet = false; // 5'9" is feet and inches, and a lone 400' is feet
  // Lowercase words among the three before or after a lone 10' which make it minutes: durante más de 10', aos 6′ do
  // segundo tempo; without one, it is left as written.
  std::unordered_set<std::u32string> minutes{};
  // Lowercase words among the eight before or the three after a 5'5" which make it feet and inches when no word of
  // the text is one of the cues: Mam 5'5" wzrostu, Er ist 6'2" groß.
  std::unordered_set<std::u32string> heights{};
};

// How numbers are written in a language, read by the generic patterns.
// Fractions with their own words, by numerator and denominator: 1/2 -> half
using Fractions = std::map<std::pair<uint64_t, uint64_t>, std::u32string>;

// The words which mark a Roman numeral as a number in a language (lowercase, as Context reads them).
struct RomanCues {
  std::unordered_set<std::u32string> names{}; // A name before it takes a regnal number: Henry VIII, Jan Paweł II
  std::unordered_set<std::u32string> before;  // A noun before it, which it numbers: chapter IV, siglo XXI
  std::unordered_set<std::u32string> after;   // A noun after it, which it numbers: XXI wieku, II Guerra Mundial
};

struct Notation {
  std::u32string group_separators;   // 1.000, 1 000, 1,000
  std::u32string decimal_separators; // 1,5, 1.5
  std::u32string time_separators;    // 18:30, 18.30, 18h30
  Keys time_suffixes{};              // pm, Uhr, h
  Keys currencies;                   // $, zł, EUR
  Keys scales;                       // million, mln, k
  Keys units;                        // km, kg, °C
  bool fractions = false;            // Whether 3/4 reads as a fraction
  bool short_seasons = false;        // Whether the short year of a season reads short: 2005-06, ... six (else ... 2006)
  // What an amount is counted by after a slash, and its words: the h of 5 km/h, "per hour"
  std::unordered_map<std::u32string, std::u32string> per{};
  // Whether an s after a whole number is seconds (40s, 40 s); where it is a plural or a decade (the 80s, 500s), only
  // a decimal takes it (11.08 s)
  bool whole_seconds = true;
  std::u32string dimension_signs = U"x×"; // The signs between dimensions: 1920x1080, and in Greek 40 Χ 30
  // Lowercase words before a pair of numbers which make it a code, not a range: number 2026-77 (see HyphenCodePattern)
  Keys code_cues{};
  // Starts of lowercase words, among the two before or after 1:42 or 2:03:45, which make it a duration (see
  // DurationCuePattern): dauerte, lasted, durée
  Keys duration_cues{};
  // Lowercase pairs "cue link": a word, then the start of a word right before 1:42 or 2:03:45, with at most two words
  // between them, which make it a duration: duur van 3:47, Dauer der Aufnahme beträgt 12:40. A word between which
  // also starts with the link breaks the pair: استمر الاجتماع حتى الساعة 13:00 is a clock time.
  Keys duration_phrases{};
  // Words for minutes after 48:12 which make it a duration of minutes and seconds, and which it reads: 48:12 Minuten
  Keys minute_words{};
  // Lowercase words before a two-part number which make it a version, besides kVersionNames: Version 2.4
  std::unordered_set<std::u32string> versions{};
};

// Lowercase names of software and standards, after which a two-part number is a version in every language: Node
// 20.11, macOS 15.1
inline const std::unordered_set<std::u32string> kVersionNames = {
    U"node",   U"node.js", U"nodejs",  U"macos",   U"ios",    U"ipados",  U"watchos",   U"android",
    U"python", U"java",    U"php",     U"perl",    U"kernel", U"linux",   U"ubuntu",    U"debian",
    U"fedora", U"chrome",  U"firefox", U"kotlin",  U"django", U"laravel", U"bluetooth", U"usb",
    U"http",   U"tls",     U"cuda",    U"openssl", U"gcc",    U"npm",     U"gradle",    U"typescript"};

// The keys of a table, for a Notation built out of a language's constants.
template <typename Table>
Keys keys_of(const Table& table) {
  Keys keys;
  keys.reserve(table.size());
  for (const auto& [key, value] : table) {
    keys.emplace_back(key);
  }
  return keys;
}

} // namespace verbalis::numbers
