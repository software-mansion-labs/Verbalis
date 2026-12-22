import {
  DatePattern,
  Pattern,
  PhonePattern,
  RomanPattern,
  SecondsPattern,
  SuffixPattern,
} from "../../numbers/patterns.ts";
import { Kind, match as makeMatch, numeral, type Match, type Numeral } from "../../numbers/match.ts";
import {
  codeValue,
  CURRENCY_SIGNS,
  digitsAt,
  fitsClock,
  fractionOf,
  isScore,
  isSpokenDigits,
  isYearValue,
  mentions,
  parseValue,
  PRIMES,
  toDigits,
  value,
} from "../../numbers/scanning.ts";
import { lastWords, stripped, wordsOf, wordsUntil } from "../../text/context.ts";
import {
  digitsEnd,
  isClearAfter,
  isClearBefore,
  isDigitAfter,
  join,
  keysAt,
  skipSpace,
  type Keys,
} from "../../text/scan.ts";
import { contains, size, startsWith, str, toLower, type Text } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isUpper, isWord, toUpper } from "../../text/unicode.ts";
import { Case, Gender } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ANGLE,
  APOSTROPHES,
  ARTICLES,
  DECADE_MARKS,
  GENITIVE_PREPOSITIONS,
  MEASURE_NOUNS,
  TEMPERATURE_WORDS,
  CENTIMETRE,
  DECADE_WORDS,
  FEMININE_ARTICLES,
  HALVES,
  LENGTH_WORDS,
  LIST_WORDS,
  MODIFIER_WORDS,
  ONE_AND_HALF,
  RANGE_WORDS,
  REGNAL_ARTICLES,
  ROMAN_NUMBERED,
  SHOT_WORDS,
  SIGN_WORDS,
  YEAR_WORDS,
  CENTS,
  COMBINING_ONES,
  COMBINING_TENS,
  COMBINING_TENS_BEFORE,
  COMPOUND_STEMS,
  CURRENCIES,
  DATE_FORMAT,
  DAYS,
  FEMININE_NAMES,
  GENITIVE_WORDS,
  ACCUSATIVE_WORDS,
  GREEK_NUMERALS,
  GROUP_WORDS,
  HOUR,
  HOUR_WORDS,
  HUNDREDS,
  HUNDREDS_BEFORE_ARI,
  HUNDREDS_GENITIVE,
  JOINERS,
  KERAIAS,
  LAW_WORDS,
  LEARNED_ONES,
  LETTER_NAMES,
  MINUTE,
  MONTH_WORDS,
  MONTHS,
  NOTATION,
  NOUNS,
  NUMBERED_NOUNS,
  NUMBERED_THINGS,
  ONES,
  ORDINAL_ENDINGS,
  ORDINAL_HUNDREDS,
  ORDINAL_ONES,
  ORDINAL_SUFFIXES,
  ORDINAL_TENS,
  ORDINAL_THOUSANDS,
  PHONE_FORMATS,
  REGNAL_NAMES,
  SCALE_NOUNS,
  SCALES,
  SCHOOLS,
  SCORE_WORDS,
  SECOND,
  SPORT_WORDS,
  STOP_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  THOUSANDS,
  TIME_WORDS,
  UNITS,
  WEEKDAYS,
  type Noun,
} from "./constants.ts";

// The gender and case a number agrees with: τρεις άνδρες, τριών χωρών, τρία παιδιά
interface Inflection {
  gender: Gender;
  grammaticalCase: Case;
}

function inflection(gender: Gender = Gender.NEUTER, grammaticalCase: Case = Case.NOMINATIVE): Inflection {
  return { gender, grammaticalCase };
}

// The column of a Noun's forms: nominative, accusative, genitive
function slot(c: Case): number {
  return c === Case.GENITIVE ? 2 : c === Case.ACCUSATIVE ? 1 : 0;
}

// A word in a gender and case, from its forms by gender (masculine, feminine, neuter) and slot: μισή, την, μιάμιση
function formOf(forms: readonly (readonly string[])[], f: Inflection): string {
  return forms[f.gender][slot(f.grammaticalCase)];
}

// A word as the tables hold it: lowercase, with a final sigma (ΤΗΣ: της), without an ano teleia (μέρες·: μέρες)
function normalized(word: string): string {
  const out = toLower(word.replace(/[\u0387\u00B7]+$/u, ""));
  return out.endsWith("σ") ? `${out.slice(0, -1)}ς` : out;
}

// Whether a number's integer part is empty or fits 18 digits, so its words can say it: longer ones are read digit by
// digit
function fits(number: Numeral): boolean {
  return number.integer === "" || parseValue(number.integer) !== undefined;
}

// Whether a day exists in a month: not 30/02 or 31/04
function isDayOf(day: bigint, month: bigint): boolean {
  return month >= 1n && month <= 12n && day >= 1n && day <= BigInt(DAYS[Number(month) - 1]);
}

// A Greek letter, accented or not; not the ano teleia (U+0387) inside the range
function isGreek(c: string | undefined): boolean {
  return c !== undefined && c.length === 1 && c >= "Ά" && c <= "ώ" && c !== "\u0387";
}

// A word without its accents, as all-caps Greek writes it: ΜΑΡΤΙΟΥ, μαρτιου for μαρτίου
function unaccented(word: string): string {
  const accented = "άέήίόύώΐΰϊϋ";
  const plain = "αεηιουωιυιυ";
  return [...word].map((c) => (accented.includes(c) ? plain[accented.indexOf(c)] : c)).join("");
}

// NOUNS and MONTH_WORDS by their unaccented words, which all-caps text matches: ΑΝΔΡΕΣ, ΜΑΡΤΙΟΥ
const UNACCENTED_NOUNS: ReadonlyMap<string, Gender> = new Map(
  [...NOUNS].map(([word, gender]) => [unaccented(word), gender] as const),
);
const UNACCENTED_MONTHS: ReadonlySet<string> = new Set([...MONTH_WORDS].map(unaccented));

// A Greek numeral with its keraia or a Roman one, maybe in a list: Γ', ΙΕ΄, β',, IV; not the article ο
function isNumeral(word: string): boolean {
  const chars = [...word];
  if (chars[chars.length - 1] === ",") {
    chars.pop();
  }
  if (chars.length > 0 && KERAIAS.includes(chars[chars.length - 1])) {
    chars.pop();
    return chars.length > 0 && chars.length <= 3 && chars.every((c) => GREEK_NUMERALS.has(toUpper(c)));
  }
  return chars.length > 0 && chars.length <= 6 && chars.every((c) => "IVXLCDM".includes(c));
}

function isJoining(word: string): boolean {
  return word === "και" || word === "ή";
}

function endsWithAny(word: string, endings: readonly string[]): boolean {
  return endings.some((ending) => word.endsWith(ending));
}

// ------------------------
// ----- Number words -----
// ------------------------

function one(f: Inflection): string {
  const i = slot(f.grammaticalCase);
  switch (f.gender) {
    case Gender.MASCULINE:
      return ["ένας", "έναν", "ενός"][i];
    case Gender.FEMININE:
      return ["μία", "μία", "μίας"][i];
    default:
      return i === 2 ? "ενός" : "ένα";
  }
}

// 3, 4, 13, and 14 in a gender and case: τρεις, τρία, τριών
function declined(head: string, n: bigint, f: Inflection): string {
  const four = n % 10n === 4n;
  if (f.grammaticalCase === Case.GENITIVE) {
    return head + (four ? "τεσσάρων" : "τριών");
  }
  if (f.gender === Gender.NEUTER) {
    return head + (four ? "τέσσερα" : "τρία");
  }
  return head + (four ? "τέσσερις" : head === "" ? "τρεις" : "τρείς");
}

function belowHundred(n: bigint, f: Inflection): string {
  if (n === 1n) {
    return one(f);
  }
  if (n === 3n || n === 4n) {
    return declined("", n, f);
  }
  if (n === 13n || n === 14n) {
    return declined("δεκα", n, f);
  }
  if (n < 20n) {
    return ONES[Number(n)];
  }
  const tens: string = TENS[Number(n / 10n)];
  return n % 10n ? `${tens} ${belowHundred(n % 10n, f)}` : tens;
}

// διακόσιοι, διακόσιους, διακόσιες, διακόσια, διακοσίων; χίλιοι, ..., χιλίων
function hundreds(stem: string, genitive: string, f: Inflection): string {
  if (f.grammaticalCase === Case.GENITIVE) {
    return `${genitive}ων`;
  }
  switch (f.gender) {
    case Gender.MASCULINE:
      return stem + (f.grammaticalCase === Case.ACCUSATIVE ? "ους" : "οι");
    case Gender.FEMININE:
      return `${stem}ες`;
    default:
      return `${stem}α`;
  }
}

function belowThousand(n: bigint, f: Inflection): string {
  const h = n / 100n;
  const rest = n % 100n;
  if (h === 0n) {
    return belowHundred(rest, f);
  }
  const head = h === 1n ? (rest ? "εκατόν" : "εκατό") : hundreds(HUNDREDS[Number(h)], HUNDREDS_GENITIVE[Number(h)], f);
  return rest ? `${head} ${belowHundred(rest, f)}` : head;
}

function whole(n: bigint, f: Inflection): string {
  for (const [scale, noun] of SCALE_NOUNS) {
    if (n >= scale) {
      const rest = n % scale;
      return count(n / scale, noun, f.grammaticalCase) + (rest ? ` ${whole(rest, f)}` : "");
    }
  }
  if (n >= 1000n) {
    const k = n / 1000n;
    const rest = n % 1000n;
    const head = k === 1n ? hundreds("χίλι", "χιλί", f) : count(k, THOUSANDS, f.grammaticalCase);
    return rest ? `${head} ${belowThousand(rest, f)}` : head;
  }
  return belowThousand(n, f);
}

function cardinal(n: bigint, f: Inflection = inflection()): string {
  return n === 0n ? ONES[0] : whole(n, f);
}

// A number with the noun it counts: ένας τόνος, τρεις τόνους, τριών χιλιάδων
function count(n: bigint, noun: Noun, c: Case): string {
  return `${cardinal(n, inflection(noun.gender, c))} ${(n === 1n ? noun.one : noun.many)[slot(c)]}`;
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// An ordinal with an ending as written after its digits: 21ος εικοστός πρώτος, 13ου δέκατου τρίτου; undefined from
// 10000
function ordinal(n: bigint, ending: string): string | undefined {
  const endings = ORDINAL_ENDINGS.get(ending);
  if (n === 0n || n >= 10000n || endings === undefined) {
    return undefined;
  }
  const [plain, stressed] = endings;
  const parts: string[] = [];
  if (n >= 1000n) {
    parts.push(ORDINAL_THOUSANDS[Number(n / 1000n)] + stressed);
  }
  const h = (n / 100n) % 10n;
  if (h) {
    parts.push(ORDINAL_HUNDREDS[Number(h)] + stressed);
  }
  const rest = n % 100n;
  if (rest >= 1n && rest <= 12n) {
    parts.push(ORDINAL_ONES[Number(rest)] + plain);
  } else if (rest) {
    const t = rest / 10n;
    const u = rest % 10n;
    parts.push(ORDINAL_TENS[Number(t)] + (t === 1n ? plain : stressed));
    if (u) {
      parts.push(ORDINAL_ONES[Number(u)] + plain);
    }
  }
  return join(parts);
}

// The ending of an ordinal in a gender and case: πρώτος, πρώτο, πρώτου; πρώτη, πρώτης; πρώτο, πρώτου
function endingOf(f: Inflection): string {
  const i = slot(f.grammaticalCase);
  switch (f.gender) {
    case Gender.MASCULINE:
      return ["ος", "ο", "ου"][i];
    case Gender.FEMININE:
      return ["η", "η", "ης"][i];
    default:
      return i === 2 ? "ου" : "ο";
  }
}

// The fraction of a decimal: a whole number, with its leading zeros as μηδέν (0,05: μηδέν πέντε)
function decimals(fraction: string): string {
  const zeros = fraction.search(/[^0]/);
  if (zeros < 0) {
    return digits(fraction);
  }
  const n = parseValue(fraction.slice(zeros));
  const rest = n !== undefined ? cardinal(n) : digits(fraction.slice(zeros));
  return zeros ? `${digits(fraction.slice(0, zeros))} ${rest}` : rest;
}

// The day of a date: feminine, but the first is πρώτη
function day(n: bigint): string {
  return n === 1n ? "πρώτη" : cardinal(n, inflection(Gender.FEMININE));
}

// A word made with a number: 45χρονος σαρανταπεντάχρονος, 3ήμερο τριήμερο, 24ωρο εικοσιτετράωρο
function compound(n: bigint, rest: string, stressed: boolean): string | undefined {
  if (n >= 100n && n < 1000n && n % 100n === 0n && rest.startsWith("άρ")) {
    return HUNDREDS_BEFORE_ARI[Number(n / 100n)] + rest; // κατοστάρι
  }
  if (n === 0n || n >= 100n) {
    return undefined;
  }
  let head: string;
  const t = Number(n / 10n);
  const u = Number(n % 10n);
  if (!stressed && n < BigInt(LEARNED_ONES.length)) {
    head = n === 5n && rest.startsWith("ήμερ") ? "πενθ" : LEARNED_ONES[Number(n)];
  } else if (stressed && (n === 2n || n === 3n)) {
    head = n === 2n ? "δί" : "τρί";
  } else {
    head =
      n < 20n ? COMBINING_ONES[Number(n)] : u === 0 ? COMBINING_TENS[t] : COMBINING_TENS_BEFORE[t] + COMBINING_ONES[u];
    if (!stressed) {
      // σαρανταπενταετής: without the stress, which the rest carries
      const last = head[head.length - 1];
      head = head.slice(0, -1) + (last === "ά" ? "α" : last === "ό" ? "ο" : last);
    }
  }
  if (rest.startsWith("άρ")) {
    // πενηντάρι, δεκάρι: the stress is the rest's
    head = head.slice(0, -1);
    if (n === 2n || n === 3n) {
      head = n === 2n ? "δυ" : "τρι"; // δυάρι, τριάρι
    }
  }
  return head + rest;
}

// -------------------
// ----- Context -----
// -------------------

function isMonth(word: string): boolean {
  const w = normalized(word);
  return MONTH_WORDS.has(w) || UNACCENTED_MONTHS.has(w);
}

function isNumberWord(word: string): boolean {
  const chars = [...word];
  return (
    chars.length > 0 &&
    chars.every((c) => isDigit(c) || c === "." || c === "," || c === "%" || c === "+" || c === "-" || c === "−") &&
    chars.some((c) => isDigit(c))
  );
}

function isJoiner(word: string): boolean {
  return (
    word === "-" ||
    word === "–" ||
    word === "έως" ||
    word === "ως" ||
    word === "ή" ||
    word === "και" ||
    word === "μέχρι" ||
    word === "/" ||
    word === "με"
  );
}

// The gender of a word after a number, from the table or its ending; undefined if it doesn't look like a noun or an
// adjective. One counts a singular (μία ώρα, ένας μήνας), the others a plural (ώρες, μήνες).
function genderOf(word: string, singular: boolean): Gender | undefined {
  const known = NOUNS.get(word) ?? UNACCENTED_NOUNS.get(word); // ΑΝΔΡΕΣ
  if (known !== undefined) {
    return known;
  }
  if (size(word) < 2 || STOP_WORDS.has(word) || ![...word].every(isGreek)) {
    return undefined;
  }
  if (endsWithAny(word, ["οι", "οί", "ους", "ούς", "είς"]) || (endsWithAny(word, ["τες", "τές"]) && !singular)) {
    return Gender.MASCULINE;
  }
  if (singular) {
    if (endsWithAny(word, ["ος", "ός", "ας", "άς", "ης", "ής"])) {
      return Gender.MASCULINE;
    }
    if (endsWithAny(word, ["α", "ά", "η", "ή"])) {
      return Gender.FEMININE;
    }
    return endsWithAny(word, ["ο", "ό", "ι", "ί", "μα"]) ? Gender.NEUTER : undefined;
  }
  if (endsWithAny(word, ["ες", "ές", "εις"])) {
    return Gender.FEMININE;
  }
  return endsWithAny(word, ["α", "ά", "η", "ων", "ών"]) ? Gender.NEUTER : undefined;
}

// The case a word's ending gives it, if it tells: -ων genitive, -ους accusative, -οι nominative
function caseOf(word: string, gender: Gender, singular: boolean): Case | undefined {
  if (endsWithAny(word, ["ων", "ών"])) {
    return Case.GENITIVE;
  }
  if (gender === Gender.MASCULINE) {
    if (endsWithAny(word, ["ους", "ούς"]) || (singular && endsWithAny(word, ["ο", "ό", "α", "ά", "η", "ή", "έ"]))) {
      return Case.ACCUSATIVE;
    }
    if (endsWithAny(word, ["ου", "ού"])) {
      return Case.GENITIVE;
    }
    if (endsWithAny(word, ["οι", "οί"]) || (singular && endsWithAny(word, ["ος", "ός", "ας", "άς", "ης", "ής"]))) {
      return Case.NOMINATIVE;
    }
  }
  if (singular && gender === Gender.FEMININE && endsWithAny(word, ["ας", "άς", "ης", "ής"])) {
    return Case.GENITIVE;
  }
  if (singular && gender === Gender.NEUTER && endsWithAny(word, ["ου", "ού", "ους", "ατος"])) {
    return Case.GENITIVE;
  }
  return undefined;
}

// A word of a code or of a number already read, which stands between a number and its article: των Fiat A.74 840 hp
function isCodeWord(word: string): boolean {
  return (
    [...word].some((c) => isDigit(c) || (c.codePointAt(0)! < 0x250 && isAlpha(c))) ||
    (ONES as readonly string[]).includes(word) ||
    (TENS as readonly string[]).includes(word)
  );
}

// How far caseBefore looks back: over a modifier and a sign (σε περίπου +3), over the first number and its unit to the
// μεταξύ of a pair (μεταξύ +2 °C και +5), and over a name and its codes (των Fiat A.74 R.C.38 840 hp)
const MODIFIER_REACH = 3;
const PAIR_REACH = 5;
const CODE_REACH = 8;

// The word before a number past modifiers and signs, and its distance: των περίπου τριών, έως και 3 °C, έως +12 °C,
// μεταξύ +2°C; but σε ύψους +115μ. keeps the sign
function cueBefore(match: Match): [string, number] {
  let previous = normalized(match.context.before());
  let k = 1;
  for (; k <= MODIFIER_REACH; ++k) {
    const second = normalized(match.context.before(k + 1));
    const sign =
      SIGN_WORDS.has(previous) &&
      (ACCUSATIVE_WORDS.has(second) || GENITIVE_PREPOSITIONS.has(second) || isJoining(second));
    if (!MODIFIER_WORDS.has(previous) && !sign && !(previous === "και" && second === "έως")) {
      break;
    }
    previous = second;
  }
  return [previous, k];
}

// μεταξύ +2°C και +5°C: the second number of a μεταξύ is in its genitive too
function afterBetween(match: Match, k: number): boolean {
  for (let j = k + 1; j <= k + PAIR_REACH; ++j) {
    const word = normalized(match.context.before(j));
    if (word === "μεταξύ") {
      return true;
    }
    if (word === "" || GENITIVE_WORDS.has(word) || GENITIVE_PREPOSITIONS.has(word) || ACCUSATIVE_WORDS.has(word)) {
      return false;
    }
  }
  return false;
}

// The case of a number by the word before it, where its noun doesn't tell
function caseBefore(match: Match): Case {
  let [previous, k] = cueBefore(match);
  if (previous === "και" && afterBetween(match, k)) {
    return Case.GENITIVE;
  }
  // των Fiat A.74 R.C.38 840 hp: an amount after a name and its codes, in the case of their article
  for (let j = k; match.kind === Kind.UNIT && isCodeWord(previous) && j < k + CODE_REACH;) {
    previous = normalized(match.context.before(++j));
  }
  if (
    GENITIVE_WORDS.has(previous) ||
    GENITIVE_PREPOSITIONS.has(previous) ||
    previous === "τού" ||
    MEASURE_NOUNS.has(previous)
  ) {
    return Case.GENITIVE;
  }
  return ACCUSATIVE_WORDS.has(previous) ? Case.ACCUSATIVE : Case.NOMINATIVE;
}

// A four-digit year: το 2024, του 1821, years stay neuter
function isYear(number: Numeral): boolean {
  return (
    number.integer.length === 4 && !number.grouped && number.fraction === "" && isYearValue(value(number), 1000n, 2100n)
  );
}

// A day before its month, maybe in a range: 15 Μαρτίου, 1-3 Ιουνίου
function isDay(match: Match, n: bigint): boolean {
  if (n < 1n || n > 31n || match.numbers[0].integer.length > 2 || match.numbers[0].fraction !== "") {
    return false;
  }
  for (let k = 1; k <= 4; ++k) {
    const word = match.context.after(k);
    if (word === "" || !(isNumberWord(word) || isJoiner(word))) {
      return isMonth(word);
    }
  }
  return false;
}

// The inflection of a number by the words around it: the noun it counts (or an adjective agreeing with it), else the
// article before it; a number alone, or one that names something (άρθρο 4), is neuter
function cuesOf(match: Match, n: bigint): Inflection {
  const previous = normalized(match.context.before());
  if (NUMBERED_NOUNS.has(previous)) {
    return inflection();
  }
  if (isDay(match, n)) {
    return inflection(Gender.FEMININE);
  }
  const hours = previous === "ώρα" || previous === "ώρες"; // ώρα 3: τρεις, unless a noun after says otherwise
  // 1-10%, 1 έως δέκα τοις εκατό: a range of percentages, neuter
  for (let k = 1; k <= 6; ++k) {
    const word = match.context.after(k);
    if (word.includes("%") || word === "τοις") {
      return inflection();
    }
    if (k > 1 && !isNumberWord(word) && !isJoiner(word) && ![...word].some((c) => "αεηιουω".includes(c))) {
      break;
    }
  }
  // από 1 έως 3 μέρες: a number before a joiner and another number counts the plural noun after them
  let singular = n === 1n;
  let joined = false;
  let gender: Gender | undefined;
  let noun = "";
  for (let k = 1; k <= 4 && gender === undefined; ++k) {
    const word = match.context.after(k);
    const chars = [...word];
    // ΠΑΟΚ, but not ΜΕΡΕΣ or ΜΑΡΤΙΟΥ: an all-caps word is a name unless it reads as a noun or a month
    const name =
      chars.length > 1 &&
      isUpper(chars[0]) &&
      isUpper(chars[1]) &&
      genderOf(unaccented(normalized(word)), singular) === undefined &&
      !isMonth(word);
    if (word === "" || !isAlpha(chars[0]) || name) {
      if (isJoiner(word) || (isNumberWord(word) && (!singular || joined))) {
        joined = true;
        singular = false;
        continue;
      }
      break;
    }
    noun = normalized(word);
    if (isJoiner(noun)) {
      joined = true;
      singular = false;
      continue;
    }
    gender = genderOf(noun, singular);
    if (gender === undefined) {
      break;
    }
  }
  if (hours && gender === undefined) {
    return inflection(Gender.FEMININE);
  }
  const number = match.numbers[0];
  if (isYear(number) && match.kind === Kind.NUMBER) {
    const year = YEAR_WORDS.has(previous) || isMonth(previous) || gender === undefined || !NOUNS.has(noun);
    if (year) {
      return inflection();
    }
  }
  if (gender === undefined) {
    return inflection(ARTICLES.get(previous) ?? Gender.NEUTER, caseBefore(match));
  }
  return inflection(gender, caseOf(noun, gender, singular) ?? caseBefore(match));
}

// The inflection of a number in its match: by its unit, currency, or scale, or by the words around a plain number
function inflectionIn(match: Match, n: bigint): Inflection {
  switch (match.kind) {
    case Kind.UNIT:
      return inflection(UNITS[match.unit].gender, caseBefore(match));
    case Kind.MONEY:
      return inflection(
        match.scale === "" ? CURRENCIES[match.unit].gender : SCALES[match.scale].gender,
        caseBefore(match),
      );
    case Kind.SCALE:
      return inflection(SCALES[match.scale].gender, caseBefore(match));
    case Kind.NUMBER:
      return cuesOf(match, n);
    default:
      return inflection();
  }
}

// --------------------
// ----- Patterns -----
// --------------------

// Β΄, ΙΕ΄, ΣΤ΄: a Greek numeral written with a keraia
class GreekNumeralPattern extends Pattern {
  constructor() {
    super(Kind.ROMAN);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position)) {
      return undefined;
    }
    let end = position;
    while (end < text.length && (isUpper(text[end]) || isLower(text[end])) && end - position < 3) {
      end++;
    }
    if (
      end === position ||
      end >= text.length ||
      !contains(KERAIAS, text[end]) ||
      !isClearAfter(text, end + 1) ||
      (end === position + 1 && contains(APOSTROPHES, text[end]) && GreekNumeralPattern.elided(text, position))
    ) {
      return undefined;
    }
    const n = GreekNumeralPattern.numeralValue(str(text, position, end));
    if (n === undefined) {
      return undefined;
    }
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end: end + 1 },
      numbers: [numeral({ span: { begin: position, end }, integer: toDigits(n) })],
      suffix: "΄",
    });
  }

  // Μ' αρέσει, θ' ανέβω: a letter with an apostrophe is an elided word, unless a word before it numbers it: a
  // lowercase one after a list word (περίπτωση β'), an uppercase one before anything but a lowercase word, or after an
  // article, a numbered noun, or a name (η Β' εθνική, Κτίριο Β' του, Φίλιππος Β' ο Μακεδών)
  // Β', Γ' και Δ', περίπτωση α' και β': a later item of a list of numerals takes the cue of the list
  static elided(text: Text, position: number): boolean {
    const words = wordsUntil(
      text.slice(0, position),
      (window) => window.some((word) => !isNumeral(str(word)) && !isJoining(str(word))),
      true,
    ).map((word) => str(word));
    let listed = false;
    while (words.length > 0 && (isNumeral(words[words.length - 1]) || isJoining(words[words.length - 1]))) {
      listed ||= isNumeral(words[words.length - 1]);
      words.pop();
    }
    const word = words.length === 0 ? "" : words[words.length - 1];
    const previous = normalized(word);
    if (isLower(text[position])) {
      return !LIST_WORDS.has(previous);
    }
    if (listed) {
      return false;
    }
    const next = wordsOf(text.slice(position + 2, position + 6));
    const joined = next.length > 0 && isJoining(str(next[0])); // Β' και Γ'
    const lowercaseNext =
      position + 3 < text.length && text[position + 2] === " " && isLower(text[position + 3]) && !joined;
    return (
      lowercaseNext &&
      (word === "" || isLower([...word][0])) &&
      !ARTICLES.has(previous) &&
      !NUMBERED_THINGS.has(previous) &&
      !GROUP_WORDS.has(previous) &&
      !LIST_WORDS.has(previous)
    );
  }

  // The value of the letters of a Greek numeral, largest first (ΚΓ΄ 23, ΣΤ΄ 6)
  static numeralValue(letters: string): bigint | undefined {
    let upper = [...letters].map(toUpper).join("");
    if (upper.endsWith("ΣΤ")) {
      upper = `${upper.slice(0, -2)}Ϛ`;
    }
    let total = 0n;
    let last: bigint | undefined;
    for (const c of upper) {
      const v = GREEK_NUMERALS.get(c);
      if (v === undefined || (last !== undefined && v >= last)) {
        return undefined;
      }
      last = v;
      total += v;
    }
    return total;
  }
}

// 45χρονος, 3ήμερο, 24ωρο, 2πλάσιο: digits glued to a Greek word of age, time, or multiples
class CompoundWordPattern extends Pattern {
  constructor() {
    super(Kind.COMPOUND);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    const end = digitsEnd(text, position);
    if (end === position || end - position > 3) {
      return undefined;
    }
    let word = end;
    while (word < text.length && isGreek(text[word])) {
      word++;
    }
    const rest = str(text, end, word);
    const stem = COMPOUND_STEMS.some(([start]) => rest.startsWith(start));
    if (!stem || !isClearAfter(text, word) || (end - position === 3 && !rest.startsWith("άρ"))) {
      return undefined;
    }
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end: word },
      numbers: [digitsAt(text, position)],
      suffix: rest,
    });
  }
}

// '80, ’90s, ᾽90s: a decade, or a short year; read as the number (του ογδόντα)
class DecadePattern extends Pattern {
  constructor() {
    super(Kind.DECADE);
  }

  match(text: Text, position: number): Match | undefined {
    if (
      position + 3 > text.length ||
      !contains(DECADE_MARKS, text[position]) ||
      !isClearBefore(text, position, "0123456789")
    ) {
      return undefined;
    }
    const end = digitsEnd(text, position + 1);
    if (end !== position + 3) {
      return undefined;
    }
    const stop = end < text.length && text[end] === "s" ? end + 1 : end;
    if (!isClearAfter(text, stop, DECADE_MARKS)) {
      return undefined;
    }
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end: stop },
      numbers: [digitsAt(text, position + 1)],
    });
  }
}

// στο 8', στο 41′: the minute of a match, a neuter ordinal; 15’ λεπτών: minutes
class MinutePattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:'’′")) {
      return undefined;
    }
    const end = digitsEnd(text, position);
    if (
      end === position ||
      end - position > 3 ||
      end >= text.length ||
      !contains(PRIMES, text[end]) ||
      !isClearAfter(text, end + 1, "'’′0123456789\"″")
    ) {
      return undefined;
    }
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end: end + 1 },
      numbers: [digitsAt(text, position)],
      suffix: "'",
    });
  }
}

// 14ου-15ου, 1ος-3ος: a range of ordinals with their endings
class EndingRangePattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    const end = digitsEnd(text, position);
    if (end === position) {
      return undefined;
    }
    for (const first of keysAt(text, end, ORDINAL_SUFFIXES)) {
      const dash = end + first.length;
      if (dash + 1 >= text.length || (text[dash] !== "-" && text[dash] !== "–")) {
        continue;
      }
      const second = digitsEnd(text, dash + 1);
      if (second === dash + 1) {
        continue;
      }
      for (const suffix of keysAt(text, second, ORDINAL_SUFFIXES)) {
        if (isClearAfter(text, second + suffix.length)) {
          return makeMatch({
            kind: this.kind,
            span: { begin: position, end: second + suffix.length },
            numbers: [digitsAt(text, position), digitsAt(text, dash + 1)],
            suffix,
          });
        }
      }
    }
    return undefined;
  }
}

// ΑΝΤ1, Κ19, αντι-Μ2: a token of Greek letters and digits, a code as CodePattern reads one in Latin letters
class GreekCodePattern extends Pattern {
  constructor() {
    super(Kind.CODE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, "'.-") || !isWord(text[position])) {
      return undefined;
    }
    let digit = false;
    let greek = false;
    let end = position;
    while (end < text.length && (isWord(text[end]) || (text[end] === "-" && isWord(text[end + 1])))) {
      digit ||= isDigit(text[end]);
      greek ||= isGreek(text[end]);
      end++;
    }
    if (!digit || !greek) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end } });
  }
}

// R.C.38, P.V.3: Latin initials, each with its dot, and a number, a code
class InitialsCodePattern extends Pattern {
  constructor() {
    super(Kind.CODE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".")) {
      return undefined;
    }
    let end = position;
    while (end + 1 < text.length && text[end] >= "A" && text[end] <= "Z" && text[end + 1] === ".") {
      end += 2;
    }
    const digits = digitsEnd(text, end);
    if (end - position < 4 || digits === end || !isClearAfter(text, digits) || isDigitAfter(text, digits, ".,")) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end: digits } });
  }
}

// The number at a position, with a decimal part after a dot or a comma: 2,5 in 2,5e6, 09.02 in 2:09.02
function decimalAt(text: Text, position: number): Numeral {
  const number = digitsAt(text, position);
  const mark = number.span.end;
  if (mark + 1 < text.length && (text[mark] === "." || text[mark] === ",") && isDigit(text[mark + 1])) {
    const end = digitsEnd(text, mark + 1);
    return { ...number, decimalMark: text[mark], span: { begin: position, end }, fraction: str(text, mark + 1, end) };
  }
  return number;
}

// 2:09.02, 1:02:03.5: a race time, its seconds with a decimal part; read by readTime
class RaceTimePattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,:")) {
      return undefined;
    }
    const numbers = [digitsAt(text, position)];
    if (numbers[0].integer === "" || numbers[0].integer.length > 2) {
      return undefined;
    }
    for (let at = numbers[0].span.end; numbers.length < 3 && at < text.length && text[at] === ":";) {
      const next = decimalAt(text, at + 1);
      if (next.integer.length !== 2 || value(next) > 59n || next.fraction === "000") {
        return undefined; // 2:75.3; 1:50.000, a thousands group
      }
      numbers.push(next);
      if (next.fraction !== "") {
        break;
      }
      at = next.span.end;
    }
    const end = numbers[numbers.length - 1].span.end;
    if (
      numbers.length < 2 ||
      numbers[numbers.length - 1].fraction === "" ||
      !isClearAfter(text, end, ":") ||
      isDigitAfter(text, end, ".,:") ||
      (numbers.length === 2 && value(numbers[0]) > 59n)
    ) {
      return undefined;
    }
    // κλίμακα 1:50.000: a map's scale, a ratio
    const words = lastWords(text.slice(0, position), 1);
    if (words.length > 0 && normalized(str(words[words.length - 1])).startsWith("κλίμακ")) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end }, numbers, separator: ":" });
  }
}

// 1.5e-3, 2,5e6, 1e-5: a number in scientific notation. Its kind is PHONE, the one kind before SIGN with a reading a
// language can override: signs would take the minus of its exponent. readPhone tells it by its "e", which no phone
// number has.
class ScientificPattern extends Pattern {
  constructor() {
    super(Kind.PHONE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    const mantissa = decimalAt(text, position);
    const e = mantissa.span.end;
    if (mantissa.integer === "" || e >= text.length || (text[e] !== "e" && text[e] !== "E")) {
      return undefined;
    }
    let digits = e + 1;
    if (digits < text.length && contains("-−+", text[digits])) {
      digits++;
    }
    const exponent = digitsAt(text, digits);
    if (exponent.integer === "" || exponent.integer.length > 3 || !isClearAfter(text, exponent.span.end)) {
      return undefined;
    }
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end: exponent.span.end },
      numbers: [mantissa, exponent],
    });
  }
}

// ISBN 0-679-77663-X: the digits of a book number, a code read digit by digit (see readCode)
class IsbnPattern extends Pattern {
  constructor() {
    super(Kind.CODE);
  }

  match(text: Text, position: number): Match | undefined {
    if (position < 5 || str(text, position - 5, position) !== "ISBN " || !isDigit(text[position])) {
      return undefined;
    }
    let end = position;
    while (
      end < text.length &&
      (isDigit(text[end]) || (text[end] === "-" && (isDigit(text[end + 1]) || text[end + 1] === "X")))
    ) {
      end++;
    }
    end += text[end] === "X" ? 1 : 0;
    if (!isClearAfter(text, end)) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end } });
  }
}

// ΜΠΕΛΑ -6,34%, ΟΠΑΠ-0,31%: a stock's change after its ticker, a minus; SignPattern takes a capital word before a
// hyphen for a code (ABC -6)
class TickerSignPattern extends Pattern {
  constructor() {
    super(Kind.SIGN);
  }

  match(text: Text, position: number): Match | undefined {
    if (text[position] !== "-" || position < 3) {
      return undefined;
    }
    const end = position - (text[position - 1] === " " ? 1 : 0);
    let start = end;
    while (start > 0 && isGreek(text[start - 1]) && isUpper(text[start - 1])) {
      start--;
    }
    const number = decimalAt(text, position + 1);
    const percent = number.span.end;
    if (
      end - start < 2 ||
      (start > 0 && isAlpha(text[start - 1])) ||
      number.integer === "" ||
      percent >= text.length ||
      text[percent] !== "%"
    ) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end: position + 1 } });
  }
}

// 35C, -63,5C, 150W, 220V: a unit of one letter glued to its number, which the unit pattern takes only after a space;
// readUnit reads a C only as a temperature
class GluedUnitPattern extends Pattern {
  constructor() {
    super(Kind.UNIT);
  }

  match(text: Text, position: number): Match | undefined {
    const number = decimalAt(text, position);
    const end = number.span.end;
    if (
      !isClearBefore(text, position, ".,") ||
      number.integer === "" ||
      end >= text.length ||
      !contains("CWV", text[end]) ||
      !isClearAfter(text, end + 1)
    ) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end: end + 1 }, numbers: [number], unit: text[end] });
  }
}

// την 1.35΄, στις 08:00΄: a clock time marked with a prime after its minutes
class PrimedClockPattern extends Pattern {
  constructor() {
    super(Kind.TIME);
  }

  match(text: Text, position: number): Match | undefined {
    const hours = digitsAt(text, position);
    const mark = hours.span.end;
    if (
      !isClearBefore(text, position, ".,:") ||
      hours.integer === "" ||
      hours.integer.length > 2 ||
      mark + 3 >= text.length ||
      (text[mark] !== "." && text[mark] !== ":")
    ) {
      return undefined;
    }
    const minutes = digitsAt(text, mark + 1);
    const end = minutes.span.end;
    if (
      minutes.integer.length !== 2 ||
      end >= text.length ||
      (text[end] !== "΄" && text[end] !== "′") ||
      !isClearAfter(text, end + 1) ||
      value(hours) > 24n ||
      value(minutes) > 59n
    ) {
      return undefined;
    }
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end: end + 1 },
      numbers: [hours, minutes],
      separator: ":",
    });
  }
}

// στην 9 η θέση, η 1 η γέννηση: an ordinal with its ending written apart, after a feminine article and before a
// lowercase word; 7 η Κεντρική (a date) and Wrestlemania 29 η Team stay numbers
class SpacedEndingPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const number = digitsAt(text, position);
    const end = number.span.end;
    if (
      number.integer === "" ||
      number.integer.length > 3 ||
      !startsWith(text, end, " η ") ||
      end + 3 >= text.length ||
      !isLower(text[end + 3]) ||
      position < 2 ||
      text[position - 1] !== " "
    ) {
      return undefined;
    }
    const words = lastWords(text.slice(0, position - 1), 1);
    const article = words.length === 0 ? "" : normalized(str(words[words.length - 1]));
    if (!FEMININE_ARTICLES.has(article)) {
      return undefined;
    }
    return makeMatch({ kind: this.kind, span: { begin: position, end: end + 2 }, numbers: [number], suffix: "η" });
  }
}

// 10€-20€, €10-€20, -5%–-2%, -5°C–-2°C, 5% - 3% = 2%: the dash between two amounts with their units, a range (its
// separator "–"), or a minus in an equation ("="); read by readRange
class QuantityRangePattern extends Pattern {
  readonly #keys: readonly Keys[];

  constructor(notation: { readonly units: Keys; readonly currencies: Keys }) {
    super(Kind.RANGE);
    this.#keys = [notation.units, notation.currencies];
  }

  match(text: Text, position: number): Match | undefined {
    const end = startsWith(text, position, " - ") ? position + 3 : position + 1;
    if (position === 0 || (end === position + 1 && text[position] !== "-")) {
      return undefined;
    }
    // Before: a number with its unit or %, or a currency sign and a number
    let last = position;
    const before = this.#unitBefore(text, last);
    const unit = before !== undefined;
    if (before !== undefined) {
      last -= size(before);
      if (last > 0 && text[last - 1] === " ") {
        last--;
      }
    }
    if (last === 0 || !isDigit(text[last - 1])) {
      return undefined;
    }
    let start = last;
    while (
      start > 0 &&
      (isDigit(text[start - 1]) ||
        ((text[start - 1] === "," || text[start - 1] === ".") && start > 1 && isDigit(text[start - 2])))
    ) {
      start--;
    }
    // After: a sign, a currency sign, a number; $100-150 is PrefixedMoneyPattern's
    let at = end;
    const sign = text[at] === "-" || text[at] === "−";
    at += sign ? 1 : 0;
    const currency = at < text.length && contains(CURRENCY_SIGNS, text[at]);
    at += currency ? 1 : 0;
    if (!(unit || currency || sign) || at >= text.length || !isDigit(text[at])) {
      return undefined;
    }
    const to = decimalAt(text, at);
    // An equation: a = after the second amount and its unit
    let after = to.span.end;
    after = text[after] === " " ? after + 1 : after;
    const key = this.#unitAfter(text, after);
    if (key !== undefined) {
      after += size(key);
    }
    after = skipSpace(text, after);
    const equation = text[after] === "=";
    return makeMatch({
      kind: this.kind,
      span: { begin: position, end },
      numbers: [digitsAt(text, start), to],
      separator: equation ? "=" : "–",
    });
  }

  // The unit, currency, or % ending right before a position
  #unitBefore(text: Text, position: number): string | undefined {
    if (text[position - 1] === "%") {
      return "%";
    }
    let longest: string | undefined;
    for (const keys of this.#keys) {
      for (const key of keys) {
        const n = size(key);
        if (
          n <= position &&
          str(text, position - n, position) === key &&
          (longest === undefined || n > size(longest))
        ) {
          longest = key;
        }
      }
    }
    return longest;
  }

  // The unit, currency, or % starting at a position
  #unitAfter(text: Text, position: number): string | undefined {
    if (text[position] === "%") {
      return "%";
    }
    let longest: string | undefined;
    for (const keys of this.#keys) {
      for (const key of keysAt(text, position, keys)) {
        if (longest === undefined || size(key) > size(longest)) {
          longest = key;
        }
      }
    }
    return longest;
  }
}

// --------------------
// ----- Language -----
// --------------------

class Greek extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS, signs: true }, NOTATION, JOINERS);
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new SpacedEndingPattern());
    this.addPattern(new ScientificPattern());
    this.addPattern(new InitialsCodePattern());
    this.addPattern(new IsbnPattern());
    this.addPattern(new QuantityRangePattern(NOTATION));
    this.addPattern(new RaceTimePattern());
    this.addPattern(new PrimedClockPattern());
    this.addPattern(new GluedUnitPattern());
    this.addPattern(new TickerSignPattern());
    this.addPattern(new SecondsPattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new MinutePattern());
    this.addPattern(new EndingRangePattern());
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new DecadePattern());
    this.addPattern(new SuffixPattern(Kind.DECADE, ["s"]));
    this.addPattern(new GreekNumeralPattern());
    this.addPattern(new RomanPattern());
    this.addPattern(new CompoundWordPattern());
    this.addPattern(new GreekCodePattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 45,000: a thousands comma after up to three digits
    if (
      number.fraction === "000" &&
      number.decimalMark === "," &&
      !number.grouped &&
      number.integer !== "" &&
      number.integer.length <= 3
    ) {
      const n = value(number) * 1000n;
      return cardinal(n, inflectionIn(match, n));
    }
    // 2.0, 4,00%: zero decimals are read too, but not cents (10,00 €) nor an hour (10.00-16.00)
    const zeros =
      number.fraction.length <= 2 &&
      match.kind !== Kind.MONEY &&
      !(number.decimalMark === "." && number.fraction === "00");
    if (number.fraction !== "" && (/[^0]/.test(number.fraction) || !fits(number) || zeros)) {
      const n = value(number);
      const head =
        number.integer === "" ? ONES[0] : !fits(number) ? digits(number.integer) : cardinal(n, inflectionIn(match, n));
      return `${head} κόμμα ${decimals(number.fraction)}`;
    }
    const n = parseValue(number.integer);
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    // από 07 έως 17, 09.00-18.00: a padded end of a range, read without its zero
    const tail = match.context.tail();
    const ranged =
      number.integer.length === 2 &&
      number.integer[0] === "0" &&
      (RANGE_WORDS.has(normalized(match.context.before())) ||
        RANGE_WORDS.has(normalized(match.context.after())) ||
        (tail.length > 0 && "-–".includes(tail[0]) && isDigitAfter(tail, 1)));
    if (n === undefined || (isSpokenDigits(number, 6) && !(amount && number.integer[0] !== "0") && !ranged)) {
      return digits(number.integer);
    }
    return cardinal(n, inflectionIn(match, n));
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override readPlain(match: Match): string | undefined {
    const number = match.numbers[0];
    const n = parseValue(number.integer);
    // 03 Οκτωβρίου, 1-3 Ιουνίου: a day
    if (n !== undefined && isDay(match, n)) {
      return day(n);
    }
    return this.readNumber(number, match);
  }

  protected override monthBeforeYear(month: number): string {
    return month >= 1 && month <= 12 ? toLower(MONTHS[month - 1]) : "";
  }

  protected override readDate(match: Match): string | undefined {
    const numbers = match.numbers;
    const d = value(numbers[0]);
    const month = value(numbers[1]);
    if (!isDayOf(d, month)) {
      return this.#slashed(match); // 30/02/2024: no such day
    }
    const words = `${day(d)} ${MONTHS[Number(month) - 1]}`;
    if (numbers.length === 4) {
      // 21/11-18/12
      const d2 = value(numbers[2]);
      const m2 = value(numbers[3]);
      if (!isDayOf(d2, m2)) {
        return this.#slashed(match);
      }
      return words + this.joiners().range + `${day(d2)} ${MONTHS[Number(m2) - 1]}`;
    }
    return numbers.length < 3 ? words : `${words} ${cardinal(value(numbers[2]))}`;
  }

  protected override readCode(match: Match): string {
    // ISBN 0-679-77663-X: μηδέν έξι επτά … X
    if (str(match.context.head()).endsWith("ISBN ")) {
      return join([...match.text].filter((c) => c !== "-").map((c) => (isDigit(c) ? ONES[c.charCodeAt(0) - 48] : c)));
    }
    // R.C.38: R.C. τριάντα οκτώ, the initials with their dots
    const at = match.text.search(/[0-9]/);
    if (at >= 4 && match.text[at - 1] === "." && isUpper(match.text[0])) {
      return `${match.text.slice(0, at)} ${this.readCodeDigits(match.text.slice(at))}`;
    }
    return super.readCode(match);
  }

  protected override readPhone(match: Match): string | undefined {
    // 1.5e-3: ένα κόμμα πέντε επί δέκα στην μείον τρίτη
    const e = match.text.search(/[eE]/);
    if (e >= 0) {
      const power = ordinal(value(match.numbers[1]), "η");
      if (power === undefined) {
        return undefined;
      }
      const minus = "-−".includes(match.text[e + 1]);
      return `${this.readNumber(match.numbers[0], match)} επί δέκα στην ${minus ? "μείον " : ""}${power}`;
    }
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    const total = match.numbers.length;
    const second = match.numbers[total - 1];
    const previous = normalized(match.context.before());
    // ν. 4412/2016: the law and its year, read with "του"
    if (total === 2 && isYear(second) && LAW_WORDS.has(previous)) {
      return `${cardinal(a)} του ${cardinal(b)}`;
    }
    // 2023/2024, σεζόν 2023/24: a season of two years in a row, a range
    const first = match.numbers[total - 2];
    const season =
      isYear(first) &&
      ((second.integer.length === 4 && b === a + 1n) || (second.integer.length === 2 && b === (a + 1n) % 100n));
    if (total === 2 && season) {
      return cardinal(a) + this.joiners().range + cardinal(b);
    }
    if (total === 2 && isYear(second) && a > 12n) {
      return `${cardinal(a)} του ${cardinal(b)}`;
    }
    // 5/5 εντός παιδιάς, 7/24 εύστοχα σουτ: shots made of shots taken, read with "στα"
    if (total === 2 && a <= b && b < 100n && mentions(match.context, SHOT_WORDS)) {
      return `${cardinal(a)} στα ${cardinal(b)}`;
    }
    // (2/12), την Πέμπτη 2/12, από τις 15/06: a day and its month
    const head = match.context.head();
    const parenthesized = head.length > 0 && head[head.length - 1] === "(";
    const dated =
      parenthesized ||
      WEEKDAYS.has(previous) ||
      previous === "τις" ||
      previous === "στις" ||
      previous === "την" ||
      previous === "στην" ||
      previous === "έως" ||
      previous === "από";
    if (total === 2 && dated && isDayOf(a, b)) {
      return `${day(a)} ${MONTHS[Number(b) - 1]}`;
    }
    if (total === 2 && dated && a >= 1n && a <= 31n && b >= 1n && b <= 12n) {
      return this.#slashed(match); // την Πέμπτη 31/4: no such day
    }
    if (total === 3 && a >= b) {
      return undefined;
    }
    // 1/2 φλιτζάνι: μισό, agreeing with its noun (μισή ώρα)
    if (total === 2 && a === 1n && b === 2n) {
      return half(cuesOf(match, 1n));
    }
    // 1/3 ένα τρίτο, 2/3 δύο τρίτα: the numerator neuter, the denominator a neuter ordinal
    if (a < b && b < 2000n) {
      return `${cardinal(a)} ${ordinal(b, a === 1n ? "ο" : "α")!}`;
    }
    return undefined;
  }

  protected override readMixedFraction(match: Match): string | undefined {
    // 1 1/2 ώρα: μιάμιση ώρα, ενάμιση χρόνο; 3 1/2 ώρες: τρεις και μισή
    if (match.numbers.length !== 3) {
      return super.readMixedFraction(match);
    }
    const [a, b] = fractionOf(match);
    if (a === 1n && b === 2n && !match.text.startsWith("-")) {
      const whole = value(match.numbers[0]);
      const f = cuesOf(match, whole);
      if (whole === 1n) {
        return formOf(ONE_AND_HALF, f);
      }
      return `${cardinal(whole, f)} και ${half(inflection(f.gender, Case.NOMINATIVE))}`;
    }
    return super.readMixedFraction(match);
  }

  protected override readTime(match: Match): string | undefined {
    const numbers = match.numbers;
    const previous = normalized(match.context.before());
    // 2:09.02: δύο λεπτά εννέα κόμμα μηδέν δύο δευτερόλεπτα; 1:02:03.5 with its hours
    const s = numbers[numbers.length - 1];
    if (s.fraction !== "") {
      const seconds = `${cardinal(value(s))} κόμμα ${decimals(s.fraction)} ${SECOND.many[0]}`;
      const minutes = count(value(numbers[numbers.length - 2]), MINUTE, Case.NOMINATIVE);
      return `${numbers.length === 3 ? `${count(value(numbers[0]), HOUR, Case.NOMINATIVE)} ` : ""}${minutes} ${seconds}`;
    }
    if (numbers.length === 3) {
      // 2:01:35, a duration: δύο ώρες ένα λεπτό και τριάντα πέντε δευτερόλεπτα; στις 14:30:15, a clock
      const h = value(numbers[0]);
      const m = value(numbers[1]);
      const s = value(numbers[2]);
      if (m > 59n || s > 59n) {
        return undefined;
      }
      if (HOUR_WORDS.has(previous) && h <= 24n) {
        return hour(h, m) + (s ? ` και ${cardinal(s)}` : ""); // στις 99:10:10: a duration
      }
      const parts: string[] = [];
      if (h) {
        parts.push(count(h, HOUR, Case.NOMINATIVE));
      }
      if (m) {
        parts.push(count(m, MINUTE, Case.NOMINATIVE));
      }
      const seconds = count(s, SECOND, Case.NOMINATIVE);
      return parts.length === 0 ? seconds : s ? `${join(parts)} και ${seconds}` : join(parts);
    }
    // 10.30 only after στις or ώρα: otherwise a decimal (στα 10.30 ευρώ)
    if (numbers.length === 2 && (!fitsClock(match) || (match.separator === "." && !TIME_WORDS.has(previous)))) {
      return undefined;
    }
    return hour(value(numbers[0]), numbers.length === 2 ? value(numbers[1]) : 0n);
  }

  protected override readOrdinal(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    if (match.suffix === "'") {
      // 15’ λεπτών: minutes, read with their noun; στο 8': the eighth minute
      if (normalized(match.context.after()).startsWith("λεπτ")) {
        return cardinal(n, inflection(Gender.NEUTER, caseBefore(match)));
      }
      return ordinal(n, "ο");
    }
    return ordinal(n, match.suffix);
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const previous = normalized(match.context.before());
    const next = nounAfter(match);
    const nextFirst = next === "" ? undefined : String.fromCodePoint(next.codePointAt(0)!);
    // κατηγορία III ή IV: the second numeral of a pair numbers the noun before the first, read or not
    let owner = previous;
    for (let k = 2; (previous === "και" || previous === "ή") && k <= 4; ++k) {
      const word = normalized(match.context.before(k));
      if (ROMAN_NUMBERED.has(word) || NUMBERED_THINGS.has(word)) {
        owner = word;
        break;
      }
    }
    const keraia = match.suffix === "΄";
    // παρ. β΄: a lowercase letter numbers an item of a list, read by its name
    if (keraia && isLower(match.text[0])) {
      const name = LETTER_NAMES.get(match.text[0]);
      return size(match.text) === 2 && name !== undefined ? name : undefined;
    }
    // Κάρολος Γ΄: Κάρολος ο Τρίτος; του Καρόλου Γ΄: του Καρόλου του Τρίτου; Αλβέρτος II: Αλβέρτος ο Δεύτερος
    if (REGNAL_NAMES.has(previous) || afterName(match)) {
      const f = regnal(match);
      const words = ordinal(n, endingOf(f));
      if (words === undefined) {
        return undefined;
      }
      return `${formOf(REGNAL_ARTICLES, f)} ${capitalized(words)}`;
    }
    if (ARTICLES.has(previous) || previous === "τού" || previous === "των") {
      // ο Β΄ Παγκόσμιος Πόλεμος, της Γ΄ Λυκείου, το Α΄ εξάμηνο: an ordinal agreeing with the article and noun
      const words = ordinal(n, endingOf(agreement(match)));
      if (words !== undefined && isUpper(nextFirst)) {
        return capitalized(words);
      }
      return words;
    }
    if (!keraia) {
      // μέρη: I. Allegro, II. Andante: a numbered part, a neuter ordinal; not after a Latin name (EXPRESS VI.) nor
      // before an initial (I. J. Good)
      const tail = match.context.tail();
      const part = tail[0] === "." && (tail.length === 1 || (tail[1] === " " && isUpper(tail[2]) && tail[3] !== "."));
      if (part && owner === previous && [...previous].every((c) => !isAlpha(c) || isGreek(c))) {
        return ordinal(n, "ο");
      }
      // Άρθρο XXIX, κατηγορία III: a Roman numeral after a noun it numbers
      const gender = ROMAN_NUMBERED.get(owner);
      if (gender !== undefined) {
        return ordinal(n, endingOf(inflection(gender)));
      }
      const words = numbered(match, n, owner);
      if (words !== undefined) {
        return words;
      }
      if (normalized(next).startsWith("αιών")) {
        // XX αιώνας
        const c = caseOf(normalized(next), Gender.MASCULINE, true) ?? Case.NOMINATIVE;
        return ordinal(n, endingOf(inflection(Gender.MASCULINE, c)));
      }
      return undefined;
    }
    // Β΄ Παγκόσμιος, Α΄ εξάμηνο: by the noun after it; Κτίριο Β΄: by the noun before it; ΠΑΟΚ Β΄ stays a letter
    if (!isAlpha(nextFirst)) {
      return numbered(match, n, owner);
    }
    const words = ordinal(n, endingOf(agreement(match)));
    return words !== undefined && isUpper(nextFirst) ? capitalized(words) : words;
  }

  protected override readDecade(match: Match): string | undefined {
    return cardinal(value(match.numbers[0])); // του '80: του ογδόντα
  }

  protected override readCompound(match: Match): string | undefined {
    const rest = match.suffix;
    const stem = COMPOUND_STEMS.find(([start]) => rest.startsWith(start));
    if (stem === undefined) {
      return undefined; // 8-bit: not a Greek compound
    }
    return compound(value(match.numbers[0]), rest, stem[1]);
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    const currency = CURRENCIES[match.unit];
    const c = caseBefore(match);
    if (match.scale !== "") {
      return `${this.#scaled(number, match)} ${currency.many[slot(c)]}`;
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const cent = CENTS.get(currency.one[0]);
    const n = parseValue(amount.integer === "" ? "0" : amount.integer);
    const cents = amount.fraction.length === 2 && cent !== undefined;
    // 1,47 ευρώ, with the word written: ένα κόμμα σαράντα επτά ευρώ; 1,47€: ένα ευρώ και σαράντα επτά λεπτά
    const written = isAlpha(match.unit[0]);
    if (n === undefined || amount.fraction === "000" || (amount.fraction !== "" && (!cents || written))) {
      return `${this.readNumber(number, match)} ${currency.many[slot(c)]}`;
    }
    const hundredths = parseValue(amount.fraction) ?? 0n;
    if (hundredths === 0n) {
      return count(n, currency, c);
    }
    const words = count(hundredths, cent!, c);
    return n ? `${count(n, currency, c)} και ${words}` : words;
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    // μήκος 59,7 εκ., 52×31 εκ., 50 εκ. μήκος: centimetres before a length word, or in a text of lengths or after a
    // dimension; else millions, as with 5 εκ. ευρώ, 5 εκ. κατοίκους, or Με 1,21 εκ., where the readers read millions
    const next = normalized(match.context.after());
    const lengthAfter = LENGTH_WORDS.some((stem) => next.startsWith(stem));
    if (
      (match.scale === "εκ." || match.scale === "εκ") &&
      (lengthAfter ||
        ((normalized(match.context.before()) === "επί" || mentions(match.context, LENGTH_WORDS)) &&
          genderOf(next, false) === undefined))
    ) {
      return this.#counted(number, match, CENTIMETRE);
    }
    return this.#scaled(number, match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} τοις εκατό`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    let noun = UNITS[match.unit];
    const tail = match.context.tail();
    if ((match.unit === "R" || match.unit === "Ρ") && tail.length > 1 && tail[0] === "." && isAlpha(tail[1])) {
      return undefined; // R.C.40: a code, not Richter
    }
    if (match.unit === "K" && !match.text.includes(" ")) {
      return undefined; // 4K: a resolution; 273 K is Kelvin
    }
    // τα 70s: a decade, τα εβδομήντα; σε 30s: seconds; στα ᾽90s is DecadePattern's, with its apostrophe
    const tens = value(number);
    const glued = !match.text.includes(" ");
    const head = match.context.head();
    if (match.unit === "s" && glued && number.fraction === "" && tens >= 10n && tens < 100n && tens % 10n === 0n) {
      if (head.length > 0 && DECADE_MARKS.includes(head[head.length - 1])) {
        return undefined;
      }
      if (DECADE_WORDS.has(normalized(match.context.before()))) {
        return cardinal(tens);
      }
    }
    // -5C, στους 35C, θερμοκρασίες 35C: Celsius after a sign or the degrees' στους, or in a text of temperatures;
    // Class 3C is a code, 3 C a letter
    const previous = normalized(match.context.before());
    if (
      match.unit === "C" &&
      (!glued || !(SIGN_WORDS.has(previous) || previous === "στους" || mentions(match.context, TEMPERATURE_WORDS)))
    ) {
      return undefined;
    }
    // στις 6μ., στις 12μ.: μετά μεσημβρίας, το μεσημέρι
    if (match.unit === "μ." && TIME_WORDS.has(normalized(match.context.before()))) {
      const h = value(number);
      return hour(h, 0n) + (h === 12n ? " το μεσημέρι" : " μετά μεσημβρίας");
    }
    // 30° βαθμούς: the word is written; 180° in a text of angles: μοίρες
    if (match.unit === "°") {
      if (normalized(match.context.after()).startsWith("βαθμ")) {
        return this.readNumber(number, match);
      }
      // 125°, 360°: an angle, unless a temperature (40° Κελσίου, η θερμοκρασία 30°)
      const next = normalized(match.context.after());
      if (!next.startsWith("κελσ") && !next.startsWith("φαρεν") && !mentions(match.context, TEMPERATURE_WORDS)) {
        noun = ANGLE;
      }
    }
    return this.#counted(number, match, noun);
  }

  protected override readJoiner(match: Match): string | undefined {
    // κλίμακα 1:50.000: ένα προς πενήντα χιλιάδες, a map's scale
    if (match.kind === Kind.SCORE && normalized(match.context.before(2)).startsWith("κλίμακ")) {
      return " προς ";
    }
    return super.readJoiner(match);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // QuantityRangePattern: 5% - 3% = 2%, a minus; 10€-20€, a range
    if (match.separator === "=") {
      return ` ${this.joiners().minus} `;
    }
    if (match.separator === "–") {
      return this.joiners().range;
    }
    // νίκη με 2-1: a score; the word before the range is before(2), since before(1) is its first number
    const previous = normalized(match.context.before(2));
    const small = from.integer.length <= 3 && to.integer.length <= 3 && from.fraction === "" && to.fraction === "";
    const next = normalized(match.context.after(2));
    const tail = match.context.tail();
    let end = 0;
    while (end < tail.length && isDigit(tail[end])) {
      end++;
    }
    const counted =
      isMonth(next) ||
      next === "%" ||
      genderOf(next, false) !== undefined ||
      (end < tail.length && (tail[end] === "%" || (tail[end] === "," && isDigitAfter(tail, end + 1))));
    // (30 Μαΐου 1839 - 24 Μαρτίου 1923): two dates, the dash between them silent
    if (isYear(from) && value(to) <= 31n && isMonth(next)) {
      return " - ";
    }
    // (0-2), (128-124), (11-25 στο 8’): a score in parentheses; but years (527-565 μ.Χ.)
    const head = match.context.head();
    const open = head.length - Math.min(head.length, from.integer.length);
    const points = (from.integer.length <= 2 && to.integer.length <= 2) || value(from) >= value(to);
    const parenthesized =
      points && open > 0 && head[open - 1] === "(" && (end === tail.length || tail[end] === ")" || tail[end] === " ");
    const score =
      isScore(match, SPORT_WORDS) ||
      (small &&
        !counted &&
        ((from.integer.length <= 2 &&
          to.integer.length <= 2 &&
          (SCORE_WORDS.has(previous) || mentions(match.context, SPORT_WORDS))) ||
          parenthesized));
    if (score && to.integer.length === 3) {
      return " - "; // (128-124): apart, or the two read as one grouped number
    }
    return score ? this.joiners().score : this.joiners().range;
  }

  // A number with its noun: τρία χιλιόμετρα, ένας τόνος; a decimal takes the plural (δύο κόμμα πέντε τόνοι)
  // 30/02/2024, not a date: τριάντα κάθετος δύο κάθετος δύο χιλιάδες είκοσι τέσσερα, the slash as G16.1 reads it
  #slashed(match: Match): string {
    let words = "";
    match.numbers.forEach((number, i) => {
      // 21/11-31/11: two days, a range
      words +=
        (i === 0 ? "" : i === 2 && match.numbers.length === 4 ? this.joiners().range : " κάθετος ") +
        cardinal(value(number));
    });
    return words;
  }

  #counted(number: Numeral, match: Match, noun: Noun): string {
    const c = caseBefore(match);
    const n = parseValue(number.integer);
    if (n === undefined || /[^0]/.test(number.fraction)) {
      return `${this.readNumber(number, match)} ${noun.many[slot(c)]}`;
    }
    // 3,0 °C, 2,0 δισ. ευρώ: zero decimals are read; not 5.00 km, written like an hour
    if (
      number.fraction !== "" &&
      number.fraction.length <= 2 &&
      !(number.decimalMark === "." && number.fraction === "00")
    ) {
      return `${cardinal(n, inflectionIn(match, n))} κόμμα ${decimals(number.fraction)} ${noun.many[slot(c)]}`;
    }
    return count(n, noun, c);
  }

  // An amount with its scale: τρία εκατομμύρια, δύο κόμμα πέντε δισεκατομμύρια, εξήντα χιλιάδες
  #scaled(number: Numeral, match: Match): string {
    return this.#counted(number, match, SCALES[match.scale]);
  }
}

// ώρα μία, στις τρεις, στις δεκατρείς και τριάντα: hours feminine, minutes neuter
function hour(h: bigint, m: bigint): string {
  const words = cardinal(h === 0n ? 12n : h, inflection(Gender.FEMININE));
  return m ? `${words} και ${cardinal(m)}` : words;
}

// Whether a capitalized Greek name stands right before a numeral (Ρογήρος Β΄, Χάακον III), not a noun that numbers it
// (Κεφάλαιο ΙΙ, Όμιλος Β΄) nor an acronym (ΠΑΟΚ Β΄)
function afterName(match: Match): boolean {
  const head = match.context.head();
  if (head.length === 0 || head[head.length - 1] !== " ") {
    return false;
  }
  const words = lastWords(head, 1);
  const word = words.length === 0 ? [] : words[words.length - 1];
  const lower = normalized(str(word));
  return (
    word.length >= 3 &&
    isUpper(word[0]) &&
    word.every(isGreek) &&
    word.slice(1).every((c) => isLower(c)) &&
    !NUMBERED_NOUNS.has(lower) &&
    !GROUP_WORDS.has(lower) &&
    !NUMBERED_THINGS.has(lower) &&
    !ARTICLES.has(lower) &&
    !STOP_WORDS.has(lower)
  );
}

// The inflection of a regnal name before its numeral: Κάρολος, του Καρόλου, τον Κάρολο; Ελισάβετ
function regnal(match: Match): Inflection {
  const name = normalized(match.context.before());
  const article = normalized(match.context.before(2));
  const gender = FEMININE_NAMES.has(name) ? Gender.FEMININE : Gender.MASCULINE;
  if (article === "του" || article === "τού" || article === "της") {
    return inflection(gender, Case.GENITIVE);
  }
  if (article === "τον" || article === "την" || article === "στον" || article === "στην") {
    return inflection(gender, Case.ACCUSATIVE);
  }
  if (article === "ο" || article === "η") {
    return inflection(gender, Case.NOMINATIVE);
  }
  if (gender === Gender.MASCULINE && (name.endsWith("ου") || name.endsWith("η"))) {
    return inflection(gender, Case.GENITIVE);
  }
  if (gender === Gender.MASCULINE && (name.endsWith("ο") || name.endsWith("α"))) {
    return inflection(gender, Case.ACCUSATIVE);
  }
  return inflection(gender, Case.NOMINATIVE);
}

// Κτίριο Β΄, Παγκόσμιος Πόλεμος II, όροφος II: an ordinal after the Greek noun it numbers (its word), agreeing with
// it; not after a noun of a group (Όμιλος Β΄), a name, or an acronym (ΠΑΟΚ Β΄)
function numbered(match: Match, n: bigint, word: string): string | undefined {
  const head = match.context.head();
  if (head.length === 0 || head[head.length - 1] !== " " || !NUMBERED_THINGS.has(word)) {
    return undefined;
  }
  const gender = genderOf(word, true);
  if (gender === undefined) {
    return undefined;
  }
  return ordinal(n, endingOf(inflection(gender, caseOf(word, gender, true) ?? Case.NOMINATIVE)));
}

// The inflection of an ordinal by the article before it and the word after it: του Β΄ Παγκοσμίου, η Γ΄ Λυκείου
function agreement(match: Match): Inflection {
  const previous = normalized(match.context.before());
  const next = normalized(nounAfter(match));
  const article = ARTICLES.get(previous);
  let gender = genderOf(next, true);
  if (article !== undefined && previous !== "του") {
    gender = article;
  }
  if (SCHOOLS.has(next)) {
    gender = Gender.FEMININE; // Γ΄ Δημοτικού: the third τάξη of the school
    if (article === undefined) {
      return inflection(Gender.FEMININE, Case.NOMINATIVE);
    }
  }
  const g = gender ?? Gender.NEUTER;
  if (previous === "του" || previous === "τού" || previous === "της" || previous === "των") {
    return inflection(g, Case.GENITIVE);
  }
  if (article !== undefined && previous !== "ο" && previous !== "η" && previous !== "το") {
    return inflection(g, Case.ACCUSATIVE); // τον Α΄, την Β΄, στο Α΄
  }
  return inflection(g, article !== undefined ? Case.NOMINATIVE : (caseOf(next, g, true) ?? Case.NOMINATIVE));
}

// Β' και Γ' Εθνικής, Β', Γ' και Δ' Εθνικής: the noun after a list of numerals, which all agree with it
function nounAfter(match: Match): string {
  let listed = false;
  const words = wordsUntil(match.context.tail(), (window) =>
    window.some((word) => !isNumeral(str(word)) && !isJoining(str(word)) && stripped(word).length > 0),
  );
  for (const word of words) {
    const w = str(word);
    if (isNumeral(w)) {
      listed = true;
    } else if (!isJoining(w) && stripped(word).length > 0) {
      return listed ? str(stripped(word)) : match.context.after();
    }
  }
  return match.context.after();
}

// μισός, μισή, μισό in a gender and case
function half(f: Inflection): string {
  return formOf(HALVES, f);
}

function capitalized(words: string): string {
  let start = true;
  let out = "";
  for (const c of words) {
    out += start ? toUpper(c) : c;
    start = c === " ";
  }
  return out;
}

let instance: Greek | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Greek());
}
