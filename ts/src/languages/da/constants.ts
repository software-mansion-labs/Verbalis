import { dateFormat, keysOf, notation, phoneFormat, suffixFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import { afterAny, afterDegrees, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Readings, afterNote } from "../../text/readings.ts";
import { isDigit } from "../../text/unicode.ts";
import type { Forms, Joiners } from "../grammar.ts";

export const ONES = [
  "nul", "en", "to", "tre", "fire", "fem", "seks", "syv", "otte", "ni", "ti", "elleve", "tolv", "tretten", "fjorten",
  "femten", "seksten", "sytten", "atten", "nitten",
] as const;

// The vigesimal tens: halvtreds is half of the third score (50), tres three score (60)
export const TENS = [
  "", "", "tyve", "tredive", "fyrre", "halvtreds", "tres", "halvfjerds", "firs", "halvfems",
] as const;

// The ordinals of 0 to 19, which the ordinals of larger numbers end in: hundrede og første, enogtyvende
export const ORDINAL_ONES = [
  "nulte", "første", "anden", "tredje", "fjerde", "femte", "sjette", "syvende", "ottende", "niende", "tiende",
  "ellevte", "tolvte", "trettende", "fjortende", "femtende", "sekstende", "syttende", "attende", "nittende",
] as const;

export const ORDINAL_TENS = [
  "", "", "tyvende", "tredivte", "fyrretyvende", "halvtredsindstyvende", "tresindstyvende", "halvfjerdsindstyvende",
  "firsindstyvende", "halvfemsindstyvende",
] as const;

// 80'erne: firserne; 00'erne: nullerne (the 2000s)
export const DECADES = [
  "nullerne", "tierne", "tyverne", "trediverne", "fyrrerne", "halvtredserne", "tresserne", "halvfjerdserne",
  "firserne", "halvfemserne",
] as const;

export const MONTHS = [
  "januar", "februar", "marts", "april", "maj", "juni", "juli", "august", "september", "oktober", "november",
  "december",
] as const;

// Nouns of the neuter gender, which take et for 1: et år, et kilo, et mål
export const NEUTER: ReadonlySet<string> = new Set([
  "år", "barn", "mål", "point", "minut", "sekund", "kilo", "gram", "ton", "milligram", "mikrogram", "sted", "hus",
  "land", "stykke", "styk", "døgn", "kvarter", "glas", "tal", "ord", "liv", "menneske", "hold", "spil", "nummer",
  "skud", "medlem", "parti", "firma", "selskab", "mandat", "øjeblik", "eksempel", "forsøg", "projekt",
  "procentpoint", "styks", "halvår", "kvartal", "semester", "afsnit", "kapitel",
]);

// Currencies with the name of their hundredth: 249,50 kr., to hundrede og niogfyrre kroner og halvtreds øre
export interface Currency {
  readonly name: Forms;
  readonly cents: string; // Empty if none: 2,50 pund reads with komma
}

export const CURRENCIES: Readonly<Record<string, Currency>> = {
  "¢": { name: { one: "cent", many: "cent" }, cents: "" },
  "kr.": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  "kr": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  "kroner": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  "DKK": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  ",-": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  ",- kr.": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  ",-kr.": { name: { one: "krone", many: "kroner" }, cents: "øre" },
  "€": { name: { one: "euro", many: "euro" }, cents: "cent" },
  "euro": { name: { one: "euro", many: "euro" }, cents: "cent" },
  "EUR": { name: { one: "euro", many: "euro" }, cents: "cent" },
  "$": { name: { one: "dollar", many: "dollar" }, cents: "cent" },
  "dollar": { name: { one: "dollar", many: "dollar" }, cents: "cent" },
  "USD": { name: { one: "dollar", many: "dollar" }, cents: "cent" },
  "£": { name: { one: "pund", many: "pund" }, cents: "" },
  "GBP": { name: { one: "pund", many: "pund" }, cents: "" },
  "SEK": { name: { one: "svensk krone", many: "svenske kroner" }, cents: "øre" },
  "NOK": { name: { one: "norsk krone", many: "norske kroner" }, cents: "øre" },
  "CHF": { name: { one: "schweizerfranc", many: "schweizerfranc" }, cents: "" },
};

export const SCALES: Readonly<Record<string, Forms>> = {
  "million": { one: "million", many: "millioner" },
  "millioner": { one: "million", many: "millioner" },
  "mio.": { one: "million", many: "millioner" },
  "mio": { one: "million", many: "millioner" },
  "milliard": { one: "milliard", many: "milliarder" },
  "milliarder": { one: "milliard", many: "milliarder" },
  "mia.": { one: "milliard", many: "milliarder" },
  "mia": { one: "milliard", many: "milliarder" },
  "billion": { one: "billion", many: "billioner" },
  "billioner": { one: "billion", many: "billioner" },
  "mil.": { one: "million", many: "millioner" },
  "mill.": { one: "million", many: "millioner" },
  "k": { one: "tusind", many: "tusind" },
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "mAh": { one: "milliamperetime", many: "milliamperetimer" },
  "x": { one: "gang", many: "gange" },
  "h": { one: "time", many: "timer" },
  "°F": { one: "grad fahrenheit", many: "grader fahrenheit" },
  "km": { one: "kilometer", many: "kilometer" },
  "m": { one: "meter", many: "meter" },
  "cm": { one: "centimeter", many: "centimeter" },
  "mm": { one: "millimeter", many: "millimeter" },
  "m²": { one: "kvadratmeter", many: "kvadratmeter" },
  "m2": { one: "kvadratmeter", many: "kvadratmeter" },
  "km²": { one: "kvadratkilometer", many: "kvadratkilometer" },
  "km2": { one: "kvadratkilometer", many: "kvadratkilometer" },
  "m³": { one: "kubikmeter", many: "kubikmeter" },
  "m3": { one: "kubikmeter", many: "kubikmeter" },
  "ha": { one: "hektar", many: "hektar" },
  "kg": { one: "kilo", many: "kilo" },
  "g": { one: "gram", many: "gram" },
  "gr": { one: "gram", many: "gram" },
  "mg": { one: "milligram", many: "milligram" },
  "t": { one: "ton", many: "ton" },
  "l": { one: "liter", many: "liter" },
  "ml": { one: "milliliter", many: "milliliter" },
  "cl": { one: "centiliter", many: "centiliter" },
  "dl": { one: "deciliter", many: "deciliter" },
  "TB": { one: "terabyte", many: "terabyte" },
  "GB": { one: "gigabyte", many: "gigabyte" },
  "MB": { one: "megabyte", many: "megabyte" },
  "Hz": { one: "hertz", many: "hertz" },
  "W": { one: "watt", many: "watt" },
  "kW": { one: "kilowatt", many: "kilowatt" },
  "MW": { one: "megawatt", many: "megawatt" },
  "GW": { one: "gigawatt", many: "gigawatt" },
  "kWh": { one: "kilowatttime", many: "kilowatttimer" },
  "MWh": { one: "megawatttime", many: "megawatttimer" },
  "GWh": { one: "gigawatttime", many: "gigawatttimer" },
  "TWh": { one: "terawatttime", many: "terawatttimer" },
  "V": { one: "volt", many: "volt" },
  "km/t": { one: "kilometer i timen", many: "kilometer i timen" },
  "km/h": { one: "kilometer i timen", many: "kilometer i timen" },
  "°C": { one: "grad celsius", many: "grader celsius" },
  "° C": { one: "grad celsius", many: "grader celsius" },
  "°": { one: "grad", many: "grader" },
  "min": { one: "minut", many: "minutter" },
  "sek.": { one: "sekund", many: "sekunder" },
  "sek": { one: "sekund", many: "sekunder" },
  "s": { one: "sekund", many: "sekunder" },
  "hk": { one: "hestekraft", many: "hestekræfter" },
  "dB": { one: "decibel", many: "decibel" },
  "µg": { one: "mikrogram", many: "mikrogram" },
  "μg": { one: "mikrogram", many: "mikrogram" },
  "kvm": { one: "kvadratmeter", many: "kvadratmeter" },
  "MP": { one: "megapixel", many: "megapixel" },
  "EJ": { one: "eksajoule", many: "eksajoule" },
  "atm.": { one: "atmosfære", many: "atmosfærer" },
  "atm": { one: "atmosfære", many: "atmosfærer" },
  "°K": { one: "grad kelvin", many: "grader kelvin" },
};

export const FRACTIONS: Fractions = {
  "1/2": "en halv", "1/4": "en kvart", "3/4": "tre kvart", "24/7": "fireogtyve syv",
};

// Words before a day and a month written with a slash: den 17/5, fra 28/3
export const DATE_WORDS: ReadonlySet<string> = new Set([
  "den", "d", "fra", "til", "siden", "mandag", "tirsdag", "onsdag", "torsdag", "fredag", "lørdag", "søndag",
  "dateret",
]);

// Words before a day and a month that would otherwise be a half or a quarter: den 1/2
export const DAY_WORDS: ReadonlySet<string> = new Set(["den", "d"]);

// Starts of words of sport, which make a range of goals a score: vandt 2-1, spillede 2-2
export const SPORT_WORDS = [
  "kamp", "vandt", "vinde", "vinder", "sejr", "tabte", "nederlag", "uafgjort", "stilling", "mål", "scor", "halvleg",
  "pause", "fodbold", "håndbold", "holdet", "liga", "superliga", "landshold", "finale", "slutspil", "turnering",
  "point", "spillede", "match", "mester", "pokal", "hjemmebane", "udebane", "føring", "udlign", "reducer", "træner",
  "besejr", "slog", "klub", "fck", "brøndby", "agf", "aab", "fcm", "league", "sættet", "tennis", "ishockey",
  "semifinale", "opgør", "spille", "fører", "sæt",
];

// Capitalized nouns after an ordinal, which a sentence doesn't start with: 2. Verdenskrig, 1. Division
export const ORDINAL_NOUNS: ReadonlySet<string> = new Set([
  "verdenskrig", "verdenskrigs", "division", "divisions", "juledag", "påskedag", "pinsedag", "advent", "mosebog", "div",
]);

// Christian IV (Christian den Fjerde), kapitel IV (fire)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "christian", "frederik", "margrethe", "valdemar", "erik", "knud", "hans", "oluf", "harald", "gorm", "sven",
    "karl", "gustav", "henrik", "ludvig", "elizabeth", "elisabeth", "george", "charles", "napoleon", "paul",
    "johannes", "benedikt", "pius", "leo", "gregor", "edward", "richard", "henry", "filip", "louis", "peter",
    "alexander", "nikolaj", "wilhelm", "olav", "haakon", "carl", "poul", "georg", "frans", "otto", "johan", "magnus",
  ]),
  before: new Set(["kapitel", "del", "bind", "fase", "akt", "sæson", "klasse", "bilag", "afsnit", "side"]),
  after: new Set(),
};

// Christian IX's: a regnal number in the genitive
export const ROMAN_SUFFIXES = ["'s"];

// Words of approximation before a time: klokken cirka 1630
export const ABOUT: ReadonlySet<string> = new Set(["cirka", "ca", "omkring", "ved"]);

// 90'erne, 1990'erne, 80'ernes: the decades
export const DECADE_SUFFIXES = ["ernes", "erne", "s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

// 17.05.2024, 17-05-2024, 17/05/2024: with its year
export const DATE_FORMAT = dateFormat({ separators: "-/.", boundaries: ".,/-", shortYear: false });

// 06.07.16, 15.9.02, den 29.4.: with dots and a two-digit year or none
export const DOTTED_DATE_FORMAT = dateFormat({
  separators: ".",
  boundaries: ".,/-",
  yearRequired: false,
  shortYear: true,
  fullYears: true,
});

// 12 34 56 78, 3529 9660: eight digits, said in pairs
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 2], [2, 2], [2, 2], [2, 2]], separators: " " }),
  phoneFormat({ groups: [[4, 4], [4, 4]], separators: " " }),
];

// What an amount is counted by after a slash: 12 kr./kg, tolv kroner per kilo
export const PER: Readonly<Record<string, string>> = {
  "t": "i timen", "time": "i timen", "h": "i timen", "min": "i minuttet", "s": "i sekundet", "dag": "om dagen",
  "døgn": "i døgnet", "uge": "om ugen", "md.": "om måneden", "måned": "om måneden", "år": "om året",
  "kg": "per kilo", "l": "per liter", "km": "per kilometer", "m": "per meter", "m²": "per kvadratmeter",
  "m2": "per kvadratmeter", "kWh": "per kilowatttime", "person": "per person", "stk.": "per styk",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.", timeSuffixes: [],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, shortSeasons: true, per: PER,
  codeCues: ["nummer", "id"],
  durationCues: ["varede", "varer", "varighed"],
  durationPhrases: ["varighed er", "varighed var", "varighed på", "varigheden er", "varigheden var", "varede kun"],
  minuteWords: ["minutter", "min"],
  versions: new Set(["version", "versionen"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
export const JOINERS: Joiners = {
  point: "punkt", dot: "punktum", range: " til ", by: "gange", score: "-", minus: "minus", plus: "plus",
  fraction: " og ", half: " og en halv", rating: "ud af",
  between: new Map([["mellem", " og "]]),
};

// (*1954): a star before a year in brackets marks a birth
const born = (context: Context): boolean => {
  const head = context.head();
  const tail = context.tail();
  return head[head.length - 1] === "(" && tail.length >= 4 && tail.slice(0, 4).every((c) => isDigit(c));
};

export const SYMBOLS: Readings = {
  "§§": ["paragraffer"],
  "&": ["og"], "€": ["euro"], "$": ["dollar"], "£": ["pund"], "+": ["plus"],
  "=": ["er lig med"], "@": ["snabel-a"], "%": ["procent"], "°": ["grader"], "#": [{ words: "sharp", when: afterNote }, "havelåge"],
  "²": ["i anden"], "π": ["pi"], "×": ["gange"], "½": ["en halv"], "§": ["paragraf"],
  "≥": ["større end eller lig med"],
  "≤": ["mindre end eller lig med"],
  "±": ["plus minus"],
  "+/-": ["plus minus"],
  "*": [
    { words: "gange", when: betweenNumbers },
    { words: "født", when: born },
  ],
  "÷": ["minus"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "mindre end", when: beforeValue }],
  ">": [{ words: "større end", when: comparesName }, { words: "mere end", when: beforeValue }],
  "~": [{ words: "cirka", when: beforeValue }],
  "≈": [{ words: "cirka", when: beforeValue }],
};

// Not right after a number, which reads it as a unit or a scale: mm. is med mere, but 5 mm. millimeter; tre mia. kr.
// is milliarder kroner, but 3 mia. kr. and 80,- kr. are amounts
const SCALE_WORDS: ReadonlySet<string> = new Set(["mio", "mia", "mil", "mill"]);
const notAfterNumber = (context: Context): boolean => {
  const counted = (word: string): boolean => [...word].some((c) => isDigit(c));
  const word = context.before();
  return !counted(word) && !(SCALE_WORDS.has(word) && counted(context.before(2)));
};

// Days of a month, the word before a month abbreviation in a date: 2. jan. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => String(i + 1));

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "nummer", when: beforeNumber }],
    "fig.": [{ words: "figur", when: beforeNumber }],
    "Fig.": [{ words: "figur", when: beforeNumber }],
    "No.": [{ words: "nummer", when: beforeNumber }],
    // Before a number only: f. 1957, s. 12, stk. 2
    "f.": [{ words: "født", when: beforeNumber }],
    "s.": [{ words: "side", when: beforeNumber }],
    "kap.": [{ words: "kapitel", when: beforeNumber }],
    "d.": [{ words: "den", when: beforeNumber }],
    "stk.": [{ words: "stykke", when: beforeNumber }, "styk"],
    "Stk.": [{ words: "Stykke", when: beforeNumber }],
    "S.": [
      { words: "Side", when: beforeNumber },
      { words: "syd", when: afterDegrees },
    ],
    // After degrees: 83° S, 173° 20′ V.
    S: [{ words: "syd", when: afterDegrees }],
    N: [{ words: "nord", when: afterDegrees }],
    "N.": [{ words: "nord", when: afterDegrees }],
    Ø: [{ words: "øst", when: afterDegrees }],
    "Ø.": [{ words: "øst", when: afterDegrees }],
    V: [{ words: "vest", when: afterDegrees }],
    "V.": [{ words: "vest", when: afterDegrees }],
    "p.": [{ words: "side", when: beforeNumber }],
    "str.": [{ words: "størrelse", when: beforeNumber }],
    "kl": [{ words: "klokken", when: beforeNumber }],
    // After pr.: 10.000 kr. pr. kg
    kg: [{ words: "kilo", when: afterAny(["pr", "per"]) }],
    // Before a name: hr. Jensen, Skt. Hans
    "hr.": [{ words: "hr", when: beforeName }],
    "Hr.": [{ words: "hr", when: beforeName }],
    "dr.": [{ words: "doktor", when: beforeName }],
    "Dr.": [{ words: "doktor", when: beforeName }],
    "prof.": [{ words: "professor", when: beforeName }],
    "Prof.": [{ words: "professor", when: beforeName }],
    "Skt.": [{ words: "Sankt", when: beforeName }],
    "Sct.": [{ words: "Sankt", when: beforeName }],
    // After a day: 2. jan. 2003
    "jan.": [{ words: "januar", when: afterAny(DAYS) }],
    "feb.": [{ words: "februar", when: afterAny(DAYS) }],
    "mar.": [{ words: "marts", when: afterAny(DAYS) }],
    "apr.": [{ words: "april", when: afterAny(DAYS) }],
    "jun.": [{ words: "juni", when: afterAny(DAYS) }],
    "jul.": [{ words: "juli", when: afterAny(DAYS) }],
    "aug.": [{ words: "august", when: afterAny(DAYS) }],
    "sep.": [{ words: "september", when: afterAny(DAYS) }],
    "sept.": [{ words: "september", when: afterAny(DAYS) }],
    "okt.": [{ words: "oktober", when: afterAny(DAYS) }],
    "nov.": [{ words: "november", when: afterAny(DAYS) }],
    "dec.": [{ words: "december", when: afterAny(DAYS) }],
    // Not after a number, where they are a unit or a scale: mm. (med mere), tre mia. kr.
    "mm.": [{ words: "med mere", when: notAfterNumber }],
    "mio.": [{ words: "millioner", when: notAfterNumber }],
    "mia.": [{ words: "milliarder", when: notAfterNumber }],
    "mil.": [{ words: "millioner", when: notAfterNumber }],
    "mill.": [{ words: "millioner", when: notAfterNumber }],
    "kr.": [{ words: "kroner", when: notAfterNumber }],
    // Anywhere
    "nr.": ["nummer"],
    "Nr.": ["nummer"],
    "kl.": ["klokken"],
    "Kl.": ["Klokken"],
    "Bl.a.": ["Blandt andet"],
    "bl.a": ["blandt andet"],
    "F.eks.": ["For eksempel"],
    "f.eks": ["for eksempel"],
    "Ca.": ["Cirka"],
    "ca": ["cirka"],
    "hhv.": ["henholdsvis"],
    "a/s": ["aktieselskab"],
    "mdr.": ["måneder"],
    "tsk.": ["teskefuld"],
    "årh.": ["århundrede"],
    "Div.": ["division"],
    "bl.a.": ["blandt andet"],
    "Dvs.": ["Det vil sige"],
    "Adm.": ["Administrerende"],
    "adm.": ["administrerende"],
    "Dvs": ["Det vil sige"],
    "f.eks.": ["for eksempel"],
    "fx": ["for eksempel"],
    "fx.": ["for eksempel"],
    "ca.": ["cirka"],
    "omkr.": ["omkring"],
    "osv.": ["og så videre"],
    "dvs.": ["det vil sige"],
    "pga.": ["på grund af"],
    "jf.": ["jævnfør"],
    "mht.": ["med hensyn til"],
    "iflg.": ["ifølge"],
    "ifm.": ["i forbindelse med"],
    "ift.": ["i forhold til"],
    "vha.": ["ved hjælp af"],
    "inkl.": ["inklusive"],
    "ekskl.": ["eksklusive"],
    "evt.": ["eventuelt"],
    "mv.": ["med videre"],
    "m.v.": ["med videre"],
    "m.m.": ["med mere"],
    "mfl.": ["med flere"],
    "m.fl.": ["med flere"],
    "o.l.": ["og lignende"],
    "ang.": ["angående"],
    "tlf.": ["telefon"],
    "Tlf.": ["Telefon"],
    "pct.": ["procent"],
    "pr.": ["per"],
    "Pr.": ["Per"],
    Fx: ["For eksempel"],
    pct: ["procent"],
    ifm: ["i forbindelse med"],
    "f.Kr.": ["før Kristus"],
    "e.Kr.": ["efter Kristus"],
    "f.v.t.": ["før vor tidsregning"],
    "e.v.t.": ["efter vor tidsregning"],
    "maks.": ["maksimalt"],
    "max.": ["maksimalt"],
    "etc.": ["et cetera"],
    "vs.": ["versus"],
  },
  web: { dot: "punktum", at: "snabel-a", slash: "skråstreg", hyphen: "bindestreg", underscore: "understreg", backslash: "omvendt skråstreg", colon: "kolon", tilde: "tilde",
    digits: ["nul", "en", "to", "tre", "fire", "fem", "seks", "syv", "otte", "ni"],
  },
  closing: new Set(["osv.", "mv.", "m.v.", "m.m.", "mfl.", "m.fl.", "etc.", "pct.", "o.l.", "mm.", "mdr.", "Div.", "årh.", "Ca.", "S.", "N.", "Ø.", "V.", "f.Kr.", "e.Kr.", "f.v.t.", "e.v.t."]),
};
