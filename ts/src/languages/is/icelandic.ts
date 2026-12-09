import {
  CoordinatePattern,
  DatePattern,
  DotOrdinalPattern,
  MoneyPattern,
  Pattern,
  PhonePattern,
  RomanPattern,
  SuffixPattern,
} from "../../numbers/patterns.ts";
import { Kind, match as matchOf, type Match, type Numeral } from "../../numbers/match.ts";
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
import { Context, PUNCTUATION, stripped, wordsOf } from "../../text/context.ts";
import { digitsEnd, isClearAfter, isClearBefore, join, skipSpace } from "../../text/scan.ts";
import { contains, startsWith, str, textOf, toLower, type Text } from "../../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLower, isSpace, isUpper } from "../../text/unicode.ts";
import { keysOf } from "../../numbers/formats.ts";
import { Case, Gender } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ANNAR,
  ARTICLES,
  CLOSING,
  COPULAS,
  DIMENSIONS,
  COMPASS,
  CURRENCIES,
  DATE_FORMAT,
  DEGREE,
  DECADE,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  EITHER_CASE,
  FEMININE_NAMES,
  FRACTIONS,
  HALF,
  INFLECTED,
  JOINERS,
  LINKS,
  MEASURE_WORDS,
  MILLIARD,
  MILLION,
  MINUTE,
  MONTHS,
  NOMINATIVE_NAMES,
  NOTATION,
  NOUNS,
  ONES,
  ORDINAL_STEMS,
  ORDINAL_SUFFIXES,
  ORDINAL_TENS,
  PERCENT,
  PHONE_FORMATS,
  PREPOSITIONS,
  SUBJECT_PRONOUNS,
  QUARTER,
  ROMAN_CUES,
  SCALES,
  SECOND_NOUN,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  THOUSAND,
  TIME_WORDS,
  UNITS,
  type Noun,
} from "./constants.ts";

// What the words around a match say about reading its numbers
interface Cues {
  case: Case; // Given by the preposition before, or the form of the noun after
  gender: Gender; // Of the noun after; neuter when counting bare (eitt, tvö)
  counted: boolean; // A known noun follows: 1945 íbúar counts, árið 1945 is a year
}

// ------------------------
// ----- Number words -----
// ------------------------

// 21, 101 and 1001 take the singular (tuttugu og einn dagur); 11 doesn't
function singular(n: bigint): boolean {
  return n % 10n === 1n && n % 100n !== 11n;
}

// A form of a noun after a number: tvær krónur, einni krónu
function form(noun: Noun, c: Case, one: boolean): string {
  return noun.forms[(one ? 0 : 4) + c];
}

// 1 to 19 or a ten; 1 to 4 agree with their noun
function word(n: bigint, c: Case, g: Gender): string {
  if (n >= 1n && n <= 4n) {
    return INFLECTED[Number(n) - 1][c][g];
  }
  return n < 20n ? ONES[Number(n)] : TENS[Number(n / 10n)];
}

// "og" before the last part: tuttugu og einn, eitt hundrað og fimm, tvö þúsund tuttugu og fjögur
function joined(parts: readonly string[]): string {
  let words = "";
  parts.forEach((part, i) => {
    words += (i === 0 ? "" : i + 1 === parts.length ? " og " : " ") + part;
  });
  return words;
}

// The parts of a number; only the last agrees with the noun, the others count hundreds, thousands, and millions
function pushParts(parts: string[], n: bigint, c: Case, g: Gender): void {
  for (const [scale, noun] of [
    [1000000000n, MILLIARD],
    [1000000n, MILLION],
  ] as const) {
    if (n >= scale) {
      parts.push(
        `${counted(n / scale, Case.NOMINATIVE, noun.gender)} ${form(noun, Case.NOMINATIVE, singular(n / scale))}`,
      );
      n %= scale;
    }
  }
  if (n >= 1000n) {
    parts.push(`${counted(n / 1000n, Case.NOMINATIVE, Gender.NEUTER)} þúsund`);
    n %= 1000n;
  }
  if (n >= 100n) {
    parts.push(ONES[Number(n / 100n)] + (n < 200n ? " hundrað" : " hundruð"));
    n %= 100n;
  }
  if (n === 0n) {
    return;
  }
  if (n < 20n || n % 10n === 0n) {
    parts.push(word(n, c, g));
  } else {
    parts.push(TENS[Number(n / 10n)]);
    parts.push(word(n % 10n, c, g));
  }
}

// eitt þúsund og fimm hundruð, tuttugu og tveimur; inside a larger number, 100-199 keep eitt (sextíu og sex milljónir
// eitt hundrað sjötíu og níu þúsund)
function counted(n: bigint, c: Case, g: Gender): string {
  if (n === 0n) {
    return ONES[0];
  }
  const parts: string[] = [];
  pushParts(parts, n, c, g);
  return joined(parts);
}

// A number said alone starts bare at 100-199: hundrað og fimm, hundrað þúsund
function bare(words: string): string {
  return words.startsWith("eitt hundrað") ? words.slice(5) : words;
}

function cardinal(n: bigint, c: Case = Case.NOMINATIVE, g: Gender = Gender.NEUTER): string {
  return bare(counted(n, c, g));
}

// 1100-1999 in hundreds (nítján hundruð áttatíu og fimm); others as neuter cardinals (tvö þúsund tuttugu og fjögur)
function year(n: bigint): string {
  if (n >= 1100n && n <= 1999n) {
    const parts = [`${cardinal(n / 100n)} hundruð`];
    pushParts(parts, n % 100n, Case.NOMINATIVE, Gender.NEUTER);
    return joined(parts);
  }
  return cardinal(n);
}

// The weak ending of an ordinal: fyrsti, fyrsta (oblique masculine, feminine, neuter), fyrstu (oblique feminine)
function ending(c: Case, g: Gender): string {
  const nominative = c === Case.NOMINATIVE;
  return g === Gender.MASCULINE && nominative ? "i" : g === Gender.FEMININE && !nominative ? "u" : "a";
}

// A weak stem with its ending; -ast- turns to -ust- before u: tuttugasta, tuttugustu, hundruðustu
function weak(stem: string, c: Case, g: Gender): string {
  const end = ending(c, g);
  let words = stem;
  if (end === "u" && words.endsWith("ast")) {
    words = `${words.slice(0, -3)}ust`;
    if (words.endsWith("hundraðust")) {
      words = `${words.slice(0, -10)}hundruðust`;
    }
  }
  return words + end;
}

// An ordinal below 20, or of a ten: þriðji, annarri, tuttugasta
function ordinalWord(n: bigint, c: Case, g: Gender): string {
  if (n === 2n) {
    return ANNAR[c][g];
  }
  return weak(n < 20n ? ORDINAL_STEMS[Number(n)] : ORDINAL_TENS[Number(n / 10n)], c, g);
}

// tuttugasti og fyrsti, hundraðasta, eitt hundrað og fimmti
function ordinal(n: bigint, c: Case, g: Gender): string {
  const r = n % 100n;
  const parts: string[] = [];
  if (r === 0n && n > 0n) {
    if (n % 1000n === 0n) {
      if (n < 1000000n) {
        // 2000.: tvö þúsundasta
        const thousandth = weak("þúsundast", c, g);
        return n === 1000n ? thousandth : `${cardinal(n / 1000n, Case.NOMINATIVE, Gender.NEUTER)} ${thousandth}`;
      }
      return cardinal(n);
    }
    const hundreds = (n / 100n) % 10n;
    pushParts(parts, n - hundreds * 100n, Case.NOMINATIVE, Gender.NEUTER);
    parts.push((hundreds === 1n ? "" : `${ONES[Number(hundreds)]} `) + weak("hundraðast", c, g));
    return bare(joined(parts));
  }
  pushParts(parts, n - r, Case.NOMINATIVE, Gender.NEUTER);
  if (r < 20n || r % 10n === 0n) {
    parts.push(ordinalWord(r, c, g));
  } else {
    parts.push(ordinalWord(r - (r % 10n), c, g));
    parts.push(ordinalWord(r % 10n, c, g));
  }
  return bare(joined(parts));
}

// Digit by digit, counting in the masculine: HD einn núll einn átta núll, komma núll einn
function digits(text: string): string {
  return join([...text].map((c) => word(BigInt(c.charCodeAt(0) - 48), Case.NOMINATIVE, Gender.MASCULINE)));
}

// -------------------
// ----- Context -----
// -------------------

// A written form of a known noun: its gender, and the cases it can be in the singular and in the plural (bits by Case)
interface Form {
  gender: Gender;
  cases: [number, number];
}

// The forms of the known nouns
let nounForms: Map<string, Form> | undefined;
function formsOfNouns(): Map<string, Form> {
  if (nounForms === undefined) {
    const table = new Map<string, Form>();
    for (const noun of NOUNS) {
      noun.forms.forEach((written, i) => {
        if (!table.has(written)) {
          table.set(written, { gender: noun.gender, cases: [0, 0] });
        }
        const entry = table.get(written)!;
        if (entry.gender === noun.gender) {
          entry.cases[Math.floor(i / 4)] |= 1 << (i % 4);
        }
      });
    }
    nounForms = table;
  }
  return nounForms;
}

// The form of a known noun a word is or, with ends, ends in (hljóðversplötur, þéttbýlisstaðir), from four letters on;
// with ends, also without a definite article: á 20. öldinni, tuttugustu
function findNoun(word: string, ends: boolean): Form | undefined {
  const lower = [...toLower(word)];
  for (let start = 0; start === 0 || (ends && start + 4 <= lower.length); start++) {
    const form = formsOfNouns().get(lower.slice(start).join(""));
    if (form !== undefined) {
      return form;
    }
  }
  for (const article of ARTICLES) {
    const size = [...article].length;
    if (ends && lower.length > size + 2 && lower.join("").endsWith(article)) {
      const form = formsOfNouns().get(lower.slice(0, lower.length - size).join(""));
      if (form !== undefined) {
        return form;
      }
    }
  }
  return undefined;
}

// A number as a word, or an amount after a currency sign: 13, 1.4, 2,5, €10.4m
function isNumber(word: string | Text): boolean {
  const sign = word.length > 0 && "€$£".includes(word[0]) ? 1 : 0;
  return word.length > sign && isDigit(word[sign]);
}

// A word of a number said: fjórar, tuttugu og fimm, hundruð
const NUMBER_WORDS: ReadonlySet<string> = new Set([
  ...ONES,
  ...TENS.slice(2),
  ...INFLECTED.flat(2),
  "og",
  "komma",
  "hundrað",
  "hundruð",
  "þúsund",
]);

// A word which may be an adjective before a noun: óbyggðar (eyjar), aðrir, kjörnum, stigahæsti
function adjective(word: string): boolean {
  // sinnum is not one: 4 sinnum 100 m
  return (
    [...word].length > 4 &&
    word !== "sinnum" &&
    ["ðar", "ðir", "rir", "num", "sti", "ari"].some((end) => word.endsWith(end))
  );
}

// A comparative before "en": stærri, meira, dýpra, minna
function comparative(word: string): boolean {
  return word.endsWith("ri") || word.endsWith("ra") || word === "minna";
}

// The noun an amount counts: its unit, currency, scale, or prósent
function amountNoun(match: Match): Noun | undefined {
  switch (match.kind) {
    case Kind.UNIT:
      return UNITS[match.unit];
    case Kind.MONEY:
      return match.scale === "" ? CURRENCIES[match.unit] : SCALES[match.scale];
    case Kind.SCALE:
      return SCALES[match.scale];
    case Kind.PERCENT:
      return PERCENT;
    default:
      return undefined;
  }
}

const OBLIQUE: readonly Case[] = [Case.DATIVE, Case.ACCUSATIVE, Case.GENITIVE];
const PLAIN: readonly Case[] = [Case.NOMINATIVE, Case.ACCUSATIVE, Case.DATIVE, Case.GENITIVE];

function cuesOf(match: Match): Cues {
  const context = match.context;
  const cues: Cues = { case: Case.NOMINATIVE, gender: Gender.NEUTER, counted: false };

  // The word before the first of two linked numbers, and the noun after the second: frá 12. eða 13. öld, 5 til 10 daga
  // The minus of a negative number is said already, and skipped after a copula or in a range: var -1 °C, mínus ein
  // gráða; að -16 til -24°C, mínus tuttugu og fjórum gráðum
  let back = context.before() === "mínus" ? 2 : 1;
  let before = context.before(back);
  if (LINKS.has(before) && isNumber(context.before(back + 1))) {
    back += context.before(back + 2) === "mínus" ? 3 : 2;
    before = context.before(back);
  } else if (back === 2 && !COPULAS.has(before) && before !== "") {
    before = "mínus";
  }
  // An amount read before this number has its words already: 4 til sex kílómetrar (from 4-6 km)
  let at = 1;
  let said = false; // The second number is said already
  if (LINKS.has(context.after()) && isNumber(context.after(2))) {
    at = 3;
  } else if (LINKS.has(context.after())) {
    for (let k = 2; k < 8 && NUMBER_WORDS.has(toLower(context.after(k))); k++) {
      at = k + 1;
      said = true;
    }
  }
  const next = context.after(at);

  // A measure or a price, or the start of a range of one: 1 til 1,6 mm
  let measure = match.kind === Kind.MONEY || match.kind === Kind.UNIT;
  // A code (20.000rd) has no numbers of its own
  const last = match.numbers.at(-1);
  const one = match.kind === Kind.ORDINAL || (last !== undefined && last.fraction === "" && singular(value(last)));
  // The cases the noun after can be in, as counted by the number
  let cases = 0;
  // A singular genitive doesn't follow a plural number: 2.333 manns counts people, in the neuter
  const count = (form: Form): boolean => {
    const other = one ? form.cases[1] : form.cases[0] & ~(1 << Case.GENITIVE);
    cases = form.cases[one ? 0 : 1] || other;
    cues.gender = cases ? form.gender : Gender.NEUTER;
    return cases !== 0;
  };
  const lower = toLower(next);
  // The noun a compound ends in counts only below 100: 4 hljóðversplötur
  const ends = match.kind === Kind.ORDINAL || (last !== undefined && value(last) < 100n);
  const amount = amountNoun(match);
  const noun = findNoun(next, ends);
  const later = adjective(lower) ? findNoun(context.after(at + 1), ends) : undefined;
  const scale = formsOfNouns().get(match.scale);
  if (amount !== undefined) {
    cues.gender = amount.gender;
    // $30 milljónir: a scale written in full gives the case, as a noun after the number would
    if (match.scale !== "" && scale !== undefined) {
      count(scale);
      measure = false;
    }
  } else if (Object.hasOwn(UNITS, next)) {
    cues.gender = UNITS[next].gender;
    measure = true;
  } else if (noun !== undefined) {
    // A known noun itself makes a count, not a year (1945 íbúar); one it ends (1600 félagsmenn) doesn't
    // but not one after a number said, which may count something else: árið 1760 og fjörutíu og tvö prósent
    cues.counted = count(noun) && formsOfNouns().has(lower) && !said;
  } else if (later !== undefined) {
    count(later); // 44 óbyggðar eyjar, 18. stigahæsti leikmaður
  } else if (!one && match.kind === Kind.NUMBER && lower.length > 4 && lower.endsWith("um") && lower !== "sinnum") {
    cases = 1 << Case.DATIVE; // An unknown word in -um is a dative plural: 34 fallbyssum, fjórum; not 3 sinnum
  }

  // What follows a unit: a measure alone after er is nominative (er 3 m (10 fet)), one before a word accusative (er 7 km
  // suður, 28 km langur)
  const rest = wordsOf(context.tail());
  let afterUnit = rest.length === 0 ? "" : toLower(str(rest[0]));
  if (afterUnit !== "" && contains(PUNCTUATION, rest[0][0])) {
    afterUnit = rest[0][0];
  }
  // A percent alone is a measure too (með 7,34%, við 43,2% í), but one before a noun keeps the case of a count (með
  // 5,5% atkvæða)
  if (match.kind === Kind.PERCENT && (CLOSING.has(afterUnit) || PREPOSITIONS.has(afterUnit))) {
    measure = true;
  }

  // A preposition gives its case, but after í, á, með and the like a measure or a price is accusative (við 20 °C), and
  // the noun's form decides between dative, accusative, and genitive (í 20 löndum, í 3 daga, á 4 ára fresti, í 2.
  // sæti). Without one, the noun's form decides, nominative first (2 menn fóru), and a measure or a price is mostly an
  // object: kostar tvo dollara, er tvo metra langur.
  // Ég á 1 hest: á after a subject is the verb eiga, not the preposition
  const verb = before === "á" && SUBJECT_PRONOUNS.has(match.context.before(2));
  const preposition = verb ? undefined : PREPOSITIONS.get(before);
  const either = preposition !== undefined && EITHER_CASE.has(before);
  const first = (order: readonly Case[], otherwise: Case): Case => order.find((c) => (cases >> c) & 1) ?? otherwise;
  // A noun which can't be in the preposition's case follows something else: þar af 24 milljónir
  const fits = preposition === undefined || cases === 0 || ((cases >> preposition) & 1) !== 0;
  const unit = measure && match.kind === Kind.UNIT;
  // A dimension after a measure: 3 m að hæð, 2 sm í þvermál
  const dimension = rest.length > 1 && DIMENSIONS.has(toLower(str(stripped(rest[1]))));
  // A genitive noun before a measure or another noun measures it: 53 metra djúpur, 3-4 daga ferð; not a scale (1,5
  // milljarða króna)
  const isScale = [THOUSAND, MILLION, MILLIARD].some((noun) => (noun.forms as readonly string[]).includes(lower));
  const measured = toLower(str(stripped(textOf(context.after(at + 1)))));
  const genitive = cases === 1 << Case.GENITIVE || cases === ((1 << Case.GENITIVE) | (1 << Case.ACCUSATIVE));
  if (
    genitive &&
    !isScale &&
    measured !== "" &&
    (findNoun(measured, true) !== undefined || MEASURE_WORDS.some((stem) => measured.startsWith(stem)))
  ) {
    cues.case = Case.GENITIVE;
  } else if (unit && rest.length > 0 && formsOfNouns().has(toLower(str(stripped(rest[0]))))) {
    cues.case = Case.GENITIVE; // í -66 kg flokki: sextíu og sex kílóa flokki
  } else if (unit && context.head().at(-1) === "(" && afterUnit === ")") {
    cues.case = Case.NOMINATIVE; // Hátún (747 m): sjö hundruð fjörutíu og sjö metrar
  } else if (preposition !== undefined && !either && fits) {
    cues.case = preposition;
  } else if (unit && !either && MEASURE_WORDS.some((stem) => afterUnit.startsWith(stem))) {
    cues.case = Case.GENITIVE; // 2 sm langt: tveggja sentímetra
  } else if (
    unit &&
    before === "að" &&
    (CLOSING.has(afterUnit) || ((afterUnit === "í" || afterUnit === "á") && dimension))
  ) {
    cues.case = Case.DATIVE; // allt að 125 cm.: hundrað tuttugu og fimm sentímetrum; að 50 sm í þvermál
  } else if (unit && before === "en" && comparative(context.before(2))) {
    cues.case = Case.NOMINATIVE; // stærri en 66 cm: sextíu og sex sentímetrar
  } else if (
    unit &&
    COPULAS.has(before) &&
    (CLOSING.has(afterUnit) || ((afterUnit === "að" || afterUnit === "á") && dimension))
  ) {
    cues.case = Case.NOMINATIVE; // Laukurinn er 2 sm, oft...: tveir sentímetrar; er 3 m að hæð
  } else if (unit && (COPULAS.has(before) || before === "") && amountNoun(match) === DEGREE) {
    cues.case = Case.NOMINATIVE; // var -1 °C frost: mínus ein gráða frost
  } else if (measure) {
    cues.case = Case.ACCUSATIVE;
  } else if (either && before === "fyrir" && isScale) {
    cues.case = Case.ACCUSATIVE; // A price: fyrir 51 milljón, fimmtíu og eina milljón
  } else if (either) {
    cues.case = first(OBLIQUE, preposition);
  } else {
    cues.case = first(PLAIN, Case.NOMINATIVE);
  }
  return cues;
}

// Whether a month follows a number, or the second of two linked numbers: 10 maí, 10 til 11 janúar
function monthAfter(match: Match): boolean {
  let next = toLower(match.context.after());
  if (LINKS.has(next) && isNumber(match.context.after(2))) {
    next = toLower(match.context.after(3));
  }
  return (MONTHS as readonly string[]).includes(next);
}

function capitalized(word: Text): boolean {
  return word.length > 0 && isUpper(word[0]);
}

// A regnal number after a name, in the case of the word before the name: Kristján níundi, eftir Kristján níunda,
// Elísabet önnur
function regnal(match: Match, n: bigint): string {
  const name = match.context.before();
  let c: Case = PREPOSITIONS.get(match.context.before(2)) ?? Case.NOMINATIVE;
  // dóttir Hinriks 3.: a name in the genitive, unless its s belongs to it (Magnús, Jóhannes, Ptolemajos); frá
  // Júlíusi II: in the dative
  const genitiveS =
    name.endsWith("s") && !NOMINATIVE_NAMES.has(name) && !["us", "es", "ús", "ás"].some((end) => name.endsWith(end));
  if (genitiveS || name.endsWith("usar") || name.endsWith("esar")) {
    // Ottos, Filippusar, Jóhannesar
    c = Case.GENITIVE;
  } else if (name.endsWith("i")) {
    c = Case.DATIVE;
  }
  return ordinal(n, c, FEMININE_NAMES.has(name) ? Gender.FEMININE : Gender.MASCULINE);
}

// $20,000 dollara, £850 milljónir breskra punda: the currency named in words after a price, which says it already
function currencyAfter(match: Match): boolean {
  const currency = (word: string): boolean =>
    word.startsWith("bandaríkjadal") || Object.values(CURRENCIES).some((noun) => noun.forms.includes(word));
  return currency(toLower(match.context.after())) || currency(toLower(match.context.after(2)));
}

// 14 þús. Beinir, 3 ma. kr.: the dot of an abbreviation also closes a sentence, or the text
function closing(match: Match): string {
  const tail = wordsOf(match.context.tail());
  return match.text.endsWith(".") && (tail.length === 0 || capitalized(tail[0])) ? "." : "";
}

// --------------------
// ----- Patterns -----
// --------------------

// 7.október, 11.öld: an ordinal glued to the word after its dot, a month or a known noun
class GluedOrdinalPattern extends Pattern {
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
      !isAlpha(text[dot + 1])
    ) {
      return undefined;
    }
    let stop = dot + 1;
    while (stop < text.length && isAlpha(text[stop])) {
      stop++;
    }
    const word = toLower(str(text, dot + 1, stop));
    if (!(MONTHS as readonly string[]).includes(word) && findNoun(word, true) === undefined) {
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

// 3.-4., 17. - 18.: a range of two ordinals, read with "til"
class OrdinalRangePattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position) ||
      dot === position ||
      dot - position > 2 ||
      dot >= text.length ||
      text[dot] !== "."
    ) {
      return undefined;
    }
    // Normalize leaves a dash after a dot spaced: 17.–18. is 17. - 18. here
    let second = dot + 1;
    for (const part of [" ", "-", " "]) {
      if (startsWith(text, second, part)) {
        second += part.length;
      } else if (part === "-") {
        return undefined;
      }
    }
    const end = digitsEnd(text, second);
    if (end === second || end - second > 2 || end >= text.length || text[end] !== ".") {
      return undefined;
    }
    return matchOf({
      kind: Kind.ORDINAL,
      span: { begin: position, end: end + 1 },
      numbers: [digitsAt(text, position), digitsAt(text, second)],
      suffix: ".",
    });
  }
}

// ISBN 0-00-219037-0: groups of digits after ISBN, read digit by digit as a phone is
class IsbnPattern extends Pattern {
  constructor() {
    super(Kind.PHONE);
  }

  match(text: Text, position: number): Match | undefined {
    if (position < 5 || str(text, position - 5, position) !== "ISBN ") {
      return undefined;
    }
    const numbers: Numeral[] = [];
    for (let start = position; ;) {
      if (digitsEnd(text, start) === start) {
        return undefined;
      }
      const group = digitsAt(text, start);
      numbers.push(group);
      const end = group.span.end;
      if (end + 1 >= text.length || text[end] !== "-" || !isDigit(text[end + 1])) {
        return isClearAfter(text, end)
          ? matchOf({ kind: Kind.PHONE, span: { begin: position, end }, numbers })
          : undefined;
      }
      start = end + 1;
    }
  }
}
// '50: a year written as an apostrophe and its last two digits
class ApostropheYearPattern extends Pattern {
  constructor() {
    super(Kind.DECADE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position) || text[position] !== "'") {
      return undefined;
    }
    const year = digitsAt(text, position + 1);
    if (year.integer.length !== 2 || !isClearAfter(text, year.span.end)) {
      return undefined;
    }
    return matchOf({ kind: Kind.DECADE, span: { begin: position, end: year.span.end }, numbers: [year] });
  }
}

// 15 ½–14 ½: a range of two halves, whose dash the fraction pattern would leave between them
class HalfRangePattern extends Pattern {
  constructor() {
    super(Kind.FRACTION);
  }

  match(text: Text, position: number): Match | undefined {
    const half = " 1/2";
    const first = digitsEnd(text, position);
    if (
      !isClearBefore(text, position) ||
      first === position ||
      first - position > 3 ||
      !startsWith(text, first, half)
    ) {
      return undefined;
    }
    const dash = skipSpace(text, first + half.length);
    if (dash >= text.length || (text[dash] !== "-" && text[dash] !== "–")) {
      return undefined;
    }
    const second = skipSpace(text, dash + 1);
    const end = digitsEnd(text, second);
    if (end === second || end - second > 3 || !startsWith(text, end, half) || !isClearAfter(text, end + half.length)) {
      return undefined;
    }
    return matchOf({
      kind: Kind.FRACTION,
      span: { begin: position, end: end + half.length },
      numbers: [digitsAt(text, position), digitsAt(text, second)],
      suffix: "½",
    });
  }
}

// 3·10^20, 3 × 10²⁰: a number in scientific notation, matched whole as a difference, which no other pattern takes
// before it; its numbers are the multiplier and the exponent, its separator the caret
class ScientificPattern extends Pattern {
  constructor() {
    super(Kind.DIFFERENCE);
  }

  match(text: Text, position: number): Match | undefined {
    const superscripts = "⁰¹²³⁴⁵⁶⁷⁸⁹";
    const multiplier = digitsAt(text, position);
    if (!isClearBefore(text, position) || multiplier.integer === "") {
      return undefined;
    }
    const times = skipSpace(text, multiplier.span.end);
    const ten = times < text.length && "·×⋅".includes(text[times]) ? skipSpace(text, times + 1) : times;
    if (ten === times || !startsWith(text, ten, "10")) {
      return undefined;
    }
    // The exponent after a caret, or in superscript digits, which it takes as plain ones
    let at = ten + 2;
    const caret = at < text.length && text[at] === "^";
    at += caret ? 1 : 0;
    const negative = at < text.length && (caret ? "-−" : "⁻").includes(text[at]);
    at += negative ? 1 : 0;
    let end = at;
    let integer = "";
    for (; end < text.length; end++) {
      const c = text[end];
      const digit = superscripts.indexOf(c);
      if (caret ? !isDigit(c) : digit < 0) {
        break;
      }
      integer += caret ? c : String(digit);
    }
    if (integer === "" || !isClearAfter(text, end)) {
      return undefined;
    }
    const exponent: Numeral = { span: { begin: at, end }, integer, fraction: "", decimalMark: "", grouped: false };
    return matchOf({
      kind: Kind.DIFFERENCE,
      span: { begin: position, end },
      numbers: [multiplier, exponent],
      suffix: negative ? "-" : "",
      separator: "^",
    });
  }
}

// €10.4m - €10.9m: a dash between two amounts after a currency sign, a range read with its spaces
class MoneyRangePattern extends Pattern {
  constructor() {
    super(Kind.RANGE);
  }

  match(text: Text, position: number): Match | undefined {
    const sign = (at: number) => at + 1 < text.length && "€$£".includes(text[at]) && isDigit(text[at + 1]);
    const dash = skipSpace(text, position);
    if (
      position === 0 ||
      isSpace(text[position - 1]) ||
      dash >= text.length ||
      (text[dash] !== "-" && text[dash] !== "–")
    ) {
      return undefined;
    }
    let word = position;
    while (word > 0 && !isSpace(text[word - 1])) {
      word--;
    }
    const end = skipSpace(text, dash + 1);
    if (!sign(word) || !sign(end)) {
      return undefined;
    }
    return matchOf({ kind: Kind.RANGE, span: { begin: position, end } });
  }
}

// á árunum 1991 2007: two years after a word of a span, a range whose dash was lost
class YearSpanPattern extends Pattern {
  static readonly #spans: ReadonlySet<string> = new Set(["árin", "áranna", "árunum", "árabilið"]);

  constructor() {
    super(Kind.RANGE);
  }

  match(text: Text, position: number): Match | undefined {
    if (
      text[position] !== " " ||
      position < 5 ||
      digitsEnd(text, position + 1) !== position + 5 ||
      !isClearAfter(text, position + 5) ||
      digitsEnd(text, position - 4) !== position
    ) {
      return undefined;
    }
    const context = new Context(text, { begin: position - 4, end: position });
    if (!isClearBefore(text, position - 4) || !YearSpanPattern.#spans.has(toLower(context.before()))) {
      return undefined;
    }
    return matchOf({
      kind: Kind.RANGE,
      span: { begin: position, end: position + 1 },
      numbers: [digitsAt(text, position - 4), digitsAt(text, position + 1)],
      separator: "-",
    });
  }
}

// 4 €m, 4–6 €m: a scale glued after the currency, which the money pattern takes only before it (4m €)
class ScaledCurrencyPattern extends Pattern {
  readonly #money = new MoneyPattern(NOTATION);

  constructor() {
    super(Kind.MONEY);
  }

  match(text: Text, position: number): Match | undefined {
    // The money pattern reads the text cut before the scale, which it then takes: 4 € + m
    for (let end = position + 1; end < text.length && end < position + 24; end++) {
      for (const scale of ["m", "bn"]) {
        if (!startsWith(text, end, scale) || !isClearAfter(text, end + scale.length) || isAlnum(text[end - 1])) {
          continue;
        }
        const money = this.#money.match(text.slice(0, end), position);
        if (money && money.span.end === end && money.scale === "") {
          return { ...money, scale, span: { begin: money.span.begin, end: end + scale.length } };
        }
      }
    }
    return undefined;
  }
}

// --------------------
// ----- Language -----
// --------------------

// 12,000 dollara, $2,500: a comma grouping thousands, as in English (but 0,000 is a decimal)
function thousandsComma(number: Numeral, match: Match): boolean {
  return (
    (number.fraction === "000" || (number.fraction.length === 3 && match.unit === "$")) &&
    number.decimalMark === "," &&
    number.integer !== "" &&
    value(number) > 0n
  );
}

// The whole number a thousands comma groups
function wholeOf(number: Numeral): Numeral {
  return { ...number, integer: number.integer + number.fraction, fraction: "", decimalMark: "", grouped: true };
}

class Icelandic extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new IsbnPattern());
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new CoordinatePattern(keysOf(COMPASS)));
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new GluedOrdinalPattern());
    this.addPattern(new DotOrdinalPattern(true, true));
    this.addPattern(new SuffixPattern(Kind.ORDINAL, ORDINAL_SUFFIXES));
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new ApostropheYearPattern());
    this.addPattern(new HalfRangePattern());
    this.addPattern(new ScientificPattern());
    this.addPattern(new MoneyRangePattern());
    this.addPattern(new ScaledCurrencyPattern());
    this.addPattern(new YearSpanPattern());
    this.addPattern(new RomanPattern(true));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    const cues = cuesOf(match);
    if (thousandsComma(number, match)) {
      return this.readNumber(wholeOf(number), match);
    }
    // 3,5: þrír komma fimm (milljarðar), both parts agreeing with the noun (um eina komma fjórar milljónir, tveir komma
    // tveir karlmenn); 1,05 and longer decimals digit by digit
    if (number.fraction !== "") {
      const head = number.integer === "" ? ONES[0] : cardinal(value(number), cues.case, cues.gender);
      const fraction = number.fraction;
      const whole = fraction.length <= 2 && fraction[0] !== "0";
      return (
        `${head} komma ` + (whole ? cardinal(parseValue(fraction) ?? 0n, cues.case, cues.gender) : digits(fraction))
      );
    }

    // A long number is a code (kennitala, 5551234), unless it is an amount: 18880 kr., 17500 manns
    const n = parseValue(number.integer);
    const counts = amountNoun(match) !== undefined;
    const amount = counts || findNoun(str(stripped(textOf(match.context.after()))), false) !== undefined;
    if (n === undefined || (isSpokenDigits(number, 5) && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    // 10 maí, 10-11 janúar: a day without its dot, tíunda maí
    if (match.kind === Kind.NUMBER && n >= 1n && n <= 31n && monthAfter(match)) {
      return ordinal(n, Case.ACCUSATIVE, Gender.MASCULINE);
    }
    // árið 1985, frá 1985: a year; 1985 íbúar, 1500 kr., 1460 manns: an amount
    if (
      number.integer.length === 4 &&
      !number.grouped &&
      !counts &&
      !cues.counted &&
      toLower(match.context.after()) !== "manns"
    ) {
      return year(n);
    }
    return cardinal(n, cues.case, cues.gender);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override readDate(match: Match): string | undefined {
    // 17.06.1944: sautjánda júní nítján hundruð fjörutíu og fjögur
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 4) {
      // 21/11-18/12: tuttugasta og fyrsta nóvember til átjánda desember
      return (
        `${ordinal(day, Case.ACCUSATIVE, Gender.MASCULINE)} ${MONTHS[Number(month) - 1]}` +
        this.joiners().range +
        `${ordinal(value(numbers[2]), Case.ACCUSATIVE, Gender.MASCULINE)} ${MONTHS[Number(value(numbers[3])) - 1]}`
      );
    }
    if (numbers.length < 3 || day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    return `${ordinal(day, Case.ACCUSATIVE, Gender.MASCULINE)} ${MONTHS[Number(month) - 1]} ${year(value(numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    // 500-5500 kílómetra, 500-1000 km, 500-1000 kr.: a range of what a noun or unit counts, not a phone
    const after = match.context.after();
    if (
      match.text.includes("-") &&
      (formsOfNouns().has(after) ||
        toLower(after) in UNITS ||
        `${toLower(after)}.` in UNITS ||
        after in CURRENCIES ||
        `${after}.` in CURRENCIES)
    ) {
      return undefined;
    }
    // ISBN 0-00-219037-0: núll bandstrik núll núll bandstrik ...
    if (match.context.before() === "isbn") {
      return join(
        match.numbers.map((group) => digits(group.integer)),
        " bandstrik ",
      );
    }
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // ¼ alone is a noun, as the blind readers say it: minna en fjórðungur, um fjórðung af
    if (match.numbers.length === 2 && a === 1n && b === 4n) {
      return form(QUARTER, cuesOf(match).case, true);
    }
    // auk 2/3, til ¾, með 2/3: in the case of a preposition before it, tveggja þriðju
    const preposition = PREPOSITIONS.get(match.context.before());
    const c = preposition === undefined || (a === 1n && b === 2n) ? Case.NOMINATIVE : preposition;
    const named = c === Case.NOMINATIVE ? namedFraction(FRACTIONS, match) : undefined;
    if (named !== undefined) {
      return named;
    }

    // Seasons: 2023/24, 2011/2012 read as two years
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years) {
      return `${year(a)} ` + (second.length === 2 ? cardinal(b) : year(b));
    }
    // 09/10: a season by its two short years, núll níu tíu
    if (first.length === 2 && second.length === 2 && b === (a + 1n) % 100n) {
      const shortYear = (digits: string, n: bigint) => (digits[0] === "0" ? "núll " : "") + cardinal(n);
      return `${shortYear(first, a)} ${shortYear(second, b)}`;
    }

    // 1/5: einn fimmti, 2/5: tveir fimmtu; 24/7 and the like: tuttugu og fjórir deilt með sjö
    if (a >= 1n && a < b && b < 20n) {
      // but 0/2: núll deilt með tvö
      return a === 1n
        ? `${cardinal(1n, c, Gender.MASCULINE)} ${ordinalWord(b, c, Gender.MASCULINE)}`
        : `${cardinal(a, c, Gender.MASCULINE)} ${ORDINAL_STEMS[Number(b)]}u`;
    }
    return `${cardinal(a)} deilt með ${cardinal(b)}`;
  }

  protected override readMixedFraction(match: Match): string | undefined {
    // 2½ ríkisdal: tvo og hálfan ríkisdal; hálfur agrees with a known noun after, as an adjective, and a plural one in
    // the dative takes the plural (fimm og hálfum milljónum)
    if (match.suffix === "½") {
      // fimmtán og hálfur til fjórtán og hálfur
      const half = this.joiners().half ?? "";
      return (
        cardinal(value(match.numbers[0]), Case.NOMINATIVE, Gender.MASCULINE) +
        half +
        this.joiners().range +
        cardinal(value(match.numbers[1]), Case.NOMINATIVE, Gender.MASCULINE) +
        half
      );
    }
    const words = super.readMixedFraction(match);
    const cues = cuesOf(match);
    if (words === undefined || !words.endsWith(this.joiners().half ?? "") || !cues.counted) {
      return words;
    }
    const plural = cues.case === Case.DATIVE && !singular(value(match.numbers[0]));
    const half = plural ? "hálfum" : HALF[cues.case][cues.gender];
    return words.slice(0, words.length - HALF[0][0].length) + half;
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3) {
      return undefined;
    }
    // 14.30 only after klukkan or the like: otherwise a number (14.300 is grouped)
    const dot = match.separator === ".";
    if (
      match.numbers.length === 2 &&
      (!fitsClock(match) || (dot && match.suffix === "" && !TIME_WORDS.has(match.context.before())))
    ) {
      return undefined;
    }
    // fjórtán þrjátíu, níu núll fimm, tuttugu
    let words = cardinal(value(match.numbers[0]));
    if (match.numbers.length === 2 && value(match.numbers[1]) > 0n) {
      const minutes = value(match.numbers[1]);
      words += (minutes < 10n ? " núll " : " ") + cardinal(minutes);
    }
    return words;
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 39°29'43N: þrjátíu og níu gráður tuttugu og níu mínútur fjörutíu og þrjár sekúndur norður
    const nouns = [DEGREE, MINUTE, SECOND_NOUN];
    const words = match.numbers.map((number, i) => {
      const n = value(number);
      return `${cardinal(n, Case.NOMINATIVE, Gender.FEMININE)} ${form(nouns[i], Case.NOMINATIVE, singular(n))}`;
    });
    if (match.suffix !== "") {
      words.push(COMPASS[match.suffix]);
    }
    return join(words);
  }

  protected override readOrdinal(match: Match): string | undefined {
    // 7.október: apart from the word it is glued to
    const rest = match.context.tail();
    const words = this.#ordinalOf(match);
    return words !== undefined && rest.length > 0 && isAlpha(rest[0]) ? `${words} ` : words;
  }

  #ordinalOf(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    // 3.-4. (a date), 1.-7. bekk, 17. - 18.: in the noun's case after, as a day without one
    if (match.numbers.length === 2) {
      const cues = cuesOf(match);
      const noun = cues.counted || findNoun(str(stripped(textOf(match.context.after()))), true) !== undefined;
      const c = noun ? cues.case : Case.ACCUSATIVE;
      const g = noun ? cues.gender : Gender.MASCULINE;
      return ordinal(n, c, g) + this.joiners().range + ordinal(value(match.numbers[1]), c, g);
    }
    // A dot left to the sentence it closes is not part of the match: 9. Nóvember.
    const rest = match.context.tail();
    const tail = wordsOf(rest[0] === "." ? rest.slice(1) : rest);
    const next: Text = tail.length > 0 ? tail[0] : [];
    const month = (MONTHS as readonly string[]).includes(toLower(str(stripped(next))));

    // Before a comma or the end, only the first of a list (6., 7. og 10. ágúst) or a regnal number after a name:
    // Kristján 9., Elísabet 2.; not árið 1933.
    if (next.length > 0 && next[0] === "," && tail.length > 1 && isNumber(tail[1]) && tail[1].at(-1) === ".") {
      return ordinal(n, Case.ACCUSATIVE, Gender.MASCULINE);
    }
    // After a capitalized word and a space (not UTF-8.): a name, which a small number is the regnal number of
    const before = match.context.head();
    const head = wordsOf(before);
    // but a heading's number: Kafli 2. (kafli tvö)
    const name =
      head.length > 0 &&
      capitalized(head[head.length - 1]) &&
      before.at(-1) === " " &&
      n < 30n &&
      !ROMAN_CUES.before.has(toLower(str(stripped(head[head.length - 1]))));
    if (next.length === 0 || contains(PUNCTUATION, next[0])) {
      return name ? regnal(match, n) : undefined;
    }
    // 1933. Hann: the end of a sentence, but Róberts 2. Frakkakonungs, 1. Mósebók, 18. Aldar; 5. 6. 7.: a list
    const noun = n < 100n && findNoun(str(stripped(next)), true) !== undefined;
    if (isDigit(next[0]) || (capitalized(next) && !month && !noun)) {
      const regal = ROMAN_CUES.names.has(match.context.before()) && !isDigit(next[0]);
      return regal ? regnal(match, n) : undefined;
    }
    // 17. júní: sautjánda júní; but a date heading an item of a list is nominative: * 1. apríl - ..., fyrsti apríl
    if (month) {
      const item = head.length > 0 && str(head[head.length - 1]) === "*";
      return ordinal(n, item ? Case.NOMINATIVE : Case.ACCUSATIVE, Gender.MASCULINE);
    }
    // Ólafur 5. og Þórður: a regnal number, unless it numbers a noun
    const cues = cuesOf(match);
    if (!cues.counted && ROMAN_CUES.names.has(match.context.before())) {
      return regnal(match, n);
    }
    return ordinal(n, cues.case, cues.gender);
  }

  protected override readDecade(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    // '50: nítján hundruð og fimmtíu; but a name keeps its number (Þýskaland '83)
    if (match.suffix === "") {
      const head = wordsOf(match.context.head());
      return head.length > 0 && capitalized(head[head.length - 1]) ? undefined : year(n < 30n ? 2000n + n : 1900n + n);
    }
    // 1980s, '80s: níunda áratugarins, í kringum níunda áratuginn; only the tens of the 1900s
    if (n % 10n !== 0n || n % 100n === 0n || (n >= 100n && n / 100n !== 19n)) {
      return undefined;
    }
    const c = PREPOSITIONS.get(match.context.before()) ?? Case.GENITIVE;
    return `${ordinal((n % 100n) / 10n + 1n, c, Gender.MASCULINE)} ${DECADE[c]}`;
  }

  protected override readCompound(match: Match): string | undefined {
    // 16-liða úrslit: sextán liða; 4-liða: fjögurra liða; but 5G-net keeps its hyphen
    const number = match.numbers[0];
    if (number.fraction !== "" || !isLower(String.fromCodePoint(match.suffix.codePointAt(0)!))) {
      return `${this.readNumber(number, match)}-${match.suffix}`;
    }
    return `${cardinal(value(number), Case.GENITIVE)} ${match.suffix}`;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    // Árið 1897 (MDCCCXCVII í rómverskum tölum), Árið 46 (XLVI): a year again, in Roman numerals, after its digits
    const head = str(match.context.head());
    const tail = str(match.context.tail());
    if (
      head.endsWith(" (") &&
      head.length > 2 &&
      isDigit(head[head.length - 3]) &&
      (tail.startsWith(")") || tail.startsWith(" í rómverskum"))
    ) {
      return year(n);
    }
    const role = romanRole(match, ROMAN_CUES);
    if (role === undefined) {
      // Boyz II Men, Apple II: after a capitalized word which is no known name, a title's number
      const headWords = wordsOf(match.context.head());
      const last = headWords.length > 0 ? headWords[headWords.length - 1] : [];
      const title =
        last.length > 0 &&
        head.endsWith(" ") &&
        capitalized(last) &&
        isAlpha(last[last.length - 1]) &&
        match.numbers[0].span.end - match.numbers[0].span.begin > 1 &&
        !tail.startsWith(".") &&
        /^[IVX]+$/.test(match.text); // not DC, XL, CV
      return title ? cardinal(n) : undefined;
    }
    return role === RomanRole.NAME ? regnal(match, n) : cardinal(n); // Kristján níundi, kafli þrjú
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // 1.500 kr.: eitt þúsund og fimm hundruð krónur; 3 ma. kr.: þrír milljarðar króna; 500 þús. kr.: fimm hundruð
    // þúsund krónur
    const currency = CURRENCIES[match.unit];
    const c = cuesOf(match).case;
    if (currencyAfter(match)) {
      return (match.scale === "" ? this.readNumber(number, match) : this.#scaled(number, match, c)) + closing(match);
    }
    if (match.scale === "") {
      return this.#withNoun(number, match, currency, c) + closing(match);
    }
    const scale = SCALES[match.scale];
    const thousand = scale.forms[0] === THOUSAND.forms[0];
    return `${this.#scaled(number, match, c)} ${form(currency, thousand ? c : Case.GENITIVE, false)}` + closing(match);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    // 3-4 milljónir: a scale written in full is a noun, read with its number; only a price takes it in (30 milljónir $),
    // or its plural (5,2 milljón manna: milljónir); M and m only in a price (€50M, €4m; 4 m is metres)
    if (match.scale === "M" || match.scale === "m") {
      return undefined;
    }
    if (formsOfNouns().has(match.scale)) {
      // Only before a genitive: 5,2 milljón manna, 50 milljón króna; but 360 milljón atkvæðum and 600 milljón
      // íslenskar krónur stay as written. í 27 milljón króna viðskiptum: an amount before a noun, in the genitive
      const noun = formsOfNouns().get(toLower(match.context.after()));
      const genitive = noun !== undefined && ((noun.cases[1] >> Case.GENITIVE) & 1) === 1;
      if (!genitive) {
        return undefined;
      }
      const attribute = toLower(match.context.after(2)).endsWith("um");
      const scale = pluralScale(number, match, attribute ? Case.GENITIVE : cuesOf(match).case);
      return scale === undefined ? undefined : `${this.readNumber(number, match)} ${scale}`;
    }
    return this.#withNoun(number, match, SCALES[match.scale], cuesOf(match).case) + closing(match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return this.#withNoun(number, match, PERCENT, cuesOf(match).case);
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    const noun = UNITS[match.unit];
    const c = cuesOf(match).case;
    // við 200°C hita: a measure of heat in the genitive singular, tvö hundruð gráðu hita
    if (noun === DEGREE && c === Case.GENITIVE && toLower(match.context.after()) === "hita") {
      return `${this.readNumber(number, match)} ${form(noun, c, true)}`;
    }
    return this.#withNoun(number, match, noun, c) + closing(match);
  }

  protected override readJoiner(match: Match): string | undefined {
    // 25. -28.: no sign but the dash of a range of ordinals, which the ordinal range pattern reads
    const head = match.context.head();
    const tail = match.context.tail();
    const end = digitsEnd(tail, 0);
    if (
      match.kind === Kind.SIGN &&
      head.length > 2 &&
      head.at(-1) === " " &&
      head.at(-2) === "." &&
      isDigit(head[head.length - 3]) &&
      end < tail.length &&
      tail[end] === "."
    ) {
      return match.text;
    }
    // 7 ½ -14 ½: likewise the dash of a range of halves, which the half range pattern reads
    if (match.kind === Kind.SIGN && head.slice(-4).join("") === "1/2 ") {
      return match.text;
    }
    // 3·10^20: þrisvar sinnum tíu í tuttugasta veldi
    if (match.separator === "^") {
      const times = ["", "einu sinni", "tvisvar sinnum", "þrisvar sinnum", "fjórum sinnum"];
      const n = value(match.numbers[0]);
      return (
        (n >= 1n && n < BigInt(times.length) ? times[Number(n)] : `${cardinal(n)} sinnum`) +
        " tíu í " +
        (match.suffix === "" ? "" : "mínus ") +
        ordinal(value(match.numbers[1]), Case.DATIVE, Gender.NEUTER) +
        " veldi"
      );
    }
    if (match.kind === Kind.RANGE && match.numbers.length === 0) {
      return this.joiners().range; // €10.4m - €10.9m
    }
    return super.readJoiner(match);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score; but not a range of what a noun
    // counts (30-35%, 80-90 metrar)
    // A dash alone is the match: its second number is the word after it
    const next = str(stripped(textOf(match.context.after(match.kind === Kind.RANGE ? 2 : 1))));
    const small =
      from.integer.length <= 2 &&
      to.integer.length <= 2 &&
      amountNoun(match) === undefined &&
      findNoun(next, false) === undefined;
    const score = isScore(match, SPORT_WORDS) || (small && mentions(match.context, SPORT_WORDS));
    return score ? this.joiners().score : this.joiners().range;
  }

  // A number and the noun it counts, in the noun's gender and a case: tveir kílómetrar, einni krónu
  // An amount with its scale: written in full, as written (tuttugu milljónir); abbreviated, in a case (þrjá milljarða)
  #scaled(number: Numeral, match: Match, c: Case): string {
    return formsOfNouns().has(match.scale)
      ? `${this.readNumber(number, match)} ${pluralScale(number, match, c) ?? match.scale}`
      : this.#withNoun(number, match, SCALES[match.scale], c);
  }

  #withNoun(number: Numeral, match: Match, noun: Noun, c: Case): string {
    // $1,001: one thousand and one, which takes the singular
    const whole = thousandsComma(number, match) ? wholeOf(number) : number;
    const one = whole.fraction === "" && singular(value(whole));
    return `${this.readNumber(number, match)} ${form(noun, c, one)}`;
  }
}

// A scale written in the singular after more than one: 4,5 milljón krónur, fjórar komma fimm milljónir; but it agrees
// with the last number said: nítján komma fimmtíu og einn milljarð
function pluralScale(number: Numeral, match: Match, c: Case): string | undefined {
  const noun = SCALES[match.scale];
  const writtenSingular = noun.forms.slice(0, 4).includes(match.scale);
  const fraction = number.fraction;
  const one =
    fraction === ""
      ? singular(value(number))
      : fraction.length <= 2 && fraction[0] !== "0" && singular(parseValue(fraction) ?? 0n);
  if (!writtenSingular || one) {
    return undefined;
  }
  return form(noun, c, false);
}

let instance: Icelandic | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Icelandic());
}
