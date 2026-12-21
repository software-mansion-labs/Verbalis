import type { Span } from "./document.ts";
import { contains, str, toLower, type Text } from "./strings.ts";
import { isSpace } from "./unicode.ts";

// Punctuation stripped from the words around a match
export const PUNCTUATION = ".,;:!?\"'()[]«»„“”…।॥";

// A test of one word
export type WordTest = (word: Text) => boolean;

/**
 * The first and the last word of one text that each test accepts, found once for all the matches in it, not once
 * per match.
 */
export class WordIndex {
  readonly #text: Text;
  readonly #accepted = new Map<unknown, [Span, Span] | undefined>();

  constructor(text: Text) {
    this.#text = text;
  }

  // The first and the last word of the text that test accepts, if any. key names the test: one key, one test.
  accepted(key: unknown, test: WordTest): [Span, Span] | undefined {
    if (this.#accepted.has(key)) {
      return this.#accepted.get(key);
    }
    this.#accepted.set(key, undefined);
    // Each scan stops at the first word test accepts from its end of the text
    const text = this.#text;
    let first: Span | undefined;
    for (let begin = 0; begin < text.length && first === undefined;) {
      if (isSpace(text[begin])) {
        begin++;
        continue;
      }
      let end = begin;
      while (end < text.length && !isSpace(text[end])) {
        end++;
      }
      if (test(text.slice(begin, end))) {
        first = { begin, end };
      }
      begin = end;
    }
    if (first === undefined) {
      return undefined;
    }
    let last = first;
    for (let end = text.length; end > first.end;) {
      if (isSpace(text[end - 1])) {
        end--;
        continue;
      }
      let begin = end;
      while (begin > 0 && !isSpace(text[begin - 1])) {
        begin--;
      }
      if (test(text.slice(begin, end))) {
        last = { begin, end };
        break;
      }
      end = begin;
    }
    this.#accepted.set(key, [first, last]);
    return [first, last];
  }
}

/**
 * The surroundings of a span of a text: the words before and after it.
 * A word the span starts or ends inside of counts with its part outside the span.
 */
export class Context {
  readonly #text: Text;
  readonly #span: Span;
  readonly #index: WordIndex | undefined;

  // index, if given, holds the words of text for every context in it
  constructor(text: Text = [], span: Span = { begin: 0, end: 0 }, index?: WordIndex) {
    this.#text = text;
    this.#span = span;
    this.#index = index;
  }

  // The context of another span of the same text
  at(span: Span): Context {
    return new Context(this.#text, span, this.#index);
  }

  /**
   * The k-th word before the span, lowercased and without surrounding punctuation.
   * Empty if there is no such word.
   */
  before(k = 1): string {
    // Walk back over k words of the head
    const head = this.#text;
    let end = this.#span.begin;
    for (; k > 0; --k) {
      while (end > 0 && isSpace(head[end - 1])) {
        end--;
      }
      if (end === 0) {
        return "";
      }
      let begin = end;
      while (begin > 0 && !isSpace(head[begin - 1])) {
        begin--;
      }
      if (k === 1) {
        return toLower(str(stripped(head.slice(begin, end))));
      }
      end = begin;
    }
    return "";
  }

  /**
   * The k-th word after the span, case kept, without surrounding punctuation.
   * Empty if there is no such word, or if a punctuation mark directly follows the span.
   */
  after(k = 1): string {
    const text = this.#text;
    if (this.#span.end < text.length && contains(PUNCTUATION, text[this.#span.end])) {
      return "";
    }

    // Walk forward over k words of the tail
    let begin = this.#span.end;
    for (; k > 0; --k) {
      while (begin < text.length && isSpace(text[begin])) {
        begin++;
      }
      if (begin === text.length) {
        return "";
      }
      let end = begin;
      while (end < text.length && !isSpace(text[end])) {
        end++;
      }
      if (k === 1) {
        return str(stripped(text.slice(begin, end)));
      }
      begin = end;
    }
    return "";
  }

  head(): Text {
    return this.#text.slice(0, this.#span.begin); // The text before the span
  }

  tail(): Text {
    return this.#text.slice(this.#span.end); // The text after the span
  }

  text(): Text {
    return this.#text.slice(this.#span.begin, this.#span.end); // The span itself
  }

  span(): Span {
    return this.#span;
  }

  /**
   * Whether test accepts a word of the head or of the tail, as wordsOf splits them. key names the test, so that the
   * index of the text finds the words it accepts once for all the contexts in it.
   */
  anyWord(key: unknown, test: WordTest): boolean {
    if (this.#index === undefined) {
      return wordsOf(this.head()).some(test) || wordsOf(this.tail()).some(test);
    }
    // A word the span cuts counts with its part outside the span; the index holds the words wholly outside it
    const text = this.#text;
    const { begin, end } = this.#span;
    const cut = (at: number): boolean => at > 0 && at < text.length && !isSpace(text[at - 1]) && !isSpace(text[at]);
    if (cut(begin)) {
      let start = begin;
      while (start > 0 && !isSpace(text[start - 1])) {
        start--;
      }
      if (test(text.slice(start, begin))) {
        return true;
      }
    }
    if (cut(end)) {
      let stop = end;
      while (stop < text.length && !isSpace(text[stop])) {
        stop++;
      }
      if (test(text.slice(end, stop))) {
        return true;
      }
    }
    const words = this.#index.accepted(key, test);
    return words !== undefined && (words[0].end <= begin || words[1].begin >= end);
  }
}

// Whitespace-separated words of a text, like Python's str.split().
export function wordsOf(text: Text): Text[] {
  return firstWords(text, text.length);
}

// The first n words of wordsOf(text), scanning no further than the n-th.
export function firstWords(text: Text, n: number): Text[] {
  const words: Text[] = [];
  for (let i = 0; i < text.length && words.length < n;) {
    if (isSpace(text[i])) {
      i++;
      continue;
    }
    let end = i;
    while (end < text.length && !isSpace(text[end])) {
      end++;
    }
    words.push(text.slice(i, end));
    i = end;
  }
  return words;
}

// The last n words of wordsOf(text), in order, scanning back from the end no further than the n-th.
export function lastWords(text: Text, n: number): Text[] {
  const words: Text[] = [];
  for (let end = text.length; words.length < n;) {
    while (end > 0 && isSpace(text[end - 1])) {
      end--;
    }
    if (end === 0) {
      break;
    }
    let begin = end;
    while (begin > 0 && !isSpace(text[begin - 1])) {
      begin--;
    }
    words.push(text.slice(begin, end));
    end = begin;
  }
  return words.reverse();
}

// The first words of a text, or the last with fromEnd, in a window that doubles from 8 words until done accepts it,
// it holds them all, or it holds 64: no cue lies further from a match. done sees every window, the returned one last,
// so it may keep what it finds there.
export function wordsUntil(text: Text, done: (words: Text[]) => boolean, fromEnd = false): Text[] {
  for (let count = 8; ; count *= 2) {
    const words = fromEnd ? lastWords(text, count) : firstWords(text, count);
    if (done(words) || words.length < count || count === 64) {
      return words;
    }
  }
}

// A word without the punctuation around it.
export function stripped(word: Text): Text {
  let begin = 0;
  while (begin < word.length && contains(PUNCTUATION, word[begin])) {
    begin++;
  }
  if (begin === word.length) {
    return [];
  }
  let end = word.length;
  while (contains(PUNCTUATION, word[end - 1])) {
    end--;
  }
  return word.slice(begin, end);
}
