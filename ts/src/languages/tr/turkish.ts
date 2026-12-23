import { SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import {
  CodePattern,
  DatePattern,
  DotOrdinalPattern,
  FractionPattern,
  MoneyPattern,
  NumberPattern,
  Pattern,
  PhonePattern,
  PrimePattern,
  RomanPattern,
  ScalePattern,
  SignPattern,
  TimePattern,
  UnitPattern,
  OrdinalRangePattern,
} from "../../numbers/patterns.ts";
import { primeFormat } from "../../numbers/formats.ts";
import { Kind, match as matchOf, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeValue,
  digitsAt,
  fitsClock,
  fractionOf,
  isOne,
  isScore,
  isSpokenDigits,
  isYearValue,
  mentions,
  namedFraction,
  numbersAt,
  parseValue,
  romanRole,
  RomanRole,
  unpaddedDay,
  value,
} from "../../numbers/scanning.ts";
import { lastWords } from "../../text/context.ts";
import { digitsEnd, isClearAfter, isClearBefore, isSentenceEnd, join, skipSpace } from "../../text/scan.ts";
import { contains, toLower, type Text } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isUpper, toUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  CENTS,
  CURRENCIES,
  DATE_FORMAT,
  FRACTIONS,
  JOINERS,
  MONTH_KEYS,
  MONTHS,
  NOTATION,
  ONES,
  PHONE_FORMATS,
  ROMAN_CUES,
  SCALES,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  TIME_WORDS,
  TIME_WORDS_AFTER,
  UNITS,
} from "./constants.ts";

// -------------------------------
// ----- Suffixes and harmony -----
// -------------------------------

const VOWELS = "aeıioöuü";
const HIGH_VOWELS = "ıiuü";

function isVowel(c: string | undefined): boolean {
  return contains(VOWELS, c);
}

function isHigh(c: string | undefined): boolean {
  return contains(HIGH_VOWELS, c);
}

/**
 * Words with a suffix after them, the suffix said as the words make it: its vowels by vowel harmony and its first d or
 * c voiceless after a voiceless consonant (üç + de: üçte, kırk + i: kırkı, on + te: onda). Dört and çeyrek soften
 * before a vowel: dördü, çeyreği.
 */
function harmonized(words: string, written: string): string {
  if (written === "") {
    return words;
  }
  if (words.endsWith("dört") && isVowel(written[0])) {
    words = `${words.slice(0, -1)}d`;
  } else if (words.endsWith("çeyrek") && isVowel(written[0])) {
    words = `${words.slice(0, -1)}ğ`; // çeyreğini
  }
  const suffix = [...written];
  const voiceless = contains("çfhkpsşt", words[words.length - 1]);
  if (suffix[0] === "d" || suffix[0] === "t") {
    suffix[0] = voiceless ? "t" : "d";
  } else if (suffix[0] === "c" || suffix[0] === "ç") {
    suffix[0] = voiceless ? "ç" : "c";
  }

  // saat takes front vowels: kilovatsaate
  let last = "e";
  for (let i = words.endsWith("saat") ? -1 : words.length - 1; i >= 0; --i) {
    if (isVowel(words[i])) {
      last = words[i];
      break;
    }
  }
  // The ki of 2023'teki keeps its vowel, which then leads what follows: altıdakiler, ondakini
  for (let i = 0; i < suffix.length; ++i) {
    if (i >= 2 && suffix[i - 1] === "k" && suffix[i] === "i" && (suffix[i - 2] === "a" || suffix[i - 2] === "e")) {
      last = "i";
      continue;
    }
    const front = contains("eiöü", last);
    const round = contains("oöuü", last);
    if (suffix[i] === "e" || suffix[i] === "a") {
      suffix[i] = front ? "e" : "a";
    } else if (isHigh(suffix[i])) {
      suffix[i] = front ? (round ? "ü" : "i") : round ? "u" : "ı";
    }
    if (isVowel(suffix[i])) {
      last = suffix[i];
    }
  }
  return words + suffix.join("");
}

/**
 * Words with a suffix written after a number with an apostrophe (2023'te, 5'e, %40'ı), said after its words. The
 * suffix was written for the words its writer had in mind, so its buffer letter is redone too: 12,50 TL'ye is on iki
 * lira elli kuruşa, 2'e is ikiye.
 */
function attach(words: string, suffix: string): string {
  if (words === "" || suffix === "") {
    return words + suffix;
  }
  const end = words[words.length - 1];
  if (isVowel(end) && isVowel(suffix[0])) {
    if (suffix.length === 2 && isHigh(suffix[0]) && suffix[1] === "n") {
      suffix = `n${suffix}`; // 'in: ikinin
    } else if (suffix.length > 2 && isHigh(suffix[0]) && suffix[1] === "n") {
      suffix = `s${suffix}`; // 'ini, 'inde: ikisini, ikisinde
    } else if (suffix === "er" || suffix === "ar") {
      suffix = `ş${suffix}`; // ikişer
    } else {
      suffix = `y${suffix}`; // ikiye, ikiyi
    }
  } else if (!isVowel(end) && suffix.length > 1) {
    const genitive = suffix[0] === "n" && isHigh(suffix[1]) && suffix.length > 2 && suffix[2] === "n";
    const buffered =
      suffix[0] === "y" ||
      genitive ||
      (suffix[0] === "s" && isHigh(suffix[1])) ||
      (suffix[0] === "ş" && (suffix[1] === "e" || suffix[1] === "a"));
    if (buffered) {
      suffix = suffix.slice(1); // 'ye, 'nin, 'si, 'şer after a consonant: kuruşa, beşin, kuruşu, beşer
    }
  }
  return harmonized(words, suffix);
}

// The suffix written after a match with an apostrophe (see SuffixedPattern): the te of 2023'te; empty if none
function apostropheSuffix(match: Match): string {
  const apostrophe = match.text.lastIndexOf("'");
  return apostrophe === -1 ? "" : match.text.slice(apostrophe + 1);
}

// The length of an ordinal ending at the start of a suffix: the inci of 21'inci and 21'incisi, the nci of 2'nci
function ordinalEnding(suffix: string): number {
  const n = suffix !== "" && isHigh(suffix[0]) ? 1 : 0;
  const ordinal = suffix.slice(n, n + 2) === "nc" && n + 2 < suffix.length && isHigh(suffix[n + 2]);
  return ordinal ? n + 3 : 0;
}

// ------------------------
// ----- Number words -----
// ------------------------

// TDK spelling: words apart (iki bin yirmi dört), and no "bir" before yüz and bin (yüz, bin, bin bir)
function cardinal(n: bigint): string {
  if (n < 10n) {
    return ONES[Number(n)];
  }
  if (n < 100n) {
    return TENS[Number(n / 10n)] + (n % 10n ? ` ${cardinal(n % 10n)}` : "");
  }
  if (n < 1000n) {
    return (n < 200n ? "" : `${cardinal(n / 100n)} `) + "yüz" + (n % 100n ? ` ${cardinal(n % 100n)}` : "");
  }
  if (n < 1000000n) {
    return (n < 2000n ? "" : `${cardinal(n / 1000n)} `) + "bin" + (n % 1000n ? ` ${cardinal(n % 1000n)}` : "");
  }
  for (const [scale, name] of [
    [1000000000000000000n, "kentilyon"],
    [1000000000000000n, "katrilyon"],
    [1000000000000n, "trilyon"],
    [1000000000n, "milyar"],
    [1000000n, "milyon"],
  ] as const) {
    if (n >= scale) {
      const r = n % scale;
      return `${cardinal(n / scale)} ${name}` + (r ? ` ${cardinal(r)}` : "");
    }
  }
  return "";
}

// birinci, ikinci, üçüncü, dördüncü, altıncı, yirminci
function ordinal(n: bigint): string {
  const words = cardinal(n);
  return harmonized(words, isVowel(words[words.length - 1]) ? "nci" : "inci");
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// ikinci: İkinci, with the dotted capital I
function capitalized(words: string): string {
  return (words[0] === "i" ? "İ" : toUpper(words[0])) + words.slice(1);
}

// --------------------
// ----- Patterns -----
// --------------------

// %40, % 3,5: a percent sign before its number
class PercentBeforePattern extends Pattern {
  constructor() {
    super(Kind.PERCENT);
  }

  match(text: Text, position: number): Match | undefined {
    if (text[position] !== "%") {
      return undefined;
    }
    const start = skipSpace(text, position + 1);
    for (const number of numbersAt(text, start, NOTATION.groupSeparators, NOTATION.decimalSeparators)) {
      if (isClearAfter(text, number.span.end)) {
        return matchOf({ kind: Kind.PERCENT, span: { begin: position, end: number.span.end }, numbers: [number] });
      }
    }
    return undefined;
  }
}

// 2.tayin, 1.Lig'den: an ordinal of up to three digits with a dot and no space before its word
class GluedOrdinalPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,") ||
      dot === position ||
      dot > position + 3 ||
      dot + 1 >= text.length ||
      text[dot] !== "." ||
      !isAlpha(text[dot + 1])
    ) {
      return undefined;
    }
    return matchOf({
      kind: Kind.ORDINAL,
      span: { begin: position, end: dot + 1 },
      numbers: [digitsAt(text, position)],
      suffix: ".",
    });
  }
}

/**
 * A match of a base pattern with the suffix written after it with an apostrophe: 2023'te, %40'ı, 12,50 TL'ye. The
 * base sees the text up to the apostrophe, and its match must end there; the reading says the suffix (see attach).
 */
class SuffixedPattern extends Pattern {
  readonly #base: Pattern;

  // @param kind the kind it runs with, if not the base's: before codes take 2023'te
  constructor(base: Pattern, kind: Kind = base.kind) {
    super(kind);
    this.#base = base;
  }

  match(text: Text, position: number): Match | undefined {
    if (!isDigit(text[position]) && text[position] !== "%") {
      return undefined;
    }
    // ponytail: looks 40 characters ahead for the apostrophe; a longer amount (rare) goes without its suffix
    const limit = Math.min(text.length, position + 40);
    let apostrophe = position + 1;
    while (apostrophe < limit && !(text[apostrophe] === "'" && isLower(text[apostrophe + 1]))) {
      apostrophe++;
    }
    if (apostrophe >= limit) {
      return undefined;
    }
    const found = this.#base.match(text.slice(0, apostrophe), position);
    if (!found || found.span.end !== apostrophe) {
      return undefined;
    }
    let end = apostrophe + 1;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    return { ...found, span: { begin: found.span.begin, end } };
  }
}

// --------------------
// ----- Language -----
// --------------------

class Turkish extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new SuffixedPattern(new DatePattern(DATE_FORMAT)));
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new SuffixedPattern(new FractionPattern()));
    this.addPattern(new SuffixedPattern(new TimePattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new MoneyPattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new ScalePattern(NOTATION)));
    this.addPattern(new SuffixedPattern(new PercentBeforePattern()));
    this.addPattern(new PercentBeforePattern());
    this.addPattern(new SignPattern(["%"])); // -%5: eksi yüzde beş
    this.addPattern(new SuffixedPattern(new UnitPattern(NOTATION)));
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new DotOrdinalPattern());
    this.addPattern(new GluedOrdinalPattern());
    this.addPattern(new RomanPattern(true));
    this.addPattern(new SuffixedPattern(new NumberPattern(NOTATION), Kind.ORDINAL));
    this.addPattern(new SuffixedPattern(new CodePattern(NOTATION)));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 6,631 and 19,086: a comma before three digits groups thousands, as in English, but not in a percent or before
    // a scale (yüzde 1,125, 1,125 milyar)
    if (
      number.decimalMark === "," &&
      number.fraction.length === 3 &&
      !number.grouped &&
      number.integer !== "" &&
      number.integer.length <= 3 &&
      number.integer[0] !== "0" &&
      match.kind !== Kind.PERCENT &&
      match.kind !== Kind.SCALE
    ) {
      return cardinal(value(number) * 1000n + (parseValue(number.fraction) ?? 0n));
    }
    // 3,5 and 3.5: üç virgül beş; 1,25: bir virgül yirmi beş; 1,05 and longer decimals digit by digit
    if (number.fraction !== "") {
      const head = number.integer === "" ? "sıfır" : cardinal(value(number));
      const fraction = number.fraction;
      const whole = fraction.length <= 2 && fraction[0] !== "0";
      return `${head} virgül ` + (whole ? cardinal(parseValue(fraction) ?? 0n) : digits(fraction));
    }

    // A long number is a code, unless it is an amount: 18880 TL
    const n = parseValue(number.integer);
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    if (n === undefined || (isSpokenDigits(number, 5) && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    return cardinal(n);
  }

  protected override readPhone(match: Match): string | undefined {
    // 0262 318 23 38: sıfır iki yüz altmış iki, üç yüz on sekiz, yirmi üç, otuz sekiz; a group of four after the area
    // code digit by digit: 0533 602 0646, ... altı yüz iki sıfır altı dört altı
    const words = match.numbers.map((number, i) => {
      const group = number.integer;
      if (i === 0 && group.length === 4 && group[0] === "0" && group[1] !== "0") {
        return `sıfır ${cardinal(value(number))}`;
      }
      return group.length === 4 ? digits(group) : this.readCodeDigits(group);
    });
    return join(words);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override readCode(match: Match): string {
    // F1'den: F birden; but 5G'ye keeps its suffix as written, after a letter said by its name
    const suffix = apostropheSuffix(match);
    if (suffix === "") {
      return super.readCode(match);
    }
    const code = { ...match, text: match.text.slice(0, match.text.length - suffix.length - 1) };
    const words = super.readCode(code);
    return isDigit(code.text[code.text.length - 1]) ? attach(words, suffix) : `${words}'${suffix}`;
  }

  protected override readPlain(match: Match): string | undefined {
    // 21'inci: yirmi birinci; 3'üncüsü: üçüncüsü; 2023'te: iki bin yirmi üçte
    const number = match.numbers[0];
    const suffix = apostropheSuffix(match);
    // 06 Haziran: altı Haziran
    const day = unpaddedDay(number, match, MONTH_KEYS);
    if (day !== undefined) {
      return attach(cardinal(value(day)), suffix);
    }
    const ending = ordinalEnding(suffix);
    if (ending && number.fraction === "") {
      return attach(ordinal(value(number)), suffix.slice(ending));
    }
    return attach(this.readNumber(number, match), suffix);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 15.07.2016: on beş Temmuz iki bin on altı
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    const yearless = numbers.length === 2 && match.separator === "/"; // 23/09, without a year (see DatePattern)
    if ((numbers.length < 3 && !yearless) || day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    let words = `${cardinal(day)} ${MONTHS[Number(month) - 1]}`;
    if (numbers.length === 4) {
      // 21/11-18/12: yirmi bir Kasım ile on sekiz Aralık
      words += this.joiners().range + `${cardinal(value(numbers[2]))} ${MONTHS[Number(value(numbers[3])) - 1]}`;
    } else if (!yearless) {
      words += ` ${cardinal(value(numbers[2]))}`;
    }
    return attach(words, apostropheSuffix(match));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    const suffix = apostropheSuffix(match);
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return attach(named, suffix);
    }

    // Seasons: 2023/24, 2023/2024 read as two years
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    // Seasons, and days before a month: 2023/24, 6/7 Eylül, altı yedi Eylül
    const month = (MONTHS as readonly string[]).includes(match.context.after());
    if (a === 7n && b === 24n && match.numbers.length === 2) {
      return attach("yedi gün yirmi dört saat", suffix); // 7/24: round the clock
    }
    if (years || month) {
      return attach(`${cardinal(a)} ${cardinal(b)}`, suffix);
    }
    // 2/3: üçte iki; 24/7 and the like: yirmi dört bölü yedi. A fraction's lone vowel is its possessive, a part of a
    // whole: 2/3'ü (üçte ikisi)
    if (a < b && b <= 100n) {
      const part = suffix.length === 1 && isHigh(suffix[0]) ? `s${suffix}` : suffix;
      return attach(`${harmonized(cardinal(b), "de")} ${cardinal(a)}`, part);
    }
    return attach(`${cardinal(a)} bölü ${cardinal(b)}`, suffix);
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3 || !fitsClock(match)) {
      return undefined;
    }
    // 14.30 only with a word of time or a case suffix (14.30'da), or on the hour (22.00): yüzde 17.31 is a decimal,
    // and so is the 2.01 of 2.01'lik
    const suffix = apostropheSuffix(match);
    // 07.30 with a leading zero, and 13.45 starting or ending a range of times (13.45-14.15), are times too
    const hour = match.numbers[0].integer;
    let tail = match.context.tail();
    let head = match.context.head();
    const ile = tail.slice(0, 5).join("") === " ile ";
    tail = tail.slice(ile ? 5 : tail[0] === "-" ? 1 : 0);
    const ileBefore = head.slice(-5).join("") === " ile ";
    head = head.slice(0, head.length - (ileBefore ? 5 : head[head.length - 1] === "-" ? 1 : 0));
    const hours = digitsEnd(tail, 0);
    const dot = head.length < 4 ? 0 : head.length - 3;
    let first = dot;
    while (first > 0 && isDigit(head[first - 1])) {
      first--;
    }
    const range =
      (hours > 0 &&
        hours <= 2 &&
        hours < tail.length &&
        tail[hours] === "." &&
        digitsEnd(tail, hours + 1) === hours + 3) ||
      (dot > first &&
        dot - first <= 2 &&
        head[dot] === "." &&
        digitsEnd(head, dot + 1) === head.length &&
        isClearBefore(head, first, ".,"));
    const cued =
      TIME_WORDS.has(match.context.before()) ||
      TIME_WORDS_AFTER.has(match.context.after()) ||
      (suffix !== "" && suffix[0] !== "l") ||
      (hour.length === 2 && hour[0] === "0") ||
      range ||
      (match.numbers[1].integer === "00" && match.context.before() !== "yüzde");
    if (match.separator === "." && !cued) {
      return undefined;
    }
    // saat 14.30: on dört otuz; 09.05: dokuz sıfır beş; 14.00: on dört
    let words = cardinal(value(match.numbers[0]));
    if (match.numbers.length === 2 && value(match.numbers[1]) > 0n) {
      const minutes = value(match.numbers[1]);
      words += (minutes < 10n ? " sıfır " : " ") + cardinal(minutes);
    }
    return attach(words, suffix);
  }

  protected override readOrdinal(match: Match): string | undefined {
    // yüzde 38. Aralık sonunda: a sentence ending before a month, read as the number
    if ((MONTHS as readonly string[]).includes(match.context.after())) {
      return cardinal(value(match.numbers[0]));
    }
    // sayfa 158. Etiyopya, yüzde 4. Program: a page or a percent ends the sentence, its dot kept
    const before = match.context.before();
    if (before === "sayfa" || before === "yüzde") {
      return `${cardinal(value(match.numbers[0]))}.`;
    }
    // 19. yüzyıl: on dokuzuncu yüzyıl; 2.tayin: ikinci tayin
    const words = ordinal(value(match.numbers[0]));
    return isAlpha(match.context.tail()[0]) ? `${words} ` : words;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    let role = romanRole(match, ROMAN_CUES);
    // II. Abdülhamid'in, XIII. yüzyıldan: the word before its suffix
    const next = match.context.after();
    const apostrophe = next.indexOf("'");
    const bare = toLower(apostrophe === -1 ? next : next.slice(0, apostrophe));
    if (role === undefined && (ROMAN_CUES.after.has(bare) || bare.startsWith("yüzyıl"))) {
      role = RomanRole.AFTER;
    }
    const before = lastWords(match.context.head(), 1);
    const numeral = match.numbers[0].span;
    // (of I, V and X only: Washington DC, Size XL are letters)
    const titled =
      before.length > 0 &&
      isUpper(before[before.length - 1][0]) &&
      numeral.end - numeral.begin > 1 &&
      /^[IVX]+$/.test(match.text.slice(0, numeral.end - numeral.begin)) &&
      !match.text.endsWith(".") &&
      match.context.tail()[0] !== ".";
    if (role === undefined && titled) {
      return attach(cardinal(n), apostropheSuffix(match)); // Liberterra II, GTA VI
    }
    // ... teşvik edilen II.: a text cut after a numeral of two or more letters, before its name or noun
    const tail = match.context.tail();
    if (role === undefined && numeral.end - numeral.begin > 1 && tail[0] === "." && isSentenceEnd(tail, 1)) {
      return ordinal(n);
    }
    if (role === undefined) {
      return undefined;
    }
    switch (role) {
      case RomanRole.NAME: // Elizabeth II: Elizabeth İkinci
        return capitalized(ordinal(n));
      case RomanRole.AFTER: // II. Abdülhamid: İkinci Abdülhamid; XIX. yüzyıl: on dokuzuncu yüzyıl
        return next !== "" && isUpper(String.fromCodePoint(next.codePointAt(0)!))
          ? capitalized(ordinal(n))
          : ordinal(n);
      default:
        return cardinal(n); // Bölüm III: bölüm üç
    }
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // 12,50 TL: on iki lira elli kuruş; 0,99 $: doksan dokuz sent; 2,5 milyon TL: iki virgül beş milyon lira
    const noun = CURRENCIES[match.unit];
    const suffix = apostropheSuffix(match);
    if (match.scale !== "") {
      return attach(`${this.#scaled(number, match)} ${noun}`, suffix);
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const cent = CENTS.get(noun);
    if (amount.fraction.length !== 2 || cent === undefined) {
      return attach(`${this.readNumber(number, match)} ${noun}`, suffix);
    }
    const cents = parseValue(amount.fraction) ?? 0n;
    if (value(amount) === 0n) {
      return attach(`${cardinal(cents)} ${cent}`, suffix);
    }
    const words = `${cardinal(value(amount))} ${noun}`;
    return attach(cents ? `${words} ${cardinal(cents)} ${cent}` : words, suffix);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return attach(this.#scaled(number, match), apostropheSuffix(match));
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return attach(`yüzde ${this.readNumber(number, match)}`, apostropheSuffix(match)); // %40'ı: yüzde kırkı
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    const words = `${this.readNumber(number, match)} ${UNITS[match.unit]}`;
    return attach(words, apostropheSuffix(match));
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    if (match.context.before(2) === "iso") {
      return " "; // ISO 9001-2008: dokuz bin bir iki bin sekiz
    }
    // A season, as 2012/13: 2012-13, iki bin on iki on üç
    if (
      from.integer.length === 4 &&
      to.integer.length === 2 &&
      isYearValue(value(from), 1900n, 2099n) &&
      value(to) === (value(from) + 1n) % 100n
    ) {
      return " ";
    }
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is a falling pair with a
    // suffix (1-0'lık), and a pair before ile, which a range can't take: 2-1 ile tur atladı
    const small = from.integer.length <= 2 && to.integer.length <= 2;
    const after = match.context.tail().slice(to.integer.length); // slice clamps: €100-150., from readAmount
    const suffixed = after[0] === "'" && value(to) <= value(from);
    const score =
      isScore(match, SPORT_WORDS) ||
      (small && (suffixed || after.slice(0, 5).join("") === " ile " || mentions(match.context, SPORT_WORDS)));
    return score ? this.joiners().score : this.joiners().range;
  }

  // An amount with its scale: üç milyon, bir virgül beş milyar; 1 bin is bin
  #scaled(number: Numeral, match: Match): string {
    const scale = SCALES[match.scale];
    if (scale === "bin" && isOne(number) && number.fraction === "") {
      return scale;
    }
    return `${this.readNumber(number, match)} ${scale}`;
  }
}

let instance: Turkish | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Turkish());
}
