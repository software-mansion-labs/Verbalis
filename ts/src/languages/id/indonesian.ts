import {
  CoordinatePattern,
  DatePattern,
  Pattern,
  PhonePattern,
  PrefixedMoneyPattern,
  PrimePattern,
  RomanPattern,
  SignPattern,
  SuffixPattern,
} from "../../numbers/patterns.ts";
import { keysOf, primeFormat, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import { Kind, match, numeral, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeValue,
  digitsAt,
  fitsClock,
  fractionOf,
  isScore,
  isSpokenDigits,
  isYearValue,
  mentions,
  namedFraction,
  parseValue,
  romanRole,
  RomanRole,
  romanValue,
  toDigits,
  value,
} from "../../numbers/scanning.ts";
import { digitsEnd, isClearAfter, isClearBefore, isDigitAfter, join } from "../../text/scan.ts";
import { str, toLower, type Text } from "../../text/strings.ts";
import { isAlnum, isDigit, isLower, toUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  COMPASS,
  CURRENCIES,
  CURRENCY_WORDS,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  FRACTIONS,
  JOINERS,
  LARGE_SCALES,
  MONTHS,
  NOTATION,
  ONES,
  ORDINAL_SUFFIXES,
  PHONE_FORMATS,
  RANGE_WORDS,
  ROMAN_CUES,
  SCALES,
  SPACED_HYPHEN_WORDS,
  SPAN_NOUNS,
  SPORT_WORDS,
  SYMBOLS,
  TERMS,
  TIME_WORDS,
  TIME_ZONES,
  UNITS,
  WEEKDAYS,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// Words apart, with "se-" for one ten, hundred, and thousand: sebelas, seratus dua puluh satu, seribu, but satu juta
function cardinal(n: bigint): string {
  const rest = (r: bigint): string => (r ? ` ${cardinal(r)}` : "");
  if (n < 10n) {
    return ONES[Number(n)];
  }
  if (n < 20n) {
    return n === 10n ? "sepuluh" : n === 11n ? "sebelas" : `${ONES[Number(n - 10n)]} belas`;
  }
  if (n < 100n) {
    return `${ONES[Number(n / 10n)]} puluh` + rest(n % 10n);
  }
  if (n < 1000n) {
    return (n < 200n ? "seratus" : `${cardinal(n / 100n)} ratus`) + rest(n % 100n);
  }
  if (n < 1000000n) {
    return (n < 2000n ? "seribu" : `${cardinal(n / 1000n)} ribu`) + rest(n % 1000n);
  }
  for (const [scale, name] of LARGE_SCALES) {
    if (n >= scale) {
      return `${cardinal(n / scale)} ${name}` + rest(n % scale);
    }
  }
  return "";
}

// pertama, kedua, kesebelas, kedua puluh satu, keseratus
function ordinal(n: bigint): string {
  return n === 1n ? "pertama" : `ke${cardinal(n)}`;
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// Whether a word is a clock time written with a dot or a colon: 19.00, 08:30
function isClock(word: string): boolean {
  const chars = [...word];
  const mark = chars.findIndex((c) => c === "." || c === ":");
  return (
    mark > 0 &&
    mark <= 2 &&
    chars.length - mark === 3 &&
    chars.slice(0, mark).every((c) => isDigit(c)) &&
    chars.slice(mark + 1).every((c) => isDigit(c))
  );
}

// ke-21, ke-III: an ordinal written as "ke-" and digits or a Roman numeral. Its number holds the value.
class KeOrdinalPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const ke = str(text, position, position + 3);
    if (!isClearBefore(text, position) || (ke !== "ke-" && ke !== "Ke-")) {
      return undefined;
    }
    const start = position + 3;
    let end = digitsEnd(text, start);
    let number = digitsAt(text, start);
    if (end === start) {
      while (end < text.length && "IVXLCDM".includes(text[end])) {
        end++;
      }
      const n = romanValue(str(text, start, end));
      if (n === undefined) {
        return undefined;
      }
      number = numeral({ span: { begin: start, end }, integer: toDigits(n) });
    }
    // Not ke-1.000 nor ke-2,5
    if (end === start || !isClearAfter(text, end) || isDigitAfter(text, end, ".,")) {
      return undefined;
    }
    return match({ kind: Kind.ORDINAL, span: { begin: position, end }, numbers: [number] });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Indonesian extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new CoordinatePattern(keysOf(COMPASS)));
    this.addPattern(new PrefixedMoneyPattern(NOTATION, CURRENCY_WORDS));
    this.addPattern(new SignPattern(CURRENCY_WORDS)); // -Rp 50.000
    this.addPattern(new KeOrdinalPattern());
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new RomanPattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 700,000 Yuan, $3,300: a comma before three digits groups thousands, as English writes them, before 000 or in a
    // foreign currency
    const foreign = match.kind === Kind.MONEY && CURRENCIES[match.unit] !== "rupiah";
    if (
      number.decimalMark === "," &&
      number.fraction.length === 3 &&
      number.integer !== "" &&
      number.integer.length <= 3 &&
      (number.fraction === "000" || foreign)
    ) {
      return cardinal(value(number) * 1000n + (parseValue(number.fraction) as bigint));
    }
    // 3,5: tiga koma lima; decimals digit by digit: 1,25: satu koma dua lima; 43,00: empat puluh tiga
    if (number.fraction !== "" && number.fraction !== "00") {
      return (number.integer === "" ? "nol" : cardinal(value(number))) + ` koma ${digits(number.fraction)}`;
    }
    // 0.242: no group follows a lone 0, so its dot is a decimal point (nol koma dua empat dua)
    if (number.grouped && number.integer.length === 4 && number.integer[0] === "0") {
      return `nol koma ${digits(number.integer.slice(1))}`;
    }
    // A long number is a code (NIK 3201234567), unless it is an amount: 1500000 rupiah
    const n = parseValue(number.integer);
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    if (n === undefined || (isSpokenDigits(number, 6) && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    return cardinal(n);
  }

  protected override readCodeLetters(letters: string): string {
    // Galaxy A50s: the s of a model, said as its letter
    return letters === "s" ? "es" : letters;
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 17/8/1945: tujuh belas Agustus seribu sembilan ratus empat puluh lima
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 4) {
      // 21/11-18/12: dua puluh satu November sampai delapan belas Desember
      return (
        `${cardinal(day)} ${MONTHS[Number(month) - 1]}` +
        this.joiners().range +
        `${cardinal(value(numbers[2]))} ${MONTHS[Number(value(numbers[3])) - 1]}`
      );
    }
    if (numbers.length === 2 && match.separator === "/") {
      // 23/09, without a year (see DatePattern)
      return `${cardinal(day)} ${MONTHS[Number(month) - 1]}`;
    }
    if (numbers.length < 3 || day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    return `${cardinal(day)} ${MONTHS[Number(month) - 1]} ${cardinal(value(numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // Sabtu (18/11), Rabu siang (11/10): a day and a month in parentheses, or after a day of the week
    const context = match.context;
    const head = context.head();
    const parenthesized = head[head.length - 1] === "(" && context.tail()[0] === ")";
    const weekday = WEEKDAYS.has(context.before()) || WEEKDAYS.has(context.before(2));
    if (match.numbers.length === 2 && (parenthesized || weekday) && a >= 1n && a <= 31n && b >= 1n && b <= 12n) {
      return `${cardinal(a)} ${MONTHS[Number(b) - 1]}`;
    }
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return named;
    }
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    // UU Nomor 12/2011: a law's number and its year
    if (first.length <= 3 && second.length === 4 && isYearValue(b, 1900n, 2100n)) {
      return `${cardinal(a)} tahun ${cardinal(b)}`;
    }
    // Seasons: 2023/2024, 2023/24 read as two years
    if (
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n))
    ) {
      return `${cardinal(a)} ${cardinal(b)}`;
    }
    // 2/3: dua pertiga, 1/5: seperlima; 7/12: tujuh per dua belas
    if (a < b && b <= 10n) {
      return (a === 1n ? "se" : `${cardinal(a)} `) + `per${cardinal(b)}`;
    }
    return `${cardinal(a)} per ${cardinal(b)}`;
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3) {
      return undefined;
    }
    // 14.30 only after pukul, before WIB, or in a span of such times: otherwise a number (14.300 is grouped)
    const context = match.context;
    // s.d. reads sampai dengan, two words: 08.30 s.d. 12.30 WIB
    const spelledBefore = context.before() === "dengan" && context.before(2) === "sampai";
    const spelledAfter = toLower(context.after()) === "sampai" && toLower(context.after(2)) === "dengan";
    const cued =
      TIME_WORDS.has(context.before()) ||
      TIME_ZONES.has(toLower(context.after())) ||
      (RANGE_WORDS.has(context.before()) && isClock(context.before(2))) ||
      (spelledBefore && isClock(context.before(3))) ||
      ((RANGE_WORDS.has(toLower(context.after())) || spelledAfter) &&
        TIME_ZONES.has(toLower(context.after(spelledAfter ? 4 : 3))));
    if (match.numbers.length === 2 && (!fitsClock(match) || (match.separator === "." && !cued))) {
      return undefined;
    }
    // pukul delapan tiga puluh, pukul sembilan belas, pukul tujuh nol lima
    let words = cardinal(value(match.numbers[0]));
    const minutes = match.numbers.length === 2 ? value(match.numbers[1]) : 0n;
    if (minutes > 0n) {
      words += minutes < 10n ? ` nol ${cardinal(minutes)}` : ` ${cardinal(minutes)}`;
    }
    return words;
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 7°27'30" LS: tujuh derajat dua puluh tujuh menit tiga puluh detik Lintang Selatan
    const parts = [" derajat", " menit", " detik"];
    const words = match.numbers.map(
      (number, i) => (number.fraction === "" ? cardinal(value(number)) : this.readNumber(number, match)) + parts[i],
    );
    if (match.suffix !== "") {
      words.push(COMPASS[match.suffix]);
    }
    return join(words);
  }

  protected override readCode(match: Match): string {
    // sahabat2: a word written twice (sahabat-sahabat)
    const chars = [...match.text];
    if (chars.length > 2 && chars[chars.length - 1] === "2" && chars.slice(0, -1).every((c) => isLower(c))) {
      const word = chars.slice(0, -1).join("");
      return `${word}-${word}`;
    }
    // 30 September-7 Oktober: the hyphen after a month is a span of days
    const hyphen = match.text.indexOf("-");
    const day = hyphen === -1 ? undefined : codeValue(match.text.slice(hyphen + 1), 2);
    if (day !== undefined && (MONTHS as readonly string[]).includes(match.text.slice(0, hyphen))) {
      return match.text.slice(0, hyphen) + this.joiners().range + cardinal(day);
    }
    return super.readCode(match);
  }

  protected override readOrdinal(match: Match): string | undefined {
    // ke-21: kedua puluh satu; Ke-3: Ketiga
    const words = ordinal(value(match.numbers[0]));
    return match.text.startsWith("K") ? toUpper(words[0]) + words.slice(1) : words;
  }

  protected override readDecade(match: Match): string | undefined {
    // 1990-an: seribu sembilan ratus sembilan puluhan; 30-an: tiga puluhan; only a round number of tens
    // An English s after a year (1840s) or with an apostrophe ('80s, 70's): Axon 10s and cotton combed 30s are not
    const n = value(match.numbers[0]);
    const english = match.suffix === "s" && n < 1000n && !/['’]/.test(match.text);
    if (n % 10n !== 0n || n === 0n || english) {
      return undefined;
    }
    return `${cardinal(n)}an`;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    if (role === undefined) {
      // Jalan Palapa XI, PTPN VII, tahap I hingga III: a numeral of I, V, and X is a number; a lone I only before a
      // word in lower case (posko I ditempatkan), not as an initial (AKP I Made, berinisial M dan I, 28)
      const tail = match.context.tail();
      let next = 0;
      while (next < tail.length && tail[next] === " ") next++;
      const text = match.text;
      const lone = text === "I" && next > 0 && next < tail.length && isLower(tail[next]);
      const plain = text.length > 1 && /^[IVX]+$/.test(text);
      return plain || lone ? cardinal(n) : undefined;
    }
    if (role === RomanRole.NAME) {
      // Elizabeth Kedua, Perang Dunia Kedua
      const words = ordinal(n);
      return toUpper(words[0]) + words.slice(1);
    }
    // abad XXI: abad kedua puluh satu; bab III: bab tiga
    return match.context.before() === "abad" ? ordinal(n) : cardinal(n);
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // Rp 10.000: sepuluh ribu rupiah; Rp 1,5 triliun: satu koma lima triliun rupiah
    let words = this.readNumber(number, match);
    if (match.scale !== "") {
      words += ` ${SCALES[match.scale]}`;
    }
    return `${words} ${CURRENCIES[match.unit]}`;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} ${SCALES[match.scale]}`;
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} persen`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    // 1 4x slot: a code after a number, not "kali"
    const previous = match.context.before();
    if (match.unit === "x" && previous !== "" && [...previous].every((c) => isDigit(c))) {
      return undefined;
    }
    return `${this.readNumber(number, match)} ${UNITS[match.unit]}`;
  }

  protected override readJoiner(match: Match): string | undefined {
    // covid -19, menit ke -32: a hyphen set apart from its word, said as nothing (covid sembilan belas, ke tiga puluh
    // dua)
    if (match.kind === Kind.SIGN && SPACED_HYPHEN_WORDS.has(match.context.before())) {
      return "";
    }
    // Rp 10.000-20.000: the range of an amount, read with its currency, as $10-20
    if (match.kind === Kind.RANGE || match.kind === Kind.DIFFERENCE) {
      let head = match.context.head();
      let end = head.length;
      while (end > 0 && "0123456789.,".includes(head[end - 1])) {
        end--;
      }
      head = head.slice(0, end > 0 && head[end - 1] === " " ? end - 1 : end);
      for (const currency of CURRENCY_WORDS) {
        const begin = head.length - [...currency].length;
        if (begin >= 0 && str(head, begin) === currency && (begin === 0 || !isAlnum(head[begin - 1]))) {
          return undefined;
        }
      }
    }
    return super.readJoiner(match);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // A pair of goals in a text of sport is a score, as is "skor 2-1"; but 2-3 hari, 10-12 Oktober, 50-60% is a span
    // The word before the range is before(2): before(1) is its first number
    // What follows the second number, glued (15km, 60%) or as the next word (15 km, 12 Oktober)
    const second = match.context.after();
    const glued = [...second].findIndex((c) => !"0123456789".includes(c));
    const unit = glued !== -1 ? [...second].slice(glued).join("") : match.context.after(2);
    const span =
      SPAN_NOUNS.has(toLower(unit)) ||
      unit === "%" ||
      Object.hasOwn(UNITS, unit) ||
      (MONTHS as readonly string[]).includes(unit);
    const small = match.kind === Kind.RANGE && from.integer.length <= 2 && to.integer.length <= 2 && !span;
    // Amounts (50-60 persen) are never scores
    const score =
      (match.kind === Kind.RANGE && isScore(match, SPORT_WORDS)) ||
      (small && (mentions(match.context, SPORT_WORDS) || match.context.before(2) === "skor"));
    return score ? this.joiners().score : this.joiners().range;
  }
}

let instance: Indonesian | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Indonesian());
}
