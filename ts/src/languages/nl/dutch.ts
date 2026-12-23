import {
  CoordinatePattern,
  DatePattern,
  Pattern,
  PhonePattern,
  PrimePattern,
  RomanPattern,
  SuffixPattern,
} from "../../numbers/patterns.ts";
import { primeFormat, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import { Kind, match, type Match, type Numeral } from "../../numbers/match.ts";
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
  parseValue,
  romanRole,
  RomanRole,
  value,
} from "../../numbers/scanning.ts";
import { stripped, firstWords, lastWords } from "../../text/context.ts";
import { digitsEnd, isDigitAfter, join, skipSpace } from "../../text/scan.ts";
import { str, toLower, type Text } from "../../text/strings.ts";
import { isDigit, isLower, isSpace, isUpper, isWord, toUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  CURRENCIES,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  FRACTIONS,
  JOINERS,
  MONTHS,
  NOTATION,
  ONES,
  ORDINAL_ONES,
  ORDINAL_SUFFIXES,
  PHONE_FORMATS,
  ROMAN_CUES,
  SCALES,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  TIME_NOUNS,
  TIME_WORDS,
  UNITS,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// The Taalunie spelling: one word up to duizend, a space after it (tweeduizend vierhonderd), and a trema where two
// vowels meet (tweeëntwintig). "een" is the form inside a word; alone, or as the last word of a number (tweeduizend
// één), the number is één (see said).
function cardinal(n: bigint): string {
  if (n < 20n) {
    return ONES[Number(n)];
  }
  if (n < 100n) {
    if (n % 10n === 0n) {
      return TENS[Number(n / 10n)];
    }
    const one: string = ONES[Number(n % 10n)];
    return one + (one.endsWith("e") ? "ën" : "en") + TENS[Number(n / 10n)];
  }
  if (n < 1000n) {
    return (n < 200n ? "" : cardinal(n / 100n)) + "honderd" + (n % 100n ? cardinal(n % 100n) : "");
  }
  if (n < 1000000n) {
    return (n < 2000n ? "" : cardinal(n / 1000n)) + "duizend" + (n % 1000n ? ` ${said(n % 1000n)}` : "");
  }
  for (const [scale, name] of [
    [1000000000000000000n, "triljoen"],
    [1000000000000000n, "biljard"],
    [1000000000000n, "biljoen"],
    [1000000000n, "miljard"],
    [1000000n, "miljoen"],
  ] as const) {
    if (n >= scale) {
      const r = n % scale;
      return `${cardinal(n / scale)} ${name}` + (r ? ` ${said(r)}` : "");
    }
  }
  return "";
}

// A number said on its own: één, stressed, unlike the article een
function said(n: bigint): string {
  return n === 1n ? "één" : cardinal(n);
}

// 1100-1999 in hundreds (negentienhonderdnegenennegentig); later years read like cardinals
function year(n: bigint): string {
  if (n >= 1100n && n <= 1999n) {
    return `${cardinal(n / 100n)}honderd` + (n % 100n ? cardinal(n % 100n) : "");
  }
  return said(n);
}

// eerste, derde, achtste, twintigste, honderdeerste, duizendste
function ordinal(n: bigint): string {
  const words = cardinal(n);
  const r = Number(n % 100n);
  if (n < 20n || (r > 0 && r < 20)) {
    return words.slice(0, words.length - ONES[r].length) + ORDINAL_ONES[r];
  }
  return `${words}ste`;
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// jaren '90, uit '85: a year of two digits after an apostrophe, which is not said; not a quote the next apostrophe
// closes ('10 procent'), nor '80s and '50/60, which SuffixPattern and the ranges read
class ShortYearPattern extends Pattern {
  constructor() {
    super(Kind.DECADE);
  }

  match(text: Text, position: number): Match | undefined {
    const end = position + 3;
    if (
      text[position] !== "'" ||
      (position > 0 && !isSpace(text[position - 1]) && text[position - 1] !== "(") ||
      digitsEnd(text, position + 1) !== end ||
      (end < text.length && (isWord(text[end]) || text[end] === "'" || text[end] === "/"))
    ) {
      return undefined;
    }
    // The next apostrophe, if it closes a word
    const next = text.indexOf("'", end);
    if (next !== -1 && (next + 1 === text.length || !isWord(text[next + 1]))) {
      return undefined;
    }
    return match({ kind: Kind.DECADE, span: { begin: position, end }, numbers: [digitsAt(text, position + 1)] });
  }
}

// --------------------
// ----- Language -----
// --------------------

const COMPOUND = Symbol("compound"); // The key of the test of a word of sport after a hyphen

// voor de 3-0, met 2-1: after de or met, a score, unless a rising pair counts a plural noun: met 2-3 personen, de
// 10-15 deelnemers
function cued(from: Numeral, to: Numeral, previous: string, noun: string): boolean {
  const falls = value(to) <= value(from);
  const plural = noun.length > 2 && (noun.endsWith("en") || noun.endsWith("s"));
  return (previous === "de" || previous === "met") && (falls || !plural);
}

class Dutch extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new CoordinatePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new ShortYearPattern());
    this.addPattern(new RomanPattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 3,5: drie komma vijf; 2,1: twee komma één; 1,25: één komma vijfentwintig; 1,05 and longer decimals digit by digit
    if (number.fraction === "00") {
      return said(value(number)); // 43,00: drieënveertig
    }
    if (number.fraction !== "") {
      const head = number.integer === "" ? "nul" : said(value(number));
      const fraction = number.fraction;
      const whole = fraction.length <= 2 && fraction[0] !== "0";
      // x.0 next to a name in capitals is a version: Polo GTI 2.0, de 2.0 VTEC; but 4.0 liter
      const headWords = lastWords(match.context.head(), 1),
        tailWords = firstWords(match.context.tail(), 1);
      const named =
        (headWords.length > 0 && headWords[headWords.length - 1].some((c) => isUpper(c))) ||
        (tailWords.length > 0 && tailWords[0].some((c) => isUpper(c)));
      const version = number.decimalMark === "." && fraction === "0" && match.kind === Kind.NUMBER && named;
      return head + (version ? " punt " : " komma ") + (whole ? said(parseValue(fraction) ?? 0n) : digits(fraction));
    }

    // A long number is a code (postcode 1012, KvK 12345678), unless it is an amount: 18880 euro
    const n = parseValue(number.integer);
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    // Five digits after a word in lower case, or opening the sentence before one, are a count: zijn 16695 exemplaren,
    // pagina 32197, 16695 exemplaren; not HD 26965
    const headWords = lastWords(match.context.head(), 1);
    const next = match.context.after();
    const counted =
      number.integer.length === 5 &&
      (headWords.length === 0
        ? next !== "" && isLower(String.fromCodePoint(next.codePointAt(0)!))
        : headWords[headWords.length - 1].every((c) => isLower(c)));
    if (n === undefined || (isSpokenDigits(number, 5) && !((amount || counted) && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    // in 1985, 1985 was: a year; 1500 euro: an amount
    if (number.integer.length === 4 && !number.grouped && !amount) {
      return year(n);
    }
    return said(n);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? said(n) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 21-03-2024: eenentwintig maart tweeduizend vierentwintig
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 4) {
      // 21/11-18/12: eenentwintig november tot achttien december
      return (
        `${said(day)} ${MONTHS[Number(month) - 1]}` +
        this.joiners().range +
        `${said(value(numbers[2]))} ${MONTHS[Number(value(numbers[3])) - 1]}`
      );
    }
    if (numbers.length === 2 && match.separator === "/") {
      // 23/09, without a year (see DatePattern)
      return `${said(day)} ${MONTHS[Number(month) - 1]}`;
    }
    if (numbers.length < 3 || day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    return `${said(day)} ${MONTHS[Number(month) - 1]} ${year(value(numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return named;
    }
    // jaren 70/80, jaren '50/60: zeventig en tachtig; 2/3 dagen: twee tot drie dagen
    const decades = match.context.before() === "jaren" || match.context.before(2) === "jaren";
    if (decades && a % 10n === 0n && b === a + 10n) {
      return `${cardinal(a)} en ${cardinal(b)}`;
    }
    if (b === a + 1n && TIME_NOUNS.has(match.context.after())) {
      return `${said(a)} tot ${said(b)}`;
    }

    // Seasons and school years: 2023/24, 2011/2012, 21/22 read as two years
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years || (first.length === 2 && second.length === 2 && b === a + 1n)) {
      return `${year(a)} ` + (second.length === 2 ? cardinal(b) : year(b));
    }

    // 2/3: twee derde, 1/5: een vijfde; 50/7: vijftig gedeeld door zeven
    if (a < b && b <= 20n) {
      return `${cardinal(a)} ${ordinal(b)}`;
    }
    return `${said(a)} gedeeld door ${said(b)}`;
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3) {
      return undefined;
    }
    // 14.30 only before uur or after om: otherwise a number (14.300 is grouped)
    const dot = match.separator === ".";
    if (
      match.numbers.length === 2 &&
      (!fitsClock(match) ||
        (dot && match.suffix === "" && !TIME_WORDS.has(match.context.before()) && !rangeToTime(match)))
    ) {
      return undefined;
    }
    // 9.30 tot 10.00 uur, 19.00-21.00 uur: the start of a range says uur only with its minutes
    const minutes = match.numbers.length === 2 ? value(match.numbers[1]) : 0n;
    if (dot && match.suffix === "" && minutes === 0n && rangeToTime(match)) {
      return said(value(match.numbers[0]));
    }
    // veertien uur dertig, twintig uur
    let words = `${said(value(match.numbers[0]))} uur`;
    if (match.numbers.length === 2 && value(match.numbers[1]) > 0n) {
      words += ` ${cardinal(value(match.numbers[1]))}`;
    }
    return words;
  }

  protected override readOrdinal(match: Match): string | undefined {
    // S 580e, a model after a code in capitals: S vijfhonderdtachtig e
    const head = lastWords(match.context.head(), 1);
    const code = head.length > 0 && head[head.length - 1].every((c) => isUpper(c));
    if (code && match.suffix === "e") {
      return `${said(value(match.numbers[0]))} e`;
    }
    return ordinal(value(match.numbers[0]));
  }

  protected override readCompound(match: Match): string | undefined {
    // 69-jarige: negenenzestigjarige; 4-kamerappartement: vierkamerappartement; but 5G-netwerk keeps its hyphen
    const number = match.numbers[0];
    const words = number.fraction === "" ? cardinal(value(number)) : this.readNumber(number, match);
    return words + (isLower(match.suffix[0]) ? "" : "-") + match.suffix;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    if (role === undefined) {
      return undefined;
    }
    switch (role) {
      case RomanRole.NAME: {
        // Willem de Derde, but Willem II is a football club: Willem twee
        if (n === 2n && match.context.before() === "willem" && match.context.before(2) !== "koning") {
          return said(n);
        }
        const words = ordinal(n);
        return `de ${toUpper(words[0])}${words.slice(1)}`;
      }
      case RomanRole.AFTER: // de XIXe eeuw, de XIX eeuw
        return ordinal(n);
      default:
        return said(n); // hoofdstuk drie
    }
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // € 5,50: vijf euro vijftig; € 0,99: negenennegentig cent; € 2,5 miljoen: twee komma vijf miljoen euro
    const noun = CURRENCIES[match.unit];
    if (match.scale !== "") {
      return `${this.#scaled(number, match)} ${noun}`;
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    if (amount.fraction.length !== 2) {
      return `${this.readNumber(amount, match)} ${noun}`;
    }
    const cents = parseValue(amount.fraction) ?? 0n;
    const hasCents = noun === "euro" || noun === "dollar";
    if (value(amount) === 0n && hasCents) {
      return `${said(cents)} cent`;
    }
    const words = `${said(value(amount))} ${noun}`;
    return cents ? `${words} ${cardinal(cents)}` : words;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return this.#scaled(number, match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} procent`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    // 1 4x slot: a code after a number, not "keer"
    const previous = match.context.before();
    if (match.unit === "x" && previous !== "" && [...previous].every((c) => isDigit(c))) {
      return undefined;
    }
    // 5 min 3 = 2: the minus of an equation (5 - 3 = 2), not minutes
    const tail = match.context.tail();
    const operand = skipSpace(tail, 0);
    const end = skipSpace(tail, digitsEnd(tail, operand));
    if (match.unit === "min" && isDigitAfter(tail, operand) && end < tail.length && tail[end] === "=") {
      return undefined;
    }
    const unit = UNITS[match.unit];
    const one = isOne(number) && number.fraction === "";
    return `${this.readNumber(number, match)} ` + (one ? unit.one : unit.many);
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 07°19': zeven graden negentien minuten
    const words = match.numbers.map((number, i) => {
      const forms = UNITS[i === 0 ? "°" : i === 1 ? "min" : "s"];
      const n = value(number);
      const whole = number.fraction === ""; // 46,13": zesenveertig komma dertien seconden
      return `${whole ? said(n) : this.readNumber(number, match)} ` + (n === 1n && whole ? forms.one : forms.many);
    });
    return join(words);
  }

  protected override readDecade(match: Match): string | undefined {
    // 60er jaren: zestiger jaren; 1980s, '80s: jaren tachtig; only a round number of tens
    const n = value(match.numbers[0]);
    if (match.suffix === "") {
      return cardinal(n); // jaren '90: negentig
    }
    if (n % 10n !== 0n || (match.suffix === "s" && n % 100n === 0n)) {
      return undefined;
    }
    if (match.suffix === "s") {
      return `jaren ${cardinal(n % 100n)}`;
    }
    return (n < 100n ? cardinal(n) : year(n)) + "er";
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is "de 2-0"
    // The word before the range is before(2): before(1) is its first number
    const previous = match.context.before(2);
    // 2-2-gelijkspel, 3-1-overwinning: a word of sport after a hyphen
    const sportNoun = match.context.anyWord(COMPOUND, (word) => {
      const hyphen = word.lastIndexOf("-");
      const rest = hyphen === -1 ? "" : toLower(str(word.slice(hyphen + 1)));
      return rest !== "" && SPORT_WORDS.some((stem) => rest.startsWith(stem));
    });
    // 10-20 jaar, 10-18 februari, jaren 80-90: a span of time, even in a text of sport
    const unit = toLower(match.context.after(2));
    const time = previous === "jaren" || TIME_NOUNS.has(unit) || (MONTHS as readonly string[]).includes(unit);
    const small = from.integer.length <= 2 && to.integer.length <= 2 && !time;
    const score =
      isScore(match, SPORT_WORDS) ||
      (small && (mentions(match.context, SPORT_WORDS) || sportNoun || cued(from, to, previous, unit)));
    return score ? this.joiners().score : this.joiners().range;
  }

  // An amount with its scale: drie miljoen, één komma vijf miljard
  #scaled(number: Numeral, match: Match): string {
    return `${this.readNumber(number, match)} ${SCALES[match.scale].many}`;
  }
}

// 9.30 tot 10.00 uur, 19.00-21.00 uur: a clock time followed by a range to a time in hours
function rangeToTime(match: Match): boolean {
  const words = firstWords(match.context.tail(), 3);
  const i = words.length > 0 && str(words[0]) === "tot" ? 1 : 0;
  if (i + 1 >= words.length) {
    return false;
  }
  let end = words[i];
  if (i === 0 && end[0] !== "-") {
    return false;
  }
  end = end.slice(i === 0 ? 1 : 0);
  const dot = end.indexOf(".");
  const clock =
    dot > 0 &&
    end.length - dot === 3 &&
    end.slice(0, dot).every((c) => isDigit(c)) &&
    end.slice(dot + 1).every((c) => isDigit(c));
  return clock && str(stripped(words[i + 1])) === "uur";
}

let instance: Dutch | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Dutch());
}
