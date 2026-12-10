import { Kind, match, numeral } from "../../numbers/match.ts";
import { Context } from "../../text/context.ts";
import { Document } from "../../text/document.ts";
import { contains, startsWith, str, type Text } from "../../text/strings.ts";
import { Language, type LanguageHandle } from "../language.ts";
import { isModelCode, romanValue, toDigits as digitsOf } from "../../numbers/scanning.ts";
import { phoneEnd } from "../../numbers/patterns.ts";
import {
  AFTERNOON,
  ANNO_DOMINI,
  BEFORE_SIGN,
  BEFORE_CHRIST,
  CHARACTERS,
  CUE_LINKS,
  CURRENCIES,
  DATE_MARKERS,
  DAY,
  DIGIT_CUES,
  DIGIT_UNITS,
  DIGITS,
  FRACTION,
  GROUP_UNITS,
  HOUR,
  MAX_DECIMALS,
  MINUTE,
  MONTH,
  MORNING,
  NEGATIVE,
  NOON,
  OPERATORS,
  type Operator,
  PERCENT,
  PRICE_CURRENCIES,
  POINT,
  RANGE_TO,
  RATIO,
  REIGN,
  ROMAN_NAMES,
  ROMAN_NOUNS,
  SCALES,
  SCORE_CUES,
  SCORE_RESULTS,
  SECOND,
  SIMPLIFIED,
  SIMPLIFIED_ONLY,
  TRADITIONAL,
  TRADITIONAL_ONLY,
  TWO,
  TWO_BEFORE,
  type Unit,
  UNITS,
  YEAR,
  YEAR_COUNTS,
  YEAR_WORDS,
  SYMBOLS,
  TERMS,
} from "./constants.ts";

function isDigit(c: string | undefined): boolean {
  return c !== undefined && ((c >= "0" && c <= "9") || (c >= "０" && c <= "９"));
}

function isLetter(c: string | undefined): boolean {
  return c !== undefined && ((c >= "a" && c <= "z") || (c >= "A" && c <= "Z"));
}

function digitValue(c: string): number {
  return c <= "9" ? c.codePointAt(0)! - 0x30 : c.codePointAt(0)! - 0xff10;
}

// The character at i, or "" past the end.
function at(s: Text, i: number): string {
  return i >= 0 && i < s.length ? s[i] : "";
}

function before(s: Text, i: number): string {
  return i > 0 ? s[i - 1] : "";
}

// Whether a cue ends at i.
function endsAt(s: Text, i: number, word: string): boolean {
  return i >= word.length && startsWith(s, i - word.length, word);
}

// A number can start at i: no letter, digit, point, or comma after a digit is written right before it.
function freeBefore(s: Text, i: number): boolean {
  const c = before(s, i);
  return !isDigit(c) && !isLetter(c) && c !== "." && !(c === "," && isDigit(before(s, i - 1)));
}

// Length of the digit run starting at i.
function digitsAt(s: Text, i: number): number {
  let j = i;
  while (j < s.length && isDigit(s[j])) {
    j++;
  }
  return j - i;
}

// Length of a number starting at i, with groups of thousands and decimals ("1,234.5"), or 0. Groups may be spaced
// ("148 746") unless a word is written before ("iPhone 11 128GB"), and a space may follow the point before a percentage
// or a scale ("0. 2%").
function numberAt(s: Text, i: number): number {
  const n = digitsAt(s, i);
  if (n === 0) {
    return 0;
  }
  let j = i + n;
  const spaced = at(s, j) === " " && !isLetter(before(s, i)) && !(before(s, i) === " " && isLetter(before(s, i - 1)));
  if (n <= 3 && (at(s, j) === "," || spaced)) {
    for (const separator = at(s, j); at(s, j) === separator && digitsAt(s, j + 1) === 3;) {
      j += 4;
    }
  }
  if (at(s, j) === ".") {
    const space = at(s, j + 1) === " " ? 1 : 0;
    const fraction = digitsAt(s, j + 1 + space);
    const end = j + 1 + space + fraction;
    if (fraction > 0 && (space === 0 || contains("%％万萬亿億", at(s, at(s, end) === " " ? end + 1 : end)))) {
      j = end;
    }
  }
  return j - i;
}

// The value of a run of digits, as a uint64_t of the C++ core.
function valueOf(digits: string): bigint {
  let value = 0n;
  for (const c of digits) {
    if (isDigit(c)) {
      value = BigInt.asUintN(64, value * 10n + BigInt(digitValue(c)));
    }
  }
  return value;
}

// Length of the longest word of a table starting at i, or 0.
function longestAt(s: Text, i: number, table: readonly string[]): number {
  let length = 0;
  for (const word of table) {
    if (word.length > length && startsWith(s, i, word)) {
      length = word.length;
    }
  }
  return length;
}

// Reads the digits of a number without its sign and decimal part, e.g. "1024" -> "一千零二十四", by groups of four
// digits: a zero between digits is read once, and the 2 of a round number of thousands or of the first group is 两
// (两千, 两万), but 二 elsewhere ("2329" -> "二千三百二十九", "182000" -> "十八万二千").
// Digits and words hold only characters below U+10000, so string indexing counts characters.
function integerToWords(digits: string): string | undefined {
  let first = 0;
  while (first + 1 < digits.length && digitValue(digits[first]) === 0) {
    first++;
  }
  digits = digits.slice(first);
  if (digits.length > 4 * GROUP_UNITS.length) {
    return undefined;
  }

  let words = "";
  const groups = Math.floor((digits.length + 3) / 4);
  let zero = false; // A zero is pending: an empty group, or the zeros at the start of a group
  for (let g = 0; g < groups; g++) {
    const end = digits.length - 4 * (groups - 1 - g);
    const group = g === 0 ? digits.slice(0, end) : digits.slice(end - 4, end);
    if (valueOf(group) === 0n) {
      zero = words !== "";
      continue;
    }
    for (let k = 0; k < group.length; k++) {
      const digit = digitValue(group[k]);
      const power = group.length - 1 - k;
      if (digit === 0) {
        zero = words !== "";
        continue;
      }
      if (zero) {
        words += DIGITS[0];
        zero = false;
      }
      const rest = (g === 0 ? 0 : end - 4) + k + 1;
      const round = words === "" && [...digits.slice(rest)].every((c) => digitValue(c) === 0);
      const two = round && digit === 2 && (power === 3 || (g === 0 && group.length === 1 && groups > 1));
      words += two ? TWO : DIGITS[digit];
      words += DIGIT_UNITS[power];
    }
    words += GROUP_UNITS[groups - 1 - g];
    zero = false;
  }

  if (words.startsWith("一十")) {
    words = words.slice(1);
  }
  return words === "" ? DIGITS[0] : words;
}

// Reads a number such as "-1,012.5" ("负一千零一十二点五"); undefined if its integer part has more than 16 digits.
function toCardinal(number: string): string | undefined {
  let sign = "";
  if (number.startsWith("-")) {
    sign = NEGATIVE;
    number = number.slice(1);
  }

  const point = number.indexOf(".");
  const integer = (point === -1 ? number : number.slice(0, point)).replaceAll(/[, ]/g, "");
  let words = integerToWords(integer);
  if (words === undefined) {
    return undefined;
  }

  words = sign + words;
  if (point !== -1 && point + 1 < number.length) {
    words += POINT;
    const from = number[point + 1] === " " ? point + 2 : point + 1;
    for (const c of number.slice(from, from + MAX_DECIMALS)) {
      words += DIGITS[digitValue(c)];
    }
  }
  return words;
}

// A count before a measure: a lone 2 is 两 ("两美元").
function toCount(number: string): string | undefined {
  return number.length === 1 && digitValue(number) === 2 ? TWO : toCardinal(number);
}

// Reads a number digit by digit, such as a year ("2024" -> "二零二四").
function toDigits(number: string): string {
  let words = "";
  for (const c of number) {
    if (c === "-") {
      words += NEGATIVE;
    } else if (c === ".") {
      words += POINT;
    } else if (isDigit(c)) {
      words += DIGITS[digitValue(c)];
    }
  }
  return words;
}

// A match at a position: its length, and the words in its place (undefined to keep it as written).
interface Reading {
  length: number;
  words: string | undefined;
}

// One pass: replaces every reading left to right, like re.sub(). `read` returns the reading at a position, if any.
function substitute(draft: Document, read: (s: Text, i: number) => Reading | undefined): void {
  const text = draft.text();
  for (let i = 0; i < text.length;) {
    const reading = read(text, i);
    if (reading === undefined) {
      i++;
      continue;
    }
    if (reading.words !== undefined) {
      draft.replace({ begin: i, end: i + reading.length }, reading.words);
    }
    i += reading.length;
  }
  draft.commit();
}

// ----- Dates -----

function isYear(digits: string, from = 1000n): boolean {
  const value = valueOf(digits);
  return digits.length === 4 && value >= from && value <= 2099n;
}

function isMonthDay(month: bigint, day: bigint): boolean {
  return month >= 1n && month <= 12n && day >= 1n && day <= 31n;
}

function dateWords(year: string, month: string, day: string): string {
  let words = "";
  if (year !== "") {
    words += toDigits(year) + YEAR;
  }
  if (month !== "") {
    words += toCardinal(month)! + MONTH;
  }
  if (day !== "") {
    words += toCardinal(day)! + DAY;
  }
  return words;
}

// "2008-08-08", "08/2008", "08.08": digit groups with one separator.
function readNumericDate(s: Text, i: number): Reading | undefined {
  const groups = [str(s, i, i + digitsAt(s, i))];
  let j = i + groups[0].length;
  const separator = at(s, j);
  if (!contains("-/.·", separator)) {
    return undefined;
  }
  while (groups.length < 4 && at(s, j) === separator && digitsAt(s, j + 1) > 0) {
    groups.push(str(s, j + 1, j + 1 + digitsAt(s, j + 1)));
    j += 1 + groups.at(-1)!.length;
  }
  if (groups.length < 2 || groups.length > 3 || (at(s, j) === "." && isDigit(at(s, j + 1)))) {
    return undefined;
  }

  const dotted = separator === ".";
  // 10.05%, $12.05, 11.08 s: a decimal amount, which money, percentages and units read
  if (
    dotted &&
    groups.length === 2 &&
    (unitAt(s, j) !== undefined ||
      (at(s, j) === " " && unitAt(s, j + 1) !== undefined) ||
      contains("$€£¥￥", before(s, i)))
  ) {
    return undefined;
  }
  const words = (year: string, month: string, day: string): Reading => ({
    length: j - i,
    words: dateWords(year, month, day),
  });
  if (groups.length === 3) {
    const [a, b, c] = groups;
    if (
      (isYear(a) || (a.length === 2 && (dotted || separator === "/"))) &&
      b.length <= 2 &&
      c.length <= 2 &&
      isMonthDay(valueOf(b), valueOf(c))
    ) {
      return words(a, b, c);
    }
    if (isYear(c) && a.length <= 2 && b.length <= 2) {
      const dayFirst = valueOf(a) > 12n;
      if (isMonthDay(valueOf(dayFirst ? b : a), valueOf(dayFirst ? a : b))) {
        return words(c, dayFirst ? b : a, dayFirst ? a : b);
      }
    }
    return undefined;
  }

  const [a, b] = groups;
  if (
    isYear(a, 1900n) &&
    (b.length === 2 || (b.length === 1 && !dotted)) &&
    isMonthDay(valueOf(b), 1n) &&
    (dotted || valueOf(b) !== (valueOf(a) + 1n) % 100n) &&
    !contains("万亿萬億元%％倍", at(s, j))
  ) {
    return words(a, b, "");
  }
  if (isYear(b, 1900n) && (a.length === 2 || (a.length === 1 && !dotted)) && isMonthDay(valueOf(a), 1n)) {
    return words(b, a, "");
  }
  if (a.length === 2 && b.length === 2 && (a[0] === "0" || b[0] === "0") && isMonthDay(valueOf(a), valueOf(b))) {
    return words("", a, b);
  }
  // (24/10): a day which can't be a month, then the month, in parentheses
  const parenthesized = contains("(（", at(s, i - 1)) && contains(")）", at(s, j));
  if (parenthesized && separator === "/" && valueOf(a) > 12n && isMonthDay(valueOf(b), valueOf(a))) {
    return words("", b, a);
  }
  return undefined;
}

// A word of letters and points at i, in any case, that no letter continues. Returns its length, or 0.
function lettersAt(s: Text, i: number, word: string): number {
  for (let k = 0; k < word.length; k++) {
    if (i + k >= s.length || (s[i + k].codePointAt(0)! | 0x20) !== word.charCodeAt(k)) {
      return 0;
    }
  }
  return isLetter(at(s, i + word.length)) ? 0 : word.length;
}

// An era after a year: "ad", "a.d.", "bc", "b.c.", in any case. Returns its length and whether it is before Christ.
function eraAt(s: Text, i: number): { length: number; bc: boolean } | undefined {
  for (const [era, bc] of [
    ["a.d.", false],
    ["b.c.", true],
    ["ad", false],
    ["bc", true],
  ] as const) {
    const length = lettersAt(s, i, era);
    if (length > 0) {
      return { length, bc };
    }
  }
  return undefined;
}

// "2024年5月1日": years digit by digit (a short year of years as a count), months and days as numbers.
function readWrittenDate(s: Text, i: number): Reading | undefined {
  const NONE = -1;
  // The position of a marker after a number ending at k, maybe after a space: "2020 年"
  const marker = (k: number, markers: string): number => {
    const m = at(s, k) === " " ? k + 1 : k;
    return contains(markers, at(s, m)) ? m : NONE;
  };

  let words = "";
  let j = i;
  const n = digitsAt(s, i);
  const to = digitsAt(s, i + n + 1);
  let year = marker(i + 5 + to, "年");
  if (n === 4 && contains("-~～－—到至", at(s, i + 4)) && (to === 2 || to === 4) && year !== NONE) {
    // "2020-2021年", "2009到2012年"
    words = toDigits(str(s, i, i + 4)) + RANGE_TO + toDigits(str(s, i + 5, i + 5 + to)) + YEAR;
    j = year + 1;
  } else if (((year = marker(i + n, "年")), n >= 2 && n <= 4 && year !== NONE)) {
    // A year of two digits is a count of years ("20年后") unless a month follows or it starts with 0; one of three
    // digits is a year unless it is round and a word of time follows ("700年前"); one of four digits is a year unless
    // it is past 2099 outside an era ("5000年"), or a round thousand before a word of time ("1000年前")
    j = year + 1;
    const k = at(s, j) === " " ? j + 1 : j;
    const month = digitsAt(s, k);
    const value = valueOf(str(s, i, i + n));
    const count = longestAt(s, j, YEAR_COUNTS) > 0 && !startsWith(s, j, "前后") && !startsWith(s, j, "前後");
    const era = endsAt(s, i, ANNO_DOMINI) || endsAt(s, i, BEFORE_CHRIST);
    const digits =
      (n === 4 && (value <= 2099n || era) && !(count && value % 1000n === 0n)) ||
      (n === 2 && (s[i] === "0" || (month >= 1 && month <= 2 && marker(k + month, "月") !== NONE))) ||
      (n === 3 && !(count && value % 10n === 0n));
    words = (digits ? toDigits(str(s, i, i + n)) : toCardinal(str(s, i, i + n))!) + YEAR;
  } else if (n === 4 && isYear(str(s, i, i + 4), 1900n)) {
    // "2020款", a year cited after a name or in brackets, before no count ("Price 2008,", "(2003)", "〔2020〕",
    // "Pro 2020整机"), and one ending a title ("《年鉴2019》")
    const next = at(s, i + 4);
    const count =
      next !== "" &&
      next.codePointAt(0)! > 0x7f &&
      (longestAt(s, i + 4, TWO_BEFORE) > 0 || contains("元万萬亿億", next));
    const cited =
      ((contains("(〔[", before(s, i)) || (before(s, i) === " " && isLetter(before(s, i - 1)))) &&
        !count &&
        !contains("-~/", next)) ||
      next === "”";
    if (cited || longestAt(s, i + 4, YEAR_WORDS) > 0) {
      return { length: 4, words: toDigits(str(s, i, i + 4)) };
    }
  }
  for (const markers of ["月", "日号號"]) {
    const k = j > i && at(s, j) === " " ? j + 1 : j;
    const m = digitsAt(s, k);
    const p = m >= 1 && m <= 2 ? marker(k + m, markers) : NONE;
    if (p !== NONE) {
      words += toCardinal(str(s, k, k + m))! + s[p];
      j = p + 1;
    }
  }

  // "2934bc" -> "公元前二九三四年"
  if (j === i && n <= 4) {
    const era = eraAt(s, i + n);
    if (era !== undefined) {
      return {
        length: n + era.length,
        words: (era.bc ? BEFORE_CHRIST : ANNO_DOMINI) + toDigits(str(s, i, i + n)) + YEAR,
      };
    }
    return undefined;
  }
  if (j === i) {
    return undefined;
  }
  const era = eraAt(s, j);
  if (era !== undefined) {
    return { length: j + era.length - i, words: (era.bc ? BEFORE_CHRIST : ANNO_DOMINI) + words };
  }
  return { length: j - i, words };
}

function readDate(s: Text, i: number): Reading | undefined {
  const afterDate = before(s, i) === "-" && contains(DATE_MARKERS, before(s, i - 1));
  if (!isDigit(at(s, i)) || !freeBefore(s, i) || (contains("-/:", before(s, i)) && !afterDate)) {
    return undefined;
  }
  return readNumericDate(s, i) ?? readWrittenDate(s, i);
}

// ----- Times and ratios -----

// Positions of the parts of a time: [begin, end) of its hours, minutes, and seconds (begin = end without them).
interface Clock {
  length: number;
  hours: [number, number];
  minutes: [number, number];
  seconds: [number, number];
}

// "13:10", "13: 10", "13:10:36", "13:10h"; with an h, "12h30" and "10.00h"
function clockAt(s: Text, i: number): Clock | undefined {
  const h = digitsAt(s, i);
  const separator = at(s, i + h);
  if (h > 0 && digitsAt(s, i + h + 1) === 2 && (separator === "h" || (separator === "." && at(s, i + h + 3) === "h"))) {
    const j = i + h + (separator === "h" ? 3 : 4);
    if (isLetter(at(s, j)) || isDigit(at(s, j))) {
      return undefined;
    }
    return { length: j - i, hours: [i, i + h], minutes: [i + h + 1, i + h + 3], seconds: [0, 0] };
  }
  if (h === 0 || separator !== ":") {
    return undefined;
  }
  let j = i + h + 1;
  if (at(s, j) === " ") {
    j++;
  }
  const m = digitsAt(s, j);
  if (m === 0) {
    return undefined;
  }
  const clock: Clock = { length: 0, hours: [i, i + h], minutes: [j, j + m], seconds: [0, 0] };
  j += m;
  if (at(s, j) === ":" && digitsAt(s, j + 1) === 2) {
    clock.seconds = [j + 1, j + 3];
    j += 3;
  }
  if (at(s, j) === ":" && isDigit(at(s, j + 1))) {
    return undefined;
  }
  if (at(s, j) === "h" && !isLetter(at(s, j + 1))) {
    j++;
  }
  clock.length = j - i;
  return clock;
}

const partOf = (s: Text, [begin, end]: [number, number]): string => str(s, begin, end);
const hasSeconds = (clock: Clock): boolean => clock.seconds[1] > clock.seconds[0];

// A time, not a ratio such as "1:50,000"
function isTime(s: Text, clock: Clock): boolean {
  const [begin, end] = clock.minutes;
  return (
    numberAt(s, begin) === end - begin &&
    clock.hours[1] - clock.hours[0] <= 2 &&
    valueOf(partOf(s, clock.hours)) <= 24n &&
    end - begin === 2 &&
    valueOf(partOf(s, clock.minutes)) <= 59n &&
    (!hasSeconds(clock) || valueOf(partOf(s, clock.seconds)) <= 59n)
  );
}

// "2" -> "两点"
function hourWords(hours: string): string {
  return (valueOf(hours) === 2n ? TWO : toCardinal(hours)!) + HOUR;
}

function timeWords(s: Text, clock: Clock): string {
  const minutes = valueOf(partOf(s, clock.minutes));
  let words = hourWords(partOf(s, clock.hours));
  if (minutes > 0n || hasSeconds(clock)) {
    words += (minutes < 10n && minutes > 0n ? DIGITS[0] : "") + toCardinal(partOf(s, clock.minutes))! + MINUTE;
  }
  if (hasSeconds(clock)) {
    words += toCardinal(partOf(s, clock.seconds))! + SECOND;
  }
  return words;
}

// "am", "a.m.", "pm", "p.m.", in any case. Returns its length and whether it is after noon.
function meridiemAt(s: Text, i: number): { length: number; pm: boolean } | undefined {
  for (const [meridiem, pm] of [
    ["a.m.", false],
    ["p.m.", true],
    ["am", false],
    ["pm", true],
  ] as const) {
    const length = lettersAt(s, i, meridiem);
    if (length > 0) {
      return { length, pm };
    }
  }
  return undefined;
}

// "5'30\"" -> "五分三十秒": minutes and seconds written with primes; seconds from 12 on, as they are no inches
function readPrimes(s: Text, i: number): Reading | undefined {
  const m = digitsAt(s, i);
  const mark = before(s, i) === " " ? i - 1 : i;
  if (
    m === 0 ||
    m > 3 ||
    !contains("'′", at(s, i + m)) ||
    digitsAt(s, i + m + 1) !== 2 ||
    !contains('"″', at(s, i + m + 3)) ||
    isDigit(at(s, i + m + 4)) ||
    contains("°'′", before(s, mark))
  ) {
    return undefined;
  }
  const seconds = str(s, i + m + 1, i + m + 3);
  if (valueOf(seconds) < 12n || valueOf(seconds) > 59n) {
    return undefined;
  }
  return { length: m + 4, words: toCardinal(str(s, i, i + m))! + MINUTE + toCardinal(seconds)! + SECOND };
}

// "13:10:36" -> "十三点十分三十六秒", "1:02pm" -> "下午一点零二分", "8:45-9:00" -> "八点四十五分到九点"; a pair of
// numbers that is no time is a ratio or a score: "2:0" -> "二比零".
function readTime(s: Text, i: number): Reading | undefined {
  if (!isDigit(at(s, i)) || !freeBefore(s, i) || before(s, i) === ":") {
    return undefined;
  }
  const primes = readPrimes(s, i);
  if (primes !== undefined) {
    return primes;
  }
  const clock = clockAt(s, i);
  if (clock === undefined) {
    // An hour before a time: "4-5:30" -> "四点到五点三十分"
    const h = digitsAt(s, i);
    if (h <= 2 && valueOf(str(s, i, i + h)) <= 24n && contains("-~～", at(s, i + h))) {
      const end = clockAt(s, i + h + 1);
      if (end !== undefined && isTime(s, end)) {
        return { length: h + 1 + end.length, words: hourWords(str(s, i, i + h)) + RANGE_TO + timeWords(s, end) };
      }
    }
    return undefined;
  }
  let j = i + clock.length;
  if (!isTime(s, clock)) {
    if (
      hasSeconds(clock) ||
      clock.hours[1] - clock.hours[0] > 3 ||
      clock.minutes[1] - clock.minutes[0] > 3 ||
      at(s, i + clock.hours[1] - clock.hours[0]) !== ":"
    ) {
      return undefined;
    }
    const minutes = clock.minutes[0];
    j = minutes + numberAt(s, minutes); // "1:300,000"
    const second = toCardinal(str(s, minutes, j));
    return second === undefined
      ? undefined
      : { length: j - i, words: toCardinal(partOf(s, clock.hours))! + RATIO + second };
  }

  let words = timeWords(s, clock);
  const space = at(s, j) === " " ? 1 : 0;
  const meridiem = meridiemAt(s, j + space);
  if (meridiem !== undefined) {
    const hours = valueOf(partOf(s, clock.hours));
    words = (!meridiem.pm ? MORNING : hours < 12n ? AFTERNOON : hours === 12n ? NOON : "") + words;
    j += space + meridiem.length;
  } else if (contains("-~～", at(s, j)) && isDigit(at(s, j + 1))) {
    const h = digitsAt(s, j + 1);
    const spaceAfter = at(s, j + 1 + h) === " " ? 1 : 0;
    const end = clockAt(s, j + 1);
    const after = meridiemAt(s, j + 1 + h + spaceAfter);
    if (end !== undefined && isTime(s, end)) {
      words += RANGE_TO + timeWords(s, end);
      j += 1 + end.length;
    } else if (after !== undefined && h <= 2) {
      // An hour with its meridiem after a time: "12:30-4PM" -> "十二点三十分到下午四点"
      const hours = valueOf(str(s, j + 1, j + 1 + h));
      if (hours <= 12n) {
        words +=
          RANGE_TO + (!after.pm ? MORNING : hours < 12n ? AFTERNOON : NOON) + hourWords(str(s, j + 1, j + 1 + h));
        j += 1 + h + spaceAfter + after.length;
      }
    }
  }
  return { length: j - i, words };
}

// ----- Codes: telephone numbers, addresses, numbers with a leading zero -----

// "415-816-3816", "010-64035547": groups of three digits or more, the last of four or more, and no range of years
// or of round numbers.
function phoneAt(s: Text, i: number): number {
  const groups: string[] = [];
  let j = i;
  for (let n = digitsAt(s, j); n >= 3; n = digitsAt(s, j + 1)) {
    if (groups.length > 0) {
      j++;
    }
    groups.push(str(s, j, j + n));
    j += n;
    if (at(s, j) !== "-") {
      break;
    }
  }
  if (
    groups.length < 2 ||
    groups.at(-1)!.length < 4 ||
    groups.length > 3 ||
    at(s, j) === "-" ||
    (at(s, j) === "." && isDigit(at(s, j + 1)))
  ) {
    return 0;
  }
  // A range of round numbers: "300-1600米"
  if (groups.length === 2 && valueOf(groups[0]) % 100n === 0n && valueOf(groups[1]) % 100n === 0n) {
    return 0;
  }
  if (groups.length === 2 && groups[0].length === 4 && groups[1].length === 4) {
    const next = at(s, j);
    const years = isYear(groups[0], 1500n) && isYear(groups[1], 1500n);
    if (years || (next !== "" && (next.codePointAt(0)! > 0x7f || isLetter(next)))) {
      return 0;
    }
  }
  return j - i;
}

function codeWords(code: string): string {
  let words = "";
  for (const c of code) {
    words += c === "-" || c === " " ? " " : toDigits(c);
  }
  return words;
}

// A cue of a table ends at i, maybe followed by a link: "尾号是"
function cueBefore(s: Text, i: number, cues: readonly string[]): boolean {
  const cueAt = (end: number): boolean => cues.some((cue) => endsAt(s, end, cue));
  return cueAt(i) || CUE_LINKS.some((link) => endsAt(s, i, link) && cueAt(i - link.length));
}

function readCode(s: Text, i: number): Reading | undefined {
  // "(310)726-7887"
  if (at(s, i) === "(" && !isDigit(before(s, i))) {
    const n = digitsAt(s, i + 1);
    const j = i + 2 + n;
    const space = at(s, j) === " " ? 1 : 0;
    if ((n === 3 || n === 4) && at(s, j - 1) === ")") {
      const phone = phoneAt(s, j + space);
      if (phone > 0) {
        return {
          length: j + space + phone - i,
          words:
            "(" +
            toDigits(str(s, i + 1, i + 1 + n)) +
            ")" +
            (space ? " " : "") +
            codeWords(str(s, j + space, j + space + phone)),
        };
      }
    }
    return undefined;
  }
  // After one or two capitals, a code: "CA1234", "G2501"
  let capitals = 0;
  while (capitals < 3 && i > capitals && at(s, i - capitals - 1) >= "A" && at(s, i - capitals - 1) <= "Z") {
    capitals++;
  }
  const digits = digitsAt(s, i);
  if (
    capitals >= 1 &&
    capitals <= 2 &&
    !isLetter(before(s, i - capitals)) &&
    (digits === 3 || digits === 4) &&
    !(at(s, i + digits) === "." && isDigit(at(s, i + digits + 1)))
  ) {
    return { length: digits, words: toDigits(str(s, i, i + digits)) };
  }
  // "+48 123 456 789", "0800 123 456": a phone number in spaced groups, digit by digit
  // (加 as the symbols said a + at the start or after a Latin letter, a space, or a dot: not 增加)
  const plus = before(s, i) === "加" && (i === 1 || at(s, i - 2).codePointAt(0)! < 0x80);
  const end = phoneEnd(s, i, plus);
  if (end > i) {
    return { length: end - i, words: codeWords(str(s, i, end)) };
  }
  // "v1.2.3": a version after a v standing alone, read below
  const versioned = contains("vV", before(s, i)) && freeBefore(s, i - 1) && at(s, i + digitsAt(s, i)) === ".";
  if (
    !isDigit(at(s, i)) ||
    !(freeBefore(s, i) || versioned) ||
    contains("-/", before(s, i)) ||
    (before(s, i) === ":" && isDigit(before(s, i - 1)))
  ) {
    return undefined;
  }
  const n = digitsAt(s, i);
  const next = at(s, i + n);
  const phone = phoneAt(s, i);
  if (phone > 0) {
    return { length: phone, words: codeWords(str(s, i, i + phone)) };
  }
  // A mobile number, "13800138000"
  if (n === 11 && at(s, i) === "1" && digitValue(at(s, i + 1)) >= 3 && !(next === "." && isDigit(at(s, i + n + 1)))) {
    return { length: n, words: toDigits(str(s, i, i + n)) };
  }
  // After a word such as 尾号
  if (n >= 3 && cueBefore(s, i, DIGIT_CUES)) {
    let j = i + n;
    while (at(s, j) === "-" && digitsAt(s, j + 1) > 0) {
      j += 1 + digitsAt(s, j + 1);
    }
    return { length: j - i, words: codeWords(str(s, i, j)) };
  }
  // An address or a section, "127.0.0.1", "8.2.4"; but groups of three are thousands, as no number has two decimal
  // points: "2.000.000" -> "二百万"
  if (next === "." && digitsAt(s, i + n + 1) > 0) {
    let j = i + n;
    let groups = 1;
    let thousands = n <= 3;
    let digits = str(s, i, i + n);
    while (at(s, j) === "." && digitsAt(s, j + 1) > 0) {
      thousands = thousands && digitsAt(s, j + 1) === 3;
      digits += str(s, j + 1, j + 1 + digitsAt(s, j + 1));
      j += 1 + digitsAt(s, j + 1);
      groups++;
    }
    if (groups >= 3 && thousands) {
      return { length: j - i, words: toCardinal(digits) };
    }
    return groups >= 3 ? { length: j - i, words: toDigits(str(s, i, j)) } : undefined;
  }
  // A leading zero, "007", and a generation, "80后"
  const generation = n === 2 && digitValue(at(s, i + 1)) === 0 && contains("后後", next);
  const grouped = contains(" ,", before(s, i)) && (isDigit(before(s, i - 1)) || before(s, i - 1) === ",");
  if (
    n >= 2 &&
    (digitValue(at(s, i)) === 0 || generation) &&
    !grouped &&
    !(next === "," && digitsAt(s, i + n + 1) === 3)
  ) {
    return { length: n, words: toDigits(str(s, i, i + n)) };
  }
  return undefined;
}

// ----- Money, units, and percentages -----

// The unit starting at i, if a letter or digit doesn't continue it.
function unitAt(s: Text, i: number): Unit | undefined {
  let found: Unit | undefined;
  for (const unit of UNITS) {
    if ((found === undefined || unit.symbol.length > found.symbol.length) && startsWith(s, i, unit.symbol)) {
      const next = at(s, i + unit.symbol.length);
      if (!isLetter(next) && !isDigit(next)) {
        found = unit;
      }
    }
  }
  return found;
}

// The unit a price is per, after a slash: "/kg" -> "一千克", "/个" -> "一" (the character stays): a price per one unit
function perUnit(s: Text, i: number): Reading | undefined {
  if (at(s, i) !== "/") {
    return undefined;
  }
  const unit = unitAt(s, i + 1);
  if (unit !== undefined && unit.per === "" && unit.word !== "") {
    return { length: 1 + unit.symbol.length, words: "一" + unit.word };
  }
  const c = at(s, i + 1);
  if (c >= "\u4e00" && c <= "\u9fff") {
    return { length: 1, words: "一" };
  }
  return undefined;
}

// "$1.5万" -> "一点五万美元", "$5/kg" -> "五美元一千克"
function readMoney(s: Text, i: number): Reading | undefined {
  // "-$5" -> "负五美元"
  if (at(s, i) === "-" && !isDigit(before(s, i)) && !isLetter(before(s, i))) {
    const money = readMoney(s, i + 1);
    return money?.words !== undefined ? { length: money.length + 1, words: NEGATIVE + money.words } : undefined;
  }
  for (const { symbol, name } of CURRENCIES) {
    if (!startsWith(s, i, symbol) || (isLetter(symbol[0]) && isLetter(before(s, i)))) {
      continue;
    }
    let j = i + symbol.length;
    if (at(s, j) === " ") {
      j++;
    }
    const n = numberAt(s, j);
    if (n === 0) {
      return undefined;
    }
    const number = toCount(str(s, j, j + n));
    if (number === undefined) {
      return undefined;
    }
    const scale = longestAt(s, j + n, SCALES);
    // A range of amounts: "$50-60" -> "五十到六十美元", "$7,000-$10,000" -> "七千美元到一万美元"
    const k = j + n + scale;
    if (contains("-~～", at(s, k))) {
      const m = k + 1 + (startsWith(s, k + 1, symbol) ? symbol.length : 0);
      const n2 = numberAt(s, m);
      const high = n2 > 0 ? toCount(str(s, m, m + n2)) : undefined;
      if (high !== undefined) {
        const scale2 = longestAt(s, m + n2, SCALES);
        const currency = contains("元圓圆块塊", at(s, m + n2 + scale2)) ? "" : name;
        const low = number + str(s, j + n, j + n + scale) + (m > k + 1 ? currency : "");
        return {
          length: m + n2 + scale2 - i,
          words: low + RANGE_TO + high + str(s, m + n2, m + n2 + scale2) + currency,
        };
      }
    }
    // "$500元" names its currency once
    const currency = contains("元圓圆块塊", at(s, j + n + scale)) ? "" : name;
    const per = perUnit(s, j + n + scale);
    return {
      length: j + n + scale + (per?.length ?? 0) - i,
      words: number + str(s, j + n, j + n + scale) + currency + (per?.words ?? ""),
    };
  }
  return undefined;
}

// "5 €" -> "五欧元", "5-10 €" -> "五到十欧元": an amount, or a range of two, with its currency after it
function readMoneyAfter(s: Text, i: number): Reading | undefined {
  const n = numberAt(s, i);
  if (n === 0 || !freeBefore(s, i)) {
    return undefined;
  }
  const m = contains("-~～", at(s, i + n)) ? numberAt(s, i + n + 1) : 0;
  const j = m > 0 ? i + n + 1 + m : i + n;
  const k = at(s, j) === " " ? j + 1 : j;
  for (const { symbol, name } of CURRENCIES) {
    const end = k + symbol.length;
    if (!startsWith(s, k, symbol) || isLetter(at(s, end)) || isDigit(at(s, end))) {
      continue;
    }
    const low = toCount(str(s, i, i + n));
    const high = m > 0 ? toCount(str(s, i + n + 1, i + n + 1 + m)) : "";
    if (low === undefined || high === undefined) {
      return undefined;
    }
    return { length: end - i, words: low + (m > 0 ? RANGE_TO + high : "") + name };
  }
  return undefined;
}

// "5元/kg" -> "五元一千克", "10元/个" -> "十元一个"
function readPrice(s: Text, i: number): Reading | undefined {
  const n = numberAt(s, i);
  if (n === 0 || !freeBefore(s, i)) {
    return undefined;
  }
  const j = at(s, i + n) === " " ? i + n + 1 : i + n;
  const currency = longestAt(s, j, PRICE_CURRENCIES);
  const per = currency > 0 ? perUnit(s, j + currency) : undefined;
  const number = toCount(str(s, i, i + n));
  if (per === undefined || number === undefined) {
    return undefined;
  }
  return { length: j + currency + per.length - i, words: number + str(s, j, j + currency) + per.words };
}

// "25kg" -> "二十五千克", "5-6mm" -> "五到六毫米", "4.4×4.1 cm" -> "四点四乘四点一厘米", "-5%" -> "负百分之五"
function readMeasure(s: Text, i: number): Reading | undefined {
  const negative = at(s, i) === "-" && !isDigit(before(s, i)) && !isLetter(before(s, i));
  const start = negative ? i + 1 : i;
  // After a letter, only a percentage: "GDP10%"
  const afterLetter = !negative && isLetter(before(s, i));
  if (!isDigit(at(s, start)) || (!negative && !afterLetter && !freeBefore(s, i))) {
    return undefined;
  }

  // The numbers of the quantity: one, a range of two, or a product
  const numbers = [str(s, start, start + numberAt(s, start))];
  let j = start + numbers[0].length;
  let joint = "";
  if (contains("-~～×x", at(s, j)) && numberAt(s, j + 1) > 0 && !negative) {
    joint = at(s, j);
    while (at(s, j) === joint && numberAt(s, j + 1) > 0 && (contains("×x", joint) || numbers.length < 2)) {
      numbers.push(str(s, j + 1, j + 1 + numberAt(s, j + 1)));
      j += 1 + numbers.at(-1)!.length;
    }
  }

  const unitAfter = (end: number): [Unit | undefined, number] => {
    const unit = unitAt(s, end);
    if (unit !== undefined) {
      return [unit, end + unit.symbol.length];
    }
    if (at(s, end) === " ") {
      // A unit of one letter is a word after a space, unless a bracket or a mark closes it, the text ends, or a range
      // comes before: "230 W Cermak Road", but "(76 m)", "11.08 s", "100-200 m"
      const spaced = unitAt(s, end + 1);
      if (
        spaced !== undefined &&
        (!(spaced.symbol.length === 1 && isLetter(spaced.symbol)) ||
          numbers.length > 1 ||
          end + 2 === s.length ||
          contains(")）.,;!?。，、", at(s, end + 2)))
      ) {
        return [spaced, end + 1 + spaced.symbol.length];
      }
    }
    return [undefined, end];
  };
  let [unit, end] = unitAfter(j);
  if (unit === undefined && numbers.length > 1) {
    // Only the first number has a unit: "5-6" before nothing is a range for a later pass
    numbers.length = 1;
    [unit, end] = unitAfter(start + numbers[0].length);
  }
  // An s glued to a whole number is no seconds: a decade or a plural (1990s, 80s)
  const plural =
    unit !== undefined && unit.symbol === "s" && end === j + 1 && [...numbers[numbers.length - 1]].every(isDigit);
  if (unit === undefined || plural || (afterLetter && unit.word !== "")) {
    return undefined;
  }

  const found = unit;
  const quantity = (number: string): string | undefined => (found.counted ? toCount(number) : toCardinal(number));
  let words = negative ? NEGATIVE : "";
  words += unit.per;
  for (let k = 0; k < numbers.length; k++) {
    const number = quantity(numbers[k]);
    if (number === undefined) {
      return undefined;
    }
    if (k > 0) {
      words += contains("×x", joint) ? "乘" : RANGE_TO;
    }
    words += number;
  }
  words += unit.word;

  // "10%-20%" -> "百分之十到百分之二十"; a spaced dash only between percentages: "50 % - 70 %"
  const dash = startsWith(s, end, " - ") && unit.symbol === "%" ? end + 1 : end;
  if (numbers.length === 1 && contains("-~～", at(s, dash))) {
    const from = dash === end ? dash + 1 : dash + 2;
    const n = numberAt(s, from);
    const [next, nextEnd] = unitAfter(from + n);
    const equation = dash !== end && at(s, nextEnd + (at(s, nextEnd) === " " ? 1 : 0)) === "="; // Not "5% - 3% = 2%"
    const number = quantity(str(s, from, from + n));
    if (n > 0 && number !== undefined && next === unit && !equation) {
      words += RANGE_TO + unit.per + number + unit.word;
      end = nextEnd;
    }
  }
  return { length: end - i, words };
}

// ----- Expressions, fractions, ranges -----

// "1+2=3" -> "一加二等于三"; a minus counts only in an equation.
function readMath(s: Text, i: number): Reading | undefined {
  const start = at(s, i) === "-" && !isDigit(before(s, i)) && !isLetter(before(s, i)) ? i + 1 : i;
  if (!isDigit(at(s, start)) || !freeBefore(s, i)) {
    return undefined;
  }
  let j = start + numberAt(s, start);
  let words = toCardinal(str(s, i, j));
  // Each operation: its symbol, its end, and the words up to it
  const operations: { symbol: string; end: number; words: string }[] = [];
  while (words !== undefined) {
    let k = at(s, j) === " " ? j + 1 : j;
    let op: Operator | undefined;
    for (const o of OPERATORS) {
      if (startsWith(s, k, o.symbol) && o.symbol.length > (op?.symbol.length ?? 0)) {
        op = o;
      }
    }
    // 0x1F: a hexadecimal prefix, not a product
    if (op === undefined || (op.symbol === "x" && k === start + 1 && at(s, start) === "0")) {
      break;
    }
    k += op.symbol.length;
    if (at(s, k) === " ") {
      k++;
    }
    // A negative operand: "5-8=-3"
    let n = numberAt(s, k);
    if (n === 0 && at(s, k) === "-" && numberAt(s, k + 1) > 0) {
      n = numberAt(s, k + 1) + 1;
    }
    const operand = toCardinal(str(s, k, k + n));
    if (n === 0 || operand === undefined) {
      break;
    }
    j = k + n;
    words += op.word + operand;
    operations.push({ symbol: op.symbol, end: j, words });
  }
  // Without an equals sign, a minus is a dash: keep the operations before the first one
  if (!operations.some((o) => o.symbol === "=")) {
    const minus = operations.findIndex((o) => o.symbol === "-");
    if (minus !== -1) {
      operations.length = minus;
    }
  }
  const last = operations.at(-1);
  return last === undefined ? undefined : { length: last.end - i, words: last.words };
}

// "1/3" -> "三分之一", "-1/3" -> "负三分之一", "2009/10" -> "二零零九到一零"
function readFraction(s: Text, i: number): Reading | undefined {
  const negative = at(s, i) === "-" && !isDigit(before(s, i)) && !isLetter(before(s, i));
  const start = negative ? i + 1 : i;
  if (!isDigit(at(s, start)) || !freeBefore(s, i) || before(s, i) === "/") {
    return undefined;
  }
  const a = digitsAt(s, start);
  let j = start + a;
  const spaced = at(s, j) === " ";
  if (at(s, j + (spaced ? 1 : 0)) !== "/" || (spaced && at(s, j + 2) !== " ")) {
    return undefined;
  }
  j += spaced ? 3 : 1;
  const b = digitsAt(s, j);
  if (b === 0 || (at(s, j + b) === "/" && isDigit(at(s, j + b + 1)))) {
    return undefined;
  }
  const numerator = str(s, start, start + a);
  const denominator = str(s, j, j + b);
  const first = valueOf(numerator);
  const second = valueOf(denominator);
  if (
    !negative &&
    !spaced &&
    isYear(numerator, 1500n) &&
    ((b === 2 && second === (first + 1n) % 100n) || (b === 4 && second === first + 1n))
  ) {
    return { length: j + b - i, words: toDigits(numerator) + RANGE_TO + toDigits(denominator) };
  }
  const top = toCardinal(numerator);
  const bottom = toCardinal(denominator);
  if (top === undefined || bottom === undefined) {
    return { length: j + b - i, words: undefined };
  }
  return { length: j + b - i, words: (negative ? NEGATIVE : "") + bottom + FRACTION + top };
}

// "3-5" -> "三到五", "1995-2002" -> "一九九五到二零零二"; a second number below the first is no range.
function readRange(s: Text, i: number): Reading | undefined {
  if (!isDigit(at(s, i)) || !freeBefore(s, i) || before(s, i) === "-") {
    return undefined;
  }
  const a = numberAt(s, i);
  // "10 - 15": a hyphen with spaces around it (an equation is read before)
  const spaced = at(s, i + a) === " " && at(s, i + a + 1) === "-" && at(s, i + a + 2) === " ";
  const j = spaced ? i + a + 1 : i + a;
  if (!contains("-~～－—", at(s, j))) {
    return undefined;
  }
  const k = spaced ? j + 2 : j + 1; // Where the second number starts
  const b = numberAt(s, k);
  const end = k + b;
  const equation = spaced && at(s, end) === " " && at(s, end + 1) === "="; // "1 - 2 = -1": a minus
  if (b === 0 || equation || isLetter(at(s, end)) || (at(s, end) === "-" && isDigit(at(s, end + 1)))) {
    return undefined;
  }
  const from = str(s, i, i + a);
  const to = str(s, k, end);
  const integerOf = (number: string): string => (number.includes(".") ? number.slice(0, number.indexOf(".")) : number);
  const first = valueOf(integerOf(from));
  const second = valueOf(integerOf(to));
  const range = match({
    kind: Kind.RANGE,
    numbers: [
      numeral({ span: { begin: 0, end: 0 }, integer: from }),
      numeral({ span: { begin: 0, end: 0 }, integer: to }),
    ],
  });
  range.context = new Context(s, { begin: j, end: j + 1 });
  if (isModelCode(range)) {
    return undefined; // "Boeing 737-800"
  }
  if (
    (isYear(from, 1500n) && isYear(to, 1500n) && second > first && !(first % 100n === 0n && second % 100n === 0n)) ||
    (isYear(from) && b === 2 && (second > first % 100n || second === (first + 1n) % 100n))
  ) {
    return { length: end - i, words: toDigits(from) + RANGE_TO + toDigits(to) };
  }
  // A score: "23-0", "比分为1-2"
  const address = contains("号號室座楼樓", at(s, end)) || (b > 1 && to[0] === "0");
  const cued = cueBefore(s, i, SCORE_CUES) || longestAt(s, end, SCORE_RESULTS) > 0;
  if (!address && a <= 3 && b <= 3 && ((second < first && a <= 2 && b <= 2) || cued)) {
    return { length: end - i, words: toCardinal(from)! + RATIO + toCardinal(to)! };
  }
  if (second < first) {
    return undefined;
  }
  // A count before a measure word: "1-2所" -> "一到两所"
  const counted = longestAt(s, end, TWO_BEFORE) > 0;
  const low = counted ? toCount(from) : toCardinal(from);
  const high = counted ? toCount(to) : toCardinal(to);
  if (low === undefined || high === undefined) {
    return undefined;
  }
  return { length: end - i, words: low + RANGE_TO + high };
}

// "Napoleon III" -> "Napoleon 三世", "Mark II" -> "Mark 二", "第II卷" -> "第二卷"
function readRoman(s: Text, i: number): Reading | undefined {
  let n = 0;
  while (contains("IVXLCDM", at(s, i + n))) {
    n++;
  }
  // One letter only if it is I, V, or X: Class C, Type C stay letters
  if (n === 0 || isLetter(before(s, i)) || isLetter(at(s, i + n)) || (n === 1 && !contains("IVX", s[i]))) {
    return undefined;
  }
  const value = romanValue(str(s, i, i + n));
  if (value === undefined) {
    return undefined;
  }
  let word = ""; // The word before, in lower case
  for (let k = i - (before(s, i) === " " ? 1 : 0); k > 0 && isLetter(s[k - 1]); k--) {
    word = s[k - 1].toLowerCase() + word;
  }
  const cardinal = toCardinal(digitsOf(value))!;
  if (before(s, i) === " " && ROMAN_NAMES.includes(word)) {
    return { length: n, words: cardinal + REIGN };
  }
  const noun = before(s, i) === " " && ROMAN_NOUNS.includes(word);
  if (noun || before(s, i) === "第") {
    return { length: n, words: cardinal };
  }
  return { length: n, words: undefined };
}

// "2个" -> "两个"
function readTwo(s: Text, i: number): Reading | undefined {
  if (
    !isDigit(at(s, i)) ||
    digitValue(at(s, i)) !== 2 ||
    !freeBefore(s, i) ||
    contains("第-:/", before(s, i)) ||
    isDigit(at(s, i + 1)) ||
    (contains(".,", at(s, i + 1)) && isDigit(at(s, i + 2)))
  ) {
    return undefined;
  }
  const word = longestAt(s, i + 1, TWO_BEFORE);
  if (word === 0 || (str(s, i + 1, i + 1 + word) === "年" && contains("级級", at(s, i + 2)))) {
    return undefined;
  }
  return { length: 1, words: TWO };
}

// Any other number: "-12.5" -> "负十二点五"
function readNumber(s: Text, i: number): Reading | undefined {
  // A decimal without its leading zero: ".5" -> "零点五"; not after a number an earlier pass read: "二.49"
  if (
    at(s, i) === "." &&
    isDigit(at(s, i + 1)) &&
    freeBefore(s, i) &&
    !contains("〇零一二两兩三四五六七八九十百千万萬亿億兆", before(s, i))
  ) {
    const n = digitsAt(s, i + 1);
    return { length: 1 + n, words: toCardinal(`0${str(s, i, i + 1 + n)}`) };
  }
  if (at(s, i) === "-" && contains("万萬亿億", before(s, i)) && isDigit(at(s, i + 1))) {
    return { length: 1, words: RANGE_TO }; // "3万-5万"
  }
  let sign =
    at(s, i) === "-" && !isDigit(before(s, i)) && !isLetter(before(s, i)) && !contains(DATE_MARKERS, before(s, i));
  if (sign && startsWith(s, i + 1, PERCENT)) {
    return { length: 1, words: NEGATIVE }; // "-百分之1"
  }
  // A hyphen joins a name and its number: "米格-15", "COVID -19"
  const c = before(s, i);
  if ((c >= "\u4e00" && c <= "\u9fff" && !contains(BEFORE_SIGN, c)) || (c === " " && isLetter(before(s, i - 1)))) {
    sign = false;
  }
  const start = sign ? i + 1 : i;
  const n = numberAt(s, start);
  if (n === 0) {
    return undefined;
  }
  return { length: start + n - i, words: toCardinal(str(s, i, start + n)) };
}

// ----- Script -----

function scriptCount(s: Text, characters: string): number {
  return s.filter((c) => contains(characters, c)).length;
}

// Rewrites readings in traditional script, where a 2 before 千, 萬 or 億 is 二 unless the number ends there:
// "兩萬四千" -> "二萬四千", but "兩千"
function toTraditional(words: string): string {
  const out = Array.from(words, (c) => {
    const k = SIMPLIFIED.indexOf(c);
    return k >= 0 ? TRADITIONAL[k] : c;
  });
  for (let k = 0; k + 2 < out.length; k++) {
    if (out[k] === "兩" && contains("千萬億", out[k + 1]) && contains("零一二兩三四五六七八九十百千", out[k + 2])) {
      out[k] = DIGITS[2];
    }
  }
  return out.join("");
}

// --------------------
// ----- Language -----
// --------------------

/**
 * Spells out Arabic numbers in Chinese, after cn2an.transform(text, "an2cn"). In order, it reads dates (years digit
 * by digit), times and scores, codes (telephone numbers, addresses, leading zeros) digit by digit, money, units and
 * percentages, expressions, fractions, ranges, a 2 before a measure word as 两, and plain numbers.
 * Full-width digits count as digits.
 */
class Mandarin extends Language {
  constructor() {
    super({ characters: CHARACTERS, terms: TERMS, symbols: SYMBOLS });
  }

  readNumbers(document: Document): void {
    // Each pass rewrites a draft in turn: later passes see the words of earlier ones
    const draft = new Document(document.text());
    for (const read of [
      readRoman,
      readDate,
      readTime,
      readCode,
      readMoney,
      readMoneyAfter,
      readPrice,
      readMeasure,
      readMath,
      readFraction,
      readRange,
      readTwo,
      readNumber,
    ]) {
      substitute(draft, read);
    }

    // The changes of the draft are the edits of the document, in the script of its text
    const traditional = scriptCount(document.text(), TRADITIONAL_ONLY) > scriptCount(document.text(), SIMPLIFIED_ONLY);
    for (const { span, text } of draft.changes()) {
      document.replace(span, traditional ? toTraditional(text) : text);
    }
  }
}

let instance: Mandarin | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Mandarin());
}
