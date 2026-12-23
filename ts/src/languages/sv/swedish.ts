import {
  DatePattern,
  Pattern,
  PhonePattern,
  PrimePattern,
  RomanPattern,
  SuffixPattern,
} from "../../numbers/patterns.ts";
import { primeFormat, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import { Kind, match as matchOf, numeral, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeParts,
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
  romanValue,
  value,
} from "../../numbers/scanning.ts";
import { stripped, lastWords, type Context } from "../../text/context.ts";
import { digitsEnd, isClearAfter, isClearBefore, isDigitAfter, join, keysAt, skipSpace } from "../../text/scan.ts";
import { size, startsWith, str, toLower, type Text } from "../../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLower, isSpace, isUpper } from "../../text/unicode.ts";
import type { Forms } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  AFTER_SCORES,
  BASKET,
  BOOKS,
  CENTS,
  COLON_SUFFIXES,
  COPULAS,
  CURRENCIES,
  DATE_FORMAT,
  DATE_PREPOSITIONS,
  DATE_WORDS,
  FRACTIONS,
  JOINERS,
  KRONOR,
  KRONOR_WORDS,
  MONTH_WORDS,
  MONTHS,
  NEUTER,
  NOT_NOUNS,
  NOTATION,
  NUMBERED,
  ONES,
  ORDINAL_ONES,
  ORDINAL_SUFFIXES,
  PHONE_FORMATS,
  ROMAN_CUES,
  QUEENS,
  SCALES,
  SCORE_VERBS,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  TIME_WORDS,
  UNITS,
  YEAR_WORDS,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// Svenska skrivregler: one word below a million (tvåtusenfemhundra), miljon and miljard as nouns after it
// (två miljoner trehundratusen). The count of a million is en, as before any common noun (en miljon). A hundred or
// a thousand with more after it counts ett (etthundrafemtio, ettusentvåhundra), alone it doesn't (hundra, tusen).
function cardinal(n: bigint): string {
  if (n < 20n) {
    return ONES[Number(n)];
  }
  if (n < 100n) {
    return TENS[Number(n / 10n)] + (n % 10n ? ONES[Number(n % 10n)] : "");
  }
  if (n < 1000n) {
    return (
      (n < 200n ? "" : cardinal(n / 100n)) +
      (n > 100n && n < 200n ? "etthundra" : "hundra") +
      (n % 100n ? cardinal(n % 100n) : "")
    );
  }
  if (n < 1000000n) {
    return (
      (n < 2000n ? "" : cardinal(n / 1000n)) +
      (n > 1000n && n < 2000n ? "ettusen" : "tusen") +
      (n % 1000n ? cardinal(n % 1000n) : "")
    );
  }
  for (const [scale, one, many] of [
    [1000000000000000000n, "triljon", "triljoner"],
    [1000000000000000n, "biljard", "biljarder"],
    [1000000000000n, "biljon", "biljoner"],
    [1000000000n, "miljard", "miljarder"],
    [1000000n, "miljon", "miljoner"],
  ] as const) {
    if (n >= scale) {
      const count = n / scale;
      const r = n % scale;
      const words = count === 1n ? `en ${one}` : `${cardinal(count)} ${many}`;
      return words + (r ? ` ${cardinal(r)}` : "");
    }
  }
  return "";
}

// A count before a noun: en krona, ett kilo, två kronor
function counted(words: string, noun: string): string {
  if (words !== "ett") {
    return words;
  }
  return NEUTER.has(noun) ? "ett" : "en";
}

// 1100-1999 in hundreds (nittonhundraåttiofem); later years read like cardinals (tvåtusentjugofyra)
function year(n: bigint): string {
  if (n >= 1100n && n <= 1999n) {
    return `${cardinal(n / 100n)}hundra` + (n % 100n ? cardinal(n % 100n) : "");
  }
  return cardinal(n);
}

// första, tredje, tjugonde, tjugoförsta, hundrade, tusende, miljonte
function ordinal(n: bigint): string {
  const words = cardinal(n);
  const r = Number(n % 100n < 20n ? n % 100n : n % 10n);
  if (n < 20n || r > 0) {
    return words.slice(0, words.length - ONES[r].length) + ORDINAL_ONES[r];
  }
  if (words.endsWith("o")) {
    return `${words}nde`; // tjugonde
  }
  return words + (words.endsWith("on") || words.endsWith("rd") ? "te" : "de"); // hundrade, tusende, miljonte
}

// The parts of a whole: en tredjedel, tre fjärdedelar, en åttondel
function part(a: bigint, b: bigint): string {
  let name = ordinal(b);
  if (name.endsWith("onde")) {
    name = name.slice(0, -2);
  }
  const count = cardinal(a);
  return `${count === "ett" ? "en" : count} ${name}` + (a === 1n ? "del" : "delar");
}

// The name of a number, as of a bus line or a playing card: ettan, tvåan, femman, nian, tjugan
function named(n: bigint): string {
  let words = cardinal(n);
  if (words.endsWith("a") || words.endsWith("o")) {
    words = words.slice(0, -1);
  } else if (words.endsWith("m")) {
    words += "m";
  }
  return `${words}an`;
}

// Whether a number is a day of a month: den 17 maj, den 20 till den 30 april, den 17 och 19, 4-6 september
function isDay(context: Context): boolean {
  const next = context.after();
  // The range reads first: 4 till 6 september, or 4-6 september between scores
  const scored = size(next) > 1 && (next[0] === "-" || next[0] === "–") && isDigit(next[1]);
  const joined = (next === "till" || next === "och") && isDigit(context.after(2)[0]);
  if (MONTH_WORDS.has(toLower(context.after(scored ? 2 : joined ? 3 : 1)))) {
    return true;
  }
  // den 20, den 17 och 19, but not den 20 bästa, nor är den 9
  const afterDen =
    (context.before() === "den" && !COPULAS.has(context.before(2))) ||
    (context.before() === "och" && isDigit(context.before(2)[0]) && context.before(3) === "den");
  return afterDen && (next === "" || !isLower(next[0]) || next === "till" || next === "och" || next === "respektive");
}

// A clock time: 13.00, 9:30
function isClockEnd(text: string): boolean {
  const n = text.length;
  return (
    n >= 4 &&
    isDigit(text[n - 1]) &&
    isDigit(text[n - 2]) &&
    (text[n - 3] === "." || text[n - 3] === ":") &&
    isDigit(text[n - 4])
  );
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// --------------------
// ----- Patterns -----
// --------------------

// 2.13,81, 12.50,79: a race time, minutes and seconds with their hundredths. Its numbers are the minutes and the
// seconds, with the hundredths as their fraction.
class RaceTimePattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:")) {
      return undefined;
    }
    const dot = digitsEnd(text, position);
    if (dot === position || dot > position + 2 || dot + 1 >= text.length || text[dot] !== "." || text[dot + 1] > "5") {
      return undefined;
    }
    const comma = digitsEnd(text, dot + 1);
    if (comma !== dot + 3 || comma >= text.length || text[comma] !== ",") {
      return undefined;
    }
    const end = digitsEnd(text, comma + 1);
    if (end === comma + 1 || end > comma + 3 || !isClearAfter(text, end) || isDigitAfter(text, end, ".,:")) {
      return undefined;
    }
    const whole = digitsAt(text, dot + 1);
    const seconds = numeral({
      ...whole,
      span: { begin: whole.span.begin, end },
      fraction: str(text, comma + 1, end),
      decimalMark: ",",
    });
    return matchOf({
      kind: Kind.TIME,
      span: { begin: position, end },
      numbers: [digitsAt(text, position), seconds],
      separator: ".",
    });
  }
}

// 1.42.27: a race time in hours, minutes and seconds. Ordered with the versions it would otherwise be read as (3.8.10),
// so that readTime sees it first; one it leaves is read as a version.
class HoursPattern extends Pattern {
  constructor() {
    super(Kind.VERSION);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:") || digitsEnd(text, position) !== position + 1) {
      return undefined;
    }
    const numbers = [digitsAt(text, position)];
    let end = position + 1;
    for (let i = 0; i < 2; i++) {
      if (end + 3 > text.length || text[end] !== "." || text[end + 1] > "5" || digitsEnd(text, end + 1) !== end + 3) {
        return undefined;
      }
      numbers.push(digitsAt(text, end + 1));
      end += 3;
    }
    if (!isClearAfter(text, end) || isDigitAfter(text, end, ".,:")) {
      return undefined;
    }
    return matchOf({ kind: Kind.TIME, span: { begin: position, end }, numbers, separator: "." });
  }
}

// The kronor before a colon and the öre after it, as the fraction
function priceAt(text: Text, position: number, colon: number): Numeral {
  const whole = digitsAt(text, position);
  return numeral({
    ...whole,
    span: { begin: whole.span.begin, end: colon + 3 },
    fraction: str(text, colon + 1, colon + 3),
    decimalMark: ":",
  });
}

// 25:26 kronor, 1:44 kr: kronor and öre written with a colon. Its number holds the öre as its fraction.
class ColonPricePattern extends Pattern {
  constructor() {
    super(Kind.MONEY);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:")) {
      return undefined;
    }
    const colon = digitsEnd(text, position);
    if (colon === position || colon >= text.length || text[colon] !== ":" || digitsEnd(text, colon + 1) !== colon + 3) {
      return undefined;
    }
    const amounts = [priceAt(text, position, colon)];
    // 1:02–1:04 kronor: a range of prices, its hyphen already read as till
    let end = colon + 3;
    for (const joiner of ["-", "–", " till "]) {
      if (startsWith(text, end, joiner)) {
        const from = end + joiner.length;
        const to = digitsEnd(text, from);
        if (to > from && to < text.length && text[to] === ":" && digitsEnd(text, to + 1) === to + 3) {
          amounts.push(priceAt(text, from, to));
          end = to + 3;
        }
        break;
      }
    }
    const start = skipSpace(text, end);
    for (const currency of keysAt(text, start, KRONOR)) {
      if (start > end && isClearAfter(text, start + currency.length)) {
        return matchOf({
          kind: Kind.MONEY,
          span: { begin: position, end: start + currency.length },
          numbers: amounts,
          unit: currency,
        });
      }
    }
    return undefined;
  }
}

// --------------------
// ----- Language -----
// --------------------

class Swedish extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new RaceTimePattern());
    this.addPattern(new HoursPattern());
    this.addPattern(new ColonPricePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new SuffixPattern(Kind.COMPOUND, COLON_SUFFIXES));
    this.addPattern(new RomanPattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 1:02 in 1:02–1:04 kronor: en krona och två öre
    if (number.decimalMark === ":" && number.fraction !== "") {
      const kronor = value(number);
      const ore = parseValue(number.fraction) ?? 0n;
      const words = counted(cardinal(kronor), "krona") + (kronor === 1n ? " krona" : " kronor");
      return ore ? `${words} och ${cardinal(ore)} öre` : words;
    }
    // 3,5: tre komma fem; 1,25: ett komma tjugofem; 1,05 and longer decimals digit by digit
    if (number.fraction !== "") {
      const head = number.integer === "" ? "noll" : cardinal(value(number));
      const fraction = number.fraction;
      const whole = fraction.length <= 2 && fraction[0] !== "0";
      return `${head} komma ` + (whole ? cardinal(parseValue(fraction) ?? 0n) : digits(fraction));
    }

    // A long number is a code (postnummer 11122, orgnr 5560000000), unless it is an amount: 18880 kronor
    const n = parseValue(number.integer);
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    if (n === undefined || (isSpokenDigits(number, 5) && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    // år 1985, 1985 var: a year; 1500 kronor: an amount
    if (number.integer.length === 4 && !number.grouped && !amount) {
      return year(n);
    }
    return cardinal(n);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override readPlain(match: Match): string | undefined {
    const number = match.numbers[0];
    const context = match.context;
    const n = value(number);
    const whole = number.fraction === "" && number.integer.length <= 2 && number.integer[0] !== "0";
    if (whole && n >= 1n && n <= 31n && isDay(context)) {
      return ordinal(n);
    }
    // 1177, the health care line: elva sjuttiosju (but år 1177)
    if (number.integer === "1177" && context.before() !== "år") {
      return "elva sjuttiosju";
    }
    // STOCKHOLM 20230127: den tjugosjunde januari tvåtusentjugotre
    if (number.integer.length === 8 && !number.grouped) {
      const y = n / 10000n;
      const m = (n / 100n) % 100n;
      const d = n % 100n;
      if (y >= 1900n && y <= 2099n && m >= 1n && m <= 12n && d >= 1n && d <= 31n) {
        return `den ${ordinal(d)} ${MONTHS[Number(m) - 1]} ${year(y)}`;
      }
    }
    // ringde 112: ett ett två; but ringde 10 gånger counts
    const countedWord = context.after();
    if (
      context.before().startsWith("ring") &&
      !(countedWord !== "" && isLower(String.fromCodePoint(countedWord.codePointAt(0)!)))
    ) {
      return digits(number.integer);
    }
    // 1 Tessalonikerbrevet: första
    const book = context.after();
    if (n >= 1n && n <= 5n && BOOKS.some((b) => book.endsWith(b))) {
      return ordinal(n);
    }
    // till minst 03, klockan 06, klockan 21 och 06: an hour
    const hour =
      context.before() === "minst" ||
      context.before() === "till" ||
      context.before() === "klockan" ||
      (context.before() === "och" && context.before(3) === "klockan");
    if (number.integer.length === 2 && number.integer[0] === "0" && number.fraction === "" && hour) {
      return cardinal(n);
    }
    // 1 hund, 1 procent: en; 1 år: ett. Not after a name or a noun which it numbers (Polestar 1, division 1)
    const next = context.after();
    const head = lastWords(context.head(), 1);
    const previous = head.length > 0 ? head[head.length - 1] : [];
    const written = context.head();
    const counts =
      previous.length === 0 ||
      (isSpace(written[written.length - 1]) && isLower(previous[0]) && !NUMBERED.has(str(previous)));
    if (
      number.integer === "1" &&
      number.fraction === "" &&
      counts &&
      next !== "" &&
      isLower(next[0]) &&
      !NOT_NOUNS.has(next)
    ) {
      return counted("ett", next);
    }
    return this.readNumber(number, match);
  }

  protected override readCode(match: Match): string {
    // 1 januari–14 augusti: a range of dates, not a code
    const parts = codeParts(match.text);
    if (
      parts.length === 3 &&
      MONTH_WORDS.has(toLower(parts[0])) &&
      isDigit(parts[2][0]) &&
      MONTH_WORDS.has(toLower(match.context.after()))
    ) {
      const day = parseValue(parts[2]) ?? 0n;
      if (day >= 1n && day <= 31n) {
        return parts[0] + this.joiners().range + ordinal(day);
      }
    }
    return super.readCode(match);
  }

  protected override readJoiner(match: Match): string | undefined {
    const context = match.context;
    // covid -19, våren -23, Cheva -37: a year or a model, not a negative number
    const words = lastWords(context.head(), 1);
    const name = words.length > 0 ? stripped(words[words.length - 1]) : [];
    const named = name.length > 0 && isUpper(name[0]) && size(context.after()) === 2;
    // but a temperature is below zero: I januari -15 grader, Stockholm -10 °C
    const tail = context.tail();
    let end = digitsEnd(tail, 0);
    if (end + 1 < tail.length && (tail[end] === "," || tail[end] === ".") && isDigit(tail[end + 1])) {
      end = digitsEnd(tail, end + 1);
    }
    end = skipSpace(tail, end);
    const after = str(tail.slice(end));
    const temperature = tail[end] === "°" || after.startsWith("grader") || after.startsWith("minusgrader");
    if (match.kind === Kind.SIGN && (YEAR_WORDS.has(context.before()) || named) && !temperature) {
      return "";
    }
    // 25:26 kronor: kronor and öre, read as money
    const priced =
      KRONOR_WORDS.has(context.after(2)) || (context.after(2) === "till" && KRONOR_WORDS.has(context.after(4)));
    if (match.kind === Kind.SCORE && priced) {
      return undefined;
    }
    return super.readJoiner(match);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 17/5 2024, 2024-05-17: den sjuttonde maj tvåtusentjugofyra
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 4) {
      // 21/11-18/12: tjugoförsta november till artonde december
      return (
        `${ordinal(day)} ${MONTHS[Number(month) - 1]}` +
        this.joiners().range +
        `${ordinal(value(numbers[2]))} ${MONTHS[Number(value(numbers[3])) - 1]}`
      );
    }
    const yearless = numbers.length === 2 && match.separator === "/"; // 23/09, without a year (see DatePattern)
    if ((numbers.length < 3 && !yearless) || day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    const words = (match.context.before() === "den" ? "" : "den ") + `${ordinal(day)} ${MONTHS[Number(month) - 1]}`;
    return yearless ? words : `${words} ${year(value(numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    // 30 000-40 000: the groups of a number, not a phone number
    const head = match.context.head();
    if (head.length >= 2 && isSpace(head[head.length - 1]) && isDigit(head[head.length - 2])) {
      return undefined;
    }
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // på 1/2, till och med 17/2: a date after a preposition, before punctuation, even where it could be a half
    const tail = match.context.tail();
    const closed =
      tail.length === 0 ||
      (!isAlnum(tail[0]) && tail[0] !== " ") ||
      (tail.length > 1 && tail[0] === " " && !isLower(tail[1]));
    const dayAndMonth = match.numbers.length === 2 && a !== b && a >= 1n && a <= 31n && b >= 1n && b <= 12n;
    // med only as till och med: En ökning med 1/2. is a half
    const preposition = match.context.before();
    const dated = DATE_PREPOSITIONS.has(preposition) && (preposition !== "med" || match.context.before(2) === "och");
    if (dayAndMonth && closed && dated) {
      return `den ${ordinal(a)} ${MONTHS[Number(b) - 1]}`;
    }
    const words = namedFraction(FRACTIONS, match);
    if (words !== undefined) {
      return words;
    }

    // DN 28/3, den 13/9, (25/1): a day and its month; but LT 8/8 reads as written, and so does Karl XII, 2/3
    const head = lastWords(match.context.head(), 2);
    const previous = head.length > 0 ? str(stripped(head[head.length - 1])) : "";
    const paper = size(previous) >= 2 && [...previous].every((c) => isUpper(c)) && romanValue(previous) === undefined;
    // A date in parentheses after a name or a title: "Så mycket bättre" (21/10), but radio (6/4) reads as written
    const written = match.context.head();
    let opened = written.length > 0 && written[written.length - 1] === "(";
    if (opened && head.length >= 2) {
      const raw = head[head.length - 2];
      const word = stripped(raw);
      opened = word.length === 0 || !isLower(word[0]) || raw[raw.length - 1] === '"' || raw[raw.length - 1] === "”";
    }
    const cued = paper || opened || DATE_WORDS.has(match.context.before());
    // LT 12/12: den tolfte december
    if (match.numbers.length === 2 && paper && a === b && b >= 1n && b <= 12n) {
      return `den ${ordinal(a)} ${MONTHS[Number(b) - 1]}`;
    }
    if (match.numbers.length === 2 && cued && a !== b && a >= 1n && a <= 31n && b >= 1n && b <= 12n) {
      return (match.context.before() === "den" ? "" : "den ") + `${ordinal(a)} ${MONTHS[Number(b) - 1]}`;
    }
    // ledare 3/9, radio (6/4): with no word to cue it, a date alone before punctuation reads with den; but a half, a
    // third or a quarter is a fraction: 3/4, Han åt 1/4.
    const simple = a < b && b <= 4n;
    if (
      match.numbers.length === 2 &&
      closed &&
      !paper &&
      !simple &&
      match.context.before() !== "och" &&
      a !== b &&
      a >= 1n &&
      a <= 31n &&
      b >= 1n &&
      b <= 12n
    ) {
      return `den ${ordinal(a)} ${MONTHS[Number(b) - 1]}`;
    }

    // Seasons: 2023/24, 2011/2012 read as two years with till, 23/24 as two numbers; 50/50 as femtio-femtio
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years) {
      return `${year(a)} till ` + (second.length === 2 ? cardinal(b) : year(b));
    }
    if (first.length === 2 && second.length === 2 && (b === a + 1n || a === b)) {
      return cardinal(a) + (a === b ? "-" : " ") + cardinal(b);
    }

    // 2/3: två tredjedelar, 1/5: en femtedel; 24/7 and the like: tjugofyra delat med sju
    if (a < b && b <= 20n && a > 0n) {
      return part(a, b);
    }
    return `${cardinal(a)} delat med ${cardinal(b)}`;
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3) {
      return this.#hours(match);
    }
    // 2.13,81: två minuter och tretton komma åttioett sekunder
    const seconds = match.numbers[match.numbers.length - 1];
    if (seconds.fraction !== "") {
      return this.#minutes(match.numbers[0], seconds, match);
    }
    // 25:26 kronor: kronor and öre, read as money
    const next = match.context.after();
    const priced = KRONOR_WORDS.has(next) || (next === "till" && KRONOR_WORDS.has(match.context.after(3)));
    if (match.separator === ":" && priced) {
      return undefined;
    }
    // 14.30 only after klockan, vid, till and the like, or before till and another time (13.00-17.30, whose hyphen
    // reads till first): otherwise a number (14.300 is grouped)
    const cued =
      TIME_WORDS.has(match.context.before()) ||
      (match.context.after() === "till" && isClockEnd(match.context.after(2)));
    const dot = match.separator === ".";
    // 4.21 efter täten: fyra och tjugoett, minutes and seconds behind
    if (
      dot &&
      !cued &&
      match.numbers.length === 2 &&
      (next === "efter" || next === "före" || next === "bakom") &&
      match.numbers[1].integer[0] < "6"
    ) {
      return `${cardinal(value(match.numbers[0]))} och ${cardinal(value(match.numbers[1]))}`;
    }
    // mål 18.59, 1.53 in i förlängningen, 7.56 per match: minutes and seconds of play in a text of sport
    const played =
      match.numbers.length === 2 &&
      match.numbers[0].integer[0] !== "0" &&
      match.numbers[1].integer !== "00" &&
      match.numbers[1].integer[0] < "6";
    if (dot && !cued && played && mentions(match.context, SPORT_WORDS)) {
      return this.#minutes(match.numbers[0], match.numbers[1], match);
    }
    // börjar 13.45: a clock time, with two digits for the hour
    const clock = dot && match.numbers.length === 2 && match.numbers[0].integer.length === 2;
    if (match.numbers.length === 2 && (!fitsClock(match) || (dot && match.suffix === "" && !cued && !clock))) {
      return undefined;
    }
    // vid klockan fjorton och trettio, nio och fem, tjugo; but vid fjorton trettio-tiden, nio noll fem-tiden, and
    // klockan tio till tolv och trettio
    const tail = match.context.tail();
    const around = match.suffix !== "" || (tail.length > 1 && tail[0] === "-" && isAlpha(tail[1]));
    const before = match.context.before();
    const said = before === "klockan" || before === "till" || before === "och";
    let words = (dot && !around && !said ? "klockan " : "") + cardinal(value(match.numbers[0]));
    if (match.numbers.length === 2) {
      const minutes = value(match.numbers[1]);
      if (minutes > 0n) {
        words += (!around ? " och " : minutes < 10n ? " noll " : " ") + cardinal(minutes);
      }
    }
    return words;
  }

  protected override readOrdinal(match: Match): string | undefined {
    return ordinal(value(match.numbers[0]));
  }

  protected override readCompound(match: Match): string | undefined {
    // 30-åring: trettioåring; 1990-talet: nittonhundranittiotalet; but 5G-nätet keeps its hyphen
    const number = match.numbers[0];
    if (match.suffix === ":s") {
      return `${cardinal(value(number))}s`; // Teater 23:s: tjugotres
    }
    if (match.suffix.startsWith(":")) {
      return named(value(number)) + match.suffix.slice(3); // 21:an, 21:ans: tjugoettan, tjugoettans
    }
    const words =
      number.fraction !== ""
        ? this.readNumber(number, match)
        : match.suffix.startsWith("tal")
          ? year(value(number))
          : cardinal(value(number));
    if (!isLower(match.suffix[0])) {
      return `${words}-${match.suffix}`;
    }
    // 21-tiden: tjugoettiden, never three of a letter in a row
    const tripled = words.length >= 2 && words.endsWith(match.suffix[0].repeat(2));
    return words + match.suffix.slice(tripled ? 1 : 0);
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    if (role === undefined) {
      // ÖSS II, SC Freiburg II, Helldivers II: a second team or a sequel after its name
      const words = lastWords(match.context.head(), 1);
      const previous = words.length > 0 ? stripped(words[words.length - 1]) : [];
      if ((match.text === "II" || match.text === "III") && previous.length > 0 && isUpper(previous[0])) {
        return cardinal(n);
      }
      return undefined;
    }
    switch (role) {
      case RomanRole.NAME: {
        // Karl den tolfte; a king's first and second end in e: Gustav den andre, Kristina den första
        let words = ordinal(n);
        if (!QUEENS.has(match.context.before()) && (words.endsWith("första") || words.endsWith("andra"))) {
          words = words.slice(0, -1) + "e";
        }
        return `den ${words}`;
      }
      case RomanRole.AFTER:
        return ordinal(n);
      default:
        return cardinal(n); // kapitel tre
    }
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // 249,50 kr: tvåhundrafyrtionio kronor och femtio öre; 0,50 kr: femtio öre; 2,5 miljoner kronor: två komma fem
    // miljoner kronor
    const noun = CURRENCIES[match.unit];
    if (match.scale !== "") {
      return `${this.#scaled(number, match)} ${noun.many}`;
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const cent = CENTS.get(noun.many);
    if (amount.fraction.length !== 2 || cent === undefined) {
      return this.#withNoun(number, match, noun); // 2,5 MSEK: två komma fem miljoner kronor
    }
    const cents = parseValue(amount.fraction) ?? 0n;
    if (value(amount) === 0n) {
      return `${cardinal(cents)} ${cent}`;
    }
    const words = this.#withNoun({ ...amount, fraction: "" }, match, noun);
    if (!cents) {
      return words;
    }
    return `${words} och ${cardinal(cents)} ${cent}`;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return this.#scaled(number, match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${counted(this.readNumber(number, match), "procent")} procent`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    return this.#withNoun(number, match, UNITS[match.unit]);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // till 17.05-18.00: a range of clock times, never a score
    if (isClockEnd(str(match.context.head()))) {
      return this.joiners().range;
    }
    // (753372-176800): two codes read digit by digit, joined by a hyphen, not a range
    if (from.integer.length >= 5 && to.integer.length >= 5 && isSpokenDigits(from, 5) && isSpokenDigits(to, 5)) {
      return " bindestreck ";
    }
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is one before a hyphen
    // and a noun: 5-0-segern
    const next = match.context.after();
    const dash = next.search(/[-–]/);
    const compound = dash >= 0 && isAlpha(next[dash + 1]);
    // The match is the hyphen alone: before(2) is the word before the range, after(2) the word after it. 2-0 mot
    // Fagersanna, vann med 5-0., det blev 2-0 i paus
    const context = match.context;
    const following = context.after(2);
    const scored =
      following === "mot" ||
      (SCORE_VERBS.has(context.before(2)) && (following === "" || AFTER_SCORES.has(following))) ||
      following === "i";
    const small = from.integer.length <= 2 && to.integer.length <= 2;
    const score = isScore(match, SPORT_WORDS) || (small && (compound || scored || mentions(context, SPORT_WORDS)));
    // Pairs of small numbers in parentheses read with mot, every pair of a list alike: (1–2), ett mot två; (2–0, 0–1),
    // två mot noll, noll mot ett
    const opened = context.head();
    let open = opened.length - 1;
    while (open >= 0 && "0123456789 ,-–".includes(opened[open])) {
      open--;
    }
    // but the half-time or period scores after a final score read as it does: 1–7 (0–3), ett-sju (noll-tre)
    let last = open - 1;
    while (last >= 0 && opened[last] === " ") {
      last--;
    }
    // and only where the pair closes the parentheses or the list: (10-15 minuter) is a range
    const rest = context.tail().slice(to.integer.length);
    const listed = open >= 0 && opened[open] === "(" && (rest[0] === ")" || rest[0] === ",");
    if (small && listed && last >= 0 && isDigit(opened[last])) {
      return this.joiners().score;
    }
    if (small && listed) {
      return " mot ";
    }
    // Basketball scores read with mot: 85–65, åttiofem mot sextiofem
    if (mentions(context, BASKET)) {
      return " mot ";
    }
    return score ? this.joiners().score : this.joiners().range;
  }

  // rekordtiden 3.28.18, i mål på 1.42.27: tre timmar tjugoåtta minuter och arton sekunder, the time of a race
  #hours(match: Match): string | undefined {
    const before = match.context.before();
    if (
      match.separator !== "." ||
      match.numbers[0].integer === "0" ||
      !(before.endsWith("tiden") || before.endsWith("rekordet") || mentions(match.context, SPORT_WORDS))
    ) {
      return undefined;
    }
    const h = value(match.numbers[0]);
    const m = value(match.numbers[1]);
    const s = value(match.numbers[2]);
    return (
      counted(cardinal(h), "timme") +
      (h === 1n ? " timme " : " timmar ") +
      counted(cardinal(m), "minut") +
      (m === 1n ? " minut och " : " minuter och ") +
      counted(cardinal(s), "sekund") +
      (s === 1n ? " sekund" : " sekunder")
    );
  }

  // Minutes and seconds: två minuter och tretton komma åttioett sekunder, en minut och åtta sekunder
  #minutes(whole: Numeral, seconds: Numeral, match: Match): string {
    const second =
      seconds.integer.length > 1 && seconds.integer[0] === "0"
        ? { ...seconds, integer: seconds.integer.slice(1) }
        : seconds;
    const words = this.#withNoun(whole, match, { one: "minut", many: "minuter" });
    return `${words} och ${this.#withNoun(second, match, { one: "sekund", many: "sekunder" })}`; // 18.01: en sekund
  }

  // An amount with its noun: en kilometer, ett kilo, tre komma fem kilo
  #withNoun(number: Numeral, match: Match, noun: Forms): string {
    let words = this.readNumber(number, match);
    // 1,1 miljarder: en komma en miljarder, 0,1 °C: noll komma en grad Celsius, a decimal ending in one says en
    // before a common noun, with a scale in the plural
    if (number.fraction !== "" && words.endsWith(" ett") && !NEUTER.has(noun.one)) {
      if (words.startsWith("ett ")) {
        words = `en${words.slice(3)}`;
      }
      const scale = SCALES[noun.one.split(" ")[0]] !== undefined;
      return `${words.slice(0, -3)}en ${scale ? noun.many : noun.one}`;
    }
    const one = isOne(number) && number.fraction === "";
    return `${one ? counted(words, noun.one) : words} ` + (one ? noun.one : noun.many);
  }

  // An amount with its scale: tre miljoner, en komma fem miljarder, en miljon
  #scaled(number: Numeral, match: Match): string {
    return this.#withNoun(number, match, SCALES[match.scale]);
  }
}

let instance: Swedish | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Swedish());
}
