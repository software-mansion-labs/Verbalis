import { firstWords, lastWords, type Context } from "./context.ts";
import { isDigitAfter, skipSpace } from "./scan.ts";
import { contains, str } from "./strings.ts";
import { isAlnum, isAlpha, isCjk, isDigit, isSpace, isUpper, isWord } from "./unicode.ts";

// A condition on the context of a written phrase, which decides between its readings.
export type Condition = (context: Context) => boolean;

// A way of saying a written phrase (a symbol, an abbreviation): its words, always or when a condition holds.
// Empty words drop the phrase.
export type Reading = string | { readonly words: string; readonly when: Condition };

// Written phrases with their readings: the first one whose condition holds is used.
export type Readings = Readonly<Record<string, readonly Reading[]>>;

// The words of the first reading whose condition holds, or undefined if there is none.
export function read(readings: readonly Reading[], context: Context): string | undefined {
  for (const reading of readings) {
    if (typeof reading === "string") {
      return reading;
    }
    if (reading.when(context)) {
      return reading.words;
    }
  }
  return undefined;
}

// Two letters right before, maybe then digits: Google+, LAB4+
export function afterName(context: Context): boolean {
  // Digits right after the letters count with them: LAB4+, but not 50%+ or HDR 10+
  const head = context.head();
  let end = head.length;
  while (end > 0 && isDigit(head[end - 1])) {
    end--;
  }
  return end >= 2 && isAlpha(head[end - 1]) && isAlpha(head[end - 2]);
}

// A digit right after, possibly after a space: nr 5, nr5
export function beforeNumber(context: Context): boolean {
  const tail = context.tail();
  return isDigitAfter(tail, skipSpace(tail, 0));
}

// A digit right before, possibly before a space: €5,-, 500 gr.
export function afterDigit(context: Context): boolean {
  const head = context.head();
  let end = head.length;
  while (end > 0 && head[end - 1] === " ") {
    end--;
  }
  return end > 0 && isDigit(head[end - 1]);
}

// A multiplication: a number after it, maybe after a currency sign or a parenthesis, and a letter, digit, or closing
// parenthesis before it, with a space on both sides or neither: B*256, 15*$50, 2 * (28 - 18); but not (*1954), nr *3450,
// nor a list mark after a word (Breiðskífur * 1994)
export function betweenNumbers(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  const spaced = head.length > 0 && isSpace(head[head.length - 1]);
  const left = head.length - (spaced ? 1 : 0);
  let right = spaced ? skipSpace(tail, 0) : 0;
  const previous = left === 0 ? " " : head[left - 1];
  const operand = (spaced ? isDigit(previous) : isAlnum(previous)) || previous === ")";
  if (left === 0 || (spaced && right === 0) || !operand) {
    return false;
  }
  if (right < tail.length && contains("$€£(", tail[right])) {
    right++;
  }
  return isDigitAfter(tail, right);
}

// A number after a comparison or approximation sign, maybe after a currency sign: p<0.05, ~$145, (< 60%).
// Not between numbers (2018~2019), in an arrow (->), a tag (<27>, <sup>2), a chain (100<P<250), or a heart (<3), nor
// spaced as a separator (a > 9h).
export function beforeValue(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  // Not an arrow (->, =>), between numbers (2018~2019, a range), or in a tag or a chain (<sup>2, </i> 10, 100<P<250)
  const last = head[head.length - 1];
  if (head.length > 0 && (isDigit(last) || last === "-" || last === "=")) {
    return false;
  }
  for (let i = head.length; i > 0 && !isSpace(head[i - 1]); --i) {
    if (head[i - 1] === "<") {
      return false;
    }
  }
  // A space after only without one before: THI< 84, (< 60%), but not "ME ~ 8pm"; a spaced <, >, ≤, ≥, or ≈ compares
  // (creatinina < 30, x > 5), but a spaced > before a time is a separator (see below)
  let i = skipSpace(tail, 0);
  const spaced = i > 0 && head.length > 0 && isSpace(last);
  if (spaced && str(context.text()) === "~") {
    return false;
  }
  if (i < tail.length && contains("$€£", tail[i])) {
    i++;
  }
  const number = i;
  while (
    i < tail.length &&
    (isDigit(tail[i]) || (i > number && contains(".,", tail[i]) && i + 1 < tail.length && isDigit(tail[i + 1])))
  ) {
    i++;
  }
  // Not a tag or a citation (<27>), a heart (<3, but x < 3 compares), nor a separator before a time (octobre > 9h)
  const closed = i < tail.length && tail[i] === ">";
  const heart = str(context.text()) === "<" && number === 0 && str(tail, number, i) === "3";
  const time = spaced && str(context.text()) === ">" && i < tail.length && (isAlpha(tail[i]) || tail[i] === ":");
  return i > number && !closed && !heart && !time;
}

// A comparison of a name with a value: a letter, kana, or CJK ideograph right before, a space on both sides or neither,
// then beforeValue: 年齢 ≥ 18, x > 5, Werte > 50, P>10; but not a value's sign after a word: auch >100 km/h
export function comparesName(context: Context): boolean {
  const head = context.head();
  const spaced = head.length > 0 && isSpace(head[head.length - 1]);
  const end = head.length - (spaced ? 1 : 0);
  return (
    end > 0 &&
    (isAlpha(head[end - 1]) || isCjk(head[end - 1])) &&
    spaced === skipSpace(context.tail(), 0) > 0 &&
    beforeValue(context)
  );
}

// A capitalized word after: St. Louis
export function beforeName(context: Context): boolean {
  const word = context.after();
  return word !== "" && isUpper(String.fromCodePoint(word.codePointAt(0) as number));
}

// A digit, then a suffix, right before: 3rd fl., 3e ét., 3º and.
export function afterOrdinal(context: Context): boolean {
  const head = context.head();
  let end = head.length;
  while (end > 0 && head[end - 1] === " ") {
    end--;
  }
  if (end === 0 || end === head.length || isDigit(head[end - 1])) {
    return false;
  }
  let start = end - 1;
  while (start > 0 && !isSpace(head[start - 1]) && !isDigit(head[start - 1])) {
    start--;
  }
  return start > 0 && isDigit(head[start - 1]) && start + 4 >= end;
}

// A whole number above one right before: 2 c. à c.
export function afterPlural(context: Context): boolean {
  const word = context.before();
  return word !== "" && word !== "1" && [...word].every((c) => isDigit(c));
}

// Degrees, minutes, or seconds right before: 83° S, 30″ W
export function afterDegrees(context: Context): boolean {
  const head = context.head();
  let end = head.length;
  while (end > 0 && isSpace(head[end - 1])) {
    end--;
  }
  return end > 0 && contains("°′″", head[end - 1]);
}

// A capital from A to G alone right before, and no word after: C#, F#
export function afterNote(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  const n = head.length;
  return (
    n > 0 &&
    head[n - 1] >= "A" &&
    head[n - 1] <= "G" &&
    (n === 1 || !isWord(head[n - 2])) &&
    (tail.length === 0 || !isWord(tail[0]))
  );
}

// The word before is one of given words: im § 5
export function afterAny(words: readonly string[]): Condition {
  const set = new Set(words);
  return (context) => set.has(context.before());
}

// Another abbreviation of a table (the first of each pair), with its dot, among the three words on either side: closed
// Sat. after Mon.-Fri.
export function besideOther(table: readonly (readonly [string, string])[]): Condition {
  const abbreviations = table.map(([abbreviation]) => abbreviation);
  return (context) => {
    const own = str(context.text());
    const other = (text: readonly string[]): boolean => {
      let start = 0;
      while (start < text.length && !isAlpha(text[start])) {
        start++;
      }
      const word = str(text as string[], start);
      return abbreviations.some((a) => word.startsWith(a) && word[a.length] === "." && own !== `${a}.`);
    };
    // Within the sentence: back to a word that ends one, on to a capitalized word or a word that ends one
    const ends = (text: readonly string[]): boolean => contains(".!?", text[text.length - 1]);
    const before = lastWords(context.head(), 3);
    for (let i = before.length - 1; i >= 0; i--) {
      if (other(before[i])) {
        return true;
      }
      if (ends(before[i])) {
        break;
      }
    }
    for (const word of firstWords(context.tail(), 3)) {
      if (other(word)) {
        return true;
      }
      if (isUpper(word[0]) || ends(word)) {
        break;
      }
    }
    return false;
  };
}
