import { keysOf, primeFormat, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import {
  CoordinatePattern,
  DatePattern,
  DotOrdinalPattern,
  Pattern,
  PhonePattern,
  PrefixedMoneyPattern,
  PrimePattern,
  RomanPattern,
  SuffixPattern,
  OrdinalRangePattern,
} from "../../numbers/patterns.ts";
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
  parseValue,
  romanRole,
  RomanRole,
  value,
} from "../../numbers/scanning.ts";
import { stripped, firstWords, lastWords } from "../../text/context.ts";
import { digitsEnd, isClearAfter, isClearBefore, join, keysAt } from "../../text/scan.ts";
import { contains, startsWith, str, type Text } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ARTICLES,
  CLOCK_WORDS,
  COMPASS,
  CURRENCIES,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  DURATION_WORDS,
  FRACTIONS,
  JOINERS,
  MONTHS,
  NEUTER_NOUNS,
  NOTATION,
  ONES,
  ORDINAL_ONES,
  PHONE_FORMATS,
  PREFIX_CURRENCIES,
  RANGE_NOUNS,
  RATING_WORDS,
  ROMAN_CUES,
  SCALES,
  SCORE_NOUNS,
  SLASH_WORDS,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  TIME_WORDS,
  UNITS,
  WEEKDAYS,
  YEAR_WORDS,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// The rest of a number after its head: "og" before a part below a hundred
function rest(r: bigint): string {
  return r === 0n ? "" : (r < 100n ? " og " : " ") + cardinal(r, false);
}

// Språkrådet's spelling: one word below a hundred (tjueen), hundre and tusen apart (to hundre, tre tusen), and "og"
// before the last part below a hundred (to hundre og tre, tusen og fem). A hundred at the start of a number drops its
// "ett" (hundre); inside one, it keeps it (to tusen ett hundre, sju millioner ett hundre tusen). A thousand keeps it
// always (ett tusen fem hundre). One million is
// stressed: én million, as is one before a decimal comma (én komma fem).
function cardinal(n: bigint, leading = true): string {
  if (n < 20n) {
    return ONES[Number(n)];
  }
  if (n < 100n) {
    return TENS[Number(n / 10n)] + (n % 10n ? ONES[Number(n % 10n)] : "");
  }
  if (n < 1000n) {
    const head = n >= 200n ? `${cardinal(n / 100n)} hundre` : leading ? "hundre" : "ett hundre";
    return head + rest(n % 100n);
  }
  if (n < 1000000n) {
    const head = n >= 2000n ? `${cardinal(n / 1000n, leading)} tusen` : "ett tusen";
    return head + rest(n % 1000n);
  }
  for (const [scale, one, many] of [
    [1000000000000000000n, "trillion", "trillioner"],
    [1000000000000000n, "billiard", "billiarder"],
    [1000000000000n, "billion", "billioner"],
    [1000000000n, "milliard", "milliarder"],
    [1000000n, "million", "millioner"],
  ] as const) {
    if (n >= scale) {
      const count = n / scale;
      return (count === 1n ? `én ${one}` : `${cardinal(count, leading)} ${many}`) + rest(n % scale);
    }
  }
  return "";
}

// 1100-1999 in hundreds, as said: nittenåttifem, nittenhundre, nitten hundre og fem, and before 1900 atten hundre og
// nittifire. A decade keeps the short form (attennittitallet), as does a clock time. Later years read like cardinals
// (to tusen og nitten), which news readers say as often as tjuenitten and which need no rule for 2000-2009.
function year(n: bigint, shortForm = false): string {
  if (n >= 1100n && n <= 1999n) {
    const r = n % 100n;
    const century = cardinal(n / 100n);
    if (r === 0n) {
      return `${century}hundre`;
    }
    return r < 10n || (n < 1900n && !shortForm) ? `${century} hundre og ${cardinal(r)}` : century + cardinal(r);
  }
  return cardinal(n);
}

// første, tredje, tjuende, tjueførste, hundre og andre, hundrede, tusende, millionte
function ordinal(n: bigint): string {
  const words = cardinal(n);
  const r = Number(n % 100n);
  if (r === 0 && n > 0n) {
    if (words.endsWith("hundre") || words.endsWith("tusen")) {
      return `${words}de`;
    }
    return (words.endsWith("er") ? words.slice(0, -2) : words) + "te";
  }
  if (r >= 20 && r % 10 === 0) {
    return words + (words.endsWith("e") ? "nde" : "ende"); // tjuende, trettiende
  }
  const last = r < 20 ? r : r % 10;
  return words.slice(0, words.length - ONES[last].length) + ORDINAL_ONES[last];
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// A clock time: klokka ett, fjorten tretti, åtte null fem, tjue
function clock(hours: bigint, minutes: bigint): string {
  const words = hours === 1n ? "ett" : cardinal(hours);
  return minutes === 0n ? words : words + (minutes < 10n ? " null " : " ") + cardinal(minutes);
}

// Words with the dot ending a match (26.02., 50 kr.) again when it also closes a sentence: before a capital or the end
function closed(words: string, match: Match): string {
  const next = firstWords(match.context.tail(), 1);
  return match.text.endsWith(".") && (next.length === 0 || isUpper(next[0][0])) ? `${words}.` : words;
}

// A number as the first part of a compound: 25-åringen, tjuefemåringen; 1990-tallet, nittennittitallet; 1000-meter,
// tusenmeter
function joined(words: string): string {
  return (words.startsWith("ett tusen") ? words.slice(4) : words).replaceAll(" ", "");
}

// --------------------
// ----- Patterns -----
// --------------------

// 3.-plass, 10.trinn, 2.november: an ordinal whose dot a hyphen or a word follows without a space
class JoinedOrdinalPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,") ||
      dot === position ||
      dot - position > 3 ||
      dot + 1 >= text.length ||
      text[dot] !== "." ||
      (text[dot + 1] !== "-" && !isLower(text[dot + 1]))
    ) {
      return undefined;
    }
    const end = text[dot + 1] === "-" ? dot + 2 : dot + 1;
    return matchOf({
      kind: Kind.ORDINAL,
      span: { begin: position, end },
      numbers: [digitsAt(text, position)],
      suffix: str(text, dot, end),
    });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Norwegian extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT)); // 23/09: without a closing slash
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new CoordinatePattern(keysOf(COMPASS)));
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new PrefixedMoneyPattern(NOTATION, PREFIX_CURRENCIES));
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new DotOrdinalPattern());
    this.addPattern(new JoinedOrdinalPattern());
    this.addPattern(new RomanPattern());
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 3,5: tre komma fem; 1,25: én komma tjuefem; 1,05 and longer decimals digit by digit
    if (number.fraction !== "") {
      const head = number.integer === "" ? "null" : value(number) === 1n ? "én" : cardinal(value(number));
      const fraction = number.fraction;
      const whole = fraction.length <= 2 && fraction[0] !== "0";
      return `${head} komma ` + (whole ? cardinal(parseValue(fraction) ?? 0n) : digits(fraction));
    }

    const n = parseValue(number.integer);
    const size = number.integer.length;
    // klokka 1800, klokken 07, klokka 1, kl 00: hours and minutes; atten, sju, ett, null
    const hours = size === 4 ? (n ?? 0n) / 100n : (n ?? 0n);
    const minutes = size === 4 ? (n ?? 0n) % 100n : 0n;
    const clockTime =
      n !== undefined &&
      match.kind === Kind.NUMBER &&
      size !== 3 &&
      size <= 4 &&
      CLOCK_WORDS.has(match.context.before()) &&
      hours <= 24n &&
      minutes < 60n;
    if (clockTime) {
      return clock(hours, minutes);
    }

    // 1924-27, 1903-05: the end of a range of years, said in full (nitten hundre og fem). The range's joiner is
    // already in the text: 1924 til 27
    const head = match.context.head();
    const range = this.joiners().range;
    const start = head.length - Math.min(head.length, [...range].length + 4);
    if (
      n !== undefined &&
      size === 2 &&
      match.kind === Kind.NUMBER &&
      str(head).endsWith(range) &&
      digitsEnd(head, start) === start + 4 &&
      isClearBefore(head, start, ".,")
    ) {
      const from = parseValue(str(head, start, start + 4)) ?? 0n;
      if (isYearValue(from, 1100n, 2099n) && n > from % 100n) {
        return year((from / 100n) * 100n + n);
      }
    }

    // ISBN 82-03-22114-9: åtte to-null tre-to to en en fire-ni; a group of two digits or more digit by digit
    let run = head.length;
    while (run > 0 && (isDigit(head[run - 1]) || head[run - 1] === "-")) {
      run--;
    }
    if (size >= 2 && match.kind === Kind.NUMBER && str(head, 0, run).endsWith("ISBN ")) {
      return digits(number.integer);
    }

    // A long number is a code (kontonummer 12345678, Vinter-OL 20185), unless it is an amount; but five digits after
    // a word in lowercase count: 13300 mennesker
    const preceding = lastWords(head, 1);
    // and so do five digits before one, even after a capitalized first word: Over 13300 mennesker
    const named = preceding.length > 0 && preceding[preceding.length - 1].some((c) => isUpper(c));
    const next = match.context.after();
    const counting = size === 5 && next !== "" && isLower(String.fromCodePoint(next.codePointAt(0)!));
    const code = isSpokenDigits(number, 5) && (size >= 6 || (named && !counting) || number.integer[0] === "0");
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    if (n === undefined || (code && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    // Rema 1000: a name says tusen
    if (n === 1000n && named && match.kind !== Kind.MONEY) {
      return "tusen";
    }
    // i 1985, 1985 var: a year; 1500 kroner: an amount
    // 1843 after i, fra, ca., or alone in parentheses: atten hundre og førtitre; but "pressekonferanse 1330" may be a
    // time, trettentretti
    if (size === 4 && !number.grouped && !amount) {
      const before = match.context.before();
      const enclosed = head[head.length - 1] === "(" && match.context.tail()[0] === ")";
      const clock = n % 100n < 60n && !YEAR_WORDS.has(before) && !enclosed;
      const label = SLASH_WORDS.has(before) || before.endsWith("nummer"); // bnr: 1586, femtenåttiseks
      // 1254 deltakere, med 1680 innbyggere: a count before a plural noun, but not a year (mai 1865 stryker)
      const after = match.context.after();
      const count =
        match.kind === Kind.NUMBER &&
        n % 100n !== 0n &&
        (before === "og" || !YEAR_WORDS.has(before)) &&
        !(MONTHS as readonly string[]).includes(before) &&
        [...after].length >= 5 &&
        isLower(after[0]) &&
        (after.endsWith("er") || after.endsWith("ere"));
      if (count) {
        return cardinal(n);
      }
      return year(n, match.kind === Kind.COMPOUND || match.kind === Kind.DECADE || clock || label);
    }
    // 1 år: ett år
    if (n === 1n && match.kind === Kind.NUMBER && NEUTER_NOUNS.has(match.context.after())) {
      return "ett";
    }
    // fikk 1, linje 1, -1: a one said alone is stressed; not in a score or a range (2-1, 1-3, 2 1), nor in a name
    // (Ligue 1)
    const [before, after] = [str(head), str(match.context.tail())];
    const alone =
      !before.endsWith("-") &&
      !before.endsWith("–") &&
      !after.startsWith("-") &&
      !after.startsWith("–") &&
      !before.endsWith(range) &&
      !after.startsWith(range) &&
      (preceding.length === 0 || !isDigit(preceding[preceding.length - 1].at(-1)!));
    if (n === 1n && match.kind === Kind.NUMBER && number.integer === "1" && alone && !named) {
      return "én";
    }
    return cardinal(n);
  }

  protected override readCodeDigits(text: string): string {
    // Rema 1000s: a name's thousand is tusen
    const n = codeValue(text, 4);
    return n !== undefined ? (n === 1000n ? "tusen" : cardinal(n)) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 17.05.2024: syttende mai to tusen og tjuefire; 26.02.: tjuesjette februar; but 6-4-10 is a score
    const numbers = match.numbers;
    if (numbers.length === 4) {
      // 21/11-18/12 is left to the slashes
      return undefined;
    }
    if (numbers.length === 3 && match.separator !== "." && numbers[2].span.end - numbers[2].span.begin === 2) {
      return undefined;
    }
    const words = `${ordinal(value(numbers[0]))} ${MONTHS[Number(value(numbers[1])) - 1]}`;
    if (numbers.length === 3) {
      return `${words} ${year(value(numbers[2]))}`;
    }
    // klokka 10.11.: a time
    if (fitsClock(match) && TIME_WORDS.has(match.context.before())) {
      return undefined;
    }
    return closed(words, match);
  }

  protected override readPhone(match: Match): string | undefined {
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // tirsdag 6/11, den 21/10, (28/8), 20/4 2018: a date
    const head = match.context.head();
    const tail = match.context.tail();
    const enclosed = head[head.length - 1] === "(" && tail[0] === ")" && a > 12n;
    const dated =
      WEEKDAYS.has(match.context.before()) ||
      match.context.before() === "den" ||
      enclosed ||
      (tail.length >= 5 && tail[0] === " " && digitsEnd(tail, 1) === 5 && isClearAfter(tail, 5));
    if (match.numbers.length === 2 && dated && a >= 1n && a <= 31n && b >= 1n && b <= 12n) {
      return `${ordinal(a)} ${MONTHS[Number(b) - 1]}`;
    }
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return named;
    }

    // Seasons: 2018/19, 2011/2012 read as a range of years
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years) {
      return `${year(a)} til ${year(a + 1n)}`;
    }
    // 88/89, 96/97: a season in two digits, åttiåtte til åttini
    if (count === 2 && first.length === 2 && second.length === 2 && b === (a + 1n) % 100n) {
      return `${cardinal(a)} til ${cardinal(b)}`;
    }

    // fikk 5/5, gav spillet 10/10, med 8/10: a rating, fem av fem; but med 1/10 av is a fraction
    const rated = RATING_WORDS.has(match.context.before()) || RATING_WORDS.has(match.context.before(2));
    if (count === 2 && a <= b && (b === 5n || b === 6n || b === 10n) && rated && match.context.after() !== "av") {
      return `${cardinal(a)} av ${cardinal(b)}`;
    }
    // 49/51: a split of a hundred, førtini femtien
    if (count === 2 && a + b === 100n) {
      return `${cardinal(a)} ${cardinal(b)}`;
    }
    // sak 6/15, gnr 26/51: numbered, seks skråstrek femten
    if (SLASH_WORDS.has(match.context.before())) {
      return `${cardinal(a)} skråstrek ${cardinal(b)}`;
    }
    // 2/3: to tredjedeler, 1/5: en femtedel, 1/50: en femtiendedel; 83/142: åttitre skråstrek hundre og førtito
    if (a < b && b > 2n && (b <= 20n || (a === 1n && b % 10n === 0n && b < 100n))) {
      return `${cardinal(a)} ${ordinal(b)}` + (a === 1n ? "del" : "deler");
    }
    return `${cardinal(a)} skråstrek ${cardinal(b)}`;
  }

  protected override readMixedFraction(match: Match): string | undefined {
    // 1 1/2 år: halvannet år; 1 1/2 time: halvannen time
    const [a, b] = fractionOf(match);
    const oneAndAHalf =
      match.numbers.length === 3 &&
      value(match.numbers[0]) === 1n &&
      !match.text.startsWith("-") &&
      a === 1n &&
      b === 2n;
    if (oneAndAHalf) {
      return NEUTER_NOUNS.has(match.context.after()) ? "halvannet" : "halvannen";
    }
    return super.readMixedFraction(match);
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3) {
      return undefined;
    }
    // 14.30 and 08.00 are times, as is 8.30 after klokka, fra, or the like; but 22.46 minutter is a duration
    if (match.numbers.length === 2 && match.separator === ".") {
      const hours = match.numbers[0].integer.length === 2 || TIME_WORDS.has(match.context.before());
      if (!hours || DURATION_WORDS.has(match.context.after())) {
        return undefined;
      }
    }
    if (!fitsClock(match)) {
      return undefined;
    }
    return clock(value(match.numbers[0]), match.numbers.length === 2 ? value(match.numbers[1]) : 0n);
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 86°34'N: åttiseks grader trettifire minutter nord
    const words = match.numbers.map((number, i) => {
      const unit = UNITS[i === 0 ? "°" : i === 1 ? "min" : "sek"];
      // 46,13": førtiseks komma en tre sekunder, the decimal kept
      const one = isOne(number) && number.fraction === "";
      // (a whole number as a cardinal: 80°05', åtti grader fem minutter)
      const amount = number.fraction === "" ? cardinal(value(number)) : this.readNumber(number, match);
      return `${amount} ` + (one ? unit.one : unit.many);
    });
    if (match.suffix !== "") {
      words.push(COMPASS[match.suffix]);
    }
    return join(words);
  }

  protected override readOrdinal(match: Match): string | undefined {
    // 3.-plass, 10.trinn: tredje plass, tiende trinn; 12.- til: tolvte til
    const tail = match.context.tail();
    const glued = tail.length > 0 && isAlpha(tail[0]);
    // but 15.mai stays as written, unless a year follows: 18.november 1962, attende november
    const month = MONTHS.find((name) => startsWith(tail, 0, name));
    if (glued && month !== undefined) {
      const year = [...month].length + 1;
      const dated =
        tail.length > year &&
        tail[year - 1] === " " &&
        digitsEnd(tail, year) === year + 4 &&
        isClearAfter(tail, year + 4);
      if (!dated) {
        return undefined;
      }
    }
    if (match.suffix === ".-" || glued) {
      return ordinal(value(match.numbers[0])) + (glued ? " " : "");
    }
    // "i 2019. Det", "klokka 15. Bussen": a sentence end, not an ordinal; "17. mai", "3. plass", "den 165. Rørosmartnan"
    // are
    const words = firstWords(tail, 1);
    const next = words.length > 0 ? words[0] : [];
    const article = ARTICLES.has(match.context.before());
    if (
      next.length === 0 ||
      !isAlpha(next[0]) ||
      (!isLower(next[0]) && !article) ||
      (match.numbers[0].integer.length > 3 && !article) ||
      CLOCK_WORDS.has(match.context.before())
    ) {
      return undefined;
    }
    return value(match.numbers[0]) === 1000n ? "tusende" : ordinal(value(match.numbers[0])); // den 1000. kunden
  }

  protected override readDecade(match: Match): string | undefined {
    // '70s, 90's, 1950s-tallet: syttitallet, nittitallet, nittenfemtitallet; but Rema 1000s is a genitive
    const n = value(match.numbers[0]);
    const size = match.numbers[0].integer.length;
    if (
      n % 10n !== 0n ||
      n === 0n ||
      (size !== 2 && size !== 4) ||
      (match.suffix === "s" && !match.text.includes("'"))
    ) {
      return undefined;
    }
    return joined(size === 2 ? cardinal(n) : year(n, true)) + "tallet";
  }

  protected override readCompound(match: Match): string | undefined {
    // 25-åringen: tjuefemåringen; 1990-tallet: nittennittitallet; but 5G-nettet keeps its hyphen
    const number = match.numbers[0];
    // i 19.30-tiden: i nitten tretti-tiden
    const time =
      number.decimalMark === "." &&
      number.fraction.length === 2 &&
      value(number) <= 24n &&
      (parseValue(number.fraction) ?? 60n) < 60n &&
      match.suffix.startsWith("tid");
    if (time) {
      return `${clock(value(number), parseValue(number.fraction) ?? 0n)}-${match.suffix}`;
    }
    // 09-tiden: nitiden; 0830-tiden: åtte tretti-tiden
    if (
      match.suffix.startsWith("tid") &&
      number.fraction === "" &&
      number.integer.length === 2 &&
      value(number) <= 24n
    ) {
      return cardinal(value(number)) + match.suffix;
    }
    if (
      match.suffix.startsWith("tid") &&
      number.fraction === "" &&
      number.integer.length === 4 &&
      value(number) / 100n <= 24n &&
      value(number) % 100n < 60n
    ) {
      return `${clock(value(number) / 100n, value(number) % 100n)}-${match.suffix}`;
    }
    const words = this.readNumber(number, match);
    if (!isLower(match.suffix[0])) {
      return `${words}-${match.suffix}`;
    }
    return joined(words) + match.suffix;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    if (role === undefined) {
      // Bastø VI, DNB Norge IV: a name's number, said as a cardinal; not a word in capitals (NÅ VI)
      const head = lastWords(match.context.head(), 1);
      const last = head.length > 0 ? head[head.length - 1] : [];
      const name =
        match.text.length >= 2 &&
        last.length > 0 &&
        isUpper(last[0]) &&
        !last.every((c) => isUpper(c)) &&
        /^[IVX]+$/.test(match.text); // not DC, XL, CV
      return name ? cardinal(n) : undefined;
    }
    switch (role) {
      case RomanRole.NAME: // Harald den femte
        return `den ${ordinal(n)}`;
      case RomanRole.AFTER:
        return ordinal(n);
      default:
        return cardinal(n); // kapittel tre
    }
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // $1,8 til $2 millioner: the end's scale and currency count for the start, én komma åtte til to millioner dollar
    const next = firstWords(match.context.tail(), 3);
    if (
      match.scale === "" &&
      next.length >= 3 &&
      str(next[0]) === "til" &&
      next[1].some((c) => isDigit(c)) &&
      Object.hasOwn(SCALES, str(stripped(next[2])))
    ) {
      return this.readNumber(number, match);
    }
    // $3 milliarder dollar: the currency said once
    let words = this.#money(number, match);
    const noun = CURRENCIES[match.unit].noun.many;
    if (match.context.after() === noun && words.endsWith(` ${noun}`)) {
      words = words.slice(0, words.length - noun.length - 1);
    }
    return closed(words, match);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return closed(this.#scaled(number, match), match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} prosent`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    const unit = UNITS[match.unit];
    const one = isOne(number) && number.fraction === "";
    const amount = one && NEUTER_NOUNS.has(unit.one) ? "ett" : this.readNumber(number, match); // ett minutt
    return closed(`${amount} ` + (one ? unit.one : unit.many), match);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is one joined to a noun
    // of sport: en 1-0-seier. A range of goals never falls nor ties: 2-2, 7–3. Not 75–80 prosent, nor 1,46-1,50
    if (match.kind !== Kind.RANGE) {
      return this.joiners().range;
    }
    // § 11-15: a section, elleve femten; before(2) passes the range's own first number
    if (match.context.before(2) === "§" || match.context.before(2) === "paragraf") {
      return " ";
    }
    // klokka 8.30-10: a range of times
    const head = match.context.head();
    const time = head.length > from.integer.length && contains(".,:", head[head.length - from.integer.length - 1]);
    const small =
      from.integer.length <= 2 && to.integer.length <= 2 && from.fraction === "" && to.fraction === "" && !time;
    const tail = match.context.tail().slice(to.integer.length);
    const noun = tail[0] === "-" && keysAt(tail, 1, SCORE_NOUNS).length > 0;
    const falls = value(to) <= value(from);
    const after = firstWords(tail, 1);
    const counted = after.length > 0 && RANGE_NOUNS.has(str(stripped(after[0]))); // 2-3 uker.
    const sport = !counted && mentions(match.context, SPORT_WORDS);
    // (Manchester United - Atlético Madrid 0-1): two teams before it in parentheses
    const group = str(head);
    const open = group.lastIndexOf("(");
    const fixture = open >= 0 && group.indexOf(")", open) < 0 && group.indexOf(" - ", open) >= 0;
    const score = isScore(match, SPORT_WORDS) || (small && (falls || noun || sport || fixture));
    return score ? this.joiners().score : this.joiners().range;
  }

  // 249,50 kr: to hundre og førtini kroner og femti øre; 0,50 kr: femti øre; 2,5 mill. kr: to komma fem millioner
  // kroner
  #money(number: Numeral, match: Match): string {
    const currency = CURRENCIES[match.unit];
    if (match.scale !== "") {
      return `${this.#scaled(number, match)} ${currency.noun.many}`;
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const one = isOne(amount) && amount.fraction === "";
    if (amount.fraction.length !== 2) {
      const neuter = one && NEUTER_NOUNS.has(currency.noun.one); // £1: ett pund
      return `${neuter ? "ett" : this.readNumber(amount, match)} ` + (one ? currency.noun.one : currency.noun.many);
    }
    const hundredths = parseValue(amount.fraction) ?? 0n;
    const hundredth = currency.hundredth;
    if (value(amount) === 0n && hundredth !== "") {
      return `${cardinal(hundredths)} ${hundredth}`;
    }
    const neuter = value(amount) === 1n && NEUTER_NOUNS.has(currency.noun.one);
    const words =
      `${neuter ? "ett" : cardinal(value(amount))} ` + (value(amount) === 1n ? currency.noun.one : currency.noun.many);
    if (hundredths === 0n) {
      return words;
    }
    return `${words} og ${cardinal(hundredths)}` + (hundredth === "" ? "" : ` ${hundredth}`);
  }

  // An amount with its scale: tre millioner, én million, én komma fem milliarder
  #scaled(number: Numeral, match: Match): string {
    const scale = SCALES[match.scale];
    const one = isOne(number) && number.fraction === "";
    // 1,0 million: én komma null million
    const singular = number.integer === "1" && /^0*$/.test(number.fraction);
    return `${one ? "én" : this.readNumber(number, match)} ` + (singular ? scale.one : scale.many);
  }
}

let instance: Norwegian | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Norwegian());
}
