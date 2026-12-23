import { Kind, numeral, type Match, type Numeral } from "../numbers/match.ts";
import { keysOf, type Notation } from "../numbers/formats.ts";
import { genericPatterns, isVersionWord, type Pattern } from "../numbers/patterns.ts";
import { codeParts, fractionOf, isModelCode, value, toDigits } from "../numbers/scanning.ts";
import type { Characters } from "../steps/normalize.ts";
import type { Terms } from "../steps/terms.ts";
import { Context, WordIndex } from "../text/context.ts";
import { Document } from "../text/document.ts";
import type { Readings } from "../text/readings.ts";
import { digitsEnd, isClearAfter, isClearBefore, join, keysAt, skipSpace, type Keys } from "../text/scan.ts";
import { contains, size, split, startsWith, str, textOf } from "../text/strings.ts";
import { isAlpha, isDigit, isLower, isSpace } from "../text/unicode.ts";
import { Prime, type Joiners } from "./grammar.ts";

// The tables of a language's steps.
export interface Tables {
  readonly characters?: Characters; // Its character classes, if not the default ones
  readonly terms?: Terms; // Its abbreviations and web words, if any
  readonly symbols?: Readings; // Its symbol words, if any
  readonly units?: Keys; // The units its numbers step reads, which terms leave to it
  readonly per?: Readonly<Record<string, string>>; // And its per-units
  readonly signs?: boolean; // A minus after a dash stays a sign: -5%–-2% (see steps/normalize.ts)
}

declare const opaque: unique symbol;

/** A language for the Verbalizer of "verbalis/core", from an entry point's `language()`. Its contents are internal. */
export interface LanguageHandle {
  readonly [opaque]: true;
}

// What the pipeline needs from a language: the tables of its steps, and how it reads numbers.
export abstract class Language implements LanguageHandle {
  declare readonly [opaque]: true;
  readonly tables: Tables;

  protected constructor(tables: Tables) {
    this.tables = tables;
  }

  // Queues the edits that read the numbers of a document as words.
  abstract readNumbers(document: Document): void;
}

type Amount = (amount: Numeral, match: Match) => string | undefined;

/**
 * A language whose numbers are found by patterns and said by its readings.
 *
 * The patterns run in priority order (see Kind), each one over the whole text as the patterns before it left it.
 * Every match is said by the reading of its kind. A reading returns undefined to leave its match as written, so it also
 * decides whether a match really is what its pattern found: a time can turn out to be a decimal (1.13). The words
 * around a match are in match.context.
 *
 * A language must say its numbers (readNumber) and the digits of codes and phone numbers (readCodeDigits); every other
 * reading has a default built on those two.
 */
export abstract class PatternLanguage extends Language {
  readonly #patterns: { pattern: Pattern; generic: boolean }[] = []; // By kind, then the language's own first
  readonly #joiners: Joiners;
  readonly #per: Readonly<Record<string, string>>; // Notation.per
  readonly #decimals: string; // Notation.decimalSeparators
  readonly #notation: Notation;
  readonly #currencies: Keys; // Notation.currencies
  readonly #amounts: Keys; // What may follow an amount: Notation.currencies and units, and %

  protected constructor(tables: Tables, notation: Notation, joiners: Joiners) {
    super({ ...tables, units: notation.units, per: notation.per });
    this.#joiners = joiners;
    this.#per = notation.per;
    this.#decimals = notation.decimalSeparators;
    this.#notation = notation;
    this.#currencies = notation.currencies;
    this.#amounts = [...notation.currencies, ...notation.units, "%"];
    for (const pattern of genericPatterns(notation)) {
      this.#patterns.push({ pattern, generic: true });
    }
  }

  // Adds one of the language's own patterns; it goes before the generic patterns of its kind.
  protected addPattern(pattern: Pattern): void {
    // After every pattern of an earlier kind, and every pattern of its own kind which is not generic
    const kind = pattern.kind;
    let at = this.#patterns.findIndex(
      (entry) => entry.pattern.kind > kind || (entry.pattern.kind === kind && entry.generic),
    );
    at = at === -1 ? this.#patterns.length : at;
    this.#patterns.splice(at, 0, { pattern, generic: false });
  }

  protected joiners(): Joiners {
    return this.#joiners;
  }

  // The words of a prime match: each number with its unit by readPrime, then the fraction by readPrimeFraction
  protected primeWords(match: Match): string[] {
    // A time counts on from the unit of its first number: 2h11'13" from hours, 1'27"23 from minutes, 23"42 seconds
    const first = match.unit === "h" ? 0 : match.unit === "min" ? 1 : 2;
    const words = match.numbers.map((number, i) => {
      const unit = match.unit === "ft" ? (i === 0 ? Prime.FOOT : Prime.INCH) : ((first + i) as Prime);
      return this.readPrime(number, unit, match);
    });
    const fraction = match.numbers[match.numbers.length - 1].fraction;
    const tail = fraction === "" ? undefined : this.readPrimeFraction(fraction, match);
    if (tail !== undefined) {
      words.push(tail);
    }
    return words;
  }

  readNumbers(document: Document): void {
    // A draft rewritten by each pattern in turn: later patterns see the words of earlier ones
    const draft = new Document(document.text());

    for (const { pattern } of this.#patterns) {
      const text = draft.text();
      const index = new WordIndex(text);

      for (let position = 0; position < text.length;) {
        const match = pattern.match(text, position);
        if (!match) {
          position++;
          continue;
        }
        // A unit is never the words of an earlier pattern: the Dutch minus of 7 − 3 (zeven min drie) isn't minutes
        if (
          match.kind === Kind.UNIT &&
          draft.written({ begin: match.span.end - [...match.unit].length, end: match.span.end })
        ) {
          position = match.span.end;
          continue;
        }
        match.text = str(text, match.span.begin, match.span.end);
        match.context = new Context(text, match.span, index);

        const words = this.#readMatch(match);
        if (words !== undefined && words !== match.text) {
          draft.replace(match.span, words);
        }
        position = match.span.end;
      }
      draft.commit();
    }

    // Each change of the draft is an edit of the document
    for (const { span, text } of draft.changes()) {
      document.replace(span, text);
    }
  }

  // A number, in the context of its match: 42, 1 000,5, .5
  protected abstract readNumber(number: Numeral, match: Match): string;

  // A run of digits in a code or a phone number: the 380 of A380
  protected abstract readCodeDigits(digits: string): string;

  // The letters of a code (the MP of MP3), as written by default
  protected readCodeLetters(letters: string): string {
    return letters;
  }

  // The country code of an international phone number (the 48 of +48 600 123 456), as code digits by default
  protected readCountryCode(digits: string): string {
    return this.readCodeDigits(digits);
  }

  // The words of a month before its year (May of May 2020; maio de), for YearMonthPattern; none by default, which
  // leaves 2020-05 to the other patterns
  protected monthBeforeYear(_month: number): string {
    return "";
  }

  // Readings of whole matches; by default their numbers one by one
  protected readDate(match: Match): string | undefined {
    return this.#readEach(match);
  }

  // A phone number's groups. It also reads the groups of an international number, as a match of that kind.
  protected readPhone(match: Match): string | undefined {
    return join(match.numbers.map((group) => this.readCodeDigits(group.integer)));
  }

  // A fraction: its last two numbers (see fractionOf); the whole number of 3 1/2 is read before it
  protected readFraction(match: Match): string | undefined {
    return this.#readEach({ ...match, numbers: match.numbers.slice(-2) });
  }

  protected readTime(match: Match): string | undefined {
    return this.#readEach(match);
  }
  // A time or a length written with prime marks (2h11'13", 1'27"23, 5'9"; see PrimePattern): its primeWords joined by
  // spaces
  protected readPrimes(match: Match): string | undefined {
    return join(this.primeWords(match));
  }
  // One number of a prime match with its unit (27 SECOND); by default as readUnit reads it written with the unit's
  // symbol (27 s), if the language has it, else the number alone
  protected readPrime(number: Numeral, unit: Prime, match: Match): string {
    const symbol = ["h", "min", "s", "ft", "″"][unit];
    if (this.tables.units?.includes(symbol)) {
      const written = number.integer + (number.fraction === "" ? "" : "," + number.fraction) + " " + symbol;
      const words = this.readUnit(number, {
        ...match,
        kind: Kind.UNIT,
        text: written,
        numbers: [number],
        unit: symbol,
      });
      if (words !== undefined) {
        return words;
      }
    }
    return this.readNumber(number, match);
  }
  // The fraction of the seconds of a prime match (the 23 of 1'27"23), none by default
  protected readPrimeFraction(_digits: string, _match: Match): string | undefined {
    return undefined;
  }
  // Degrees with minutes, and maybe seconds (07°19', 43°39'38"; see CoordinatePattern); left as written by default
  protected readCoordinate(_match: Match): string | undefined {
    return undefined;
  }

  protected readOrdinal(match: Match): string | undefined {
    return this.readNumber(match.numbers[0], match);
  }

  // A range of ordinals (1.-3.; see OrdinalRangePattern): each by readOrdinal, with the range joiner between
  protected readOrdinalRange(match: Match): string | undefined {
    const first = { ...match, numbers: [match.numbers[0]] };
    const second = { ...match, numbers: [match.numbers[1]] };
    let from = this.readOrdinal(first);
    const to = this.readOrdinal(second);
    if (from === undefined || to === undefined) {
      return undefined;
    }
    if (from.endsWith(".")) {
      from = from.slice(0, -1); // A dot a reading keeps for the sentence it closes closes only the second
    }
    return from + this.#joiners.range + to;
  }

  protected readDecade(match: Match): string | undefined {
    return this.readNumber(match.numbers[0], match);
  }

  // A Roman numeral; left as written by default, since most need a language's cues (see romanRole)
  protected readRoman(_match: Match): string | undefined {
    return undefined;
  }

  protected readCompound(match: Match): string | undefined {
    return `${this.readNumber(match.numbers[0], match)}-${match.suffix}`;
  }

  // Any other number
  protected readPlain(match: Match): string | undefined {
    return this.readNumber(match.numbers[0], match);
  }

  // Amounts: each says the last number of its match; a range (10-15 km) gets its start and the range joiner before it
  protected readMoney(amount: Numeral, match: Match): string | undefined {
    return this.#withWord(amount, match, match.unit);
  }

  protected readScale(amount: Numeral, match: Match): string | undefined {
    return this.#withWord(amount, match, match.scale);
  }

  protected readPercent(amount: Numeral, match: Match): string | undefined {
    return this.#withWord(amount, match, "%");
  }

  protected readUnit(amount: Numeral, match: Match): string | undefined {
    return this.#withWord(amount, match, match.unit);
  }

  // Symbols between numbers (DIFFERENCE, SUM, RANGE, DIMENSION, SIGN, RATING, SCORE), from the joiners by default
  protected readJoiner(match: Match): string | undefined {
    const joiners = this.#joiners;
    switch (match.kind) {
      case Kind.DIFFERENCE: {
        // 5 - 3 = 2 is a minus, but 1993 - 1996 a range, read by the range pattern
        const tail = match.context.tail();
        const equation = tail[skipSpace(tail, digitsEnd(tail, 0))] === "=";
        return match.text === " - " && !equation ? "-" : ` ${joiners.minus} `;
      }
      case Kind.SUM:
        return ` ${joiners.plus} `;
      case Kind.RANGE: {
        if (isModelCode(match)) {
          return undefined; // Boeing 737-800: a model's code keeps its hyphen
        }
        const [from, to] = match.numbers;
        if (match.span.end === to.span.end && match.span.begin !== from.span.begin) {
          // 2005-06 (SeasonPattern): the joiner of the range up to its mark, with the full year, then the year
          const text = [...match.context.head(), ...match.context.text(), ...match.context.tail()];
          const span = { begin: match.span.begin, end: match.span.begin + 1 };
          const year = value(from);
          const full = year - (year % 100n) + (value(to) % 100n);
          const end = numeral({ ...to, integer: toDigits(full <= year ? full + 100n : full) });
          const range = { ...match, span, text: str(text, span.begin, span.end), context: match.context.at(span) };
          range.numbers = [from, end];
          return this.#rangeJoiner(from, end, range) + this.readNumber(to, match);
        }
        const joiner = this.#rangeJoiner(from, to, match);
        // A range whose span takes its numbers (1 000-2 000) reads them too
        return match.span.begin === from.span.begin
          ? this.readNumber(from, match) + joiner + this.readNumber(to, match)
          : joiner;
      }
      case Kind.DIMENSION:
        return ` ${joiners.by} `;
      case Kind.SIGN: {
        // x-1: apart from the variable before it
        const head = match.context.head();
        return (head.length > 0 && isAlpha(head[head.length - 1]) ? " " : "") + `${joiners.minus} `;
      }
      case Kind.SCORE:
        return joiners.score;
      case Kind.RATING:
        return joiners.rating ? ` ${joiners.rating} ` : undefined;
      default:
        return undefined; // Not a joiner
    }
  }

  protected readRange(_from: Numeral, _to: Numeral, _match: Match): string {
    return this.#joiners.range;
  }

  // The joiner of a range: Joiners.between's after one of its words (between 1990-2000), else readRange's
  #rangeJoiner(from: Numeral, to: Numeral, match: Match): string {
    const joiner = this.readRange(from, to, match);
    // In place of one spaced word, not the hyphen a code keeps, nor the "a dos mil" of 2022-23
    const spoken = joiner.length > 2 && joiner[0] === " " && joiner.indexOf(" ", 1) === joiner.length - 1;
    const between = this.#joiners.between?.get(match.context.at(from.span).before());
    return spoken && between !== undefined ? between : joiner;
  }

  // The plural of a reading, for codes like F-16s; none by default.
  protected plural(_words: string): string | undefined {
    return undefined;
  }

  // Whether a date or a time written as a decimal counts an amount, so it is the decimal: $12.05, 10.05%, 11.08 s
  #countsAmount(match: Match): boolean {
    // 11.08: digits, a decimal mark, digits
    const text = textOf(match.text);
    const mark = digitsEnd(text, 0);
    if (
      mark === 0 ||
      mark === text.length ||
      !contains(this.#decimals, text[mark]) ||
      digitsEnd(text, mark + 1) !== text.length ||
      mark + 1 === text.length
    ) {
      return false;
    }
    return this.nextToAmount(match);
  }

  // Whether a currency or a unit stands next to a match, so it counts an amount: 600 123 456 zł, $12.05
  protected nextToAmount(match: Match): boolean {
    let head = match.context.head();
    const tail = match.context.tail();
    const start = skipSpace(tail, 0);
    if (keysAt(tail, start, this.#amounts).some((key) => isClearAfter(tail, start + size(key)))) {
      return true;
    }
    if (head.length > 0 && isSpace(head[head.length - 1])) {
      head = head.slice(0, -1);
    }
    return this.#currencies.some((currency) => {
      const at = head.length - size(currency);
      return at >= 0 && startsWith(head, at, currency) && isClearBefore(head, at);
    });
  }

  #readMatch(match: Match): string | undefined {
    if ((match.kind === Kind.DATE || match.kind === Kind.TIME) && this.#countsAmount(match)) {
      return undefined;
    }
    switch (match.kind) {
      case Kind.DATE: {
        // Node 20.11: a version, not a date (see VersionPattern)
        if (
          match.numbers.length === 2 &&
          match.separator === "." &&
          isVersionWord(match.context.before(), this.#notation)
        ) {
          return undefined;
        }
        // 2020-05: the month, and the year, which the numbers read after it as they read May 2020
        if (match.separator === "-" && match.numbers.length === 2 && match.numbers[0].integer.length === 4) {
          const month = this.monthBeforeYear(Number(value(match.numbers[1])));
          return month === "" ? undefined : `${month} ${match.numbers[0].integer}`;
        }
        // Amora01/09/2015: words apart from the letters they touch
        let words = this.readDate(match);
        const head = match.context.head();
        const tail = match.context.tail();
        if (words !== undefined && head.length > 0 && isAlpha(head[head.length - 1])) {
          words = " " + words;
        }
        if (words !== undefined && tail.length > 0 && isAlpha(tail[0])) {
          words += " ";
        }
        return words;
      }
      case Kind.INTERNATIONAL_PHONE:
        return this.#readInternationalPhone(match);
      case Kind.PHONE:
        return this.readPhone(match);
      case Kind.VERSION: // v1.2.3: the v as written, apart from the words
        return isDigit(match.text[0]) ? this.#readVersion(match) : match.text[0] + " " + this.#readVersion(match);
      case Kind.DIFFERENCE:
      case Kind.SUM:
      case Kind.RANGE:
      case Kind.DIMENSION:
      case Kind.SIGN:
      case Kind.RATING:
      case Kind.SCORE:
        return this.readJoiner(match);
      case Kind.FRACTION:
        return this.readMixedFraction(match);
      case Kind.TIME: {
        if (match.separator !== "°") {
          return match.separator === "′" ? this.readPrimes(match) : this.readTime(match);
        }
        // 86°34'N: words apart from the letter after them
        let words = this.readCoordinate(match);
        const tail = match.context.tail();
        if (words !== undefined && tail.length > 0 && isAlpha(tail[0])) {
          words += " ";
        }
        return words;
      }
      case Kind.MONEY:
        return this.#readAmount(match, (amount, m) => this.readMoney(amount, m));
      case Kind.SCALE:
        return this.#readAmount(match, (amount, m) => this.readScale(amount, m));
      case Kind.PERCENT:
        return this.#readAmount(match, (amount, m) => this.readPercent(amount, m));
      case Kind.UNIT:
        return this.#readAmount(match, (amount, m) => this.readUnit(amount, m));
      case Kind.ORDINAL:
        return match.numbers.length === 2 ? this.readOrdinalRange(match) : this.readOrdinal(match);
      case Kind.DECADE:
        return this.readDecade(match);
      case Kind.ROMAN:
        return this.readRoman(match);
      case Kind.COMPOUND:
        return this.readCompound(match);
      case Kind.CODE: {
        // INV-2026-144: each group of a code of three or more apart, with a pause between them; but not in a name with
        // lowercase letters (SARS-CoV-2). A spaced code (numbers.SpacedCodePattern) reads its digits one by one.
        const spaced = match.separator === " ";
        const lower = [...match.text].some((c) => isLower(c));
        const hyphens = [...match.text].filter((c) => c === "-").length;
        if (match.numbers.length === 0 && (spaced || (hyphens >= 2 && !lower))) {
          let offset = 0;
          const groups = split(match.text, spaced ? " " : "-").map((part) => {
            const begin = match.span.begin + match.text.indexOf(part, offset);
            offset = begin - match.span.begin + part.length;
            const span = { begin, end: begin + part.length };
            if (spaced && [...part].every(isDigit)) {
              return join([...part].map((digit) => this.readCodeDigits(digit)));
            }
            return this.readCode({ ...match, span, text: part, separator: "" });
          });
          return join(groups, ", ");
        }
        if (match.numbers.length === 0) {
          return this.readCode(match);
        }
        // 2026-118-4409 (numbers.HyphenCodePattern): each group apart, as a number of its own, with a pause between
        const words = match.numbers.map((number) => {
          const begin = number.span.begin - match.span.begin;
          const group: Match = {
            ...match,
            kind: Kind.NUMBER,
            span: number.span,
            text: match.text.slice(begin, begin + number.integer.length),
            numbers: [number],
            context: match.context.at(number.span),
          };
          return this.readPlain(group) ?? number.integer;
        });
        return join(words, ", ");
      }
      case Kind.NUMBER:
        return this.readPlain(match);
    }
  }

  // Its numbers one by one
  #readEach(match: Match, separator = " "): string {
    return join(
      match.numbers.map((number) => this.readNumber(number, match)),
      separator,
    );
  }

  #readVersion(match: Match): string {
    // 1.2.3.4 is an address, read with dots; 1.2.3 a version, read with points
    const joiners = this.#joiners;
    return this.#readEach(match, ` ${match.numbers.length === 4 ? joiners.dot : joiners.point} `);
  }

  // A range of two slashed dates, each read as a date, with the range joiner: 21/11-18/12
  protected readDateRange(match: Match): string | undefined {
    const [a, b, c, d] = match.numbers;
    const first = this.readDate({ ...match, numbers: [a!, b!] });
    const second = this.readDate({ ...match, numbers: [c!, d!] });
    return first === undefined || second === undefined ? undefined : first + this.#joiners.range + second;
  }

  // An amount read as a number followed by a word as written: 5 km, 10 %
  #withWord(amount: Numeral, match: Match, word: string): string {
    return `${this.readNumber(amount, match)} ${word}`;
  }

  // A fraction, after its whole number if it has one (3 1/2), by the joiners
  protected readMixedFraction(match: Match): string | undefined {
    if (match.numbers.length === 2) {
      return this.readFraction(match);
    }
    // 3 1/2: three and a half; 3 3/4: three and three quarters; -4 1/3: minus four and one third
    let whole = this.readNumber(match.numbers[0], match);
    if (match.text.startsWith("-")) {
      whole = `${this.joiners().minus} ${whole}`;
    }
    const [a, b] = fractionOf(match);
    const { fraction: joiner = "", half = "" } = this.joiners();
    if (a === 1n && b === 2n && half !== "") {
      return whole + half;
    }
    const fraction = this.readFraction(match);
    if (fraction === undefined) {
      return undefined;
    }
    return whole + (joiner === "" ? " " : joiner) + fraction;
  }

  #readInternationalPhone(match: Match): string | undefined {
    // plus forty-eight, then the groups as the language reads a phone number
    const groups: Match = { ...match, numbers: match.numbers.slice(1) };
    groups.text = [...match.text].slice(groups.numbers[0].span.begin - match.span.begin).join("");
    const words = this.readPhone(groups);
    if (words === undefined) {
      return undefined;
    }
    return `${this.#joiners.plus} ${this.readCountryCode(match.numbers[0].integer)} ${words}`;
  }

  protected readCode(match: Match): string {
    // Letters stay, digit runs read as numbers: MP3, COVID-19, L'A380, F-16s
    const out: string[] = [];
    let glue = false;
    let previous = "";

    for (const part of codeParts(match.text)) {
      if (part === "'" && out.length > 0) {
        out[out.length - 1] += part; // L'A380
        glue = true;
        continue;
      }

      let word: string | undefined;
      const afterDigits = previous !== "" && isDigit(previous.at(-1));
      let plural: string | undefined;
      if (part === "-" || part === ".") {
        word = undefined;
      } else if (isDigit(part[0]) && !part.includes(".") && !part.includes(",")) {
        word = this.readCodeDigits(part);
      } else if (part[0] === "." && out.length > 0) {
        word = this.readCodeDigits(part.slice(1)); // H.264
      } else if (isDigit(part.at(-1))) {
        // 2.5 inside a code, 6,3 starting it, or .5 starting it
        const dot = part.search(/[.,]/);
        const number = { span: { begin: 0, end: 0 }, integer: part.slice(0, dot), fraction: part.slice(dot + 1) };
        word = this.readNumber(numeral({ ...number, decimalMark: part[dot] }), match);
      } else if (part === "s" && afterDigits && (plural = this.plural(out[out.length - 1])) !== undefined) {
        out[out.length - 1] = plural; // F-16s
      } else {
        word = this.readCodeLetters(part);
      }

      if (word !== undefined) {
        if (glue && out.length > 0) {
          out[out.length - 1] += word;
        } else {
          out.push(word);
        }
      }
      glue = false;
      previous = part;
    }
    return join(out);
  }

  #readAmount(match: Match, reading: Amount): string | undefined {
    const last = { ...match.numbers[match.numbers.length - 1] };

    // A unit reads its number without leading zeros: 05 km
    while (match.kind === Kind.UNIT && last.integer.length > 1 && last.integer[0] === "0") {
      last.integer = last.integer.slice(1);
    }

    let words = reading(last, match);

    // 12 €/kg, 125 kWh/m²/an: what the amount is counted by, from the language's Notation.per
    if (
      words !== undefined &&
      (match.kind === Kind.MONEY || match.kind === Kind.UNIT) &&
      keysOf(this.#per).length > 0
    ) {
      for (const unit of split(match.suffix, "/")) {
        words += " " + this.#per[unit];
      }
    }
    if (words === undefined || match.numbers.length === 1) {
      return words;
    }
    return this.readNumber(match.numbers[0], match) + this.#rangeJoiner(match.numbers[0], last, match) + words;
  }
}
