import { type RomanCues, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import { keysOf } from "../../numbers/formats.ts";
import { Kind, match as matchOf, type Match, type Numeral, numeral } from "../../numbers/match.ts";
import {
  CoordinatePattern,
  DatePattern,
  DotOrdinalPattern,
  Pattern,
  PhonePattern,
  PrimePattern,
  RomanPattern,
  SuffixPattern,
  OrdinalRangePattern,
} from "../../numbers/patterns.ts";
import { primeFormat } from "../../numbers/formats.ts";
import {
  codeValue,
  digitsAt,
  fitsClock,
  fractionOf,
  isScore,
  isSpokenDigits,
  isYearValue,
  mentions,
  numbersAt,
  parseValue,
  romanRole,
  RomanRole,
  spacedSuffix,
  value,
  followsStem,
  isNationalPhone,
} from "../../numbers/scanning.ts";
import { Context, PUNCTUATION, stripped, firstWords, lastWords, wordsUntil } from "../../text/context.ts";
import {
  digitsEnd,
  isClearAfter,
  isClearBefore,
  isDigitAfter,
  join,
  type Keys,
  keysAt,
  skipSpace,
} from "../../text/scan.ts";
import { contains, size, startsWith, str, toLower, type Text } from "../../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLower, isSpace, isUpper, toUpper } from "../../text/unicode.ts";
import { Case, Gender } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ACCUSATIVE_PREPOSITIONS,
  ARC_SECOND,
  ADJECTIVE_ENDINGS,
  BILLION,
  TRILLION,
  CHARACTERS,
  COMBINING,
  COMMON_NAMES,
  COORDINATORS,
  COUNT_ENDINGS,
  COUNT_NOUNS,
  CURRENCIES,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  DENOMINATORS,
  DIGITS,
  FEW,
  HALVES,
  SECOND,
  HOUR,
  HOUR_NOUNS,
  HUNDRED,
  HUNDREDTHS,
  INSTRUMENTALS,
  JOINERS,
  LABEL_NOUNS,
  MILLION,
  MONTHS,
  NOTATION,
  NOT_NOUNS,
  NOUN_ADJECTIVE_ENDINGS,
  NOUN_STEMS,
  feminine,
  NOUNS_BY_FORM,
  type Noun,
  ONE,
  ONES,
  ORDINAL_ENDINGS,
  ORDINAL_HUNDREDS,
  ORDINAL_NOUNS,
  ORDINAL_ONES,
  ORDINAL_TENS,
  PARTICLES,
  SIGN_PREPOSITIONS,
  PERCENT,
  PHONE_FORMATS,
  PHONE_WORDS,
  PLURAL_NOUNS,
  PREPOSITION_CASES,
  RATIO_WORDS,
  REGNAL_NAMES,
  ROMAN_BEFORE,
  SCALE_WORDS,
  SCALES,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  THOUSAND,
  TIME_WORDS,
  UNITS,
  WEEKDAYS,
  YEAR_FORMAT,
  YEAR_SUFFIXES,
  YEAR_WORDS,
  YEARS,
  ZERO,
} from "./constants.ts";

function direct(c: Case): boolean {
  return c === Case.NOMINATIVE || c === Case.ACCUSATIVE;
}

// 2, 3, 4, 22, 103: a count whose noun is a nominative plural (dva roky), not a genitive one (pět let)
function few(n: bigint): boolean {
  return n % 10n >= 2n && n % 10n <= 4n && (n % 100n < 12n || n % 100n > 14n);
}

// The last code point of a word
function last(word: string): string {
  const points = [...word];
  return points[points.length - 1] ?? "";
}

// ------------------------
// ----- Number words -----
// ------------------------

// The form of a noun after a number: 1, 2-4 and 5+ in the nominative and accusative (but 22 like 5: dvacet dva korun,
// except tisíce), the plural of the case otherwise, and the genitive singular after a decimal (dvě celé pět procenta)
function form(noun: Noun, n: bigint, c: Case, fraction = false): string {
  if (fraction) {
    return noun.singular[Case.GENITIVE];
  }
  if (n === 1n) {
    return noun.singular[c];
  }
  if (direct(c)) {
    return noun.plural[few(n) && (n < 5n || noun === THOUSAND) ? Case.NOMINATIVE : Case.GENITIVE];
  }
  return noun.plural[c];
}

// The gender a number takes from its noun: none before a genitive plural after 22 and the like (dvacet dva korun)
function genderFor(noun: Noun, n: bigint, c: Case): Gender | undefined {
  return few(n) && n > 20n && direct(c) && noun !== THOUSAND ? undefined : noun.gender;
}

// 1 to 19: inside a larger number, 1 is "jedna" in every gender and case (dvacet jedna let), and 2 is "dva" (dvacet
// dva korun)
function small(n: bigint, c: Case, g: Gender | undefined, inside: boolean): string {
  if (n === 1n) {
    // dvaceti jedné korun: inside a number, 1 declines with a feminine noun
    const declines = !inside || (g === Gender.FEMININE && !direct(c));
    return declines ? ONE[g ?? Gender.FEMININE][c] : "jedna";
  }
  if (n === 2n && direct(c) && g !== undefined && g !== Gender.MASCULINE && !inside) {
    return "dvě";
  }
  if (n <= 4n) {
    return FEW[Number(n) - 2][c];
  }
  return ONES[Number(n)][direct(c) ? 0 : 1];
}

// dvě stě, tři sta, pět set; dvou set, dvěma stům, dvěma sty, dvou stech
function hundreds(h: bigint, c: Case): string {
  const noun =
    c === Case.DATIVE
      ? "stům"
      : c === Case.INSTRUMENTAL
        ? "sty"
        : c === Case.LOCATIVE
          ? "stech"
          : !direct(c) || h >= 5n
            ? "set"
            : h === 2n
              ? "stě"
              : "sta";
  return `${cardinal(h, c, Gender.FEMININE)} ${noun}`;
}

function belowThousand(n: bigint, c: Case, g: Gender | undefined, inside: boolean): string {
  const words: string[] = [];
  const h = n / 100n;
  const r = n % 100n;
  if (h) {
    // při sto osmdesáti, k sto šedesáti: 100 before more stays "sto" where it alone is "stu"
    const sto = r !== 0n && (c === Case.DATIVE || c === Case.LOCATIVE);
    words.push(h === 1n ? (sto ? HUNDRED[0] : HUNDRED[c]) : hundreds(h, c));
  }
  const tens = r >= 20n ? r / 10n : 0n;
  const ones = r >= 20n ? r % 10n : r;
  if (tens) {
    words.push(TENS[Number(tens)][direct(c) ? 0 : 1]);
  }
  if (ones) {
    words.push(small(ones, c, g, inside || h !== 0n || tens !== 0n));
  }
  return join(words);
}

const SCALE_NOUNS: ReadonlyArray<readonly [bigint, Noun]> = [
  [1000000000000n, TRILLION],
  [1000000000n, BILLION],
  [1000000n, MILLION],
  [1000n, THOUSAND],
];

// Every part of a number declines: do dvou tisíc pěti set korun, s dvaceti pěti body
function cardinal(n: bigint, c: Case = Case.NOMINATIVE, g?: Gender): string {
  if (n === 0n) {
    return ZERO[c];
  }
  const parts: string[] = [];
  for (const [scale, noun] of SCALE_NOUNS) {
    const q = n / scale;
    n %= scale;
    if (q) {
      // tisíc, but jeden milion, jeden bilion
      parts.push(
        q === 1n && noun !== MILLION && noun !== TRILLION
          ? form(noun, 1n, c)
          : `${cardinal(q, c, genderFor(noun, q, c))} ${form(noun, q, c)}`,
      );
    }
  }
  if (n) {
    parts.push(belowThousand(n, c, g, parts.length > 0));
  }
  return join(parts);
}

// A year: from 1400 to 1999 in hundreds, devatenáct set třicet devět; else as a number, dva tisíce dvanáct, tisíc
// tři sta čtyřicet šest
function year(n: bigint): string {
  if (n >= 1400n && n < 2000n) {
    return `${cardinal(n / 100n)} set` + (n % 100n ? ` ${cardinal(n % 100n)}` : "");
  }
  return cardinal(n);
}

// An ordinal word (in the masculine nominative) with the ending of a case and gender: druhý -> druhé, třetí -> třetí
function inflected(word: string, c: Case, g: Gender, plural: boolean): string {
  const soft = word.endsWith("í");
  const stem = word.slice(0, -1);
  if (plural && g !== Gender.NEUTER && direct(c)) {
    return stem + (soft ? "í" : "é"); // třicáté narozeniny, but šedesátá léta
  }
  return stem + ORDINAL_ENDINGS[soft ? 1 : 0][plural ? 3 : g][c];
}

// Every part of an ordinal declines: dvacátého osmého, ve čtyřicátém osmém
function ordinal(n: bigint, c: Case = Case.NOMINATIVE, g: Gender = Gender.MASCULINE, plural = false): string {
  if (n >= 1000000n) {
    return cardinal(n); // ponytail: no ordinals of millions, which don't occur in text
  }
  const words: string[] = [];
  if (n >= 1000n) {
    words.push(inflected((n < 2000n ? "" : combining(n / 1000n)) + "tisící", c, g, plural));
  }
  const h = (n % 1000n) / 100n;
  const r = n % 100n;
  // 111. ročník: sto jedenáctý, the hundreds a cardinal before the rest; 100. stý
  if (h) {
    words.push(
      r
        ? belowThousand(h * 100n, Case.NOMINATIVE, undefined, false)
        : inflected(ORDINAL_HUNDREDS[Number(h)], c, g, plural),
    );
  }
  if (r >= 20n) {
    words.push(inflected(ORDINAL_TENS[Number(r / 10n)], c, g, plural));
  }
  if (r % (r >= 20n ? 10n : 100n) || words.length === 0) {
    words.push(inflected(ORDINAL_ONES[Number(r >= 20n ? r % 10n : r)], c, g, plural));
  }
  return join(words);
}

// The form of a number inside a compound word: pětiletý, pětadvacetiletý, stoletý, dvoudenní
function combining(n: bigint): string {
  if (n < 5n) {
    return n ? COMBINING[Number(n)] : "nula";
  }
  if (n === 100n || n === 1000n) {
    return n === 100n ? "sto" : "tisíci";
  }
  // 21 to 99 the other way round, as one word: jednadvacetiletý, třiačtyřicetiletý
  const r = n % 10n;
  if (n > 20n && n < 100n && r) {
    return DIGITS[Number(r)] + (r === 1n ? "" : "a") + TENS[Number(n / 10n)][1];
  }
  return cardinal(n, Case.GENITIVE).replaceAll(" ", "");
}

function digits(text: string): string {
  return join([...text].map((c) => DIGITS[c.charCodeAt(0) - 48]));
}

// 2,5: dvě celé pět; 1,05: jedna celá nula pět; 0,4: nula celá čtyři; 31,1: třicet jedna celá jedna; a
// longer fraction digit by digit. In the genitive, dative, locative, and instrumental every part declines: kolem
// dvanácti celých pěti, k šesti celým devíti, s osmdesáti osmi celými padesáti pěti
function decimal(number: Numeral, grammaticalCase: Case = Case.NOMINATIVE, version = false): string {
  // do nula celá nula pět
  const c = grammaticalCase === Case.ACCUSATIVE || value(number) === 0n ? Case.NOMINATIVE : grammaticalCase;
  const n = value(number);
  const fraction = number.fraction;
  // Bluetooth 5.3, iOS 18.1: a version, pět tečka tři
  if (number.decimalMark === "." && version) {
    return (
      `${cardinal(n)} tečka ` +
      (fraction[0] === "0" || fraction.length > 3 ? digits(fraction) : cardinal(parseValue(fraction) ?? 0n))
    );
  }
  const one = n <= 1n || (n % 10n === 1n && n % 100n !== 11n);
  const whole =
    c === Case.INSTRUMENTAL
      ? one
        ? " celou"
        : " celými"
      : c === Case.NOMINATIVE
        ? one
          ? " celá"
          : few(n)
            ? " celé"
            : " celých"
        : one
          ? " celé"
          : c === Case.DATIVE
            ? " celým"
            : " celých";
  // dvacet dvě celé: the whole part agrees with celá, inside a larger number too
  let integer = cardinal(n, c, Gender.FEMININE);
  if (c === Case.NOMINATIVE && integer.endsWith(" dva")) {
    integer = `${integer.slice(0, -3)}dvě`;
  }
  const words = [integer + whole];
  if (fraction.length > 3) {
    words.push(digits(fraction));
    return join(words);
  }
  let zeros = 0;
  while (zeros < fraction.length && fraction[zeros] === "0") {
    zeros++;
  }
  for (let i = 0; i < zeros; ++i) {
    words.push("nula");
  }
  if (zeros < fraction.length) {
    words.push(cardinal(parseValue(fraction) ?? 0n, c, Gender.FEMININE));
  }
  return join(words);
}

// 8,5 roku: osm a půl, before a noun of HALVES in its genitive singular; 0,5 libry: půl
function half(number: Numeral, noun: string, c: Case): string | undefined {
  const gender = HALVES.get(noun.split(" ")[0]);
  if (number.fraction !== "5" || gender === undefined) {
    return undefined;
  }
  const n = value(number);
  return n === 0n ? "půl" : `${cardinal(n, c, gender)} a půl`;
}

// A number with the noun it counts, both in a case: dvě koruny, do pěti kilometrů, dvě celé pět procenta
function amount(number: Numeral, noun: Noun, c: Case): string {
  if (number.fraction !== "") {
    const counted = form(noun, 0n, c, true);
    return `${half(number, counted, c) ?? decimal(number, c)} ${counted}`;
  }
  const n = parseValue(number.integer);
  const words =
    n === undefined || isSpokenDigits(number, 7) ? digits(number.integer) : cardinal(n, c, genderFor(noun, n, c));
  return `${words} ${form(noun, value(number), c)}`;
}

// -------------------
// ----- Context -----
// -------------------

function lower(word: Text): string {
  return toLower(str(stripped(word)));
}

// A written number: 13, 1,5, 2.000, -4, 09:00
function isNumeral(word: string): boolean {
  let points = [...word];
  if (points.length > 0 && (points[0] === "-" || points[0] === "+" || points[0] === "−")) {
    points = points.slice(1);
  }
  return (
    points.length > 0 &&
    isDigit(points[0]) &&
    points.every((c) => isDigit(c) || c === "," || c === "." || c === ":" || c === "/")
  );
}

// A word between a preposition and the number it governs: a particle (do téměř 2000) or an adjective agreeing with the
// number (za posledních 60 let, k jubilejnímu 50. ročníku)
function skipped(word: string): boolean {
  return PARTICLES.has(word) || (size(word) > 3 && ADJECTIVE_ENDINGS.some((ending) => word.endsWith(ending)));
}

// The word governing the case of a number: the one before it, past skipped words and the earlier numbers it is listed
// with (mezi 13 a 9, od 5 do 10, v 17., 18. a 19. patře, v 17 letech a 37 dnech)
function governor(context: Context): string {
  // A word opening a parenthesis ends the phrase: generace Z (18 až 29 let)
  const opens = (k: number): boolean => {
    const raw = lastWords(context.head(), k);
    return k > 0 && raw.length === k && raw[0][0] === "(";
  };
  let k = 1;
  while (skipped(context.before(k)) && !opens(k)) {
    k++;
  }
  const listed = COORDINATORS.has(context.before(k));
  if (listed && (isNumeral(context.before(k + 1)) || isNumeral(context.before(k + 2)))) {
    k += isNumeral(context.before(k + 1)) ? 2 : 3;
    while ((skipped(context.before(k)) || isNumeral(context.before(k))) && !opens(k)) {
      k++;
    }
  }
  // se asi 2 km: "se" before a word without a sibilant is the reflexive pronoun (but se zhruba 20 lidmi)
  const next = k > 1 ? context.before(k - 1) : "";
  if (context.before(k) === "se" && next !== "" && !isNumeral(next) && !"sšzž".includes(next[0])) {
    return "";
  }
  return opens(k - 1) ? "" : context.before(k);
}

// The word after a number, which it may count, past the end of a range it starts (2 až 3 hodiny); none after a
// punctuation mark, or before another number (a score: 3 1)
function nextWord(context: Context, written = false): string {
  const tail = context.tail();
  if (tail.length > 0 && contains(PUNCTUATION, tail[0])) {
    return "";
  }
  let i = 0;
  const words = wordsUntil(tail, (window) => {
    i = 0;
    while (
      i + 1 < window.length &&
      (COORDINATORS.has(lower(window[i])) || lower(window[i]) === "do") &&
      isNumeral(str(stripped(window[i + 1])))
    ) {
      i += 2;
    }
    return i + 1 < window.length;
  });
  if (i >= words.length || isNumeral(str(stripped(words[i])))) {
    return "";
  }
  return written ? str(stripped(words[i])) : lower(words[i]);
}

// The gender of the unit a range ends in, when its end is read already: 1 až minus čtyři stupně Celsia
const RANGE_UNITS: ReadonlyMap<string, Gender> = (() => {
  const forms = new Map<string, Gender>();
  for (const noun of Object.values(UNITS)) {
    for (const form of [...noun.singular, ...noun.plural]) {
      const word = form.split(" ")[0];
      if (!forms.has(word)) {
        forms.set(word, noun.gender);
      }
    }
  }
  return forms;
})();

function rangeUnit(context: Context): Gender | undefined {
  const words = firstWords(context.tail(), 6);
  if (words.length === 0 || !COORDINATORS.has(lower(words[0]))) {
    return undefined;
  }
  for (let i = 1; i < Math.min(words.length, 6); ++i) {
    const gender = RANGE_UNITS.get(lower(words[i]));
    if (gender !== undefined) {
      return gender;
    }
  }
  return undefined;
}

// The noun of NOUNS a form belongs to, if every noun with that form has one gender and animacy: hráče (hráč), but
// not dílu (díl, dílo)
function known(form: string): Noun | undefined {
  const nouns = NOUNS_BY_FORM.get(form);
  if (
    nouns === undefined ||
    nouns.some((noun) => noun.gender !== nouns[0].gender || noun.animate !== nouns[0].animate)
  ) {
    return undefined;
  }
  return nouns[0];
}

// The gender of the noun after a number, for 1 and 2 (jedna koruna, dvě eura), from NOUNS, known stems and else its
// ending; none if nothing says it (jedna, dva)
function genderOf(noun: string, c: Case, one: boolean): Gender | undefined {
  if (size(noun) < 3 || !isAlpha(String.fromCodePoint(noun.codePointAt(0)!)) || NOT_NOUNS.has(noun)) {
    return undefined;
  }
  const entry = known(noun);
  if (entry !== undefined) {
    return entry.gender;
  }
  for (const [stem, gender] of NOUN_STEMS) {
    if (noun.startsWith(stem)) {
      return gender;
    }
  }
  if (noun.endsWith("ost")) {
    return Gender.FEMININE;
  }
  const end = last(noun);
  if (!direct(c)) {
    // jedné koruny, jednou hodinou; else jednoho, jednomu, jedním, jednom
    const feminine =
      (c === Case.GENITIVE && (end === "y" || end === "i")) || (c === Case.INSTRUMENTAL && noun.endsWith("ou"));
    return feminine ? Gender.FEMININE : Gender.MASCULINE;
  }
  if (!one) {
    // dvě eura, dvě století; dva roky
    return end === "a" || end === "í" ? Gender.NEUTER : Gender.MASCULINE;
  }
  if (end === "a" || end === "e" || (c === Case.ACCUSATIVE && end === "u")) {
    return Gender.FEMININE;
  }
  if (end === "o" || end === "í" || noun.endsWith("um")) {
    return Gender.NEUTER;
  }
  return isAlpha(end) && !contains("aeiouyáéíóúůýě", end) ? Gender.MASCULINE : undefined;
}

// A noun that a number counts, which makes a year-like number a count: do 2000 korun, but od 2015 působí
function counts(noun: string): boolean {
  return COUNT_NOUNS.has(noun) || COUNT_ENDINGS.some((ending) => noun.endsWith(ending));
}

// A year rather than a count: 2015, v roce 2022, but not 2000 korun
function isYear(number: Numeral, context: Context, noun: string): boolean {
  const year = number.integer.length === 4 && !number.grouped && isYearValue(value(number));
  return YEAR_WORDS.has(context.before()) || (year && !counts(noun));
}

// Whether a number is listed with a later one, right after it or after its noun: mezi 13 a 9, mezi 9 hodinami a 14
// (the later one may be read already: mezi 13 až devíti stupni)
function listedAfter(context: Context): boolean {
  return firstWords(context.tail(), 2)
    .slice(0, 2)
    .some((word) => COORDINATORS.has(lower(word)));
}

// až po 20-30 °C: "po" after "až" is "up to", with an accusative (but po 30 kusech)
function upTo(context: Context): boolean {
  for (let k = 1; k < 5; ++k) {
    if (context.before(k) === "po") {
      return context.before(k + 1) === "až";
    }
  }
  return false;
}

// The case of a plain number, from the preposition before it: do pěti let, s dvaceti body, v pěti zemích, v pět hodin
function numberCase(context: Context, number: Numeral, noun: string): Case {
  let preposition = governor(context);
  // kromě toho se 37: "se" before a number not said with a sibilant is the reflexive pronoun, unless an instrumental
  // follows (se sedmi, se 42 pasažéry)
  const instrumental = noun.endsWith("y") || noun.endsWith("mi");
  if (preposition === "se" && !instrumental && !contains("sšzž", cardinal(value(number))[0])) {
    preposition = "";
  }
  // na dobu 4 let: 2 to 4 before "let", not "roky", is a genitive
  if (noun === "let" && value(number) >= 2n && value(number) <= 4n) {
    return Case.GENITIVE;
  }
  const c = PREPOSITION_CASES.get(preposition);
  if (isYear(number, context, noun)) {
    return Case.NOMINATIVE; // v roce 2014, od 2015
  }
  if (c === undefined) {
    // Without a preposition, the case of the noun it counts: vyhověl 60 žádostem, vede 60 procenty
    // (but více než 100 tisícům zákazníkům: the scale word agrees, not the number)
    const many =
      value(number) !== 1n &&
      size(noun) > 3 &&
      !noun.startsWith("tisíc") &&
      !noun.startsWith("milion") &&
      !noun.startsWith("miliard");
    if (
      many &&
      (noun.endsWith("ům") || noun.endsWith("ám") || (size(noun) > 4 && noun.endsWith("em") && !COUNT_NOUNS.has(noun)))
    ) {
      return Case.DATIVE;
    }
    if (many && (noun.endsWith("ami") || noun.endsWith("emi") || INSTRUMENTALS.has(noun))) {
      return Case.INSTRUMENTAL;
    }
    // přičtení 20 bodů, vytvoření 200 míst: after a verbal noun, the genitive of a count (but vedení 3:1)
    const previous = context.before();
    if ((previous.endsWith("ení") || previous.endsWith("ání")) && size(noun) > 2 && noun !== "krát") {
      return Case.GENITIVE;
    }
    // respondentů starších 15 let: an adjective in the genitive after a noun in the genitive
    if ((previous.endsWith("ích") || previous.endsWith("ých")) && context.before(2).endsWith("ů")) {
      return Case.GENITIVE;
    }
    return Case.NOMINATIVE;
  }
  // patří mezi 10 nejlepších: among, but mezi 13 a 9 °C
  if (preposition === "mezi" && context.before() === "mezi" && !listedAfter(context)) {
    return Case.ACCUSATIVE;
  }
  if (preposition === "za" || (preposition === "po" && upTo(context))) {
    return Case.ACCUSATIVE;
  }
  if (ACCUSATIVE_PREPOSITIONS.has(preposition)) {
    // v pěti zemích, v jednom případě, but v pět hodin, na dva roky, na jednu hodinu
    const plural =
      noun.endsWith("ech") ||
      noun.endsWith("ích") ||
      noun.endsWith("ách") ||
      (noun.endsWith("ých") && preposition !== "na"); // o 170 zraněných, but na 145 mrtvých
    // na 10 nejbrutálnějších vtípků, o 25 nových básní: an adjective before a noun in no locative plural (but -ích
    // may be the noun itself: ve 13 krajích)
    const adjective = noun.endsWith("ých") || noun.endsWith("ích");
    const second = toLower(context.after(2));
    const locativeAfter = size(second) < 3 || ["ech", "ích", "ách", "ých"].some((end) => second.endsWith(end));
    const locative = plural && !(adjective && (second.endsWith("ů") || (noun.endsWith("ých") && !locativeAfter)));
    const end = last(noun);
    const singular =
      value(number) === 1n &&
      noun !== "" &&
      contains("ěeiu", end) &&
      !(end === "u" && genderOf(noun, Case.ACCUSATIVE, true) === Gender.FEMININE);
    // v 51 ze 153: one part of a whole, in the locative
    const part = (noun === "z" || noun === "ze") && preposition.startsWith("v");
    return locative || singular || part ? Case.LOCATIVE : Case.ACCUSATIVE;
  }
  return c;
}

// The case of an amount: v pěti procentech, o pět procent, po deseti kilometrech, do pěti korun
function amountCase(context: Context): Case {
  const preposition = governor(context);
  const c = PREPOSITION_CASES.get(preposition);
  if (c === undefined) {
    return Case.NOMINATIVE;
  }
  // od -2,5 °C po 2,5 °C: "po" ending a range is "up to", with an accusative
  const rangeEnd =
    preposition === "po" && (upTo(context) || [2, 3, 4, 5, 6, 7, 8].some((k) => context.before(k) === "od"));
  if (preposition === "na" || preposition === "o" || preposition === "za" || rangeEnd) {
    return Case.ACCUSATIVE;
  }
  return c;
}

// The case of a clock time: ve čtrnáct třicet, od devíti hodin, k osmi hodinám
function timeCase(context: Context): Case {
  const preposition = governor(context);
  const c = PREPOSITION_CASES.get(preposition);
  if (c === undefined) {
    return Case.NOMINATIVE;
  }
  return ACCUSATIVE_PREPOSITIONS.has(preposition) ? Case.ACCUSATIVE : c; // v jednu patnáct
}

// The case and gender an ordinal agrees with
interface Agreement {
  grammaticalCase: Case;
  gender: Gender;
  plural: boolean;
}

function agreement(grammaticalCase: Case, gender: Gender, plural = false): Agreement {
  return { grammaticalCase, gender, plural };
}

// The cases a word governs a noun in, likeliest first: ve 13. minutě (locative), do 48. kola (genitive)
function casesAfter(word: string): Case[] {
  if (word === "v" || word === "ve" || word === "na" || word === "o" || word === "po") {
    return [Case.LOCATIVE, Case.ACCUSATIVE];
  }
  if (word === "za") {
    return [Case.ACCUSATIVE, Case.INSTRUMENTAL];
  }
  const c = PREPOSITION_CASES.get(word);
  if (c !== undefined) {
    return [c];
  }
  return [Case.NOMINATIVE, Case.GENITIVE, Case.ACCUSATIVE, Case.INSTRUMENTAL, Case.LOCATIVE, Case.DATIVE];
}

// The first of the likely cases that is possible, else the first possible one
function pick(likely: readonly Case[], possible: readonly Case[]): Case {
  for (const c of likely) {
    if (possible.includes(c)) {
      return c;
    }
  }
  return possible[0];
}

// The forms of the nouns of ORDINAL_NOUNS and of YEARS, each with its case, gender and number
const ORDINAL_FORMS: ReadonlyMap<string, readonly Agreement[]> = (() => {
  const result = new Map<string, Agreement[]>();
  const add = (form: string, found: Agreement): void => {
    const list = result.get(form);
    if (list) {
      list.push(found);
    } else {
      result.set(form, [found]);
    }
  };
  for (const noun of ORDINAL_NOUNS) {
    noun.singular.forEach((form, c) => add(form, agreement(c as Case, noun.gender)));
  }
  YEARS.plural.forEach((form, c) => add(form, agreement(c as Case, Gender.NEUTER, true)));
  for (const noun of PLURAL_NOUNS) {
    noun.plural.forEach((form, c) => add(form, agreement(c as Case, noun.gender, true)));
  }
  return result;
})();

// The case and gender of a noun after an ordinal: a known form, else its ending
function nounAgreement(noun: string, likely: readonly Case[]): Agreement {
  const known = ORDINAL_FORMS.get(noun);
  if (known) {
    for (const c of likely) {
      const found = known.find((a) => a.grammaticalCase === c);
      if (found) {
        return found;
      }
    }
    return known[0];
  }
  if (noun.endsWith("ou")) {
    return agreement(pick(likely, [Case.INSTRUMENTAL, Case.ACCUSATIVE]), Gender.FEMININE);
  }
  if (noun.endsWith("em") || noun.endsWith("ím")) {
    return agreement(Case.INSTRUMENTAL, Gender.MASCULINE);
  }
  if (noun.endsWith("ovi")) {
    return agreement(Case.DATIVE, Gender.MASCULINE);
  }
  // 41. tenista: a masculine noun in -a
  if (noun.endsWith("ista")) {
    return agreement(Case.NOMINATIVE, Gender.MASCULINE);
  }
  switch (noun === "" ? " " : last(noun)) {
    case "a":
      return likely[0] === Case.GENITIVE
        ? agreement(Case.GENITIVE, Gender.MASCULINE)
        : agreement(Case.NOMINATIVE, Gender.FEMININE);
    case "o":
      return agreement(pick(likely, [Case.NOMINATIVE, Case.ACCUSATIVE]), Gender.NEUTER);
    case "y":
    case "i":
      return agreement(pick(likely, [Case.GENITIVE, Case.LOCATIVE, Case.DATIVE]), Gender.FEMININE);
    case "e":
    case "ě":
      return agreement(pick(likely, [Case.LOCATIVE, Case.DATIVE, Case.GENITIVE]), Gender.FEMININE);
    case "u": {
      // 122. hráčku, 17. branku: a feminine accusative (but balíku); ročníku is known
      const points = [...noun];
      if (points.length > 3 && noun.endsWith("ku") && !contains("aeiouyáéíóúůýě", points[points.length - 3])) {
        return agreement(
          likely.length > 2
            ? Case.ACCUSATIVE
            : pick(likely, [Case.ACCUSATIVE, Case.GENITIVE, Case.LOCATIVE, Case.DATIVE]),
          Gender.FEMININE,
        );
      }
      const c = pick(likely, [Case.GENITIVE, Case.LOCATIVE, Case.DATIVE, Case.ACCUSATIVE]);
      return agreement(c, c === Case.ACCUSATIVE ? Gender.FEMININE : Gender.MASCULINE);
    }
    case "í":
      return agreement(
        pick(likely, [Case.NOMINATIVE, Case.GENITIVE, Case.LOCATIVE, Case.DATIVE, Case.ACCUSATIVE]),
        Gender.NEUTER,
      );
    default:
      return agreement(pick(likely, [Case.NOMINATIVE, Case.ACCUSATIVE]), Gender.MASCULINE);
  }
}

// Adjective endings which give the case of an ordinal before them: 2. českého kola
const ADJECTIVES: ReadonlyArray<readonly [string, Case, Gender]> = [
  ["ého", Case.GENITIVE, Gender.MASCULINE],
  ["ému", Case.DATIVE, Gender.MASCULINE],
  ["ém", Case.LOCATIVE, Gender.MASCULINE],
  ["ým", Case.INSTRUMENTAL, Gender.MASCULINE],
  ["ího", Case.GENITIVE, Gender.MASCULINE],
  ["ímu", Case.DATIVE, Gender.MASCULINE],
  ["ím", Case.LOCATIVE, Gender.MASCULINE],
  ["ý", Case.NOMINATIVE, Gender.MASCULINE],
  ["á", Case.NOMINATIVE, Gender.FEMININE],
];

// What an ordinal agrees with: the noun after it, or the adjective before that noun (1. české ligy), in the case its
// preposition allows; without one, after a noun it is a genitive (v průběhu 19. století)
function agreementOf(context: Context): Agreement {
  const preposition = governor(context);
  const likely = casesAfter(preposition);
  const previous = preposition;
  // 70. let 13. století, počátkem 20. století: after a noun, a genitive attribute
  // v prvním desetiletí 21. století: a noun in -letí is no adjective
  const attribute =
    previous === "let" ||
    previous.endsWith("letí") ||
    (!PREPOSITION_CASES.has(previous) &&
      size(previous) > 3 &&
      (contains("uyaěeiůň", last(previous)) || previous.endsWith("ch") || previous.endsWith("em")) &&
      !previous.endsWith("la") &&
      !previous.endsWith("lo") &&
      !previous.endsWith("li") &&
      !previous.endsWith("ly"));
  // Moravy a Slezska. 1. vyd.: a full stop ends the noun's phrase
  const head = context.head();
  let end = head.length;
  while (end > 0 && isSpace(head[end - 1])) {
    end--;
  }
  if (attribute && !(end > 0 && head[end - 1] === ".")) {
    likely.unshift(Case.GENITIVE);
  }

  // The noun after it, past adjectives (na 22. ústřední tankové základně), of which one with a telling ending gives the
  // case (2. českého kola)
  let adjective: Agreement | undefined;
  // 11. samostatné gardové brigády, ve 4. cenové: an adjective in -é is no feminine nominative or accusative
  let softE = false;
  const oblique = agreement(pick(likely, [Case.GENITIVE, Case.LOCATIVE, Case.DATIVE]), Gender.FEMININE);
  const words = firstWords(context.tail(), 3);
  for (let k = 0; k < Math.min(words.length, 3); ++k) {
    const written = stripped(words[k]);
    const word = toLower(str(written));
    if (word === "" || !isLower(written[0])) {
      break;
    }
    // A punctuation mark after a word ends the phrase: Případů 1. oddělení, dokáží
    const end = written.length < words[k].length && !contains(PUNCTUATION, words[k][0]);
    if (!end && size(word) > 3 && !ORDINAL_FORMS.has(word)) {
      const found = ADJECTIVES.find(([ending]) => word.endsWith(ending));
      if (found) {
        // v 14. sankčním balíku: -ím is a locative after a preposition of place, else an instrumental
        const c = found[0] === "ím" && !likely.includes(Case.LOCATIVE) ? Case.INSTRUMENTAL : found[1];
        adjective ??= agreement(c, found[2]);
        continue;
      }
      if (word.endsWith("é") || word.endsWith("í")) {
        softE = softE || word.endsWith("é");
        continue;
      }
    }
    if (!adjective) {
      if (softE && size(word) <= 3) {
        return oblique;
      }
      const noun = nounAgreement(word, likely);
      const directFeminine = noun.gender === Gender.FEMININE && !noun.plural && direct(noun.grammaticalCase);
      return softE && directFeminine ? oblique : noun;
    }
    const noun = nounAgreement(word, [adjective.grammaticalCase]);
    return agreement(adjective.grammaticalCase, adjective.gender === Gender.FEMININE ? Gender.FEMININE : noun.gender);
  }
  return adjective ?? (softE ? oblique : nounAgreement(toLower(context.after()), likely));
}

const BE: ReadonlySet<string> = new Set(["je", "jsou", "byl", "byla", "bylo", "byli", "byly", "bude", "budou", "být"]);

const JOINS: ReadonlySet<string> = new Set([",", "a", "až", "do", "nebo", "či", "i", "-", "–"]);

// The context of the ordinal a coordinated one shares its noun with: 12. a 13. dubna, od 10. do 12. května, mezi 28. a
// 36. týdnem
function coordinated(context: Context): Context | undefined {
  const head = context.head();
  const tail = context.tail();
  // The first words of the tail with where they start (six are enough for the checks below)
  const starts: number[] = [];
  const words: Text[] = [];
  for (let i = 0; i < tail.length && words.length < 6;) {
    if (isSpace(tail[i])) {
      i++;
      continue;
    }
    let end = i;
    while (end < tail.length && !isSpace(tail[end])) {
      end++;
    }
    starts.push(i);
    words.push(tail.slice(i, end));
    i = end;
  }
  // 3. útočné a 25. samostatné brigády: an adjective before the join
  const first = words[0];
  const i = first !== undefined && first.length > 3 && (first.at(-1) === "é" || first.at(-1) === "í") ? 1 : 0;
  if (words.length < i + 3 || !JOINS.has(str(words[i]))) {
    return undefined;
  }
  // od soboty 8. do středy 12. června: a day of the week after the join
  const number = i + 1 + (WEEKDAYS.has(lower(words[i + 1])) ? 1 : 0);
  const written = words[number];
  if (
    number + 1 >= words.length ||
    written.length < 2 ||
    written[written.length - 1] !== "." ||
    !written.slice(0, -1).every((c) => isDigit(c))
  ) {
    return undefined;
  }
  const text = [...head, ...context.text(), ...tail];
  const begin = head.length + context.text().length + starts[number];
  return new Context(text, { begin, end: begin + written.length });
}

// 28. října, k 1. lednu: a day before the name of its month, in the case of that form of the month
function monthDate(day: bigint, context: Context): string | undefined {
  const next = toLower(context.after());
  const likely = casesAfter(governor(context));
  if (likely.length > 2) {
    likely.unshift(Case.GENITIVE); // 15. září: patnáctého září
  }
  for (const month of MONTHS) {
    const index = (month as readonly string[]).indexOf(next);
    if (index === -1 || day < 1n || day > 31n) {
      continue;
    }
    for (const c of likely) {
      if (month[c] === next) {
        return ordinal(day, c);
      }
    }
    return ordinal(day, index as Case);
  }
  return undefined;
}

// Karel IV., Karla IV.: the case and gender of each form of a regnal name
const NAMES: ReadonlyMap<string, readonly [Case, Gender]> = (() => {
  const forms = new Map<string, readonly [Case, Gender]>();
  for (const [line, gender] of REGNAL_NAMES) {
    line.split(" ").forEach((form, c) => {
      if (!forms.has(form)) {
        forms.set(form, [c as Case, gender]);
      }
    });
  }
  return forms;
})();

const ROMAN_CUES: RomanCues = { names: new Set(NAMES.keys()), before: new Set(ROMAN_BEFORE), after: new Set() };

// -------------------
// ----- Pattern -----
// -------------------

const ENGLISH_CURRENCIES: Keys = ["US$", "$", "£"];
const UNIT_KEYS: Keys = keysOf(UNITS);
const SCALE_KEYS: Keys = [...keysOf(SCALES), ...keysOf(SCALE_WORDS)];

// 15.století, 9.místo: an ordinal glued to the word after it
class GluedOrdinalPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position) ||
      dot === position ||
      dot + 3 >= text.length ||
      text[dot] !== "." ||
      !text.slice(dot + 1, dot + 4).every(isLower)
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

// 12,'000: thousands after a comma and an apostrophe, dvanáct tisíc
class CommaApostrophePattern extends Pattern {
  constructor() {
    super(Kind.NUMBER);
  }

  match(text: Text, position: number): Match | undefined {
    const comma = digitsEnd(text, position);
    if (
      !isClearBefore(text, position) ||
      comma === position ||
      comma - position > 3 ||
      text[comma] !== "," ||
      text[comma + 1] !== "'" ||
      digitsEnd(text, comma + 2) !== comma + 5
    ) {
      return undefined;
    }
    const span = { begin: position, end: comma + 5 };
    const integer = str(text, position, comma) + str(text, comma + 2, comma + 5);
    return matchOf({ kind: Kind.NUMBER, span, numbers: [numeral({ span, integer, grouped: true })] });
  }
}

// $104,000, $126,924.49, $15.5bn, £60 milionů: a dollar or pound amount with English comma groups, or with a scale
// written out after it. Other amounts are left to the generic patterns.
class EnglishMoneyPattern extends Pattern {
  constructor() {
    super(Kind.MONEY);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position)) {
      return undefined;
    }
    // 12,15$ miliard: the currency after a number, and a scale after both
    for (const number of numbersAt(text, position, NOTATION.groupSeparators, NOTATION.decimalSeparators)) {
      const sign = skipSpace(text, number.span.end);
      for (const currency of keysAt(text, sign, ENGLISH_CURRENCIES)) {
        const scale = skipSpace(text, sign + size(currency));
        for (const key of keysAt(text, scale, SCALE_KEYS)) {
          if (scale > sign + size(currency) && isClearAfter(text, scale + size(key))) {
            return matchOf({
              kind: Kind.MONEY,
              span: { begin: position, end: scale + size(key) },
              numbers: [number],
              unit: currency,
              scale: key,
            });
          }
        }
      }
    }
    for (const currency of keysAt(text, position, ENGLISH_CURRENCIES)) {
      const start = skipSpace(text, position + size(currency));
      const numbers = [
        ...numbersAt(text, start, ",", ".").filter((number) => number.grouped),
        ...numbersAt(text, start, NOTATION.groupSeparators, NOTATION.decimalSeparators),
      ];
      for (const number of numbers) {
        const money = matchOf({
          kind: Kind.MONEY,
          span: { begin: position, end: number.span.end },
          numbers: [number],
          unit: currency,
        });
        const scale = skipSpace(text, number.span.end);
        for (const key of keysAt(text, scale, SCALE_KEYS)) {
          if (isClearAfter(text, scale + size(key))) {
            money.scale = key;
            money.span.end = scale + size(key);
            break;
          }
        }
        if ((number.grouped && number.decimalMark !== ",") || money.scale !== "") {
          return money;
        }
        // $2 –$200: a range of two amounts, each with its currency
        const dash = skipSpace(text, number.span.end);
        const next =
          dash < text.length && (text[dash] === "-" || text[dash] === "–") ? skipSpace(text, dash + 1) : text.length;
        if (number.fraction === "" && startsWith(text, next, currency) && isDigitAfter(text, next + size(currency))) {
          const to = digitsAt(text, next + size(currency));
          if (isClearAfter(text, to.span.end)) {
            return matchOf({
              kind: Kind.MONEY,
              span: { begin: position, end: to.span.end },
              numbers: [number, to],
              unit: currency,
              separator: "-",
            });
          }
        }
      }
    }
    return undefined;
  }
}

// 10 −8, 10−2: a negative power of ten, with a minus sign (not a hyphen), matched whole as a difference with the
// separator ^; its numbers are the ten and the exponent
class PowerPattern extends Pattern {
  constructor() {
    super(Kind.DIFFERENCE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position) || !startsWith(text, position, "10")) {
      return undefined;
    }
    const minus = position + 2 < text.length && text[position + 2] === " " ? position + 3 : position + 2;
    if (minus >= text.length || text[minus] !== "−" || !isDigitAfter(text, minus + 1)) {
      return undefined;
    }
    const exponent = digitsAt(text, minus + 1);
    if (exponent.integer.length > 2 || !isClearAfter(text, exponent.span.end)) {
      return undefined;
    }
    const power = matchOf({
      kind: Kind.DIFFERENCE,
      span: { begin: position, end: exponent.span.end },
      numbers: [digitsAt(text, position), exponent],
      separator: "^",
    });
    // 10 −2 Torr: the unit after it, in the genitive singular (deset na minus druhou torru)
    const unit = skipSpace(text, exponent.span.end);
    for (const key of keysAt(text, unit, UNIT_KEYS)) {
      if (unit > exponent.span.end && isClearAfter(text, unit + size(key))) {
        power.span.end = unit + size(key);
        power.unit = key;
        break;
      }
    }
    return power;
  }
}

// (†84): the age someone died at, matched whole as a difference with the separator †
class DeathAgePattern extends Pattern {
  constructor() {
    super(Kind.DIFFERENCE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!startsWith(text, position, "(†") || !isDigitAfter(text, position + 2)) {
      return undefined;
    }
    const age = digitsAt(text, position + 2);
    const end = age.span.end;
    if (age.integer.length > 3 || value(age) > 120n || end >= text.length || text[end] !== ")") {
      return undefined;
    }
    return matchOf({ kind: Kind.DIFFERENCE, span: { begin: position, end: end + 1 }, numbers: [age], separator: "†" });
  }
}

// až –8 °C: a dash apart from the number after a preposition is its minus sign (normalized to "až - 8")
class SpacedSignPattern extends Pattern {
  constructor() {
    super(Kind.SIGN);
  }

  match(text: Text, position: number): Match | undefined {
    if (
      text[position] !== "-" ||
      position < 2 ||
      text[position - 1] !== " " ||
      position + 2 >= text.length ||
      text[position + 1] !== " " ||
      !isDigit(text[position + 2])
    ) {
      return undefined;
    }
    let start = position - 1;
    while (start > 0 && isAlpha(text[start - 1])) {
      start--;
    }
    if (!SIGN_PREPOSITIONS.has(toLower(str(text, start, position - 1)))) {
      return undefined;
    }
    return matchOf({ kind: Kind.SIGN, span: { begin: position, end: position + 2 } });
  }
}

// --------------------
// ----- Language -----
// --------------------

/**
 * Czech numbers decline, so most readings first find the case a number takes: from the preposition before it (do pěti
 * let, s dvaceti body), and the gender of 1 and 2 from the noun after it (jedna koruna, dvě eura). Ordinals are written
 * with a dot and agree with the noun after them (ve 48. kole, 23. února).
 */
class Czech extends PatternLanguage {
  constructor() {
    super({ characters: CHARACTERS, terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new CoordinatePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new DotOrdinalPattern(true, false));
    this.addPattern(new GluedOrdinalPattern());
    this.addPattern(new SuffixPattern(Kind.NUMBER, YEAR_SUFFIXES, YEAR_FORMAT));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new RomanPattern(true));
    this.addPattern(new EnglishMoneyPattern());
    this.addPattern(new CommaApostrophePattern());
    this.addPattern(new PowerPattern());
    this.addPattern(new DeathAgePattern());
    this.addPattern(new SpacedSignPattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    const context = match.context;
    // 45085/4-1109: after the dash of a code, read as "pomlčka" already, digit by digit (jedna jedna nula devět)
    const codeHead = str(match.context.head());
    const beforeDash = codeHead.slice(0, codeHead.length - 9);
    const lomeno = beforeDash.lastIndexOf(" lomeno ");
    if (
      number.fraction === "" &&
      codeHead.endsWith(" pomlčka ") &&
      lomeno >= 0 &&
      beforeDash.indexOf(" ", lomeno + 8) < 0
    ) {
      return digits(number.integer);
    }
    if (number.fraction !== "") {
      // Bluetooth 5.3, verze 2.0, doi:10.1038: a dot after a name, "verze", or glued to a word marks a version; else
      // it is a decimal point, as in plocha 1.61 m or Hodnocení: 4.9
      const head = str(context.head());
      const words = head.replace(/ +$/, "").split(" ");
      const previous = words[words.length - 1];
      const version =
        (head !== "" && !head.endsWith(" ")) ||
        (!previous.endsWith(":") && [...previous].some((c) => isUpper(c))) ||
        previous.startsWith("verz");
      // 8,5 a 5,5 roku: past the later number, read already (osm a půl a pět a půl roku)
      let noun = nextWord(context);
      const after = firstWords(context.tail(), 6);
      if (after.length > 0 && COORDINATORS.has(lower(after[0]))) {
        const found = after.slice(0, 6).find((word) => HALVES.has(lower(word)));
        noun = found !== undefined ? lower(found) : noun;
      }
      const halved =
        number.decimalMark === "." && version ? undefined : half(number, noun, numberCase(context, number, noun));
      if (halved !== undefined) {
        return halved;
      }
      return decimal(number, Case.NOMINATIVE, version);
    }
    // ISBN 80-86517-64-0: each part of a book's number, digit by digit
    if (/ISBN[ :]*[0-9-]*$/.test(str(context.head()))) {
      return digits(number.integer);
    }
    // 2012-13, 2004–08: the end of a range of years, a whole year (dva tisíce dvanáct až dva tisíce třináct); v letech
    // 1921 - 1922: the end of a range of years in hundreds, in hundreds too
    const start = context.before(2);
    const digitsCount = size(number.integer);
    const afterYear =
      (digitsCount === 2 || digitsCount === 4) &&
      context.before() === "až" &&
      size(start) === 4 &&
      [...start].every(isDigit);
    const first = afterYear ? parseValue(start) : undefined;
    if (first !== undefined && isYearValue(first, 1100n, 2099n) && digitsCount === 2 && value(number) > first % 100n) {
      return year((first / 100n) * 100n + value(number));
    }
    if (
      first !== undefined &&
      digitsCount === 4 &&
      first >= 1100n &&
      value(number) > first &&
      value(number) < 2000n &&
      (first >= 1700n || YEAR_WORDS.has(context.before(3)))
    ) {
      return year(value(number));
    }
    const n = parseValue(number.integer);
    if (n === undefined || isSpokenDigits(number, 7)) {
      return digits(number.integer);
    }
    const counted = Czech.#counted(match);
    if (counted) {
      const c = amountCase(context);
      return cardinal(n, c, genderFor(counted, n, c));
    }
    // 4-2-3-1: a number in a chain of numbers counts nothing
    const head = context.head();
    const tail = context.tail();
    // na 1:1, 0:1 zápas: a score, read already as "1 1", counts nothing either (jedna jedna, nula jedna)
    const nextTo = (c: string): boolean =>
      (head.length > 1 && head[head.length - 1] === c && isDigit(head[head.length - 2])) ||
      (tail.length > 1 && tail[0] === c && isDigit(tail[1]));
    if (nextTo("-") || nextTo(" ") || LABEL_NOUNS.has(context.before())) {
      return cardinal(n);
    }
    const noun = nextWord(context);
    // Kolem 7 hodiny: an hour, a feminine ordinal in the case of its noun
    const hour = HOUR_NOUNS.get(noun);
    // (but 7 1/2 hodiny counts hours: sedm a půl, as in Slovak)
    if (hour !== undefined && n >= 5n && n <= 24n && !few(n) && match.kind !== Kind.FRACTION) {
      return ordinal(n, hour, Gender.FEMININE);
    }
    let c = numberCase(context, number, noun);
    // v roce 1939: a year from 1100 to 1999 in hundreds, devatenáct set třicet devět (but 1200 britských lodí, 1623
    // žádostí, 1500 jich: counts, unless "roce" or a month names it a year: v roce 1966 jich, v červenci 1949 větší).
    // A year before 1700 that nothing names reads as a number: Přemysl Otakar II. (tisíc dvě stě třicet tři)
    const previous = context.before();
    const named = YEAR_WORDS.has(previous) || MONTHS.some((month) => (month as readonly string[]).includes(previous));
    if (
      n >= 1100n &&
      n < 2000n &&
      isYear(number, context, noun) &&
      (named || (n >= 1700n && !skipped(noun) && !noun.endsWith("í") && noun !== "jich"))
    ) {
      return year(n);
    }
    // 1 bitevní loď: the noun a number counts may follow an adjective
    let countedNoun = noun;
    const second = toLower(context.after(2));
    if (
      known(noun) === undefined &&
      known(second) !== undefined &&
      NOUN_ADJECTIVE_ENDINGS.some((ending) => noun.endsWith(ending))
    ) {
      countedNoun = second;
    }
    // viděl 1 hráče, měl 1 asistenci: 1 takes the case its noun is in when the case found doesn't fit it, and a
    // living being's accusative (jednoho)
    const entry = known(countedNoun);
    if (entry !== undefined && n === 1n && noun === toLower(context.after()) && entry.singular[c] !== countedNoun) {
      for (const k of [Case.ACCUSATIVE, Case.GENITIVE, Case.DATIVE, Case.LOCATIVE, Case.INSTRUMENTAL]) {
        if (entry.singular[k] === countedNoun) {
          c = k;
          break;
        }
      }
    }
    if (entry?.animate === true && n === 1n && c === Case.ACCUSATIVE) {
      c = Case.GENITIVE;
    }
    // 1 až -4 °C: the gender of a unit after the range
    const written = nextWord(context, true);
    const gender = Object.hasOwn(UNITS, written)
      ? UNITS[written].gender
      : Object.hasOwn(CURRENCIES, written)
        ? CURRENCIES[written].gender
        : isYear(number, context, noun)
          ? undefined
          : genderOf(countedNoun, c, n === 1n);
    // 1 až -4 °C, read already as "1 až minus čtyři stupně Celsia": the gender of the unit the range ends in
    return cardinal(n, c, rangeUnit(context) ?? gender);
  }

  protected override readJoiner(match: Match): string | undefined {
    // šance 1:2700, kurz 2,5:1: a ratio, jedna ku dvěma tisícům sedmi stům; else a score, dva jedna
    if (match.kind === Kind.SCORE) {
      const tail = match.context.tail();
      const second = parseValue(str(tail, 0, digitsEnd(tail, 0))) ?? 0n;
      const odds = [2, 3].some((k) => RATIO_WORDS.some((word) => match.context.before(k).startsWith(word)));
      const ratio = odds || match.context.before().includes(",") || second >= 100n;
      return ratio ? " ku " : this.joiners().score;
    }
    if (match.separator === "†") {
      // matku (†67): zemřela, by the ending of the word before (dceru, herečky); else zemřel
      const before = match.context.before();
      const feminine = before.endsWith("u") || before.endsWith("y");
      const age = value(match.numbers[0]);
      return `${feminine ? "(zemřela" : "(zemřel"} ve věku ${age === 1n ? "jednoho roku" : `${cardinal(age, Case.GENITIVE)} let`})`;
    }
    if (match.separator === "^") {
      const words = `deset na minus ${ordinal(value(match.numbers[1]), Case.ACCUSATIVE, Gender.FEMININE)}`;
      return match.unit === "" ? words : `${words} ${UNITS[match.unit].singular[Case.GENITIVE]}`;
    }
    return super.readJoiner(match);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  // 5letý, 20násobek, 3x: a number glued to the lowercase word it makes
  protected override readCode(match: Match): string {
    const text = [...match.text];
    const end = digitsEnd(text, 0);
    const rest = text.slice(end);
    const n = end > 0 && text[0] !== "0" ? parseValue(str(text, 0, end)) : undefined;
    if (n !== undefined && (rest.length >= 3 || str(rest) === "x") && rest.every((c) => isLower(c))) {
      return Czech.#glued(n, str(rest));
    }
    // 15W: a number glued to its unit; an s only as below (1900s is no seconds)
    if (n !== undefined && str(rest) !== "s" && Object.hasOwn(UNITS, str(rest))) {
      return amount(
        numeral({ span: { begin: 0, end: 0 }, integer: str(text, 0, end) }),
        UNITS[str(rest)],
        Case.NOMINATIVE,
      );
    }
    // 5s, (20s), 30s před: seconds, before a comma, semicolon, closing parenthesis, or lowercase word (but not in a
    // name: T430s,)
    const head = [...str(match.context.head())];
    const tail = [...str(match.context.tail())];
    if (
      n !== undefined &&
      str(rest) === "s" &&
      (head.length === 0 || !isAlnum(head[head.length - 1])) &&
      tail.length > 0 &&
      (",;)".includes(tail[0]) || (tail.length > 1 && tail[0] === " " && isLower(tail[1])))
    ) {
      return amount(numeral({ span: { begin: 0, end: 0 }, integer: str(text, 0, end) }), SECOND, Case.NOMINATIVE);
    }
    // 12,3palcovou: a decimal glued to the word it makes, dvanáct celých tři palcovou
    const comma = end;
    const letters = digitsEnd(text, comma + 1);
    if (
      n !== undefined &&
      comma < text.length &&
      text[comma] === "," &&
      letters > comma + 1 &&
      letters + 3 <= text.length &&
      text.slice(letters).every((c) => isLower(c))
    ) {
      const number = numeral({
        span: { begin: 0, end: 0 },
        integer: str(text, 0, end),
        fraction: str(text, comma + 1, letters),
        decimalMark: ",",
      });
      return `${decimal(number)} ${str(text, letters)}`;
    }
    return super.readCode(match);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1][0];
  }

  protected override readDate(match: Match): string | undefined {
    if (match.numbers.length === 4) {
      return this.readDateRange(match); // 21/11-18/12
    }
    // 28. 10. 2024: dvacátého osmého října dva tisíce dvacet čtyři; k 1. 1.: k prvnímu lednu
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    // narodil se 14.8.1985: "se" before a date is the reflexive pronoun
    const preposition = governor(match.context);
    const found = PREPOSITION_CASES.get(preposition);
    const c =
      found === undefined || preposition === "na" || preposition === "se" || found === Case.ACCUSATIVE
        ? Case.GENITIVE
        : found;
    const words = [ordinal(day, c), MONTHS[Number(month) - 1][c]];
    if (numbers.length === 3) {
      words.push(cardinal(value(numbers[2])));
    }
    return join(words);
  }

  protected override readPhone(match: Match): string | undefined {
    // 777 123 456 is a count, unless a leading zero or a word says it is a phone number (0800 123 456, volejte), or
    // it is a mobile one, from 6 to 7: 777 123 456
    if (
      match.kind === Kind.PHONE &&
      !match.text.startsWith("0") &&
      !PHONE_WORDS.has(match.context.before()) &&
      (!isNationalPhone(match, "67") || this.nextToAmount(match))
    ) {
      return undefined;
    }
    const words: string[] = [];
    for (const group of match.numbers) {
      const g = group.integer;
      let zeros = 0;
      while (zeros < g.length && g[zeros] === "0") {
        zeros++;
      }
      for (let i = 0; i < zeros; ++i) {
        words.push("nula");
      }
      if (zeros < g.length) {
        words.push(cardinal(parseValue(g.slice(zeros)) ?? 0n));
      }
    }
    return join(words);
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // Seasons: 2023/24, 2011/2012 read as a range of two years
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years) {
      return `${year(a)} až ${year(a + 1n)}`;
    }
    // 1/2: jedna polovina, 2/3: dvě třetiny, 5/8: pět osmin; 10/12 and the like: deset lomeno dvanáct. In the case of
    // its preposition (z 1/3: z jedné třetiny), and after a verb its object (představovalo 1/3: jednu třetinu; but
    // je 1/3, byla 1/3). The numbers of a code are no fraction: PA 1/4, TATRA 17/31, III/43328
    const head = str(match.context.head());
    const words = head.replace(/ +$/, "").split(" ");
    const word = words[words.length - 1];
    const last = head === "" ? "" : [...head].at(-1)!;
    const glued = last !== "" && (isAlnum(last) || last === "-" || last === ".");
    // D 1/2: a single capital letter inside a sentence marks a code too
    const letter = size(word) === 1 && isUpper(word) && lastWords(match.context.head(), 2).length > 1;
    const code = count === 2 && (glued || letter || [...word].filter((c) => isUpper(c)).length >= 2);
    // se 6/7 in a text of sport: a score out of the games played, šest ze sedmi
    const by = governor(match.context);
    if (count === 2 && a < b && (by === "se" || by === "s") && mentions(match.context, SPORT_WORDS)) {
      const total = cardinal(b, Case.GENITIVE);
      const sibilant = contains("sšzž", [...total][0]) || total.startsWith("dv");
      return `${cardinal(a)}${sibilant ? " ze " : " z "}${total}`;
    }
    if (!code && a > 0n && a < b && b < BigInt(DENOMINATORS.length)) {
      let c = amountCase(match.context);
      const verb = governor(match.context);
      const object =
        size(verb) > 2 && !BE.has(verb) && ["l", "la", "lo", "li", "ly", "á", "í"].some((end) => verb.endsWith(end));
      if (c === Case.NOMINATIVE && object) {
        c = Case.ACCUSATIVE;
      }
      return `${cardinal(a, c, Gender.FEMININE)} ${form(feminine(DENOMINATORS[Number(b)]), a, c)}`;
    }
    // 21/1971 Sb.: lomeno and a year, devatenáct set sedmdesát jedna; a code or a house number, lomeno: MAS 49/56,
    // Karmelitská 28/7; a part with a leading zero digit by digit, with lomítko: 9/01 (devět lomítko nula jedna)
    const zero = (text: string) => text.length > 1 && text[0] === "0";
    const part = (text: string) => (zero(text) ? digits(text) : cardinal(parseValue(text) ?? 0n));
    if (second.length === 4 && isYearValue(b, 1100n, 2099n)) {
      return `${part(first)} lomeno ${year(b)}`;
    }
    return `${part(first)}${zero(first) || zero(second) ? " lomítko " : " lomeno "}${part(second)}`;
  }

  protected override readTime(match: Match): string | undefined {
    const numbers = match.numbers;
    // Lukáš Sedlák (7:33, 1+0, +1, 2 střely): a player's time on the ice, in minutes and seconds
    const head = match.context.head();
    const tail = str(match.context.tail());
    if (
      match.separator === ":" &&
      numbers.length === 2 &&
      head[head.length - 1] === "(" &&
      tail.startsWith(",") &&
      tail.split(")")[0].includes("střel")
    ) {
      const second = feminine("sekund");
      const s = value(numbers[1]);
      return (
        `${amount(numbers[0], UNITS["min"], Case.NOMINATIVE)} ` +
        `${cardinal(s, Case.NOMINATIVE, genderFor(second, s, Case.NOMINATIVE))} ${form(second, s, Case.NOMINATIVE)}`
      );
    }
    const w1 = match.context.before();
    // 14.30 only before hod. or hodin, after a word of time (ve 14.30), or at a quarter (19.00, 22.30): otherwise a
    // number
    const minutes = numbers.length > 1 ? numbers[1].integer : "";
    const quarter = minutes === "00" || minutes === "15" || minutes === "30" || minutes === "45";
    const next = toLower(match.context.after());
    const hour = (word: string): boolean => word === "hodin" || word === "hod";
    // od 9:00 do 19:00 hodin: the hour word after the end of a range serves both
    const hourWord = hour(next) || ((next === "do" || COORDINATORS.has(next)) && hour(toLower(match.context.after(3))));
    if (match.separator === "." && match.suffix === "" && !TIME_WORDS.has(w1) && !quarter && !hourWord) {
      return undefined;
    }
    // prohráli 20:16: a score, but ve 20:15
    const score =
      match.separator === ":" &&
      match.suffix === "" &&
      minutes !== "00" &&
      !TIME_WORDS.has(w1) &&
      mentions(match.context, SPORT_WORDS);
    if (!fitsClock(match) || score) {
      return undefined;
    }
    // ve čtrnáct třicet, od devíti hodin, ve dvě hodiny
    const c = timeCase(match.context);
    const hours = value(numbers[0]);
    const whole = numbers.length === 1 || (numbers.length === 2 && value(numbers[1]) === 0n);
    // před 7:00, mezi 9:00 a 14:00: an hour in the instrumental is an ordinal (před sedmou hodinou, mezi devátou a
    // čtrnáctou hodinou)
    if (whole && !hourWord && c === Case.INSTRUMENTAL) {
      return ordinal(hours, c, Gender.FEMININE) + (listedAfter(match.context) ? "" : " hodinou");
    }
    // od dvaceti jedné: the 1 of an hour declines
    let words =
      hours > 20n && hours % 10n === 1n && !direct(c)
        ? `${cardinal(hours - 1n, c)} ${ONE[1][c]}`
        : cardinal(hours, c, Gender.FEMININE);
    if (whole) {
      return hourWord ? words : `${words} ${form(HOUR, hours, c)}`; // (16.00 hodin)
    }
    for (let i = 1; i < numbers.length; ++i) {
      const part = numbers[i].integer;
      words += " " + (part[0] === "0" ? digits(part) : cardinal(value(numbers[i]), c, Gender.FEMININE));
    }
    return words;
  }

  protected override readDecade(match: Match): string | undefined {
    // 1980s, '80s: osmdesátá léta, v osmdesátých letech; only a round number of tens (and 30s is seconds)
    const n = value(match.numbers[0]);
    if (n % 10n !== 0n || n % 100n === 0n || (size(match.numbers[0].integer) < 4 && isDigit(match.text[0]))) {
      return undefined;
    }
    const c = casesAfter(governor(match.context))[0];
    return `${ordinal(n % 100n, c, Gender.NEUTER, true)} ${YEARS.plural[c]}`;
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 49°12'30": čtyřicet devět stupňů dvanáct minut třicet vteřin
    const nouns = [UNITS["°"], UNITS["min"], ARC_SECOND];
    return join(match.numbers.map((number, i) => amount(number, nouns[i], Case.NOMINATIVE)));
  }

  protected override readOrdinal(match: Match): string | undefined {
    let words = this.ordinalReading(match);
    const tail = match.context.tail();
    if (words !== undefined && tail.length > 0 && isAlpha(tail[0])) {
      words += " "; // 15.století
    }
    return words;
  }

  // The words of an ordinal, before the space a glued one takes
  private ordinalReading(match: Match): string | undefined {
    // 3. místo, 23. února; but "skončil 3. Pak" ends a sentence
    // 12. a 13. dubna, 17., 18. a 19. patře: the noun of the last of the list
    let context = match.context;
    for (let next = coordinated(context); next; next = coordinated(context)) {
      context = next;
    }
    const words = firstWords(context.tail(), 1);
    const next = words.length === 0 ? [] : stripped(words[0]);
    const n = value(match.numbers[0]);
    // 1. FC Slovácko, fotoklub 1. ČKFA: an ordinal naming a club, before its abbreviation; but a year or an amount
    // ending a sentence stays a number: v roce 2024. USA, cena 500. DPH
    if (n < 100n && next.length >= 2 && next.every((c) => isUpper(c))) {
      return ordinal(n);
    }
    if (next.length === 0 || !isLower(next[0])) {
      return undefined;
    }
    const date = monthDate(n, context);
    if (date !== undefined) {
      return date;
    }
    // skončila 25. celkově: a place after a verb of finishing agrees with its subject, in the gender of the verb
    const verb = context.before();
    if (verb.startsWith("skonči") && str(next).endsWith("ě")) {
      const g = verb.endsWith("la") ? Gender.FEMININE : verb.endsWith("lo") ? Gender.NEUTER : Gender.MASCULINE;
      return ordinal(n, Case.NOMINATIVE, g);
    }
    const found = agreementOf(context);
    // 90. let: a decade, of tens only
    if ((YEARS.plural as readonly string[]).includes(toLower(str(next))) && (n % 10n || n >= 100n)) {
      return undefined;
    }
    return ordinal(n, found.grammaticalCase, found.gender, found.plural);
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    const span = match.numbers[0].span;
    const letter = span.end - span.begin === 1;
    const previous = match.context.before();
    const dotted = match.text.endsWith(".") || match.context.tail()[0] === ".";
    const head = match.context.head();
    let end = head.length;
    while (end > 0 && head[end - 1] === " ") {
      end--;
    }
    let start = end;
    while (start > 0 && head[start - 1] !== " ") {
      start--;
    }
    const name = [...head.slice(start, end)];
    // Janem V. dopustit: one letter after a common first name is an initial; but I and X start no Czech surname, so
    // after a regnal name they are its number, before a capital too (Jiří I., Lva X. Raffaelovy); V is its number
    // only before no capital (Filip V. zde, but Jiří V. Novák)
    const following = match.context.after();
    const numbered =
      letter &&
      (match.text[0] !== "V" || following === "" || !isUpper(following[0])) &&
      dotted &&
      name.length > 0 &&
      isUpper(name[0]) &&
      NAMES.has(previous);
    if ((role === RomanRole.NAME && !(letter && COMMON_NAMES.has(previous))) || numbered) {
      // Karel IV., Karla IV.: Karel Čtvrtý, Karla Čtvrtého, in the case and gender of the name
      const [c, gender] = NAMES.get(previous)!;
      const words = ordinal(n, c, gender);
      return toUpper(words[0]) + words.slice(1);
    }
    if (role === RomanRole.BEFORE) {
      return cardinal(n); // kapitola čtyři
    }
    if (letter && COMMON_NAMES.has(previous)) {
      return undefined;
    }
    // Felipeho VI., Hanse Adama II.: another regnal name, in the case of its ending
    // Řepy II, Docentovi II, Šachta XVI: without its dot after a name, a cardinal (of I, V and X, but V or X alone,
    // after a name of at least three letters, not an abbreviation: Snapdragon X Elite, V hlavě, ERM II)
    const numeral = match.text.slice(0, span.end - span.begin);
    const written = match.context.after();
    const next = toLower(written);
    const named =
      name.length >= 3 &&
      isUpper(name[0]) &&
      isLower(name[name.length - 1]) &&
      /^[IVX]*$/.test(numeral) &&
      numeral !== "V" &&
      numeral !== "X" &&
      (written === "" || !isUpper(String.fromCodePoint(written.codePointAt(0)!)));
    if (!dotted && named) {
      return cardinal(n);
    }
    const lowercase = written !== "" && isLower(String.fromCodePoint(written.codePointAt(0)!));
    if (dotted && !letter && end > start && isUpper(head[start])) {
      // (a name in -a only before no lowercase word: Masaryka III. třídy is an order's class)
      const c =
        previous.endsWith("ho") || (previous.endsWith("a") && !lowercase)
          ? Case.GENITIVE
          : previous.endsWith("ovi")
            ? Case.DATIVE
            : previous.endsWith("em")
              ? Case.INSTRUMENTAL
              : undefined;
      if (c !== undefined) {
        const words = ordinal(n, c);
        return toUpper(words[0]) + words.slice(1);
      }
    }
    // XX. století, II. světová válka, V. sjezd: an ordinal agreeing with the lowercase word after it, with its dot, or
    // a known noun or a word of world (V. ročník, but V roce)
    if ((dotted && lowercase) || ((ORDINAL_FORMS.has(next) || next.startsWith("světov")) && !letter)) {
      const found = agreementOf(match.context);
      return ordinal(n, found.grammaticalCase, found.gender, found.plural);
    }
    // I. Úvod: a heading's number at the start of a line, before a capital (but V. and X. may be initials)
    let last = head.length;
    while (last > 0 && head[last - 1] === " ") {
      last--;
    }
    if (
      dotted &&
      (last === 0 || head[last - 1] === "\n") &&
      written !== "" &&
      isUpper(String.fromCodePoint(written.codePointAt(0)!)) &&
      numeral !== "V" &&
      numeral !== "X"
    ) {
      const words = ordinal(n);
      return toUpper(words[0]) + words.slice(1);
    }
    return undefined;
  }

  protected override readCompound(match: Match): string | undefined {
    // 25-letý: dvacetipětiletý
    const number = match.numbers[0];
    if (number.fraction !== "" || !isLower(String.fromCodePoint(match.suffix.codePointAt(0)!))) {
      return `${this.readNumber(number, match)}-${match.suffix}`;
    }
    return Czech.#glued(value(number), match.suffix);
  }

  protected override readPlain(match: Match): string | undefined {
    const number = match.numbers[0];
    if (number.fraction === "" && number.integer.length <= 2 && match.suffix === "") {
      const date = monthDate(value(number), match.context);
      if (date !== undefined) {
        return date; // Dne 30 října: třicátého října
      }
    }
    const words = this.readNumber(number, match);
    return match.suffix === "r." ? `${words} roku` : words; // 2020 r.
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // 249,50 Kč: dvě stě čtyřicet devět korun padesát haléřů; 0,99 €: devadesát devět centů; 3 mld. Kč: tři miliardy
    // korun
    const currency = CURRENCIES[match.unit];
    const c = amountCase(match.context);
    if (match.scale !== "") {
      const scale = SCALES[match.scale] ?? SCALE_WORDS[match.scale];
      return `${amount(number, scale, c)} ${currency.plural[Case.GENITIVE]}`;
    }
    const hundredth = HUNDREDTHS.get(match.unit);
    if (number.fraction.length !== 2 || hundredth === undefined) {
      return amount(number, currency, c);
    }
    const whole = numeral({ span: { begin: 0, end: 0 }, integer: number.integer, grouped: number.grouped });
    const cents = numeral({
      span: { begin: 0, end: 0 },
      integer: number.fraction[0] === "0" ? number.fraction.slice(1) : number.fraction,
    });
    if (value(whole) === 0n) {
      return amount(cents, hundredth, c);
    }
    const words = amount(whole, currency, c);
    return value(cents) ? `${words} ${amount(cents, hundredth, c)}` : words;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return amount(number, SCALES[match.scale], amountCase(match.context));
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return amount(number, PERCENT, amountCase(match.context)) + spacedSuffix(match);
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    if (match.unit === "x" && number.fraction === "") {
      return Czech.#glued(value(number), match.unit); // 5x: five times, one word
    }
    // pod -10 °C: below a temperature, an instrumental (but pod 150 dolarů)
    let c =
      match.unit.startsWith("°") && governor(match.context) === "pod" ? Case.INSTRUMENTAL : amountCase(match.context);
    // trval 1:42: jednu minutu, the accusative of a time a verb of duration governs
    if (c === Case.NOMINATIVE && followsStem(match.context, NOTATION.durationCues)) {
      c = Case.ACCUSATIVE;
    }
    return amount(number, UNITS[match.unit], c);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // 3-1 in a text of sport is a score (tři jedna), any other a range (deset až patnáct), as is one of an amount
    const small = from.integer.length <= 2 && to.integer.length <= 2;
    const after = firstWords(match.context.tail(), 2);
    const unit = after.length > 1 ? str(stripped(after[1])) : "";
    const amount =
      match.kind !== Kind.RANGE || Object.hasOwn(UNITS, unit) || Object.hasOwn(CURRENCIES, unit) || unit === "%";
    const score = !amount && (isScore(match, SPORT_WORDS) || (small && mentions(match.context, SPORT_WORDS)));
    if (!score && match.kind === Kind.RANGE && Czech.#afterCode(match.context.head())) {
      return " pomlčka "; // 45085/4-1109
    }
    // od $2 –$200: od dvou do dvou set dolarů
    return score ? this.joiners().score : governor(match.context) === "od" ? " do " : this.joiners().range;
  }

  // 45085/4: a number after a slash and a number, ending a head, marks a code
  static #afterCode(head: Text): boolean {
    const end = head.length;
    let start = end;
    while (start > 0 && isDigit(head[start - 1])) {
      start--;
    }
    let before = start > 0 ? start - 1 : 0;
    while (before > 0 && isDigit(head[before - 1])) {
      before--;
    }
    return start < end && start > 1 && head[start - 1] === "/" && start - 1 - before >= 3;
  }

  // The noun an amount counts: its scale (3 mld. Kč), else its currency, unit or percent
  static #counted(match: Match): Noun | undefined {
    switch (match.kind) {
      case Kind.MONEY:
        return match.scale === "" ? CURRENCIES[match.unit] : SCALES[match.scale];
      case Kind.SCALE:
        return SCALES[match.scale];
      case Kind.PERCENT:
        return PERCENT;
      case Kind.UNIT:
        return UNITS[match.unit];
      default:
        return undefined;
    }
  }

  // A number joined to the word it makes: pětiletý, dvacetinásobek; 3x, 2krát: třikrát, dvakrát; 5-ti: pěti
  static #glued(n: bigint, suffix: string): string {
    if (suffix === "x" || suffix === "krát") {
      return n === 1n ? "jednou" : `${cardinal(n)}krát`;
    }
    if (suffix === "ti") {
      return cardinal(n, Case.GENITIVE);
    }
    return combining(n) + suffix;
  }
}

let instance: Czech | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Czech());
}
