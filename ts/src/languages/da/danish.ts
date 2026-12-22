import { SLASH_DATE_FORMAT } from "../../numbers/formats.ts";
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
import { Kind, match as matchOf, type Match, type Numeral } from "../../numbers/match.ts";
import {
  bareWord,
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
import { digitsEnd, isClearAfter, isClearBefore, isDigitAfter, isSentenceEnd, join } from "../../text/scan.ts";
import { contains, str, textOf, toLower, type Text } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isSpace, isUpper, toUpper } from "../../text/unicode.ts";
import type { Forms } from "../grammar.ts";
import { PatternLanguage, type LanguageHandle } from "../language.ts";
import {
  ABOUT,
  CURRENCIES,
  DATE_FORMAT,
  DOTTED_DATE_FORMAT,
  DATE_WORDS,
  DAY_WORDS,
  DECADE_FORMAT,
  DECADE_SUFFIXES,
  DECADES,
  FRACTIONS,
  JOINERS,
  MONTHS,
  NEUTER,
  NOTATION,
  ONES,
  ORDINAL_NOUNS,
  ORDINAL_ONES,
  ORDINAL_TENS,
  PHONE_FORMATS,
  ROMAN_CUES,
  ROMAN_SUFFIXES,
  SCALES,
  SPORT_WORDS,
  SYMBOLS,
  TENS,
  TERMS,
  UNITS,
} from "./constants.ts";

// ------------------------
// ----- Number words -----
// ------------------------

// "og" before the part below a hundred: to hundrede og femogtyve, to tusind og fire
// 30.100: tredive tusind et hundrede
function rest(r: bigint): string {
  return r === 0n ? "" : (r < 100n ? " og " : r === 100n ? " et " : " ") + cardinal(r);
}

// Dansk Sprognævn: the units before the vigesimal tens (enogtyve, nioghalvfems); et before hundrede and tusind
// with more after them (et hundrede og fem, et tusind og to), but a round hundrede or tusind is bare
function cardinal(n: bigint): string {
  if (n < 20n) {
    return ONES[Number(n)];
  }
  if (n < 100n) {
    return (n % 10n ? `${ONES[Number(n % 10n)]}og` : "") + TENS[Number(n / 10n)];
  }
  if (n < 1000n) {
    return (n === 100n ? "" : n < 200n ? "et " : `${cardinal(n / 100n)} `) + "hundrede" + rest(n % 100n);
  }
  if (n < 1000000n) {
    return (n === 1000n ? "" : n < 2000n ? "et " : `${cardinal(n / 1000n)} `) + "tusind" + rest(n % 1000n);
  }
  for (const [scale, one, many] of [
    [1000000000000000000n, "trillion", "trillioner"],
    [1000000000000000n, "billiard", "billiarder"],
    [1000000000000n, "billion", "billioner"],
    [1000000000n, "milliard", "milliarder"],
    [1000000n, "million", "millioner"],
  ] as const) {
    if (n >= scale) {
      const q = n / scale;
      return `${cardinal(q)} ${q === 1n ? one : many}` + rest(n % scale);
    }
  }
  return "";
}

// 1100-1999 in hundreds (nitten hundrede og femogfirs); later years read like cardinals (to tusind og fireogtyve)
function year(n: bigint): string {
  if (n >= 1100n && n <= 1999n) {
    return `${cardinal(n / 100n)} hundrede` + rest(n % 100n);
  }
  return cardinal(n);
}

// første, tredje, enogtyvende, tredivte, hundrede og første, tusinde
function ordinal(n: bigint): string {
  if (n < 20n) {
    return ORDINAL_ONES[Number(n)];
  }
  if (n < 100n) {
    return (n % 10n ? `${ONES[Number(n % 10n)]}og` : "") + ORDINAL_TENS[Number(n / 10n)];
  }
  const r = n % 100n;
  if (r) {
    return `${cardinal(n - r)} og ${ordinal(r)}`;
  }
  const words = cardinal(n);
  if (words.endsWith("tusind")) {
    return `${words}e`;
  }
  for (const scale of ["million", "milliard"]) {
    const at = words.lastIndexOf(scale);
    if (at !== -1 && words.indexOf(" ", at) === -1) {
      return `${words.slice(0, at)}${scale}te`;
    }
  }
  return words; // hundrede
}

// 80: firserne; 1990: nittenhalvfemserne; 2000: totusinderne; 2010: to tusind og tierne
function decade(n: bigint): string | undefined {
  if (n % 10n !== 0n) {
    return undefined;
  }
  if (n < 100n) {
    return DECADES[Number(n / 10n)];
  }
  if (n >= 1100n && n <= 1999n && n % 100n !== 0n) {
    return cardinal(n / 100n) + DECADES[Number((n % 100n) / 10n)];
  }
  if (n === 2000n) {
    return "totusinderne";
  }
  if (n > 2000n && n < 2100n) {
    return `to tusind og ${DECADES[Number((n % 100n) / 10n)]}`;
  }
  return undefined;
}

// A glued s: 1970s and 60s are decades (tresserne); Fox 10s, REMA 1000s, TV 2's a name's genitive (tis, tusinds,
// to's), with its apostrophe
function gluedS(n: bigint, text: Text): string {
  const round = (n >= 20n && n < 100n) || (n >= 1100n && n < 2100n && n % 100n !== 0n);
  const words = decade(n);
  const apostrophe = text.length >= 2 && !isDigit(text[text.length - 2]);
  return round && words !== undefined ? words : cardinal(n) + str(text.slice(text.length - (apostrophe ? 2 : 1)));
}

function digits(text: string): string {
  return join([...text].map((c) => ONES[c.charCodeAt(0) - 48]));
}

// 05 in a time or a phone number: nul fem
function padded(text: string): string {
  const n = parseValue(text) ?? 0n;
  return text.length === 2 && text[0] === "0" ? `nul ${cardinal(n)}` : cardinal(n);
}

// 43861448, 3529 9660: a phone number in pairs, syvogtyve otteoghalvtreds; 02 as nul to
function pairs(text: string): string {
  const words: string[] = [];
  for (let i = 0; i < text.length; i += 2) {
    words.push(padded(text.slice(i, i + 2)));
  }
  return join(words);
}

// A 1 next to a hyphen and another number in a text of sport: vandt 2-1, to-et
function inScore(match: Match): boolean {
  const head = match.context.head();
  const tail = match.context.tail();
  const left = head.length >= 2 && head[head.length - 1] === "-" && isDigit(head[head.length - 2]);
  const right = tail.length >= 2 && tail[0] === "-" && isDigit(tail[1]);
  return (left || right) && mentions(match.context, SPORT_WORDS);
}

// A word that counts an amount, which makes 2.50 or 3.20 a decimal: kr., kroner, meter, procent
function isAmountWord(word: string): boolean {
  const named = (table: Readonly<Record<string, Forms>>): boolean =>
    Object.entries(table).some(([key, forms]) => key === word || forms.one === word || forms.many === word);
  return named(UNITS) || named(SCALES) || Object.hasOwn(CURRENCIES, word) || word === "procent";
}

// The month a word starts with, lowercased: Juli-bevægelsen
function isMonth(word: string): boolean {
  const lower = toLower(word);
  return MONTHS.some((month) => lower.startsWith(month));
}

// The letters a text starts with
function lettersOf(text: Text): string {
  let end = 0;
  while (end < text.length && isAlpha(text[end])) {
    end++;
  }
  return str(text, 0, end);
}

// Saw II, Venøsund II, KZ VIII: a numeral of two letters or more right after a capitalized word, which neither
// starts the sentence (Men VI er) nor is written in capitals (GÅR VI) nor ends a full name (Robert Griffin III)
function afterTitle(match: Match): boolean {
  const numeral = lettersOf(textOf(match.text));
  const words = lastWords(match.context.head(), 2);
  if (numeral.length < 2 || /[^IVX]/u.test(numeral) || words.length < 2) {
    return false;
  }
  const name = words[words.length - 1];
  const before = words[words.length - 2];
  const capitals = name.length >= 3 && !name.some((c) => isLower(c));
  return (
    stripped(name).length === name.length &&
    isUpper(name[0]) &&
    !capitals &&
    stripped(before).length > 0 &&
    !isUpper(stripped(before)[0]) &&
    !contains(".!?:", before[before.length - 1])
  );
}

// The dot of kr. or mio. that also ends the sentence, which the amount took with it
function closingDot(match: Match): string {
  return match.text.endsWith(".") && isSentenceEnd(match.context.tail(), 0, true) ? "." : "";
}

// --------------------
// ----- Patterns -----
// --------------------

// 24.februar, 3.g'erne, 1.-pladsen, (d. 26.): an ordinal with its dot, followed by no space
class GluedOrdinalPattern extends Pattern {
  constructor() {
    super(Kind.ORDINAL);
  }

  match(text: Text, position: number): Match | undefined {
    const dot = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,-/") ||
      dot === position ||
      dot - position > 3 ||
      dot + 1 >= text.length ||
      text[dot] !== "."
    ) {
      return undefined;
    }
    const next = text[dot + 1];
    if (!isAlpha(next) && next !== "-" && next !== ")") {
      return undefined;
    }
    // 16.-delsfinalen: the hyphen goes, as the ordinal joins the noun
    // 16.-delsfinalen, 1.-pladsen: the hyphen goes, as the ordinal joins the noun
    const joined = next === "-" && dot + 2 < text.length && isAlpha(text[dot + 2]);
    return matchOf({
      kind: Kind.ORDINAL,
      span: { begin: position, end: dot + (joined ? 2 : 1) },
      numbers: [digitsAt(text, position)],
      suffix: joined ? ".-" : ".",
    });
  }
}

// 23/11-2014: a day and a month with a slash, then a hyphen before the year
class SlashDashDatePattern extends Pattern {
  constructor() {
    super(Kind.DATE);
  }

  match(text: Text, position: number): Match | undefined {
    const dayEnd = digitsEnd(text, position);
    if (
      !isClearBefore(text, position, ".,-/") ||
      dayEnd === position ||
      dayEnd > position + 2 ||
      dayEnd + 1 >= text.length ||
      text[dayEnd] !== "/"
    ) {
      return undefined;
    }
    const monthEnd = digitsEnd(text, dayEnd + 1);
    if (
      monthEnd === dayEnd + 1 ||
      monthEnd > dayEnd + 3 ||
      monthEnd + 1 >= text.length ||
      text[monthEnd] !== "-" ||
      digitsEnd(text, monthEnd + 1) !== monthEnd + 5 ||
      !isClearAfter(text, monthEnd + 5) ||
      isDigitAfter(text, monthEnd + 5, ".,/-")
    ) {
      return undefined;
    }
    return matchOf({
      kind: Kind.DATE,
      span: { begin: position, end: monthEnd + 5 },
      numbers: [digitsAt(text, position), digitsAt(text, dayEnd + 1), digitsAt(text, monthEnd + 1)],
      separator: "/",
    });
  }
}

// 06.07.16, 15.9.02, den 29.4., den 15.2 1989: a date with dots and a short year or none. A version (10.4.11) or a
// time (klokken 23.05.) is written so too, so the date needs a part with a leading zero or den before it.
class DottedDatePattern extends DatePattern {
  constructor() {
    super(DOTTED_DATE_FORMAT);
  }

  override match(text: Text, position: number): Match | undefined {
    const date = super.match(text, position);
    if (date === undefined) {
      return undefined;
    }
    const words = lastWords(text.slice(0, position), 1);
    const afterDen = words.length > 0 && toLower(str(words[words.length - 1])) === "den";
    const zero = date.numbers.some((n) => text[n.span.begin] === "0");
    const next = firstWords(text.slice(date.span.end), 1);
    const amount = next.length > 0 && isAmountWord(toLower(str(stripped(next[0])))); // den 2.5 meter
    if (date.numbers.length === 2 ? !afterDen || amount : !zero) {
      return undefined;
    }
    // den 29.4. blev: the dot closing the month goes with it, unless it ends the sentence
    const end = date.span.end;
    if (
      date.numbers.length === 2 &&
      end + 2 < text.length &&
      text[end] === "." &&
      text[end + 1] === " " &&
      isLower(text[end + 2])
    ) {
      date.span.end++;
    }
    return date;
  }
}

// 1990 94 var, fra 1814 31 af: a range of years whose dash was lost, a year and the higher end of its decade or
// century, as one number; not before an amount (i 2015 20 procent) or an ordinal (i 2014 25. år)
class SpacedYearRangePattern extends Pattern {
  constructor() {
    super(Kind.NUMBER);
  }

  match(text: Text, position: number): Match | undefined {
    const space = position + 4;
    const end = position + 7;
    if (
      !isClearBefore(text, position, ".,/-") ||
      digitsEnd(text, position) !== space ||
      end > text.length ||
      text[space] !== " " ||
      digitsEnd(text, space + 1) !== end
    ) {
      return undefined;
    }
    const from = parseValue(str(text, position, space)) ?? 0n;
    const to = parseValue(str(text, space + 1, end)) ?? 0n;
    const next = firstWords(text.slice(end), 1);
    if (
      from < 1000n ||
      from > 2099n ||
      to <= from % 100n ||
      !isClearAfter(text, end) ||
      (end < text.length && text[end] === ".") ||
      (next.length > 0 && isAmountWord(toLower(str(stripped(next[0])))))
    ) {
      return undefined;
    }
    return matchOf({
      kind: Kind.NUMBER,
      span: { begin: position, end },
      numbers: [digitsAt(text, position), digitsAt(text, space + 1)],
    });
  }
}

// ISBN 87-00-35610-7: the digits and hyphens after ISBN, said digit by digit
class IsbnPattern extends Pattern {
  constructor() {
    super(Kind.CODE);
  }

  match(text: Text, position: number): Match | undefined {
    const head = str(text, Math.max(0, position - 6), position); // "ISBN: " at most
    if (!head.endsWith("ISBN ") && !head.endsWith("ISBN: ")) {
      return undefined;
    }
    let end = position;
    let count = 0;
    for (; end < text.length && (isDigit(text[end]) || text[end] === "-"); end++) {
      count += isDigit(text[end]) ? 1 : 0;
    }
    end += end < text.length && text[end] === "X" ? 1 : 0; // A check digit of 10
    while (end > position && text[end - 1] === "-") {
      end--;
    }
    if (count < 10 || !isDigit(text[position]) || !isClearAfter(text, end)) {
      return undefined;
    }
    return matchOf({ kind: Kind.CODE, span: { begin: position, end } });
  }
}

// --------------------
// ----- Language -----
// --------------------

class Danish extends PatternLanguage {
  constructor() {
    super({ terms: TERMS, symbols: SYMBOLS }, NOTATION, JOINERS);
    this.addPattern(new IsbnPattern());
    this.addPattern(new SlashDashDatePattern());
    this.addPattern(new DatePattern(DATE_FORMAT));
    this.addPattern(new PrimePattern(NOTATION, primeFormat()));
    this.addPattern(new DatePattern(SLASH_DATE_FORMAT));
    this.addPattern(new DottedDatePattern());
    this.addPattern(new SpacedYearRangePattern());
    this.addPattern(new CoordinatePattern());
    for (const format of PHONE_FORMATS) {
      this.addPattern(new PhonePattern(format));
    }
    this.addPattern(new OrdinalRangePattern());
    this.addPattern(new DotOrdinalPattern(true, true));
    this.addPattern(new GluedOrdinalPattern());
    this.addPattern(new SuffixPattern(Kind.DECADE, DECADE_SUFFIXES, DECADE_FORMAT));
    this.addPattern(new RomanPattern(false, ROMAN_SUFFIXES));
  }

  protected override readNumber(number: Numeral, match: Match): string {
    // 35,345 siddepladser, $31,956: a comma before three digits after 10 or more groups thousands, the English way
    const fraction = number.fraction;
    if (
      fraction.length === 3 &&
      number.decimalMark === "," &&
      !number.grouped &&
      number.integer.length >= 2 &&
      number.integer.length <= 3 &&
      number.integer[0] !== "0" &&
      match.scale === ""
    ) {
      return cardinal(value(number) * 1000n + (parseValue(fraction) ?? 0n));
    }
    // 3,5: tre komma fem; 1,25: en komma femogtyve; 1,05 and longer decimals digit by digit
    if (number.fraction !== "") {
      const head = number.integer === "" ? "nul" : cardinal(value(number));
      const whole = fraction.length <= 2 && fraction[0] !== "0";
      return `${head} komma ` + (whole ? cardinal(parseValue(fraction) ?? 0n) : digits(fraction));
    }

    // A long number is a code, unless it is an amount: 18880 kr.
    const n = parseValue(number.integer);
    // 2007-08: the end of a range of years, after the range's joiner
    const before = lastWords(match.context.head(), 2);
    const yearEnd =
      number.integer.length === 2 &&
      before.length >= 2 &&
      str(before[before.length - 1]) === "til" &&
      before[before.length - 2].length === 4 &&
      digitsEnd(before[before.length - 2], 0) === 4;
    // klokken 00, kl. 07: an hour
    if (n !== undefined && (yearEnd || (number.integer.length <= 2 && match.context.before() === "klokken"))) {
      return cardinal(n);
    }
    const amount =
      match.kind === Kind.MONEY || match.kind === Kind.UNIT || match.kind === Kind.PERCENT || match.kind === Kind.SCALE;
    // 43861448: eight digits on their own are a phone number
    if (number.integer.length === 8 && !number.grouped && !amount) {
      return pairs(number.integer);
    }
    if (n === undefined || (isSpokenDigits(number, 5) && !(amount && number.integer[0] !== "0"))) {
      return digits(number.integer);
    }
    // i 1985: a year; 1500 kr.: an amount; klokken (cirka) 1630: a time
    if (number.integer.length === 4 && !number.grouped && !amount) {
      const previous = match.context.before();
      const clock = previous === "klokken" || (ABOUT.has(previous) && match.context.before(2) === "klokken");
      const hours = n / 100n;
      const minutes = n % 100n;
      if (clock && hours <= 24n && minutes <= 59n) {
        return cardinal(hours) + (minutes ? ` ${padded(number.integer.slice(2))}` : "");
      }
      // 1947-1950, 1997-98: a year in a range in two halves, nitten syvogfyrre til nitten halvtreds; the hyphen
      // reads til by now, but "fra 1870 til 1897" is written so and reads whole
      const yearDigits = (word: string, size: number) => word.length === size && digitsEnd(textOf(word), 0) === size;
      const next = match.context.after(2);
      const range =
        (match.context.after() === "til" && (yearDigits(next, 4) || yearDigits(next, 2)) && previous !== "fra") ||
        (previous === "til" && yearDigits(match.context.before(2), 4) && match.context.before(3) !== "fra");
      if (range && n >= 1100n && n <= 1999n && n % 100n >= 10n) {
        return `${cardinal(n / 100n)} ${cardinal(n % 100n)}`;
      }
      return year(n);
    }
    // et år, et kilo, to-et; en mand, en krone
    if (n === 1n) {
      const neuter =
        match.kind === Kind.UNIT
          ? NEUTER.has(UNITS[match.unit].one)
          : NEUTER.has(match.context.after()) || inScore(match);
      return neuter ? "et" : "en";
    }
    return cardinal(n);
  }

  protected override readCodeDigits(text: string): string {
    // DR1: DR et
    const n = codeValue(text, 4);
    return n === 1n ? "et" : n !== undefined ? cardinal(n) : digits(text);
  }

  protected override monthBeforeYear(month: number): string {
    return MONTHS[month - 1];
  }

  protected override readDate(match: Match): string | undefined {
    // 17.05.2024: syttende maj to tusind og fireogtyve
    const numbers = match.numbers;
    const day = value(numbers[0]);
    const month = value(numbers[1]);
    if (numbers.length === 4) {
      // 21/11-18/12: enogtyvende november til attende december
      return (
        `${ordinal(day)} ${MONTHS[Number(month) - 1]}` +
        this.joiners().range +
        `${ordinal(value(numbers[2]))} ${MONTHS[Number(value(numbers[3])) - 1]}`
      );
    }
    if (day < 1n || day > 31n || month < 1n || month > 12n) {
      return undefined;
    }
    const date = `${ordinal(day)} ${MONTHS[Number(month) - 1]}`;
    return numbers.length === 2 ? date : `${date} ${year(value(numbers[2]))}`;
  }

  protected override readPhone(match: Match): string | undefined {
    // 12 34 56 78: tolv fireogtredive seksoghalvtreds otteoghalvfjerds; 3529 9660 in pairs as well
    const words: string[] = [];
    for (const group of match.numbers) {
      words.push(pairs(group.integer));
    }
    return join(words);
  }

  protected override readPlain(match: Match): string | undefined {
    if (match.numbers.length === 2) {
      // 1990 94: nitten hundrede og halvfems til fireoghalvfems
      return year(value(match.numbers[0])) + this.joiners().range + cardinal(value(match.numbers[1]));
    }
    // 11-18. april: the start of a range of days is an ordinal too, before the range's joiner and the ordinal
    // (but "1. januar 2014 til 31. december" ends a date with a year, which is no day)
    const after = firstWords(match.context.tail(), 3);
    const first = match.numbers[0];
    const day = first.fraction === "" && first.integer.length <= 2 && value(first) >= 1n && value(first) <= 31n;
    if (
      day &&
      after.length >= 3 &&
      str(after[0]) === "til" &&
      !isDigit(after[1][0]) &&
      isMonth(str(stripped(after[2]))) &&
      stripped(after[2]).length >= 3
    ) {
      return ordinal(value(match.numbers[0]));
    }
    // tlf. 114: a short number to call, digit by digit
    const previous = match.context.before();
    const number = match.numbers[0];
    if (
      (previous === "telefon" || previous === "tlf") &&
      number.fraction === "" &&
      !number.grouped &&
      number.integer.length <= 4
    ) {
      return digits(number.integer);
    }
    // d. 18 november: a day without its dot
    const n = value(number);
    if (
      DAY_WORDS.has(previous) &&
      n >= 1n &&
      n <= 31n &&
      number.fraction === "" &&
      after.length > 0 &&
      isMonth(str(stripped(after[0]))) &&
      stripped(after[0]).length >= 3
    ) {
      return ordinal(n);
    }
    return this.readNumber(number, match);
  }

  protected override readFraction(match: Match): string | undefined {
    const [a, b] = fractionOf(match);
    const count = match.numbers.length;
    if (count === 3 && a >= b) {
      return undefined; // 1 5/3: the whole number and the fraction read apart
    }
    // den 17/5, fra 28/3, 12/12, JP 6/12: a day and a month; but 1/2 is a half after anything but den, and 24/7 all
    // the time
    const day = count === 2 && a >= 1n && a <= 31n && b >= 1n && b <= 12n;
    const previous = match.context.before();
    const named = namedFraction(FRACTIONS, match);
    if (day && (named !== undefined ? DAY_WORDS.has(previous) : DATE_WORDS.has(previous) || a >= b || b > 10n)) {
      return `${ordinal(a)} ${MONTHS[Number(b) - 1]}`;
    }
    if (named !== undefined) {
      return NEUTER.has(match.context.after()) && named === "en halv" ? "et halvt" : named; // et halvt år
    }

    // Seasons: 2023/24 as two years, 2014/2015 and 16/17 as a range
    const first = match.numbers[count - 2].integer;
    const second = match.numbers[count - 1].integer;
    const years =
      first.length === 4 &&
      isYearValue(a, 1900n, 2099n) &&
      ((second.length === 2 && b === (a + 1n) % 100n) || (second.length === 4 && b === a + 1n));
    if (years || (first.length === 2 && second.length === 2 && b === a + 1n)) {
      const range = first.length === second.length;
      return (
        (first.length === 2 ? cardinal(a) : year(a)) +
        (range ? " til " : " ") +
        (second.length === 2 ? cardinal(b) : year(b))
      );
    }

    // 1/3: en tredjedel, 2/3: to tredjedele; 24/7 and the like: fireogtyve skråstreg syv
    if (a < b && b >= 3n && b <= 10n) {
      return a === 1n ? `en ${ordinal(b)}del` : `${cardinal(a)} ${ordinal(b)}dele`;
    }
    // BYtrafik 4/1970: an issue and its year
    const yearAfter = second.length === 4 && isYearValue(b, 1100n, 2099n);
    return `${cardinal(a)} skråstreg ${yearAfter ? year(b) : cardinal(b)}`;
  }

  protected override readTime(match: Match): string | undefined {
    if (match.numbers.length === 3) {
      return undefined;
    }
    // 14.30 is a time, as a decimal has a comma, but not in an amount: 2.50 kr., 3.20 meter, $1.50
    if (match.numbers.length === 2) {
      const head = match.context.head();
      const currency = head.length > 0 && Object.hasOwn(CURRENCIES, head[head.length - 1]);
      if (
        !fitsClock(match) ||
        match.numbers[1].integer.length !== 2 ||
        (match.separator === "." && (currency || isAmountWord(match.context.after())))
      ) {
        return undefined;
      }
    }
    // klokken fjorten tredive, syv nul fem, tyve
    let words = cardinal(value(match.numbers[0]));
    if (match.numbers.length === 2 && value(match.numbers[1]) > 0n) {
      words += ` ${padded(match.numbers[1].integer)}`;
    }
    return words;
  }

  protected override readOrdinal(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const previous = match.context.before();
    const tail = match.context.tail();
    if (match.suffix === ".-") {
      return ordinal(n);
    }
    // Glued: 24.februar, 3.g'erne, 8.c, (d. 26.); but 20.-21. stays
    if (match.text.endsWith(".") && tail.length > 0 && !isSpace(tail[0]) && tail[0] !== "." && tail[0] !== ",") {
      if (tail[0] === "-") {
        return undefined;
      }
      if (tail[0] === ")") {
        return DAY_WORDS.has(previous) ? `${ordinal(n)}.` : undefined; // (d. 26.)
      }
      const word = lettersOf(tail);
      const grade = word.length === 1 && isLower(word); // 3.g, 8.c: a school year and its class
      return grade || isMonth(word) ? `${ordinal(n)} ` : undefined;
    }

    // 3. plads, 17. maj, 26. Juli-bevægelsen; but "i 2023. Han" ends a sentence; "fredag den 5." closes one with
    // an ordinal; Christian 8.: Christian den ottende
    const words = firstWords(tail, 1);
    const next = words.length === 0 ? [] : stripped(words[0]);
    const word = next.length > 0 && (isLower(next[0]) || ORDINAL_NOUNS.has(toLower(str(next))) || isMonth(str(next)));
    if (!word && (next.length > 0 || !DAY_WORDS.has(previous))) {
      return undefined;
    }
    // 2. kvartal: andet before a neuter noun
    if (n === 2n && NEUTER.has(toLower(str(next)))) {
      return "andet";
    }
    return (ROMAN_CUES.names.has(previous) ? "den " : "") + ordinal(n);
  }

  protected override readCompound(match: Match): string | undefined {
    // 45-årig: femogfyrreårig; 1-årig: etårig; 1800-tallet: attenhundredetallet; but 5G-net keeps its hyphen
    const number = match.numbers[0];
    if (number.fraction !== "") {
      return `${this.readNumber(number, match)}-${match.suffix}`;
    }
    const n = value(number);
    if (number.integer.length === 4 && match.suffix.startsWith("tal")) {
      return year(n).replaceAll(" ", "") + match.suffix;
    }
    // 1910-erne: nittentierne, as 1910'erne
    if (match.suffix === "erne" || match.suffix === "ernes") {
      const words = decade(n);
      if (words !== undefined) {
        return match.suffix === "ernes" ? `${words}s` : words;
      }
    }
    const words = n === 1n ? "et" : cardinal(n);
    return words + (isLower(match.suffix[0]) ? "" : "-") + match.suffix;
  }

  protected override readRoman(match: Match): string | undefined {
    const n = value(match.numbers[0]);
    const words = ordinal(n);
    const genitive = match.suffix === "" ? "" : "s"; // Christian IX's Palæ: Christian den Niendes Palæ
    const regnal = toUpper(words[0]) + words.slice(1) + genitive;
    // Frederik den IX: the article is written
    if (match.context.before() === "den" && ROMAN_CUES.names.has(match.context.before(2))) {
      return regnal;
    }
    // "Arvingerne II": a title's sequel, of I, V and X; but "Christian IV" is a king, and "X", "CV" letters
    const role = romanRole(match, ROMAN_CUES);
    const tail = match.context.tail();
    if (tail.length > 0 && tail[0] === '"' && n > 1n) {
      if (ROMAN_CUES.names.has(match.context.before())) {
        return `den ${regnal}`;
      }
      if (match.text.length >= 2 && /^[IVX]+$/.test(match.text)) {
        return cardinal(n);
      }
    }
    if (role === undefined) {
      return afterTitle(match) ? cardinal(n) + genitive : undefined;
    }
    switch (role) {
      case RomanRole.NAME: // Christian den Fjerde
        return `den ${regnal}`;
      case RomanRole.AFTER:
        return ordinal(n);
      default:
        return cardinal(n) + genitive; // kapitel fire
    }
  }

  protected override readMoney(number: Numeral, match: Match): string | undefined {
    return this.#money(number, match) + closingDot(match);
  }

  protected override readScale(number: Numeral, match: Match): string | undefined {
    return this.#scaled(number, match) + closingDot(match);
  }

  protected override readMixedFraction(match: Match): string | undefined {
    // 2 1/2 år: to og et halvt år
    const words = super.readMixedFraction(match);
    const half = this.joiners().half ?? "";
    if (words !== undefined && words.endsWith(half) && NEUTER.has(match.context.after())) {
      return `${words.slice(0, words.length - half.length)} og et halvt`;
    }
    return words;
  }

  protected override readCode(match: Match): string {
    const text = textOf(match.text);
    // ISBN 87-00-35610-7: otte syv nul nul ..., but not a code with letters (ISBN 4-6Halvlegy)
    if (match.context.before() === "isbn") {
      const written = text.filter((c) => c !== "-").join("");
      const ten = written.endsWith("X");
      const body = ten ? written.slice(0, -1) : written;
      if ([...body].every(isDigit)) {
        return digits(body) + (ten ? " X" : "");
      }
    }
    // 1-0-sejr, 2-1-sejren: a score before the noun it describes, with et for 1
    const first = digitsEnd(text, 0);
    const second =
      first > 0 && first <= 2 && first < text.length && text[first] === "-" ? digitsEnd(text, first + 1) : 0;
    const score =
      second > first + 1 &&
      second <= first + 3 &&
      second < text.length &&
      text[second] === "-" &&
      lettersOf(text.slice(second + 1)).length === text.length - second - 1 &&
      isLower(text[text.length - 1]);
    if (!score) {
      return super.readCode(match);
    }
    const goals = (digits: string): string => {
      const n = parseValue(digits) ?? 0n;
      return n === 1n ? "et" : cardinal(n);
    };
    return `${goals(str(text, 0, first))}-${goals(str(text, first + 1, second))} ${str(text, second + 1)}`;
  }

  #money(number: Numeral, match: Match): string {
    // 249,50 kr.: to hundrede og niogfyrre kroner og halvtreds øre; 2,5 mio. kr.: to komma fem millioner kroner
    const currency = CURRENCIES[match.unit];
    if (match.scale !== "") {
      return `${this.#scaled(number, match)} ${currency.name.many}`;
    }
    const amount = number.fraction.length === 1 ? { ...number, fraction: `${number.fraction}0` } : number;
    const one = isOne(amount) && /^0*$/.test(amount.fraction);
    if (amount.fraction.length !== 2 || currency.cents === "") {
      return (
        `${this.readNumber(number, match)} ` + (one && number.fraction === "" ? currency.name.one : currency.name.many)
      );
    }
    const cents = parseValue(amount.fraction) ?? 0n;
    if (value(amount) === 0n && cents) {
      // 0,50 kr.: halvtreds øre, but 0,00 kr.: nul kroner
      return `${cents === 1n ? "en" : cardinal(cents)} ${currency.cents}`;
    }
    const whole = { ...amount, fraction: "" };
    // 1,50 kr.: en krone og halvtreds øre, the crown counted by the whole part
    const words = `${this.readNumber(whole, match)} ` + (isOne(whole) ? currency.name.one : currency.name.many);
    return cents ? `${words} og ${cents === 1n ? "en" : cardinal(cents)} ${currency.cents}` : words;
  }

  protected override readPercent(number: Numeral, match: Match): string | undefined {
    return `${this.readNumber(number, match)} procent`;
  }

  protected override readUnit(number: Numeral, match: Match): string | undefined {
    // 60s, TV 2s: no seconds, which Danish writes apart (10 s, 10 sek.)
    if (match.unit === "s" && number.fraction === "" && !number.grouped && !match.text.includes(" ")) {
      return gluedS(value(number), textOf(match.text));
    }
    const unit = UNITS[match.unit];
    const one = isOne(number) && number.fraction === "";
    return `${this.readNumber(number, match)} ` + (one ? unit.one : unit.many) + closingDot(match); // 5 sek. Han
  }

  protected override readCoordinate(match: Match): string | undefined {
    // 78° 9′ 30″: otteoghalvfjerds grader ni minutter tredive sekunder
    const words = match.numbers.map((number, i) => {
      const forms = UNITS[i === 0 ? "°" : i === 1 ? "min" : "s"];
      const n = value(number);
      // et minut, et sekund: neuter, unlike en grad
      const amount = n === 1n && NEUTER.has(forms.one) ? "et" : cardinal(n);
      return `${amount} ` + (n === 1n ? forms.one : forms.many);
    });
    return join(words);
  }

  protected override readDecade(match: Match): string | undefined {
    // 90'erne: halvfemserne; 1990'erne: nittenhalvfemserne; 00'erne: nullerne; 80'ernes: firsernes
    const n = value(match.numbers[0]);
    if (match.suffix === "s") {
      return gluedS(n, textOf(match.text));
    }
    const words = decade(n);
    return words !== undefined && match.suffix === "ernes" ? `${words}s` : words;
  }

  protected override readRange(from: Numeral, to: Numeral, match: Match): string {
    // Away wins rise (0-1, 2-4), so any pair of goals in a text of sport is a score, and so is "et 0-4-nederlag"
    const head = match.context.head();
    const start = head.length - Math.min(from.integer.length, head.length);
    const glued = start > 0 && contains(".,:", head[start - 1]); // 0,1-0,2 and 16.30-18 are no scores
    const tail = match.context.tail();
    const compound = tail.slice(Math.min(to.integer.length, tail.length));
    const words = compound[0] === "-" ? firstWords(compound.slice(1), 1) : [];
    const noun = words.length === 0 ? "" : bareWord(words[0]);
    const sport = SPORT_WORDS.some((stem) => noun !== "" && noun.startsWith(stem));
    const small = from.integer.length <= 2 && to.integer.length <= 2 && !glued;
    // A falling pair of goals is a score anywhere: på 2-1, med 0-0; but a 7-7 ordning is a range
    const falling = value(to) < value(from) || (value(from) === 0n && value(to) === 0n);
    const score = isScore(match, SPORT_WORDS) || (small && (sport || mentions(match.context, SPORT_WORDS) || falling));
    if (score) {
      return this.joiners().score;
    }
    // mellem 15-19 år: mellem femten og nitten; the match is the hyphen, so the word before the range is before(2)
    return match.context.before(2) === "mellem" ? " og " : this.joiners().range;
  }

  // An amount with its scale: tre millioner, en milliard, en komma fem milliarder
  #scaled(number: Numeral, match: Match): string {
    const scale = SCALES[match.scale];
    const one = isOne(number) && number.fraction === "";
    return `${this.readNumber(number, match)} ` + (one ? scale.one : scale.many);
  }
}

let instance: Danish | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Danish());
}
