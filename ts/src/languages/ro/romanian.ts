import { SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import {
  CoordinatePattern,
  DatePattern,
  Pattern,
  PhonePattern,
  PrimePattern,
  RomanOrdinalPattern,
  RomanPattern,
  SecondsPattern,
  SuffixPattern,
} from "../../numbers/patterns.ts";
import { primeFormat } from "../../numbers/formats.ts";
import { Kind, match as makeMatch, type Match, type Numeral } from "../../numbers/match.ts";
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
  value,
} from "../../numbers/scanning.ts";
import { lastWords } from "../../text/context.ts";
import { digitsEnd, isClearAfter, join } from "../../text/scan.ts";
import { str, toLower, type Text } from "../../text/strings.ts";
import { isDigit, isLower } from "../../text/unicode.ts";
import { Gender } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ACT_WORDS,
  CENTS,
  CURRENCIES,
  DATE_FORMAT,
  DECADE_WORDS,
  DENOMINATORS,
  FEMININE_NAMES,
  FRACTIONS,
  HOUR_WORDS,
  JOINERS,
  MONTHS,
  NIGHT_WORDS,
  NOTATION,
  NOUNS,
  NUMBERED_NOUNS,
  ONES,
  ORDINAL_SUFFIXES,
  PHONE_FORMATS,
  ROMAN_CUES,
  SCALE_NOUNS,
  SCALES,
  SPORT_WORDS,
  STOP_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  TIME_NOUNS,
  TIME_WORDS,
  UNITS,
  type Noun,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// How a number agrees with what it counts. One and two (and the numbers ending in them) take the gender of their
// noun: un an, o zi, doi ani, două zile, două kilograme. A number alone counts as masculine (unu, doi); a day before
// its month reads 1 as întâi (întâi iunie), and an hour is feminine but for ora unu.
const Form = { ALONE: 0, MASCULINE: 1, FEMININE: 2, NEUTER: 3, DAY: 4, HOUR: 5 } as const;
type Form = (typeof Form)[keyof typeof Form];

function formOf(gender: Gender): Form {
  return gender === Gender.MASCULINE ? Form.MASCULINE : gender === Gender.FEMININE ? Form.FEMININE : Form.NEUTER;
}

// Whether two is două: before a feminine noun, and a neuter one, whose plural is feminine
function femininePlural(form: Form): boolean {
  return form === Form.FEMININE || form === Form.NEUTER || form === Form.HOUR;
}

// "de" before the noun from 20 on, unless the last two digits are 01-19: douăzeci de lei, o sută cinci lei
function takesDe(n: bigint): boolean {
  return n >= 20n && (n % 100n === 0n || n % 100n >= 20n);
}

function belowHundred(n: bigint, form: Form): string {
  if (n === 2n) {
    return femininePlural(form) ? "două" : "doi";
  }
  if (n === 12n) {
    return femininePlural(form) ? "douăsprezece" : "doisprezece";
  }
  if (n < 20n) {
    return ONES[Number(n)];
  }
  const tens: string = TENS[Number(n / 10n)];
  return n % 10n ? `${tens} și ${belowHundred(n % 10n, form)}` : tens;
}

function belowThousand(n: bigint, form: Form): string {
  if (n < 100n) {
    return belowHundred(n, form);
  }
  const head = n < 200n ? "o sută" : `${belowHundred(n / 100n, Form.FEMININE)} sute`;
  return n % 100n ? `${head} ${belowHundred(n % 100n, form)}` : head;
}

// A number with 1 as unu, as inside a larger one: o sută unu, douăzeci și unu de ani
function whole(n: bigint, form: Form): string {
  for (const [scale, noun] of SCALE_NOUNS) {
    if (n >= scale) {
      const rest = n % scale;
      return count(n / scale, noun) + (rest ? ` ${whole(rest, form)}` : "");
    }
  }
  return belowThousand(n, form);
}

function cardinal(n: bigint, form: Form = Form.ALONE): string {
  if (n === 1n) {
    switch (form) {
      case Form.MASCULINE:
      case Form.NEUTER:
        return "un";
      case Form.FEMININE:
        return "o";
      case Form.DAY:
        return "întâi";
      default:
        return "unu";
    }
  }
  return whole(n, form);
}

// A number with the noun it counts: un leu, doi lei, douăzeci de lei, două milioane, o sută cinci lei
function count(n: bigint, noun: Noun): string {
  return cardinal(n, formOf(noun.gender)) + (takesDe(n) ? " de " : " ") + (n === 1n ? noun.one : noun.many);
}

// al doilea, al treilea, al optulea, al douăzeci și unulea, al o sutălea; after "al", so 1 is întâilea
function masculineOrdinal(n: bigint): string {
  if (n === 1n) {
    return "întâilea";
  }
  const words = whole(n, Form.ALONE);
  if (words.endsWith("mie")) {
    return `${words.slice(0, -1)}ilea`; // o miilea
  }
  const last = words[words.length - 1];
  const vowel = last === "e" || last === "ă" || last === "i" || last === "u";
  return words + (vowel ? "lea" : "ulea");
}

// a doua, a treia, a patra, a cincea, a opta, a douăzeci și una, a o suta, a o mia; after "a", so 1 is întâia
function feminineOrdinal(n: bigint): string {
  if (n === 1n) {
    return "întâia";
  }
  const words = whole(n, Form.FEMININE);
  if (words.endsWith("mie") || words.endsWith("mii") || words.endsWith("sute")) {
    return `${words.slice(0, -1)}a`; // a o mia, a două mia, a două suta
  }
  if (words.endsWith("ci")) {
    return `${words.slice(0, -1)}ea`; // a cincea, a douăzecea
  }
  switch (words[words.length - 1]) {
    case "ă":
    case "u":
      return `${words.slice(0, -1)}a`; // a doua, a noua, a o suta, a patra, a douăzeci și una
    default:
      return `${words}a`; // a treia, a șasea, a zecea, a opta
  }
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// A decimal, its integer counted alone (doi virgulă cinci; trei virgulă paisprezece; zero virgulă zero cinci), or in
// the form of its noun when it ends in 2: două virgulă cinci miliarde
function decimal(number: Numeral, form: Form = Form.ALONE): string {
  const head = number.integer === "" ? "zero" : cardinal(value(number), value(number) % 10n === 2n ? form : Form.ALONE);
  const fraction = number.fraction;
  const wholeFraction = fraction.length <= 3 && fraction[0] !== "0";
  return `${head} virgulă ` + (wholeFraction ? cardinal(parseValue(fraction) ?? 0n) : digits(fraction));
}

// -------------------
// ----- Context -----
// -------------------

// A word as the tables hold it: lowercase, with the comma below of DOOM3 (ș, ț) in place of a cedilla (ş, ţ)
function normalized(word: string): string {
  return toLower(word).replaceAll("ş", "ș").replaceAll("ţ", "ț");
}

function isMonth(word: string): boolean {
  return (MONTHS as readonly string[]).includes(word);
}

function firstIsLower(word: string): boolean {
  return isLower(String.fromCodePoint(word.codePointAt(0)!));
}

// The gender of a noun after a number, from the table or, if guess, from its ending: a plural in -e or -uri is
// feminine or neuter (două zile, două locuri), as are -ări, -ăți, -ții, -ii, -iuni (două țări); a singular in -ă is
// feminine (o casă)
function genderOf(word: string, singular: boolean, guess: boolean): Gender | undefined {
  const known = NOUNS.get(word);
  if (known !== undefined) {
    return known;
  }
  if (!guess || [...word].length < 3 || STOP_WORDS.has(word) || ![...word].every((c) => isLower(c))) {
    return undefined;
  }
  if (singular) {
    return word.endsWith("ă") ? Gender.FEMININE : undefined;
  }
  if (word.endsWith("e") || word.endsWith("uri")) {
    return Gender.NEUTER;
  }
  return ["ări", "ăți", "ții", "ii", "iuni"].some((ending) => word.endsWith(ending)) ? Gender.FEMININE : undefined;
}

// The form of a number by the words around it: the noun it counts (2 zile, 20 de lei, 2-3 zile, 2 sau 3 ani), the
// month of a day (1 iunie), an hour (ora 2), or a noun it names (locul 2)
function cuesOf(match: Match, n: bigint): Form {
  const previous = normalized(match.context.before());
  if (HOUR_WORDS.has(previous)) {
    return Form.HOUR;
  }
  // A noun with its article names the number after it: locul 2, pilonul 2, Sectorului 2
  if (NUMBERED_NOUNS.has(previous) || previous.endsWith("ul") || previous.endsWith("lui")) {
    return Form.ALONE;
  }
  // a câștigat cu 2-1 aseară: one after another number, as a score reads it (doi-unu), counts no noun
  const head = match.context.head();
  if (
    n === 1n &&
    head.length > 1 &&
    (head[head.length - 1] === "-" || head[head.length - 1] === ":") &&
    isDigit(head[head.length - 2])
  ) {
    return Form.ALONE;
  }
  if (isMonth(normalized(match.context.after()))) {
    return Form.DAY;
  }
  let noun = "";
  for (let k = 1; k <= 5 && noun === ""; ++k) {
    const word = match.context.after(k);
    if (word === "") {
      break;
    }
    const number = [...word].every((c) => isDigit(c) || c === "." || c === ",");
    const joiner = word === "–" || word === "-" || word === "și" || word === "sau";
    // Adjectives before a noun agree with it: 2 noi cazuri
    const adjective = word === "noi" || word === "mari" || word === "mici";
    // 1 counts the noun right after it; a larger number may stand before another one (2-3 zile, 2 sau 3 ani)
    if (word === "de" || (n !== 1n && (number || joiner || adjective))) {
      continue;
    }
    if (!firstIsLower(word)) {
      break;
    }
    noun = normalized(word);
  }
  if (noun === "") {
    return Form.ALONE;
  }
  // A year counts nothing but a noun of the table: în 2022 echipa
  const number = match.numbers[0];
  const year = number.integer.length === 4 && !number.grouped && isYearValue(n) && match.context.after() !== "de";
  const gender = genderOf(noun, n === 1n, !year);
  return gender !== undefined ? formOf(gender) : Form.ALONE;
}

// --------------------
// ----- Patterns -----
// --------------------

// '90, ’80 after anii or anilor: a decade (anii nouăzeci); elsewhere '90 is the minute of a match
class DecadePattern extends Pattern {
  constructor() {
    super(Kind.DECADE);
  }

  match(text: Text, position: number): Match | undefined {
    if (position + 3 > text.length || (text[position] !== "'" && text[position] !== "’")) {
      return undefined;
    }
    const end = digitsEnd(text, position + 1);
    if (end !== position + 3 || text[end - 1] !== "0" || !isClearAfter(text, end)) {
      return undefined;
    }
    const words = lastWords(text.slice(0, position), 1);
    if (words.length === 0 || !DECADE_WORDS.has(toLower(str(words[words.length - 1])))) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end }, numbers: [digitsAt(text, position + 1)] });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Romanian extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new SecondsPattern());
    this.addPattern(new CoordinatePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new RomanOrdinalPattern(ORDINAL_SUFFIXES));
    this.addPattern(new DecadePattern());
    this.addPattern(new RomanPattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    if (number.fraction === "00") {
      return cardinal(value(number)); // 43,00: patruzeci și trei
    }
    // 200,000 de militari: a thousands comma, as in English
    if (number.fraction === "000" && number.decimalMark === "," && !number.grouped) {
      const n = value(number) * 1000n;
      return cardinal(n, formIn(match, n));
    }
    if (number.fraction !== "") {
      return decimal(number, formIn(match, value(number)));
    }
    // A long number is a code (cod poștal 010011, CNP), unless it is an amount: 15000 de euro
    const n = parseValue(number.integer);
    const amount =
      match.kind === Kind.MONEY ||
      match.kind === Kind.UNIT ||
      match.kind === Kind.PERCENT ||
      match.kind === Kind.SCALE ||
      match.context.after() === "de";
    if (n === undefined || (isSpokenDigits(number, 5) && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    return cardinal(n, formIn(match, n));
  }

  // +961 76 775 503: plus nouă șase unu
  protected override readCountryCode(text: string): string {
    return digits(text);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override readPlain(match: Match): string | undefined {
    const number = match.numbers[0];
    const n = parseValue(number.integer);
    // 21.06. ending a cut text: a day and its month
    const tail = match.context.tail();
    if (
      n !== undefined &&
      number.decimalMark === "." &&
      number.fraction.length === 2 &&
      tail.length === 1 &&
      tail[0] === "." &&
      !TIME_WORDS.has(normalized(match.context.before()))
    ) {
      const month = parseValue(number.fraction) ?? 0n;
      if (n >= 1n && n <= 31n && month >= 1n && month <= 12n) {
        return `${cardinal(n, Form.DAY)} ${MONTHS[Number(month) - 1]}`;
      }
    }
    if (n === undefined || number.fraction !== "") {
      return this.readNumber(number, match);
    }
    // 112, the number of emergencies: a sunat la 112, unu unu doi
    const previous = normalized(match.context.before());
    const emergency = previous === "la" || previous === "prin" || previous === "apelul" || previous === "urgență";
    if (n === 112n && emergency && cuesOf(match, n) === Form.ALONE) {
      return digits(number.integer);
    }
    // 100 metri, 11.600 metri pătrați: "de" where the text leaves it out, but not after a year (în 2021 luni)
    const next = match.context.after();
    const year = number.integer.length === 4 && !number.grouped && isYearValue(n);
    const noun = next !== "" && firstIsLower(next) && NOUNS.has(normalized(next));
    return this.readNumber(number, match) + (takesDe(n) && noun && !year ? " de" : "");
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 14.04.2022: paisprezece aprilie două mii douăzeci și doi; 1.12.1918: întâi decembrie
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 4) {
      // 21/11-18/12: douăzeci și unu noiembrie – optsprezece decembrie
      return (
        `${cardinal(day, Form.DAY)} ${MONTHS[Number(month) - 1]}` +
        this.joiners().range +
        `${cardinal(value(numbers[2]), Form.DAY)} ${MONTHS[Number(value(numbers[3])) - 1]}`
      );
    }
    if (numbers.length === 2 && match.separator === "/") {
      // 23/09, without a year (see DatePattern)
      return `${cardinal(day, Form.DAY)} ${MONTHS[Number(month) - 1]}`;
    }
    if (numbers.length < 3 || day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    return `${cardinal(day, Form.DAY)} ${MONTHS[Number(month) - 1]} ${cardinal(value(numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // Legea nr. 55/2020, OUG 114/2018: numărul cincizeci și cinci din două mii douăzeci
    const previous = normalized(match.context.before());
    if (match.numbers.length === 2 && ACT_WORDS.has(previous)) {
      return `${cardinal(a)} din ${cardinal(b)}`;
    }
    // 21/22 mai: two days of one month, one after the other; în noaptea de 25/26 februarie: și
    if (
      match.numbers.length === 2 &&
      a >= 1n &&
      a <= 31n &&
      b >= 1n &&
      b <= 31n &&
      isMonth(normalized(match.context.after()))
    ) {
      const night = NIGHT_WORDS.has(normalized(match.context.before(2)));
      return cardinal(a, Form.DAY) + (night ? " și " : " ") + cardinal(b, Form.DAY);
    }
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return named;
    }
    // Seasons and school years: 2022/2023, 2023/24
    const total = match.numbers.length;
    const first = match.numbers[total - 2].integer;
    const second = match.numbers[total - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years) {
      return cardinal(a) + this.joiners().range + cardinal(b);
    }
    // 3/5: trei cincimi; 1/10: o zecime; 21/100: douăzeci și unu de sutimi
    const denominator = DENOMINATORS.get(b);
    if (a < b && denominator !== undefined) {
      return count(a, denominator);
    }
    return `${cardinal(a)} pe ${cardinal(b)}`; // 50/7: cincizeci pe șapte
  }

  protected override readTime(match: Match): string | undefined {
    const numbers = match.numbers;
    const previous = normalized(match.context.before());
    if (numbers.length === 3) {
      // ora 14:30:15 is a clock; 2:05:30 a duration: două ore, cinci minute și treizeci de secunde
      const h = value(numbers[0]);
      const m = value(numbers[1]);
      const s = value(numbers[2]);
      if (m > 59n || s > 59n) {
        return undefined;
      }
      const seconds = s ? ` și ${count(s, UNITS["s"])}` : "";
      if (HOUR_WORDS.has(previous)) {
        return hour(h, m) + seconds;
      }
      const parts: string[] = [];
      if (h) {
        parts.push(count(h, UNITS["h"]));
      }
      if (m) {
        parts.push(count(m, UNITS["min"]));
      }
      const words = join(parts, ", ");
      return words === "" ? count(s, UNITS["s"]) : words + seconds;
    }
    // 14.30 only after ora or la: otherwise a number (14.300 is grouped), and la 3.50 lei is money
    const next = match.context.after();
    const dot = match.separator === ".";
    if (
      numbers.length === 2 &&
      (!fitsClock(match) ||
        (dot && (!TIME_WORDS.has(previous) || Object.hasOwn(CURRENCIES, next) || Object.hasOwn(UNITS, next))))
    ) {
      return undefined;
    }
    return hour(value(numbers[0]), numbers.length === 2 ? value(numbers[1]) : 0n);
  }

  protected override readOrdinal(match: Match): string | undefined {
    // al 2-lea, al XIX-lea: al doilea; a 2-a, a III-a: a doua
    const n = value(match.numbers[0]);
    return match.suffix === "-lea" ? masculineOrdinal(n) : feminineOrdinal(n);
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    // Pilonul II, mark II, locul II: a numeral of two letters or more up to XX is the cardinal anywhere else (not XXX)
    const numeral = match.text;
    if (role === undefined && n <= 20n && numeral.length >= 2 && [...numeral].every((c) => "IVX".includes(c))) {
      return cardinal(n);
    }
    if (role === undefined) {
      return undefined;
    }
    switch (role) {
      case RomanRole.NAME: // Carol I: Carol întâi; Carol II: Carol al doilea; Elisabeta II: Elisabeta a doua
        if (n === 1n) {
          return "întâi";
        }
        return FEMININE_NAMES.has(match.context.before()) ? `a ${feminineOrdinal(n)}` : `al ${masculineOrdinal(n)}`;
      case RomanRole.BEFORE: // secolul douăzeci, Liga întâi, capitolul trei
        return n === 1n ? "întâi" : cardinal(n);
      default:
        return undefined;
    }
  }

  protected override readDecade(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    return n ? cardinal(n) : undefined; // anii '90: anii nouăzeci
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // 5 lei, 20 lei: cinci lei, douăzeci de lei; 12,50 lei: doisprezece lei și cincizeci de bani; 5 mil. euro:
    // cinci milioane de euro
    const currency = CURRENCIES[match.unit];
    if (match.scale !== "") {
      return `${this.#scaled(number, match)} de ${currency.many}`;
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const cent = Object.hasOwn(CENTS, currency.one) ? CENTS[currency.one] : undefined;
    const n = parseValue(amount.integer === "" ? "0" : amount.integer);
    if (n === undefined || (amount.fraction !== "" && (amount.fraction.length !== 2 || cent === undefined))) {
      return `${this.readNumber(number, match)} ${currency.many}`; // 20,5 CHF: virgulă cinci, as written
    }
    const cents = parseValue(amount.fraction) ?? 0n;
    if (cents === 0n) {
      return count(n, currency);
    }
    const words = count(cents, cent!);
    return n ? `${count(n, currency)} și ${words}` : words;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return this.#scaled(number, match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} la sută`; // doi la sută, douăzeci la sută
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    if (match.unit === "s" && match.context.tail()[0] === "-") {
      return undefined; // 1844 s-au: the pronoun s- (se) before a verb, not seconds
    }
    const words = this.#counted(number, match, UNITS[match.unit]);
    // 5x: de cinci ori, but o dată
    return match.unit === "x" && !words.startsWith("o ") ? `de ${words}` : words;
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 45°30': patruzeci și cinci de grade treizeci de minute
    return join(match.numbers.map((number, i) => count(value(number), UNITS[i === 0 ? "°" : i === 1 ? "min" : "s"])));
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // A pair of goals in a text of sport is a score (a câștigat cu 2-1); the word before the range is before(2),
    // since before(1) is its first number
    const previous = normalized(match.context.before(2));
    const unit = normalized(match.context.after(2));
    const time = previous === "anii" || TIME_NOUNS.has(unit) || NOUNS.has(unit) || isMonth(unit);
    const small = from.integer.length <= 2 && to.integer.length <= 2 && !time;
    const score =
      isScore(match, SPORT_WORDS) ||
      (small &&
        (mentions(match.context, SPORT_WORDS) || previous === "cu" || previous === "scorul" || previous === "scor"));
    return score ? this.joiners().score : this.joiners().range;
  }

  // A number with a noun: doi kilometri, douăzeci de kilometri; a decimal takes no "de" (doi virgulă cinci kilometri)
  #counted(number: Numeral, match: Match, noun: Noun): string {
    // 2,00 kg reads as 2 kg: două kilograme, douăzeci de kilograme
    const n = parseValue(number.integer);
    if (n === undefined || !/^0*$/.test(number.fraction)) {
      return `${this.readNumber(number, match)} ${noun.many}`;
    }
    return count(n, noun);
  }

  // An amount with its scale: trei milioane, doi virgulă cinci miliarde, douăzeci de mii
  #scaled(number: Numeral, match: Match): string {
    return this.#counted(number, match, SCALES[match.scale]);
  }
}

// The form of a number in its match: by its unit, currency, or scale, or by the words around a plain number
function formIn(match: Match, n: bigint): Form {
  switch (match.kind) {
    case Kind.UNIT:
      return formOf(UNITS[match.unit].gender);
    case Kind.MONEY:
      return formOf(match.scale === "" ? CURRENCIES[match.unit].gender : SCALES[match.scale].gender);
    case Kind.SCALE:
      return formOf(SCALES[match.scale].gender);
    case Kind.NUMBER:
      return cuesOf(match, n);
    default:
      return Form.ALONE;
  }
}

// ora două, ora unu, ora paisprezece și treizeci, ora nouă și cinci minute
function hour(h: bigint, m: bigint): string {
  const words = cardinal(h, Form.HOUR);
  if (m === 0n) {
    return words;
  }
  return `${words} și ` + (m < 10n ? count(m, UNITS["min"]) : cardinal(m, Form.NEUTER));
}

let instance: Romanian | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Romanian());
}
