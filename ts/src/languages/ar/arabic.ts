import { SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
import {
  DatePattern,
  genericPatterns,
  Pattern,
  PhonePattern,
  PrimePattern,
  RangePattern,
  RomanPattern,
  SecondsPattern,
  SuffixPattern,
  GroupedRangePattern,
} from "../../numbers/patterns.ts";
import { primeFormat } from "../../numbers/formats.ts";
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
  numbersAt,
  parseValue,
  romanValue,
  toDigits,
  value,
  isModelCode,
  joinsClockTimes,
} from "../../numbers/scanning.ts";
import { digitsEnd, isClearAfter, isClearBefore, isDigitAfter, join, keysAt, skipSpace } from "../../text/scan.ts";
import { contains, split, str, type Text } from "../../text/strings.ts";
import { Context, firstWords, lastWords, wordsUntil } from "../../text/context.ts";
import { isAlnum, isAlpha, isDigit, isLatin, isUpper } from "../../text/unicode.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ABOUT_WORDS,
  BETWEEN_WORDS,
  CARDINAL_SCALES,
  CENT,
  CHARACTERS,
  CLOCK_WORDS,
  CODE_NAMES,
  CONSTRUCT_NOUNS,
  CURRENCIES,
  CURRENCY_SIGNS,
  DATE_FORMAT,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  DECADES,
  DAY_WORDS,
  DOLLAR,
  ERA_WORDS,
  ERAS,
  EURO,
  FACTOR_WORDS,
  FEMININE_PLACES,
  FEMININE_NOUNS,
  FEMININE_ONES,
  FEMININE_ORDINALS,
  FEMININE_RANKED_NOUNS,
  FRACTIONS,
  HIJRI_MONTHS,
  GENITIVES,
  GOVERNORS,
  HOURS,
  LIST_ORDINALS,
  HUNDREDS,
  JOINERS,
  LISTED_PLURALS,
  MINUTE,
  MONTH_WORDS,
  MONTHS,
  NOMINATIVE_RANKED_NOUNS,
  NOTATION,
  NOUN_GENDERS,
  NOUNS,
  ONES,
  ORDINALS,
  PARTICLES,
  PHONE_FORMATS,
  PHONE_WORDS,
  RANGE_WORDS,
  PROCLITICS,
  RANKED_NOUNS,
  SCALES,
  SCORE_WORDS,
  VOTE_WORDS,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  UNITS,
  VARIABLES,
  WEEKDAYS,
  YEAR_WORDS,
  type Noun,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// A noun after a number, in the form the number takes: ثلاثة آلاف, أحد عشر ألفا, مئتا ألف; 1 and 2 are said by the
// noun alone (ألف, ألفان)
function counted(n: bigint, noun: Noun): string {
  if (n === 1n || n === 2n) {
    return n === 1n ? noun.one : noun.two;
  }
  const r = n % 100n;
  let words = cardinal(n, noun.feminine);
  if (r >= 3n && r <= 10n) {
    return `${words} ${noun.few}`;
  }
  if (r >= 11n) {
    return `${words} ${noun.many}`;
  }
  if (r === 0n) {
    words = construct(words); // The construct state: مئتا ألف, خمسمائة وثمانون ألف دولار, ألفا جنيه
  }
  return `${words} ${noun.one}`;
}

// A noun after an amount, which says the one: دولار واحد, دقيقة واحدة
function measured(n: bigint, noun: Noun): string {
  return n === 1n ? noun.one + (noun.feminine ? " واحدة" : " واحد") : counted(n, noun);
}

// Below 100: units before tens, joined by و (خمسة وعشرون)
function tens(n: number, feminine: boolean): string {
  const ones = feminine ? FEMININE_ONES : ONES;
  if (n <= 10) {
    return ones[n];
  }
  if (n < 20) {
    if (n <= 12) {
      return feminine ? (n === 11 ? "إحدى عشرة" : "اثنتا عشرة") : n === 11 ? "أحد عشر" : "اثنا عشر";
    }
    return ones[n - 10] + (feminine ? " عشرة" : " عشر");
  }
  const ten = TENS[Math.trunc(n / 10)];
  if (n % 10 === 0) {
    return ten;
  }
  const one = n % 10 === 1 && feminine ? "إحدى" : ones[n % 10];
  return `${one} و${ten}`;
}

// The words of a number, in the pause form of the nominative: ألفان وأربعة وعشرون. Its scales count masculine nouns
// (ثلاثة آلاف); feminine makes the part below 1000 count a feminine one (ثلاث دقائق).
function cardinal(n: bigint, feminine = false): string {
  if (n === 0n) {
    return ONES[0];
  }
  const parts: string[] = [];
  for (const [scale, noun] of CARDINAL_SCALES) {
    const count = scale === CARDINAL_SCALES[0][0] ? n / scale : (n / scale) % 1000n;
    if (count > 0n) {
      parts.push(counted(count, noun));
    }
  }
  const rest = Number(n % 1000n);
  if (rest >= 100) {
    parts.push(HUNDREDS[Math.trunc(rest / 100)]);
  }
  if (rest % 100 > 0) {
    parts.push(tens(rest % 100, feminine));
  }
  return join(parts, " و");
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// The genitive of a reading: اثنان -> اثنين, عشرون -> عشرين, ألفان -> ألفين; the other words have none in the pause form
function genitive(words: string): string {
  return join(
    split(words, " ").map((word, i) => {
      const conjunction = word.startsWith("و") && word.length > 1;
      let stem = conjunction ? word.slice(1) : word;
      // ألفا جنيه, in the construct state, unlike the ألفا of أحد عشر ألفا which follows its count
      const scale = CARDINAL_SCALES.some(([, noun]) => `${stem}ن` === noun.two && (i === 0 || conjunction));
      const genitive = GENITIVES.get(stem);
      if (genitive !== undefined) {
        stem = genitive;
      } else if (scale) {
        stem = `${stem.slice(0, -1)}ي`;
      } else if (stem.endsWith("ان") && stem.length > 3) {
        stem = `${stem.slice(0, -2)}ين`; // A dual: اثنان, مئتان, ألفان, دولاران
      }
      return (conjunction ? "و" : "") + stem;
    }),
  );
}

// The construct state of a reading which ends in a scale, before the noun the scale counts: ثلاثة عشر ألفا -> ثلاثة عشر
// ألف شخص, ألفان -> ألفا شخص, مئتان -> مئتا شخص
function construct(words: string): string {
  let last = words.slice(words.lastIndexOf(" ") + 1);
  if (last.startsWith("و")) {
    last = last.slice(1);
  }
  const dual = last.endsWith("ان") || last.endsWith("ين");
  const nominative = dual ? `${last.slice(0, -2)}ان` : "";
  let scale = nominative === HUNDREDS[2];
  for (const [, noun] of CARDINAL_SCALES) {
    scale ||= last === noun.many || nominative === noun.two;
  }
  return scale ? words.slice(0, -1) : words;
}

// An ordinal from 1 to 99: الأول, الحادية عشرة, الخامس والعشرون (in the genitive: والعشرين)
function ordinal(n: number, feminine: boolean, genitiveCase: boolean): string {
  const ones = feminine ? FEMININE_ORDINALS : ORDINALS;
  if (n <= 10) {
    return ones[n];
  }
  const unit = n % 10 === 1 ? (feminine ? "الحادية" : "الحادي") : ones[n % 10];
  if (n < 20) {
    return unit + (feminine ? " عشرة" : " عشر");
  }
  const tens = TENS[Math.trunc(n / 10)];
  const ten = `ال${genitiveCase ? genitive(tens) : tens}`;
  return n % 10 ? `${unit} و${ten}` : ten;
}

// A clock time: الرابعة عشرة والنصف, التاسعة وخمس دقائق
function clock(hours: bigint, minutes: bigint): string {
  const words: string = HOURS[Number(hours)];
  if (minutes === 15n || minutes === 30n) {
    return words + (minutes === 15n ? " والربع" : " والنصف");
  }
  return minutes > 0n ? `${words} و${measured(minutes, MINUTE)}` : words;
}

// Whether a word governs the genitive, also after و: في, وفي
function isGovernor(word: string): boolean {
  return GOVERNORS.has(word) || (word.length > 2 && word.startsWith("و") && GOVERNORS.has(word.slice(1)));
}

// Whether a word after a number is a feminine noun it counts: نقطة, ساعات, درجات; not a word with a preposition
// (بالمائة)
function countsFeminine(written: string): boolean {
  // Without its vowel marks: سنواتٍ
  let word = [...written].filter((c) => c < "\u064b" || c > "\u0652").join("");
  if (word.endsWith("،") || word.endsWith("-")) {
    word = word.slice(0, -1); // The context strips only some punctuation: حالة، دقيقة-
  }
  // و, or a preposition before the article or a noun it governs: بالمائة, بنسبة; but not the ب of بوصة or the ف of
  // فرقاطة
  const prefixed =
    word.startsWith("ال") ||
    word.startsWith("و") ||
    (word !== "" && contains("بلفك", word[0]) && (word.slice(1).startsWith("ال") || isGovernor(word)));
  const gender = NOUN_GENDERS.get(word);
  if (gender !== undefined) {
    return gender;
  }
  return FEMININE_NOUNS.has(word) || (word.endsWith("ة") && !prefixed && word !== "مائة" && !ERA_WORDS.has(word)); // عام 1431 هجرية
}

// Whether a character is a letter of a script other than Latin: the Arabic letters and the tatweel
function isArabicLetter(c: string | undefined): boolean {
  return isAlpha(c) && !isLatin(c);
}

// A list mark before an Arabic word: 3. or 3- or ٣ ــ, ثالثًا. At the start of the text, or with a dot after a word
// in a text which starts with one (1. ... 2. ...); not a number a dash joins to its word (3-نقص)
function listMark(n: bigint, context: Context): string | undefined {
  const head = context.head();
  const tail = context.tail();
  const start = head.findIndex((c) => c !== " ");
  const first = start < 0;
  const digits = first ? 0 : digitsEnd(head, start);
  const marked =
    tail[0] === "ـ" ||
    (tail[0] === " " && tail[1] === "ـ") ||
    (tail[0] === "." && tail[1] === " ") ||
    (first && tail[0] === "-" && tail[1] === " ");
  const listed = first || (digits > start && digits < head.length && head[digits] === "." && head.at(-1) === " ");
  const word = tail.findIndex((c) => !contains(" .-ـ", c));
  if (n < 1n || n > 10n || !listed || !marked || word < 0 || !isArabicLetter(tail[word])) {
    return undefined;
  }
  return LIST_ORDINALS[Number(n)];
}

// Whether a count in brackets after names counts the feminine plural before them, back in its clause: ولايات نزوى (7)،
// وبهلا (5): سبع, خمس
function countsPlaces(text: Text): boolean {
  let head = str(text).replace(/[ (]+$/, "");
  head = head.slice(Math.max(head.lastIndexOf("."), head.lastIndexOf("؛"), head.lastIndexOf(":")) + 1);
  for (const word of lastWords([...head], 12).map((w) => str(w))) {
    if (FEMININE_PLACES.has(word) || (word.startsWith("وال") && FEMININE_PLACES.has(word.slice(1)))) {
      return true;
    }
  }
  return false;
}

// Whether a word names a month, also with its other name after a slash or an Arabic comma after it: مايو/أيار,
// سبتمبر،
function isMonth(word: string): boolean {
  const end = word.search(/[/،؛]/);
  return MONTH_WORDS.has(end < 0 ? word : word.slice(0, end));
}

// Whether a day before its month stays a cardinal, as the corpus and its blind readers have it when the year follows
// سنة or the month's other name follows a spaced slash: 29 يونيو سنة 1944, 20 تشرين الثاني / نوفمبر
function cardinalDay(context: Context): boolean {
  const words = firstWords(context.tail(), 3).map((word) => str(word));
  const next = words.length > 1 && (words[1] === "الأول" || words[1] === "الثاني") ? 2 : 1;
  return next < words.length && (words[next] === "/" || words[next] === "سنة");
}

// A day before its month, as an ordinal: السابع من أغسطس, الحادي والعشرين من
function day(n: bigint): string {
  return `${ordinal(Number(n), false, true)} من`;
}

// Whether a number is written as a year: 2022, not 2,022 or 2022.5
function isYear(number: Numeral): boolean {
  return (
    number.integer.length === 4 &&
    !number.grouped &&
    number.fraction === "" &&
    isYearValue(parseValue(number.integer) ?? 0n, 1900n, 2100n)
  );
}

// Whether a vote's verb stands that many words before, or one more, past its subject: صوت البرلمان 22-15
function votes(context: Context, gap: number): boolean {
  return VOTE_WORDS.has(context.before(gap)) || VOTE_WORDS.has(context.before(gap + 1));
}

// Whether a range is a score: 2-1 in a text of sport, after بنتيجة, or a vote; never pages (ص41-42, صفحة)
function scores(from: Numeral, to: Numeral, match: Match): boolean {
  const small = from.integer.length <= 2 && to.integer.length <= 2;
  for (const page of ["صفحة", "صفحات"]) {
    if (match.context.before() === page || match.context.before(2) === page) {
      // The hyphen alone or from 41
      return false;
    }
  }
  return (
    isScore(match, SPORT_WORDS) ||
    (small && mentions(match.context, SPORT_WORDS)) ||
    SCORE_WORDS.has(match.context.before(2)) ||
    votes(match.context, 2)
  );
}

// --------------------
// ----- Patterns -----
// --------------------

// و2022, بـ20, الـ15: a number written onto the prefixes before it. Its pattern reads the text after them, so they
// stay as written before its words (بعشرين), and its context starts with them.
class GluedPattern extends Pattern {
  readonly #pattern: Pattern;

  constructor(pattern: Pattern) {
    super(pattern.kind);
    this.#pattern = pattern;
  }

  match(text: Text, position: number): Match | undefined {
    // Every prefix starts with one of these letters
    if (!contains("وفبلكا", text[position]) || !isClearBefore(text, position)) {
      return undefined;
    }
    for (const proclitic of keysAt(text, position, PROCLITICS)) {
      // The article says its number with it, also after a space: الـ 24, الأربع والعشرين
      let start = position + proclitic.length;
      const article = proclitic.endsWith("الـ");
      if (article && start < text.length && text[start] === " ") {
        start++;
      }
      // وXIII: a Roman numeral after و
      const roman =
        this.kind === Kind.ROMAN && proclitic === "و" && start < text.length && contains("IVX", text[start]);
      if (!isDigitAfter(text, start) && !(start < text.length && contains(CURRENCY_SIGNS, text[start])) && !roman) {
        continue;
      }
      const found = this.#pattern.match(text.slice(start), 0);
      if (found !== undefined) {
        // So its tatweel goes with it: الـ24, الأربع والعشرين; but not that of بـ or لـ (بـ20, لـ 35), which the corpus
        // and its blind readers keep
        const begin = article ? position + proclitic.length - 1 : start;
        found.span = { begin: found.span.begin + begin, end: found.span.end + start };
        for (const number of found.numbers) {
          number.span = { begin: number.span.begin + start, end: number.span.end + start };
        }
      }
      return found;
    }
    return undefined;
  }
}

// 8ر1, 7ر38: a decimal written fraction first (1.8, 38.7), as some Egyptian and Algerian agencies write it; read by
// rewriting it as digits (see readDate)
class ReversedDecimalPattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    const mark = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,") ||
      mark === position ||
      mark >= text.length ||
      text[mark] !== "ر" ||
      !isDigitAfter(text, mark + 1)
    ) {
      return undefined;
    }
    const end = digitsEnd(text, mark + 1);
    if (!isClearAfter(text, end)) {
      return undefined;
    }
    return match({
      kind: Kind.DATE,
      span: { begin: position, end },
      numbers: [digitsAt(text, position), digitsAt(text, mark + 1)],
      separator: "ر",
    });
  }
}

// 2020/12/15, 1437/10/14 هـ: a date with its year first, which reads as one with its day first, with its era; and
// 17/ 10/ 1203, 8 / 4 / 2022: one with its day first and a space at a slash, which DatePattern leaves
class SlashDatePattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    const fields: Numeral[] = [];
    let spaced = false;
    let at = position;
    let end = position;
    for (let i = 0; i < 3; i++) {
      end = digitsEnd(text, at);
      if (end === at || end > at + 4) {
        return undefined;
      }
      fields.push(digitsAt(text, at));
      if (i < 2) {
        const slash = skipSpace(text, end);
        if (slash + 1 >= text.length || text[slash] !== "/") {
          return undefined;
        }
        at = skipSpace(text, slash + 1);
        spaced = spaced || slash > end || at > slash + 1;
      }
    }
    const size = (i: number) => fields[i].integer.length;
    const yearFirst = !spaced && size(0) === 4 && size(1) <= 2 && size(2) <= 2;
    if (!yearFirst && !(spaced && size(0) <= 2 && size(1) <= 2 && size(2) === 4)) {
      return undefined;
    }
    const day = fields[yearFirst ? 2 : 0];
    const month = fields[1];
    const year = fields[yearFirst ? 0 : 2];
    if (
      value(month) < 1n ||
      value(month) > 12n ||
      value(day) < 1n ||
      value(day) > 31n ||
      !isClearAfter(text, end) ||
      isDigitAfter(text, end, "/")
    ) {
      return undefined;
    }
    const date = match({
      kind: Kind.DATE,
      span: { begin: position, end },
      numbers: [day, month, year],
      separator: "/",
    });
    const suffix = skipSpace(text, end);
    for (const key of keysAt(text, suffix, DATE_FORMAT.suffixes)) {
      if (isClearAfter(text, suffix + key.length)) {
        date.suffix = key;
        date.span = { begin: position, end: suffix + key.length };
        break;
      }
    }
    return date;
  }
}

// 2017/ 2018, 37 / 63: two numbers a slash with a space joins, read as FractionPattern's are (see readFraction)
class SpacedFractionPattern extends Pattern {
  constructor() {
    super(Kind.FRACTION);
  }

  match(text: Text, position: number): Match | undefined {
    const end = digitsEnd(text, position);
    const slash = skipSpace(text, end);
    if (end === position || !isClearBefore(text, position, "./") || slash >= text.length || text[slash] !== "/") {
      return undefined;
    }
    const second = skipSpace(text, slash + 1);
    const last = digitsEnd(text, second);
    if (
      (slash === end && second === slash + 1) ||
      last === second ||
      !isClearAfter(text, last, "/") ||
      isDigitAfter(text, last, ".,")
    ) {
      return undefined;
    }
    return match({
      kind: Kind.FRACTION,
      span: { begin: position, end: last },
      numbers: [digitsAt(text, position), digitsAt(text, second)],
      separator: "/",
    });
  }
}

// الثلاثاء04, 3متر, 1ــ: a number an Arabic word touches, which is a typo or a list mark; read apart from it (see
// readPlain)
class TouchingNumberPattern extends Pattern {
  constructor() {
    super(Kind.NUMBER);
  }

  match(text: Text, position: number): Match | undefined {
    const before = position > 0 && isArabicLetter(text[position - 1]);
    if (!before && !isClearBefore(text, position, ".,")) {
      return undefined;
    }
    for (const number of numbersAt(text, position, NOTATION.groupSeparators, NOTATION.decimalSeparators)) {
      const end = number.span.end;
      const after = end < text.length && isArabicLetter(text[end]);
      if ((before || after) && (after || isClearAfter(text, end))) {
        return match({ kind: Kind.NUMBER, span: number.span, numbers: [number] });
      }
    }
    return undefined;
  }
}

// (2002- ), (2002-): a year from which a range runs on, read with its hyphen: من ألفين واثنين إلى
class OpenRangePattern extends Pattern {
  constructor() {
    super(Kind.NUMBER);
  }

  match(text: Text, position: number): Match | undefined {
    const end = skipSpace(text, digitsEnd(text, position)); // Also with a space: (1950 – )
    let open = position - 1;
    while (open >= 0 && text[open] === " ") {
      open--;
    }
    if (
      open < 0 ||
      text[open] !== "(" ||
      digitsEnd(text, position) !== position + 4 ||
      end >= text.length ||
      (text[end] !== "-" && text[end] !== "–")
    ) {
      return undefined;
    }
    const close = skipSpace(text, end + 1);
    if (close < text.length && text[close] !== ")") {
      return undefined;
    }
    return match({ kind: Kind.NUMBER, span: { begin: position, end: end + 1 }, numbers: [digitsAt(text, position)] });
  }
}

// Whether the number after a minus is a measure, not the number of a name: يمثل -10,4 بالمائة, ميل النجم -90°
function measuredAfter(tail: Text): boolean {
  const end = digitsEnd(tail, 0);
  if (end + 1 < tail.length && contains(".,ر", tail[end]) && isDigit(tail[end + 1])) {
    return true;
  }
  // -5°C, -5 °C, -10 درجات مئوية
  const mark = skipSpace(tail, end);
  if (mark < tail.length && (tail[mark] === "°" || tail[mark] === "%")) {
    return true;
  }
  const words = firstWords(tail.slice(end), 1).map((word) => str(word));
  return (
    words.length > 0 && (words[0] === "بالمائة" || words[0] === "بالمئة" || words[0] === "درجة" || words[0] === "درجات")
  );
}

// ص-1: a variable minus a number, which SignPattern leaves, as the hyphen touches the letter
class VariableMinusPattern extends Pattern {
  constructor() {
    super(Kind.SIGN);
  }

  match(text: Text, position: number): Match | undefined {
    if (
      position === 0 ||
      text[position] !== "-" ||
      !VARIABLES.has(text[position - 1]) ||
      !isClearBefore(text, position - 1) ||
      !isDigitAfter(text, position + 1)
    ) {
      return undefined;
    }
    return match({ kind: Kind.SIGN, span: { begin: position, end: position + 1 } });
  }
}

// ISBN 1-85233-099-6, ردمك 9953-18-084-9: a book number in groups, read digit by digit with شرطة between them
class IsbnPattern extends Pattern {
  constructor() {
    super(Kind.PHONE);
  }

  match(text: Text, position: number): Match | undefined {
    const head = str(text, 0, position).replace(/[ :]+$/, "");
    if (!isClearBefore(text, position) || !(head.endsWith("ISBN") || head.endsWith("ردمك"))) {
      return undefined;
    }
    const groups: Numeral[] = [];
    let end = position;
    while (isDigitAfter(text, end)) {
      groups.push(digitsAt(text, end));
      end = digitsEnd(text, end);
      if (end + 1 >= text.length || text[end] !== "-" || !isDigit(text[end + 1])) {
        break;
      }
      end++;
    }
    if (groups.length < 2 || !isClearAfter(text, end)) {
      return undefined;
    }
    return match({ kind: Kind.PHONE, span: { begin: position, end }, numbers: groups, separator: "-" });
  }
}

// 0- 3, 39- 26: a range or a score typed with a space after its hyphen only
class SpacedRangePattern extends Pattern {
  constructor() {
    super(Kind.RANGE);
  }

  match(text: Text, position: number): Match | undefined {
    if (
      position === 0 ||
      position + 2 >= text.length ||
      text[position] !== "-" ||
      text[position + 1] !== " " ||
      !isDigit(text[position - 1]) ||
      !isDigit(text[position + 2])
    ) {
      return undefined;
    }
    let start = position;
    while (start > 0 && isDigit(text[start - 1])) {
      start--;
    }
    if (!isClearBefore(text, start, ".,") || !isClearAfter(text, digitsEnd(text, position + 2), ".,")) {
      return undefined;
    }
    return match({
      kind: Kind.RANGE,
      span: { begin: position, end: position + 2 },
      numbers: [digitsAt(text, start), digitsAt(text, position + 2)],
      separator: "-",
    });
  }
}

// 1915-1918, 2005-06: a range with its first number, which it reads after من (من ألف وتسعمائة وخمسة عشر إلى), and a
// season with its short second year too; not a score or a range after بين, which the hyphen alone reads
class RangeStartPattern extends Pattern {
  readonly #range = new RangePattern();
  readonly #spaced = new SpacedRangePattern();

  constructor() {
    super(Kind.RANGE);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,-/") || !isDigitAfter(text, position)) {
      return undefined;
    }
    // 1807ـ1873, 1807 ـ 1873: two years joined by a tatweel
    const firstEnd = digitsEnd(text, position);
    const tatweel = skipSpace(text, firstEnd);
    let second = tatweel;
    while (second < text.length && text[second] === "ـ") {
      second++;
    }
    second = skipSpace(text, second);
    if (second > tatweel && digitsEnd(text, second) === second + 4) {
      const from = digitsAt(text, position);
      const to = digitsAt(text, second);
      if (isYearValue(value(from), 1000n, 2100n) && value(to) > value(from) && isClearAfter(text, second + 4, ".,")) {
        return match({ kind: Kind.RANGE, span: { begin: position, end: second }, numbers: [from, to], separator: "-" });
      }
    }
    // 10- 20 مليون: a range typed with a space after its hyphen only, from its first number too; not a score, a chain
    // (60- 200- 800 متر) or the number of a name (إيه 220- 300)
    const spaced = this.#spaced.match(text, firstEnd);
    if (spaced !== undefined) {
      spaced.context = new Context(text, spaced.span);
      const next = skipSpace(text, digitsEnd(text, spaced.span.end));
      let back = position - 1;
      while (back >= 0 && text[back] === " ") {
        back--;
      }
      const chain =
        (next + 1 < text.length && text[next] === "-" && isDigitAfter(text, skipSpace(text, next + 1))) ||
        (back > 0 && text[back] === "-" && isDigit(text[back - 1]));
      if (chain || scores(spaced.numbers[0], spaced.numbers[1], spaced) || CODE_NAMES.has(spaced.context.before(2))) {
        return undefined;
      }
      spaced.span = { begin: position, end: spaced.span.end };
      return RangeStartPattern.#within(text, spaced);
    }
    const found = this.#range.match(text, firstEnd);
    if (found === undefined) {
      return undefined;
    }
    const hyphen = {
      ...found,
      text: str(text, found.span.begin, found.span.end),
      context: new Context(text, found.span),
    };
    const between = hyphen.context.before(2);
    // 8:00-16:30: a range of times, from the hours (the generic range takes its hyphen)
    if (
      scores(hyphen.numbers[0], hyphen.numbers[1], hyphen) ||
      joinsClockTimes(hyphen) ||
      BETWEEN_WORDS.has(between.startsWith("و") ? between.slice(1) : between)
    ) {
      return undefined;
    }
    // 2005-06, 1999-00: a season's short year follows the first; 2020-05 is no season (a year and month)
    const season = isYear(found.numbers[0]) && found.numbers[1].integer.length === 2;
    const shortFirst = value(found.numbers[0]) % 100n;
    const shortSecond = value(found.numbers[1]);
    if (season && shortSecond !== shortFirst + 1n && !(shortFirst === 99n && shortSecond === 0n)) {
      return undefined;
    }
    found.span = { begin: position, end: season ? found.numbers[1].span.end : found.span.end };
    return RangeStartPattern.#within(text, found);
  }

  // في غضون 250-350: both numbers, which read ما بين مئتين وخمسين وثلاثمائة وخمسين
  static #within(text: Text, found: Match): Match {
    if (new Context(text, found.span).before() === "غضون") {
      found.span = { begin: found.span.begin, end: found.numbers[1].span.end };
    }
    return found;
  }
}

// 500$ مليون, 26.5$ مليون دولار, $5 مليون دولار, 600 $ مليون دولار: an amount with its sign before its scale, which
// reads خمسمائة مليون دولار; the currency written again after the scale goes with it. Also a sign after the scale, before
// an amount it isn't the currency of: 192 مليون $ 2015 دولار
class SignScalePattern extends Pattern {
  constructor() {
    super(Kind.MONEY);
  }

  match(text: Text, position: number): Match | undefined {
    if (!isClearBefore(text, position, ".,")) {
      return undefined;
    }
    const first = position < text.length && contains(CURRENCY_SIGNS, text[position]); // $5 مليون
    for (const number of numbersAt(
      text,
      position + (first ? 1 : 0),
      NOTATION.groupSeparators,
      NOTATION.decimalSeparators,
    )) {
      const scaled = skipSpace(text, number.span.end);
      for (const scale of keysAt(text, scaled, NOTATION.scales)) {
        const after = skipSpace(text, scaled + scale.length);
        if (!first && after < text.length && contains(CURRENCY_SIGNS, text[after]) && isClearAfter(text, after + 1)) {
          return match({
            kind: Kind.MONEY,
            span: { begin: position, end: after + 1 },
            numbers: [number],
            unit: text[after],
            scale,
          });
        }
      }
      let sign = first ? position : number.span.end;
      if (!first && sign + 1 < text.length && text[sign] === " " && contains(CURRENCY_SIGNS, text[sign + 1])) {
        sign++; // 600 $ مليون
      }
      const space = first ? number.span.end : sign + 1;
      if (space >= text.length || !contains(CURRENCY_SIGNS, text[sign]) || text[space] !== " ") {
        continue;
      }
      for (const scale of keysAt(text, space + 1, NOTATION.scales)) {
        let end = space + 1 + scale.length;
        if (!isClearAfter(text, end)) {
          continue;
        }
        const noun = CURRENCIES[text[sign]];
        // Not past the end of the text: 500$ مليون
        for (const word of keysAt(text, Math.min(end + 1, text.length), NOTATION.currencies)) {
          if (text[end] === " " && isClearAfter(text, end + 1 + word.length) && CURRENCIES[word].one === noun.one) {
            end += 1 + word.length;
            break;
          }
        }
        return match({ kind: Kind.MONEY, span: { begin: position, end }, numbers: [number], unit: text[sign], scale });
      }
    }
    return undefined;
  }
}

// MHC-II: a Roman numeral after a hyphen, the model number of a capitalized Latin name, read as a cardinal (see
// readRoman); not one inside a longer code (DSM-IV-TR)
class ModelNumeralPattern extends Pattern {
  constructor() {
    super(Kind.ROMAN);
  }

  match(text: Text, position: number): Match | undefined {
    if (
      position < 3 ||
      text[position - 1] !== "-" ||
      !isLatin(text[position - 2]) ||
      !isUpper(text[position - 2]) ||
      !isUpper(text[position - 3])
    ) {
      return undefined;
    }
    let end = position;
    while (end < text.length && contains("IVX", text[end])) {
      end++;
    }
    const n = romanValue(str(text.slice(position, end)));
    if (end === position || n === undefined || !isClearAfter(text, end, "-")) {
      return undefined;
    }
    return match({
      kind: Kind.ROMAN,
      span: { begin: position, end },
      numbers: [numeral({ span: { begin: position, end }, integer: toDigits(n) })],
      separator: "-",
    });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Arabic extends PatternLanguage {
  constructor() {
    super({ characters: CHARACTERS, terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    const patterns: Pattern[] = [new ReversedDecimalPattern(), new DatePattern(DATE_FORMAT), new SlashDatePattern()];
    for (const format of PHONE_FORMATS) {
      patterns.push(new PhonePattern(format));
      this.addPattern(new PhonePattern(format));
    }
    patterns.push(
      new GroupedRangePattern(),
      new RangeStartPattern(),
      new SpacedFractionPattern(),
      new SignScalePattern(),
      new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT),
      new RomanPattern(),
      ...genericPatterns(NOTATION),
    );
    this.addPattern(new ReversedDecimalPattern());
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new SecondsPattern());
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new SlashDatePattern());
    this.addPattern(new IsbnPattern());
    this.addPattern(new GroupedRangePattern()); // Before RangeStartPattern takes 000-2 of 1 000-2 000
    this.addPattern(new RangeStartPattern());
    this.addPattern(new SpacedFractionPattern());
    this.addPattern(new SignScalePattern());
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new RomanPattern());
    this.addPattern(new ModelNumeralPattern());
    for (const pattern of patterns) {
      this.addPattern(new GluedPattern(pattern));
    }
    this.addPattern(new TouchingNumberPattern());
    this.addPattern(new SpacedRangePattern());
    this.addPattern(new VariableMinusPattern());
    this.addPattern(new OpenRangePattern());
  }

  protected override readNumber(number: Numeral, match: Match): string {
    const ranked = this.#ranked(number, match);
    if (ranked !== undefined) {
      return ranked;
    }
    // A year in the genitive, as after the عام it stands for: قطر 2022, ألفين واثنين وعشرين; but not a year cited
    // alone in brackets (Anderson (1978)) or set apart from its month by a comma (12 أكتوبر، 2021), which the corpus and
    // its blind readers keep in the nominative
    const words = this.#spoken(number, match);
    if (match.kind === Kind.NUMBER && (match.text.endsWith("-") || match.text.endsWith("–"))) {
      return `من ${genitive(words)} إلى`; // OpenRangePattern
    }
    const head = str(match.context.head()).replace(/ +$/, "");
    const cited =
      (head.endsWith("(") && match.context.tail()[0] === ")") ||
      ((head.endsWith(",") || head.endsWith("،")) && isMonth(match.context.before()));
    // A vote's first number, too, its hyphen read already: صوت البرلمان 22-15, اثنين وعشرين مقابل
    const vote = str(match.context.tail()).startsWith(this.joiners().score) && votes(match.context, 1);
    return this.#cased(
      match.kind === Kind.NUMBER && ((isYear(number) && !cited) || vote) ? genitive(words) : words,
      match,
    );
  }

  protected override readPlain(match: Match): string | undefined {
    // Apart from a word it touches (الثلاثاء04), but not from a prefix (و2022)
    const head = match.context.head();
    const tail = match.context.tail();
    const proclitic = PROCLITICS.includes(match.context.before());
    const before = head.length > 0 && isArabicLetter(head[head.length - 1]) && !proclitic;
    const after = tail.length > 0 && isArabicLetter(tail[0]);
    return (before ? " " : "") + this.readNumber(match.numbers[0], match) + (after ? " " : "");
  }

  protected override readCode(match: Match): string {
    // 2nd, 21st, 5th: an English ordinal, as written
    return /^[0-9]+(?:st|nd|rd|th)$/.test(match.text) ? match.text : super.readCode(match);
  }

  protected override readCodeDigits(text: string): string {
    const n = codeValue(text, 4);
    return n !== undefined ? cardinal(n) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    const numbers = match.numbers;
    if (match.separator === "ر") {
      // 8ر1: 1.8; 00ر20 after سا, or with 00, is a time: 20:00
      const fraction = numbers[0].integer;
      const time =
        fraction.length === 2 &&
        value(numbers[1]) <= 24n &&
        value(numbers[0]) <= 59n &&
        (fraction === "00" || CLOCK_WORDS.has(match.context.before()));
      return numbers[1].integer + (time ? ":" : ".") + fraction;
    }
    // 15/5/2024: الخامس عشر من مايو عام ألفين وأربعة وعشرين
    const first = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 2 && match.separator === "/") {
      // 23/09, without a year (see DatePattern)
      return `${day(first)} ${MONTHS[Number(month) - 1]}`;
    }
    if (numbers.length < 3 || first < 1n || first > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    // 20/7/1400 هـ: العشرين من رجب عام ألف وأربعمائة للهجرة
    const hijri = match.suffix === "هـ" || match.suffix === "ه";
    const words = `${day(first)} ${(hijri ? HIJRI_MONTHS : MONTHS)[Number(month) - 1]}`;
    if (numbers.length === 4) {
      // 21/11-18/12: الحادي والعشرين من نوفمبر إلى الثامن عشر من ديسمبر
      return words + this.joiners().range + `${day(value(numbers[2]))} ${MONTHS[Number(value(numbers[3])) - 1]}`;
    }
    // 6/1/2008م: ... عام ألفين وثمانية ميلادي
    const era = match.suffix === "" ? "" : hijri ? " للهجرة" : ` ${ERAS.get(match.suffix)}`;
    return `${words} عام ${genitive(cardinal(value(numbers[2])))}${era}`;
  }

  protected override readDecade(match: Match): string | undefined {
    // 1950s: الخمسينيات; 1780s: ثمانينيات القرن الثامن عشر; 1800s: القرن التاسع عشر, a century, as in أواخر 1800s
    const number = match.numbers[0];
    const n = value(number);
    if (number.integer.length === 4 && n % 100n === 0n && n < 2000n) {
      return `القرن ${ordinal(Number(n / 100n) + 1, false, true)}`;
    }
    // The ordinals reach the ninety-ninth century: 9920s stays as written
    if (number.integer.length !== 4 || n % 10n !== 0n || n % 100n < 20n || n / 100n + 1n > 99n) {
      return undefined;
    }
    const decade = DECADES[Number((n % 100n) / 10n)];
    const conjunction = match.suffix.endsWith("و") ? " و" : ""; // 1830sو 1840s
    return (
      (n / 100n === 19n ? `ال${decade}` : `${decade} القرن ${ordinal(Number(n / 100n) + 1, false, true)}`) + conjunction
    );
  }

  protected override readRoman(match: Match): string | undefined {
    // Amenhotep III, MHC II, يأمر XIII: a masculine ordinal; not I, V or X alone, unless after a Latin name and before
    // Arabic (Henry I ملك), nor a numeral with L, C, D or M, which are mostly abbreviations (XLI, CD)
    const n = value(match.numbers[0]);
    if (match.separator === "-") {
      return cardinal(n); // See ModelNumeralPattern
    }
    const head = str(match.context.head()).replace(/ +$/, "");
    const name = head.lastIndexOf(" ") + 1;
    const after = match.context.after();
    const regnal =
      head.length > name + 1 && isLatin(head[name]) && isUpper(head[name]) && after !== "" && isArabicLetter(after[0]);
    // العامل V, العاملين V وVI: a numbered factor, also when a single letter
    const context = match.context;
    const factor =
      FACTOR_WORDS.has(context.before()) || (context.before() === "و" && FACTOR_WORDS.has(context.before(3)));
    if ((match.text.length < 2 && !regnal && !factor) || /[^IVX]/.test(match.text) || n > 99n) {
      return undefined;
    }
    return ordinal(Number(n), false, false);
  }

  protected override readPhone(match: Match): string | undefined {
    const before = match.context.before();
    if (before.endsWith("isbn") || before.endsWith("ردمك")) {
      return match.numbers.map((group) => digits(group.integer)).join(" شرطة "); // See IsbnPattern
    }
    return digits(match.numbers.map((group) => group.integer).join(""));
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    if (match.numbers.length === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    if (SCORE_WORDS.has(match.context.before())) {
      return cardinal(a) + this.joiners().score + cardinal(b); // بنتيجة 3/1: ثلاثة مقابل واحد
    }
    if (
      match.numbers.length === 2 &&
      DAY_WORDS.has(match.context.before()) &&
      a >= 1n &&
      a <= 31n &&
      b >= 1n &&
      b <= 12n
    ) {
      return `${day(a)} ${MONTHS[Number(b) - 1]}`; // يوم 14/6: الرابع عشر من يونيو
    }
    // A volume and page in brackets after a book's title in its own: (الأعلام) (1/125), الجزء الأول صفحة مائة وخمسة
    // وعشرون
    const head = str(match.context.head()).replace(/ +$/, "");
    if (
      match.numbers.length === 2 &&
      head.endsWith("(") &&
      match.context.tail()[0] === ")" &&
      a >= 1n &&
      a <= 99n &&
      head.slice(0, -1).replace(/ +$/, "").endsWith(")")
    ) {
      return `الجزء ${ordinal(Number(a), false, false)} صفحة ${cardinal(b)}`;
    }
    const named = namedFraction(FRACTIONS, match);
    if (named !== undefined) {
      return named;
    }
    // Seasons and fiscal years: 2021/2022, 2022/2021, 1445/1446 read as two years, joined by و (ألفين وواحد وعشرين
    // وألفين واثنين وعشرين); 2005/06 with its short year after a space
    const count = match.numbers.length;
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const year = first.length === 4 && isYearValue(a, 1300n, 2099n);
    if (year && second.length === 4 && (b === a + 1n || a === b + 1n)) {
      return this.#cased(genitive(`${cardinal(a)} و${cardinal(b)}`), match);
    }
    if (year && second.length === 2 && b === (a + 1n) % 100n) {
      return this.#cased(`${cardinal(a)} ${cardinal(b)}`, match);
    }
    if (count === 2 && scores(match.numbers[0], match.numbers[1], match)) {
      return cardinal(a) + this.joiners().score + cardinal(b); // In a text of sport: (75/70)
    }
    // Any other two numbers, as a ratio: القانون 665/97, ستمائة وخمسة وستون على سبعة وتسعين; a long one digit by digit,
    // as a phone number or a code: 780141/09
    if (count === 2) {
      const code = first.length >= 6 || second.length >= 6;
      return code
        ? `${digits(first)} على ${digits(second)}`
        : `${this.#cased(cardinal(a), match)} على ${genitive(cardinal(b))}`;
    }
    return undefined;
  }

  protected override readTime(match: Match): string | undefined {
    // 1:30:45: hours, minutes and seconds, as a time with primes reads them
    if (match.numbers.length === 3) {
      return this.readPrimes({ ...match, unit: "h" });
    }
    if (!fitsClock(match)) {
      return undefined;
    }
    // الساعة الرابعة عشرة والنصف, الساعة التاسعة وخمس دقائق; 11.30 only after الساعة; الساعة الـ17:05, after its
    // article: الساعة السابعة عشرة
    const article = match.context.before() === "ال";
    const afterClock = CLOCK_WORDS.has(match.context.before(article ? 2 : 1));
    if (match.separator === "." && !afterClock) {
      return undefined;
    }
    const minutes = match.numbers.length === 2 ? value(match.numbers[1]) : 0n;
    const words = clock(value(match.numbers[0]), minutes);
    return afterClock ? words.slice(article ? 2 : 0) : `الساعة ${words}`;
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    // $5: خمسة دولارات; $5.50: خمسة دولارات وخمسون سنتا; 3 مليون دولار: ثلاثة ملايين دولار
    const noun = CURRENCIES[match.unit];
    if (match.scale !== "") {
      return `${this.#cased(this.#scaled(number, match), match, true)} ${noun.one}`;
    }
    if (number.fraction.length === 2 && (noun.one === DOLLAR.one || noun.one === EURO.one)) {
      const whole = value(number);
      const cents = parseValue(number.fraction) ?? 0n;
      let words = whole ? measured(whole, noun) : "";
      if (cents) {
        words += (whole ? " و" : "") + measured(cents, CENT);
      }
      return this.#cased(words === "" ? measured(0n, noun) : words, match);
    }
    return this.#cased(this.#amount(number, match, noun), match);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return this.#cased(this.#scaled(number, match), match);
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    // The word a % is written onto stays after it: 40 %من, أربعون في المائة من
    const suffix = match.suffix === "" ? "" : ` ${match.suffix}`;
    return this.#cased(`${this.#spoken(number, match)} في المائة`, match) + suffix;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    const unit = match.unit;
    // 1445 هـ: ألف وأربعمائة وخمسة وأربعين هجري; 2022م, عام 614م and 494م are years, 100 م and 400م lengths
    const glued = !match.text.includes(" ");
    const year =
      !number.grouped &&
      number.fraction === "" &&
      ((number.integer.length === 4 && isYearValue(value(number), 1000n, 2100n)) ||
        (glued && number.integer.length === 3 && value(number) % 10n !== 0n) ||
        YEAR_WORDS.has(match.context.before()));
    if (unit.startsWith("ق.") && number.integer.length < 3) {
      return undefined; // Not the minutes ق. also shortens: 10ق.
    }
    const era = ERAS.get(unit);
    if (era !== undefined && (unit !== "م" || year)) {
      // ميلادي, هجري, also after سنة (سنة 1917 م, ميلادي), as the corpus and its blind readers have it
      return this.#cased(`${genitive(this.#spoken(number, match))} ${era}`, match);
    }
    return this.#cased(this.#amount(number, match, UNITS[unit]), match);
  }

  protected override readJoiner(match: Match): string | undefined {
    // كوفيد -19: the number of a name, not a minus; after another noun a dash as written (سعر -6, مير -184), but a minus
    // after a preposition (إلى -1)
    const before = match.context.before();
    if (match.kind === Kind.SIGN && CODE_NAMES.has(before)) {
      return "";
    }
    if (match.kind === Kind.DIFFERENCE) {
      // 7 − 3: a subtraction, ناقص; سالب is the sign of one number
      const joiner = super.readJoiner(match);
      return joiner === "-" ? joiner : " ناقص ";
    }
    if (match.kind === Kind.SIGN && VARIABLES.has(before)) {
      // ص-1, (2 ص -1): a variable minus a number
      return `${match.context.head().at(-1) === " " ? "" : " "}ناقص `;
    }
    if (
      match.kind === Kind.SIGN &&
      before !== "" &&
      isArabicLetter(before[before.length - 1]) &&
      !isGovernor(before) &&
      !PARTICLES.has(before) &&
      before !== "و" &&
      before !== "أي" &&
      before !== "ال" && // خط ال -100
      !measuredAfter(match.context.tail())
    ) {
      return undefined;
    }
    if (isModelCode(match)) {
      return undefined; // Boeing 737-800
    }
    // 0- 3 is a score only, read by its hyphen; RangeStartPattern reads other ranges typed so (10- 20)
    if (match.kind === Kind.RANGE && match.text === "- ") {
      return scores(match.numbers[0], match.numbers[1], match) ? this.joiners().score : undefined;
    }
    if (match.kind === Kind.RANGE && match.span.begin === match.numbers[0].span.begin) {
      return this.#rangeStart(match);
    }
    if (match.kind === Kind.RANGE && match.span.end === match.numbers[1].span.end) {
      // 2003-07 (SeasonPattern)
      return (
        this.readRange(match.numbers[0], match.numbers[1], match) + genitive(this.readNumber(match.numbers[1], match))
      );
    }
    return super.readJoiner(match);
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // بين 2012-2016: بين ألفين واثني عشر وألفين وستة عشر
    const between = match.context.before(2);
    if (BETWEEN_WORDS.has(between.startsWith("و") ? between.slice(1) : between)) {
      return " و";
    }
    return scores(from, to, match) ? this.joiners().score : this.joiners().range;
  }

  // A range from its first number (see RangeStartPattern): من ألف وتسعمائة وخمسة عشر إلى; 25-28 أكتوبر, من الخامس
  // والعشرين إلى; 2005-06, من ألفين وخمسة إلى ألفين وستة
  #rangeStart(match: Match): string {
    const from = match.numbers[0];
    const to = match.numbers[1];
    if (match.context.before() === "غضون") {
      // See RangeStartPattern.#within
      return `ما بين ${genitive(this.readNumber(from, match))} و${genitive(this.readNumber(to, match))}`;
    }
    let words = `من ${genitive(this.readNumber(from, match))}${this.joiners().range}`;
    const after = firstWords(match.context.tail(), 2);
    if (match.span.end === to.span.end && to.integer.length > 2) {
      words += genitive(this.readNumber(to, match)); // 1 000-2 000 (GroupedRangePattern)
    } else if (match.span.end === to.span.end) {
      const first = value(from);
      const second = first - (first % 100n) + value(to);
      words += genitive(cardinal(second > first ? second : second + 100n)); // 1999-00: into the next century
    } else if (
      after.length > 1 &&
      from.integer.length <= 2 &&
      value(from) >= 1n &&
      value(from) <= 31n &&
      isMonth(str(after[1]))
    ) {
      words = `من ${ordinal(Number(value(from)), false, true)}${this.joiners().range}`;
    }
    // Not after من itself, a word of about (بنحو 30-40, بنحو ثلاثين إلى أربعين) or of a time (عام 1940-1941), nor
    // after a noun من or إلى already leads to: من موسم 2023-2024, من موسم ألفين وثلاثة وعشرين إلى
    const before = match.context.before();
    const previous = match.context.before(2);
    const led =
      before === "من" ||
      ABOUT_WORDS.has(before) ||
      RANGE_WORDS.has(before) ||
      previous === "من" ||
      previous === "إلى" ||
      previous === "الى";
    return led ? words.slice(3) : words;
  }

  // A number as said in the nominative: 3.5: ثلاثة فاصلة خمسة; 3.25: ثلاثة فاصلة خمسة وعشرون; 3.05 digit by digit
  #spoken(number: Numeral, match: Match): string {
    if (number.fraction !== "") {
      const fraction = number.fraction;
      const head = number.integer === "" ? ONES[0] : cardinal(value(number));
      const whole = fraction.length <= 3 && fraction[0] !== "0";
      return `${head} فاصلة ` + (whole ? cardinal(parseValue(fraction) ?? 0n) : digits(fraction));
    }
    // A long number is a code, unless it is an amount: 1234567 دولار; and so is a phone number (فاكس 5661894)
    const n = parseValue(number.integer);
    const counts =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    const phone = number.integer.length >= 5 && !number.grouped && PHONE_WORDS.has(match.context.before());
    if (n === undefined || phone || (isSpokenDigits(number, 8) && !(counts && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    // 7 ساعات: سبع ساعات; 15 نقطة: خمس عشرة نقطة; 1716 حالة: ألف وسبعمائة وست عشرة حالة; not a year, nor a
    // number a bracket parts from the noun (رقم 1306 (حالتان)
    const tail = match.context.tail();
    const next = tail.findIndex((c) => c !== " ");
    const noun = next !== -1 && isArabicLetter(tail[next]);
    const head = match.context.head();
    const bracketed = str(head).replace(/ +$/, "").endsWith("(") && tail[0] === ")";
    return cardinal(
      n,
      match.kind === Kind.NUMBER &&
        n >= 3n &&
        !isYear(number) &&
        ((noun && countsFeminine(match.context.after())) || (bracketed && countsPlaces(head))),
    );
  }

  // An amount with its noun: خمسة كيلومترات, كيلومتر واحد, اثنان فاصلة خمسة كيلومتر
  #amount(number: Numeral, match: Match, noun: Noun): string {
    const n = parseValue(number.integer);
    if (number.fraction !== "" || n === undefined) {
      return `${this.#spoken(number, match)} ${noun.one}`;
    }
    return measured(n, noun);
  }

  // An amount with its scale: ثلاثة ملايين, مليونان, اثنان فاصلة خمسة مليار. A single group after a dot is a decimal
  // there (730.231 مليون), unless it is 000 (5.000 مليار).
  #scaled(number: Numeral, match: Match): string {
    const noun = SCALES[match.scale];
    const written = [...match.text]
      .slice(number.span.begin - match.span.begin, number.span.end - match.span.begin)
      .join("");
    const dot = written.indexOf(".");
    let decimal = number;
    if (
      number.grouped &&
      dot !== -1 &&
      !written.slice(dot + 1).includes(".") &&
      !written.slice(dot + 1).includes(",") &&
      !written.endsWith("000")
    ) {
      decimal = numeral({
        span: { begin: 0, end: 0 },
        integer: written.slice(0, dot),
        fraction: written.slice(dot + 1),
      });
    }
    const n = parseValue(decimal.integer);
    if (decimal.fraction !== "" || n === undefined) {
      return `${this.#spoken(decimal, match)} ${noun.one}`;
    }
    return counted(n, noun);
  }

  // A number after a noun it ranks, as an ordinal: الذكرى 61, الجولة الـ3, القرن 21; or after الساعة, as an hour:
  // الساعة 2, الساعة 1153 (11:53); undefined for any other number
  #ranked(number: Numeral, match: Match): string | undefined {
    const context = match.context;
    const before = context.before();
    const head = context.head();
    const article = before === "ال" || before === "الـ";
    let noun = article ? context.before(2) : before;
    if (noun.startsWith("لل")) {
      noun = `ال${noun.slice(2)}`; // للقناة 12: القناة
    }
    if (noun.startsWith("وال") || noun.startsWith("فال") || noun.startsWith("بال")) {
      noun = noun.slice(1); // بالموسم 2: الموسم
    }
    const n = parseValue(number.integer);
    if (match.kind !== Kind.NUMBER || number.fraction !== "" || n === undefined) {
      return undefined;
    }
    const mark = listMark(n, context);
    if (mark !== undefined) {
      return mark;
    }
    const dayOfMonth = !article && number.integer.length <= 2 && n >= 1n && n <= 31n;
    if (dayOfMonth && isMonth(context.after()) && !cardinalDay(context)) {
      return day(n);
    }
    // A day after its weekday, with no noun after it to count: يومه الأربعاء 3, الثالث
    const next = context.after();
    if (dayOfMonth && WEEKDAYS.has(before) && (next === "" || !isAlnum([...next][0]))) {
      return ordinal(Number(n), false, true);
    }
    // A day with its من written: يوم 12 من نوفمبر, الاحد 29 من الشهر, 27 من نفس الشهر
    const of = context.after(2);
    if (
      dayOfMonth &&
      context.after() === "من" &&
      (isMonth(of) || of === "الشهر" || (of === "نفس" && context.after(3) === "الشهر"))
    ) {
      return ordinal(Number(n), false, true);
    }
    // The article written before it: الـ21 -> الـحادية والعشرين
    const bare = (words: string): string => (article ? words.slice(2) : words);
    if (CLOCK_WORDS.has(noun)) {
      if (number.integer.length <= 2 && n <= 24n) {
        return bare(HOURS[Number(n)]);
      }
      if (number.integer.length === 4 && !number.grouped && n / 100n <= 23n && n % 100n <= 59n) {
        return clock(n / 100n, n % 100n);
      }
      return undefined;
    }
    if (n > 99n || number.integer[0] === "0") {
      return undefined;
    }
    if (Arabic.#listed(context)) {
      return ordinal(Number(n), true, true);
    }
    // After a noun it ranks: الذكرى 61, الجولة الـ3; any other noun may count it (الدول الـ6)
    const glued = head.length > 0 && isArabicLetter(head[head.length - 1]);
    const nominative = NOMINATIVE_RANKED_NOUNS.has(noun);
    const feminine = FEMININE_RANKED_NOUNS.has(noun) || nominative;
    const ranks = RANKED_NOUNS.has(noun) || feminine;
    if (ranks && (!article || glued || before === "ال")) {
      // Also after a spaced article: الدورة ال 14
      return bare(ordinal(Number(n), feminine, !nominative));
    }
    // After its article with no noun after it to count, a rank too: الموافق الـ 27 من, الاجتماع الـ٢٤, in the feminine
    // after a feminine noun (المرتبة الـ 94); a day before its month (الـ24 أفريل); but not after a plural it counts
    // (الأعضاء الـ13, السنوات الـ 15), the round of دور الـ16, nor a percent (الـ 10 في المائة)
    const stem = noun.startsWith("ال") ? noun.slice(2) : noun;
    const plural =
      stem.endsWith("ات") ||
      stem.endsWith("ين") ||
      stem.endsWith("ون") ||
      NOUNS.some((counted) => counted.few === stem);
    if (!article || !glued || plural || noun === "دور" || context.after(2) === "المائة") {
      return undefined;
    }
    if (isMonth(next)) {
      return bare(day(n));
    }
    const counted = next !== "" && isArabicLetter(next[0]) && !next.startsWith("ل") && !PARTICLES.has(next);
    return counted ? undefined : bare(ordinal(Number(n), feminine || noun.endsWith("ة"), !nominative));
  }

  // A number in a list of them after a plural it numbers, as a feminine ordinal: الأهداف 4 و5 و14, الرابعة والخامسة
  // والرابعة عشرة
  static #listed(context: Context): boolean {
    const isNumber = (word: string): boolean => /^و?[0-9]+$/.test(word);
    let words: string[] = [];
    let i = 0;
    let numbers = 0;
    wordsUntil(
      context.head(),
      (window) => {
        words = window.map((word) => str(word));
        i = words.length;
        numbers = 0;
        if (i > 0 && words[i - 1] === "و") {
          i--; // و5: the و written onto it
        }
        for (; i > 0 && isNumber(words[i - 1]); i--) {
          numbers++;
        }
        return i > 0;
      },
      true,
    );
    // The numbers after it are read first, so the next one may be its ordinal already: 4 والخامسة
    const after = context.after();
    const more =
      after.length > 1 &&
      after.startsWith("و") &&
      (isDigit(after[1]) || (FEMININE_ORDINALS as readonly string[]).includes(after.slice(1)));
    if (i === 0 || (numbers === 0 && !more)) {
      return false;
    }
    const noun = words[i - 1];
    return LISTED_PLURALS.has(noun.startsWith("وال") ? noun.slice(1) : noun);
  }

  // A reading in the case the words around it give it: the genitive after a preposition (في ألفين) or a noun in the
  // construct (لمدة تسعين), also for the second number of بين 5 و11; the construct state before a noun (ثلاثة عشر ألف
  // شخص), or when counting says so (51 مليون ريال); and the article of a prefix: الـ25 -> الـخمسة والعشرين
  #cased(words: string, match: Match, counting = false): string {
    const context = match.context;
    const before = context.before();
    const after = context.after();
    const previous = context.before(2);
    const second = before === "و" && previous !== "" && isDigit(previous[0]) && isGovernor(context.before(3));
    const article = before === "ال" || before === "الـ"; // خلال الـ24 ساعة: خلال الأربع والعشرين ساعة
    // A decimal stays nominative after a noun, as the corpus and its blind readers have it: نسبة اثنان فاصلة تسعة
    const decimal =
      words.includes(" فاصلة ") &&
      (before === "نسبة" || before === "ونسبة" || before === "مقابل" || CONSTRUCT_NOUNS.has(before));
    if (
      (isGovernor(article ? previous : before) ||
        second ||
        (match.kind === Kind.NUMBER && CONSTRUCT_NOUNS.has(before))) &&
      !decimal
    ) {
      words = genitive(words);
    }
    const noun =
      after !== "" &&
      isArabicLetter(after[0]) &&
      !after.startsWith("و") &&
      !after.startsWith("ال") &&
      !PARTICLES.has(after) &&
      !YEAR_WORDS.has(before);
    if (counting || noun) {
      words = construct(words);
    }
    const definite =
      PROCLITICS.includes(before) &&
      (before.endsWith("ال") || before.endsWith("الـ") || before.endsWith("لل") || before.endsWith("للـ"));
    if (!definite) {
      return words;
    }
    const out: string[] = [];
    for (const word of split(words, " ")) {
      // The و of واحد is its root, not and: الكيلومتر الواحد
      const one = out.length > 0 && (word === "واحد" || word === "واحدة");
      const conjunction = out.length > 0 && !one && word.startsWith("و") && !word.startsWith("وال");
      out.push(conjunction ? `وال${word.slice(1)}` : one ? `ال${word}` : word);
    }
    return join(out);
  }
}

let instance: Arabic | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Arabic());
}
