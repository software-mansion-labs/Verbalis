#include "context.h"
#include "strings.h"
#include "unicode.h"

#include <algorithm>

namespace verbalis::text {


Context::Context(std::u32string_view text, Span span, WordIndex* index) : text_(text), span_(span), index_(index) {}

std::u32string Context::before(size_t k) const {
  // Walk back over k words of the head
  std::u32string_view head = this->head();
  size_t end = head.size();
  for (; k > 0; --k) {
    while (end > 0 && unicode::isspace(head[end - 1])) {
      end--;
    }
    if (end == 0) {
      return U"";
    }
    size_t begin = end;
    while (begin > 0 && !unicode::isspace(head[begin - 1])) {
      begin--;
    }
    if (k == 1) {
      return strings::to_lower(stripped(head.substr(begin, end - begin)));
    }
    end = begin;
  }

  return U"";
}

std::u32string Context::after(size_t k) const {
  std::u32string_view tail = this->tail();
  if (!tail.empty() && strings::contains(kPunctuation, tail[0])) {
    return U"";
  }

  // Walk forward over k words of the tail
  size_t begin = 0;
  for (; k > 0; --k) {
    while (begin < tail.size() && unicode::isspace(tail[begin])) {
      begin++;
    }
    if (begin == tail.size()) {
      return U"";
    }
    size_t end = begin;
    while (end < tail.size() && !unicode::isspace(tail[end])) {
      end++;
    }
    if (k == 1) {
      return std::u32string(stripped(tail.substr(begin, end - begin)));
    }
    begin = end;
  }
  return U"";
}

std::u32string_view Context::head() const {
  return text_.substr(0, span_.begin);
}

std::u32string_view Context::tail() const {
  return text_.substr(span_.end);
}

std::u32string_view Context::text() const {
  return text_.substr(span_.begin, span_.end - span_.begin);
}

bool Context::any_word(const void* key, const WordTest& test) const {
  if (index_ == nullptr) {
    return std::ranges::any_of(words_of(head()), test) || std::ranges::any_of(words_of(tail()), test);
  }
  // A word the span cuts counts with its part outside the span; the index holds the words wholly outside it
  auto cut = [&](size_t at) {
    return at > 0 && at < text_.size() && !unicode::isspace(text_[at - 1]) && !unicode::isspace(text_[at]);
  };
  if (cut(span_.begin)) {
    size_t begin = span_.begin;
    while (begin > 0 && !unicode::isspace(text_[begin - 1])) {
      begin--;
    }
    if (test(text_.substr(begin, span_.begin - begin))) {
      return true;
    }
  }
  if (cut(span_.end)) {
    size_t end = span_.end;
    while (end < text_.size() && !unicode::isspace(text_[end])) {
      end++;
    }
    if (test(text_.substr(span_.end, end - span_.end))) {
      return true;
    }
  }
  const auto& words = index_->accepted(key, test);
  return words && (words->first.end <= span_.begin || words->second.begin >= span_.end);
}

const std::optional<std::pair<Span, Span>>& WordIndex::accepted(const void* key, const WordTest& test) {
  auto [it, added] = accepted_.try_emplace(key);
  if (!added) {
    return it->second;
  }
  // Each scan stops at the first word test accepts from its end of the text
  std::optional<Span> first;
  for (size_t begin = 0; begin < text_.size() && !first;) {
    if (unicode::isspace(text_[begin])) {
      begin++;
      continue;
    }
    size_t end = begin;
    while (end < text_.size() && !unicode::isspace(text_[end])) {
      end++;
    }
    if (test(text_.substr(begin, end - begin))) {
      first = Span{begin, end};
    }
    begin = end;
  }
  if (!first) {
    return it->second;
  }
  Span last = *first;
  for (size_t end = text_.size(); end > first->end;) {
    if (unicode::isspace(text_[end - 1])) {
      end--;
      continue;
    }
    size_t begin = end;
    while (begin > 0 && !unicode::isspace(text_[begin - 1])) {
      begin--;
    }
    if (test(text_.substr(begin, end - begin))) {
      last = {begin, end};
      break;
    }
    end = begin;
  }
  it->second = {*first, last};
  return it->second;
}

std::vector<std::u32string_view> words_of(std::u32string_view text) {
  return first_words(text, text.size());
}

std::vector<std::u32string_view> first_words(std::u32string_view text, size_t n) {
  std::vector<std::u32string_view> words;

  for (size_t i = 0; i < text.size() && words.size() < n;) {
    if (unicode::isspace(text[i])) {
      i++;
      continue;
    }
    size_t end = i;
    while (end < text.size() && !unicode::isspace(text[end])) {
      end++;
    }
    words.push_back(text.substr(i, end - i));
    i = end;
  }

  return words;
}

std::vector<std::u32string_view> last_words(std::u32string_view text, size_t n) {
  std::vector<std::u32string_view> words;

  for (size_t end = text.size(); words.size() < n;) {
    while (end > 0 && unicode::isspace(text[end - 1])) {
      end--;
    }
    if (end == 0) {
      break;
    }
    size_t begin = end;
    while (begin > 0 && !unicode::isspace(text[begin - 1])) {
      begin--;
    }
    words.push_back(text.substr(begin, end - begin));
    end = begin;
  }
  std::ranges::reverse(words);

  return words;
}

std::u32string_view stripped(std::u32string_view word) {
  size_t begin = word.find_first_not_of(kPunctuation);
  if (begin == std::u32string_view::npos) {
    return U"";
  }

  size_t end = word.find_last_not_of(kPunctuation);

  return word.substr(begin, end - begin + 1);
}

} // namespace verbalis::text
