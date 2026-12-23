import {
  CodePattern,
  CoordinatePattern,
  DatePattern,
  DotOrdinalPattern,
  MoneyPattern,
  NumberPattern,
  Pattern,
  PercentPattern,
  PhonePattern,
  PrimePattern,
  RangePattern,
  RomanPattern,
  ScalePattern,
  SuffixPattern,
  TimePattern,
  UnitPattern,
} from "../../numbers/patterns.ts";
import { keysOf, primeFormat, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import { Kind, match as makeMatch, numeral, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeValue,
  digitsAt,
  fitsClock,
  fractionOf,
  isOne,
  isSpokenDigits,
  isYearValue,
  mentions,
  namedFraction,
  numbersAt,
  parseValue,
  romanRole,
  RomanRole,
  value,
  isModelCode,
  followsStem,
} from "../../numbers/scanning.ts";
import { Context, firstWords, lastWords } from "../../text/context.ts";
import { digitsEnd, isClearAfter, isClearBefore, isDigitAfter, join } from "../../text/scan.ts";
import { contains, startsWith, str, toLower, type Text } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isSpace, isUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  CELSIUS,
  CENT,
  CURRENCIES,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  ENGLISH_DECADES,
  FRACTIONS,
  HUNDRED,
  HUNDREDTH,
  JOINERS,
  LABELS,
  LARGE_SCALES,
  MILLIONTH,
  MONTHS,
  NOT_COUNTED,
  NOTATION,
  NOUNS,
  ONE,
  ONES,
  ONETH,
  ORDINAL_ONES,
  PART,
  PERCENT,
  PHONE_FORMATS,
  ROMAN_CUES,
  TIERS,
  SCALES,
  SPORT_WORDS,
  TROOPS,
  SYMBOLS,
  TERMS,
  THOUSAND,
  THOUSANDTH,
  TWOTH,
  UNITS,
  COMPASS,
  YEAR_CUES,
  type Word,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// The cases a number is said in; a number agrees with the noun it counts: kolmessa talossa, viidellä prosentilla
const Case = {
  NOMINATIVE: 0,
  GENITIVE: 1,
  PARTITIVE: 2,
  INESSIVE: 3,
  ELATIVE: 4,
  ILLATIVE: 5,
  ADESSIVE: 6,
  ABLATIVE: 7,
  ALLATIVE: 8,
  ESSIVE: 9,
  TRANSLATIVE: 10,
} as const;
type Case = (typeof Case)[keyof typeof Case];

function isVowel(c: string | undefined): boolean {
  return contains("aeiouyäö", c);
}

// A word in a case: kahdessa, kahteen, asteeseen
function form(word: Word, c: Case): string {
  const a = word.partitive.endsWith("a") ? "a" : "ä";
  switch (c) {
    case Case.NOMINATIVE:
      return word.nominative;
    case Case.GENITIVE:
      return `${word.weak}n`;
    case Case.PARTITIVE:
      return word.partitive;
    case Case.INESSIVE:
      return `${word.weak}ss${a}`;
    case Case.ELATIVE:
      return `${word.weak}st${a}`;
    case Case.ILLATIVE: {
      // A stem ending in a long vowel takes -seen: asteeseen
      const strong = [...word.strong];
      const n = strong.length;
      const tense = n >= 2 && strong[n - 1] === strong[n - 2] && isVowel(strong[n - 1]);
      return word.strong + (tense ? "seen" : `${strong[n - 1]}n`);
    }
    case Case.ADESSIVE:
      return `${word.weak}ll${a}`;
    case Case.ABLATIVE:
      return `${word.weak}lt${a}`;
    case Case.ALLATIVE:
      return `${word.weak}lle`;
    case Case.ESSIVE:
      return `${word.strong}n${a}`;
    case Case.TRANSLATIVE:
      return `${word.weak}ksi`;
  }
  return "";
}

// What a multiplier counts: the partitive after one above 1 in the nominative (kaksikymmentä), else its own case
function counted(word: Word, multiplier: bigint, c: Case): string {
  return form(word, c === Case.NOMINATIVE && multiplier > 1n ? Case.PARTITIVE : c);
}

// The Kielitoimisto spelling: one word up to a million (tuhatyhdeksänsataaseitsemäntoista), every part in the case
// (kahdessakymmenessäviidessä)
function cardinal(n: bigint, c: Case): string {
  if (n <= 10n) {
    return form(ONES[Number(n)], c);
  }
  if (n < 20n) {
    return `${form(ONES[Number(n - 10n)], c)}toista`;
  }
  if (n < 100n) {
    return cardinal(n / 10n, c) + counted(ONES[10], n / 10n, c) + (n % 10n ? cardinal(n % 10n, c) : "");
  }
  if (n < 1000n) {
    return (
      (n < 200n ? "" : cardinal(n / 100n, c)) + counted(HUNDRED, n / 100n, c) + (n % 100n ? cardinal(n % 100n, c) : "")
    );
  }
  if (n < 1000000n) {
    return (
      (n < 2000n ? "" : cardinal(n / 1000n, c)) +
      counted(THOUSAND, n / 1000n, c) +
      (n % 1000n ? cardinal(n % 1000n, c) : "")
    );
  }
  for (const [scale, word] of LARGE_SCALES) {
    if (n >= scale) {
      const q = n / scale,
        r = n % scale;
      return (q === 1n ? "" : `${cardinal(q, c)} `) + counted(word, q, c) + (r ? ` ${cardinal(r, c)}` : "");
    }
  }
  return "";
}

// kolmas, kahdeskymmenesensimmäinen, sadas; `last` if it ends the number, where 1 and 2 are ensimmäinen and toinen
function ordinal(n: bigint, c: Case, last = true): string {
  if (n <= 10n) {
    return form(n === 1n && !last ? ONETH : n === 2n && !last ? TWOTH : ORDINAL_ONES[Number(n)], c);
  }
  if (n < 20n) {
    return `${ordinal(n - 10n, c, false)}toista`;
  }
  if (n < 100n) {
    return ordinal(n / 10n, c, false) + form(ORDINAL_ONES[10], c) + (n % 10n ? ordinal(n % 10n, c) : "");
  }
  if (n < 1000n) {
    return (n < 200n ? "" : ordinal(n / 100n, c, false)) + form(HUNDREDTH, c) + (n % 100n ? ordinal(n % 100n, c) : "");
  }
  if (n < 1000000n) {
    return (
      (n < 2000n ? "" : ordinal(n / 1000n, c, false)) + form(THOUSANDTH, c) + (n % 1000n ? ordinal(n % 1000n, c) : "")
    );
  }
  if (n < 1000000000n) {
    const q = n / 1000000n,
      r = n % 1000000n;
    return (q === 1n ? "" : `${ordinal(q, c, false)} `) + form(MILLIONTH, c) + (r ? ` ${ordinal(r, c)}` : "");
  }
  return cardinal(n, c);
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48].nominative));
}

// ----------------
// ----- Case -----
// ----------------

// The case ending written after a colon: the ssa of 3:ssa, the n of 5 km:n; empty if none
function colonSuffix(match: Match): string {
  const colon = match.text.lastIndexOf(":");
  const rest = match.text.slice(colon + 1);
  if (colon === -1 || rest === "" || ![...rest].every((c) => isAlpha(c))) {
    return "";
  }
  return toLower(rest);
}

// Whether a written ending marks an ordinal: 24:s, 50:nneksi, 3:nteen, 1:nen, 1:sen
function isOrdinalSuffix(suffix: string): boolean {
  return (
    suffix === "s" ||
    suffix.startsWith("nne") ||
    suffix.startsWith("nte") ||
    suffix === "nen" ||
    suffix.startsWith("se")
  );
}

/**
 * The case of an ending: the ssa of kolmessa or of 3:ssa. Endings of more than one case are left to the nominative
 * (the -sta of the elative is also the partitive of ihmistä), but for the ones written after a colon, which only mark
 * a case.
 * @param written an ending written after a colon, or a whole word.
 */
function endingCase(word: string, written: boolean): Case {
  const ends = (back: string, front: string): boolean => word.endsWith(back) || word.endsWith(front);
  const letters = [...word];
  const n = letters.length;
  // A case with a possessive ending: oppilaalleen, syöttöpisteellään, kodissaan; not an illative
  if (!written && word.endsWith("lleen")) {
    return Case.ALLATIVE;
  }
  if (!written && ends("llaan", "llään")) {
    return Case.ADESSIVE;
  }
  if (!written && ends("ssaan", "ssään")) {
    return Case.INESSIVE;
  }
  // The genitive of a word in -e: joukkueen, alueen; its illative is alueeseen
  if (!written && ends("ueen", "yeen")) {
    return Case.GENITIVE;
  }
  if (ends("ssa", "ssä")) {
    return Case.INESSIVE;
  }
  if (ends("lla", "llä")) {
    return Case.ADESSIVE;
  }
  if (word.endsWith("lle")) {
    return Case.ALLATIVE;
  }
  if (word.endsWith("ksi")) {
    return Case.TRANSLATIVE;
  }
  if (written && ends("sta", "stä")) {
    return Case.ELATIVE;
  }
  if (written && ends("lta", "ltä")) {
    return Case.ABLATIVE;
  }
  if (written && ends("na", "nä") && !ends("nna", "nnä")) {
    return Case.ESSIVE;
  }
  if (written && ends("a", "ä")) {
    return Case.PARTITIVE; // 40:ää, 3:tta
  }
  if (word.endsWith("n") && (n === 1 || isVowel(letters[n - 2]))) {
    // kertaan, asteeseen: a long vowel before the n; kerran, euron: a short one; not a passive verb (kerrotaan,
    // otettiin, nähtiin, julkaistiin)
    const passive =
      !written && (ends("taan", "tään") || ends("daan", "dään") || ends("ttiin", "htiin") || word.endsWith("stiin"));
    const illative = ((n >= 3 && letters[n - 2] === letters[n - 3]) || word.endsWith("seen")) && !passive;
    if (illative && (written || n >= 6)) {
      return Case.ILLATIVE;
    }
    if (!illative && !passive && (written || n >= 5)) {
      return Case.GENITIVE;
    }
  }
  return Case.NOMINATIVE;
}

// The forms of the counted nouns (NOUNS), each with its case
let nounForms: ReadonlyMap<string, Case> | undefined;

function forms(): ReadonlyMap<string, Case> {
  if (nounForms === undefined) {
    const result = new Map<string, Case>();
    for (const noun of NOUNS) {
      for (let c = Case.NOMINATIVE as number; c <= Case.TRANSLATIVE; ++c) {
        const words = form(noun, c as Case);
        if (!result.has(words)) {
          result.set(words, c as Case);
        }
      }
    }
    nounForms = result;
  }
  return nounForms;
}

// The case of a counted noun or a compound of one: prosentista, neliömetrillä; undefined for another word
function nounCase(word: string): Case | undefined {
  const letters = [...word];
  // The longest form the word ends in, of at least four letters unless it is the whole word
  for (let start = 0; start < letters.length; ++start) {
    const found = forms().get(letters.slice(start).join(""));
    if (found !== undefined && (start === 0 || letters.length - start >= 4)) {
      return found;
    }
  }
  return undefined;
}

/**
 * The case of the word after a number, which it agrees with: kolmessa talossa, viidellä prosentilla. A word with a
 * capital, or one which is not counted (klo 12 mennessä), leaves the number in the nominative, as does one in the
 * partitive (viisi prosenttia).
 */
function wordCase(word: string): Case {
  const letters = [...word];
  if (letters.length === 0 || !letters.every((c) => isAlpha(c)) || !isLower(letters[0]) || NOT_COUNTED.has(word)) {
    return Case.NOMINATIVE;
  }
  const c = nounCase(word);
  if (c !== undefined) {
    return c === Case.PARTITIVE ? Case.NOMINATIVE : c; // viisi prosenttia
  }
  return endingCase(word, false);
}

// Whether a match is a year said as a name, in the nominative: vuonna 2022, kesällä 2021
function isYear(match: Match): boolean {
  const number = match.numbers[0];
  const previous = match.context.before();
  return (
    number.integer.length === 4 &&
    number.fraction === "" &&
    !number.grouped &&
    isYearValue(value(number)) &&
    YEAR_CUES.some((cue) => previous.startsWith(cue))
  );
}

// A year without a cue, also said in the nominative: 1961 juosten, 1790 kirjasen; but not a count: 1500 euron
function isBareYear(match: Match): boolean {
  const number = match.numbers[0];
  return (
    number.integer.length === 4 &&
    number.fraction === "" &&
    !number.grouped &&
    isYearValue(value(number)) &&
    nounCase(toLower(match.context.after())) === undefined
  );
}

// Whether the k-th word after a date says it is a start, from which the day is said: 16.3. alkaen, kuudennestatoista
function startsFrom(match: Match, k: number): boolean {
  const word = match.context.after(k);
  return word === "alkaen" || word === "lähtien";
}

// Whether a match is an amount written with a symbol or an abbreviation: 5 km, 10 %, 3 €
function isSymbolic(match: Match): boolean {
  return match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT;
}

// A measure before the noun it describes, in the genitive: 38 € lahjakortin, 600 °C lämpötilassa, 120° koloihin
function isAttribute(match: Match): boolean {
  const next = match.context.after();
  const letters = [...next];
  // 5 % vähennys, 80 € talletus: a noun in the nominative right after it, which the measure describes; not 84 cm
  // (korkeus)
  const tail = match.context.tail();
  if (
    letters.length >= 5 &&
    letters.every((c) => isAlpha(c)) &&
    tail[0] === " " &&
    str(tail.slice(1, letters.length + 1)) === next &&
    (next.endsWith("us") || next.endsWith("ys") || next.endsWith("ös"))
  ) {
    return true;
  }
  if (
    // A count of things (2 kpl, 191 as.) is not a measure
    match.kind === Kind.PERCENT ||
    match.unit === "kpl" ||
    match.unit === "as." ||
    letters.length < 5 ||
    !letters.every((c) => isAlpha(c)) ||
    !isLower(letters[0]) ||
    NOT_COUNTED.has(next) ||
    nounCase(next) !== undefined
  ) {
    return false;
  }
  const c = endingCase(next, false);
  return c === Case.GENITIVE || c === Case.INESSIVE || c === Case.ILLATIVE || c === Case.ADESSIVE;
}

/**
 * The case a match is said in: the ending written after a colon (3:ssa, 5 km:n), else, but for an amount written with
 * a symbol, the case of the word after it (kolmessa talossa); nominative after a label (kello 12) and for a year.
 */
function caseOf(match: Match): Case {
  const suffix = colonSuffix(match);
  if (suffix !== "") {
    return suffix === "nen" ? Case.NOMINATIVE : endingCase(suffix, true);
  }
  // 155,24 eurosta: a sum written with the word euro is in the case of the word
  if (match.kind === Kind.MONEY && !(match.unit in CURRENCIES)) {
    return wordCase(match.unit);
  }
  if (isSymbolic(match) && isAttribute(match)) {
    return Case.GENITIVE;
  }
  // A club's year is part of its name: Pallo -65 ry:n, kuusikymmentäviisi rekisteröidyn yhdistyksen
  if (
    isSymbolic(match) ||
    LABELS.has(match.context.before()) ||
    (match.kind === Kind.NUMBER && (isYear(match) || isBareYear(match))) ||
    match.context.after().startsWith("rekisteröi")
  ) {
    return Case.NOMINATIVE;
  }
  // 54 eri maassa: eri does not inflect
  const next = match.context.after();
  const c = wordCase(next === "eri" ? match.context.after(2) : next);
  // 887 reservin upseeria: a genitive which is not counted describes the counted word after it, in the partitive
  const counted = match.context.after(2);
  if (
    match.kind === Kind.NUMBER &&
    c === Case.GENITIVE &&
    nounCase(next) === undefined &&
    [...counted].length >= 4 &&
    isLower(counted[0]) &&
    endingCase(counted, true) === Case.PARTITIVE &&
    !NOT_COUNTED.has(counted)
  ) {
    return Case.NOMINATIVE;
  }
  return c;
}

/**
 * The 80s, Rollin 40s, MNet 20's: a decade written in English, said in English after "the" or a name; joka 30s and
 * 40 s are seconds.
 */
function englishDecade(match: Match): string | undefined {
  const number = match.numbers[0];
  const n = Number(value(number));
  const words = lastWords(match.context.head(), 2);
  // A name, not the first word of a sentence: Juoksi 40s.
  const k = words.length;
  const name = k >= 2 && isUpper(words[k - 1][0]) && !contains(".!?:", words[k - 2].at(-1)!);
  const english = name || (k >= 1 && str(words[k - 1]) === "the");
  if (
    !english ||
    match.numbers.length !== 1 ||
    number.integer.length !== 2 ||
    number.fraction !== "" ||
    n < 20 ||
    n % 10 !== 0 ||
    match.text.includes(" ")
  ) {
    return undefined;
  }
  return ENGLISH_DECADES[n / 10 - 2];
}

// --------------------
// ----- Patterns -----
// --------------------

/**
 * A match of a base pattern with a case ending written after it with a colon: 3:ssa, 21,4 %:n, III:n; and a percent
 * sign joined to a noun by a hyphen: 5 %-yksikköä. The base sees the text up to the colon, and its match must end
 * there; the reading says the case (see caseOf).
 */
class SuffixedPattern extends Pattern {
  readonly #base: Pattern;

  constructor(base: Pattern) {
    super(base.kind);
    this.#base = base;
  }

  override match(text: Text, position: number): Match | undefined {
    // ponytail: looks 40 characters ahead for the colon; a longer amount (rare) goes without its ending
    const limit = Math.min(text.length, position + 40);
    const marked = (i: number): boolean =>
      i + 1 < text.length && isLower(text[i + 1]) && (text[i] === ":" || (text[i] === "-" && text[i - 1] === "%"));
    let colon = position + 1;
    while (colon < limit && !marked(colon)) {
      colon++;
    }
    if (colon >= limit) {
      return undefined;
    }
    const found = this.#base.match(text.slice(0, colon), position);
    if (found === undefined || found.span.end !== colon) {
      return undefined;
    }
    let end = colon + 1;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    found.span = { begin: found.span.begin, end };
    return found;
  }
}

// Whether a word is the capitalized name of a military unit: Jääkärirykmentistä, Hävittäjälaivueeseen
function isTroop(word: string): boolean {
  const lower = toLower(word);
  return word !== "" && isUpper(word[0]) && TROOPS.some((stem) => lower.includes(stem));
}

// 6. Jääkärirykmentistä: an ordinal before the name of a unit, whose capital doesn't start a sentence
class TroopOrdinalPattern extends Pattern {
  readonly #base = new DotOrdinalPattern();

  constructor() {
    super(Kind.ORDINAL);
  }

  override match(text: Text, position: number): Match | undefined {
    const found = this.#base.match(text, position);
    if (found === undefined || found.numbers[0].integer.length > 3) {
      return undefined;
    }
    let start = found.span.end;
    while (start < text.length && isSpace(text[start])) {
      start++;
    }
    let end = start;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    return isTroop(str(text, start, end)) ? found : undefined;
  }
}

// A range of amounts, taken before the generic range pattern takes its hyphen: 5–10 km, 10-15 %
class AmountRangePattern extends Pattern {
  readonly #base: Pattern;

  constructor(base: Pattern) {
    super(Kind.RANGE);
    this.#base = base;
  }

  override match(text: Text, position: number): Match | undefined {
    const found = this.#base.match(text, position);
    return found !== undefined && found.numbers.length === 2 ? found : undefined;
  }
}

// The units of a duration: 1.14.21, yksi tunti neljätoista minuuttia kaksikymmentäyksi sekuntia
const DURATION_UNITS = ["h", "min", "s"];

// The separators of groups in a range: 30 000–50 000
const SPACES = " \u00a0\u202f";

// A whole range of numbers, both said in their cases (viidestä kymmeneen); maybe with an ending: 1–1:een
class WholeRangePattern extends Pattern {
  constructor() {
    super(Kind.RANGE);
  }

  override match(text: Text, position: number): Match | undefined {
    if (!isDigit(text[position]) || !isClearBefore(text, position, ".,")) {
      return undefined;
    }
    // 30 000–50 000: numbers in groups, of which RangePattern takes only the digits next to the hyphen
    const from = numbersAt(text, position, SPACES, "")[0];
    const dash = from.span.end;
    let range: Match | undefined;
    if (from.grouped && dash + 1 < text.length && text[dash] === "-" && isDigit(text[dash + 1])) {
      range = makeMatch({
        kind: Kind.RANGE,
        numbers: [from, numbersAt(text, dash + 1, SPACES, "")[0]],
        separator: "-",
      });
    } else {
      range = new RangePattern().match(text, digitsEnd(text, position));
      if (range === undefined || range.numbers[0].span.begin !== position) {
        return undefined;
      }
    }
    let end = range.numbers[1].span.end;
    // 1,5-2,5: a decimal is left to the generic range
    if (end < text.length && (text[end] === "," || text[end] === ".") && isDigitAfter(text, end + 1)) {
      return undefined;
    }
    // 13–19-vuotiaat, 1970–90-luvuilla: the first number and the hyphen, the second left to the compound
    if (end < text.length && text[end] === "-") {
      range.span = { begin: position, end: range.numbers[1].span.begin };
      return range;
    }
    if (end + 1 < text.length && text[end] === ":" && isLower(text[end + 1])) {
      end++;
      while (end < text.length && isAlpha(text[end])) {
        end++;
      }
    }
    // 13. heinäkuuta 1935 – 2. toukokuuta 2009: the dot of the day, which its ordinal says, goes with it
    if (end + 1 < text.length && text[end] === "." && text[end + 1] === " ") {
      const after = firstWords(text.slice(end + 1), 1);
      if (after.length > 0 && str(after[0]).endsWith("kuuta")) {
        end++;
      }
    }
    if (!isClearAfter(text, end)) {
      return undefined;
    }
    range.span = { begin: position, end };
    return range;
  }
}

// A clock time in a case: kahdeksan kolmekymmentä, kahdeksan nolla viisi, viisitoista
function clock(numbers: readonly Numeral[], c: Case): string {
  const words = [cardinal(value(numbers[0]), c)];
  for (let i = 1; i < numbers.length; ++i) {
    const n = value(numbers[i]);
    if (n > 0n || i === 2) {
      words.push((n < 10n ? `${form(ONES[0], c)} ` : "") + cardinal(n, c));
    }
  }
  return join(words);
}

/**
 * 8:00–16:30, kello 8.30–13: a range of clock times, both said in their cases (kahdeksasta kuuteentoista
 * kolmeenkymmeneen). A RANGE match with the separator of its times; its numbers are the hours and minutes of the
 * first, then those of the second. A dotted time is a time only after kello, as in readTime.
 */
class TimeRangePattern extends Pattern {
  readonly #time = new TimePattern(NOTATION);

  constructor() {
    super(Kind.RANGE);
  }

  override match(text: Text, position: number): Match | undefined {
    const from = this.#time.match(text, position);
    if (
      from === undefined ||
      from.suffix !== "" ||
      !fitsClock(from) ||
      from.span.end + 1 >= text.length ||
      text[from.span.end] !== "-"
    ) {
      return undefined;
    }
    const before = new Context(text, from.span).before();
    if (from.separator === "." && before !== "kello" && before !== "klo") {
      return undefined;
    }
    const start = from.span.end + 1;
    let to = this.#time.match(text, start);
    if (to === undefined || to.separator !== from.separator || to.suffix !== "") {
      // kello 8.30–13: a whole hour
      const end = digitsEnd(text, start);
      if (end === start || end > start + 2) {
        return undefined;
      }
      to = makeMatch({ kind: Kind.TIME, span: { begin: start, end }, numbers: [digitsAt(text, start)] });
    }
    const end = to.span.end;
    if (
      !fitsClock(to) ||
      value(to.numbers[0]) > 24n ||
      !isClearAfter(text, end) ||
      isDigitAfter(text, end, ".,:") ||
      (end < text.length && text[end] === ":")
    ) {
      return undefined;
    }
    return makeMatch({
      kind: Kind.RANGE,
      span: { begin: position, end },
      numbers: [...from.numbers, ...to.numbers],
      separator: from.separator,
    });
  }
}

/**
 * A sum written with the word euro and its cents, said as euros and cents in the case of the word: 155,24 eurosta,
 * sadastaviidestäkymmenestäviidestä eurosta kahdestakymmenestäneljästä sentistä. A MONEY match whose unit is the word.
 */
class EuroWordPattern extends Pattern {
  readonly #number = new NumberPattern(NOTATION);

  constructor() {
    super(Kind.MONEY);
  }

  override match(text: Text, position: number): Match | undefined {
    const found = this.#number.match(text, position);
    if (
      found === undefined ||
      found.numbers.length !== 1 ||
      found.numbers[0].fraction.length !== 2 ||
      found.span.end + 1 >= text.length ||
      text[found.span.end] !== " "
    ) {
      return undefined;
    }
    const start = found.span.end + 1;
    let end = start;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    const word = str(text, start, end);
    if (!word.startsWith("euro") || nounCase(word) === undefined) {
      return undefined;
    }
    found.kind = Kind.MONEY;
    found.span = { begin: found.span.begin, end };
    found.unit = word;
    return found;
  }
}

// 1.51,76: a race time, minutes and seconds with their hundredths. A TIME match with the separator ','.
class RaceTimePattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  override match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,") ||
      dot === position ||
      dot > position + 2 ||
      dot >= text.length ||
      text[dot] !== "." ||
      digitsEnd(text, dot + 1) !== dot + 3 ||
      dot + 3 >= text.length ||
      text[dot + 3] !== ","
    ) {
      return undefined;
    }
    const end = digitsEnd(text, dot + 4);
    if (end < dot + 5 || end > dot + 6 || !isClearAfter(text, end) || isDigitAfter(text, end, ".,")) {
      return undefined;
    }
    const seconds = numeral({
      span: { begin: dot + 1, end },
      integer: str(text, dot + 1, dot + 3),
      fraction: str(text, dot + 4, end),
      decimalMark: ",",
    });
    return makeMatch({
      kind: Kind.TIME,
      span: { begin: position, end },
      numbers: [digitsAt(text, position), seconds],
      separator: ",",
    });
  }
}

// 6,7/10: a decimal score out of 5, 10, 20, or 100, kuusi pilkku seitsemän kymmenestä. A FRACTION match.
class DecimalScorePattern extends Pattern {
  constructor() {
    super(Kind.FRACTION);
  }

  override match(text: Text, position: number): Match | undefined {
    const mark = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,/") ||
      mark === position ||
      mark >= text.length ||
      (text[mark] !== "," && text[mark] !== ".")
    ) {
      return undefined;
    }
    const slash = digitsEnd(text, mark + 1);
    if (slash === mark + 1 || slash >= text.length || text[slash] !== "/") {
      return undefined;
    }
    const end = digitsEnd(text, slash + 1);
    const total = str(text, slash + 1, end);
    if (
      (total !== "5" && total !== "10" && total !== "20" && total !== "100") ||
      !isClearAfter(text, end, "/") ||
      isDigitAfter(text, end, ".,")
    ) {
      return undefined;
    }
    const score = numeral({
      span: { begin: position, end: slash },
      integer: str(text, position, mark),
      fraction: str(text, mark + 1, slash),
      decimalMark: ",",
    });
    return makeMatch({
      kind: Kind.FRACTION,
      span: { begin: position, end },
      numbers: [score, digitsAt(text, slash + 1)],
    });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Finnish extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new CoordinatePattern(keysOf(COMPASS)));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    // Ranges of amounts, with or without an ending, then of numbers
    const amounts = (): Pattern[] => [
      new MoneyPattern(NOTATION),
      new ScalePattern(NOTATION),
      new PercentPattern(NOTATION),
      new UnitPattern(NOTATION),
    ];
    for (const pattern of amounts()) {
      this.addPattern(new AmountRangePattern(new SuffixedPattern(pattern)));
    }
    for (const pattern of amounts()) {
      this.addPattern(new AmountRangePattern(pattern));
    }
    this.addPattern(new TimeRangePattern());
    this.addPattern(new WholeRangePattern());
    this.addPattern(new RaceTimePattern());
    this.addPattern(new DecimalScorePattern());
    this.addPattern(new SuffixedPattern(new TimePattern(NOTATION)));
    for (const pattern of amounts()) {
      this.addPattern(new SuffixedPattern(pattern));
    }
    this.addPattern(new TroopOrdinalPattern());
    this.addPattern(new DotOrdinalPattern(false, true));
    this.addPattern(new SuffixedPattern(new RomanPattern()));
    this.addPattern(new RomanPattern(false, TIERS));
    this.addPattern(new SuffixedPattern(new CodePattern(NOTATION)));
    this.addPattern(new EuroWordPattern());
    this.addPattern(new SuffixedPattern(new NumberPattern(NOTATION)));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // The first number of a range of amounts is said from: viidestä kymmeneen kilometriä
    const c = caseOf(match);
    const start =
      match.numbers.length === 2 &&
      match.kind !== Kind.VERSION &&
      number.span.begin === match.numbers[0].span.begin &&
      number.span.end === match.numbers[0].span.end;
    return spoken(number, start && c === Case.NOMINATIVE ? Case.ELATIVE : c, match);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n, Case.NOMINATIVE) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    if (match.numbers.length === 4) {
      return this.readDateRange(match); // 21/11-18/12
    }
    // 6.12.1917: kuudes joulukuuta tuhatyhdeksänsataaseitsemäntoista; but kello 9.10.
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (
      numbers.length > 3 ||
      day < 1n ||
      day > 31n ||
      month < 1n ||
      month > 12n ||
      LABELS.has(match.context.before())
    ) {
      return undefined;
    }
    const words = `${ordinal(day, startsFrom(match, 1) ? Case.ELATIVE : Case.NOMINATIVE)} ${MONTHS[Number(month) - 1]}ta`;
    return numbers.length === 3 ? `${words} ${cardinal(value(numbers[2]), Case.NOMINATIVE)}` : words;
  }

  protected override readDecade(match: Match): string | undefined {
    return englishDecade(match);
  }

  protected override readPhone(match: Match): string | undefined {
    // Not the groups after a number's first: the 000–400 000 of 300 000–400 000 €
    const head = match.context.head();
    if (head.length >= 2 && head[head.length - 1] === " " && isDigit(head[head.length - 2])) {
      return undefined;
    }
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  // +358: plus kolme viisi kahdeksan, digit by digit as the number after it
  protected override readCountryCode(text: string): string {
    return digits(text);
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers[0].fraction !== "") {
      return `${spoken(match.numbers[0], Case.NOMINATIVE, match)} ${cardinal(b, Case.ELATIVE)}`; // 6,7/10
    }
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return named;
    }
    // Seasons: 2022/23, 2022/2023
    const first = match.numbers[match.numbers.length - 2].integer;
    const second = match.numbers[match.numbers.length - 1].integer;
    if (
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n))
    ) {
      return `${cardinal(a, Case.NOMINATIVE)} ${cardinal(b, Case.NOMINATIVE)}`;
    }
    // A score out of a total: 6/10, kuusi kymmenestä; (9/16), yhdeksän kuudestatoista; 5/5 and (2/4), a small total
    // which is no fraction; 0/1, nolla yhdestä; not a model: 4/12 PS
    const next = match.context.after();
    const head = match.context.head();
    const enclosed = head[head.length - 1] === "(" && match.context.tail()[0] === ")";
    if (
      match.numbers.length === 2 &&
      a <= b &&
      (a === 0n || (a > 1n && (b >= 8n || a === b || enclosed))) &&
      b < 1000n &&
      (next === "" || !isUpper(next[0]))
    ) {
      return `${cardinal(a, Case.NOMINATIVE)} ${cardinal(b, Case.ELATIVE)}`;
    }
    // 2/3: kaksi kolmasosaa, 1/5: viidesosa; before a noun in a case but the genitive (which belongs to the noun after
    // it: 2/3 saaren väestöstä), in the genitive: 2/3 enemmistöllä, kahden kolmasosan enemmistöllä
    if (a < b && (b <= 10n || b === 100n || b === 1000n)) {
      const said = caseOf(match);
      const c = said === Case.NOMINATIVE || said === Case.GENITIVE ? Case.NOMINATIVE : Case.GENITIVE;
      const part = ordinal(b, Case.NOMINATIVE, false);
      return a === 1n
        ? part + form(PART, c)
        : `${cardinal(a, c)} ${part}${form(PART, c === Case.NOMINATIVE ? Case.PARTITIVE : c)}`;
    }
    return `${cardinal(a, Case.NOMINATIVE)} kautta ${cardinal(b, Case.NOMINATIVE)}`;
  }

  protected override readTime(match: Match): string | undefined {
    // A race time, or a time after ajassa or ajalla, is a duration: 13.16,4, kolmetoista minuuttia kuusitoista pilkku
    // neljä sekuntia; ajassa 9.55
    const before = match.context.before();
    if (match.separator === "," || before === "ajassa" || before === "ajalla") {
      // but Bussi ajaa 14:30
      const words: string[] = [];
      const first = 3 - match.numbers.length;
      match.numbers.forEach((n, i) => {
        const one = isOne(n) && n.fraction === "";
        const said = n.fraction === "" ? cardinal(value(n), Case.NOMINATIVE) : spoken(n, Case.NOMINATIVE, match);
        words.push(`${said} ${form(UNITS[DURATION_UNITS[first + i]], one ? Case.NOMINATIVE : Case.PARTITIVE)}`);
      });
      return join(words);
    }
    // 8.30 only after kello: otherwise a number
    const dot = match.separator === ".";
    if (
      match.numbers.length === 2 &&
      (!fitsClock(match) || (dot && match.context.before() !== "kello" && match.context.before() !== "klo"))
    ) {
      return undefined;
    }
    // kello 23.00:een, kahteenkymmeneenkolmeen
    return clock(match.numbers, colonSuffix(match) === "" ? Case.NOMINATIVE : caseOf(match));
  }

  protected override readCode(match: Match): string {
    // F1:n, BA.2:een: the code, its last number in the case (F yhden, BA kahteen); MLB:hen as written
    const suffix = colonSuffix(match);
    if (suffix === "") {
      return super.readCode(match);
    }
    const text = match.text.slice(0, match.text.lastIndexOf(":"));
    let start = text.length;
    while (start > 0 && isDigit(text[start - 1])) {
      start--;
    }
    const n = start < text.length ? codeValue(text.slice(start), 4) : undefined;
    if (n === undefined || start === 0 || isOrdinalSuffix(suffix)) {
      return `${super.readCode({ ...match, text })}:${suffix}`;
    }
    return `${super.readCode({ ...match, text: text.slice(0, start) })} ${n === 1n ? form(ONE, caseOf(match)) : cardinal(n, caseOf(match))}`;
  }

  protected override readOrdinal(match: Match): string | undefined {
    // 3. sijalla: kolmannella sijalla; a sentence's dot (vuonna 2022. Seuraava) is left to the number
    const number = match.numbers[0];
    if (number.integer.length > 3) {
      return undefined;
    }
    // A place is an ordinal in the case of sija, also ending a sentence: sijalle 25. Seppälä, sijalla 16.
    const previous = match.context.before();
    if (previous.startsWith("sija") && LABELS.has(previous)) {
      return ordinal(value(number), previous === "sija" ? Case.NOMINATIVE : endingCase(previous, true));
    }
    // A page's dot ends its reference, and a web address starts a new sentence: s. 294. ja, voitti 206. http://
    if (!match.text.endsWith(".") || LABELS.has(previous) || match.context.after().startsWith("http")) {
      return undefined;
    }
    // 6. Jääkärirykmentistä: kuudennesta, in the case of the unit
    const next = match.context.after();
    if (isTroop(next)) {
      return ordinal(value(number), endingCase(toLower(next), true));
    }
    // 3. kesäkuuta alkaen, 1. tammikuuta 2006 lähtien: kolmannesta kesäkuuta
    const year = match.context.after(2);
    const dated =
      match.context.after().endsWith("kuuta") &&
      (startsFrom(match, 2) || (year.length === 4 && [...year].every((c) => isDigit(c)) && startsFrom(match, 3)));
    return ordinal(value(number), dated ? Case.ELATIVE : caseOf(match));
  }

  protected override readCompound(match: Match): string | undefined {
    // 1990-luvulla: tuhatyhdeksänsataayhdeksänkymmentäluvulla; 5-vuotias: viisivuotias; but 5G-verkko
    const number = match.numbers[0];
    let words =
      number.fraction === "" ? cardinal(value(number), Case.NOMINATIVE) : spoken(number, Case.NOMINATIVE, match);
    // A version is said with piste: 0.9-alkuiset, 2,1-versiossa, kaksi piste yksi -versiossa
    if (
      number.fraction !== "" &&
      isLower(match.suffix[0]) &&
      (number.decimalMark === "." || match.suffix.startsWith("versio"))
    ) {
      return `${words.replace(" pilkku ", " piste ")} -${match.suffix}`;
    }
    if (!isLower(match.suffix[0])) {
      return `${words}-${match.suffix}`;
    }
    // A compound ends in a stem: 1800-luvulla, tuhatkahdeksansataluvulla; 2000-luku, kaksituhatluku; 10-minuuttinen,
    // kymmenminuuttinen; 90-vuotispäivä, yhdeksänkymmenvuotispäivä
    if (words.endsWith("sataa")) {
      words = words.slice(0, -1);
    } else if (
      words.endsWith("tuhatta") ||
      words.endsWith("kymmenen") ||
      (words.endsWith("kymmentä") && match.suffix.startsWith("vuotis"))
    ) {
      words = words.slice(0, -2);
    }
    return words + match.suffix;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    if (match.suffix.startsWith("-")) {
      const tier = match.suffix.slice(1);
      return `${ordinal(n, wordCase(tier))} ${tier}`; // III-divisioonan: kolmannen divisioonan
    }
    const role = romanRole(match, ROMAN_CUES);
    const suffix = colonSuffix(match);
    if (role === undefined) {
      // A title's number after a name is a count: Guitar Hero II, Pentium III, kaksi, kolme; Meridian I:ssä, yhdessä;
      // not III-divisioona nor Norjassa XXXVI vuoristoarmeijakunnaksi
      const words = lastWords(match.context.head(), 1);
      const tail = match.context.tail();
      const colon = match.text.indexOf(":");
      const letters = colon < 0 ? match.text : match.text.slice(0, colon);
      // A valence in a chemical's name: rauta(III)oksidi, rauta(kolme)oksidi
      const head = match.context.head();
      if (head[head.length - 1] === "(" && tail[0] === ")") {
        return cardinal(n, Case.NOMINATIVE);
      }
      const title =
        n <= 20n &&
        words.length > 0 &&
        isUpper(words[words.length - 1][0]) &&
        words[words.length - 1].every((c) => isAlpha(c)) &&
        (letters.length >= 2 || suffix !== "" || str(words[words.length - 1]) === "Legio") &&
        [...letters].every((c) => contains("IVX", c)) &&
        (tail.length === 0 || tail[0] !== "-");
      return title ? cardinal(n, suffix === "" ? Case.NOMINATIVE : caseOf(match)) : undefined;
    }
    // Malcolm X is the activist's letter: the kings Malcolm go to IV
    if (role === RomanRole.NAME && match.context.before() === "malcolm" && n > 4n) {
      return undefined;
    }
    switch (role) {
      case RomanRole.NAME: // Kustaa III: Kustaa kolmas; Kustaa III:n: Kustaa kolmannen
        return ordinal(n, suffix === "" ? Case.NOMINATIVE : caseOf(match));
      case RomanRole.AFTER: // II maailmansodan: toisen maailmansodan
        return ordinal(n, caseOf(match));
      default:
        return cardinal(n, Case.NOMINATIVE); // osa kolme
    }
  }

  protected override readPlain(match: Match): string | undefined {
    // 24:s: kahdeskymmenesneljäs; 50:nneksi: viidenneksikymmenenneksi
    // A place: sijoittui takaa-ajossa 43:ksi, neljänneksikymmenenneksikolmanneksi
    const words = lastWords(match.context.head(), 3);
    const placed = words
      .slice(-3)
      .some((w) => ["sijoitt", "nous", "kiri", "putos", "pudo"].some((stem) => str(w).startsWith(stem)));
    const suffix = colonSuffix(match);
    if (isOrdinalSuffix(suffix) || (suffix === "ksi" && placed)) {
      return ordinal(value(match.numbers[0]), caseOf(match));
    }
    // TV 1:ssä: TV ykkösessä
    const last = words.at(-1) ?? "";
    if (value(match.numbers[0]) === 1n && colonSuffix(match) !== "" && last.length >= 2 && [...last].every(isUpper)) {
      return form(ONE, caseOf(match));
    }
    // A service number, a country code or a book's number is said digit by digit: hätänumeroon 112, suuntanumerosta
    // +212, ISBN 951-0-20163-4
    const number = match.numbers[0];
    const previous = match.context.before(match.context.before() === "+" ? 2 : 1);
    if (
      ((previous.includes("numero") && !previous.startsWith("numero")) || previous === "isbn") &&
      number.fraction === "" &&
      number.integer.length <= 4
    ) {
      return digits(number.integer);
    }
    return this.readNumber(number, match);
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    const currency = match.unit in CURRENCIES ? CURRENCIES[match.unit] : CURRENCIES["€"];
    const c = caseOf(match);
    if (match.scale !== "") {
      // 2,5 milj. €: kaksi pilkku viisi miljoonaa euroa
      return `${amount(number, match, SCALES[match.scale])} ${form(currency, c === Case.NOMINATIVE ? Case.PARTITIVE : c)}`;
    }
    // 5,50 €: viisi euroa viisikymmentä senttiä; 0,99 €: yhdeksänkymmentäyhdeksän senttiä
    const whole = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const cents = currency.nominative === "euro" || currency.nominative === "dollari";
    if (whole.fraction.length !== 2 || !cents || match.numbers.length === 2) {
      return amount(number, match, currency);
    }
    const units = { ...whole, fraction: "" };
    const hundredths = numeral({
      span: { begin: 0, end: 0 },
      integer: whole.fraction[0] === "0" ? whole.fraction.slice(1) : whole.fraction,
    });
    if (value(units) === 0n) {
      return amount(hundredths, match, CENT);
    }
    const words = amount(units, match, currency);
    return value(hundredths) === 0n ? words : `${words} ${amount(hundredths, match, CENT)}`;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return amount(number, match, SCALES[match.scale]);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    // 5 %-yksikköä: viisi prosenttiyksikköä; the number agrees with the compound
    const hyphen = match.text.indexOf("%-");
    if (hyphen !== -1) {
      const rest = match.text.slice(hyphen + 2);
      // 5-10 %-yksikköä: viidestä kymmeneen, the last number of a range said to, as in amount()
      const c = wordCase(rest);
      return `${spoken(number, match.numbers.length === 2 && c === Case.NOMINATIVE ? Case.ILLATIVE : c, match)} ${PERCENT.nominative}${rest}`;
    }
    return amount(number, match, PERCENT);
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    if (match.unit === "s") {
      const words = englishDecade(match);
      if (words !== undefined) {
        return words;
      }
    }
    // A section is an ordinal: 5 §:ssä, viidennessä pykälässä
    if (match.unit === "§" && match.numbers.length === 1 && number.fraction === "") {
      const c = caseOf(match);
      return `${ordinal(value(number), c)} ${form(UNITS["§"], c)}`;
    }
    // Degrees before a compass point: 4°W, neljä astetta läntistä pituutta
    const point = COMPASS[match.unit[match.unit.length - 1]];
    if (match.unit.length > 1 && match.unit[0] === "°" && point !== undefined) {
      return `${amount(number, match, UNITS["°"])} ${point}`;
    }
    const noun = UNITS[match.unit];
    const celsius = match.unit !== "°" && noun.nominative === "aste" && caseOf(match) !== Case.NOMINATIVE;
    // A range of degrees which lost its dash, not a group of thousands: 550 600 °C:n, viidensadanviidenkymmenen
    // kuudensadan celsiusasteen
    const space = match.text.indexOf(" ");
    if (
      noun.nominative === "aste" &&
      number.grouped &&
      number.fraction === "" &&
      (space === 2 || space === 3) &&
      number.integer.length === space + 3
    ) {
      const from = numeral({ span: { begin: 0, end: 0 }, integer: number.integer.slice(0, space) });
      const to = numeral({ span: { begin: 0, end: 0 }, integer: number.integer.slice(space) });
      if (value(to) > value(from)) {
        const c = caseOf(match);
        const range = { ...match, numbers: [from, to] };
        return `${spoken(from, c === Case.NOMINATIVE ? Case.ELATIVE : c, match)} ${amount(to, range, celsius ? CELSIUS : noun)}`;
      }
    }
    return amount(number, match, celsius ? CELSIUS : noun);
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 70°49′S: seitsemänkymmentä astetta neljäkymmentäyhdeksän minuuttia eteläistä leveyttä
    const words = match.numbers.map((number, i) => {
      const n = value(number);
      const unit = UNITS[i === 0 ? "°" : i === 1 ? "min" : "s"];
      return `${cardinal(n, Case.NOMINATIVE)} ${form(unit, n === 1n ? Case.NOMINATIVE : Case.PARTITIVE)}`;
    });
    if (match.suffix !== "") {
      words.push(COMPASS[match.suffix]);
    }
    return join(words);
  }

  protected override readJoiner(match: Match): string | undefined {
    // A whole range (WholeRangePattern): 5–10 vuotta, viidestä kymmeneen vuotta; 5–10 prosentilla, viidellä
    // kymmenellä prosentilla; a score, 3–1, kolme-yksi
    if (match.kind === Kind.SIGN && (isShortYear(match) || isDayRange(match))) {
      return "";
    }
    // A scale is a ratio: 1:50 000, yksi suhde viisikymmentätuhatta
    const head = match.context.head();
    if (
      match.kind === Kind.SCORE &&
      head[head.length - 1] === "1" &&
      (head.length === 1 || !isDigit(head[head.length - 2])) &&
      digitsEnd(match.context.tail(), 0) >= 3
    ) {
      return " suhde ";
    }
    if (isModelCode(match)) {
      return undefined; // Boeing 737-800
    }
    if (match.kind !== Kind.RANGE || !isDigit(match.text[0])) {
      return super.readJoiner(match);
    }
    // A range of times (TimeRangePattern): kahdeksasta kuuteentoista kolmeenkymmeneen
    if (match.numbers.length > 2) {
      return `${clock(match.numbers.slice(0, 2), Case.ELATIVE)} ${clock(match.numbers.slice(2), Case.ILLATIVE)}`;
    }
    const from = match.numbers[0],
      to = match.numbers[1];
    // From a date to a date: 13. heinäkuuta 1935 – 2. toukokuuta 2009, a year, then a day
    const next = firstWords(match.context.tail(), 2);
    if (
      (next.length >= 2 && str(next[0]) === "." && str(next[1]).endsWith("kuuta")) ||
      (match.text.endsWith(".") && next.length > 0 && str(next[0]).endsWith("kuuta"))
    ) {
      return `${cardinal(value(from), Case.NOMINATIVE)} – ${ordinal(value(to), Case.NOMINATIVE)}`;
    }
    // 13–19-vuotiaat: kolmetoista yhdeksäntoistavuotiaat; 2–0-voitto: kaksi nollavoitto (a hyphen would join the
    // compound to a code)
    if (match.text.endsWith("-")) {
      return spoken(from, Case.NOMINATIVE, match) + this.joiners().range;
    }
    const c = caseOf(match);
    // A score with an ending says both in its case: 2–0:aan, kahteen–nollaan
    if (isScore(match)) {
      return (
        spoken(from, colonSuffix(match) === "" ? Case.NOMINATIVE : c, match) +
        this.joiners().score +
        spoken(to, c, match)
      );
    }
    // Years are names: vuosina 2015–2016, Tokiossa 1930–1933 sekä, 1951–53; so are pages: s. 29–30, sivu
    // kaksikymmentäyhdeksän kolmekymmentä (but kello 8–16, kahdeksasta kuuteentoista)
    const previous = match.context.before();
    const label = LABELS.has(previous) && previous !== "kello" && previous !== "klo";
    if ((isYearRange(match) || label) && colonSuffix(match) === "") {
      return `${cardinal(value(from), Case.NOMINATIVE)} ${cardinal(value(to), Case.NOMINATIVE)}`;
    }
    const nominative = c === Case.NOMINATIVE;
    return `${spoken(from, nominative ? Case.ELATIVE : c, match)} ${spoken(to, nominative ? Case.ILLATIVE : c, match)}`;
  }

  protected override readRange(_from: Numeral, _to: Numeral, match: Match): string {
    // 50%-70% (PercentRangePattern): a dash apart from the words, between percentages that take no case here
    if (str(match.context.head()).endsWith("%")) {
      return " - ";
    }
    return match.kind === Kind.RANGE && isScore(match) ? this.joiners().score : this.joiners().range;
  }
}

// The dash between days, not a minus: 20. -25. maaliskuuta, kahdeskymmenes kahdeskymmenesviides
function isDayRange(match: Match): boolean {
  const head = match.context.head(),
    tail = match.context.tail();
  const to = digitsEnd(tail, 0);
  return (
    head.length >= 3 &&
    head[head.length - 1] === " " &&
    head[head.length - 2] === "." &&
    isDigit(head[head.length - 3]) &&
    to > 0 &&
    to < tail.length &&
    tail[to] === "."
  );
}

/**
 * The hyphen of a year written short after a word, not a minus: Loimu -79:n, Baana -22 -harjoitus,
 * -40-luvuilla, Pallo -65 ry:n, vuodesta -99. Two digits, then an ending, a compound, a name, or ry; or after a word
 * of years.
 */
function isShortYear(match: Match): boolean {
  const head = match.context.head(),
    tail = match.context.tail();
  const words = lastWords(head, 1);
  if (
    head.length === 0 ||
    head[head.length - 1] !== " " ||
    words.length === 0 ||
    ![...words[words.length - 1]].every((c) => isAlpha(c)) ||
    digitsEnd(tail, 0) !== 2 ||
    tail.length < 4
  ) {
    return false;
  }
  // Not a temperature: -5:n ja -15:n asteen
  const after = tail[2];
  // ry, which the terms step has already said: Pallo -65 rekisteröidyn yhdistyksen
  const club = startsWith(tail, 3, "rekisteröi");
  return (
    (after === ":" && nounCase(toLower(match.context.after(2))) === undefined) ||
    after === "-" ||
    (after === " " && (isUpper(tail[3]) || tail[3] === "-" || club)) ||
    str(words[words.length - 1]).startsWith("vuo")
  );
}

/**
 * A range of years, said in the nominative: after a word of years, or before a word which is not a count (1500–2000
 * millimetriä) nor välisenä, which takes the cases.
 */
function isYearRange(match: Match): boolean {
  const from = match.numbers[0],
    to = match.numbers[1];
  const a = value(from),
    b = value(to);
  const years =
    from.integer.length === 4 &&
    from.fraction === "" &&
    to.fraction === "" &&
    isYearValue(a) &&
    ((to.integer.length === 4 && isYearValue(b) && b > a) || (to.integer.length === 2 && b > a % 100n));
  if (!years || isYear(match)) {
    return years;
  }
  const next = match.context.after();
  const partitive =
    next.length >= 5 && isLower(next[0]) && (next.endsWith("a") || next.endsWith("ä")) && !NOT_COUNTED.has(next);
  return !partitive && nounCase(toLower(next)) === undefined;
}

/**
 * A score rather than a range: small numbers which drop or tie (6–0, äänin 12–6: ranges rise), or in a text of
 * sport; not after a label (kello 22–6) nor before a counted noun (5–10 vuotta).
 */
function isScore(match: Match): boolean {
  const from = match.numbers[0],
    to = match.numbers[1];
  const next = match.context.after();
  // The word before a hyphen-only range is before(2): before(1) is its first number
  const previous = match.context.before(isDigit(match.text[0]) ? 1 : 2);
  return (
    from.integer.length <= 2 &&
    to.integer.length <= 2 &&
    from.fraction === "" &&
    to.fraction === "" &&
    (value(to) <= value(from) || mentions(match.context, SPORT_WORDS)) &&
    !LABELS.has(previous) &&
    nounCase(toLower(next)) === undefined
  );
}

/**
 * A number in a case: kolme, kolmessa, kolme pilkku viisi, kolmessa pilkku viidessä. A long number is a code
 * (postinumero 00100), unless it is an amount: 18880 euroa.
 */
function spoken(number: Numeral, c: Case, match: Match): string {
  if (number.fraction === "00") {
    return cardinal(value(number), c);
  }
  if (number.fraction !== "") {
    // The whole number agrees, zero too: nollan pilkku viiden prosentin; so does a decimal zero: pilkku nollasta
    const head = cardinal(value(number), c);
    const fraction = number.fraction;
    const whole = fraction === "0" || (fraction.length <= 2 && fraction[0] !== "0");
    // A version is said with piste: työnimellä 2.0, DOS 3.31; but 2.8 mg/l
    const words = lastWords(match.context.head(), 1);
    const caps =
      words.length > 0 &&
      words[words.length - 1].some((ch) => isUpper(ch)) &&
      !words[words.length - 1].some((ch) => isLower(ch));
    const version = number.decimalMark === "." && match.kind === Kind.NUMBER && (fraction === "0" || caps);
    return (
      `${head} ${version ? "piste" : "pilkku"} ` + (whole ? cardinal(parseValue(fraction) ?? 0n, c) : digits(fraction))
    );
  }
  const n = parseValue(number.integer);
  const isAmount = isSymbolic(match) || match.kind === Kind.SCALE;
  // Five digits after or before a word in lower case are a count: äänioikeutettuja 16695, 68010 ei; but not after an
  // area code (0800 90022 tai)
  const headWords = lastWords(match.context.head(), 1);
  const next = match.context.after();
  const afterWord = headWords.length > 0 && headWords[headWords.length - 1].every((c) => isLower(c));
  const beforeWord = isLower(next[0]) && (headWords.length === 0 || headWords[headWords.length - 1][0] !== "0");
  // and so are five digits as the whole text: 16695, as in German
  const alone = match.context.head().length === 0 && match.context.tail().length === 0;
  const count = number.integer.length === 5 && (afterWord || beforeWord || alone);
  if (n === undefined || (isSpokenDigits(number, 5) && !((isAmount || count) && number.integer[0] !== "0"))) {
    return digits(number.integer);
  }
  return cardinal(n, c);
}

/**
 * An amount with the noun it counts, both in its case: viisi kilometriä, yksi kilometri, viidellä kilometrillä. The
 * last number of a range is said to: viidestä kymmeneen kilometriä.
 */
function amount(number: Numeral, match: Match, noun: Word): string {
  let c = caseOf(match);
  const range = match.numbers.length === 2;
  // kesti 1:42: yhden minuutin, the accusative (a genitive) of one after a verb of duration (but kesto 1:42)
  if (c === Case.NOMINATIVE && isOne(number) && !range && followsStem(match.context, ["kesti", "kestä"])) {
    c = Case.GENITIVE;
  }
  const words = spoken(number, range && c === Case.NOMINATIVE ? Case.ILLATIVE : c, match);
  const one = isOne(number) && number.fraction === "" && !range;
  return `${words} ${form(noun, c !== Case.NOMINATIVE ? c : one ? Case.NOMINATIVE : Case.PARTITIVE)}`;
}

let instance: Finnish | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Finnish());
}
