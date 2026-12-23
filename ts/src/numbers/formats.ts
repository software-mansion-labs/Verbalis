import type { Keys } from "../text/scan.ts";

// How a numeric date is written in a language: 12.05.2024, 12/05/24, 1. 5.
export interface DateFormat {
  separators: string; // Between its parts: the same one twice in a date
  boundaries: string; // Besides letters, what may not precede it (or a digit after it)
  yearRequired: boolean;
  dayFirst: boolean; // Without a year, a slashed day above 12 and its month are a date: 23/09 (see isDayMonth)
  shortYear: boolean; // Two-digit years: 12/05/24
  closingSeparator: boolean; // A separator also closes the month: 1.5. and 1.5.2024
  spaced: boolean; // An optional space after the day: 12. 5.
  suffixes: Keys; // Abbreviations after the year: 2024 r.
  // A two-digit year below the pivot is in the 2000s (24: 2024); one from it on is in the 1900s (98: 1998) with
  // fullYears, and stays as written (98) without
  yearPivot: number;
  fullYears: boolean;
  // The names of the months, lowercase: a month may be written as its name or its first three letters or more, in
  // any case (23/Ago/2013, 06-jun-2012)
  months: readonly string[];
}

export function dateFormat(fields: Partial<DateFormat> = {}): DateFormat {
  return {
    separators: "/",
    boundaries: ".,/",
    yearRequired: true,
    dayFirst: true,
    shortYear: true,
    closingSeparator: false,
    spaced: false,
    suffixes: [],
    yearPivot: 30,
    fullYears: false,
    months: [],
    ...fields,
  };
}

// 12/05/20, 12/05/2020: with slashes, the day first, and a year of two or four digits; for the languages whose own
// format leaves it (dots only, or no two-digit year, so that 1.2.22 and 7-9-13 stay as they are)
export const SLASH_DATE_FORMAT = dateFormat({ boundaries: ".,/-" });

// How a phone number is written: its groups of digits and what separates them.
export interface PhoneFormat {
  groups: ReadonlyArray<readonly [number, number]>; // Length range of each group of digits
  separators: string;
  optionalSeparators: boolean; // 0612345678 as well as 06 12 34 56 78
  prefix: string; // An optional literal start: "1-"
  parenthesized: boolean; // The first group in parentheses, then an optional space: (555) 123-4567
  leadingZero: boolean;
  boundaries: string; // Besides letters, what may not stand right before it
  closing: string; // Besides letters, what may not stand right after it
}

export function phoneFormat(fields: Partial<PhoneFormat> & Pick<PhoneFormat, "groups">): PhoneFormat {
  return {
    separators: "-",
    optionalSeparators: false,
    prefix: "",
    parenthesized: false,
    leadingZero: false,
    boundaries: "-",
    closing: "-",
    ...fields,
  };
}

// 0800 123 456, 06 12 34 56 78: a leading zero, then two to four more groups after spaces; a phone number in every
// language, after its own formats. The longest first, so that no shorter one takes the start of a longer number.
export const SPACED_PHONE_FORMATS: readonly PhoneFormat[] = [5, 4, 3].map((groups) =>
  phoneFormat({
    groups: Array.from({ length: groups }, (_, i): [number, number] => (i === 0 ? [2, 5] : [2, 4])),
    separators: " ",
    leadingZero: true,
  }),
);

// How a suffix marks a number: 21st, 1 º, 90's, 2020 r.
export interface SuffixFormat {
  space: boolean; // An optional space before the suffix
  wordEnd: boolean; // No word character may follow the suffix
  apostrophes: boolean; // '90s, 90's: optional apostrophes before the number and the suffix
  boundaries: string; // Besides letters, what may not stand right before the number
  sentenceDot: boolean; // A dot closing the suffix is left to a sentence it also closes
}

export function suffixFormat(fields: Partial<SuffixFormat> = {}): SuffixFormat {
  return { space: false, wordEnd: true, apostrophes: false, boundaries: ".,", sentenceDot: false, ...fields };
}

// How a language reads numbers written with prime marks: 3'16", 5'9", 23″ (see PrimePattern).
export interface PrimeFormat {
  // Lowercase words of a text which make its minutes and seconds (3'16") and a lone 23″ a time; without one, they are
  // left as written and a lone 23″ is inches.
  cues: ReadonlySet<string>;
  feet: boolean; // 5'9" is feet and inches, and a lone 400' is feet
  // Lowercase words among the three before or after a lone 10' which make it minutes: durante más de 10', aos 6′ do
  // segundo tempo; without one, it is left as written.
  minutes: ReadonlySet<string>;
  // Lowercase words among the eight before or the three after a 5'5" which make it feet and inches when no word of
  // the text is one of the cues: Mam 5'5" wzrostu, Er ist 6'2" groß.
  heights: ReadonlySet<string>;
}

export function primeFormat(fields: Partial<PrimeFormat> = {}): PrimeFormat {
  return { cues: new Set(), feet: false, minutes: new Set(), heights: new Set(), ...fields };
}

// Fractions with their own words, keyed "numerator/denominator": "1/2" -> half
export type Fractions = Readonly<Record<string, string>>;

// The words which mark a Roman numeral as a number in a language (lowercase, as Context reads them).
export interface RomanCues {
  readonly names: ReadonlySet<string>; // A name before it takes a regnal number: Henry VIII, Jan Paweł II
  readonly before: ReadonlySet<string>; // A noun before it, which it numbers: chapter IV, siglo XXI
  readonly after: ReadonlySet<string>; // A noun after it, which it numbers: XXI wieku, II Guerra Mundial
}

// How numbers are written in a language, read by the generic patterns.
export interface Notation {
  groupSeparators: string; // 1.000, 1 000, 1,000
  decimalSeparators: string; // 1,5, 1.5
  timeSeparators: string; // 18:30, 18.30, 18h30
  timeSuffixes: Keys; // pm, Uhr, h
  currencies: Keys; // $, zł, EUR
  scales: Keys; // million, mln, k
  units: Keys; // km, kg, °C
  fractions: boolean; // Whether 3/4 reads as a fraction
  shortSeasons: boolean; // Whether the short year of a season reads short: 2005-06, ... six (else ... 2006)
  // What an amount is counted by after a slash, and its words: the h of 5 km/h, "per hour"
  per: Readonly<Record<string, string>>;
  // Whether an s after a whole number is seconds (40s, 40 s); where it is a plural or a decade (the 80s, 500s), only a
  // decimal takes it (11.08 s)
  wholeSeconds: boolean;
  dimensionSigns: string; // The signs between dimensions: 1920x1080, and in Greek 40 Χ 30
  // Lowercase words before a pair of numbers which make it a code, not a range: number 2026-77 (see HyphenCodePattern)
  codeCues: Keys;
  // Starts of lowercase words, among the two before or after 1:42 or 2:03:45, which make it a duration (see
  // DurationCuePattern): dauerte, lasted, durée
  durationCues: Keys;
  // Lowercase pairs "cue link": a word, then the start of a word right before 1:42 or 2:03:45, with at most two words
  // between them, which make it a duration: duur van 3:47, Dauer der Aufnahme beträgt 12:40. A word between which
  // also starts with the link breaks the pair: استمر الاجتماع حتى الساعة 13:00 is a clock time.
  durationPhrases: Keys;
  // Words for minutes after 48:12 which make it a duration of minutes and seconds, and which it reads: 48:12 Minuten
  minuteWords: Keys;
  // Lowercase words before a two-part number which make it a version, besides VERSION_NAMES: Version 2.4
  versions: ReadonlySet<string>;
}

// Lowercase names of software and standards, after which a two-part number is a version in every language: Node
// 20.11, macOS 15.1
export const VERSION_NAMES: ReadonlySet<string> = new Set([
  "node",
  "node.js",
  "nodejs",
  "macos",
  "ios",
  "ipados",
  "watchos",
  "android",
  "python",
  "java",
  "php",
  "perl",
  "kernel",
  "linux",
  "ubuntu",
  "debian",
  "fedora",
  "chrome",
  "firefox",
  "kotlin",
  "django",
  "laravel",
  "bluetooth",
  "usb",
  "http",
  "tls",
  "cuda",
  "openssl",
  "gcc",
  "npm",
  "gradle",
  "typescript",
]);

export function notation(fields: Partial<Notation> = {}): Notation {
  return {
    groupSeparators: "",
    decimalSeparators: "",
    timeSeparators: "",
    timeSuffixes: [],
    currencies: [],
    scales: [],
    units: [],
    fractions: false,
    shortSeasons: false,
    per: {},
    wholeSeconds: true,
    dimensionSigns: "x×",
    codeCues: [],
    durationCues: [],
    durationPhrases: [],
    minuteWords: [],
    versions: new Set(),
    ...fields,
  };
}

// The keys of a table, for a Notation built out of a language's constants.
export function keysOf(table: object): Keys {
  return Object.keys(table);
}
