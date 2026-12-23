import { Context, lastWords, stripped } from "../../text/context.ts";
import {
  SecondsPattern,
  GroupedOrdinalPattern,
  OrdinalRangePattern,
  DatePattern,
  FractionPattern as GenericFractionPattern,
  Pattern,
  PhonePattern,
  PrefixedMoneyPattern,
  SuffixPattern,
  RomanPattern,
  PrimePattern,
  HourRangePattern,
} from "../../numbers/patterns.ts";
import { primeFormat } from "../../numbers/formats.ts";
import { Kind, match, numeral, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeValue,
  digitsAt,
  numbersAt,
  fitsClock,
  isOne,
  isSpokenDigits,
  fractionOf,
  parseValue,
  spacedSuffix,
  value,
  romanRole,
  romanValue,
  toDigits,
  RomanRole,
  isOrdinalDegree,
  unpaddedDay,
  isScore,
  joinsClockTimes,
  mentions,
  isYearValue,
  isNationalPhone,
  bareWord,
} from "../../numbers/scanning.ts";
import {
  digitsEnd,
  isClearAfter,
  isClearBefore,
  isDigitAfter,
  isSentenceEnd,
  join,
  keysAt,
  skipSpace,
} from "../../text/scan.ts";
import { contains, size, str, toLower, type Text } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isSpace, isUpper, isWord } from "../../text/unicode.ts";
import { Prime, type Forms } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  TIME_ZONES,
  CENTS,
  CURRENCIES,
  CURRENCY_WORDS,
  US_WORDS,
  COLON_WORDS,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  EVENING_SUFFIXES,
  FRACTION_WORDS,
  DATE_WORDS,
  HOUR_SUFFIXES,
  HUNDREDS,
  INCH,
  INCH_MARKS,
  JOINERS,
  LAWS,
  MONTHS,
  MONTH_NUMBERS,
  MORNING_SUFFIXES,
  NOTATION,
  ONES,
  ORDINAL_HUNDREDS,
  ORDINAL_ONES,
  ORDINAL_SIGN_FORMAT,
  ORDINAL_SIGNS,
  ORDINAL_SUFFIXES,
  ORDINAL_TENS,
  PAIR_WORDS,
  PHONE_FORMATS,
  PHONE_WORDS,
  SCALES,
  SPORT_WORDS,
  STOP_WORDS,
  YEAR_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  TIME_WORDS,
  UNITS,
  ROMAN_CUES,
  FEMININE_NAMES,
  FEMININE_ROMAN_NOUNS,
  ORDINAL_ARTICLES,
  FEMININE_ORDINAL_ARTICLES,
  ORDINAL_NOUNS,
  HEIGHT_CUES,
  PRIME_CUES,
  MINUTE_CUES,
  PRIME_UNITS,
  IRREGULAR_PARTICIPLES,
  feminine,
} from "./constants.ts";

// How "uno" ends a number: alone (veintiuno), before a masculine noun (veintiún años) or a feminine one (veintiuna)
const One = { UNO: 0, UN: 1, UNA: 2 } as const;
type One = (typeof One)[keyof typeof One];

// ------------------------
// ----- Number words -----
// ------------------------

function belowHundred(n: bigint, one: One): string {
  let words: string = n < 30n ? ONES[Number(n)] : TENS[Number(n / 10n)];
  if (n >= 30n && n % 10n !== 0n) {
    words += ` y ${ONES[Number(n % 10n)]}`;
  }

  // veintiún años, treinta y una personas
  if (words.endsWith("uno") && one !== One.UNO) {
    words = words.slice(0, -3);
    words += one === One.UNA ? "una" : words === "veinti" ? "ún" : "un";
  }
  return words;
}

function belowThousand(n: bigint, one: One): string {
  const h = n / 100n;
  const r = n % 100n;
  if (h === 0n) {
    return belowHundred(r, one);
  }
  if (n === 100n) {
    return "cien";
  }

  // doscientas personas
  let head: string = HUNDREDS[Number(h)];
  if (one === One.UNA && h > 1n) {
    head = `${head.slice(0, -2)}as`;
  }
  return head + (r !== 0n ? ` ${belowHundred(r, one)}` : "");
}

// A cardinal, ending with the given form of "uno": doscientas mil personas, veintiún años
function cardinal(n: bigint, one: One = One.UNO): string {
  if (n < 1000n) {
    return belowThousand(n, one);
  }
  if (n < 1000000n) {
    const t = n / 1000n;
    const r = n % 1000n;
    const head = t === 1n ? "mil" : `${belowThousand(t, one === One.UNA ? One.UNA : One.UN)} mil`;
    return head + (r !== 0n ? ` ${belowThousand(r, one)}` : "");
  }

  const billions = n >= 1000000000000n;
  const scale = billions ? 1000000000000n : 1000000n;
  const q = n / scale;
  const r = n % scale;
  const head =
    q === 1n ? (billions ? "un billón" : "un millón") : cardinal(q, One.UN) + (billions ? " billones" : " millones");
  return head + (r !== 0n ? ` ${cardinal(r, one)}` : "");
}

// centésima trigésima séptima
function ordinal(n: bigint, feminine: boolean): string {
  const ending = feminine ? "a" : "o";
  // milésimo, dosmilésimo, quinientasmilésima primera: the thousands as one word
  if (n >= 1000n) {
    const thousands = n / 1000n;
    const head = `${thousands === 1n ? "" : belowThousand(thousands, feminine ? One.UNA : One.UN).replaceAll(" ", "")}milésim${ending}`;
    return n % 1000n !== 0n ? `${head} ${ordinal(n % 1000n, feminine)}` : head;
  }
  const words: string[] = [];
  const h = (n / 100n) % 10n;
  if (h !== 0n) {
    words.push(ORDINAL_HUNDREDS[Number(h)] + ending);
  }
  const r = n % 100n;
  if (r === 11n || r === 12n) {
    words.push((r === 11n ? "undécim" : "duodécim") + ending);
  } else if (r > 12n && r < 30n && r % 10n !== 0n) {
    let head = r < 20n ? "decimo" : "vigesimo";
    const unit = ORDINAL_ONES[Number(r % 10n)] + ending;
    if (unit.startsWith("o")) {
      head = head.slice(0, -1);
    }
    words.push(head + unit);
  } else {
    for (const [scale, stems] of [
      [10n, ORDINAL_TENS],
      [1n, ORDINAL_ONES],
    ] as const) {
      const digit = (r / scale) % 10n;
      if (digit !== 0n) {
        words.push(stems[Number(digit)] + ending);
      }
    }
  }
  return join(words);
}

// The denominator of a fraction from 11 to 99: onceavo, dieciseisavo, veintiunavo, treintavo, treintaiunavo
function avo(n: bigint): string {
  let words = cardinal(n).replace(" y ", "i").replaceAll("é", "e").replaceAll("ó", "o");
  if (words.endsWith("uno") || words.endsWith("a")) {
    words = words.slice(0, -1);
  }
  return `${words}avo`;
}

// The first word of a name: dólar of dólar estadounidense
function firstWord(name: string): string {
  return name.split(" ")[0];
}

// A fraction: un quinto, dos tercios, tres medios, un onceavo, un ducentésimo, un dosmilésimo, un millonésimo;
// uno sobre ciento uno. Before "partes", feminine: cinco sextas, una tercera
function fractionWords(a: bigint, b: bigint, parts = false): string {
  // The ordinal of a round thousand or million is one word: dosmilésimo, cienmillonésimo
  const round = (n: bigint, ending: string) => (n === 1n ? "" : cardinal(n, One.UN).replaceAll(" ", "")) + ending;
  let denominator: string;
  if (b <= 10n) {
    denominator = b === 2n ? "medio" : b === 3n ? "tercio" : ordinal(b, false);
  } else if (b < 100n) {
    denominator = avo(b);
  } else if (b < 1000n && b % 100n === 0n) {
    denominator = ordinal(b, false);
  } else if (b % 1000000n === 0n) {
    denominator = round(b / 1000000n, "millonésimo");
  } else if (b % 1000n === 0n && b < 1000000n) {
    denominator = round(b / 1000n, "milésimo");
  } else {
    return `${cardinal(a)} sobre ${cardinal(b)}`;
  }
  if (parts) {
    denominator = denominator === "tercio" ? "tercera" : `${denominator.slice(0, -1)}a`;
  }
  return `${cardinal(a, parts ? One.UNA : One.UN)} ${denominator}${a === 1n ? "" : "s"}`;
}

function digits(text: string): string {
  return join([...text].filter((c) => isDigit(c)).map((c) => ONES[Number(c)]));
}

// A grouped number too long to hold, by its groups of six digits: cien mil trillones dos
const LONG_SCALES: ReadonlyArray<readonly [string, string]> = [
  ["", ""],
  ["millón", "millones"],
  ["billón", "billones"],
  ["trillón", "trillones"],
  ["cuatrillón", "cuatrillones"],
];

function longCardinal(digits: string, one: One): string {
  const words: string[] = [];
  const count = Math.ceil(digits.length / 6);
  for (let i = count - 1; i >= 0; i--) {
    const end = digits.length - 6 * i;
    const group = parseValue(digits.slice(Math.max(0, end - 6), end)) ?? 0n;
    if (group === 0n) {
      continue;
    }
    if (i === 0) {
      words.push(cardinal(group, one));
    } else {
      const [oneScale, manyScales] = LONG_SCALES[i];
      words.push(group === 1n ? `un ${oneScale}` : `${cardinal(group, One.UN)} ${manyScales}`);
    }
  }
  return join(words);
}

// A number ending with a given form of "uno", as before a currency or a unit
function numberWith(number: Numeral, one: One): string {
  if (number.fraction === "") {
    const n = parseValue(number.integer);
    // 100 000 000 000 000 000 000 000: written in groups, a number even past what a 64-bit integer holds
    if (n === undefined && number.grouped && number.integer[0] !== "0" && number.integer.length <= 30) {
      return longCardinal(number.integer, one);
    }
    return n === undefined || isSpokenDigits(number, 7) ? digits(number.integer) : cardinal(n, one);
  }

  // The separator is read as written: tres coma cinco, tres punto cinco
  let fraction: string;
  if (number.fraction.length > 2) {
    fraction = digits(number.fraction);
  } else {
    const words: string[] = [];
    const zeros = number.fraction.search(/[^0]/);
    words.push(...Array<string>(zeros === -1 ? number.fraction.length : zeros).fill("cero"));
    if (zeros !== -1) {
      words.push(cardinal(parseValue(number.fraction) ?? 0n, one));
    }
    fraction = join(words);
  }
  const head = number.integer === "" ? "" : `${cardinal(value(number), one === One.UN ? One.UNO : one)} `;
  return head + (number.decimalMark === "," ? "coma " : "punto ") + fraction;
}

// -------------------
// ----- Context -----
// -------------------

// The form of "uno" from the noun after a number: veintiún años, veintiuna personas; a la 1
function oneOf(context: Context): One {
  let word = context.after();
  const previous = context.before();
  // 400 y 500 entrevistas: the noun after the second number
  if ((word === "y" || word === "o") && isDigit(context.after(2)[0])) {
    word = context.after(3);
  }
  if (previous === "la" || previous === "las") {
    return One.UNA;
  }
  if (word === "" || !isAlpha(String.fromCodePoint(word.codePointAt(0) as number)) || STOP_WORDS.has(toLower(word))) {
    return One.UNO;
  }
  if (!feminine(word)) {
    return One.UN;
  }
  // Only a lowercase word right after the number is a feminine noun it counts, not a name or a bracket: Arte nº 1
  // (ESEA), CG/812 Sustitución
  const tail = context.tail();
  const next = tail.findIndex((c) => c !== " ");
  return next !== -1 && isLower(tail[next]) ? One.UNA : One.UNO;
}

// A word before a numbered item, whose number is not a fraction or a date: nº 12/45, expediente 3/5
function isNumberWord(word: string): boolean {
  return word === "número" || word === "expediente" || LAWS.has(word);
}

// A lowercase noun follows: 10k seguidores
function counted(context: Context): boolean {
  const word = context.after();
  const lowercaseWord = size(word) > 2 && [...word].every((c) => isLower(c));
  return lowercaseWord && !STOP_WORDS.has(word);
}

// What the words around a match say about reading its numbers
interface Cues {
  one: One; // From the noun after the number
  named: boolean; // $5.000 dólares: the currency is already named after the amount
}

function cuesOf(match: Match): Cues {
  // A decade or a compound stands alone: los 80s, 4-carriles
  const alone = match.kind === Kind.DECADE || match.kind === Kind.COMPOUND;
  // A year or a numbered item counts nothing after it: en 1971 publicó, en 2031 estaría, número 1 (ESEA)
  const previous = match.context.before();
  const year =
    match.kind === Kind.NUMBER &&
    YEAR_WORDS.has(previous) &&
    match.numbers[0].integer.length === 4 &&
    match.numbers[0].fraction === "" &&
    !match.numbers[0].grouped &&
    isYearValue(value(match.numbers[0]));
  const cues: Cues = {
    one: alone || year || isNumberWord(previous) ? One.UNO : oneOf(match.context),
    named: false,
  };

  if (match.kind === Kind.MONEY) {
    // $5.000 dólares, $3 millones de dólares
    const currency = CURRENCIES[match.unit];
    const next = toLower(match.context.after(match.scale !== "" && match.context.after() === "de" ? 2 : 1));
    cues.named = next === firstWord(currency.one) || next === firstWord(currency.many) || next === "pesos";
  }
  return cues;
}

// 50¢ en Miami: ¢ is a cent in a text about the United States, unless it is also about Costa Rica (500¢ o 500 ₡)
function usCents(context: Context): boolean {
  const us = (word: Text): boolean => US_WORDS.has(bareWord(word));
  const costaRica = (word: Text): boolean =>
    str(stripped(word)) === "Rica" || word.includes("₡") || COLON_WORDS.has(bareWord(word));
  return context.anyWord(US_WORDS, us) && !context.anyWord(COLON_WORDS, costaRica);
}

// --------------------
// ----- Patterns -----
// --------------------

// Ley 2/2018: the number of a law with its year. The law word stays, its numbers are the number and the year.
class LawPattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    // A law word, then spaces
    let wordEnd = position;
    while (wordEnd > 0 && isSpace(text[wordEnd - 1])) {
      wordEnd--;
    }
    let wordBegin = wordEnd;
    while (wordBegin > 0 && isWord(text[wordBegin - 1])) {
      wordBegin--;
    }
    if (wordEnd === position || !LAWS.has(toLower(str(text, wordBegin, wordEnd)))) {
      return undefined;
    }

    // Its number, then a year of 19xx or 20xx
    const number = digitsAt(text, position);
    const year = number.span.end + 1;
    if (
      number.span.end === position ||
      number.integer.length > 3 ||
      year >= text.length ||
      !contains("./-", text[year - 1])
    ) {
      return undefined;
    }
    const yearNumber = digitsAt(text, year);
    if (
      yearNumber.integer.length !== 4 ||
      !(yearNumber.integer.startsWith("19") || yearNumber.integer.startsWith("20"))
    ) {
      return undefined;
    }
    const end = yearNumber.span.end;
    if (!isClearAfter(text, end) || isDigitAfter(text, end, ".,/")) {
      return undefined;
    }
    return match({ kind: Kind.DATE, span: { begin: position, end }, numbers: [number, yearNumber] });
  }
}

// A fraction which the generic pattern leaves: with a minus (-1/3), a grouped denominator (1/100.000), or the unit
// it measures after it (1/2 km, 3 3/5 m). Its unit is the unit's key; a minus starts its text.
class FractionPattern extends Pattern {
  readonly #fractions = new GenericFractionPattern();

  constructor() {
    super(Kind.FRACTION);
  }

  match(text: Text, position: number): Match | undefined {
    const minus = text[position] === "-" && isClearBefore(text, position, ".,") && isDigitAfter(text, position + 1);
    // After a minus, the generic pattern reads the text from the number on, where a mixed number may start: -2 1/3
    const start = minus ? position + 1 : position;
    const offset = minus ? start : 0;
    let fraction = this.#fractions.match(text.slice(offset), start - offset);
    if (fraction !== undefined) {
      fraction.span.end += offset;
      for (const number of fraction.numbers) {
        number.span.begin += offset;
        number.span.end += offset;
      }
    }
    const grouped = fraction === undefined;
    fraction ??= groupedAt(text, start);
    if (fraction === undefined) {
      return undefined;
    }
    fraction.span.begin = position;

    // 3/4": tres cuartos de pulgada
    for (const mark of keysAt(text, fraction.span.end, INCH_MARKS)) {
      fraction.unit = mark;
      fraction.span.end += size(mark);
      return fraction;
    }
    const unitStart = skipSpace(text, fraction.span.end);
    for (const unit of keysAt(text, unitStart, NOTATION.units)) {
      if (isClearAfter(text, unitStart + size(unit))) {
        fraction.unit = unit;
        fraction.span.end = unitStart + size(unit);
        return fraction;
      }
    }
    return minus || grouped ? fraction : undefined;
  }
}

// 1/1.000.000
function groupedAt(text: Text, position: number): Match | undefined {
  const slash = digitsEnd(text, position);
  if (slash === position || slash + 1 >= text.length || text[slash] !== "/" || !isClearBefore(text, position, "./")) {
    return undefined;
  }
  const numbers = numbersAt(text, slash + 1, ".", "");
  if (
    numbers.length === 0 ||
    !numbers[0].grouped ||
    !isClearAfter(text, numbers[0].span.end, "/") ||
    isDigitAfter(text, numbers[0].span.end, ".,")
  ) {
    return undefined;
  }
  return match({
    kind: Kind.FRACTION,
    span: { begin: position, end: numbers[0].span.end },
    numbers: [digitsAt(text, position), numbers[0]],
    separator: "/",
  });
}

// The month written as a word at a position (abril, abr.): its number and end
function monthAt(text: Text, position: number): [bigint, number] | undefined {
  let end = position;
  while (end < text.length && isAlpha(text[end])) {
    end++;
  }
  if (end === position || !isClearBefore(text, position)) {
    return undefined;
  }
  const word = toLower(str(text, position, end));
  const month = MONTH_NUMBERS.get(word);
  if (month !== undefined && isClearAfter(text, end)) {
    return [month, end];
  }
  const abbreviation = MONTH_NUMBERS.get(`${word}.`);
  if (end < text.length && text[end] === "." && abbreviation !== undefined) {
    return [abbreviation, end + 1];
  }
  return undefined;
}

// A year of four digits at a position, after a space or a comma and a space: 10 mayo 1990, junio 11, 2000
function yearAt(text: Text, position: number): Numeral | undefined {
  const start = skipSpace(text, position < text.length && text[position] === "," ? position + 1 : position);
  if (
    start === position ||
    digitsEnd(text, start) !== start + 4 ||
    !isClearAfter(text, start + 4) ||
    isDigitAfter(text, start + 4, ".,")
  ) {
    return undefined;
  }
  return digitsAt(text, start);
}

function isDay(day: Numeral): boolean {
  const n = value(day);
  return day.integer.length <= 2 && n >= 1n && n <= 31n;
}

// 5 febrero, 10 mayo 1990, abril 30, junio 11 2000, abr. 22: a date with its month as a word and no "de" before it.
// Its numbers are the day, the month, and the year if written; its separator is a space.
class MonthDatePattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    const date = match({ kind: Kind.DATE, span: { begin: position, end: position }, separator: " " });
    if (isDigit(text[position])) {
      // The day, then the month
      const day = digitsAt(text, position);
      const month = isClearBefore(text, position, ".,/-") ? monthAt(text, skipSpace(text, day.span.end)) : undefined;
      if (month === undefined || skipSpace(text, day.span.end) === day.span.end || !isDay(day)) {
        return undefined;
      }
      date.numbers = [day, numeral({ span: { begin: 0, end: 0 }, integer: toDigits(month[0]) })];
      date.span.end = month[1];
    } else {
      // The month, then the day: the end of a phrase, or before a year (not "en junio 2 personas", nor the time of
      // "21 de octubre 12:00")
      const month =
        new Context(text, { begin: position, end: position }).before() === "de" ? undefined : monthAt(text, position);
      const start = month !== undefined ? skipSpace(text, month[1]) : 0;
      if (month === undefined || start === month[1] || start >= text.length || !isDigit(text[start])) {
        return undefined;
      }
      const day = digitsAt(text, start);
      const closed =
        isSentenceEnd(text, day.span.end) || (day.span.end < text.length && contains(",.;)", text[day.span.end]));
      if (!isDay(day) || !isClearAfter(text, day.span.end) || (!closed && yearAt(text, day.span.end) === undefined)) {
        return undefined;
      }
      date.numbers = [day, numeral({ span: { begin: 0, end: 0 }, integer: toDigits(month[0]) })];
      date.span.end = day.span.end;
    }
    const year = yearAt(text, date.span.end);
    if (year !== undefined) {
      date.numbers.push(year);
      date.span.end = year.span.end;
    }
    return date;
  }
}

// 12h02m00s, 12h02m: hours, minutes, and optionally seconds, each with its letter
class CompactTimePattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:")) {
      return undefined;
    }
    const time = match({ kind: Kind.TIME, separator: "h" });
    let end = position;
    for (const letter of "hms") {
      const digits = digitsEnd(text, end);
      if (
        digits === end ||
        digits - end > 2 ||
        (letter !== "h" && digits - end !== 2) ||
        digits >= text.length ||
        text[digits] !== letter
      ) {
        if (letter === "s" && time.numbers.length === 2) {
          break; // 12h02m: no seconds
        }
        return undefined;
      }
      time.numbers.push(digitsAt(text, end));
      end = digits + 1;
    }
    if (!isClearAfter(text, end)) {
      return undefined;
    }
    // 12h02m00s: no seconds to say
    if (time.numbers.length === 3 && value(time.numbers[2]) === 0n) {
      time.numbers.pop();
    }
    time.span = { begin: position, end };
    return time;
  }
}

// siglo xix, año mcmlxxxix, maría vii, cmxcix: a lowercase Roman numeral, after a century or a year, of three
// letters or more after a name ("parte vi" may be "I saw"), or of three letters or more as the whole text
class LowerRomanPattern extends Pattern {
  constructor() {
    super(Kind.ROMAN);
  }

  match(text: Text, position: number): Match | undefined {
    let end = position;
    while (end < text.length && contains("ivxlcdm", text[end])) {
      end++;
    }
    if (end === position || !isClearBefore(text, position, "'.-/") || !isClearAfter(text, end, "'-/")) {
      return undefined;
    }
    const letters = str(text, position, end).toUpperCase();
    const n = romanValue(letters);
    const previous = new Context(text, { begin: position, end }).before();
    const year = previous.startsWith("siglo") || previous === "año";
    const name = ROMAN_CUES.names.has(previous) && letters.length >= 3;
    const alone = position === 0 && end === text.length && letters.length >= 3; // cmxcix as the whole text
    if (
      n === undefined ||
      (letters.length === 1 && letters !== "I" && letters !== "V" && letters !== "X") ||
      !(year || name || alone)
    ) {
      return undefined;
    }
    return match({
      kind: Kind.ROMAN,
      span: { begin: position, end },
      numbers: [numeral({ span: { begin: position, end }, integer: toDigits(n) })],
    });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Spanish extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new LawPattern());
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new MonthDatePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new FractionPattern());
    this.addPattern(new PrefixedMoneyPattern(NOTATION, CURRENCY_WORDS));
    this.addPattern(new SecondsPattern());
    this.addPattern(
      new PrimePattern(NOTATION, primeFormat({ cues: PRIME_CUES, minutes: MINUTE_CUES, heights: HEIGHT_CUES })),
    );
    this.addPattern(new HourRangePattern());
    this.addPattern(new CompactTimePattern());
    this.addPattern(new OrdinalRangePattern(ORDINAL_SIGNS));
    this.addPattern(new GroupedOrdinalPattern(ORDINAL_SIGNS, ". \u00a0\u202f"));
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SIGNS, ORDINAL_SIGN_FORMAT));
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new RomanPattern());
    this.addPattern(new LowerRomanPattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 05 de mayo: a day, despite its leading zero
    const day = unpaddedDay(number, match, MONTHS, "de");
    if (day) {
      return this.readNumber(day, match);
    }
    // extensión 12: digit by digit
    if (match.context.before() === "extensión" && number.fraction === "" && number.integer.length > 1) {
      return digits(number.integer);
    }
    // macOS 15.1, la v2.4.1: a version counts no noun (quince punto uno)
    return numberWith(number, match.kind === Kind.VERSION ? One.UNO : cuesOf(match).one);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 6);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return `${MONTHS[month - 1]} de`;
  }

  protected override readDate(match: Match): string | undefined {
    if (match.numbers.length === 4) {
      return this.readDateRange(match); // 21/11-18/12
    }
    // A law: Ley dos de dos mil dieciocho
    if (match.separator === "") {
      return `${cardinal(value(match.numbers[0]))} de ${cardinal(value(match.numbers[1]))}`;
    }

    // 30-2-1990 and 30.2.1990 need a year written in full (3.8.10 is a version)
    const day = value(match.numbers[0]);
    const month = value(match.numbers[1]);
    const slash = match.separator === "/";
    // 3/2 as the whole text, or 1 5/3: after a whole number, a fraction
    if (slash && match.numbers.length === 2 && match.context.head().length === 0 && match.context.tail().length === 0) {
      return undefined;
    }
    const head = match.context.head();
    const before = lastWords(head, 1);
    if (
      slash &&
      match.numbers.length === 2 &&
      before.length > 0 &&
      before[before.length - 1].every((c) => isDigit(c)) &&
      head[head.length - 1] === " "
    ) {
      return undefined;
    }
    const named = [...match.text].some((c) => isAlpha(c)); // 15-Mayo-14: a month as a word
    if (
      !slash &&
      match.separator !== " " &&
      !named &&
      (match.numbers.length < 3 || match.numbers[2].span.end - match.numbers[2].span.begin !== 4)
    ) {
      return undefined;
    }

    // A day and month: 15/06, el 3/5, but 3/4 and el 1/3 de are fractions, 24/7 is a phrase, nº 3/5 a number
    if (slash && match.numbers.length === 2) {
      const previous = match.context.before();
      const padded = match.numbers[0].integer.startsWith("0") || match.numbers[1].integer.startsWith("0");
      const cue = DATE_WORDS.has(previous) && !FRACTION_WORDS.has(toLower(match.context.after()));
      const tail = match.context.tail();
      const inch = tail[0] === '"' || (tail[0] === "'" && tail[1] === "'") || tail[0] === "″" || tail[0] === "”";
      if ((day < month && !padded && !cue) || (day === 24n && month === 7n) || inch || isNumberWord(previous)) {
        return undefined;
      }
    }

    const words = `${day === 1n ? "primero" : cardinal(day)} de ${MONTHS[Number(month) - 1]}`;
    return match.numbers.length === 2 ? words : `${words} de ${cardinal(value(match.numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    // 600 123 456 is a count, unless a leading zero or a word says it is a phone number (0800 123 456), or it is a
    // Spanish one, from 6 to 9: 677 900 123
    if (
      match.kind === Kind.PHONE &&
      match.separator === " " &&
      !match.text.startsWith("0") &&
      !PHONE_WORDS.has(match.context.before()) &&
      (!isNationalPhone(match, "6789") || this.nextToAmount(match))
    ) {
      return undefined;
    }
    // 1500-2500 euros, 500-1000 km: a range of amounts, not a phone number
    const next = match.context.after();
    const lower = toLower(next);
    const names = (table: Readonly<Record<string, Forms>>): boolean =>
      Object.entries(table).some(([key, forms]) => key === next || forms.one === lower || forms.many === lower);
    if (match.numbers.length === 2 && match.text.includes("-") && (names(CURRENCIES) || names(UNITS))) {
      return undefined;
    }
    // 1990-2000 is a range of years
    const year = (n: Numeral): boolean => isYearValue(value(n));
    if (match.numbers.length === 2 && year(match.numbers[0]) && year(match.numbers[1])) {
      return undefined;
    }
    return digits(match.text);
  }

  // +593: a country code of three digits, digit by digit; +58: cincuenta y ocho
  protected override readCountryCode(text: string): string {
    return [...text].length > 2 ? digits(text) : this.readCodeDigits(text);
  }

  protected override readFraction(match: Match): string | undefined {
    // un quinto, dos tercios; 24/7, but nº 12/45 is a number
    const [a, b] = fractionOf(match);
    // 2019/20: a season, not a fraction; dos mil diecinueve a dos mil veinte
    const n = match.numbers;
    if (
      n.length === 2 &&
      n[0].integer.length === 4 &&
      n[1].integer.length === 2 &&
      isYearValue(a) &&
      b === (a + 1n) % 100n
    ) {
      const end = numeral({
        span: { begin: 0, end: 0 },
        integer: toDigits(a - (a % 100n) + b + (b === 0n ? 100n : 0n)),
      });
      return this.readNumber(n[0], match) + this.joiners().score + this.readNumber(end, match);
    }
    if (a === 24n && b === 7n) {
      return "veinticuatro siete";
    }
    // temporada 97/98: noventa y siete noventa y ocho
    if (match.numbers.length === 2 && PAIR_WORDS.has(match.context.before())) {
      return `${cardinal(a)} ${cardinal(b)}`;
    }
    // Not a number with its year (117/2004) or a code (023/2006, 8/12-2K, SUP-REC-15/2011)
    const previous = match.context.before();
    const year = a > 1n && isYearValue(b, 1900n, 2099n);
    const head = match.context.head();
    const code =
      match.numbers[match.numbers.length - 2].integer.startsWith("0") ||
      match.context.tail()[0] === "-" ||
      head[head.length - 1] === "-";
    const alone = match.context.head().length === 0 && match.context.tail().length === 0; // 3/2 alone: tres medios
    if (b < 2n || (a >= b && !alone) || year || code || isNumberWord(previous)) {
      return undefined;
    }
    // medio limón, media taza; el tercio de, but un tercio
    const one = cuesOf(match).one;
    if (a === 1n && b === 2n && one !== One.UNO) {
      return one === One.UNA ? "media" : "medio";
    }
    const next = toLower(match.context.after());
    const words = fractionWords(a, b, next === "parte" || next === "partes");
    const article = previous === "el" || previous === "del" || previous === "al" || previous === "un";
    return a === 1n && article && words.startsWith("un ") ? words.slice(3) : words;
  }

  protected override readMixedFraction(match: Match): string | undefined {
    // -1/3: menos un tercio
    if (match.text.startsWith("-")) {
      const words = this.readMixedFraction({ ...match, text: match.text.slice(1) });
      return words === undefined ? undefined : `menos ${words}`;
    }

    const mixed = match.numbers.length === 3;
    if (!mixed && match.unit === "") {
      return this.readFraction(match);
    }
    const [a, b] = fractionOf(match);
    // 1 5/3: uno y cinco tercios, an improper fraction after a whole number
    if (b < 2n || (a >= b && !(mixed && match.unit === ""))) {
      return undefined;
    }

    // medio milímetro, tres quintos de milla por hora; un metro y medio, tres y tres quintos de metro, dos y media
    const unit = match.unit === "" ? undefined : Object.hasOwn(UNITS, match.unit) ? UNITS[match.unit] : INCH;
    const one = unit !== undefined ? (feminine(firstWord(unit.one)) ? One.UNA : One.UN) : cuesOf(match).one;
    const half = a === 1n && b === 2n;
    const fraction = half ? (one === One.UNA ? "media" : "medio") : fractionWords(a, b);
    if (!mixed) {
      // 1/2"Para: a word right after an inch mark gets a space
      const glued = unit === INCH && isAlpha(match.context.tail()[0] ?? " ");
      return fraction + (half ? " " : " de ") + (unit as Forms).one + (glued ? " " : "");
    }
    const whole = numberWith(match.numbers[0], one);
    if (half && unit !== undefined) {
      const words = isOne(match.numbers[0]) ? unit.one : unit.many;
      const per = words.indexOf(" por ");
      const at = per === -1 ? words.length : per;
      return `${whole} ${words.slice(0, at)} y ${fraction}${words.slice(at)}`;
    }
    return `${whole} y ${fraction}${unit !== undefined ? ` de ${unit.one}` : ""}`;
  }

  protected override readTime(match: Match): string | undefined {
    // 9h-17h (HourRangePattern): de nueve a diecisiete horas; entre 9h-17h: entre las nueve y las diecisiete
    if (match.separator === "-") {
      const from = value(match.numbers[0]);
      const to = value(match.numbers[1]);
      const previous = match.context.before();
      const between = previous === "entre";
      // de 9h-17h, desde 9h-17h: the preposition is already written
      const written = previous === "de" || previous === "desde";
      const first = between ? (from === 1n ? "la " : "las ") : written ? "" : "de ";
      const second = between ? (to === 1n ? " y la " : " y las ") : " a ";
      return first + cardinal(from, One.UNA) + second + cardinal(to, One.UNA) + (to === 1n ? " hora" : " horas");
    }
    const hour = HOUR_SUFFIXES.includes(match.suffix);
    const morning = MORNING_SUFFIXES.includes(match.suffix);
    const evening = EVENING_SUFFIXES.includes(match.suffix);
    const hours = value(match.numbers[0]);
    let words = cardinal(hours, One.UNA);

    // 3:02:32: tres horas dos minutos y treinta y dos segundos; 12:00:00: doce
    if (match.numbers.length === 3) {
      const minutes = value(match.numbers[1]);
      const seconds = value(match.numbers[2]);
      if (hours > 23n || minutes > 59n) {
        return undefined;
      }
      if (minutes === 0n && seconds === 0n) {
        return words;
      }
      const unit = (n: bigint, one: string, many: string): string =>
        `${cardinal(n, one === "hora" ? One.UNA : One.UN)} ${n === 1n ? one : many}`;
      words = `${unit(hours, "hora", "horas")} ${unit(minutes, "minuto", "minutos")}`;
      return seconds !== 0n ? `${words} y ${unit(seconds, "segundo", "segundos")}` : words;
    }

    // 19 h, 80hrs: diecinueve horas; 7 p. m. needs a clock hour
    if (match.numbers.length < 2) {
      if (hour) {
        words += hours === 1n ? " hora" : " horas";
      } else if (hours === 0n || hours > 12n) {
        return undefined;
      }
    } else {
      // A dot makes a time only after "a las" or before a suffix: a las 18.30, 18.30 h, a 13.30, but 1.13, a 3.28
      const minutes = value(match.numbers[1]);
      const previous = match.context.before();
      // A clock time alone, or before a time zone: 12.15, 1.00 EST
      const zone = TIME_ZONES.includes(toLower(match.context.after()));
      const alone = match.context.head().length === 0 && match.context.tail().length === 0;
      const cue = TIME_WORDS.has(previous) || (previous === "a" && minutes % 15n === 0n) || zone || alone;
      const decimal = match.separator === "." && match.suffix === "" && !cue;
      if (!fitsClock(match) || decimal || ((morning || evening) && hours > 12n)) {
        return undefined;
      }
      // cinco y dos, doce y cuarto, nueve y media; 16:00 h: dieciséis horas; before hours, the minutes as a number:
      // 10:30 hs (diez treinta horas), 9:30 horas (nueve treinta horas), 8:05 hrs (ocho cero cinco horas); but 2.30 h
      // (dos y media)
      const clock =
        (hour && match.suffix !== "h" && match.suffix !== "h.") || toLower(match.context.after()) === "horas";
      if (minutes === 0n && hour) {
        words += hours === 1n ? " hora" : " horas";
      } else if (minutes !== 0n && clock && !morning && !evening) {
        words += `${minutes < 10n ? " cero " : " "}${cardinal(minutes)}${hour ? " horas" : ""}`;
      } else if (minutes !== 0n) {
        words += ` y ${minutes === 15n ? "cuarto" : minutes === 30n ? "media" : cardinal(minutes)}`;
      }
    }

    // 1 a. m.: una de la mañana; 12 p. m.: doce del mediodía; 9 p. m.: nueve de la noche
    if (morning) {
      words += hours === 12n ? " de la noche" : " de la mañana";
    } else if (evening) {
      words += hours === 12n ? " del mediodía" : hours < 8n ? " de la tarde" : " de la noche";
    }
    // The dot of "a. m." or "hrs." also closes a sentence: a las 2:43 a. m. La mayoría
    if (match.suffix.endsWith(".") && isSentenceEnd(match.context.tail(), 0, true)) {
      words += ".";
    }
    return words;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    // V, cmxcix as the whole text: an ordinal (but MIX, CD, MD are words or letters)
    if (
      match.context.head().length === 0 &&
      match.context.tail().length === 0 &&
      (match.text.length >= 4 || /^[IVXivx]+$/.test(match.text))
    ) {
      return ordinal(n, false);
    }
    const previous = match.context.before();
    let role = romanRole(match, ROMAN_CUES);
    if (isLower(match.text[0])) {
      role = ROMAN_CUES.names.has(previous) ? RomanRole.NAME : RomanRole.BEFORE; // As LowerRomanPattern found
    }

    // el XI apóstol: after an article and before a noun, a numeral of I, V and X is an ordinal
    const next = match.context.after();
    const article = previous === "el" || previous === "la" || previous === "los" || previous === "las";
    const noun = next !== "" && isLower(String.fromCodePoint(next.codePointAt(0) as number)) && !STOP_WORDS.has(next);
    if (role === undefined && article && noun && /^[IVX]+$/.test(match.text)) {
      const words = ordinal(n, previous === "la" || previous === "las");
      return words.endsWith("primero") || words.endsWith("tercero") ? words.slice(0, -1) : words;
    }
    // Resident Evil VIII, Garita III: after another capitalized word, a numeral of two letters or more of I, V and X is
    // a number; but not after a capitalized article or other stop word: La CD (a committee) stays as written, and so
    // does Washington DC
    const head = match.context.head();
    const words = lastWords(head, 1);
    if (
      role === undefined &&
      match.text.length >= 2 &&
      n < 1000n &&
      /^[IVX]+$/.test(match.text) &&
      head[head.length - 1] === " " &&
      words.length > 0
    ) {
      const word = words[words.length - 1];
      const letter = word.findIndex((c) => isAlpha(c));
      if (
        letter >= 0 &&
        isUpper(word[letter]) &&
        isAlpha(word[word.length - 1]) &&
        !STOP_WORDS.has(toLower(word.slice(letter).join("")))
      ) {
        return cardinal(n);
      }
    }
    // Years reach 3999: año MCMLXXXIX
    if (role === undefined || (n >= 1000n && role !== RomanRole.BEFORE)) {
      return undefined;
    }
    switch (role) {
      case RomanRole.NAME: // Felipe sexto, Isabel segunda, but Alfonso trece
        return n <= 10n ? ordinal(n, FEMININE_NAMES.has(previous)) : cardinal(n);
      case RomanRole.AFTER: {
        // la Segunda Guerra, el primer congreso, el vigesimotercer festival
        const feminine = FEMININE_ROMAN_NOUNS.has(toLower(match.context.after()));
        const words = ordinal(n, feminine);
        return !feminine && (words.endsWith("primero") || words.endsWith("tercero")) ? words.slice(0, -1) : words;
      }
      default: // siglo quinto, Vaticano segundo, but siglo veintiuno; capítulo cuatro
        return (previous.startsWith("siglo") || previous === "vaticano") && n <= 10n ? ordinal(n, false) : cardinal(n);
    }
  }

  protected override readOrdinal(match: Match): string | undefined {
    // Ordinal words reach 999 999
    const n = value(match.numbers[0]);
    if (
      n === 0n ||
      n >= 1000000n ||
      (match.suffix === "°" && !isOrdinalDegree(match, ORDINAL_ARTICLES, ORDINAL_NOUNS))
    ) {
      return undefined; // 18°52' are degrees
    }

    // 1.er, 21ᵉʳ: vigesimoprimer; 4.ª, 2da: feminine; 2° takes the gender of its article or noun, and 1° piso is
    // primer piso
    const suffix = match.suffix;
    const after = match.context.after();
    // 11º fecha, su 56° semana, la 2° Regimiento: a listed noun after it outweighs the article
    const degree = suffix.endsWith("°") || suffix.endsWith("º");
    const article = ORDINAL_ARTICLES.has(match.context.before());
    const noun = ORDINAL_NOUNS.has(toLower(after));
    const feminineNoun = noun
      ? feminine(after)
      : article
        ? FEMININE_ORDINAL_ARTICLES.has(match.context.before())
        : suffix.endsWith("°") && feminine(after);
    let words = ordinal(n, suffix.endsWith("a") || suffix.endsWith("ª") || (degree && feminineNoun));
    // 3.º día: tercer día, but 1º Ciclo, a name, stays primero
    const beforeNoun = !feminineNoun && (suffix.endsWith("°") ? noun : ORDINAL_NOUNS.has(after));
    if (suffix.endsWith("er") || suffix.endsWith("ᵉʳ") || beforeNoun) {
      // 11.ᵉʳ: decimoprimer, as undécimo has no short form
      if (words.endsWith("undécimo")) {
        words = `${words.slice(0, -8)}decimoprimero`;
      }
      if (words.endsWith("primero") || words.endsWith("tercero")) {
        words = words.slice(0, -1);
      }
    }
    // 33°Campeonato: trigésimo tercer Campeonato
    return degree && isAlpha(match.context.tail()[0]) ? `${words} ` : words;
  }

  protected override readDecade(match: Match): string | undefined {
    // los 80s, los 1980s: los ochenta; but los 7s (sietes, and seis stays seis), and after a name, a letter: iPhone 6s
    // (seis ese)
    const n = value(match.numbers[0]);
    if (n % 10n || n === 0n) {
      const words = this.readNumber(match.numbers[0], match);
      const head = match.context.head();
      const name = lastWords(head, 1);
      const last = name.length > 0 ? name[name.length - 1] : [];
      if (head[head.length - 1] === " " && last.some((c) => isUpper(c)) && !STOP_WORDS.has(toLower(str(last)))) {
        return `${words} ese`;
      }
      return words.endsWith("s") ? words : `${words}s`;
    }
    return n > 1900n && n < 2000n ? cardinal(n % 100n) : this.readNumber(match.numbers[0], match);
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    const currency = match.unit === "¢" && usCents(match.context) ? CENTS["$"] : CURRENCIES[match.unit];
    const one = feminine(firstWord(currency.one)) ? One.UNA : One.UN;
    const named = cuesOf(match).named;

    // Q1 to Q9 are quarters
    if ((match.unit === "Q" || match.unit === "q") && number.integer.length === 1 && number.fraction === "") {
      return undefined;
    }

    // A price: cinco dólares con cincuenta, cincuenta y cinco centavos, un euro con cinco céntimos, diez dólares
    const places = number.fraction.length;
    if (match.scale === "" && (places === 1 || places === 2) && Object.hasOwn(CENTS, match.unit)) {
      const cents = CENTS[match.unit];
      const n = (parseValue(number.fraction) ?? 0n) * (places === 1 ? 10n : 1n);
      const centWords = `${cardinal(n, One.UN)} ${n === 1n ? cents.one : cents.many}`;
      if (value(number) === 0n && n > 0n) {
        return centWords;
      }
      const whole = numeral({ span: { begin: 0, end: 0 }, integer: number.integer, grouped: number.grouped });
      let words = numberWith(whole, one);
      if (!named) {
        words += ` ${isOne(whole) ? currency.one : currency.many}`;
      }
      if (n === 0n) {
        return words;
      }
      return `${words} con ${n < 10n && !named ? centWords : cardinal(n)}`;
    }

    const words = match.scale === "" ? numberWith(number, one) : this.#scaled(number, match);
    if (named) {
      // un millón de pesos
      const of = (words.endsWith("llón") || words.endsWith("llones")) && match.context.after() !== "de";
      return of ? `${words} de` : words;
    }
    // tres millones de dólares, but cinco mil dólares
    const of = match.scale !== "" && SCALES[match.scale] !== "mil";
    return words + (of ? " de " : " ") + (isOne(number) && match.scale === "" ? currency.one : currency.many);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    // 4K, 2K: a letter, read as a code
    if ((match.scale === "k" || match.scale === "K") && !counted(match.context)) {
      return undefined;
    }
    return this.#scaled(number, match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${numberWith(number, One.UNO)} por ciento${spacedSuffix(match)}`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    // el 2° lugar, la 6°: an ordinal, read by its own pattern
    if (isOrdinalDegree(match, ORDINAL_ARTICLES, ORDINAL_NOUNS)) {
      return undefined;
    }
    // 4 s, but 6s and los 60s
    if (match.unit === "s" && !match.text.includes(" ")) {
      return undefined;
    }
    // 2020 ha recaído: the verb before a participle, not hectares
    const next = toLower(match.context.after());
    if (
      match.unit === "ha" &&
      (next.endsWith("ado") || next.endsWith("ido") || next.endsWith("ído") || IRREGULAR_PARTICIPLES.has(next))
    ) {
      return undefined;
    }
    const unit = UNITS[match.unit];
    // 4,51/s: cuatro coma cincuenta y uno por segundo
    const one = unit.one.startsWith("por ") ? One.UNO : feminine(firstWord(unit.one)) ? One.UNA : One.UN;
    return `${numberWith(number, one)} ${isOne(number) ? unit.one : unit.many}`;
  }

  // 10-17 años keeps its hyphen, but a score is "a": ganó 2-0 (dos a cero)
  // A range or a score is "a": 1936-1939, 10-17 años, ganó 2-0 (dos a cero), 8:00-16:30; a code keeps its hyphen:
  // 14-2b, 0810-666, 4,5-5,5, 6-4/6-3
  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    if (joinsClockTimes(match) && !mentions(match.context, SPORT_WORDS)) {
      return this.joiners().score;
    }
    const head = match.context.head();
    const tail = match.context.tail();
    // 50%-70% (PercentRangePattern): cincuenta por ciento a setenta por ciento
    if (str(head).endsWith("%")) {
      return this.joiners().score;
    }
    // 2005-06, 1999-00 (SeasonPattern): the full year, which reads after the joiner
    if (str(head).endsWith(from.integer) && to.integer.length === 4 && !str(tail).startsWith(to.integer)) {
      return this.joiners().score;
    }
    // From readAmount (€100-150) the span covers both numbers, so the text around isn't theirs to check
    const around = str(head).endsWith(from.integer) && str(tail).startsWith(to.integer);
    let start = around ? head.length - from.integer.length : head.length;
    let end = around ? to.integer.length : 0;
    // 1.000-2.000: the hyphen sees only the groups beside it (000 and 2); take in the whole grouped numbers
    let grouped = false;
    while (start > 1 && head[start - 1] === "." && isDigit(head[start - 2])) {
      grouped = true;
      for (start--; start > 0 && isDigit(head[start - 1]); start--) {
        // the digits of the group before
      }
    }
    while (end + 1 < tail.length && tail[end] === "." && isDigit(tail[end + 1])) {
      end = digitsEnd(tail, end + 1);
    }
    const glued = (text: Text, i: number, after: boolean): boolean => {
      const c = text[i];
      const digitNext = after && i + 1 < text.length && isDigit(text[i + 1]);
      return isAlpha(c) || contains("-/", c) || (contains(".,:", c) && (!after || digitNext));
    };
    const code =
      (start > 0 && glued(head, start - 1, false)) ||
      (end < tail.length && glued(tail, end, true)) ||
      (!grouped && from.integer[0] === "0") ||
      from.integer.length > 4 ||
      to.integer.length > 4 ||
      (from.integer.length === 4 && to.integer.length === 1); // 2009-1: a term
    // 2022-23: the end year in full, dos mil veintidós a dos mil veintitrés
    const year = value(from);
    const shortYear =
      from.integer.length === 4 &&
      to.integer.length === 2 &&
      isYearValue(year, 1900n, 2099n) &&
      value(to) > year % 100n;
    if (shortYear && !code) {
      return `${this.joiners().score}${cardinal(year - (year % 100n))} `;
    }
    // A falling range is a score only in a text about sport: ganó 2-0, but decreto 109-22; grouped numbers compare
    // whole (1.500-2.500 rises)
    const whole = (written: Text) => parseValue(written.filter((c) => isDigit(c)).join("")) ?? 0n;
    const falling = whole(tail.slice(0, end)) <= whole(head.slice(start));
    if (code || (falling && !isScore(match, SPORT_WORDS))) {
      return this.joiners().range;
    }
    return match.context.before(2) === "del" ? " al " : this.joiners().score; // del 3-17 de noviembre: del tres al diecisiete
  }

  // 1.º-3.º: primero a tercero, as a range of numbers reads
  protected override readOrdinalRange(match: Match): string | undefined {
    const from = this.readOrdinal({ ...match, numbers: [match.numbers[0]] });
    const to = this.readOrdinal({ ...match, numbers: [match.numbers[1]] });
    return from === undefined || to === undefined ? undefined : from + this.joiners().score + to;
  }

  // 1'34"704: un minuto treinta y cuatro segundos y setecientas cuatro milésimas; 2h 08'29": dos horas ocho minutos
  // veintinueve segundos
  protected override readPrime(number: Numeral, unit: Prime, _match: Match): string {
    const forms = PRIME_UNITS[unit];
    const n = value(number);
    const feminine = unit === Prime.HOUR || unit === Prime.INCH;
    // 5'5": cinco pies y cinco pulgadas
    const joiner = unit === Prime.INCH ? "y " : "";
    return `${joiner}${cardinal(n, feminine ? One.UNA : One.UN)} ${n === 1n ? forms.one : forms.many}`;
  }
  protected override readPrimeFraction(digits: string, _match: Match): string | undefined {
    const thousandths = cardinal(parseValue(digits) ?? 0n, One.UNA);
    return digits.length === 3 ? `y ${thousandths} milésimas` : thousandths;
  }

  // An amount with its scale: dos millones, cinco mil
  #scaled(number: Numeral, match: Match): string {
    const scale = SCALES[match.scale];
    const mil = scale === "mil" || scale === "mil millones";
    const word = mil || isOne(number) ? scale : scale.endsWith("ón") ? `${scale.slice(0, -2)}ones` : `${scale}s`; // millardos
    return `${numberWith(number, One.UN)} ${word}`;
  }
}

let instance: Spanish | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Spanish());
}
