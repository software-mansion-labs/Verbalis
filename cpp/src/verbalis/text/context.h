#pragma once

#include "document.h"

#include <string>
#include <string_view>
#include <vector>

namespace verbalis::text {

// Punctuation stripped from the words around a match
inline constexpr std::u32string_view kPunctuation = U".,;:!?\"'()[]«»„“”…।॥";

/**
 * The surroundings of a span of a text: the words before and after it.
 * 
 * A word the span starts or ends inside of counts with its part outside the span.
 */
class Context {
public:
  Context() = default;
  Context(std::u32string_view text, Span span);

  /**
   * The k-th word before the span, lowercased and without surrounding punctuation.
   * Empty if there is no such word.
   */
  std::u32string before(size_t k = 1) const;

  /**
   * The k-th word after the span, case kept, without surrounding punctuation.
   * Empty if there is no such word, or if a punctuation mark directly follows the span.
   */
  std::u32string after(size_t k = 1) const;

  std::u32string_view head() const; // The text before the span
  std::u32string_view tail() const; // The text after the span
  std::u32string_view text() const; // The span itself

  Span span() const { return span_; }

private:
  std::u32string_view text_;
  Span span_;
};

// Whitespace-separated words of a text, like Python's str.split().
std::vector<std::u32string_view> words_of(std::u32string_view text);

// The first n words of words_of(text), scanning no further than the n-th.
std::vector<std::u32string_view> first_words(std::u32string_view text, size_t n);

// The last n words of words_of(text), in order, scanning back from the end no further than the n-th.
std::vector<std::u32string_view> last_words(std::u32string_view text, size_t n);

// The first words of a text, or the last with from_end, in a window that doubles from 8 words until done accepts it
// or it holds them all. done sees every window, the returned one last, so it may keep what it finds there.
template <typename Done>
std::vector<std::u32string_view> words_until(std::u32string_view text, Done done, bool from_end = false) {
  for (size_t count = 8;; count *= 2) {
    auto words = from_end ? last_words(text, count) : first_words(text, count);
    if (done(words) || words.size() < count) {
      return words;
    }
  }
}

// A word without the punctuation around it.
std::u32string_view stripped(std::u32string_view word);

} // namespace verbalis::text
