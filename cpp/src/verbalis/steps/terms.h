#pragma once

#include <verbalis/text/document.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/scan.h>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace verbalis::steps {

using text::Document;
using text::Keys;
using text::Readings;
using text::Span;

// The words between the parts of a web address.
struct WebWords {
  std::u32string dot;        // example dot com
  std::u32string at;         // jan at example dot com
  std::u32string slash;      // example dot com slash news
  std::u32string hyphen;     // my hyphen site dot com; the hyphen stays as written if empty
  std::u32string underscore; // jan underscore nowak at example dot com; stays as written if empty
  // C colon backslash Users: paths (/home/desktop, C:\Users) and file names (report.pdf) stay as written if empty
  std::u32string backslash{};
  std::u32string colon{};
  std::u32string tilde{}; // ~/.config: tilde slash dot config; a path from the home folder stays as written if empty
  // Also read a relative path of lowercase words (home/desktop, upgrade / update), not only one to a file name
  bool word_paths = false;
  std::vector<std::u32string> digits; // The names of the digits 0-9, read one by one: covid one nine dot gov
  bool cut = false; // Read an address cut at its first dot, as sentence splitters leave it: https://www. -> w w w dot
  bool cut_bare = false;         // With cut, leave that dot as written, a full stop: https://mlb. -> mlb.
  std::u32string www = U"w w w"; // The first label www
  std::unordered_map<std::u32string, std::u32string> labels{}; // Labels read otherwise than as written: pl -> pe el
  bool numbers = false; // Keep each run of digits whole, for the numbers step to read: hkc22 -> hkc 22
  bool lone_numbers =
      false; // With numbers, keep whole only a run of up to 4 digits no letter touches: festa-25, but 12df and 33479 digit by digit
  std::unordered_set<std::u32string> domains{}; // More top-level domains that make a bare host an address: sme.sk
  bool scheme = false; // Read the scheme, with colon and slash: https colon slash slash example dot com
};

// The terms of a language: written forms which are not said as written.
struct Terms {
  // nr -> numer before a number; St. -> Saint before a name, Street otherwise
  Readings abbreviations{};
  WebWords web;
  // Abbreviations whose dot may also close a sentence before a capital: etc. The, 1st St. About
  std::unordered_set<std::u32string> closing{};
  // The units the numbers step reads, and its per-units: an abbreviation among them stays as written after a number or
  // a slash (1 m², 10 €/m², 12 kr./stk.), for the numbers step to read with its number
  const Keys* units = nullptr;
  const std::unordered_map<std::u32string, std::u32string>* per = nullptr;
  // Abbreviations which end a capitalized compound of at least 4 more letters: Hauptstr. -> Hauptstraße
  std::vector<std::pair<std::u32string, std::u32string>> suffixes{};
};

// Adds the ranges of weekdays, by their abbreviations with or without dots (Mon.-Fri., Mon. - Fri., Mon-Fri -> from
// Monday to Friday), and lets the dot of a weekday or a range close a sentence: until Fri. He left. days pairs each
// abbreviation, without its dot, with the name it takes in a range.
void add_weekdays(Terms& terms, const std::vector<std::pair<std::u32string, std::u32string>>& days,
                  std::u32string_view from, std::u32string_view to);

/**
 * Handles non-numeric and non-symbolic terms.
 * 
 * Example: web addresses (www.example.com/news, jan@example.com), abbreviations (nr 5, e.g.).
 */
class TermReader {
public:
  explicit TermReader(Terms terms);

  void apply(Document& document) const;

private:
  // A term found in a text, with its words
  struct Term {
    Span span;
    std::u32string words;
  };

  // https://www.example.com/news, jan.kowalski@example.pl: its parts joined with the words of the separators
  std::optional<Term> read_address(std::u32string_view text, size_t position) const;

  // /home/desktop, C:\Users\HP, home/desktop, report.pdf: a path or a file name, with its separators read
  std::optional<Term> read_path(std::u32string_view text, size_t position) const;

  // @wezyr1986: a handle with digits, which read one by one
  std::optional<Term> read_handle(std::u32string_view text, size_t position) const;

  // 3f2504e0-4f89-11d3-9a0c-0305e82c3301: a UUID, character by character with the names of the digits
  std::optional<Term> read_uuid(std::u32string_view text, size_t position) const;

  // The longest abbreviation at a position with a reading in its context
  std::optional<Term> read_abbreviation(std::u32string_view text, size_t position) const;

  // Hauptstr.: a capitalized word ending with one of the suffixes
  std::optional<Term> read_suffix(std::u32string_view text, size_t position) const;

  Terms terms_;
  Keys keys_; // Of the abbreviations
};

} // namespace verbalis::steps
