import { type RomanCues, SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import { Kind, match, type Match, type Numeral, numeral } from "../../numbers/match.ts";
import {
  CoordinatePattern,
  DatePattern,
  DotOrdinalPattern,
  Pattern,
  PhonePattern,
  PrimePattern,
  RomanPattern,
  SecondsPattern,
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
  joinsClockTimes,
  isSpokenDigits,
  isYearValue,
  mentions,
  parseValue,
  romanRole,
  RomanRole,
  spacedSuffix,
  value,
  followsStem,
  isNationalPhone,
} from "../../numbers/scanning.ts";
import { Context, PUNCTUATION, stripped, firstWords, lastWords, wordsUntil } from "../../text/context.ts";
import { digitsEnd, isClearBefore, isSentenceEnd, join } from "../../text/scan.ts";
import { contains, size, str, toLower, type Text } from "../../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLower, isSpace, isUpper, toUpper } from "../../text/unicode.ts";
import { Case, Gender } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ACCUSATIVE_PREPOSITIONS,
  ADJECTIVE_ENDINGS,
  ANIMATE,
  BILLION,
  TRILLION,
  COMBINING,
  COMMON_NAMES,
  COMPOUND_ONES,
  COORDINATORS,
  COUNT_ENDINGS,
  COUNT_NOUNS,
  CURRENCIES,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  DENOMINATORS,
  DIGITS,
  TIME_ZONES,
  CITATION_NOUNS,
  FEW,
  HOUR,
  HOUR_NOUNS,
  HOUR_WORDS,
  HUNDREDS,
  HUNDREDTHS,
  JOINERS,
  MILLION,
  MINUTE,
  MONTHS,
  NOTATION,
  NOT_NOUNS,
  NOUN_ADJECTIVE_ENDINGS,
  NOUN_STEMS,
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
  PERCENT,
  PHONE_FORMATS,
  PHONE_WORDS,
  PLURAL_NOUNS,
  PREPOSITION_CASES,
  RATIO_WORDS,
  REGNAL_NAMES,
  ROMAN_BEFORE,
  SCALES,
  SECOND,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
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

// 2, 3, 4, 22, 103: a count whose noun is a nominative plural (dva roky), not a genitive one (päť rokov)
function few(n: bigint): boolean {
  return n % 10n >= 2n && n % 10n <= 4n && (n % 100n < 12n || n % 100n > 14n);
}

// The column of ONES and TENS for a case: päť, piatich, piatim, piatimi
function column(c: Case): number {
  switch (c) {
    case Case.GENITIVE:
    case Case.LOCATIVE:
      return 1;
    case Case.DATIVE:
      return 2;
    case Case.INSTRUMENTAL:
      return 3;
    default:
      return 0;
  }
}

// The last code point of a word
function last(word: string): string {
  const points = [...word];
  return points[points.length - 1] ?? "";
}

function endsAny(word: string, endings: readonly string[]): boolean {
  return endings.some((ending) => word.endsWith(ending));
}

// ------------------------
// ----- Number words -----
// ------------------------

// The form of a noun after a number: 1, 2-4 and 5+ in the nominative and accusative (but 22 like 5: dvadsaťdva rokov),
// the plural of the case otherwise, and the genitive singular after a decimal (dve celé päť percenta)
function form(noun: Noun, n: bigint, c: Case, fraction = false): string {
  if (fraction) {
    return noun.singular[Case.GENITIVE];
  }
  if (n === 1n) {
    return noun.singular[c];
  }
  if (direct(c)) {
    return noun.plural[few(n) && n < 5n ? Case.NOMINATIVE : Case.GENITIVE];
  }
  return noun.plural[c];
}

// The gender a number takes from its noun: none in a compound before a genitive plural (dvadsaťdva eur)
function genderFor(noun: Noun, n: bigint, c: Case): Gender | undefined {
  return few(n) && n > 20n && direct(c) ? undefined : noun.gender;
}

// 1 to 19: after the hundreds, 1 is "jeden" (sto jeden)
function small(n: bigint, c: Case, g: Gender | undefined, inside: boolean): string {
  if (n === 1n) {
    return inside && direct(c) ? "jeden" : ONE[g ?? Gender.MASCULINE][c];
  }
  if (n === 2n && direct(c) && g !== undefined && g !== Gender.MASCULINE) {
    return "dve";
  }
  if (n <= 4n) {
    return FEW[Number(n) - 2][c];
  }
  return ONES[Number(n)][column(c)];
}

// The hundreds don't decline (do dvesto eur); the tens and ones do, written apart (do dvadsiatich piatich eur), but
// written as one word in the nominative and accusative and with 1 (dvadsaťpäť, s dvadsaťjeden bodmi)
function belowThousand(n: bigint, c: Case, g: Gender | undefined, inside: boolean): string {
  const words: string[] = [];
  const h = n / 100n;
  const r = n % 100n;
  if (h) {
    words.push(HUNDREDS[Number(h)]);
  }
  const tens = r >= 20n ? r / 10n : 0n;
  const ones = r >= 20n ? r % 10n : r;
  if (tens && (direct(c) || ones === 1n)) {
    words.push(TENS[Number(tens)][0] + COMPOUND_ONES[Number(ones)]);
  } else if (tens) {
    words.push(TENS[Number(tens)][column(c)]);
    if (ones) {
      words.push(small(ones, c, g, true));
    }
  } else if (ones) {
    words.push(small(ones, c, g, inside || h !== 0n));
  }
  return join(words);
}

const SCALE_NOUNS: ReadonlyArray<readonly [bigint, Noun]> = [
  [1000000000000n, TRILLION],
  [1000000000n, BILLION],
  [1000000n, MILLION],
];

// Millions and billions decline as nouns (do dvoch miliónov); thousands don't, joined to one word (dvetisíc)
function cardinal(n: bigint, c: Case = Case.NOMINATIVE, g?: Gender): string {
  if (n === 0n) {
    return ZERO[c];
  }
  const parts: string[] = [];
  for (const [scale, noun] of SCALE_NOUNS) {
    const q = n / scale;
    n %= scale;
    if (q) {
      parts.push(`${cardinal(q, c, genderFor(noun, q, c))} ${form(noun, q, c)}`); // jeden milión
    }
  }
  const q = n / 1000n;
  if (q) {
    const times = q === 1n ? "" : belowThousand(q, Case.NOMINATIVE, Gender.FEMININE, false);
    parts.push(times + (times.includes(" ") ? " tisíc" : "tisíc"));
  }
  n %= 1000n;
  if (n) {
    parts.push(belowThousand(n, c, g, parts.length > 0));
  }
  return join(parts);
}

// An ordinal word (in the masculine nominative) with the ending of a case and gender: druhý -> druhej, piaty -> piatej,
// tretí -> treťom
function inflected(word: string, c: Case, g: Gender, plural: boolean): string {
  const end = last(word);
  const kind = end === "ý" ? 0 : end === "y" ? 1 : end === "í" ? 2 : 3;
  let stem = word.slice(0, -1);
  const ending = ORDINAL_ENDINGS[kind][plural ? 3 : g][c];
  if (kind === 2 && stem.endsWith("t") && ending[0] === "o") {
    stem = `${stem.slice(0, -1)}ť`;
  }
  return stem + ending;
}

// Every part of an ordinal declines: dvadsiateho ôsmeho, v štyridsiatom ôsmom
function ordinal(n: bigint, c: Case = Case.NOMINATIVE, g: Gender = Gender.MASCULINE, plural = false): string {
  if (n >= 1000000n) {
    return cardinal(n); // ponytail: no ordinals of millions, which don't occur in text
  }
  const words: string[] = [];
  if (n >= 1000n) {
    words.push(inflected((n < 2000n ? "" : combining(n / 1000n)) + "tisíci", c, g, plural));
  }
  const h = (n % 1000n) / 100n;
  const r = n % 100n;
  // 111. ročník: sto jedenásty, the hundreds a cardinal before the rest; 100. stý
  if (h) {
    words.push(r ? HUNDREDS[Number(h)] : inflected(ORDINAL_HUNDREDS[Number(h)], c, g, plural));
  }
  if (r >= 20n) {
    words.push(inflected(ORDINAL_TENS[Number(r / 10n)], c, g, plural));
  }
  if (r % (r >= 20n ? 10n : 100n) || words.length === 0) {
    words.push(inflected(ORDINAL_ONES[Number(r >= 20n ? r % 10n : r)], c, g, plural));
  }
  return join(words);
}

// The form of a number inside a compound word: päťročný, dvadsaťpäťročný, storočný, dvojdenný
function combining(n: bigint): string {
  if (n < 5n) {
    return n ? COMBINING[Number(n)] : "nula";
  }
  return cardinal(n).replaceAll(" ", "");
}

function digits(text: string): string {
  return join([...text].map((c) => DIGITS[c.charCodeAt(0) - 48]));
}

// 2,5: dve celé päť; 1,05: jedna celá nula päť; 0,4: nula celá štyri; 31,1: tridsaťjeden celých jedna; a
// longer fraction digit by digit. Past nula, every part declines in the case of a preposition: do dvoch celých
// piatich, pred dvoma celými piatimi, pred jednou celou deviatimi
function decimal(number: Numeral, c: Case = Case.NOMINATIVE): string {
  const n = value(number);
  const fraction = number.fraction;
  // Bluetooth 5.3, iOS 18.1: a dot marks a version, päť bodka tri
  if (number.decimalMark === ".") {
    return (
      `${cardinal(n)} bodka ` +
      (fraction[0] === "0" || fraction.length > 3 ? digits(fraction) : cardinal(parseValue(fraction) ?? 0n))
    );
  }
  if (direct(c) || n === 0n) {
    c = Case.NOMINATIVE;
  }
  const whole =
    c === Case.INSTRUMENTAL
      ? n === 1n
        ? " celou"
        : " celými"
      : c === Case.DATIVE
        ? n === 1n
          ? " celej"
          : " celým"
        : c !== Case.NOMINATIVE
          ? n === 1n
            ? " celej"
            : " celých"
          : n <= 1n
            ? " celá"
            : n <= 4n
              ? " celé"
              : " celých";
  const words = [cardinal(n, c, Gender.FEMININE) + whole];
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

// A number with the noun it counts, both in a case: dve koruny, do piatich kilometrov, dve celé päť percenta; a whole
// number of thousands as one number (5 tis. päťtisíc)
function amount(number: Numeral, noun: Noun, c: Case): string {
  if (number.fraction !== "") {
    // 10.5°, 12.7mm: a dot and one digit before a unit mark a decimal, not a version (desať celých päť; but
    // 802.11g)
    const measured = number.fraction.length === 1 ? { ...number, decimalMark: "," } : number;
    return `${decimal(measured, c)} ${form(noun, 0n, c, true)}`;
  }
  const n = parseValue(number.integer);
  if (n !== undefined && noun.singular[0] === "tisíc" && n < 1000000000n) {
    return cardinal(n * 1000n, c);
  }
  const words =
    n === undefined || isSpokenDigits(number, 7) ? digits(number.integer) : cardinal(n, c, genderFor(noun, n, c));
  return `${words} ${form(noun, value(number), c)}`;
}

// The endings of an adjective in degrees before a form of uhol: v 45° uhle (štyridsaťpäťstupňovom)
const ANGLES: ReadonlyMap<string, string> = new Map([
  ["uhol", "ý"],
  ["uhla", "ého"],
  ["uhlu", "ému"],
  ["uhle", "om"],
  ["uhlom", "ým"],
  ["uhly", "é"],
  ["uhlov", "ých"],
  ["uhloch", "ých"],
  ["uhlami", "ými"],
]);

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
    points.length > 0 && isDigit(points[0]) && points.every((c) => isDigit(c) || c === "," || c === "." || c === ":")
  );
}

// A word between a preposition and the number it governs: a particle (do takmer 2000) or an adjective agreeing with the
// number (za posledných 60 rokov, k jubilejnému 50. ročníku)
function skipped(word: string): boolean {
  return PARTICLES.has(word) || (size(word) > 3 && ADJECTIVE_ENDINGS.some((ending) => word.endsWith(ending)));
}

// The word governing the case of a number: the one before it, past skipped words and the earlier numbers it is listed
// with (medzi 13 a 9, od 5 do 10, v 17., 18. a 19. kole, v 17 rokoch a 37 dňoch)
function governor(context: Context): string {
  // A word opening a parenthesis ends the phrase: generácia Z (18 až 29 rokov)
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

// The gender of the unit a range ends in, when its end is read already: 1 až mínus štyri stupne Celzia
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

// The noun of NOUNS a form belongs to, if every noun with that form has one gender and animacy: hráča (hráč)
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

// The gender of the noun after a number, for 1 and 2 (jedna koruna, dve eurá), from NOUNS, known stems and else its
// ending; none if nothing says it (jeden, dva)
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
  if (noun.endsWith("osť")) {
    return Gender.FEMININE;
  }
  const end = last(noun);
  if (!direct(c)) {
    // jednej koruny, jednou hodinou; else jedného, jednému, jedným, jednom
    const feminine =
      (c === Case.GENITIVE && (end === "y" || end === "e" || end === "i")) ||
      (c === Case.INSTRUMENTAL && noun.endsWith("ou"));
    return feminine ? Gender.FEMININE : Gender.MASCULINE;
  }
  if (!one) {
    // dve autá, dve miesta; dva roky
    return end === "á" || end === "a" || end === "ä" ? Gender.NEUTER : Gender.MASCULINE;
  }
  if (end === "a" || (c === Case.ACCUSATIVE && end === "u")) {
    return Gender.FEMININE;
  }
  if (end === "o" || end === "e" || noun.endsWith("um")) {
    return Gender.NEUTER;
  }
  return isAlpha(end) && !contains("aáäeéiíoóôuúyý", end) ? Gender.MASCULINE : undefined;
}

// A noun that a number counts, which makes a year-like number a count: do 2000 eur, but od 2015 pôsobí
function counts(noun: string): boolean {
  return COUNT_NOUNS.has(noun) || (size(noun) > 3 && COUNT_ENDINGS.some((ending) => noun.endsWith(ending)));
}

// A year rather than a count: 2015, v roku 2022, but not 2000 eur
function isYear(number: Numeral, context: Context, noun: string): boolean {
  const year = number.integer.length === 4 && !number.grouped && isYearValue(value(number));
  return YEAR_WORDS.has(context.before()) || (year && !counts(noun));
}

// Whether a number is listed with a later one, right after it or after its noun: medzi 13 a 9, medzi 9 hodinami a 14
function listedAfter(context: Context): boolean {
  return firstWords(context.tail(), 2)
    .slice(0, 2)
    .some((word) => COORDINATORS.has(lower(word)));
}

// The case of a plain number, from the preposition before it: do piatich rokov, s dvadsiatimi bodmi, v piatich
// krajinách, na päť rokov
function numberCase(context: Context, number: Numeral, noun: string): Case {
  const preposition = governor(context);
  const c = PREPOSITION_CASES.get(preposition);
  if (isYear(number, context, noun)) {
    return Case.NOMINATIVE; // v roku 2014, od 2015
  }
  if (c === undefined) {
    // Without a preposition, the case of the noun it counts: vyhovel 60 žiadostiam, vedie 60 percentami
    // (but viac ako 100 tisícom zákazníkov: the scale word agrees, not the number)
    const many =
      value(number) !== 1n &&
      size(noun) > 3 &&
      !noun.startsWith("tisíc") &&
      !noun.startsWith("milión") &&
      !noun.startsWith("miliard");
    if (many && endsAny(noun, ["om", "ám", "am", "iam"])) {
      return Case.DATIVE;
    }
    if (many && noun.endsWith("mi")) {
      return Case.INSTRUMENTAL;
    }
    // respondentov starších 15 rokov: an adjective in the genitive after a noun in the genitive
    const previous = context.before();
    if (endsAny(previous, ["ích", "ých"]) && context.before(2).endsWith("ov")) {
      return Case.GENITIVE;
    }
    return Case.NOMINATIVE;
  }
  // patrí medzi 10 najlepších: among, but medzi 13 a 9 °C
  if (preposition === "medzi" && context.before() === "medzi" && !listedAfter(context)) {
    return Case.ACCUSATIVE;
  }
  if (preposition === "za") {
    return Case.ACCUSATIVE;
  }
  if (ACCUSATIVE_PREPOSITIONS.has(preposition)) {
    // v piatich krajinách, v jednom prípade, but na päť rokov, o tri body, na jednu hodinu; an adjective before a
    // noun in no locative plural is accusative (na 10 najlepších vtipov, o 25 nových básní, na 145 mŕtvych)
    const adjective = endsAny(noun, ["ých", "ych", "ích", "ich"]);
    let plural = endsAny(noun, ["och", "ách", "ach", "iach"]) || (adjective && preposition !== "na");
    const second = toLower(context.after(2));
    const locative = size(second) < 3 || endsAny(second, ["och", "ách", "ach", "iach", "ých", "ych"]);
    plural = plural && !(adjective && (second.endsWith("ov") || !locative));
    const end = last(noun);
    const singular =
      value(number) === 1n &&
      noun !== "" &&
      contains("eiu", end) &&
      !(end === "u" && genderOf(noun, Case.ACCUSATIVE, true) === Gender.FEMININE);
    return plural || singular ? Case.LOCATIVE : Case.ACCUSATIVE;
  }
  return c;
}

// The case of an amount: v piatich percentách, o päť percent, po desiatich kilometroch, do piatich eur
function amountCase(context: Context): Case {
  const preposition = governor(context);
  const c = PREPOSITION_CASES.get(preposition);
  if (c === undefined) {
    return Case.NOMINATIVE;
  }
  if (preposition === "na" || preposition === "o" || preposition === "za") {
    return Case.ACCUSATIVE;
  }
  return c;
}

// The case of a decimal: the case found only after its preposition or a number it is listed with (do 39,99 %,
// medzi 29,27 a 29,83 dňami), else the nominative (v zimných −6,5 °C, pred 100 000 až 1,8 mil. rokov)
function decimalCase(context: Context, c: Case): Case {
  const word = context.before();
  return PREPOSITION_CASES.has(word) || (COORDINATORS.has(word) && word !== "až") ? c : Case.NOMINATIVE;
}

// The case of an amount of a number, a decimal's as decimalCase finds it
function numberAmountCase(context: Context, number: Numeral): Case {
  const c = amountCase(context);
  return number.fraction === "" ? c : decimalCase(context, c);
}

// The case of a clock time: o ôsmej, od deviatej, na ôsmu, pred siedmou
function timeCase(context: Context): Case {
  const preposition = governor(context);
  const c = PREPOSITION_CASES.get(preposition);
  if (c === undefined) {
    return Case.NOMINATIVE;
  }
  return preposition === "na" || preposition === "za" ? Case.ACCUSATIVE : c;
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

// The cases a word governs a noun in, likeliest first: v 13. minúte (locative), do 48. kola (genitive)
function casesAfter(word: string): Case[] {
  if (word === "v" || word === "vo" || word === "na" || word === "o" || word === "po") {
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
  YEARS.plural.forEach((form, c) => add(form, agreement(c as Case, YEARS.gender, true)));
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
    return agreement(Case.INSTRUMENTAL, Gender.FEMININE);
  }
  if (noun.endsWith("om")) {
    return agreement(pick(likely, [Case.INSTRUMENTAL, Case.DATIVE]), Gender.MASCULINE);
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
      return agreement(Case.GENITIVE, Gender.FEMININE);
    case "i": // v 2. kvartáli
      return agreement(pick(likely, [Case.LOCATIVE, Case.DATIVE, Case.GENITIVE]), Gender.MASCULINE);
    case "e":
      return agreement(pick(likely, [Case.LOCATIVE, Case.DATIVE, Case.GENITIVE]), Gender.FEMININE);
    case "u": {
      // 122. hráčku, 17. bránku: a feminine accusative (but balíku); ročníku is known
      const points = [...noun];
      if (points.length > 3 && noun.endsWith("ku") && !contains("aáäeéiíoóôuúyý", points[points.length - 3])) {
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
        pick(likely, [Case.LOCATIVE, Case.NOMINATIVE, Case.GENITIVE, Case.DATIVE, Case.ACCUSATIVE]),
        Gender.NEUTER,
      );
    default:
      return agreement(pick(likely, [Case.NOMINATIVE, Case.ACCUSATIVE]), Gender.MASCULINE);
  }
}

// Adjective endings which give the case of an ordinal before them: 2. slovenského kola
const ADJECTIVES: ReadonlyArray<readonly [string, Case, Gender]> = [
  ["ieho", Case.GENITIVE, Gender.MASCULINE],
  ["ého", Case.GENITIVE, Gender.MASCULINE],
  ["eho", Case.GENITIVE, Gender.MASCULINE],
  ["iemu", Case.DATIVE, Gender.MASCULINE],
  ["ému", Case.DATIVE, Gender.MASCULINE],
  ["emu", Case.DATIVE, Gender.MASCULINE],
  ["ým", Case.INSTRUMENTAL, Gender.MASCULINE],
  ["ym", Case.INSTRUMENTAL, Gender.MASCULINE],
  ["ím", Case.INSTRUMENTAL, Gender.MASCULINE],
  ["om", Case.LOCATIVE, Gender.MASCULINE],
  ["ej", Case.GENITIVE, Gender.FEMININE],
  ["ou", Case.INSTRUMENTAL, Gender.FEMININE],
  ["iu", Case.ACCUSATIVE, Gender.FEMININE],
  ["ú", Case.ACCUSATIVE, Gender.FEMININE],
  ["ý", Case.NOMINATIVE, Gender.MASCULINE],
  ["á", Case.NOMINATIVE, Gender.FEMININE],
  ["é", Case.NOMINATIVE, Gender.NEUTER],
];

// What an ordinal agrees with: the noun after it, or the adjective before that noun (1. slovenskej ligy), in the case
// its preposition allows; without one, after a noun it is a genitive (v priebehu 19. storočia)
function agreementOf(context: Context): Agreement {
  const preposition = governor(context);
  const likely = casesAfter(preposition);
  const place = likely[0] === Case.LOCATIVE;
  const previous = preposition;
  // 70. rokov 13. storočia, začiatkom 20. storočia: after a noun, a genitive attribute
  const attribute =
    !PREPOSITION_CASES.has(previous) &&
    size(previous) > 3 &&
    (contains("uyaei", last(previous)) || endsAny(previous, ["ch", "ov", "om"])) &&
    !endsAny(previous, ["la", "lo", "li", "ly"]);
  // Prišiel do Bratislavy. 1. kniha: a full stop ends the noun's phrase, as in Czech
  const head = context.head();
  let end = head.length;
  while (end > 0 && isSpace(head[end - 1])) {
    end--;
  }
  if (attribute && head[end - 1] !== ".") {
    likely.unshift(Case.GENITIVE);
  }

  // The noun after it, past adjectives (na 22. ústrednej tankovej základni), of which one with a telling ending gives
  // the case (2. slovenského kola)
  let adjective: Agreement | undefined;
  const words = firstWords(context.tail(), 3);
  for (let k = 0; k < Math.min(words.length, 3); ++k) {
    const written = stripped(words[k]);
    const word = toLower(str(written));
    if (word === "" || !isLower(written[0])) {
      break;
    }
    // A punctuation mark after a word ends the phrase: Prípadov 1. oddelenia, dokážu
    const end = written.length < words[k].length && !contains(PUNCTUATION, words[k][0]);
    if (!end && size(word) > 3 && !ORDINAL_FORMS.has(word)) {
      const found = ADJECTIVES.find(([ending]) => word.endsWith(ending));
      // -om is an adjective's locative after a preposition of place (v 14. sankčnom balíku), else a noun's instrumental
      if (found && (found[0] !== "om" || place)) {
        adjective ??= agreement(found[1], found[2]);
        continue;
      }
      if (word.endsWith("í")) {
        continue; // a soft adjective says nothing of its case: 3. cudzí
      }
    }
    if (!adjective) {
      return nounAgreement(word, likely);
    }
    const noun = nounAgreement(word, [adjective.grammaticalCase]);
    return agreement(adjective.grammaticalCase, adjective.gender === Gender.FEMININE ? Gender.FEMININE : noun.gender);
  }
  return adjective ?? nounAgreement(toLower(context.after()), likely);
}

const BE: ReadonlySet<string> = new Set(["je", "sú", "bol", "bola", "bolo", "boli", "bude", "budú", "byť"]);

const JOINS: ReadonlySet<string> = new Set([",", "a", "až", "do", "alebo", "či", "i", "aj", "-", "–"]);

// The context of the ordinal a coordinated one shares its noun with: 12. a 13. apríla, od 10. do 12. mája, medzi 28. a
// 36. týždňom
function coordinated(context: Context): Context | undefined {
  const head = context.head();
  const tail = context.tail();
  // The first words of the tail with where they start (five are enough for the checks below)
  const starts: number[] = [];
  const words: Text[] = [];
  for (let i = 0; i < tail.length && words.length < 5;) {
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
  // 3. útočnej a 25. samostatnej brigády: an adjective before the join
  const first = words[0];
  const adjective =
    first !== undefined &&
    first.length > 3 &&
    (first.at(-1) === "é" || first.at(-1) === "í" || (first.at(-2) === "e" && first.at(-1) === "j"));
  const i = adjective ? 1 : 0;
  if (words.length < i + 3 || !JOINS.has(str(words[i]))) {
    return undefined;
  }
  // od soboty 8. do stredy 12. júna: a day of the week after the join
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

// 28. októbra, k 1. januáru: a day before the name of its month, in the case of that form of the month
function monthDate(day: bigint, context: Context): string | undefined {
  const next = toLower(context.after());
  const likely = casesAfter(governor(context));
  if (likely.length > 2) {
    likely.unshift(Case.GENITIVE); // 15. mája: pätnásteho mája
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

// The dot of an abbreviation (hod., mld., min.) at the end of a sentence, which closes the sentence too
function closingDot(abbreviation: string, context: Context): string {
  return abbreviation.endsWith(".") && isSentenceEnd(context.tail(), 0, true) ? "." : "";
}

// Karol IV., Karola IV.: the case and gender of each form of a regnal name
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

// --------------------
// ----- Patterns -----
// --------------------

// 20.storočia, 1.marca: an ordinal glued to the word after it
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
    return match({
      kind: Kind.ORDINAL,
      span: { begin: position, end: dot + 1 },
      numbers: [digitsAt(text, position)],
      suffix: ".",
    });
  }
}

// 02. marec 2015, 28. január 1964: a day before the nominative of its month, a date read in the genitive (druhého
// marca); after a preposition the nominative is an accusative (na 1. máj), which ordinals read
class NominativeMonthPattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position) ||
      dot === position ||
      dot - position > 2 ||
      dot + 2 >= text.length ||
      text[dot] !== "." ||
      text[dot + 1] !== " "
    ) {
      return undefined;
    }
    const previous = lastWords(text.slice(0, position), 1);
    if (previous.length > 0 && PREPOSITION_CASES.has(lower(stripped(previous[previous.length - 1])))) {
      return undefined;
    }
    for (let m = 0; m < MONTHS.length; ++m) {
      const name = MONTHS[m][0];
      const end = dot + 2 + [...name].length;
      if (str(text, dot + 2, end) === name && (end === text.length || !isAlpha(text[end]))) {
        return match({
          kind: Kind.DATE,
          span: { begin: position, end },
          numbers: [digitsAt(text, position), numeral({ span: { begin: dot + 2, end }, integer: String(m + 1) })],
        });
      }
    }
    return undefined;
  }
}

// 12.37.26 UT: a clock time with seconds written with dots, before a time zone. It is of the kind DATE, to come before
// the versions, and readDate reads it as a time.
class DottedSecondsPattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    if (position > 0 && (isAlnum(text[position - 1]) || text[position - 1] === ".")) {
      return undefined;
    }
    const numbers: Numeral[] = [];
    let end = position;
    for (let i = 0; i < 3; ++i) {
      if (i > 0 && (end >= text.length || text[end] !== ".")) {
        return undefined;
      }
      end += i > 0 ? 1 : 0;
      const length = digitsEnd(text, end) - end;
      if (length < (i === 0 ? 1 : 2) || length > 2) {
        return undefined;
      }
      numbers.push(digitsAt(text, end));
      end += length;
    }
    const words = firstWords(text.slice(end), 1);
    if (
      value(numbers[0]) > 23n ||
      value(numbers[1]) > 59n ||
      value(numbers[2]) > 59n ||
      end >= text.length ||
      text[end] !== " " ||
      words.length === 0 ||
      !TIME_ZONES.has(str(stripped(words[0])))
    ) {
      return undefined;
    }
    return match({ kind: Kind.DATE, span: { begin: position, end }, numbers, separator: ":" });
  }
}

// 1776 1831, 5 6 hodín, 3,4 4,2 %: two numbers of one shape, the second larger, apart by a space only, are a range
// whose dash was lost (but V roku 1940 1942 reads both years as written)
class SpacedRangePattern extends Pattern {
  constructor() {
    super(Kind.RANGE);
  }

  match(text: Text, position: number): Match | undefined {
    const numeral = (c: string): boolean => isDigit(c) || c === ",";
    if (position === 0 || text[position] !== " " || !numeral(text[position - 1])) {
      return undefined;
    }
    let start = position,
      end = position + 1;
    while (start > 0 && numeral(text[start - 1])) {
      start--;
    }
    while (end < text.length && numeral(text[end])) {
      end++;
    }
    const left = str(text, start, position),
      right = str(text, position + 1, end);
    // A whole number of 1, 2 or 4 digits on both sides, or a decimal on both
    const shape = (s: string): number | undefined => {
      const comma = s.indexOf(",");
      // Within what a double compares exactly, as in the C++, whose std::stod would throw
      if (
        s === "" ||
        s.length > 15 ||
        !isDigit(s[0]) ||
        !isDigit(s[s.length - 1]) ||
        (comma >= 0 && s.indexOf(",", comma + 1) >= 0)
      ) {
        return undefined;
      }
      return comma < 0 ? s.length : 0;
    };
    const valueOf = (s: string): number => Number(s.replace(",", "."));
    const a = shape(left),
      b = shape(right);
    if (a === undefined || a !== b || a === 3 || a > 4 || valueOf(right) <= valueOf(left)) {
      return undefined;
    }
    // Not a link of a chain of numbers, nor of a code (top 5 3D, 1/2 3, 10.5 6, 1 2 3)
    const digitAt = (i: number): boolean => i < text.length && isDigit(text[i]);
    if (
      start > 0 &&
      (isAlnum(text[start - 1]) ||
        contains("-./:", text[start - 1]) ||
        (text[start - 1] === " " && start > 1 && digitAt(start - 2)))
    ) {
      return undefined;
    }
    if (
      end < text.length &&
      (isAlnum(text[end]) ||
        contains("-/:", text[end]) ||
        ((text[end] === "." || text[end] === " ") && digitAt(end + 1)))
    ) {
      return undefined;
    }
    const previous = lastWords(text.slice(0, start), 1);
    if (previous.length > 0 && lower(stripped(previous[previous.length - 1])) === "roku") {
      return undefined;
    }
    return match({
      kind: Kind.RANGE,
      span: { begin: position, end: position + 1 },
      numbers: [digitsAt(text, start), digitsAt(text, position + 1)],
    });
  }
}

// --------------------
// ----- Language -----
// --------------------

/**
 * Slovak numbers decline, so most readings first find the case a number takes: from the preposition before it (do
 * piatich rokov, s dvadsiatimi bodmi), and the gender of 1 and 2 from the noun after it (jedna koruna, dve eurá, dvaja
 * hráči). Ordinals are written with a dot and agree with the noun after them (v 48. kole, 17. novembra), and clock
 * hours after a preposition are feminine ordinals (o ôsmej tridsať).
 */
class Slovak extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new NominativeMonthPattern());
    this.addPattern(new SecondsPattern());
    this.addPattern(new DottedSecondsPattern());
    this.addPattern(new CoordinatePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new DotOrdinalPattern(true, false));
    this.addPattern(new GluedOrdinalPattern());
    this.addPattern(new SpacedRangePattern());
    this.addPattern(new SuffixPattern(Kind.NUMBER, YEAR_SUFFIXES, YEAR_FORMAT));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new RomanPattern(true));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    const context = match.context;
    if (number.fraction !== "") {
      // -32.2, 501.2 sekúnd: a dot in a signed number, or one before the noun it counts, marks a decimal, not a version
      let measured = number;
      const head = context.head();
      if (
        number.decimalMark === "." &&
        size(number.fraction) <= 2 &&
        ((head.length > 0 && contains("-−+", head[head.length - 1])) ||
          context.before() === "mínus" ||
          context.before() === "plus" ||
          known(toLower(context.after())) !== undefined)
      ) {
        measured = { ...number, decimalMark: "," };
      }
      return decimal(measured, decimalCase(context, numberCase(context, measured, nextWord(context))));
    }
    // ISBN 80-89160-02-6: every group digit by digit
    const head = context.head();
    const space = head.lastIndexOf(" ");
    const chain = head.slice(space + 1);
    if (chain.every((c) => isDigit(c) || c === "-")) {
      const words = lastWords(head.slice(0, Math.max(space, 0)), 1);
      if (words.length > 0 && lower(words[words.length - 1]) === "isbn") {
        return digits(number.integer);
      }
    }
    // 2012-13, 2002–07: the end of a range of years, a whole year (dvetisíc dvanásť až dvetisíc trinásť)
    const start = context.before(2);
    const afterYear =
      size(number.integer) === 2 && context.before() === "až" && size(start) === 4 && [...start].every(isDigit);
    const first = afterYear ? parseValue(start) : undefined;
    if (first !== undefined && isYearValue(first, 1100n, 2099n) && value(number) > first % 100n) {
      return cardinal((first / 100n) * 100n + value(number));
    }
    const n = parseValue(number.integer);
    if (n === undefined || isSpokenDigits(number, 7)) {
      return digits(number.integer);
    }
    // ods. 1 písm. a), článok 3: a label after a noun of a citation, which counts nothing: odsek jeden
    if (match.kind === Kind.NUMBER && CITATION_NOUNS.has(context.before())) {
      return cardinal(n, Case.NOMINATIVE, Gender.MASCULINE);
    }
    const counted = Slovak.#counted(match);
    if (counted) {
      const c = amountCase(context);
      return cardinal(n, c, genderFor(counted, n, c));
    }
    // 4-2-3-1: a number in a chain of numbers counts nothing
    const tail = context.tail();
    // na 1:1, 0:1 zápas: a score, read already as "1 1", counts nothing either, and its 1 is a goal (jedna jedna,
    // nula jedna)
    const nextTo = (c: string): boolean =>
      (head.length > 1 && head[head.length - 1] === c && isDigit(head[head.length - 2])) ||
      (tail.length > 1 && tail[0] === c && isDigit(tail[1]));
    if (nextTo(" ")) {
      return n === 1n ? "jedna" : cardinal(n);
    }
    if (nextTo("-")) {
      return cardinal(n);
    }
    const noun = nextWord(context);
    // okolo 7 hodiny: an hour, a feminine ordinal in the case of its noun
    const hour = HOUR_NOUNS.get(noun);
    // (but 7 1/2 hodiny: sedem a pol hodiny)
    if (hour !== undefined && n >= 5n && n <= 24n && !few(n) && match.kind !== Kind.FRACTION) {
      return ordinal(n, hour, Gender.FEMININE);
    }
    let c = numberCase(context, number, noun);
    // 1 bojová loď: the noun a number counts may follow an adjective
    let countedNoun = noun;
    const second = toLower(context.after(2));
    if (
      known(noun) === undefined &&
      known(second) !== undefined &&
      NOUN_ADJECTIVE_ENDINGS.some((ending) => noun.endsWith(ending))
    ) {
      countedNoun = second;
    }
    // videl 1 hráča, mal 1 asistenciu: 1 takes the case its noun is in when the case found doesn't fit it
    const entry = known(countedNoun);
    if (entry !== undefined && n === 1n && noun === toLower(context.after()) && entry.singular[c] !== countedNoun) {
      for (const k of [Case.ACCUSATIVE, Case.GENITIVE, Case.DATIVE, Case.LOCATIVE, Case.INSTRUMENTAL]) {
        if (entry.singular[k] === countedNoun) {
          c = k;
          break;
        }
      }
    }
    // s náskokom 3 bodov: 2 to 4 before a genitive plural are in the genitive, as the noun shows
    if (
      entry !== undefined &&
      n >= 2n &&
      n <= 4n &&
      (c === Case.NOMINATIVE || c === Case.ACCUSATIVE) &&
      noun === toLower(context.after()) &&
      countedNoun === entry.plural[Case.GENITIVE] &&
      countedNoun !== entry.plural[Case.NOMINATIVE] &&
      countedNoun !== entry.plural[Case.ACCUSATIVE]
    ) {
      c = Case.GENITIVE;
    }
    // Living beings: videl jedného hráča, dvoch hráčov; dvaja hráči, but zomrelo dvoch ľudí
    if (entry?.animate === true && n >= 1n && n <= 4n) {
      // but pre 0 hráčov: nula
      if (c === Case.ACCUSATIVE || (c === Case.NOMINATIVE && n >= 2n && countedNoun === entry.plural[1])) {
        c = Case.GENITIVE;
      } else if (c === Case.NOMINATIVE && n >= 2n && countedNoun === entry.plural[0]) {
        return ANIMATE[Number(n) - 2];
      }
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
    // 1 až -4 °C, read already as "1 až mínus štyri stupne Celzia": the gender of the unit the range ends in
    return cardinal(n, c, rangeUnit(context) ?? gender);
  }

  protected override readJoiner(match: Match): string | undefined {
    // šanca 1:2700, kurz 2,5:1: a ratio, jeden ku dvetisíc sedemsto; else a score, dva jeden
    if (match.kind === Kind.SCORE) {
      const tail = match.context.tail();
      const second = parseValue(str(tail, 0, digitsEnd(tail, 0))) ?? 0n;
      const odds = [2, 3].some((k) => RATIO_WORDS.some((word) => match.context.before(k).startsWith(word)));
      const ratio = odds || match.context.before().includes(",") || second >= 100n;
      return ratio ? " ku " : this.joiners().score;
    }
    return super.readJoiner(match);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  // 5ročný, 20násobok, 3x: a number glued to the lowercase word it makes
  protected override readCode(match: Match): string {
    const text = [...match.text];
    const end = digitsEnd(text, 0);
    const rest = text.slice(end);
    const n = end > 0 && text[0] !== "0" ? parseValue(str(text, 0, end)) : undefined;
    if (n !== undefined && (rest.length >= 3 || str(rest) === "x") && rest.every((c) => isLower(c))) {
      return Slovak.#glued(n, str(rest));
    }
    // 15W: a number glued to its unit
    if (n !== undefined && str(rest) !== "s" && Object.hasOwn(UNITS, str(rest))) {
      return amount(
        numeral({ span: { begin: 0, end: 0 }, integer: str(text, 0, end) }),
        UNITS[str(rest)],
        Case.NOMINATIVE,
      );
    }
    // 12,3palcový: a decimal glued to the word it makes, dvanásť celých tri palcový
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
    // 28. 10. 2024: dvadsiateho ôsmeho októbra dvetisíc dvadsaťštyri; k 1. 1.: k prvému januáru
    if (match.separator === ":") {
      return this.readTime(match); // 12.37.26 UT, from DottedSecondsPattern
    }
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    const preposition = governor(match.context);
    const found = PREPOSITION_CASES.get(preposition);
    const c = found === undefined || preposition === "na" || found === Case.ACCUSATIVE ? Case.GENITIVE : found;
    const words = [ordinal(day, c), MONTHS[Number(month) - 1][c]];
    if (numbers.length === 3) {
      words.push(cardinal(value(numbers[2])));
    }
    return join(words);
  }

  protected override readPhone(match: Match): string | undefined {
    // 905 123 456 is a count, unless a leading zero or a word says it is a phone number (0800 123 456, volajte), or
    // it is a mobile one, from 9: 905 123 456
    if (
      match.kind === Kind.PHONE &&
      !match.text.startsWith("0") &&
      !PHONE_WORDS.has(match.context.before()) &&
      (!isNationalPhone(match, "9") || this.nextToAmount(match))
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
    // 14/15 roční, 47/48 kg: two neighbouring numbers past 10 are a range
    if (years || (a >= 10n && b === a + 1n && second.length <= 2)) {
      return `${cardinal(a)} až ${cardinal(a + 1n)}`;
    }
    // 1/2: jedna polovica, 2/3: dve tretiny, 5/8: päť osmín; 10/12 and the like: desať lomeno dvanásť. In the case of
    // its preposition (z 1/3: z jednej tretiny), and after a verb its object (predstavovalo 1/3: jednu tretinu; but
    // je 1/3, bola 1/3)
    if (a > 0n && a < b && b < BigInt(DENOMINATORS.length)) {
      let c = amountCase(match.context);
      const verb = governor(match.context);
      const object = size(verb) > 2 && !BE.has(verb) && endsAny(verb, ["l", "la", "lo", "li", "á", "í"]);
      if (c === Case.NOMINATIVE && object) {
        c = Case.ACCUSATIVE;
      }
      return `${cardinal(a, c, Gender.FEMININE)} ${form(DENOMINATORS[Number(b)], a, c)}`;
    }
    return `${cardinal(a)} lomeno ${cardinal(b)}`;
  }

  protected override readTime(match: Match): string | undefined {
    const numbers = match.numbers;
    // 5 h: hours counted, not a clock time (za 2 h: za dve hodiny)
    if (numbers.length === 1 && match.suffix === "h") {
      return amount(numbers[0], HOUR, numberAmountCase(match.context, numbers[0]));
    }
    const w1 = match.context.before();
    // 14.30 only before h or hodín, after a word of time (o 14.30), or at a quarter (19.00, 22.30): otherwise a
    // number
    const minutes = numbers.length > 1 ? numbers[1].integer : "";
    const quarter = minutes === "00" || minutes === "15" || minutes === "30" || minutes === "45";
    const next = toLower(match.context.after());
    // od 9.00 do 19.00 hodín: the hour word after the end of a range serves both
    const hourWord =
      HOUR_WORDS.has(next) ||
      ((next === "do" || COORDINATORS.has(next)) && HOUR_WORDS.has(toLower(match.context.after(3))));
    if (match.separator === "." && match.suffix === "" && !TIME_WORDS.has(w1) && !quarter && !hourWord) {
      return undefined;
    }
    // prehrali 20:16: a score, but o 20:15
    const score =
      match.separator === ":" &&
      match.suffix === "" &&
      minutes !== "00" &&
      !TIME_WORDS.has(w1) &&
      mentions(match.context, SPORT_WORDS);
    if (!fitsClock(match) || score) {
      return undefined;
    }
    const c = timeCase(match.context);
    const hours = value(numbers[0]);
    const whole = numbers.length === 1 || (numbers.length === 2 && value(numbers[1]) === 0n);
    // od 8.00 do 16.00: the start of a range of times
    const after = firstWords(match.context.tail(), 2);
    const ranged =
      after.length > 1 &&
      (COORDINATORS.has(lower(after[0])) || lower(after[0]) === "do") &&
      isNumeral(str(stripped(after[1])));
    // je 14.30: štrnásť tridsať; after a preposition the hour is a feminine ordinal: o štrnástej tridsať, o jednej
    let words =
      // o 0:00: o nultej hodine, the ordinal too
      c === Case.NOMINATIVE
        ? cardinal(hours, c, Gender.FEMININE)
        : hours === 1n
          ? ONE[1][c]
          : ordinal(hours, c, Gender.FEMININE);
    const hour = c === Case.NOMINATIVE ? form(HOUR, hours, c) : HOUR.singular[c];
    // 3. decembra 2014 06:30, 14. marec 2012, 11:30: a news item's time after its date, in hours and minutes
    const year = match.context.before(),
      month = match.context.before(2);
    const dateline =
      c === Case.NOMINATIVE &&
      year.length === 4 &&
      [...year].every(isDigit) &&
      MONTHS.some((m) => (m as readonly string[]).includes(month));
    if (whole) {
      if (!hourWord && !(c !== Case.NOMINATIVE && ranged)) {
        // od ôsmej do šestnástej hodiny
        words += ` ${hour}`;
      }
    } else if ((match.suffix !== "" || dateline) && numbers.length === 2) {
      // 17:45 hod, o 08.50 h: sedemnásť hodín štyridsaťpäť minút, o ôsmej hodine päťdesiat minút
      const m = value(numbers[1]);
      words += ` ${hour} ${cardinal(m, Case.NOMINATIVE, Gender.FEMININE)} ${form(MINUTE, m, Case.NOMINATIVE)}`;
    } else if (c === Case.NOMINATIVE && numbers.length === 3) {
      // v čase 15:15:19: pätnásť hodín pätnásť minút devätnásť sekúnd
      const m = value(numbers[1]);
      const s = value(numbers[2]);
      words += ` ${hour} ${cardinal(m, c, Gender.FEMININE)} ${form(MINUTE, m, c)} ${cardinal(s, c, Gender.FEMININE)} ${form(SECOND, s, c)}`;
    } else {
      for (let i = 1; i < numbers.length; ++i) {
        const part = numbers[i].integer;
        words += " " + (part[0] === "0" ? digits(part) : cardinal(value(numbers[i])));
      }
    }
    return words + closingDot(match.suffix, match.context);
  }

  protected override readDecade(match: Match): string | undefined {
    // 1980s, '80s, 90's: osemdesiate roky, v osemdesiatych rokoch; only a round number of tens (and 30s is seconds)
    const n = value(match.numbers[0]);
    const apostrophe = match.text.includes("'") || match.text.includes("’");
    if (
      n % 10n !== 0n ||
      n % 100n === 0n ||
      (size(match.numbers[0].integer) < 4 && isDigit(match.text[0]) && !apostrophe)
    ) {
      return undefined;
    }
    // 90's rap, of the 1970s: with no preposition, a decade names a time of something, in the genitive
    const cases = casesAfter(governor(match.context));
    const c = cases.length > 1 && cases[0] === Case.NOMINATIVE ? Case.GENITIVE : cases[0];
    // v 90's rokoch: the noun written already, in its own case
    const written = YEARS.plural.indexOf(toLower(match.context.after()));
    if (written >= 0) {
      return ordinal(n % 100n, written as Case, YEARS.gender, true);
    }
    return `${ordinal(n % 100n, c, YEARS.gender, true)} ${YEARS.plural[c]}`;
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 49°12'30": štyridsaťdeväť stupňov dvanásť minút tridsať sekúnd
    const nouns = [UNITS["°"], UNITS["min"], SECOND];
    return join(match.numbers.map((number, i) => amount(number, nouns[i], Case.NOMINATIVE)));
  }

  protected override readOrdinal(match: Match): string | undefined {
    let words = this.ordinalReading(match);
    const tail = match.context.tail();
    if (words !== undefined && tail.length > 0 && isAlpha(tail[0])) {
      words += " "; // 20.storočia
    }
    return words;
  }

  // The words of an ordinal, before the space a glued one takes
  private ordinalReading(match: Match): string | undefined {
    // 3. miesto, 23. februára; but "skončil 3. Potom" ends a sentence
    // 12. a 13. apríla, 17., 18. a 19. kole: the noun of the last of the list
    let context = match.context;
    for (let next = coordinated(context); next; next = coordinated(context)) {
      context = next;
    }
    const words = firstWords(context.tail(), 1);
    const next = words.length === 0 ? [] : stripped(words[0]);
    const n = value(match.numbers[0]);
    // s. 8. ALF: a page number is a cardinal, its dot ending the sentence
    if (match.context.before() === "strana") {
      return undefined;
    }
    // 1. FC Košice, 1. SNP: an ordinal naming a club, before its abbreviation; but a year or an amount ending a
    // sentence stays a number: v roku 2024. USA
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
    // skončila 25. celkovo: a place after a verb of finishing agrees with its subject, in the gender of the verb
    const verb = context.before();
    if (verb.startsWith("skonči") && str(next) === "celkovo") {
      const g = verb.endsWith("la") ? Gender.FEMININE : verb.endsWith("lo") ? Gender.NEUTER : Gender.MASCULINE;
      return ordinal(n, Case.NOMINATIVE, g);
    }
    const found = agreementOf(context);
    // 90. rokov: a decade, of tens only
    if ((YEARS.plural as readonly string[]).includes(toLower(str(next))) && (n % 10n || n >= 100n)) {
      return undefined;
    }
    return ordinal(n, found.grammaticalCase, found.gender, found.plural);
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const role = romanRole(match, ROMAN_CUES);
    // Jánom V. dopustiť: one letter after a common first name is an initial
    const span = match.numbers[0].span;
    const letter = span.end - span.begin === 1;
    // Matej I. Huňady, Štefan I. pravdepodobne: I. after a regnal name is no initial, unlike Ján V.
    const before = lastWords(match.context.head(), 1);
    const king = before.length === 0 ? [] : stripped(before[before.length - 1]);
    const first = n === 1n && king.length > 0 && isUpper(king[0]) && NAMES.has(match.context.before());
    if (first || (role === RomanRole.NAME && !(letter && COMMON_NAMES.has(match.context.before())))) {
      // Karol IV., Karola IV.: Karol Štvrtý, Karola Štvrtého, in the case and gender of the name
      const [c, gender] = NAMES.get(match.context.before())!;
      const words = ordinal(n, c, gender);
      return toUpper(words[0]) + words.slice(1);
    }
    if (role === RomanRole.BEFORE) {
      // Bratislava V Bratislave: one letter before a capitalized word is the preposition
      const after = match.context.tail();
      let k = 0;
      while (k < after.length && after[k] === " ") {
        k++;
      }
      if (letter && !match.text.endsWith(".") && k < after.length && isUpper(after[k])) {
        return undefined;
      }
      // Tesla Model X: one letter after model names the model
      if (letter && match.context.before().startsWith("model")) {
        return undefined;
      }
      return cardinal(n); // kapitola štyri
    }
    const previous = match.context.before();
    if (letter && COMMON_NAMES.has(previous)) {
      return undefined;
    }
    const dotted = match.text.endsWith(".") || match.context.tail()[0] === ".";
    // Felipeho VI., Hansa Adama II.: another regnal name, in the case of its ending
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
    // Rocky II, Šachta XVI: without its dot after a name, a cardinal (of I, V and X, but V or X alone, after a name of
    // at least three letters, not an abbreviation: Snapdragon X Elite, V hlave, ERM II)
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
      // (a name in -a only before no lowercase word: Štefánika III. triedy is an order's class)
      const final = name[name.length - 1];
      const consonant = isLower(final) && !contains("aáäeéiíoóôuúyý", final);
      // Mustafa III. sa, Aje II. alebo, Ramesse II.: a name in a vowel too, before a conjunction, sa, or the end
      const loose = next === "" || next === "a" || next === "sa" || next === "alebo";
      const c =
        previous.endsWith("ho") || (previous.endsWith("a") && !lowercase)
          ? Case.GENITIVE
          : previous.endsWith("ovi")
            ? Case.DATIVE
            : previous.endsWith("om")
              ? Case.INSTRUMENTAL
              : // Gregor VII. sa: a name in a consonant is a nominative (but Tatran II. liga)
                (consonant || loose) && !ORDINAL_FORMS.has(next)
                ? Case.NOMINATIVE
                : undefined;
      if (c !== undefined) {
        const words = ordinal(n, c);
        return toUpper(words[0]) + words.slice(1);
      }
    }
    // XX. storočie, II. svetová vojna, V. zjazd: an ordinal agreeing with the lowercase word after it, with its dot, or
    // a known noun or a word of world (V. ročník, but V roku)
    if ((dotted && lowercase) || ((ORDINAL_FORMS.has(next) || next.startsWith("svetov")) && !letter)) {
      const found = agreementOf(match.context);
      return ordinal(n, found.grammaticalCase, found.gender, found.plural);
    }
    return undefined;
  }

  protected override readCompound(match: Match): string | undefined {
    // 25-ročný: dvadsaťpäťročný
    const number = match.numbers[0];
    if (number.fraction !== "" || !isLower(String.fromCodePoint(match.suffix.codePointAt(0)!))) {
      return `${this.readNumber(number, match)}-${match.suffix}`;
    }
    return Slovak.#glued(value(number), match.suffix);
  }

  protected override readPlain(match: Match): string | undefined {
    const number = match.numbers[0];
    if (number.fraction === "" && number.integer.length <= 2 && match.suffix === "") {
      const date = monthDate(value(number), match.context);
      if (date !== undefined) {
        return date; // Dňa 30 októbra: tridsiateho októbra
      }
    }
    const words = this.readNumber(number, match);
    return match.suffix === "r." ? `${words} roku` : words; // 2020 r.
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // 249,50 €: dvesto štyridsaťdeväť eur päťdesiat centov; 0,99 €: deväťdesiatdeväť centov; 3 mld. €: tri miliardy
    // eur
    const currency = CURRENCIES[match.unit];
    const written = numberAmountCase(match.context, number);
    let c = written;
    // vo výške 1,20 €: jedného eura dvadsiatich centov, but vo výške 50 eur
    const word = governor(match.context);
    if (number.fraction !== "" && (word === "výške" || word === "výšku")) {
      c = Case.GENITIVE;
    }
    if (match.scale !== "") {
      return `${amount(number, SCALES[match.scale], written)} ${currency.plural[Case.GENITIVE]}`;
    }
    const hundredth = HUNDREDTHS.get(match.unit);
    if (number.fraction.length !== 2 || hundredth === undefined) {
      return amount(number, currency, written);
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
    return (
      amount(number, SCALES[match.scale], numberAmountCase(match.context, number)) +
      closingDot(match.scale, match.context)
    );
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return amount(number, PERCENT, numberAmountCase(match.context, number)) + spacedSuffix(match);
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    if (match.unit === "x" && number.fraction === "") {
      return Slovak.#glued(value(number), match.unit); // 5x: five times, one word
    }
    // 12° ležiak, v 45° uhle: degrees before a noun are an adjective, dvanásťstupňový ležiak, v štyridsaťpäťstupňovom
    // uhle; by the forms of uhol, else by a noun in a consonant (a masculine nominative)
    // 28 600 s, 510 s): seconds only before punctuation, as s before a word or a number is the preposition, and s.
    // after a number of pages; but a time's seconds are seconds (trval 1:42.)
    const rest = match.context.tail();
    if (match.unit === "s" && match.separator !== "′" && rest.length > 0 && !contains(",;)", rest[0])) {
      return undefined;
    }
    const next = match.context.after();
    if (
      match.unit === "°" &&
      number.fraction === "" &&
      next !== "" &&
      isLower(String.fromCodePoint(next.codePointAt(0)!))
    ) {
      const angle = ANGLES.get(next);
      const points = [...next];
      const consonant =
        points.length >= 4 &&
        !NOT_NOUNS.has(next) &&
        // 48° južnej šírky: an adjective in -ej is no noun
        !next.endsWith("ej") &&
        points.every((c) => isAlpha(c)) &&
        !contains("aáäeéiíoóôuúyý", points[points.length - 1]);
      if (angle !== undefined || consonant) {
        // pod 45° uhlom: the listed noun's ending first (stupňovým), then the nominative of an unlisted one
        return `${combining(value(number))}stupňov${angle ?? "ý"}`;
      }
    }
    // vo výške 5 cm: piatich centimetrov (but v nadmorskej výške 579 m, vo výške asi 58°)
    const height = match.context.before() === "výške" && match.context.before(2) === "vo";
    let c = height && number.fraction === "" ? Case.GENITIVE : numberAmountCase(match.context, number);
    // trval 1:42: jednu minútu, the accusative of a time a verb of duration governs
    if (c === Case.NOMINATIVE && followsStem(match.context, NOTATION.durationCues)) {
      c = Case.ACCUSATIVE;
    }
    return amount(number, UNITS[match.unit], c) + closingDot(match.unit, match.context);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // 3-1 in a text of sport is a score (tri jeden), any other a range (desať až pätnásť), as is one of an amount
    const small = from.integer.length <= 2 && to.integer.length <= 2;
    const after = firstWords(match.context.tail(), 2);
    const unit = after.length > 1 ? str(stripped(after[1])) : "";
    const amount =
      match.kind !== Kind.RANGE ||
      (unit !== "s" && Object.hasOwn(UNITS, unit)) ||
      Object.hasOwn(CURRENCIES, unit) ||
      unit === "%";
    const score = !amount && (isScore(match, SPORT_WORDS) || (small && mentions(match.context, SPORT_WORDS)));
    // Boeing 737-800, VDM 9-12176: after a name (a capitalized word, no preposition), a model's code, its hyphen kept
    // (a space would join 737 800 into one number)
    const before = lastWords(match.context.head(), 2); // ... Boeing 737, the range's joiner after its first number
    const name: Text = before.length < 2 || !isDigit(before[before.length - 1][0]) ? [] : before[before.length - 2];
    const tail = match.context.tail();
    // Sezóna 1930-1931: but two years, the second later, are a range after a name too
    const years = size(from.integer) === 4 && size(to.integer) === 4 && value(from) < value(to);
    const model =
      match.kind === Kind.RANGE &&
      !years &&
      name.length >= 2 &&
      isUpper(name[0]) &&
      name.every((c) => isAlpha(c)) &&
      !PREPOSITION_CASES.has(lower(name)) &&
      tail[digitsEnd(tail, 0)] !== "/"; // NKP 101-37/1 reads as a code
    // od 8:00-16:30: od ôsmej do šestnástej tridsať; a range of clock times is no model's code
    if (joinsClockTimes(match, ":.") && !mentions(match.context, SPORT_WORDS)) {
      return match.context.before(2) === "od" ? " do " : this.joiners().range;
    }
    return score ? this.joiners().score : model ? "-" : this.joiners().range;
  }

  // The noun an amount counts: its scale (3 mld. €), else its currency, unit or percent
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

  // A number joined to the word it makes: päťročný, dvadsaťnásobok; 3x, 2krát: trikrát, dvakrát; 5-tich: piatich
  static #glued(n: bigint, suffix: string): string {
    if (suffix === "x" || suffix === "krát") {
      return n === 1n ? "raz" : `${cardinal(n)}krát`;
    }
    if (suffix === "tich") {
      return cardinal(n, Case.GENITIVE);
    }
    return combining(n) + suffix;
  }
}

let instance: Slovak | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Slovak());
}
