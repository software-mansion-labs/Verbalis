import {
  digitsEnd,
  isClearAfter,
  isClearBefore,
  isDigitAfter,
  isSentenceEnd,
  keysAt,
  skipSpace,
  type Keys,
} from "../text/scan.ts";
import { Context, firstWords, lastWords, wordsOf } from "../text/context.ts";
import { contains, size, split, startsWith, str, toLower, type Text } from "../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLatin, isLower, isSpace, isUpper, isWord } from "../text/unicode.ts";
import type { DateFormat, Notation, PhoneFormat, PrimeFormat, SuffixFormat } from "./formats.ts";
import { keysOf, SPACED_PHONE_FORMATS, suffixFormat, VERSION_NAMES } from "./formats.ts";
import { Kind, match, numeral, type Match, type Numeral } from "./match.ts";
import {
  CLOSING_QUOTES,
  CURRENCY_SIGNS,
  digitsAt,
  DOUBLE_PRIMES,
  bareWord,
  doublePrimeAt,
  inDoubleQuotation,
  isDayMonth,
  isInchMark,
  isYearValue,
  numbersAt,
  parseValue,
  PRIMES,
  romanValue,
  toDigits,
  value,
} from "./scanning.ts";

// Whether a number follows numbers with these one-letter units, nearest first: in 1h 5m 10s, the 10 follows "mh" (its s
// is seconds then) and the 5 follows "h" (its m is minutes then)
function followsUnits(text: Text, position: number, units: string): boolean {
  let i = position;
  for (const unit of units) {
    if (i < 2 || text[i - 1] !== " " || text[i - 2] !== unit) {
      return false;
    }
    i -= 2;
    const end = i;
    while (i > 0 && isDigit(text[i - 1])) {
      i--;
    }
    if (i === end) {
      return false;
    }
  }
  return true;
}

/**
 * A pattern of a numeric expression. It finds the structure of a match only; how to read it is a language's decision.
 */
export abstract class Pattern {
  readonly kind: Kind;

  constructor(kind: Kind) {
    this.kind = kind;
  }

  /**
   * Matches the expression starting at a position, if there is one.
   * @param text the text, as rewritten by the patterns before.
   * @param position where the expression has to start.
   */
  abstract match(text: Text, position: number): Match | undefined;
}

// What may not stand right before a number, besides letters and digits.
const NUMBER_BOUNDARIES = ".,";

// What may not stand right before an amount: also a hyphen, as in i9-14900K.
const AMOUNT_BOUNDARIES = ".,-";

// Letters that stand for a variable before a minus: x-1
const VARIABLES = "ijkntxyz";

// Time zones, acronyms whose hyphen signs the number after them: GMT -4
const TIME_ZONES: ReadonlySet<string> = new Set(["GMT", "UTC"]);

// Currencies written before an amount, as a sign (CURRENCY_SIGNS) or an ISO code: $600-700 and USD 600 - 700 are the
// range of an amount, read with its currency
const CURRENCY_CODES: ReadonlySet<string> = new Set([
  "EUR",
  "USD",
  "GBP",
  "PLN",
  "CHF",
  "CZK",
  "JPY",
  "CNY",
  "INR",
  "RUB",
  "SEK",
  "NOK",
  "DKK",
  "HUF",
  "CAD",
  "AUD",
  "BRL",
  "MXN",
]);

// Whether a currency is written right before the number starting at a position: $600, € 3, USD 600
function afterCurrency(text: Text, start: number): boolean {
  const sign = start > 0 && text[start - 1] === " " ? start - 1 : start;
  if (sign > 0 && contains(CURRENCY_SIGNS, text[sign - 1])) {
    return true;
  }
  return (
    sign < start &&
    sign >= 3 &&
    (sign === 3 || !isAlnum(text[sign - 4])) &&
    CURRENCY_CODES.has(str(text, sign - 3, sign))
  );
}

// The start of the digits that end at a position: the 600 of $600-700
function digitsStart(text: Text, end: number): number {
  while (end > 0 && isDigit(text[end - 1])) {
    end--;
  }
  return end;
}

// Value of a short run of digits (a day, a month or an hour).
function smallValue(digits: string): number {
  return digits === "" ? 0 : Number(digits);
}

// The numbers of an amount at a position - a range (10-15) or a single number - in the order a regex tries them.
function amountsAt(text: Text, position: number, notation: Notation): Numeral[][] {
  const amounts: Numeral[][] = [];
  if (!isClearBefore(text, position, AMOUNT_BOUNDARIES)) {
    return amounts;
  }

  const firsts = numbersAt(text, position, notation.groupSeparators, notation.decimalSeparators);
  for (const first of firsts) {
    const hyphen = first.span.end;
    if (hyphen < text.length && text[hyphen] === "-") {
      for (const last of numbersAt(text, hyphen + 1, notation.groupSeparators, notation.decimalSeparators)) {
        amounts.push([first, last]);
      }
    }
  }
  for (const number of firsts) {
    amounts.push([number]);
  }

  // .5 kg: a fraction without its integer part
  if (
    firsts.length === 0 &&
    (position === 0 || isSpace(text[position - 1])) && // not a sentence dot: (jury).1° Lugar
    text[position] === "." &&
    contains(notation.decimalSeparators, ".") &&
    isDigitAfter(text, position + 1)
  ) {
    const end = digitsEnd(text, position + 1);
    amounts.push([
      numeral({ span: { begin: position, end }, fraction: str(text, position + 1, end), decimalMark: "." }),
    ]);
  }
  return amounts;
}

// Keys of a single capital letter (W, V), or all the others.
function singleLetters(keys: Keys, single: boolean): string[] {
  return keys.filter((key) => (key.length === 1 && key >= "A" && key <= "Z") === single);
}

// An amount with the units it is counted by after slashes, from per: the /h of 5 km/h, the /m²/an of 125 kWh/m²/an
function withPer(text: Text, match: Match, per: Keys): Match {
  let end = match.span.end;
  while (end + 1 < text.length && text[end] === "/") {
    const key = keysAt(text, end + 1, per).find((unit) => isClearAfter(text, end + 1 + size(unit)));
    if (key === undefined) {
      break;
    }
    end += 1 + size(key);
  }
  if (end > match.span.end) {
    match.suffix = str(text, match.span.end + 1, end);
    // A dot closing both the unit and the text stays with the text: 19,99 €/mies.
    match.span.end = match.suffix.endsWith(".") && isSentenceEnd(text, end) ? end - 1 : end;
  }
  return match;
}

// ----------------------------
// ----- Generic patterns -----
// ----------------------------

// The generic patterns of a language, which read its Notation.
// The currencies written before an amount: symbols, and ISO codes (EUR 560; Euro 560 is a name)
function prefixCurrencies(notation: Notation): Keys {
  return notation.currencies.filter(
    (currency) =>
      ![...currency].every((c) => isAlpha(c)) || (currency.length === 3 && [...currency].every((c) => isUpper(c))),
  );
}

export function genericPatterns(notation: Notation): Pattern[] {
  const patterns: Pattern[] = [
    new IsoDatePattern(),
    new YearMonthPattern(),
    new InternationalPhonePattern(),
    ...SPACED_PHONE_FORMATS.map((format) => new PhonePattern(format)),
    new VersionPattern(notation),
    new EquationMinusPattern(),
    new DifferencePattern(),
    new SumPattern(),
    new SeasonPattern(notation),
    ...(contains(notation.groupSeparators, " ") ? [] : [new GroupedRangePattern()]),
    new PercentRangePattern(notation),
    new RangePattern(notation.codeCues),
    new DimensionPattern(notation),
  ];
  patterns.push(new SignPattern(prefixCurrencies(notation)));
  patterns.push(new RatingPattern(notation));
  if (notation.fractions) {
    patterns.push(new FractionPattern());
  }
  patterns.push(new DurationCuePattern(notation));
  patterns.push(new TimePattern(notation));
  if (notation.timeSuffixes.length > 0) {
    patterns.push(new HourPattern(notation));
  }
  patterns.push(
    new ScorePattern(),
    new PrefixedMoneyPattern(notation),
    new MoneyPattern(notation),
    new ScalePattern(notation),
    new PercentPattern(notation),
    new UnitPattern(notation),
    new CompoundPattern(notation),
    new SpacedCodePattern(),
    new HyphenCodePattern(notation),
    new CodePattern(notation),
    new NumberPattern(notation),
  );
  return patterns;
}

// Where a phone number of the generic forms that starts at a position ends: the digits after a plus, which the
// symbols may have said already (+48 123 456 789), or a leading zero and groups after spaces (0800 123 456); the
// position if none does. For the languages without patterns.
export function phoneEnd(text: Text, position: number, afterPlus: boolean): number {
  if (afterPlus) {
    const phone = new InternationalPhonePattern().match(["+", ...text.slice(position)], 0);
    return phone ? position + phone.span.end - 1 : position;
  }
  for (const format of SPACED_PHONE_FORMATS) {
    const phone = new PhonePattern(format).match(text, position);
    if (phone) {
      return phone.span.end;
    }
  }
  return position;
}

// 2024-05-12: an ISO date. Its numbers are ordered as day, month, year.
export class IsoDatePattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,/-") || digitsEnd(text, position) !== position + 4) {
      return undefined;
    }

    // YYYY-MM-DD, with months and days of one or two digits
    const parts = [digitsAt(text, position)];
    for (let p = position + 4; parts.length < 3;) {
      const end = digitsEnd(text, p + 1);
      if (p >= text.length || text[p] !== "-" || end === p + 1 || end > p + 3) {
        return undefined;
      }
      parts.push(digitsAt(text, p + 1));
      p = end;
    }

    const end = parts[2].span.end;
    const month = smallValue(parts[1].integer);
    const day = smallValue(parts[2].integer);
    if (!isClearAfter(text, end) || isDigitAfter(text, end, ".,/-") || month < 1 || month > 12 || day < 1 || day > 31) {
      return undefined;
    }
    return match({
      kind: Kind.DATE,
      span: { begin: position, end },
      numbers: [parts[2], parts[1], parts[0]],
      separator: "-",
    });
  }
}

// 3.8.10, 10.0.0.51; a chain of thousands groups (1.000.000) is left to numbers.
// Whether a word before a number makes a two-part number a version: Node 20.11, Version 2.4 (see Notation.versions).
export function isVersionWord(word: string, notation: Notation): boolean {
  return VERSION_NAMES.has(word) || notation.versions.has(word);
}

// 3.8.10, 10.0.0.51, and v2.4 or Node 20.11 after a version word; a chain of thousands groups (1.000.000) is left to
// numbers.
class VersionPattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.VERSION);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    // v1.2.3: a v standing alone before the number
    const prefixed =
      position > 0 && contains("vV", text[position - 1]) && isClearBefore(text, position - 1, NUMBER_BOUNDARIES);
    if (!(prefixed || isClearBefore(text, position, NUMBER_BOUNDARIES)) || !isDigit(text[position])) {
      return undefined;
    }

    const parts = [digitsAt(text, position)];
    for (
      let last = parts[0];
      last.span.end + 1 < text.length && text[last.span.end] === "." && isDigit(text[last.span.end + 1]);
    ) {
      last = digitsAt(text, last.span.end + 1);
      parts.push(last);
    }

    const end = parts[parts.length - 1].span.end;
    // A two-part one needs a word before it, and no suffix after it (Windows 3.1'e reads as a number)
    const suffixed = end < text.length && (text[end] === "'" || text[end] === "’");
    const cued =
      parts.length === 2 &&
      !suffixed &&
      (prefixed || isVersionWord(new Context(text, { begin: position, end }).before(), this.#notation));
    if ((parts.length < 3 && !cued) || !isClearAfter(text, end)) {
      return undefined;
    }

    // 1.000.000 is a number, also where a dot is the decimal mark: no number has two
    const thousands = parts[0].integer.length <= 3 && parts.slice(1).every((part) => part.integer.length === 3);
    if (thousands) {
      return undefined;
    }
    return match({
      kind: Kind.VERSION,
      span: { begin: prefixed ? position - 1 : position, end },
      numbers: parts,
      separator: ".",
    });
  }
}

// The " - " of 5 - 3, and the minus sign of 7 − 3 and 7−3.
class DifferencePattern extends Pattern {
  constructor() {
    super(Kind.DIFFERENCE);
  }

  match(text: Text, position: number): Match | undefined {
    // A minus sign between numbers, spaced or not, is always a minus, never a range: 7 − 3, 7−3
    const sign = skipSpace(text, position);
    const number = skipSpace(text, sign + 1);
    if (position > 0 && isDigit(text[position - 1]) && text[sign] === "−" && isDigit(text[number])) {
      return match({ kind: Kind.DIFFERENCE, span: { begin: position, end: number }, separator: "-" });
    }
    if (
      position === 0 ||
      position + 3 >= text.length ||
      str(text, position, position + 3) !== " - " ||
      !isDigit(text[position - 1]) ||
      !isDigit(text[position + 3]) ||
      afterCurrency(text, digitsStart(text, position))
    ) {
      return undefined;
    }
    return match({ kind: Kind.DIFFERENCE, span: { begin: position, end: position + 3 }, separator: "-" });
  }
}

// The "-" of 1-2=5 or 1- 2 = 5: the minus of an equation, not a range.
class EquationMinusPattern extends Pattern {
  constructor() {
    super(Kind.DIFFERENCE);
  }

  match(text: Text, position: number): Match | undefined {
    if (position === 0 || text[position] !== "-" || !isDigit(text[position - 1])) {
      return undefined;
    }
    const number = skipSpace(text, position + 1);
    const end = digitsEnd(text, number);
    if (end === number || skipSpace(text, end) >= text.length || text[skipSpace(text, end)] !== "=") {
      return undefined;
    }
    return match({ kind: Kind.DIFFERENCE, span: { begin: position, end: number }, separator: "-" });
  }
}

// The "+" of 2 + 2 or 90+6, with the spaces around it.
class SumPattern extends Pattern {
  constructor() {
    super(Kind.SUM);
  }

  match(text: Text, position: number): Match | undefined {
    if (position === 0 || !isDigit(text[position - 1])) {
      return undefined;
    }
    let plus = position;
    while (plus < text.length && isSpace(text[plus])) {
      plus++;
    }
    let end = plus + 1;
    while (end < text.length && isSpace(text[end])) {
      end++;
    }
    if (plus >= text.length || text[plus] !== "+" || end >= text.length || !isDigit(text[end])) {
      return undefined;
    }
    return match({ kind: Kind.SUM, span: { begin: position, end }, separator: "+" });
  }
}

function isCodePart(c: string | undefined): boolean {
  return isDigit(c) || isLatin(c);
}

// A code of hyphenated groups starting at a position (see HyphenCodePattern): its end, and whether a group has letters
function hyphenCodeAt(text: Text, position: number, cues: Keys): [number, boolean] | undefined {
  if (position >= text.length || !isCodePart(text[position]) || !isClearBefore(text, position, "'.,-/:")) {
    return undefined;
  }

  // The groups, and whether a hyphen joins two digits, as in a range
  const groups: string[] = [];
  let linked = false;
  let end = position;
  for (;;) {
    const start = end;
    while (end < text.length && isCodePart(text[end])) {
      end++;
    }
    groups.push(str(text, start, end));
    if (end + 1 >= text.length || text[end] !== "-" || !isCodePart(text[end + 1])) {
      break;
    }
    linked ||= isDigit(text[end - 1]) && isDigit(text[end + 1]);
    end++;
  }
  const last = [...groups[groups.length - 1]!];
  const word = !last.some((c) => isDigit(c)) && last.some((c) => isAlpha(c) && !isUpper(c));
  if (!linked || word || !isClearAfter(text, end) || isDigitAfter(text, end, ".,/:")) {
    return undefined;
  }

  // A capital starting a group, or before a digit: CS-, V2, 9Q2
  const letters = groups.some((group) =>
    [...group].some((c, i) => isLatin(c) && isUpper(c) && (i === 0 || (i + 1 < group.length && isDigit(group[i + 1])))),
  );
  if (letters || groups.length >= 3) {
    return [end, letters];
  }
  const [first, second] = [groups[0]!, groups[1]!];
  if (![...first].every((c) => isDigit(c)) || ![...second].every((c) => isDigit(c))) {
    return undefined;
  }
  // The word before: #2026-77, number 2026-77; but a cue doesn't make a span of years a code: case 2019-2020
  const before = position > 0 && isSpace(text[position - 1]) ? position - 1 : position;
  let start = before;
  while (start > 0 && !isSpace(text[start - 1])) {
    start--;
  }
  // A cue of five letters or more also takes its inflected forms, as all but its last letter start them: číslem (číslo)
  const bare = bareWord(text.slice(start, before));
  const cued =
    (position > 0 && text[position - 1] === "#") ||
    cues.some((cue) => bare === cue || (cue.length >= 5 && bare.startsWith(cue.slice(0, -1))));
  const years = isYearValue(parseValue(first) ?? 0n) && isYearValue(parseValue(second) ?? 0n);
  if ((second.length >= 3 && second[0] === "0" && first[0] !== "0") || (cued && first.length >= 3 && !years)) {
    return [end, false];
  }
  return undefined;
}

/**
 * CS-2026-0813, 2026-118-4409, Nr. 2026-0417: groups of digits and Latin letters joined by hyphens, which make a code
 * rather than a range: a group that starts with a capital or has one before a digit (HP-V2-114, ORD-9Q2-77L), three
 * groups or more, or two groups of digits whose second has a leading zero and three digits or more, or whose first has
 * three digits or more after a "#" or a cue word (Notation.codeCues); not a token that a word closes
 * (14-29-jährigen), which stays a range. RangePattern leaves the hyphens of every such code; this one matches a code of
 * digits only, whose numbers are its groups, and leaves one with letters to CodePattern.
 */
export class HyphenCodePattern extends Pattern {
  readonly #cues: Keys;

  constructor(notation: Notation) {
    super(Kind.CODE);
    this.#cues = notation.codeCues;
  }

  match(text: Text, position: number): Match | undefined {
    // One with letters is left to CodePattern, which reads the letters around it too
    const code = hyphenCodeAt(text, position, this.#cues);
    if (code === undefined || code[1]) {
      return undefined;
    }
    const numbers: Numeral[] = [];
    for (let p = position; p < code[0]; p = numbers[numbers.length - 1]!.span.end + 1) {
      numbers.push(digitsAt(text, p));
      const end = numbers[numbers.length - 1]!.span.end;
      if (end !== code[0] && text[end] !== "-") {
        return undefined; // Not only digits: 12-34-56a
      }
    }
    return match({ kind: Kind.CODE, span: { begin: position, end: code[0] }, numbers, separator: "-" });
  }
}

// The "-" of 10-15 and 2020-2022. Its numbers are the digits on both sides.
export class RangePattern extends Pattern {
  readonly #cues: Keys;

  // @param codeCues see Notation.codeCues: a range is never the hyphen of a code (see HyphenCodePattern)
  constructor(codeCues: Keys = []) {
    super(Kind.RANGE);
    this.#cues = codeCues;
  }

  match(text: Text, position: number): Match | undefined {
    if (position === 0 || !isDigit(text[position - 1])) {
      return undefined;
    }

    // A hyphen (normalization writes dashes between numbers as one: 2020 – 2022)
    const end = position + 1;
    if (text[position] !== "-" || !isDigitAfter(text, end)) {
      return undefined;
    }

    // The digits on both sides
    let start = position;
    while (start > 0 && isDigit(text[start - 1])) {
      start--;
    }
    // Not a link of a chain of numbers or single letters: 4-1-4-1, b-c-1-5-b, but 14-29-jährigen
    const link = (letter: number, outer: number): boolean =>
      isDigit(text[letter]) || (isAlpha(text[letter]) && (outer >= text.length || !isAlnum(text[outer])));
    const after = digitsEnd(text, end);
    if (afterCurrency(text, start)) {
      return undefined; // $600-700 million: the range of an amount, read by PrefixedMoneyPattern
    }
    // Nor a hyphen of a code, which HyphenCodePattern or CodePattern reads: CS-2026-0813, Nr. 2026-0417
    let token = start;
    while (token > 0 && (isCodePart(text[token - 1]) || text[token - 1] === "-")) {
      token--;
    }
    while (token < start && !isCodePart(text[token])) {
      token++;
    }
    const code = hyphenCodeAt(text, token, this.#cues);
    if (code !== undefined && code[0] > position) {
      return undefined;
    }
    if (
      (start > 1 && text[start - 1] === "-" && link(start - 2, start - 2 > 0 ? start - 3 : text.length)) ||
      (after + 1 < text.length && text[after] === "-" && link(after + 1, after + 2))
    ) {
      return undefined;
    }
    return match({
      kind: Kind.RANGE,
      span: { begin: position, end },
      numbers: [digitsAt(text, start), digitsAt(text, end)],
      separator: "-",
    });
  }
}

// The "-" or " - " of 50%-70% and 50 % - 70 %: a range of percentages, not the sign of the second (but 5% -3% and
// 5%, -3% are). Its numbers are the percentages on both sides.
export class PercentRangePattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.RANGE);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    const end = startsWith(text, position, " - ") ? position + 3 : position + 1;
    if (position < 2 || text[position - 1] !== "%" || (end === position + 1 && text[position] !== "-")) {
      return undefined;
    }
    // The number before the %, with its fraction: 2,5%
    const last = text[position - 2] === " " ? position - 2 : position - 1;
    let start = digitsStart(text, last);
    if (start >= 2 && contains(this.#notation.decimalSeparators, text[start - 1]) && isDigit(text[start - 2])) {
      start = digitsStart(text, start - 1);
    }
    // The second a percentage too, which no equals sign follows (5% - 3% = 2%)
    const percent = (n: Numeral): boolean => {
      const mark = skipSpace(text, n.span.end);
      const next = skipSpace(text, mark + 1);
      return mark < text.length && text[mark] === "%" && (next >= text.length || text[next] !== "=");
    };
    for (const from of numbersAt(text, start, "", this.#notation.decimalSeparators)) {
      for (const to of numbersAt(text, end, "", this.#notation.decimalSeparators)) {
        if (from.span.end === last && percent(to)) {
          return match({ kind: Kind.RANGE, span: { begin: position, end }, numbers: [from, to], separator: "-" });
        }
      }
    }
    return undefined;
  }
}

// 2003-03: a year and its month; not a range of years, whose end is later (2003-04)
export class YearMonthPattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    const hyphen = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,-/") ||
      hyphen !== position + 4 ||
      hyphen >= text.length ||
      text[hyphen] !== "-"
    ) {
      return undefined;
    }
    const end = digitsEnd(text, hyphen + 1);
    if (end !== hyphen + 3 || !isClearAfter(text, end) || isDigitAfter(text, end, ".-/")) {
      return undefined;
    }
    const year = digitsAt(text, position);
    const month = digitsAt(text, hyphen + 1);
    if (!isYearValue(value(year)) || value(month) < 1n || value(month) > 12n || value(month) > value(year) % 100n) {
      return undefined;
    }
    return match({ kind: Kind.DATE, span: { begin: position, end }, numbers: [year, month], separator: "-" });
  }
}

// 2005-06, 1999/00: a year and a short later year which a range or a fraction would read as written (zero six, zero
// zero): one with a leading zero, or the next one into the next century. Its span takes the mark and the short year;
// its second number is the full year (2006, 2000), or with Notation.shortSeasons the short one without its leading
// zero (6), but the full year into the next century (2000).
export class SeasonPattern extends Pattern {
  readonly #short: boolean;

  constructor(notation: Notation) {
    super(Kind.RANGE);
    this.#short = notation.shortSeasons;
  }

  match(text: Text, position: number): Match | undefined {
    const mark = position + 4;
    if (
      !isClearBefore(text, position, ".,-/") ||
      digitsEnd(text, position) !== mark ||
      mark >= text.length ||
      (text[mark] !== "-" && text[mark] !== "/") ||
      digitsEnd(text, mark + 1) !== mark + 3 ||
      !isClearAfter(text, mark + 3) ||
      isDigitAfter(text, mark + 3, ".,-/:")
    ) {
      return undefined;
    }
    const from = digitsAt(text, position);
    const to = digitsAt(text, mark + 1);
    const year = value(from);
    const a = year % 100n;
    const b = value(to);
    const century = a === 99n && b === 0n;
    const later = to.integer[0] === "0" && b > a; // 2005-06, 2003-07
    if (!isYearValue(year) || !(century || later)) {
      return undefined;
    }
    const full = year - a + b + (century ? 100n : 0n);
    to.integer = toDigits(this.#short && !century ? b : full);
    return match({
      kind: Kind.RANGE,
      span: { begin: mark, end: mark + 3 },
      numbers: [from, to],
      separator: text[mark],
    });
  }
}

// 1 000-2 000: a range of two numbers grouped by spaces, in a language whose numbers aren't (see genericPatterns),
// which would read 000 digit by digit. Its span takes both numbers.
export class GroupedRangePattern extends Pattern {
  constructor() {
    super(Kind.RANGE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,-")) {
      return undefined;
    }
    const from = numbersAt(text, position, " ", "");
    if (from.length === 0 || !from[0].grouped || from[0].span.end >= text.length || text[from[0].span.end] !== "-") {
      return undefined;
    }
    const to = numbersAt(text, from[0].span.end + 1, " ", "");
    if (
      to.length === 0 ||
      !to[0].grouped ||
      !isClearAfter(text, to[0].span.end) ||
      isDigitAfter(text, to[0].span.end, ".,-")
    ) {
      return undefined;
    }
    return match({
      kind: Kind.RANGE,
      span: { begin: position, end: to[0].span.end },
      numbers: [from[0], to[0]],
      separator: "-",
    });
  }
}

// The "x" of 1920x1080, or of 3 m x 4 m (the units are left to UnitPattern).
class DimensionPattern extends Pattern {
  readonly #units: Keys;
  readonly #signs: string;

  constructor(notation: Notation) {
    super(Kind.DIMENSION);
    this.#units = singleLetters(notation.units, false);
    this.#signs = notation.dimensionSigns;
  }

  match(text: Text, position: number): Match | undefined {
    // A number on the left, possibly followed by a unit: 3x4, 3 m x 4
    let numberEnd = 0;
    if (position > 0 && isDigit(text[position - 1])) {
      numberEnd = position;
    } else if (position > 1 && contains(DOUBLE_PRIMES, text[position - 1]) && isDigit(text[position - 2])) {
      numberEnd = position; // 19’07” x 19’07”: after inches
    } else {
      for (const unit of this.#units) {
        const length = size(unit);
        if (position < length || !startsWith(text, position - length, unit)) {
          continue;
        }
        let start = position - length;
        start = start > 0 && isSpace(text[start - 1]) ? start - 1 : start;
        if (start > 0 && isDigit(text[start - 1])) {
          numberEnd = start;
          break;
        }
      }
    }

    // Not a hexadecimal number: 0x1F
    if (numberEnd === 0 || (text[numberEnd - 1] === "0" && isClearBefore(text, numberEnd - 1))) {
      return undefined;
    }

    const x = skipSpace(text, position);
    if (x >= text.length || !contains(this.#signs, text[x])) {
      return undefined;
    }
    const end = skipSpace(text, x + 1);
    if (!isDigitAfter(text, end)) {
      return undefined;
    }
    return match({ kind: Kind.DIMENSION, span: { begin: position, end }, separator: "x" });
  }
}

// 3/4, and 3 1/2: its numbers are then the whole number, the numerator, and the denominator.
export class FractionPattern extends Pattern {
  constructor() {
    super(Kind.FRACTION);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, "./")) {
      return undefined;
    }

    // 3 1/2, -4 1/3, 1 5/3: a whole number of up to three digits, possibly signed, a space, and a fraction
    const whole = text[position] === "-" ? position + 1 : position;
    const wholeEnd = digitsEnd(text, whole);
    if (
      wholeEnd > whole &&
      wholeEnd <= whole + 3 &&
      text[whole] !== "0" &&
      isClearBefore(text, position, "./-:,") &&
      wholeEnd + 1 < text.length &&
      text[wholeEnd] === " "
    ) {
      const fraction = simpleFraction(text, wholeEnd + 1);
      if (fraction && fraction.numbers[0].integer[0] !== "0" && value(fraction.numbers[1]) > 1n) {
        return {
          ...fraction,
          span: { begin: position, end: fraction.span.end },
          numbers: [digitsAt(text, whole), ...fraction.numbers],
        };
      }
    }
    return simpleFraction(text, position);
  }
}

// A fraction without a whole number: 3/4
function simpleFraction(text: Text, position: number): Match | undefined {
  const slash = digitsEnd(text, position);
  if (slash === position || slash >= text.length || text[slash] !== "/") {
    return undefined;
  }

  const end = digitsEnd(text, slash + 1);
  if (end === slash + 1 || !isClearAfter(text, end, "/") || isDigitAfter(text, end, ".,")) {
    return undefined;
  }
  return match({
    kind: Kind.FRACTION,
    span: { begin: position, end },
    numbers: [digitsAt(text, position), digitsAt(text, slash + 1)],
    separator: "/",
  });
}

// 14:30:05: hours, minutes, and seconds
export class SecondsPattern extends Pattern {
  readonly #suffixes: Keys;
  readonly #loose: boolean;

  /**
   * @param suffixes words which may follow it, after an optional space, as part of it: 02:02:23 Uhr.
   * @param loose takes seconds above 59, but no time right after a colon.
   */
  constructor(suffixes: Keys = [], loose = false) {
    super(Kind.TIME);
    this.#suffixes = suffixes;
    this.#loose = loose;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, this.#loose ? ".,:" : ".,")) {
      return undefined;
    }
    const time = match({ kind: Kind.TIME, separator: ":" });
    let end = position;
    for (let i = 0; i < 3; ++i) {
      if (i > 0) {
        if (end >= text.length || text[end] !== ":") {
          return undefined;
        }
        end++;
      }
      const length = digitsEnd(text, end) - end;
      if (length < (i === 0 ? 1 : 2) || length > 2) {
        return undefined;
      }
      time.numbers.push(digitsAt(text, end));
      end += length;
    }
    if (!isClearAfter(text, end) || isDigitAfter(text, end, ".,:") || (!this.#loose && value(time.numbers[2]) > 59n)) {
      return undefined;
    }
    time.span = { begin: position, end };
    const word = skipSpace(text, end);
    for (const key of keysAt(text, word, this.#suffixes)) {
      if (isClearAfter(text, word + key.length)) {
        time.span = { begin: position, end: word + key.length };
        time.suffix = key;
        break;
      }
    }
    return time;
  }
}

// Whether a single mark of minutes or feet stands at a position.
function primeAt(text: Text, position: number): boolean {
  return position < text.length && contains(PRIMES, text[position]) && doublePrimeAt(text, position) === 0;
}
// Whether a single quotation is open before a position, so that a mark there closes it ('Hera Pheri 3') rather than
// follows a number; an apostrophe within a word (l'homme) is no quote. Double quotations: inDoubleQuotation.
function inSingleQuotation(text: Text, position: number): boolean {
  let open = 0;
  for (let i = 0; i < position; ++i) {
    const c = text[i];
    const spaced = i === 0 || isSpace(text[i - 1]) || text[i - 1] === "(";
    const word = i + 1 < text.length && isAlnum(text[i + 1]);
    if (c === "‘" || (contains("'’´", c) && spaced && word)) {
      open++;
    } else if (contains("'’′´", c) && !spaced && !word && open > 0) {
      open--;
    }
  }
  return open > 0;
}

// The text around a number from `begin` to `end`: from `before` words ahead of it to `after` words past its end,
// where its cues stand.
function around(text: Text, begin: number, end: number, before: number, after: number): Text {
  for (let spaces = 0; begin > 0 && spaces < before; --begin) {
    spaces += isSpace(text[begin - 1]) ? 1 : 0;
  }
  for (let spaces = 0; end < text.length && spaces < after; ++end) {
    spaces += isSpace(text[end]) ? 1 : 0;
  }
  return text.slice(begin, end);
}

/**
 * 1:42, 2:03:45, 48:12 Minuten: minutes and seconds, or hours, minutes and seconds, which a duration cue among the
 * two words before or after makes a duration (Notation.durationCues), or a word for minutes right after it
 * (Notation.minuteWords), which it takes. A TIME match with the separator ′, as PrimePattern makes; numbers which
 * are zero at its end are left out, and leading zeros dropped: 2:05:00 is two hours five minutes.
 */
export class DurationCuePattern extends Pattern {
  readonly #cues: Keys;
  readonly #phrases: Keys;
  readonly #minutes: Keys;

  constructor(notation: Notation) {
    super(Kind.TIME);
    this.#cues = notation.durationCues;
    this.#phrases = notation.durationPhrases;
    this.#minutes = notation.minuteWords;
  }

  match(text: Text, position: number): Match | undefined {
    if (this.#cues.length === 0 || !isClearBefore(text, position, ".,:/-")) {
      return undefined;
    }
    const numbers = [];
    let end = position;
    for (let i = 0; i < 3 && (i === 0 || (end + 1 < text.length && text[end] === ":")); ++i) {
      const start = i === 0 ? end : end + 1;
      const digits = digitsEnd(text, start);
      if (digits === start || (i === 0 ? digits - start > 2 : digits - start !== 2)) {
        return undefined;
      }
      let first = start;
      while (first + 1 < digits && text[first] === "0") {
        first++;
      }
      numbers.push(digitsAt(text, first));
      end = digits;
    }
    const count = numbers.length;
    if (
      count < 2 ||
      isDigitAfter(text, end, ".,:") ||
      !isClearAfter(text, end) ||
      numbers.slice(1).some((n) => value(n) > 59n)
    ) {
      return undefined;
    }
    // 48:12 Minuten: minutes and seconds, with their word
    const next = skipSpace(text, end);
    const minutes = count === 2 ? keysAt(text, next, this.#minutes) : [];
    const unit = minutes.length > 0 && isClearAfter(text, next + size(minutes[0]!));
    // dauerte 1:42, 48:12 long: a cue right before it, or among the two words after it short of a mark; but not trvat
    // do 13:00 (until), nor 9:14 SEČ (trval 5 hodin)
    const cue = (word: Text) => {
      const bare = bareWord(word);
      return this.#cues.some((key) => bare.startsWith(key));
    };
    const before = lastWords(text.slice(0, position), 4);
    const spaced = position > 0 && isSpace(text[position - 1]!) && before.length > 0;
    let cued = spaced && cue(before[before.length - 1]!);
    // duur van 3:47: a phrase's cue among the three words before its link
    for (let p = 0; spaced && !cued && p < this.#phrases.length; ++p) {
      const [first, link] = split(this.#phrases[p]!, " ") as [string, string];
      const last = before[before.length - 1]!;
      if (!isAlnum(last[last.length - 1]!) || !bareWord(last).startsWith(link)) {
        continue;
      }
      for (let i = before.length - 1; i-- > 0 && isAlnum(before[i]![before[i]!.length - 1]!) && !cued;) {
        const bare = bareWord(before[i]!);
        if (bare !== first && bare.startsWith(link)) {
          break;
        }
        cued = bare === first;
      }
    }
    for (const word of firstWords(text.slice(end), 2)) {
      if (cued || !isAlnum(word[0]!)) {
        break;
      }
      cued = cue(word);
      if (!isAlnum(word[word.length - 1]!)) {
        break;
      }
    }
    if (!unit && !cued) {
      return undefined;
    }
    while (numbers.length > 1 && value(numbers[numbers.length - 1]!) === 0n) {
      numbers.pop();
    }
    // 48:12 Min. später: the abbreviation's dot is the word's, unless it also ends the sentence
    let stop = unit ? next + size(minutes[0]!) : end;
    if (unit && stop < text.length && text[stop] === "." && !isSentenceEnd(text, stop + 1, true)) {
      stop++;
    }
    return match({
      kind: Kind.TIME,
      span: { begin: position, end: stop },
      numbers,
      unit: count === 3 ? "h" : "min",
      separator: "′",
    });
  }
}

// 9h-17h, 9-17h: a range of whole hours, a TIME match with the separator '-' and the numbers of its two hours
export class HourRangePattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:-/")) {
      return undefined;
    }
    const numbers = [];
    let end = position;
    for (let i = 0; i < 2; i++) {
      const digits = digitsEnd(text, end);
      if (digits === end || digits - end > 2 || value(digitsAt(text, end)) > 24n) {
        return undefined;
      }
      numbers.push(digitsAt(text, end));
      const hour = digits < text.length && text[digits] === "h";
      end = digits + (hour ? 1 : 0);
      // 9h-17h, 9-17h: the second hour has its h
      if (i === 0 ? end >= text.length || text[end] !== "-" : !hour) {
        return undefined;
      }
      end += i === 0 ? 1 : 0;
    }
    if (!isClearAfter(text, end)) {
      return undefined;
    }
    return match({ kind: Kind.TIME, span: { begin: position, end }, numbers, suffix: "h", separator: "-" });
  }
}

// 07°19', 43°39'38": degrees with minutes, and maybe seconds. A TIME match with the separator °: its numbers are the
// degrees, the minutes, and the seconds.
export class CoordinatePattern extends Pattern {
  readonly #compass: Keys;

  /**
   * @param compass letters which may follow it, after an optional space, as its suffix (39°29'43N); seconds before one
   * need no ″.
   */
  constructor(compass: Keys = []) {
    super(Kind.TIME);
    this.#compass = compass;
  }

  match(text: Text, position: number): Match | undefined {
    const degreesEnd = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, NUMBER_BOUNDARIES) ||
      degreesEnd === position ||
      degreesEnd > position + 3 ||
      degreesEnd >= text.length ||
      text[degreesEnd] !== "°"
    ) {
      return undefined;
    }
    const minutes = skipSpace(text, degreesEnd + 1);
    const minutesEnd = digitsEnd(text, minutes);
    if (
      minutesEnd === minutes ||
      minutesEnd > minutes + 2 ||
      smallValue(str(text, minutes, minutesEnd)) > 59 ||
      !primeAt(text, minutesEnd)
    ) {
      return undefined;
    }
    const coordinate = match({
      kind: Kind.TIME,
      numbers: [digitsAt(text, position), digitsAt(text, minutes)],
      separator: "°",
    });
    // A compass letter at a position, after an optional space: N, V
    const compassAt = (at: number): string => {
      const start = skipSpace(text, at);
      return keysAt(text, start, this.#compass).find((key) => isClearAfter(text, start + size(key))) ?? "";
    };
    let end = minutesEnd + 1;
    const seconds = skipSpace(text, end);
    const secondsEnd = digitsEnd(text, seconds);
    const second = digitsAt(text, seconds);
    // 46,13" or 10.2": seconds with a fraction, before their mark
    if (
      secondsEnd + 1 < text.length &&
      (text[secondsEnd] === "," || text[secondsEnd] === ".") &&
      isDigit(text[secondsEnd + 1]) &&
      doublePrimeAt(text, digitsEnd(text, secondsEnd + 1)) > 0
    ) {
      second.decimalMark = text[secondsEnd];
      second.span.end = digitsEnd(text, secondsEnd + 1);
      second.fraction = str(text, secondsEnd + 1, second.span.end);
    }
    const mark = doublePrimeAt(text, second.span.end);
    if (secondsEnd > seconds && secondsEnd <= seconds + 2 && (mark > 0 || compassAt(secondsEnd) !== "")) {
      coordinate.numbers.push(second);
      end = second.span.end + mark;
    }
    const compass = compassAt(end);
    if (compass !== "") {
      coordinate.suffix = compass;
      end = skipSpace(text, end) + size(compass);
    }
    coordinate.span = { begin: position, end };
    return coordinate;
  }
}

/**
 * 1'27"23, 2h11'13", 23"42, 5'9", 18'': a time or a length written with prime marks.
 *
 * A time is a TIME match with the separator ′. Its unit is the unit of its first number, "h", "min", or "s", and each
 * number after it counts the next one; the digits after the seconds mark (23"42) are the fraction of the seconds.
 * Feet and inches (5'9") are a TIME match of the unit "ft". A lone number of inches (18'') is a UNIT match of the
 * unit ″, and of feet (400'), of "ft".
 */
export class PrimePattern extends Pattern {
  readonly #decimals: string;
  readonly #inches: boolean; // Whether the language reads inches (a lone 18″)
  readonly #cues: ReadonlySet<string>;
  readonly #feet: boolean;
  readonly #minutes: ReadonlySet<string>;
  readonly #heights: ReadonlySet<string>;

  constructor(notation: Notation, format: PrimeFormat) {
    super(Kind.TIME);
    this.#decimals = notation.decimalSeparators;
    this.#inches = notation.units.includes("″");
    this.#cues = format.cues;
    this.#feet = format.feet;
    this.#minutes = format.minutes;
    this.#heights = format.heights;
  }

  match(text: Text, position: number): Match | undefined {
    // Not within a number (39 404'', 7:00", RJ-116", R$5,00"), nor the minutes or seconds of coordinates: 43°39'38",
    // 19°01' 29", 134° 41′26″
    const previous = position > 0 && isSpace(text[position - 1]) ? position - 1 : position;
    const follows =
      previous > 0 &&
      (isDigit(text[previous - 1]) || text[previous - 1] === "°" || contains(PRIMES, text[previous - 1]));
    if (!isClearBefore(text, position, ".,:-'’′´°$€£") || follows) {
      return undefined;
    }
    let end = digitsEnd(text, position);
    if (end === position || end - position > 3) {
      return undefined;
    }
    const time = match({ kind: Kind.TIME, numbers: [digitsAt(text, position)], separator: "′" });
    const ending = (at: number, unit: string): Match | undefined => {
      // Not before another mark or a hyphen: 20"', 1/4-20"-Gewinde; but after feet or two or three numbers, a mark may
      // close an open quotation: "I'm 5'5"", she said; “and 6'”
      const marked =
        at < text.length && (contains(PRIMES, text[at]) || contains(DOUBLE_PRIMES, text[at]) || text[at] === "-");
      const closes =
        (time.numbers.length > 1 || unit === "ft") &&
        at < text.length &&
        contains(CLOSING_QUOTES, text[at]) &&
        isClearAfter(text, at + 1) &&
        inDoubleQuotation(text, position);
      if (!closes && (!isClearAfter(text, at) || isDigitAfter(text, at, ".,") || marked)) {
        return undefined;
      }
      time.span = { begin: position, end: at };
      time.unit = unit;
      return time;
    };

    // 2h11'13", 2h 30': hours and minutes, and maybe seconds
    if (end < text.length && text[end] === "h") {
      const minutes = skipSpace(text, end + 1);
      const minutesEnd = digitsEnd(text, minutes);
      if (minutesEnd === minutes || minutesEnd - minutes > 2 || !primeAt(text, minutesEnd)) {
        return undefined;
      }
      time.numbers.push(digitsAt(text, minutes));
      end = minutesEnd + 1;
      const secondsEnd = digitsEnd(text, end);
      if (secondsEnd - end === 2 && doublePrimeAt(text, secondsEnd)) {
        time.numbers.push(digitsAt(text, end));
        end = secondsEnd + doublePrimeAt(text, secondsEnd);
      } else if (!this.#cued(text, this.#cues)) {
        return undefined; // 10h15' may be a clock time
      }
      return ending(end, "h");
    }

    // 3'16", 1'27"23, 5'9", 18' 7.75", 26'8: minutes and seconds, or feet and inches
    if (primeAt(text, end)) {
      const second = skipSpace(text, end + 1);
      for (const number of numbersAt(text, second, "", this.#decimals)) {
        const mark = doublePrimeAt(text, number.span.end);
        const after = number.span.end + mark;
        const fractionEnd = digitsEnd(text, after);
        // Digits right after the seconds are their fraction, and make it a time even in feet: 1'27"23
        const timed = mark > 0 && number.fraction === "" && fractionEnd > after && fractionEnd - after <= 3;
        // Mam 5'5" wzrostu: feet and inches by a word of height, unless the text is about time
        const height =
          !this.#feet &&
          mark > 0 &&
          number.fraction === "" &&
          value(number) < 12n &&
          !this.#cued(text, this.#cues) &&
          this.#cued(around(text, position, number.span.end + mark, 8, 4), this.#heights);
        // 5'30": no inches, so minutes and seconds
        const noInches = mark > 0 && number.fraction === "" && value(number) >= 12n;
        const marked =
          mark > 0 && number.integer.length <= 2 && value(number) < (this.#feet && !timed && !noInches ? 12n : 60n);
        // 26'8 x 17'5: inches without their mark
        const bare =
          this.#feet &&
          !mark &&
          second === end + 1 &&
          number.fraction === "" &&
          number.integer.length <= 2 &&
          value(number) < 12n &&
          !primeAt(text, number.span.end);
        if (!marked && !bare) {
          continue;
        }
        time.numbers.push(number);
        if (timed) {
          const seconds = time.numbers[time.numbers.length - 1];
          seconds.fraction = str(text, after, fractionEnd);
          seconds.span = { begin: seconds.span.begin, end: fractionEnd };
          return ending(fractionEnd, "min");
        }
        if ((this.#feet || height) && !noInches) {
          return ending(after, "ft");
        }
        if (number.fraction !== "" || !(noInches || this.#cued(text, this.#cues))) {
          return undefined;
        }
        return ending(after, "min");
      }
      // 400': feet, unless the mark closes a quotation
      if (inSingleQuotation(text, end)) {
        return undefined;
      }
      if (!this.#feet) {
        // durante más de 10': minutes, by a cue among the three words before it or after it
        return this.#cued(around(text, position, end + 1, 4, 4), this.#minutes) ? ending(end + 1, "min") : undefined;
      }
      time.kind = Kind.UNIT;
      return ending(end + 1, "ft");
    }

    // 23"42: seconds and their fraction; 18'', 5.7": inches, or seconds in a text about time
    for (const number of numbersAt(text, position, "", this.#decimals)) {
      const mark = doublePrimeAt(text, number.span.end);
      // Inches have up to two decimals, without a trailing zero: 5.7", but 20.00" and 3.500" are no inches
      if (!mark || !this.#inches || number.fraction.length > 2 || number.fraction.endsWith("0")) {
        continue;
      }
      time.numbers = [number];
      const after = number.span.end + mark;
      const fractionEnd = digitsEnd(text, after);
      if (fractionEnd > after) {
        if (this.#feet || number.fraction !== "" || fractionEnd - after > 3) {
          return undefined;
        }
        time.numbers[0] = {
          ...number,
          fraction: str(text, after, fractionEnd),
          span: { begin: number.span.begin, end: fractionEnd },
        };
        return ending(fractionEnd, "s");
      }
      // „telewizor 55"”: inches, then the mark that closes the quotation
      if (after < text.length && contains(CLOSING_QUOTES, text[after]) && isClearAfter(text, after + 1)) {
        time.kind = Kind.UNIT;
        time.span = { begin: position, end: after };
        time.unit = "″";
        return time;
      }
      if (!isInchMark(text, number.span.end)) {
        return undefined; // the mark closes a quotation: "Halo Wars 2", Redmi 7”
      }
      // 23″ de retard, sous les 49″: a cue among the eight words before it or the three after it
      if (number.fraction === "" && this.#cued(around(text, position, after, 8, 4), this.#cues)) {
        return ending(after, "s");
      }
      time.kind = Kind.UNIT;
      return ending(after, "″");
    }
    return undefined;
  }

  // Whether a word of a text is one of the cues
  #cued(text: Text, cues: ReadonlySet<string>): boolean {
    return wordsOf(text).some((word) => {
      return cues.has(bareWord(word)); // d'avance
    });
  }
}

// XIXe, XIIवीं: an ordinal written in Roman numerals, with a suffix; one letter only if it is I, V or X.
export class RomanOrdinalPattern extends Pattern {
  readonly #suffixes: Keys;

  constructor(suffixes: Keys) {
    super(Kind.ORDINAL);
    this.#suffixes = suffixes;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position)) {
      return undefined;
    }
    let end = position;
    while (end < text.length && contains("IVXLCDM", text[end])) {
      end++;
    }
    const written = str(text, position, end);
    const roman = romanValue(written);
    if (roman === undefined || (written.length === 1 && written !== "I" && written !== "V" && written !== "X")) {
      return undefined;
    }
    for (const suffix of keysAt(text, end, this.#suffixes)) {
      if (isClearAfter(text, end + suffix.length)) {
        return match({
          kind: Kind.ORDINAL,
          span: { begin: position, end: end + suffix.length },
          numbers: [numeral({ span: { begin: position, end }, integer: toDigits(roman) })],
          suffix,
        });
      }
    }
    return undefined;
  }
}

// 1,000th, 1.000.º, 1 001.ᵉʳ: an ordinal of a grouped number
export class GroupedOrdinalPattern extends Pattern {
  readonly #suffixes: Keys;
  readonly #groupSeparators: string;

  constructor(suffixes: Keys, groupSeparators: string) {
    super(Kind.ORDINAL);
    this.#suffixes = suffixes;
    this.#groupSeparators = groupSeparators;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    for (const number of numbersAt(text, position, this.#groupSeparators, "")) {
      if (!number.grouped) {
        continue;
      }
      for (const key of keysAt(text, number.span.end, this.#suffixes)) {
        if (isClearAfter(text, number.span.end + size(key))) {
          return match({
            kind: Kind.ORDINAL,
            span: { begin: position, end: number.span.end + size(key) },
            numbers: [number],
            suffix: key,
          });
        }
      }
    }
    return undefined;
  }
}

// The "/" of 4,2/5 and 4.5/10: a rating, a decimal out of 5, 10, 20, or 100.
class RatingPattern extends Pattern {
  readonly #decimals: string;

  constructor(notation: Notation) {
    super(Kind.RATING);
    this.#decimals = notation.decimalSeparators;
  }

  match(text: Text, position: number): Match | undefined {
    if (text[position] !== "/" || position < 3 || !isDigit(text[position - 1])) {
      return undefined;
    }
    // A decimal before the slash: 4,2 or 4.5
    let fraction = position;
    while (fraction > 0 && isDigit(text[fraction - 1])) {
      fraction--;
    }
    let whole = fraction - 1;
    if (fraction < 2 || !contains(this.#decimals, text[whole]) || !isDigit(text[whole - 1])) {
      return undefined;
    }
    while (whole > 0 && isDigit(text[whole - 1])) {
      whole--;
    }
    if (!isClearBefore(text, whole, ".,/")) {
      return undefined;
    }
    // 5, 10, 20, or 100 after it
    const end = digitsEnd(text, position + 1);
    const denominator = str(text, position + 1, end);
    if (
      !["5", "10", "20", "100"].includes(denominator) ||
      !isClearAfter(text, end, "/") ||
      isDigitAfter(text, end, ".,")
    ) {
      return undefined;
    }
    return match({ kind: Kind.RATING, span: { begin: position, end: position + 1 }, separator: "/" });
  }
}

// The minus of -5.
export class SignPattern extends Pattern {
  readonly #prefixes: Keys;

  // prefixes: what may stand between the minus and the number, with a space or not: -R$ 50, -%5
  constructor(prefixes: Keys = []) {
    super(Kind.SIGN);
    this.#prefixes = prefixes;
  }

  match(text: Text, position: number): Match | undefined {
    if (text[position] !== "-" && text[position] !== "−") {
      return undefined;
    }
    // x-1: a variable, a letter standing alone (but A-1, F-16, e-2008, u-238 are names)
    const variable =
      position > 0 &&
      contains(VARIABLES, text[position - 1]) &&
      isClearBefore(text, position - 1, ".-'") &&
      isClearAfter(text, digitsEnd(text, position + 1), "-");
    // 1.5e-3: the exponent of a number in scientific notation (not a range of ordinals: 10e-11e)
    let mantissa = position > 1 ? digitsStart(text, position - 1) : position;
    if (mantissa > 1 && contains(".,", text[mantissa - 1]) && isDigit(text[mantissa - 2])) {
      mantissa = digitsStart(text, mantissa - 1);
    }
    const exponent =
      position > 1 &&
      mantissa < position - 1 &&
      contains("eE", text[position - 1]) &&
      isClearBefore(text, mantissa, NUMBER_BOUNDARIES) &&
      isClearAfter(text, digitsEnd(text, position + 1));
    // -€5, -$ 50: before an amount
    let number = position + 1;
    const prefixes = keysAt(text, number, this.#prefixes);
    if (number < text.length && contains(CURRENCY_SIGNS, text[number])) {
      number = skipSpace(text, number + 1);
    } else if (prefixes.length > 0) {
      number = skipSpace(text, number + size(prefixes[0]));
    }
    if (
      !(variable || exponent || isClearBefore(text, position, NUMBER_BOUNDARIES)) ||
      !isDigitAfter(text, number) ||
      SignPattern.#joins(text, position)
    ) {
      return undefined;
    }
    return match({ kind: Kind.SIGN, span: { begin: position, end: position + 1 } });
  }

  /**
   * Whether a hyphen after a word and a space joins the number to the word rather than signs it: after an acronym
   * (COVID -19, but GMT -4), before a year (Enhogar -2016), or opening a dash pair (por décimo -1.000 euros la serie-).
   */
  static #joins(text: Text, position: number): boolean {
    const end = position - 1;
    if (position < 2 || text[end] !== " " || !isAlpha(text[end - 1])) {
      return false;
    }
    let start = end;
    while (start > 0 && isAlpha(text[start - 1])) {
      start--;
    }
    const word = str(text, start, end);
    const acronym = end - start >= 2 && text.slice(start, end).every((c) => isUpper(c)) && !TIME_ZONES.has(word);

    const digits = digitsEnd(text, position + 1);
    const n = parseValue(str(text, position + 1, digits)) ?? 0n;
    const year = digits === position + 5 && isYearValue(n, 1900n, 2099n) && !isDigitAfter(text, digits, ".,");

    // A closing hyphen ends a word, after a space, before the sentence ends: -2015 a 2017-
    let pair = false;
    let spaced = false;
    for (let i = digits; i < text.length && !pair; ++i) {
      if ((text[i] === "." || text[i] === "!" || text[i] === "?") && !isDigitAfter(text, i + 1)) {
        break;
      }
      spaced = spaced || text[i] === " ";
      pair = spaced && text[i] === "-" && isWord(text[i - 1]) && isClearAfter(text, i + 1);
    }
    return acronym || year || pair;
  }
}

// 18:30, 10.30 pm, 21h30: hours and minutes, with an optional suffix.
export class TimePattern extends Pattern {
  readonly #separators: string;
  readonly #suffixes: Keys;
  readonly #measures: Keys;

  constructor(notation: Notation) {
    super(Kind.TIME);
    this.#separators = notation.timeSeparators;
    this.#suffixes = notation.timeSuffixes;
    this.#measures = [...singleLetters(notation.units, false), "min"];
  }

  match(text: Text, position: number): Match | undefined {
    const hoursEnd = digitsEnd(text, position);
    if (
      !(isClearBefore(text, position, NUMBER_BOUNDARIES) || this.#afterSuffix(text, position)) ||
      hoursEnd === position ||
      hoursEnd > position + 2 ||
      hoursEnd >= text.length
    ) {
      return undefined;
    }

    // A separator (18:30, 18.30), or an "h" with optional spaces around it (18h30, 18 h 30); a glued one in every
    // language (12h30)
    let separator = "";
    let minutes = hoursEnd + 1;
    const spaced = contains(this.#separators, "h");
    const h = skipSpace(text, hoursEnd);
    if (text[hoursEnd] !== "h" && contains(this.#separators, text[hoursEnd])) {
      separator = text[hoursEnd];
    } else if (h < text.length && text[h] === "h" && (spaced || (h === hoursEnd && isDigitAfter(text, h + 1)))) {
      separator = "h";
      minutes = spaced ? skipSpace(text, h + 1) : h + 1;
    }
    // 2h11'13": hours and minutes of a duration, which PrimePattern reads
    if (
      separator === "" ||
      digitsEnd(text, minutes) < minutes + 2 ||
      (separator === "h" && !spaced && minutes + 2 < text.length && contains(PRIMES, text[minutes + 2]))
    ) {
      return undefined;
    }

    const time = match({
      kind: Kind.TIME,
      numbers: [
        digitsAt(text, position),
        numeral({ span: { begin: minutes, end: minutes + 2 }, integer: str(text, minutes, minutes + 2) }),
      ],
      separator,
    });

    // With a suffix first (10:30 pm), then without it. An h glued to the minutes makes a dotted time a clock time, as
    // 10h00 (10.00h).
    const suffix = skipSpace(text, minutes + 2);
    const gluedH = suffix === minutes + 2 && suffix < text.length && text[suffix] === "h" && separator !== ":";
    for (const key of keysAt(text, suffix, this.#suffixes)) {
      if (this.#endsAt(text, suffix + size(key), true)) {
        time.span = { begin: position, end: suffix + size(key) };
        time.suffix = key;
        time.separator = gluedH && key === "h" ? "h" : separator;
        return time;
      }
    }
    if (this.#endsAt(text, minutes + 2)) {
      time.span = { begin: position, end: minutes + 2 };
      return time;
    }
    // 10:00h, 10.00h: an h glued to the minutes closes the time
    if (
      separator !== "h" &&
      suffix === minutes + 2 &&
      suffix < text.length &&
      text[suffix] === "h" &&
      isClearAfter(text, suffix + 1) &&
      !isDigitAfter(text, suffix + 1, ".,:")
    ) {
      time.span = { begin: position, end: suffix + 1 };
      time.separator = gluedH ? "h" : separator;
      return time;
    }
    return undefined;
  }

  // Whether a comma before a position follows a suffix: 11:20AM,2:40PM
  #afterSuffix(text: Text, position: number): boolean {
    if (position === 0 || text[position - 1] !== ",") {
      return false;
    }
    return this.#suffixes.some(
      (key) => size(key) < position && str(text, position - 1 - size(key), position - 1) === key,
    );
  }

  // Whether a time may end at a position: not a longer number, nor a measure (1.30 min), unless a suffix closes it
  #endsAt(text: Text, position: number, suffixed = false): boolean {
    // à 10:32Ce qui: a capital right after the minutes starts the next sentence, glued on as scraped text has it (a
    // lowercase letter is a unit: 10:32h)
    const glued = !suffixed && position < text.length && isUpper(text[position]);
    if (!(isClearAfter(text, position) || glued) || (!suffixed && isDigitAfter(text, position, ".,:"))) {
      return false;
    }
    for (const start of [position, skipSpace(text, position)]) {
      for (const key of keysAt(text, start, this.#measures)) {
        if (isClearAfter(text, start + size(key))) {
          return false;
        }
      }
    }
    return true;
  }
}

// 7pm, 18 Uhr, 21h: an hour marked by its suffix.
class HourPattern extends Pattern {
  readonly #suffixes: Keys;

  constructor(notation: Notation) {
    super(Kind.TIME);
    this.#suffixes = notation.timeSuffixes;
  }

  match(text: Text, position: number): Match | undefined {
    const hoursEnd = digitsEnd(text, position);
    if (!isClearBefore(text, position, NUMBER_BOUNDARIES) || hoursEnd === position || hoursEnd > position + 2) {
      return undefined;
    }

    // 4F-8H-2Q: no hour in a code, whose group beside it across a hyphen is no hour (but 9h-17h and 9-17h are hours)
    const hourAt = (start: number) => {
      const digits = digitsEnd(text, start);
      const keys = keysAt(text, digits, this.#suffixes);
      const end = digits + (keys.length === 0 ? 0 : size(keys[0]!));
      return digits > start && (end >= text.length || !isAlnum(text[end]!));
    };
    let group = position > 0 ? position - 1 : 0;
    while (group > 0 && !isSpace(text[group - 1]!) && text[group - 1] !== "-") {
      group--;
    }
    if (position >= 2 && text[position - 1] === "-" && isDigit(text[group]!) && !hourAt(group)) {
      return undefined;
    }
    const suffix = skipSpace(text, hoursEnd);
    for (const key of keysAt(text, suffix, this.#suffixes)) {
      const end = suffix + size(key);
      if (end + 1 < text.length && text[end] === "-" && isDigit(text[end + 1]!) && !hourAt(end + 1)) {
        continue;
      }
      if (isClearAfter(text, suffix + size(key))) {
        return match({
          kind: Kind.TIME,
          span: { begin: position, end: suffix + size(key) },
          numbers: [digitsAt(text, position)],
          suffix: key,
        });
      }
    }
    return undefined;
  }
}

// The ":" of 2:1.
class ScorePattern extends Pattern {
  constructor() {
    super(Kind.SCORE);
  }

  match(text: Text, position: number): Match | undefined {
    if (position === 0 || text[position] !== ":" || !isDigit(text[position - 1]) || !isDigitAfter(text, position + 1)) {
      return undefined;
    }
    return match({ kind: Kind.SCORE, span: { begin: position, end: position + 1 }, separator: ":" });
  }
}

// $5, EUR 560, € 1,5 million: a currency symbol or code before an amount.
export class PrefixedMoneyPattern extends Pattern {
  readonly #notation: Notation;
  readonly #currencies: Keys; // Symbols and codes, not words
  readonly #per: Keys;

  // words: currencies written as words which also precede an amount: USD 5
  constructor(notation: Notation, words: Keys = []) {
    super(Kind.MONEY);
    this.#notation = notation;
    this.#currencies = [...words, ...prefixCurrencies(notation)];
    this.#per = keysOf(notation.per);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position)) {
      return undefined;
    }

    for (const currency of keysAt(text, position, this.#currencies)) {
      // EUR/USD 1,08 is a currency pair
      const start = skipSpace(text, position + size(currency));
      const numbers = numbersAt(text, start, this.#notation.groupSeparators, this.#notation.decimalSeparators);
      if (
        numbers.length === 0 ||
        (position > 0 && text[position - 1] === "/" && [...currency].every((c) => isAlpha(c)))
      ) {
        continue;
      }

      // An optional range (USD 600-700) and scale after the amount: $1.5 million
      const money = match({
        kind: Kind.MONEY,
        span: { begin: position, end: numbers[0].span.end },
        numbers: [numbers[0]],
        unit: currency,
      });
      const hyphen = numbers[0].span.end;
      const spaced = str(text, hyphen, hyphen + 3) === " - ";
      if ((spaced || (hyphen < text.length && text[hyphen] === "-")) && isDigitAfter(text, hyphen + (spaced ? 3 : 1))) {
        const last = numbersAt(
          text,
          hyphen + (spaced ? 3 : 1),
          this.#notation.groupSeparators,
          this.#notation.decimalSeparators,
        );
        if (last.length > 0) {
          money.numbers.push(last[0]);
          money.span.end = last[0].span.end;
        }
      }
      const scale = skipSpace(text, money.span.end);
      for (const key of keysAt(text, scale, this.#notation.scales)) {
        if (isClearAfter(text, scale + size(key))) {
          money.scale = key;
          money.span.end = scale + size(key);
          break;
        }
      }
      return withPer(text, money, this.#per);
    }
    return undefined;
  }
}

// 50$, 12,99 zł, 10-15 €, 3 mln zł: an amount, possibly a range, followed by its currency.
export class MoneyPattern extends Pattern {
  readonly #notation: Notation;
  readonly #per: Keys;

  constructor(notation: Notation) {
    super(Kind.MONEY);
    this.#notation = notation;
    this.#per = keysOf(notation.per);
  }

  match(text: Text, position: number): Match | undefined {
    for (const numbers of amountsAt(text, position, this.#notation)) {
      const end = numbers[numbers.length - 1].span.end;

      // The currency, after an optional scale: 3 mln zł, 50$
      const currencyAt = (start: number, scale: string): Match | undefined => {
        for (const currency of keysAt(text, start, this.#notation.currencies)) {
          if (isClearAfter(text, start + size(currency))) {
            return withPer(
              text,
              match({
                kind: Kind.MONEY,
                span: { begin: position, end: start + size(currency) },
                numbers,
                unit: currency,
                scale,
              }),
              this.#per,
            );
          }
        }
        return undefined;
      };

      const scale = skipSpace(text, end);
      for (const key of keysAt(text, scale, this.#notation.scales)) {
        const money = currencyAt(skipSpace(text, scale + size(key)), key);
        if (money) {
          return money;
        }
      }
      const money = currencyAt(skipSpace(text, end), "");
      if (money) {
        return money;
      }
    }
    return undefined;
  }
}

// 3 mln, 500k, 1.5 million
export class ScalePattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.SCALE);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    for (const numbers of amountsAt(text, position, this.#notation)) {
      const scale = skipSpace(text, numbers[numbers.length - 1].span.end);
      for (const key of keysAt(text, scale, this.#notation.scales)) {
        if (isClearAfter(text, scale + size(key))) {
          return match({ kind: Kind.SCALE, span: { begin: position, end: scale + size(key) }, numbers, scale: key });
        }
      }
    }
    return undefined;
  }
}

// 20%, 10-15 %, 8%ige
export class PercentPattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.PERCENT);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    for (const numbers of amountsAt(text, position, this.#notation)) {
      const percent = skipSpace(text, numbers[numbers.length - 1].span.end);
      if (percent >= text.length || text[percent] !== "%") {
        continue;
      }

      // Letters right after it belong to it: 8%ige
      let end = percent + 1;
      while (end < text.length && isWord(text[end])) {
        end++;
      }
      return match({
        kind: Kind.PERCENT,
        span: { begin: position, end },
        numbers,
        suffix: str(text, percent + 1, end),
      });
    }
    return undefined;
  }
}

// Whether a number from `position` and the ″ right after it are inches, as PrimePattern reads a lone 18″: not the
// seconds of coordinates (43°39′38″), nor a number of four digits (Sport 2024″), nor a decimal with a trailing zero or
// more than two places (20.00″), nor a number whose mark closes a quotation (“Halo Wars 2″)
function isInches(text: Text, position: number, number: Numeral): boolean {
  const previous = position > 0 && isSpace(text[position - 1]) ? position - 1 : position;
  const coordinate =
    previous > 0 && (isDigit(text[previous - 1]) || text[previous - 1] === "°" || contains(PRIMES, text[previous - 1]));
  return (
    !coordinate &&
    number.integer.length <= 3 &&
    number.fraction.length <= 2 &&
    !number.fraction.endsWith("0") &&
    isInchMark(text, number.span.end)
  );
}

// 5 kg, 10-15 km, 230 V; a unit of a single capital letter only after a space.
export class UnitPattern extends Pattern {
  readonly #notation: Notation;
  readonly #letters: Keys; // Units of a single capital letter (W, V)
  readonly #per: Keys;

  constructor(notation: Notation) {
    super(Kind.UNIT);
    this.#notation = { ...notation, units: singleLetters(notation.units, false) };
    this.#letters = singleLetters(notation.units, true);
    this.#per = keysOf(notation.per);
  }

  match(text: Text, position: number): Match | undefined {
    for (const numbers of amountsAt(text, position, this.#notation)) {
      const end = numbers[numbers.length - 1].span.end;

      const unitAt = (start: number, units: Keys): Match | undefined => {
        for (const unit of keysAt(text, start, units)) {
          let unitEnd = start + size(unit);
          if (
            !isClearAfter(text, unitEnd, "'") ||
            (unit === "″" && !isInches(text, position, numbers[numbers.length - 1]))
          ) {
            continue;
          }
          // 1980s, '80s: a decade, not seconds (nor pages, Icelandic s.)
          const n = numbers[numbers.length - 1];
          const apostrophe = position > 0 && contains(PRIMES, text[position - 1]);
          if (
            (unit === "s" || unit === "s.") &&
            start === end &&
            numbers.length === 1 &&
            n.fraction === "" &&
            n.integer.endsWith("0") &&
            (n.integer.length === 4 || (n.integer.length === 2 && apostrophe))
          ) {
            continue;
          }
          if (
            unit === "s" &&
            !this.#notation.wholeSeconds &&
            n.fraction === "" &&
            !followsUnits(text, position, "mh")
          ) {
            continue;
          }
          // b: 35 h: 44: a letter before a colon and a number is a label; Lexus UX 250h: a letter glued to the number
          // of a model, after its capitals
          if (size(unit) === 1 && isLower(unit)) {
            const label =
              unitEnd < text.length && text[unitEnd] === ":" && isDigitAfter(text, skipSpace(text, unitEnd + 1));
            const wordEnd = position > 0 && text[position - 1] === " " ? position - 1 : 0;
            let word = wordEnd;
            while (word > 0 && isUpper(text[word - 1])) {
              word--;
            }
            const model = start === end && wordEnd >= word + 2 && isClearBefore(text, word);
            if (label || model) {
              continue;
            }
          }
          // 1h 5m 10s: an m after hours is minutes, read as the language's min
          const minutes =
            unit === "m" &&
            this.#notation.units.includes("min") &&
            followsUnits(text, position, "h") &&
            (unitEnd === text.length || text[unitEnd] === " ");
          // A dot closing both the unit and the text stays with the text: 5 Min.
          if (unit.endsWith(".") && isSentenceEnd(text, unitEnd)) {
            unitEnd--;
          }
          return withPer(
            text,
            match({ kind: Kind.UNIT, span: { begin: position, end: unitEnd }, numbers, unit: minutes ? "min" : unit }),
            this.#per,
          );
        }
        return undefined;
      };

      // A unit after an optional space (5 kg, 5kg), or a single letter after a space (230 V)
      for (const start of [skipSpace(text, end), end]) {
        const unit = unitAt(start, this.#notation.units);
        if (unit) {
          return unit;
        }
      }
      if (end < text.length && isSpace(text[end])) {
        const unit = unitAt(end + 1, this.#letters);
        if (unit) {
          return unit;
        }
      }
    }
    return undefined;
  }
}

// 21-year-old, 45-metrowe: a number joined to a word by a hyphen.
class CompoundPattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.COMPOUND);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, AMOUNT_BOUNDARIES)) {
      return undefined;
    }

    for (const number of numbersAt(text, position, this.#notation.groupSeparators, this.#notation.decimalSeparators)) {
      const hyphen = number.span.end;
      if (hyphen + 1 >= text.length || text[hyphen] !== "-" || !isLatin(text[hyphen + 1])) {
        continue;
      }
      let end = hyphen + 1;
      while (end < text.length && isLatin(text[end])) {
        end++;
      }
      return match({
        kind: Kind.COMPOUND,
        span: { begin: position, end },
        numbers: [number],
        suffix: str(text, hyphen + 1, end),
      });
    }
    return undefined;
  }
}

/**
 * 1Z 999 AA1 01 2345 6784, 20 4471 0092: a code of groups of digits and capitals between single spaces, read group by
 * group (a CODE match with the separator " "): four groups or more, with one that mixes letters and digits and one of
 * digits only, or three groups or more of digits, with one of three digits or more that has a leading zero, which
 * neither a number grouped by spaces (1 430 000) nor a phone number in pairs (44 97 03) is.
 */
export class SpacedCodePattern extends Pattern {
  constructor() {
    super(Kind.CODE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position)) {
      return undefined;
    }
    const codeChar = (c: string | undefined) => isDigit(c) || (c !== undefined && c >= "A" && c <= "Z");
    const groups: string[] = [];
    let end = position;
    while (end < text.length && codeChar(text[end])) {
      const start = end;
      while (end < text.length && codeChar(text[end])) {
        end++;
      }
      groups.push(str(text, start, end));
      if (end + 1 >= text.length || text[end] !== " " || !codeChar(text[end + 1])) {
        break;
      }
      end++;
    }
    if (groups.length < 3) {
      return undefined;
    }
    const digits = (group: string) => [...group].every(isDigit);
    const mixed = (group: string) => !digits(group) && [...group].some(isDigit);
    const grouped = groups[0]!.length <= 3 && groups.slice(1).every((group) => group.length === 3);
    const lettered = groups.length >= 4 && groups.some(mixed) && groups.some(digits);
    const numeric =
      groups.every(digits) && !grouped && groups.some((group) => group.length >= 3 && group.startsWith("0"));
    if (!isClearAfter(text, end) || groups.some((group) => group.length > 6) || !(lettered || numeric)) {
      return undefined;
    }
    return match({ kind: Kind.CODE, span: { begin: position, end }, separator: " " });
  }
}

// MP3, A380, COVID-19, H.264: a token mixing letters and digits. A number starting it keeps its decimal comma, where
// the notation has one: 6,3procent.
export class CodePattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.CODE);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, "'.-")) {
      return undefined;
    }

    // A token of word characters, apostrophes, dots and hyphens, with both a digit and a Latin letter
    const start = text[position] === "." ? position + 1 : position;
    // A decimal comma after the number starting it, so the code takes the whole decimal: 6,3procent; only letters
    // follow its decimals, to the end of the code and of a list (not 18,33b-37, 610,640C,620NCP)
    const decimalComma = (i: number): boolean => {
      if (
        text[i] !== "," ||
        !contains(this.#notation.decimalSeparators, ",") ||
        i <= start ||
        digitsEnd(text, start) !== i ||
        !isDigitAfter(text, i + 1)
      ) {
        return false;
      }
      const letters = digitsEnd(text, i + 1);
      let end = letters;
      while (end < text.length && isAlpha(text[end])) {
        end++;
      }
      return (
        end > letters &&
        (end === text.length ||
          !(
            isWord(text[end]) ||
            text[end] === "'" ||
            text[end] === "-" ||
            ((text[end] === "." || text[end] === ",") && isDigitAfter(text, end + 1))
          ))
      );
    };
    let digit = false;
    let letter = false;
    for (
      let i = start;
      i < text.length && (isWord(text[i]) || text[i] === "'" || text[i] === "." || text[i] === "-" || decimalComma(i));
      ++i
    ) {
      digit ||= isDigit(text[i]);
      letter ||= isLatin(text[i]);
    }
    if (!digit || !letter || start >= text.length || !isWord(text[start])) {
      return undefined;
    }

    // A dot only continues it before a digit: H.264
    let end = start + 1;
    while (
      end < text.length &&
      (isWord(text[end]) ||
        text[end] === "'" ||
        text[end] === "-" ||
        (text[end] === "." && isDigitAfter(text, end + 1)) ||
        decimalComma(end))
    ) {
      end++;
    }
    return match({ kind: Kind.CODE, span: { begin: position, end } });
  }
}

// 42, 1 000,5, .5: any other number.
export class NumberPattern extends Pattern {
  readonly #notation: Notation;

  constructor(notation: Notation) {
    super(Kind.NUMBER);
    this.#notation = notation;
  }

  match(text: Text, position: number): Match | undefined {
    // 1,5, $1,5 where a comma is no decimal mark: the 5 is a number of its own
    const listed = position >= 1 && text[position - 1] === "," && !contains(this.#notation.decimalSeparators, ",");
    if (!isClearBefore(text, position, NUMBER_BOUNDARIES) && !listed) {
      return undefined;
    }

    for (const number of numbersAt(text, position, this.#notation.groupSeparators, this.#notation.decimalSeparators)) {
      if (isClearAfter(text, number.span.end)) {
        return match({ kind: Kind.NUMBER, span: number.span, numbers: [number] });
      }
    }

    // .5: a fraction without its integer part
    if (text[position] === "." && contains(this.#notation.decimalSeparators, ".") && isDigitAfter(text, position + 1)) {
      const end = digitsEnd(text, position + 1);
      if (isClearAfter(text, end)) {
        const number = numeral({
          span: { begin: position, end },
          fraction: str(text, position + 1, end),
          decimalMark: ".",
        });
        return match({ kind: Kind.NUMBER, span: number.span, numbers: [number] });
      }
    }
    return undefined;
  }
}

// ---------------------------------
// ----- Configurable patterns -----
// ---------------------------------

// A numeric date. Its numbers are ordered as day, month and year (if written).
export class DatePattern extends Pattern {
  readonly #format: DateFormat;

  constructor(format: DateFormat) {
    super(Kind.DATE);
    this.#format = format;
  }

  match(text: Text, position: number): Match | undefined {
    const format = this.#format;
    // A letter may touch the date (#complete checks its year)
    const glued = position > 0 && isAlpha(text[position - 1]);
    const dayEnd = digitsEnd(text, position);
    if (
      (!glued && !isClearBefore(text, position, format.boundaries)) ||
      dayEnd === position ||
      dayEnd > position + 2 ||
      dayEnd >= text.length ||
      !contains(format.separators, text[dayEnd])
    ) {
      return undefined;
    }

    const separator = text[dayEnd];
    const month = format.spaced ? skipSpace(text, dayEnd + 1) : dayEnd + 1;
    let monthEnd = digitsEnd(text, month);
    let monthNumber = digitsAt(text, month);
    if (monthEnd === month && format.months.length > 0) {
      // 23/Ago/2013: the name of the month, or its first three letters or more
      while (monthEnd < text.length && isAlpha(text[monthEnd])) {
        monthEnd++;
      }
      const name = toLower(str(text, month, monthEnd));
      const index = format.months.findIndex((m) => m.startsWith(name));
      if (size(name) < 3 || index < 0) {
        return undefined;
      }
      monthNumber = numeral({ span: { begin: month, end: monthEnd }, integer: toDigits(BigInt(index + 1)) });
    } else if (monthEnd === month || monthEnd > month + 2) {
      return undefined;
    }

    const date = match({ kind: Kind.DATE, numbers: [digitsAt(text, position), monthNumber], separator });
    const d = smallValue(date.numbers[0].integer);
    const m = smallValue(date.numbers[1].integer);
    if (d < 1 || d > 31 || m < 1 || m > 12) {
      return undefined;
    }
    date.span.begin = position;

    // A closing separator always follows the month (1.5.), otherwise only before a year (12/05/2024)
    const closed = monthEnd < text.length && text[monthEnd] === separator;
    if (format.closingSeparator && !closed) {
      return undefined;
    }

    // With a year first, then (if allowed) without it
    if (closed) {
      // 7. 6. 2019: a spaced date may also have a space before a four-digit year
      let year = monthEnd + 1;
      if (format.spaced && digitsEnd(text, skipSpace(text, year)) === skipSpace(text, year) + 4) {
        year = skipSpace(text, year);
      }
      const length = digitsEnd(text, year) - year;
      if (length === 4 || (length === 2 && format.shortYear)) {
        const written = digitsAt(text, year);
        const y = smallValue(written.integer);
        if (length === 2 && (y < format.yearPivot || format.fullYears)) {
          written.integer = (y < format.yearPivot ? "20" : "19") + written.integer;
        }
        const dated = { ...date, span: { ...date.span }, numbers: [...date.numbers, written] };
        const result = this.#complete(text, dated, year + length);
        if (result) {
          return result;
        }
      }
    }
    // A named month needs no year: (19.ago)
    const named = !isDigit(text[month]);
    if (format.yearRequired && !named) {
      const dash = skipSpace(text, monthEnd);
      // 23/09, and 01/07 before a word and 30/09 (01/07 to 30/09): a day above 12 tells a date apart from a fraction;
      // but not after an acronym, which names a model (DLAK 23/12)
      const acronymEnd = position > 0 && text[position - 1] === " " ? position - 1 : position;
      let acronym = acronymEnd;
      while (acronym > 0 && isUpper(text[acronym - 1])) {
        acronym--;
      }
      const coded = acronymEnd - acronym >= 2 && (acronym === 0 || !isAlpha(text[acronym - 1]));
      if (format.dayFirst && separator === "/" && (dash === text.length || text[dash] !== "-") && !coded) {
        let word = dash;
        while (word < text.length && isAlpha(text[word])) {
          word++;
        }
        const padded = dayEnd === position + 2 && monthEnd === month + 2 && dash > monthEnd && word > dash;
        const to = padded ? this.match(text, skipSpace(text, word)) : undefined;
        return isDayMonth(date) || (to && isDayMonth(to)) ? this.#complete(text, date, monthEnd) : undefined;
      }
      // 21/11-18/12: a range of days of months needs no year. Its numbers are both days and months. Only with
      // slashes (3.5-5.6 is decimals), in order, and with a day above its month (1/6-1/3 is fractions).
      if (separator !== "/" || dash === text.length || text[dash] !== "-") {
        return undefined;
      }
      const day = skipSpace(text, dash + 1);
      const toDayEnd = digitsEnd(text, day);
      if (toDayEnd === day || toDayEnd > day + 2 || toDayEnd >= text.length || text[toDayEnd] !== separator) {
        return undefined;
      }
      const toMonthEnd = digitsEnd(text, toDayEnd + 1);
      const toD = smallValue(str(text, day, toDayEnd));
      const toM = smallValue(str(text, toDayEnd + 1, toMonthEnd));
      if (
        toMonthEnd === toDayEnd + 1 ||
        toMonthEnd > toDayEnd + 3 ||
        toD < 1 ||
        toD > 31 ||
        toM < 1 ||
        toM > 12 ||
        toM * 100 + toD <= m * 100 + d ||
        (d <= m && toD <= toM)
      ) {
        return undefined;
      }
      date.numbers.push(digitsAt(text, day), digitsAt(text, toDayEnd + 1));
      return this.#complete(text, date, toMonthEnd);
    }
    return this.#complete(text, date, format.closingSeparator ? monthEnd + 1 : monthEnd);
  }

  // The date without (zero) or with its year, if it starts and ends at a valid position
  #complete(text: Text, date: Match, position: number): Match | undefined {
    const format = this.#format;

    // Letters may touch a date with a four-digit year (as written), on either side: Amora01/09/2015, 04/08/2006L'UE
    const fullYear = date.numbers.length === 3 && date.numbers[2].span.end - date.numbers[2].span.begin === 4;
    if (!fullYear && date.span.begin > 0 && isAlpha(text[date.span.begin - 1])) {
      return undefined;
    }

    // An abbreviation after the year: 2024 r.
    if (date.numbers.length === 3) {
      const suffix = skipSpace(text, position);
      for (const key of keysAt(text, suffix, format.suffixes)) {
        const end = suffix + size(key);
        if (isClearAfter(text, end) && !isDigitAfter(text, end, format.boundaries)) {
          // A dot closing both the abbreviation and the sentence stays with the sentence
          date.suffix = key;
          date.span.end = key.endsWith(".") && isSentenceEnd(text, end, true) ? end - 1 : end;
          return date;
        }
      }
    }

    const letter = fullYear && position < text.length && isAlpha(text[position]);
    if ((!isClearAfter(text, position) && !letter) || isDigitAfter(text, position, format.boundaries)) {
      return undefined;
    }
    date.span.end = position;
    return date;
  }
}

// +48 600 123 456, +1 (555) 123-4567: a phone number with a country code. Its numbers are the code, then the groups.
class InternationalPhonePattern extends Pattern {
  constructor() {
    super(Kind.INTERNATIONAL_PHONE);
  }

  match(text: Text, position: number): Match | undefined {
    if (text[position] !== "+" || !isClearBefore(text, position)) {
      return undefined;
    }

    // 1. The country code: one to three digits
    const country = digitsAt(text, position + 1);
    if (country.integer === "" || country.integer.length > 3) {
      return undefined;
    }
    const phone = match({ kind: Kind.INTERNATIONAL_PHONE, numbers: [country] });
    let end = country.span.end;
    let length = country.integer.length;

    // 2. Groups of digits, each after a space, a hyphen or a dot, or in parentheses: +44 (0)20 7946-0958
    for (let closed = false; end < text.length;) {
      const next = contains(" -.", text[end]) ? end + 1 : end;
      const parenthesized = next < text.length && text[next] === "(";
      const group = digitsAt(text, next + (parenthesized ? 1 : 0));
      const groupEnd = group.span.end;
      if (
        group.integer === "" ||
        (next === end && !parenthesized && !closed) ||
        (parenthesized && (groupEnd >= text.length || text[groupEnd] !== ")"))
      ) {
        break;
      }
      phone.numbers.push(group);
      end = groupEnd + (parenthesized ? 1 : 0);
      length += group.integer.length;
      closed = parenthesized; // (0)20: a group may follow a closing parenthesis directly
    }

    // 3. A whole number: 8 to 15 digits, as numbering plans allow
    if (
      phone.numbers.length < 2 ||
      length < 8 ||
      length > 15 ||
      !isClearAfter(text, end) ||
      isDigitAfter(text, end, ".,")
    ) {
      return undefined;
    }
    phone.span = { begin: position, end };
    return phone;
  }
}

// A phone number. Its numbers are its groups of digits.
export class PhonePattern extends Pattern {
  readonly #format: PhoneFormat;

  constructor(format: PhoneFormat) {
    super(Kind.PHONE);
    this.#format = format;
  }

  match(text: Text, position: number): Match | undefined {
    // Nor the rest of a number: the 000 000 of 1 000 000, the 000 428 of 0,000 428
    const rest = position >= 2 && isDigit(text[position - 2]) && contains(" .,", text[position - 1]);
    if (!isClearBefore(text, position, this.#format.boundaries) || rest) {
      return undefined;
    }

    // With its optional prefix first (1-555-...), then without it
    if (this.#format.prefix !== "" && startsWith(text, position, this.#format.prefix)) {
      const phone = this.#groupsAt(text, position, position + size(this.#format.prefix));
      if (phone) {
        return phone;
      }
    }
    return this.#groupsAt(text, position, position);
  }

  // The phone number starting with its first group at a position
  #groupsAt(text: Text, start: number, position: number): Match | undefined {
    const format = this.#format;
    const phone = match({ kind: Kind.PHONE });

    // (555) 123-4567: the parenthesis opens the first group
    const parenthesized = format.parenthesized;
    if (parenthesized) {
      if (position >= text.length || text[position] !== "(") {
        return undefined;
      }
      position++;
    }

    for (let i = 0; i < format.groups.length; ++i) {
      // The separator before a group, which a closing parenthesis replaces
      const afterParenthesis = i === 1 && parenthesized;
      if (i > 0 && !afterParenthesis && position < text.length && contains(format.separators, text[position])) {
        phone.separator = phone.separator || text[position];
        position++;
      } else if (i > 0 && !afterParenthesis && !format.optionalSeparators) {
        return undefined;
      }
      if (i === 0 && format.leadingZero && (position >= text.length || text[position] !== "0")) {
        return undefined;
      }

      // Without separators, a run of digits splits into groups of their longest length
      const [shortest, longest] = format.groups[i];
      let length = digitsEnd(text, position) - position;
      length = format.optionalSeparators ? Math.min(length, longest) : length;
      if (length < shortest || length > longest) {
        return undefined;
      }
      phone.numbers.push(
        numeral({ span: { begin: position, end: position + length }, integer: str(text, position, position + length) }),
      );
      position += length;

      if (i === 0 && parenthesized) {
        if (position >= text.length || text[position] !== ")") {
          return undefined;
        }
        position = skipSpace(text, position + 1);
        if (position < text.length && text[position] === "-") {
          position++; // (123)-123-5678
        }
      }
    }

    if (!isClearAfter(text, position, format.closing) || isDigitAfter(text, position, ".,")) {
      return undefined;
    }
    phone.span = { begin: start, end: position };
    return phone;
  }
}

// Digits followed by a suffix from a table.
export class SuffixPattern extends Pattern {
  readonly #suffixes: Keys;
  readonly #format: SuffixFormat;

  constructor(kind: Kind, suffixes: Keys, format: SuffixFormat = suffixFormat()) {
    super(kind);
    this.#suffixes = suffixes;
    this.#format = format;
  }

  match(text: Text, position: number): Match | undefined {
    const format = this.#format;
    if (!isClearBefore(text, position, format.boundaries)) {
      return undefined;
    }

    // '90s: an apostrophe before the digits
    const digits = format.apostrophes && text[position] === "'" ? position + 1 : position;
    const end = digitsEnd(text, digits);
    if (end === digits) {
      return undefined;
    }

    // 90's, 1 º: an apostrophe or a space before the suffix
    let suffix = end;
    if (format.apostrophes && suffix < text.length && text[suffix] === "'") {
      suffix++;
    }
    if (format.space) {
      suffix = skipSpace(text, suffix);
    }

    for (const key of keysAt(text, suffix, this.#suffixes)) {
      let suffixEnd = suffix + size(key);
      if (format.wordEnd && !isClearAfter(text, suffixEnd)) {
        continue;
      }
      // A dot closing both the suffix and the sentence stays with the sentence: 2020 r.
      if (format.sentenceDot && key.endsWith(".") && isSentenceEnd(text, suffixEnd, true)) {
        suffixEnd--;
      }
      return match({
        kind: this.kind,
        span: { begin: position, end: suffixEnd },
        numbers: [digitsAt(text, digits)],
        suffix: key,
      });
    }
    return undefined;
  }
}

// A Roman numeral as a word of its own: VIII, XXI, IV.; one letter only if it is I, V or X. Its number holds its value.
// Whether it is a number, and how it reads, is left to the reading (see romanRole): CD and MX are mostly not.
export class RomanPattern extends Pattern {
  readonly #dot: boolean;
  readonly #suffixes: Keys;

  /**
   * @param dot also takes a dot closing it, as German ordinals do (Ludwig XIV. regierte), unless the text ends there.
   * @param suffixes words which may follow it, after an optional space, as part of it: XIX w.
   */
  constructor(dot = false, suffixes: Keys = []) {
    super(Kind.ROMAN);
    this.#dot = dot;
    this.#suffixes = suffixes;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, "'.-/")) {
      return undefined;
    }
    let end = position;
    while (end < text.length && contains("IVXLCDM", text[end])) {
      end++;
    }
    // Not a part of a longer word or code (XX-lecie, CD-ROM, MXene), unless a suffix follows: Iº is a letter
    const marked = keysAt(text, end, this.#suffixes).length > 0;
    if (end === position || (!isClearAfter(text, end, "'-/") && !marked)) {
      return undefined;
    }
    const written = str(text, position, end);
    const value = romanValue(written);
    if (value === undefined || (written.length === 1 && written !== "I" && written !== "V" && written !== "X")) {
      return undefined;
    }

    const roman = match({
      kind: Kind.ROMAN,
      span: { begin: position, end },
      numbers: [numeral({ span: { begin: position, end }, integer: toDigits(value) })],
    });
    if (this.#dot && end < text.length && text[end] === "." && !isSentenceEnd(text, end + 1)) {
      roman.span.end = end + 1;
      roman.suffix = ".";
      return roman;
    }

    // XIX w.: a dot closing both the suffix and the sentence stays with the sentence
    const suffix = skipSpace(text, end);
    for (const key of keysAt(text, suffix, this.#suffixes)) {
      const suffixEnd = suffix + size(key);
      if (isClearAfter(text, suffixEnd)) {
        roman.span.end = key.endsWith(".") && isSentenceEnd(text, suffixEnd, true) ? suffixEnd - 1 : suffixEnd;
        roman.suffix = key;
        return roman;
      }
    }
    return roman;
  }
}

// 3.-4., 17. - 18.: a range of two ordinals of one or two digits. Its separator is '-'.
export class OrdinalRangePattern extends Pattern {
  readonly #marks: Keys;

  // @param marks what follows each number, its suffix: the dot, or 1.º-3.º
  constructor(marks: Keys = ["."]) {
    super(Kind.ORDINAL);
    this.#marks = marks;
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    const marks = keysAt(text, dot, this.#marks);
    if (!isClearBefore(text, position) || dot === position || dot - position > 2 || marks.length === 0) {
      return undefined;
    }
    // Normalize leaves a dash after a dot spaced: 17.–18. is 17. - 18. here
    let second = dot + size(marks[0]!);
    for (const part of [" ", "-", " "]) {
      if (startsWith(text, second, part)) {
        second += part.length;
      } else if (part === "-") {
        return undefined;
      }
    }
    const end = digitsEnd(text, second);
    const last = keysAt(text, end, this.#marks);
    if (end === second || end - second > 2 || last.length === 0) {
      return undefined;
    }
    return match({
      kind: Kind.ORDINAL,
      span: { begin: position, end: end + size(last[0]!) },
      numbers: [digitsAt(text, position), digitsAt(text, second)],
      suffix: marks[0]!,
      separator: "-",
    });
  }
}

// 3. Platz, 55. sesję: an ordinal written as digits with a dot, followed by a word.
export class DotOrdinalPattern extends Pattern {
  readonly #beforePunctuation: boolean;
  readonly #sentenceDot: boolean;

  /**
   * @param beforePunctuation also before a comma or at the end of the text: lat 70., Punkt 3.
   * @param sentenceDot leaves the dot to a sentence it also closes.
   */
  constructor(beforePunctuation = false, sentenceDot = false) {
    super(Kind.ORDINAL);
    this.#beforePunctuation = beforePunctuation;
    this.#sentenceDot = sentenceDot;
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, NUMBER_BOUNDARIES) ||
      dot === position ||
      dot >= text.length ||
      text[dot] !== "."
    ) {
      return undefined;
    }

    // Followed by a word, or (optionally) by a comma or the end of the text
    let next = dot + 1;
    while (next < text.length && isSpace(text[next])) {
      next++;
    }
    const word = next > dot + 1 && next < text.length;
    const punctuation = this.#beforePunctuation && (dot + 1 === text.length || text[dot + 1] === ",");
    if (!word && !punctuation) {
      return undefined;
    }
    const end = this.#sentenceDot && isSentenceEnd(text, dot + 1, true) ? dot : dot + 1;
    return match({
      kind: Kind.ORDINAL,
      span: { begin: position, end },
      numbers: [digitsAt(text, position)],
      suffix: ".",
    });
  }
}
