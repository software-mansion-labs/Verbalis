import {
  CodePattern,
  DatePattern,
  DotOrdinalPattern,
  FractionPattern,
  IsoDatePattern,
  MoneyPattern,
  NumberPattern,
  OrdinalRangePattern,
  Pattern,
  PercentPattern,
  PhonePattern,
  RomanPattern,
  ScalePattern,
  SecondsPattern,
  TimePattern,
  UnitPattern,
} from "../../numbers/patterns.ts";
import { Kind, match as matchOf, numeral, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeValue,
  digitsAt,
  fitsClock,
  fractionOf,
  isYearValue,
  parseValue,
  romanRole,
  RomanRole,
  romanValue,
  toDigits,
  value,
} from "../../numbers/scanning.ts";
import { stripped, firstWords, lastWords } from "../../text/context.ts";
import { digitsEnd, isClearBefore, isSentenceEnd, join, skipSpace } from "../../text/scan.ts";
import { contains, startsWith, str, toLower, type Text } from "../../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLower, isUpper, toUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ALONE,
  ARTICLES,
  BACK_VOWELS,
  CURRENCIES,
  DATE_FORMAT,
  DAYS,
  DIGRAPHS,
  FRONT_VOWELS,
  GROUPS,
  HALVES,
  JOINERS,
  MONTHS,
  NOTATION,
  NUMBER_STARTS,
  ONES,
  ORDINAL_ENDS,
  PHONE_FORMATS,
  PLACES,
  POSSESSIVE_VOWELS,
  ROMAN_CUES,
  ROUNDED_VOWELS,
  SCALES,
  SIMPLE,
  SLASH_DATE_FORMAT,
  STREETS,
  SUFFIX_STARTS,
  SYMBOLS,
  TENS,
  TENS_BEFORE,
  TERMS,
  TIME_WORDS,
  UNITS,
  VOWELS,
  WEEKDAYS,
  SURNAMES,
} from "./constants.ts";

// -------------------------------
// ----- Suffixes and harmony -----
// -------------------------------

function isVowel(c: string | undefined): boolean {
  return contains(VOWELS, c);
}

// Whether a word takes back-vowel suffixes: hat (hatban), második (másodikban); not tíz (tízben), ötödik
function isBack(word: string): boolean {
  if (word.endsWith("tíz")) {
    return false; // száztízben: the last element decides, and the í of tíz is front
  }
  for (let i = word.length - 1; i >= 0; --i) {
    if (contains(BACK_VOWELS, word[i])) {
      return true;
    }
    if (contains(FRONT_VOWELS, word[i])) {
      return false;
    }
  }
  return false;
}

// A final a or e lengthens before a suffix: nulla, nullát; óra, órától; tizenötödike, tizenötödikén
function lengthened(words: string): string {
  if (words.endsWith("a")) {
    return `${words.slice(0, -1)}á`;
  }
  if (words.endsWith("e")) {
    return `${words.slice(0, -1)}é`;
  }
  return words;
}

// The consonant a word ends with, doubled as a suffix assimilates it: egy, eggyel; húsz, hússzal; öt, öttel
function doubledEnd(words: string): string {
  for (const digraph of DIGRAPHS) {
    if (words.endsWith(digraph)) {
      return words.slice(0, words.length - digraph.length) + digraph[0] + digraph;
    }
  }
  const n = words.length;
  // kilogramm, kilogrammal; watt, wattal: never three of a letter (AkH. 62)
  return n >= 2 && words[n - 1] === words[n - 2] ? words : words + words[n - 1];
}

// Whether a suffix is made only of consonants before its vowel ending: the gy of gyel, the v of val
function assimilating(suffix: string, ending: string): boolean {
  if (!suffix.endsWith(ending) || suffix.length === ending.length) {
    return false;
  }
  return ![...suffix.slice(0, suffix.length - ending.length)].some(isVowel);
}

// Whether the last vowel of a word is front and rounded: öt, kettő (ötször, kettőhöz)
function isRounded(word: string): boolean {
  for (let i = word.length - 1; i >= 0; --i) {
    if (isVowel(word[i])) {
      return contains(ROUNDED_VOWELS, word[i]);
    }
  }
  return false;
}

/**
 * A suffix said in the harmony of the number words it follows, which its writer may have missed: 89-70-ra,
 * hetvenre; 1,5-ös, egy egész öt tizedes. Only its vowels with a back and a front form change.
 */
function harmonized(words: string, suffix: string): string {
  const back = isBack(words);
  const round = !back && isRounded(words);
  let result = "";
  for (const c of suffix) {
    if (c === "a" || c === "e") {
      result += back ? "a" : "e";
    } else if (c === "á" || c === "é") {
      result += back ? "á" : "é";
    } else if (c === "o" || c === "ö") {
      result += back ? "o" : round ? "ö" : "e";
    } else if (c === "ó" || c === "ő") {
      result += back ? "ó" : "ő";
    } else if (c === "u" || c === "ü") {
      result += back ? "u" : "ü";
    } else if (c === "ú" || c === "ű") {
      result += back ? "ú" : "ű";
    } else {
      result += c;
    }
  }
  // the suffixes with three forms: öthöz, ötször, not öthez
  if (round && (result.startsWith("hez") || result.startsWith("szer"))) {
    const i = result.startsWith("hez") ? 1 : 2;
    result = `${result.slice(0, i)}ö${result.slice(i + 1)}`;
  }
  return result;
}

// -ért, -ig, -kor, -ként, -i, and the possessive -é have one form: hatért, hatig, haté
function isInvariant(suffix: string): boolean {
  return (
    suffix.startsWith("ért") ||
    suffix.startsWith("ig") ||
    suffix.startsWith("kor") ||
    suffix.startsWith("ként") ||
    suffix === "i" ||
    suffix === "é" ||
    suffix === "éi"
  );
}

/**
 * Words with a suffix written after a number with a hyphen (2024-ben, 3-at, 5-tel, 10%-kal), said on their last word:
 * the suffix was written for the words its writer had in mind, so its harmony stays, but the stem of the last word
 * changes (három, hármat; hét, hetet; tíz, tizet; ezer, ezret; kettő, kettes, kétszer) and the instrumental and the
 * translative assimilate (öt, öttel; egy, eggyel; kettő, kettővel).
 */
function attach(words: string, suffix: string, number = true): string {
  if (words === "" || suffix === "") {
    return words + suffix;
  }
  if (words.endsWith("két") && !suffix.startsWith("sz")) {
    words = `${words.slice(0, -3)}kettő`; // két, the count, said alone before a suffix: kettőtől
  }
  if (number && !isInvariant(suffix)) {
    suffix = harmonized(words, suffix);
  }
  // -val/-vel and -vá/-vé: after a vowel with v, after a consonant doubling it
  for (const ending of ["al", "el", "á", "é"]) {
    if (assimilating(suffix, ending)) {
      return isVowel(words[words.length - 1]) ? `${lengthened(words)}v${ending}` : doubledEnd(words) + ending;
    }
  }
  // 40-50-el: -el and -al written for -vel and -val after a consonant, ötvennel
  if (number && (suffix === "el" || suffix === "al") && !isVowel(words[words.length - 1])) {
    return doubledEnd(words) + suffix;
  }
  if (suffix.startsWith("sz") && words.endsWith("kettő")) {
    words = `${words.slice(0, -5)}két`; // kétszer, kétszeres; harmonized again, as két is not rounded
    return words + (number ? harmonized(words, suffix) : suffix);
  }
  if (isVowel(suffix[0])) {
    const first = suffix[0];
    if (words.endsWith("három") && contains("aáou", first)) {
      words = `${words.slice(0, -5)}hárm`; // hármat, hármas, hárman, hármon
    } else if (words.endsWith("hét") && first === "e") {
      words = `${words.slice(0, -3)}het`; // hetet, hetes, heten
    } else if (words.endsWith("tíz") && first === "e" && suffix.length === 2 && suffix[1] === "t") {
      words = `${words.slice(0, -3)}tiz`; // tizet; but tízes, tízen
    } else if (words.endsWith("ezer") && first === "e") {
      words = `${words.slice(0, -4)}ezr`; // ezret, ezres, ezren
    } else if (words.endsWith("kettő") && first === "e") {
      words = `${words.slice(0, -5)}kett`; // kettes, ketten
    } else if (isVowel(words[words.length - 1])) {
      // millió-t written millió-at: the link vowel goes; nulla-as: nullás
      const linked = suffix.length === 2 && (suffix[1] === "t" || suffix[1] === "s");
      if (linked) {
        suffix = suffix.slice(1);
      }
    }
  } else if (
    !isVowel(words[words.length - 1]) &&
    (suffix === "t" || suffix === "s") &&
    (number || suffix === "s" || !contains("rlnjszy", words[words.length - 1]))
  ) {
    // 3-t, 6-s, km-s: the link vowel the writer left out; kilométert, but kilométeres
    const back = isBack(words);
    const link = !back
      ? words.endsWith("öt")
        ? "ö"
        : "e"
      : words.endsWith("hat") || words.endsWith("milliárd") || words.endsWith("század")
        ? "o"
        : "a";
    if (words.endsWith("három")) {
      words = `${words.slice(0, -5)}hárm`;
    }
    suffix = link + suffix;
  }
  // óra, órakor: -kor and -ként leave the vowel short
  return (suffix.startsWith("kor") || suffix.startsWith("ként") ? words : lengthened(words)) + suffix;
}

// Whether letters after a number and a hyphen are a suffix (2024-ben, 5-ször, 3-asok) rather than a word of a
// compound (7-országos, 4-exkluzív): short, or starting as the longer suffixes do
function isSuffix(letters: string): boolean {
  if (letters !== "öt" && NUMBER_STARTS.some((word) => letters.startsWith(word))) {
    return false;
  }
  return letters.length <= 5 || SUFFIX_STARTS.some((start) => letters.startsWith(start));
}

// The suffix written after a match with a hyphen: the ben of 2024-ben; empty if none
function hyphenSuffix(match: Match): string {
  const text = match.text;
  const hyphen = text.lastIndexOf("-");
  if (hyphen === -1 || hyphen + 1 >= text.length) {
    return "";
  }
  const suffix = text.slice(hyphen + 1);
  return [...suffix].every(isLower) && isSuffix(suffix) ? suffix : "";
}

// ------------------------
// ----- Number words -----
// ------------------------

// Below a thousand, in one word: kétszázhuszonnégy. After a higher group, 100 is egyszáz; as a count, 2 is két.
function belowThousand(n: bigint, afterHigher: boolean, count: boolean): string {
  let words = "";
  const hundreds = Number(n / 100n);
  const tens = Number((n / 10n) % 10n);
  const ones = Number(n % 10n);
  if (hundreds === 1) {
    words = afterHigher ? "egyszáz" : "száz";
  } else if (hundreds > 1) {
    words = `${hundreds === 2 ? "két" : ONES[hundreds]}száz`;
  }
  if (tens > 0) {
    words += ones > 0 ? TENS_BEFORE[tens] : TENS[tens];
  }
  if (ones > 0) {
    words += ones === 2 && count ? "két" : ONES[ones];
  }
  return words;
}

/**
 * AkH. 12: up to 2000 one word (ezerkilencszázkilencvenkilenc), above it a hyphen between the non-zero groups of three
 * digits (kétezer-huszonnégy, egymillió-kétszázezer). As a count, a final 2 is két: két ember, tizenkét fő.
 */
function cardinal(n: bigint, count = false): string {
  if (n === 0n) {
    return "nulla";
  }
  if (n < 1000n) {
    return belowThousand(n, false, count);
  }
  if (n <= 2000n) {
    return (n < 2000n ? "ezer" : "kétezer") + belowThousand(n % 1000n, true, count);
  }
  const parts: string[] = [];
  let rest = n;
  for (const [scale, name] of GROUPS) {
    const group = rest / scale;
    rest %= scale;
    if (group === 0n) {
      continue;
    }
    // ezer at the start, egyezer after a higher group; egymillió always
    const head = group === 1n && scale === 1000n && parts.length === 0 ? "" : belowThousand(group, false, true);
    parts.push(head + name);
  }
  if (rest > 0n) {
    // After a hyphen, száz: ötezer-százhatvankét. AkH. 12 writes kétezer-egyszáz, but the readers of the corpus say
    // száz 13 times to 10.
    parts.push(belowThousand(rest, false, count));
  }
  return join(parts, "-");
}

// első, második, harmadik, tizenkettedik, huszadik, kétezer-huszonnegyedik, egymilliomodik
function ordinal(n: bigint): string {
  if (n === 1n) {
    return "első";
  }
  if (n === 2n) {
    return "második";
  }
  const words = cardinal(n);
  for (const [end, form] of ORDINAL_ENDS) {
    if (words.endsWith(end)) {
      return words.slice(0, words.length - end.length) + form;
    }
  }
  return words;
}

// The ordinal of a day of a month, as its possessive: elseje, másodika, tizenötödike
function dayOfMonth(n: bigint): string {
  if (n === 1n) {
    return "elseje";
  }
  const words = ordinal(n);
  return words + (isBack(words) ? "a" : "e");
}

/**
 * A day of a month with the suffix written after its digits: 15-én, tizenötödikén; 1-jétől, elsejétől; 15-i,
 * tizenötödikei; 15-ig, tizenötödikéig. The possessive the writer wrote (-a, -je, -á, -é) is said by the day.
 */
function dayWith(n: bigint, suffix: string): string {
  const words = dayOfMonth(n);
  if (suffix.startsWith("j")) {
    suffix = suffix.slice(1);
  }
  if (suffix !== "" && contains(POSSESSIVE_VOWELS, suffix[0])) {
    suffix = suffix.slice(1);
  }
  if (suffix === "") {
    return words;
  }
  if (suffix === "i") {
    return `${words}i`;
  }
  // The harmony of the day: másodikától, tizenötödikétől
  const back = isBack(words);
  let tail = "";
  for (const c of suffix) {
    if (c === "ó" || c === "ő") {
      tail += back ? "ó" : "ő";
    } else if (c === "o" || c === "ö") {
      tail += back ? "o" : "ö";
    } else if (c === "a" || c === "e") {
      tail += back ? "a" : "e";
    } else {
      tail += c;
    }
  }
  return lengthened(words) + tail;
}

// Whether a suffix marks a day of a month: 15-én, 1-jén, 20-án, 1-jétől, 3-áig, 15-ei
function isDaySuffix(suffix: string): boolean {
  if (suffix.startsWith("j") && suffix.length > 1 && contains(POSSESSIVE_VOWELS, suffix[1])) {
    return true;
  }
  const rest = suffix.slice(1);
  return (
    suffix.length > 1 &&
    (suffix[0] === "á" || suffix[0] === "é") &&
    (suffix[1] === "n" || rest.startsWith("tól") || rest.startsWith("től") || rest.startsWith("ig"))
  );
}

// The denominator of a fraction: harmad, negyed, század; 2 is ketted
function denominator(n: bigint): string {
  if (n === 2n) {
    return "ketted";
  }
  const words = ordinal(n);
  return words.slice(0, -2);
}

// Whether a number's integer part is empty or fits 18 digits, so its words can say it: longer ones are read digit by digit
function fits(number: Numeral): boolean {
  return number.integer === "" || parseValue(number.integer) !== undefined;
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// The length of a clock time at the start of a text (8.30, 16:00), or 0
function clockAt(text: Text): number {
  const colon = digitsEnd(text, 0);
  if (
    colon === 0 ||
    colon > 2 ||
    colon + 3 > text.length ||
    (text[colon] !== ":" && text[colon] !== ".") ||
    digitsEnd(text, colon + 1) !== colon + 3
  ) {
    return 0;
  }
  return colon + 3;
}

// Whether a text ends with a clock time: the 8.00 of 8.00-
function clockBefore(text: Text): boolean {
  for (const length of [5, 4]) {
    if (
      text.length >= length &&
      clockAt(text.slice(text.length - length)) === length &&
      (text.length === length || !isDigit(text[text.length - length - 1]))
    ) {
      return true;
    }
  }
  return false;
}

// Whether a clock time is the end of a span from the one before: the 16:30-ig of 8:00–16:30-ig, as written or already
// read (tizenhat óra harmincig)
function isUntil(text: Text): boolean {
  const end = clockAt(text);
  if (end > 0) {
    return startsWith(text, end, "-ig") || startsWith(text, end, " óráig");
  }
  const words = firstWords(text, 4);
  for (let i = 1; i < Math.min(words.length, 4); ++i) {
    if (str(stripped(words[i - 1])) === "óra" && str(stripped(words[i])).endsWith("ig")) {
      return true;
    }
    if (str(stripped(words[i])).startsWith("óráig")) {
      return true;
    }
  }
  return false;
}

// Whether a word is a day of a month from which a span runs: elsejétől, tizenötödikétől (március 1-től 15-ig)
function isDayFrom(word: string): boolean {
  return word.startsWith("elsejé") || word.endsWith("dikától") || word.endsWith("dikétől");
}

// Whether the number a match ends with counts the word after it: 2 ember, két ember; but 2 után, kettő után
function countsNext(match: Match): boolean {
  let tail = match.context.tail();
  // A range counts what its second number counts: 2-3 nap, két-három nap
  if (tail[0] === "-" || tail[0] === "–") {
    const end = digitsEnd(tail, 1);
    if (end > 1) {
      tail = tail.slice(end);
    }
  }
  const start = skipSpace(tail, 0);
  if (start === 0 || start >= tail.length || !isLower(tail[start])) {
    return false;
  }
  let end = start;
  while (end < tail.length && isAlpha(tail[end])) {
    end++;
  }
  return !ALONE.has(str(tail, start, end));
}

// --------------------
// ----- Patterns -----
// --------------------

/**
 * A match of a base pattern with the suffix written after it with a hyphen: 2024-ben, 10%-kal, 5 Ft-ot, 8:30-kor. The
 * base sees the text up to the hyphen, and its match must end there; the reading says the suffix (see attach).
 */
class SuffixedPattern extends Pattern {
  readonly #base: Pattern;

  // @param kind the kind it runs with, if not the base's: before codes take 2024-ben
  constructor(base: Pattern, kind: Kind = base.kind) {
    super(kind);
    this.#base = base;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isDigit(text[position]) && !contains("%€$£'’IVX+", text[position])) {
      return undefined;
    }
    // ponytail: looks 40 characters ahead for the hyphen; a longer amount (rare) goes without its suffix
    const limit = Math.min(text.length, position + 40);
    let hyphen = position + 1;
    while (hyphen < limit && !(text[hyphen] === "-" && isLower(text[hyphen + 1]))) {
      hyphen++;
    }
    if (hyphen >= limit) {
      return undefined;
    }
    // '90-es: the apostrophe of a short year goes with the number
    const start = text[position] === "'" || text[position] === "’" ? position + 1 : position;
    if (start === hyphen) {
      return undefined;
    }
    // 1555 -ben: a space slipped in before the hyphen
    const baseEnd = hyphen > start + 1 && text[hyphen - 1] === " " ? hyphen - 1 : hyphen;
    const found = this.#base.match(text.slice(0, baseEnd), start);
    if (!found || found.span.end !== baseEnd) {
      return undefined;
    }
    let end = hyphen + 1;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    if (!isSuffix(str(text, hyphen + 1, end))) {
      return undefined;
    }
    return { ...found, span: { begin: position, end } };
  }
}

/**
 * A date with its month written as a word: március 15., 2024. március 15-én, március 15–17-én. Its numbers are the
 * day, the month, the year if written, and a second day if a range.
 */
class MonthDatePattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    let year: Numeral | undefined;
    let at = position;
    // 2024. március
    if (isDigit(text[at])) {
      const end = digitsEnd(text, at);
      if (end - at !== 4 || end >= text.length || text[end] !== ".") {
        return undefined;
      }
      year = digitsAt(text, at);
      at = skipSpace(text, end + 1);
      if (at === end + 1) {
        return undefined;
      }
    }
    let month = 0;
    let nameEnd = at;
    for (let m = 0; m < MONTHS.length && !month; ++m) {
      const name = MONTHS[m];
      if (text.length - at >= name.length && toLower(str(text, at, at + name.length)) === name) {
        month = m + 1;
        nameEnd = at + name.length;
      }
    }
    if (!month) {
      return undefined;
    }
    const day = skipSpace(text, nameEnd);
    if (day === nameEnd || day >= text.length || !isDigit(text[day])) {
      return undefined;
    }
    const dayEnd = digitsEnd(text, day);
    const first = digitsAt(text, day);
    if (dayEnd - day > 2 || value(first) < 1n || value(first) > 31n) {
      return undefined;
    }
    const numbers = [first, numeral({ span: { begin: 0, end: 0 }, integer: toDigits(BigInt(month)) })];
    if (year) {
      numbers.push(year);
    }
    let end = dayEnd;
    // március 15–17-én: a range of days
    if (end + 1 < text.length && (text[end] === "-" || text[end] === "–") && isDigit(text[end + 1])) {
      const secondEnd = digitsEnd(text, end + 1);
      const second = digitsAt(text, end + 1);
      if (secondEnd - end - 1 <= 2 && value(second) > value(first) && value(second) <= 31n) {
        if (!year) {
          numbers.push(numeral({ span: { begin: 0, end: 0 } }));
        }
        numbers.push(second);
        end = secondEnd;
      }
    }
    if (end < text.length && text[end] === ".") {
      end++;
    } else if (end + 1 < text.length && text[end] === "-" && isLower(text[end + 1])) {
      end++;
      while (end < text.length && isAlpha(text[end])) {
        end++;
      }
    } else if (end < text.length && isAlnum(text[end])) {
      return undefined;
    }
    return matchOf({ kind: Kind.DATE, span: { begin: position, end }, numbers });
  }
}

/**
 * A clock time followed by the word óra with its suffix, which it reads: 10.30 órakor, 14:00 óráig. Its text ends with
 * the word.
 */
class TimeWordPattern extends Pattern {
  readonly #base = new TimePattern(NOTATION);

  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    const found = this.#base.match(text, position);
    if (!found) {
      return undefined;
    }
    let end = found.span.end;
    if (!startsWith(text, end, " óra") && !startsWith(text, end, " órá")) {
      return undefined;
    }
    end += 4;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    return { ...found, span: { begin: found.span.begin, end } };
  }
}

/**
 * 2:09.02, 1:52,43: a race time of minutes, seconds, and their fraction. A TIME match with the separator ′ and the
 * unit min: its numbers are the minutes and the seconds with their fraction.
 */
class RaceTimePattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:")) {
      return undefined;
    }
    const colon = digitsEnd(text, position);
    if (colon === position || colon - position > 2 || colon >= text.length || text[colon] !== ":") {
      return undefined;
    }
    const mark = digitsEnd(text, colon + 1);
    if (
      mark - colon !== 3 ||
      mark + 1 >= text.length ||
      (text[mark] !== "." && text[mark] !== ",") ||
      !isDigit(text[mark + 1])
    ) {
      return undefined;
    }
    const end = digitsEnd(text, mark + 1);
    if (end - mark > 4 || (end < text.length && (isAlnum(text[end]) || text[end] === ":"))) {
      return undefined;
    }
    const whole = digitsAt(text, colon + 1);
    const seconds: Numeral = {
      ...whole,
      fraction: str(text, mark + 1, end),
      decimalMark: text[mark],
      span: { begin: whole.span.begin, end },
    };
    return matchOf({
      kind: Kind.TIME,
      span: { begin: position, end },
      numbers: [digitsAt(text, position), seconds],
      unit: "min",
      separator: "′",
    });
  }
}

// 1–3. hely, 12–15. o.: a range of ordinals with a dot after the second only. Its separator is '-'.
class DashOrdinalRangePattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,-")) {
      return undefined;
    }
    const dash = digitsEnd(text, position);
    if (
      dash === position ||
      dash - position > 3 ||
      dash + 1 >= text.length ||
      (text[dash] !== "-" && text[dash] !== "–") ||
      !isDigit(text[dash + 1])
    ) {
      return undefined;
    }
    const dot = digitsEnd(text, dash + 1);
    if (dot - dash > 4 || dot >= text.length || text[dot] !== "." || (dot + 1 < text.length && text[dot + 1] !== " ")) {
      return undefined;
    }
    // Followed by a word in lower case: not 2020–2024. Az
    const next = skipSpace(text, dot + 1);
    if (next >= text.length || !isLower(text[next])) {
      return undefined;
    }
    return matchOf({
      kind: Kind.ORDINAL,
      span: { begin: position, end: dot + 1 },
      numbers: [digitsAt(text, position), digitsAt(text, dash + 1)],
      suffix: ".",
      separator: "-",
    });
  }
}

// 1 000. hely, 1.000. hely: a grouped number with the dot of an ordinal, before the word it ranks
class GroupedOrdinalPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,/-")) {
      return undefined;
    }
    let end = digitsEnd(text, position);
    if (end === position || end - position > 3) {
      return undefined;
    }
    let integer = str(text, position, end);
    while (end + 4 <= text.length && contains(". \u00a0\u202f", text[end]) && digitsEnd(text, end + 1) === end + 4) {
      integer += str(text, end + 1, end + 4);
      end += 4;
    }
    const ranked = end + 2 < text.length && text[end] === "." && text[end + 1] === " " && isLower(text[end + 2]);
    if (integer.length < 4 || !ranked) {
      return undefined;
    }
    const number = numeral({ span: { begin: position, end }, integer, grouped: true });
    return matchOf({ kind: Kind.ORDINAL, span: { begin: position, end: end + 1 }, numbers: [number], suffix: "." });
  }
}

// The end of a Roman numeral of I, V, X, L, and C from a position
function romanEnd(text: Text, from: number): number {
  let end = from;
  while (end < text.length && contains("IVXLC", text[end])) {
    end++;
  }
  return end;
}

// I-III. osztály, XX–XXI. század: a range of Roman ordinals, its dot after the second, before the word they rank
class RomanRangePattern extends Pattern {
  constructor() {
    super(Kind.ROMAN);
  }

  match(text: Text, position: number): Match | undefined {
    if (position > 0 && isAlnum(text[position - 1])) {
      return undefined;
    }
    const dash = romanEnd(text, position);
    if (dash === position || dash >= text.length || (text[dash] !== "-" && text[dash] !== "–")) {
      return undefined;
    }
    const dot = romanEnd(text, dash + 1);
    const ranked =
      dot > dash + 1 && dot + 2 < text.length && text[dot] === "." && text[dot + 1] === " " && isLower(text[dot + 2]);
    if (!ranked) {
      return undefined;
    }
    const from = romanValue(str(text, position, dash));
    const to = romanValue(str(text, dash + 1, dot));
    if (from === undefined || to === undefined || from >= to) {
      return undefined;
    }
    return matchOf({
      kind: Kind.ROMAN,
      span: { begin: position, end: dot + 1 },
      numbers: [
        numeral({ span: { begin: position, end: dash }, integer: toDigits(from) }),
        numeral({ span: { begin: dash + 1, end: dot }, integer: toDigits(to) }),
      ],
      suffix: ".",
    });
  }
}

// The groups of a parenthesized phone number, the lengths each may have: 06, the area code, then the number
// prettier-ignore
const PARENTHESIZED_LENGTHS = [[2, 2], [1, 2], [3, 3], [3, 4]] as const;

// (06 1) 234-5678, (06-30) 123-4567: the trunk zero and the area code in parentheses
class ParenthesizedPhonePattern extends Pattern {
  constructor() {
    super(Kind.PHONE);
  }

  match(text: Text, position: number): Match | undefined {
    if (text[position] !== "(" || position + 1 >= text.length || text[position + 1] !== "0") {
      return undefined;
    }
    const numbers: Numeral[] = [];
    // the groups and what may follow each: 06, a space or hyphen; the area code, ") "; then the number
    let at = position + 1;
    for (let i = 0; i < PARENTHESIZED_LENGTHS.length; ++i) {
      const end = digitsEnd(text, at);
      if (end - at < PARENTHESIZED_LENGTHS[i][0] || end - at > PARENTHESIZED_LENGTHS[i][1]) {
        return undefined;
      }
      numbers.push(numeral({ span: { begin: at, end }, integer: str(text, at, end) }));
      at = end;
      if (i === 0 && at < text.length && (text[at] === " " || text[at] === "-")) {
        at++;
      } else if (i === 1 && startsWith(text, at, ") ")) {
        at += 2;
      } else if (i === 2 && at < text.length && (text[at] === " " || text[at] === "-")) {
        at++;
      } else if (i < 3) {
        return undefined;
      }
    }
    if (at < text.length && isAlnum(text[at])) {
      return undefined;
    }
    return matchOf({ kind: Kind.PHONE, span: { begin: position, end: at }, numbers });
  }
}

// 4.14.: a month and its day, each with a dot and no space. Its numbers are the day and the month.
class MonthDayPattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,/-")) {
      return undefined;
    }
    const dot = digitsEnd(text, position);
    if (dot === position || dot - position > 2 || dot >= text.length || text[dot] !== ".") {
      return undefined;
    }
    const end = digitsEnd(text, dot + 1);
    if (
      end - dot !== 3 ||
      end >= text.length ||
      text[end] !== "." ||
      (end + 1 < text.length && isAlnum(text[end + 1]))
    ) {
      return undefined;
    }
    const month = digitsAt(text, position);
    const day = digitsAt(text, dot + 1);
    if (value(month) < 1n || value(month) > 12n || value(day) < 1n || value(day) > 31n) {
      return undefined;
    }
    return matchOf({ kind: Kind.DATE, span: { begin: position, end: end + 1 }, numbers: [day, month], separator: "." });
  }
}

// 2024.03.15., 2024. 03. 15.: a date with the year first; its numbers are the day, the month, and the year
class YearFirstDatePattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    // Online2019.04.14.: also right after a word, as a date line follows a site's name
    if (position > 0 && (isDigit(text[position - 1]) || contains(".,/-", text[position - 1]))) {
      return undefined;
    }
    const yearEnd = digitsEnd(text, position);
    if (yearEnd - position !== 4 || yearEnd >= text.length || text[yearEnd] !== ".") {
      return undefined;
    }
    const month = skipSpace(text, yearEnd + 1);
    const monthEnd = digitsEnd(text, month);
    if (monthEnd === month || monthEnd - month > 2 || monthEnd >= text.length || text[monthEnd] !== ".") {
      return undefined;
    }
    const day = skipSpace(text, monthEnd + 1);
    const dayEnd = digitsEnd(text, day);
    if (dayEnd === day || dayEnd - day > 2 || month > yearEnd + 1 !== day > monthEnd + 1) {
      return undefined;
    }
    const y = digitsAt(text, position);
    const m = digitsAt(text, month);
    const d = digitsAt(text, day);
    if (value(m) < 1n || value(m) > 12n || value(d) < 1n || value(d) > 31n) {
      return undefined;
    }
    let end = dayEnd;
    if (end < text.length && text[end] === ".") {
      end++;
    } else if (end + 1 < text.length && text[end] === "-" && isLower(text[end + 1])) {
      end++;
      while (end < text.length && isAlpha(text[end])) {
        end++;
      }
    } else if (end < text.length && (isAlnum(text[end]) || text[end] === ".")) {
      return undefined;
    }
    return matchOf({ kind: Kind.DATE, span: { begin: position, end }, numbers: [d, m, y], separator: "." });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Hungarian extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new MonthDatePattern());
    this.addPattern(new YearFirstDatePattern());
    this.addPattern(new SuffixedPattern(new IsoDatePattern()));
    this.addPattern(new SuffixedPattern(new DatePattern(DATE_FORMAT)));
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new ParenthesizedPhonePattern());
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new MonthDayPattern());
    this.addPattern(new SuffixedPattern(new SecondsPattern()));
    this.addPattern(new SecondsPattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new SuffixedPattern(new PhonePattern(format)));
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new SuffixedPattern(new FractionPattern()));
    this.addPattern(new SuffixedPattern(new RaceTimePattern()));
    this.addPattern(new RaceTimePattern());
    this.addPattern(new TimeWordPattern());
    this.addPattern(new SuffixedPattern(new TimePattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new MoneyPattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new ScalePattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new PercentPattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new UnitPattern(NOTATION)));
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new DashOrdinalRangePattern());
    this.addPattern(new GroupedOrdinalPattern());
    this.addPattern(new SuffixedPattern(new DotOrdinalPattern(true)));
    this.addPattern(new DotOrdinalPattern(true, true));
    this.addPattern(new RomanRangePattern());
    this.addPattern(new SuffixedPattern(new RomanPattern()));
    this.addPattern(new RomanPattern(true));
    this.addPattern(new SuffixedPattern(new NumberPattern(NOTATION), Kind.ORDINAL));
    this.addPattern(new SuffixedPattern(new CodePattern(NOTATION)));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 2,5 óra: két és fél óra; 1,5 kilométer: másfél kilométer
    if (number.fraction === "5" && match.kind === Kind.NUMBER && HALVES.has(toLower(match.context.after()))) {
      return this.#half(number);
    }
    // 2-5 kg, 12-15 fő: the first number of a range of amounts counts as the last does
    const amount =
      match.kind === Kind.UNIT ||
      match.kind === Kind.MONEY ||
      match.kind === Kind.PERCENT ||
      match.kind === Kind.FRACTION;
    const counting = match.kind === Kind.NUMBER || match.kind === Kind.ORDINAL || match.kind === Kind.RANGE;
    return this.#numberWords(number, amount || (counting && countsNext(match)));
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override readCode(match: Match): string {
    // M3-as: M hármas; MP3: MP három
    const suffix = hyphenSuffix(match);
    if (suffix === "") {
      return super.readCode(match);
    }
    const code = { ...match, text: match.text.slice(0, match.text.length - suffix.length - 1) };
    const words = super.readCode(code);
    return isDigit(code.text[code.text.length - 1]) ? attach(words, suffix) : `${words}-${suffix}`;
  }

  protected override readPhone(match: Match): string | undefined {
    // 06 30 123 4567: nulla hat harminc százhuszonhárom negyvenöt hatvanhét; +36 70/338-4534: plusz harminchat ...
    if (match.kind === Kind.PHONE && match.text[0] !== "0" && match.text[0] !== "+" && match.text[0] !== "(") {
      return undefined; // 14 478 430: a grouped number, for the number patterns
    }
    const words: string[] = [];
    if (match.text.startsWith("+36")) {
      words.push("plusz harminchat");
    }
    for (const number of match.numbers) {
      const group = number.integer;
      if (group.length === 4 && group[0] === "0" && group.endsWith("00")) {
        words.push(`nulla ${cardinal(value(number))}`); // 0800: nulla nyolcszáz
      } else if (group.length === 4 && group[0] === "0") {
        // 0267: nulla kettő hatvanhét
        words.push(`nulla ${ONES[Number(group[1])]} ${this.#pairWords(group.slice(2))}`);
      } else if (group.length === 4 || group.length === 7) {
        for (let i = 0; i < group.length; i += 2) {
          words.push(this.#pairWords(group.slice(i, i + 2)));
        }
      } else {
        words.push(this.#pairWords(group));
      }
    }
    // 0267 352 552-es: the suffix on its last group
    words[words.length - 1] = attach(words[words.length - 1], hyphenSuffix(match));
    return join(words);
  }

  protected override readPlain(match: Match): string | undefined {
    const number = match.numbers[0];
    const suffix = hyphenSuffix(match);
    if (suffix === "") {
      return this.readNumber(number, match);
    }
    const n = value(number);
    if (
      number.fraction === "" &&
      fits(number) &&
      (suffix === "ik" || suffix === "odik" || suffix === "edik" || suffix === "adik" || suffix === "ödik")
    ) {
      return ordinal(n); // 2-ik: második
    }
    if (
      number.fraction === "" &&
      n >= 1n &&
      n <= 31n &&
      (isDaySuffix(suffix) || (suffix === "ig" && isDayFrom(match.context.before())))
    ) {
      return dayWith(n, suffix); // 15-én: tizenötödikén
    }
    // okt. 12-i és 14-i: the second day after a day with -i, as the first was read
    const day = match.context.before(2);
    const before = match.context.before();
    if (
      suffix === "i" &&
      number.fraction === "" &&
      n >= 1n &&
      n <= 31n &&
      (before === "és" || before === "vagy") &&
      (day === "elsejei" || day.endsWith("dikai") || day.endsWith("dikei"))
    ) {
      return dayWith(n, suffix);
    }
    return attach(this.#numberWords(number, false), suffix);
  }

  protected override readDate(match: Match): string | undefined {
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (month < 1n || month > 12n || day < 1n || day > DAYS[Number(month) - 1]) {
      return undefined; // február 30.
    }
    const suffix = hyphenSuffix(match);
    let words = "";
    if (numbers.length > 2 && numbers[2].integer !== "") {
      words = `${cardinal(value(numbers[2]))} `; // 2024. március 15.: kétezer-huszonnégy március tizenötödike
    }
    let name = MONTHS[Number(month) - 1];
    if (isUpper(match.text[0])) {
      name = toUpper(name[0]) + name.slice(1); // Május 1-jén: Május elsején, as written
    }
    words += `${name} `;
    if (numbers.length === 4) {
      // március 15–17-én: tizenötödikétől tizenhetedikéig
      const last = value(numbers[3]);
      if (match.context.after().startsWith("között")) {
        return `${words}${dayOfMonth(day)} és ${dayOfMonth(last)}`; // március 15–17. között
      }
      if (suffix === "" || isDaySuffix(suffix) || suffix === "ig") {
        return `${words}${dayWith(day, "tól")} ${dayWith(last, "ig")}`;
      }
      return `${words}${dayOfMonth(day)}-${dayWith(last, suffix)}`;
    }
    return words + (suffix === "" ? dayOfMonth(day) : dayWith(day, suffix));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if ((match.numbers.length === 3 && a >= b) || !match.numbers.every(fits)) {
      return undefined;
    }
    const suffix = hyphenSuffix(match);
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    // Seasons: 2023/2024-es, 1998/99-es
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years) {
      return `${cardinal(a)}–${attach(cardinal(b), suffix)}`;
    }
    if (a >= b || b > 100n || b < 2n) {
      return attach(`${cardinal(a)} per ${cardinal(b)}`, suffix); // 123/2024: százhuszonhárom per kétezer-huszonnégy
    }
    // '48/49-es: negyvennyolc–negyvenkilences
    if (suffix !== "" && b === a + 1n && first.length === 2 && second.length === 2) {
      return `${cardinal(a)}–${attach(cardinal(b), suffix)}`;
    }
    // 4/9-es: négy per kilences; but 2/3-a: két harmada, 1/3-án: egy harmadán
    const adjective = suffix.length >= 2 && suffix[1] === "s" && contains("aeoö", suffix[0]);
    if (suffix !== "" && (adjective || !contains("aáeéj", suffix[0]))) {
      return `${cardinal(a)} per ${attach(cardinal(b), suffix)}`;
    }
    // 1/2 liter: fél liter; 3/4 liter: háromnegyed liter; 2/3: két harmad
    const noun = countsNext(match) && suffix === "";
    if (noun && a === 1n && b === 2n) {
      return "fél";
    }
    const head = cardinal(a, true);
    return noun ? head + denominator(b) : attach(`${head} ${denominator(b)}`, suffix);
  }

  protected override readPrimes(match: Match): string | undefined {
    // 2:09.02: két perc kilenc egész két század másodperc; 26:11 percig: the -ig of its word goes to the seconds
    const words = `${cardinal(value(match.numbers[0]), true)} perc ${this.#numberWords(match.numbers[1], true)} `;
    return words + attach("másodperc", match.text.endsWith("percig") ? "ig" : hyphenSuffix(match), false);
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3 || !fitsClock(match)) {
      if (match.numbers.length === 3 && match.separator === ":") {
        // 1:05:30: egy óra öt perc harminc másodperc
        return (
          `${cardinal(value(match.numbers[0]), true)} óra ${cardinal(value(match.numbers[1]), true)} perc ` +
          `${cardinal(value(match.numbers[2]), true)} másodperc`
        );
      }
      return undefined;
    }
    let suffix = hyphenSuffix(match);
    // 10.30 órakor: the óra written after it, said after the hour (tíz óra harminckor)
    const ora = match.text.indexOf(" ór");
    if (ora !== -1) {
      suffix = match.text.slice(ora + 4);
    }
    // 8.30 only with a word of time or a suffix, or on the hour: a decimal otherwise
    const before = match.context.before();
    // 8.00-16.30: a time in a range of times
    const head = match.context.head();
    const tail = match.context.tail();
    const dashed = tail[0] === "-" || tail[0] === "–";
    let paired =
      (dashed && clockAt(tail.slice(1)) > 0) ||
      ((head[head.length - 1] === "-" || head[head.length - 1] === "–") && clockBefore(head.slice(0, -1)));
    // 12.48 és 14.05 óra között, 10.30-11.30 között (its dash read as és): paired with a time the words say is one,
    // or with a time already read (tíz óra harminc perc és 11.30)
    // (digits alone pair only quarter hours: 10.30-11.30 között, but not the prices 1.25 és 2.50 között)
    const quarter = (minutes: string) => ["00", "15", "30", "45"].includes(minutes);
    if (startsWith(tail, 0, " és ")) {
      const other = clockAt(tail.slice(4));
      const rest = tail.slice(4 + other);
      const next = firstWords(tail.slice(4), 2);
      const between =
        startsWith(rest, 0, " között") && quarter(match.numbers[1].integer) && quarter(str(tail, 2 + other, 4 + other));
      paired =
        paired ||
        (other > 0 && (startsWith(rest, 0, " ór") || between)) ||
        (next.length >= 2 && str(stripped(next[1])) === "óra");
    }
    if (before === "és") {
      let end = head.length;
      while (end > 0 && contains(" és", head[end - 1])) {
        end--;
      }
      const joined = head.slice(0, end);
      const clocks = clockBefore(joined) && quarter(str(joined, end - 2)) && quarter(match.numbers[1].integer);
      paired = paired || clocks || match.context.before(2) === "óra" || match.context.before(2) === "perc";
    }
    // 12.43 perckor: the perc written after it
    const minuteWord = toLower(match.context.after()).startsWith("perc");
    const cued =
      paired || minuteWord || TIME_WORDS.has(before) || ora !== -1 || WEEKDAYS.some((day) => before.startsWith(day));
    if (match.separator === "." && suffix === "" && !cued && match.numbers[1].integer !== "00") {
      return undefined;
    }
    const hours = value(match.numbers[0]);
    const minutes = value(match.numbers[1]);
    const words = `${cardinal(hours, true)} óra`;
    // (the joiner may already be read as the space before it)
    if (suffix === "" && (dashed || tail[0] === " ") && isUntil(tail.slice(1))) {
      suffix = isBack(minutes === 0n ? words : cardinal(minutes)) ? "tól" : "től"; // 8:00–16:30-ig: nyolc órától
    }
    if (minutes === 0n) {
      return attach(words, suffix); // 14:00-tól: tizennégy órától
    }
    if (suffix !== "") {
      return `${words} ${attach(cardinal(minutes), suffix)}`; // 8:30-kor: nyolc óra harminckor
    }
    return `${words} ${cardinal(minutes, true)}${minuteWord ? "" : " perc"}`;
  }

  protected override readOrdinal(match: Match): string | undefined {
    if (!fits(match.numbers[0])) {
      return undefined;
    }
    const n = value(match.numbers[0]);
    const next = toLower(match.context.after());
    // A 2.-at: a második with its suffix
    const suffix = hyphenSuffix(match);
    if (suffix !== "") {
      return attach(ordinal(n), suffix);
    }
    // 86 452 232.: the last group of a grouped number before the full stop, not an ordinal
    const head = match.context.head();
    if (
      match.suffix === "." &&
      match.numbers[0].integer.length === 3 &&
      head.length > 1 &&
      head[head.length - 1] === " " &&
      isDigit(head[head.length - 2])
    ) {
      return undefined;
    }
    // július 10. és 12.: the second day of a date, as its possessive
    const day = match.context.before(2);
    const before = match.context.before();
    if (
      n >= 1n &&
      n <= 31n &&
      (before === "és" || before === "vagy") &&
      (day === "elseje" || day.endsWith("dika") || day.endsWith("dike"))
    ) {
      return dayOfMonth(n);
    }
    // ... Csoport 2024.: a text cut after a number with a dot reads it as the count it may be; after an article, an
    // ordinal (Ő lett a 3.)
    // (the dot that closes the text stays out of the match)
    if (
      match.suffix === "." &&
      match.context.tail().every((c) => c === " " || c === ".") &&
      !ARTICLES.has(match.context.before())
    ) {
      return cardinal(n);
    }
    // Kossuth utca 5.: a house number; Üllői út 323. szám
    if (match.suffix === "." && (STREETS.has(match.context.before()) || next === "szám" || next === "alatt")) {
      return cardinal(n);
    }
    // 2024. március: a year before its month
    if ((MONTHS as readonly string[]).includes(next)) {
      return cardinal(n);
    }
    // 2000. augusztusban, Budapest, 1970.,, 1862. Előadatott: a year before an inflected month, a comma, or a sentence
    const tail = match.context.tail();
    const word = tail.findIndex((c) => c !== " " && c !== ".");
    const month = MONTHS.some((name) => next.startsWith(name));
    if (match.suffix === "." && isYearValue(n) && (month || tail[0] === "," || (word >= 0 && isUpper(tail[word])))) {
      return cardinal(n);
    }
    return ordinal(n);
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    if (match.numbers.length === 2) {
      return `${ordinal(n)}–${ordinal(value(match.numbers[1]))}`; // I-III. osztály: első–harmadik osztály
    }
    // VII-es: hetes; III-at: hármat
    const suffix = hyphenSuffix(match);
    if (suffix !== "") {
      return attach(cardinal(n), suffix);
    }
    const dot = match.text.endsWith(".");
    const tail = match.context.tail();
    const numeral = match.numbers[0].span;
    const letters = numeral.end - numeral.begin > 1;
    // a XX.: a text cut after a numeral, before its noun
    if (!dot && tail[0] === "." && isSentenceEnd(tail, 1) && (letters || ARTICLES.has(match.context.before()))) {
      return ordinal(n);
    }
    const role = romanRole(match, ROMAN_CUES);
    const written = match.context.after();
    const next = toLower(written);
    // Kovács V. Péter: one letter before a capitalized word is an initial, unless a regnal name
    const characters = [...written];
    const dotted = dot || tail[0] === ".";
    const rest = dot ? tail : tail.slice(1);
    const start = skipSpace(rest, 0);
    const name =
      characters.length > 1 &&
      isUpper(characters[0]) &&
      isLower(characters[1]) &&
      rest[0] === " " &&
      start < rest.length &&
      isAlpha(rest[start]);
    // Kovács V. Péter, but és V. Károly: the word before, as written, capitalized
    const heads = lastWords(match.context.head(), 2);
    const previous = heads.length > 0 ? stripped(heads[heads.length - 1]) : [];
    const word = str(previous);
    // a surname: not the first word (unless a known surname), not a regnal name or Szent, and no mark between them
    const head = match.context.head();
    const surname =
      previous.length > 1 &&
      isUpper(previous[0]) &&
      isLower(previous[1]) &&
      (heads.length > 1 || SURNAMES.has(toLower(word))) &&
      str(head, head.length - previous.length - 1) === `${word} ` &&
      !ROMAN_CUES.names.has(toLower(word)) &&
      !ROMAN_CUES.after.has(toLower(word)) &&
      word !== "Szent" &&
      word !== "Boldog";
    if (dotted && !letters && name && ((dot && !ROMAN_CUES.after.has(next)) || surname)) {
      return undefined;
    }
    if (
      dot &&
      (role !== undefined ||
        ROMAN_CUES.after.has(next) ||
        (next !== "" && isAlpha(String.fromCodePoint(next.codePointAt(0)!))))
    ) {
      // IV. Béla: negyedik Béla; XX. század: huszadik század; I. fokú: elsőfokú
      if (next === "fokú" || next === "rendű") {
        return n === 1n ? "első" : n === 2n ? "másod" : ordinal(n).slice(0, -2);
      }
      // I.DAN: apart from the word it touches
      return ordinal(n) + (isAlpha(tail[0]) ? " " : "");
    }
    // Diablo IV, Baldur's Gate III: a title's number
    const before = lastWords(match.context.head(), 1);
    const last = before.length > 0 ? stripped(before[before.length - 1]) : [];
    const titled =
      before.length > 0 && isUpper(last.length === 0 ? " " : last[0]) && letters && !dot && /^[IVX]*$/.test(match.text);
    if (role === undefined && titled) {
      return cardinal(n);
    }
    if (role === undefined) {
      return undefined;
    }
    if (role === RomanRole.NAME) {
      return ordinal(n); // Louis XIV: Louis tizennegyedik
    }
    return cardinal(n);
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    const noun = CURRENCIES[match.unit];
    const suffix = hyphenSuffix(match);
    // 5,00 €: öt euró
    const whole = [...number.fraction].every((c) => c === "0") ? { ...number, fraction: "" } : number;
    const amount =
      match.scale !== ""
        ? this.#scaled(whole, match)
        : whole.fraction === "5"
          ? this.#half(whole)
          : this.#numberWords(whole, true);
    return Hungarian.#withSuffix(amount, noun, suffix);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return attach(this.#scaled(number, match), hyphenSuffix(match));
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return Hungarian.#withSuffix(this.#numberWords(number, true), "százalék", hyphenSuffix(match));
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    // 1 A Mol: the article before a name, not amper
    const after = match.context.after();
    if (match.unit === "A" && match.text.includes(" ") && after !== "" && isUpper([...after][0])) {
      return undefined;
    }
    // 2h 30m: két óra harminc perc
    const head = match.context.head();
    const hours = head.length > 2 && str(head, head.length - 2) === "h " && isDigit(head[head.length - 3]);
    if (match.unit === "m" && (hours || str(head, head.length - 4) === "óra ")) {
      return `${this.#numberWords(number, true)} perc`;
    }
    // 1,5 km: másfél kilométer
    const amount = number.fraction === "5" ? this.#half(number) : this.#numberWords(number, true);
    return Hungarian.#withSuffix(amount, UNITS[match.unit], hyphenSuffix(match));
  }

  protected override readJoiner(match: Match): string | undefined {
    // 3x4: háromszor négy; the multiplier is said on the number before (see attach)
    if (match.kind === Kind.DIMENSION) {
      return "-szor ";
    }
    // 50%-70%, 10€-20€: a range between amounts, not a minus
    const head = match.context.head();
    // 8:00–16:30-ig: nyolc órától tizenhat óra harmincig, the from on the first time
    if ((match.kind === Kind.RANGE || match.kind === Kind.SIGN) && clockBefore(head) && isUntil(match.context.tail())) {
      return " ";
    }
    // (50 % - 70 %: spaced as well, on both sides; 10 % -5 is a minus)
    const spaced = head[head.length - 1] === " " && match.context.tail()[0] === " ";
    let end = head.length;
    while (spaced && end > 0 && head[end - 1] === " ") {
      end--;
    }
    const amount = head.slice(0, end);
    const sign = amount.length;
    if (
      match.kind === Kind.SIGN &&
      sign > 1 &&
      contains("%€$£", amount[sign - 1]) &&
      (isDigit(amount[sign - 2]) || (sign > 2 && amount[sign - 2] === " " && isDigit(amount[sign - 3])))
    ) {
      return "–";
    }
    return super.readJoiner(match);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    const after = match.context.tail().slice(to.integer.length); // slice clamps
    // 1990–95 között: ezerkilencszázkilencven és kilencvenöt között
    const second = match.context.after(2);
    const third = match.context.after(3);
    if (second.startsWith("között") || third.startsWith("között")) {
      return " és ";
    }
    // 8–16-ig: nyolctól tizenhatig
    // 2-8 évig terjedő: kettőtől nyolc évig
    const term = second.endsWith("ig") && third === "terjedő";
    if (startsWith(after, 0, "-ig") || startsWith(after, 0, "-éig") || startsWith(after, 0, " óráig") || term) {
      return isBack(cardinal(value(from))) ? "-tól " : "-től ";
    }
    return this.joiners().range;
  }

  // A number as words; as a count, its final 2 is két
  #numberWords(number: Numeral, count: boolean): string {
    if (number.fraction !== "") {
      // 3,14: három egész tizennégy század; 0,5: nulla egész öt tized
      const head = fits(number) ? cardinal(value(number), true) : digits(number.integer);
      const fraction = number.fraction;
      if (fraction.length > 6) {
        return `${head} egész ${digits(fraction)}`;
      }
      return `${head} egész ${cardinal(parseValue(fraction) ?? 0n, true)} ${PLACES[fraction.length]}`;
    }
    // 10800 forinton: whole; 0036 and numbers past 18 digits digit by digit
    const n = parseValue(number.integer);
    if (n === undefined || (number.integer.length > 1 && number.integer[0] === "0")) {
      return digits(number.integer);
    }
    // 2022 júniusában: a year is said alone, kettő
    const year = number.integer.length === 4 && !number.grouped && isYearValue(n, 1000n, 2100n);
    return cardinal(n, count && !year);
  }

  // 0,5: fél; 1,5: másfél; 2,5: két és fél
  #half(number: Numeral): string {
    if (!fits(number)) {
      return this.#numberWords(number, true);
    }
    const whole = number.integer === "" ? 0n : value(number);
    return whole === 0n ? "fél" : whole === 1n ? "másfél" : `${cardinal(whole, true)} és fél`;
  }

  // 06, 30, 45: a group of a phone number; a leading zero said alone
  #pairWords(group: string): string {
    if (group.length > 1 && group[0] === "0") {
      return `nulla ${this.#pairWords(group.slice(1))}`;
    }
    return cardinal(parseValue(group) ?? 0n);
  }

  // An amount with its scale: ötezer, tízmillió; két és fél milliárd; 0,5 millió: félmillió
  #scaled(number: Numeral, match: Match): string {
    const scale = SCALES[match.scale];
    // az 1,5 millió: after az, the decimal as written
    if (number.fraction === "5" && fits(number) && match.context.before() !== "az") {
      return number.integer === "" || value(number) === 0n ? `fél${scale}` : `${this.#half(number)} ${scale}`;
    }
    if (number.fraction === "" && fits(number) && value(number) <= 2000n) {
      return cardinal(value(number), true) + scale; // 5 ezer: ötezer
    }
    return `${this.#numberWords(number, true)} ${scale}`;
  }

  /**
   * An amount and the word of what it counts, with the suffix on the word: 10%-kal, tíz százalékkal. A one-word number
   * and a one-word unit fuse before -s, -nyi, -ú, -ű (AkH. 12, 119. §): 5%-os, ötszázalékos; but 25%-os, huszonöt
   * százalékos.
   */
  static #withSuffix(amount: string, noun: string, suffix: string): string {
    if (suffix === "") {
      return `${amount} ${noun}`;
    }
    const adjective =
      suffix === "s" ||
      suffix === "os" ||
      suffix === "es" ||
      suffix === "ös" ||
      suffix === "as" ||
      suffix.startsWith("nyi") ||
      suffix === "ú" ||
      suffix === "ű";
    // (not Celsius-fok: a name, or a word with a hyphen, stays apart: öt Celsius-fokos)
    const oneWord = !noun.includes(" ") && !noun.includes("-") && !isUpper(noun[0]);
    const fuses = adjective && SIMPLE.has(amount) && oneWord;
    // 100 Mbps-os: the suffix the writer gave the abbreviation, in the harmony of the last word said (másodperces)
    const last = noun.lastIndexOf(" ");
    const said = last === -1 || isInvariant(suffix) ? suffix : harmonized(noun.slice(last + 1), suffix);
    return amount + (fuses ? "" : " ") + attach(noun, said, false);
  }
}

let instance: Hungarian | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Hungarian());
}
