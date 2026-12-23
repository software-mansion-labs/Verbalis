import { dateFormat, keysOf, notation, suffixFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import { addWeekdays, type Terms } from "../../steps/terms.ts";
import type { Keys } from "../../text/scan.ts";
import type { Context } from "../../text/context.ts";
import { afterAny, beforeName, beforeNumber, beforeValue, comparesName, afterDegrees, besideOther, type Readings, afterNote } from "../../text/readings.ts";
import { isDigit } from "../../text/unicode.ts";
import { Gender, Prime, type Forms, type Joiners } from "../grammar.ts";

export const ONES = [
  "null",   "eins",    "zwei",    "drei",      "vier",      "fünf",      "sechs",    "sieben",    "acht",     "neun",
  "zehn",   "elf",     "zwölf",   "dreizehn",  "vierzehn",  "fünfzehn",  "sechzehn", "siebzehn",  "achtzehn", "neunzehn",
] as const;

export const TENS = ["", "", "zwanzig", "dreißig", "vierzig", "fünfzig", "sechzig", "siebzig", "achtzig", "neunzig"] as const;

export const MONTHS = [
  "Januar", "Februar", "März",      "April",   "Mai",      "Juni",
  "Juli",   "August",  "September", "Oktober", "November", "Dezember",
] as const;

// Ordinal stems which differ from their cardinals: erst, dritt, siebt, acht
export const ORDINAL_STEMS: Readonly<Record<string, string>> = {
  eins: "ers", drei: "drit", sieben: "sieb", acht: "ach",
};

// Currencies, and prices per unit (12 €/m²): their reading after "pro" follows the whole price
export const CURRENCIES: Readonly<Record<string, string>> = {
  "¢": "Cent",
  "€": "Euro", "Euro": "Euro", "EUR": "Euro", "$": "Dollar", "Dollar": "Dollar", "£": "Pfund",
  "CHF": "Franken", "USD": "US-Dollar", "GBP": "Pfund", "PLN": "Złoty",
  "€/m²": "Euro pro Quadratmeter",
  "€/qm": "Euro pro Quadratmeter",
  "€/kWh": "Euro pro Kilowattstunde",
  "€/l": "Euro pro Liter",
  "€/kg": "Euro pro Kilogramm",
  "€/Monat": "Euro pro Monat",
  "€/Jahr": "Euro pro Jahr",
  "€/Tag": "Euro pro Tag",
  "€/Std.": "Euro pro Stunde",
  "€/h": "Euro pro Stunde",
  "€/Stunde": "Euro pro Stunde",
  "€/Nacht": "Euro pro Nacht",
  "€/Person": "Euro pro Person",
  "$/oz": "Dollar pro Unze",
  "Dollar/oz": "Dollar pro Unze",
  "€/Std": "Euro pro Stunde",
  "Euro/Std.": "Euro pro Stunde",
};

export const SCALES: Readonly<Record<string, Forms>> = {
  "Mio.": { one: "Million", many: "Millionen" },        "Million": { one: "Million", many: "Millionen" },
  "Millionen": { one: "Million", many: "Millionen" },   "Mrd.": { one: "Milliarde", many: "Milliarden" },
  "Milliarde": { one: "Milliarde", many: "Milliarden" }, "Milliarden": { one: "Milliarde", many: "Milliarden" },
  "Tsd.": { one: "tausend", many: "tausend" },          "k": { one: "tausend", many: "tausend" },
  // Lowercase, as also written: 2,2 millionen €
  "million": { one: "Million", many: "Millionen" },     "millionen": { one: "Million", many: "Millionen" },
  "milliarde": { one: "Milliarde", many: "Milliarden" }, "milliarden": { one: "Milliarde", many: "Milliarden" },
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "x": { one: "mal", many: "mal" },
  "km": { one: "Kilometer", many: "Kilometer" },       "m": { one: "Meter", many: "Meter" },
  "cm": { one: "Zentimeter", many: "Zentimeter" },     "mm": { one: "Millimeter", many: "Millimeter" },
  "nm": { one: "Nanometer", many: "Nanometer" },       "m²": { one: "Quadratmeter", many: "Quadratmeter" },
  "km²": { one: "Quadratkilometer", many: "Quadratkilometer" }, "m³": { one: "Kubikmeter", many: "Kubikmeter" },
  "ha": { one: "Hektar", many: "Hektar" },             "kg": { one: "Kilogramm", many: "Kilogramm" },
  "g": { one: "Gramm", many: "Gramm" },                "mg": { one: "Milligramm", many: "Milligramm" },
  "t": { one: "Tonne", many: "Tonnen" },               "l": { one: "Liter", many: "Liter" },
  "ml": { one: "Milliliter", many: "Milliliter" },     "TB": { one: "Terabyte", many: "Terabyte" },
  "GB": { one: "Gigabyte", many: "Gigabyte" },         "MB": { one: "Megabyte", many: "Megabyte" },
  "Hz": { one: "Hertz", many: "Hertz" },               "kHz": { one: "Kilohertz", many: "Kilohertz" },
  "MHz": { one: "Megahertz", many: "Megahertz" },      "GHz": { one: "Gigahertz", many: "Gigahertz" },
  "W": { one: "Watt", many: "Watt" },                  "kW": { one: "Kilowatt", many: "Kilowatt" },
  "kWh": { one: "Kilowattstunde", many: "Kilowattstunden" }, "V": { one: "Volt", many: "Volt" },
  "km/h": { one: "Kilometer pro Stunde", many: "Kilometer pro Stunde" }, "°C": { one: "Grad Celsius", many: "Grad Celsius" },
  "°": { one: "Grad", many: "Grad" },                  "h": { one: "Stunde", many: "Stunden" },
  "Std.": { one: "Stunde", many: "Stunden" },          "min": { one: "Minute", many: "Minuten" },
  "Min.": { one: "Minute", many: "Minuten" },          "s": { one: "Sekunde", many: "Sekunden" },
  "Sek.": { one: "Sekunde", many: "Sekunden" },        "ct": { one: "Cent", many: "Cent" },
  "PS": { one: "PS", many: "PS" },
  "kwh": { one: "Kilowattstunde", many: "Kilowattstunden" }, "mv": { one: "Millivolt", many: "Millivolt" },
  "MW": { one: "Megawatt", many: "Megawatt" },         "GW": { one: "Gigawatt", many: "Gigawatt" },
  "MWh": { one: "Megawattstunde", many: "Megawattstunden" }, "GWh": { one: "Gigawattstunde", many: "Gigawattstunden" },
  "TWh": { one: "Terawattstunde", many: "Terawattstunden" },
  // Per unit: 42259/m², 56,3 /km²
  "/m²": { one: "pro Quadratmeter", many: "pro Quadratmeter" }, "/km²": { one: "pro Quadratkilometer", many: "pro Quadratkilometer" },
  "/m³": { one: "pro Kubikmeter", many: "pro Kubikmeter" },
  "µm": { one: "Mikrometer", many: "Mikrometer" },
  "μm": { one: "Mikrometer", many: "Mikrometer" },
  "µg": { one: "Mikrogramm", many: "Mikrogramm" },
  "μg": { one: "Mikrogramm", many: "Mikrogramm" },
  "cm²": { one: "Quadratzentimeter", many: "Quadratzentimeter" },
  "mm²": { one: "Quadratmillimeter", many: "Quadratmillimeter" },
  "cm³": { one: "Kubikzentimeter", many: "Kubikzentimeter" },
  "ft": { one: "Fuß", many: "Fuß" },
  "mV": { one: "Millivolt", many: "Millivolt" },
  "kV": { one: "Kilovolt", many: "Kilovolt" },
  "mA": { one: "Milliampere", many: "Milliampere" },
  "°F": { one: "Grad Fahrenheit", many: "Grad Fahrenheit" },
  "″": { one: "Zoll", many: "Zoll" },
  "MEUR": { one: "Millionen Euro", many: "Millionen Euro" },
  "mEUR": { one: "Millionen Euro", many: "Millionen Euro" },
  "Km": { one: "Kilometer", many: "Kilometer" },
  "KM": { one: "Kilometer", many: "Kilometer" },
  "KG": { one: "Kilogramm", many: "Kilogramm" },
  "dB": { one: "Dezibel", many: "Dezibel" },
  "db": { one: "Dezibel", many: "Dezibel" },
  "qm": { one: "Quadratmeter", many: "Quadratmeter" },
  "TL": { one: "Teelöffel", many: "Teelöffel" },
  "EL": { one: "Esslöffel", many: "Esslöffel" },
  "St.": { one: "Stück", many: "Stück" },
  "Stk.": { one: "Stück", many: "Stück" },
  "Stk": { one: "Stück", many: "Stück" },
  "gr.": { one: "Gramm", many: "Gramm" },
  "Vol.%": { one: "Volumenprozent", many: "Volumenprozent" },
  "Vol.-%": { one: "Volumenprozent", many: "Volumenprozent" },
  "mmHg": { one: "Millimeter Quecksilbersäule", many: "Millimeter Quecksilbersäule" },
  "mah": { one: "Milliamperestunde", many: "Milliamperestunden" },
  "mAh": { one: "Milliamperestunde", many: "Milliamperestunden" },
  "Wh": { one: "Wattstunde", many: "Wattstunden" },
  "L": { one: "Liter", many: "Liter" },
  "Mm": { one: "Millimeter", many: "Millimeter" },
  "° C": { one: "Grad Celsius", many: "Grad Celsius" },
  "° F": { one: "Grad Fahrenheit", many: "Grad Fahrenheit" },
  "l/m²": { one: "Liter pro Quadratmeter", many: "Liter pro Quadratmeter" },
  "m³/h": { one: "Kubikmeter pro Stunde", many: "Kubikmeter pro Stunde" },
  "m3/h": { one: "Kubikmeter pro Stunde", many: "Kubikmeter pro Stunde" },
  "Gbit/s": { one: "Gigabit pro Sekunde", many: "Gigabit pro Sekunde" },
  "GBit/s": { one: "Gigabit pro Sekunde", many: "Gigabit pro Sekunde" },
  "Gb/s": { one: "Gigabit pro Sekunde", many: "Gigabit pro Sekunde" },
  "Mbit/s": { one: "Megabit pro Sekunde", many: "Megabit pro Sekunde" },
  "kWh/Jahr": { one: "Kilowattstunden pro Jahr", many: "Kilowattstunden pro Jahr" },
  "Bq/kg": { one: "Becquerel pro Kilogramm", many: "Becquerel pro Kilogramm" },
  "cd/m²": { one: "Candela pro Quadratmeter", many: "Candela pro Quadratmeter" },
  "µg/kg": { one: "Mikrogramm pro Kilogramm", many: "Mikrogramm pro Kilogramm" },
  "μg/kg": { one: "Mikrogramm pro Kilogramm", many: "Mikrogramm pro Kilogramm" },
  "/min": { one: "pro Minute", many: "pro Minute" },
  "St": { one: "Stück", many: "Stück" },
};

export const FRACTIONS: Fractions = {
  "1/2": "ein halb", "1/3": "ein Drittel", "2/3": "zwei Drittel", "1/4": "ein Viertel",
  "3/4": "drei Viertel",
};

// Words after a fraction which mark it as one: 2/3 der
export const FRACTION_WORDS: ReadonlySet<string> = new Set(["der", "des", "eines", "einer", "aller"]);

// Determiners after which an ordinal takes a weak ending: am dritten, der dritte (nominative)
export const WEAK: ReadonlySet<string> = new Set([
  "den", "dem", "des", "am", "im", "vom", "zum", "zur", "beim", "ins", "diesem", "diesen", "dieses",
  "jedem", "jeden", "einen", "einem", "einer", "eines", "keinen", "keinem", "keiner", "keines",
  "meinen", "meinem", "meiner", "seinen", "seinem", "seiner", "ihren", "ihrem", "ihrer", "unseren",
  "unserem", "unserer",
]);
export const WEAK_NOMINATIVE: ReadonlySet<string> = new Set([
  "der", "die", "das", "diese", "dieser", "jede", "jeder", "jedes", "eine", "keine", "meine", "seine",
  "ihre", "unsere",
]);

// Weekdays, which pass the ending of "am" before them to a date: am Mittwoch (23. September), am Samstag, 8.2.2020
export const WEEKDAYS: readonly string[] = [
  "montag", "dienstag", "mittwoch", "donnerstag", "freitag", "samstag", "sonntag",
];

// ein-words, after which an ordinal takes a mixed ending: ein zweiter, ein drittes
export const MIXED: ReadonlySet<string> = new Set([
  "ein", "kein", "mein", "dein", "sein", "ihr", "unser", "euer",
]);

// Words after which an amount stays in the nominative: ist 1 Euro, als 1 Euro, aber 1 Euro ist
export const NOMINATIVE_WORDS: ReadonlySet<string> = new Set([
  "ist", "sind", "war", "waren", "wird", "werden", "wurde", "wurden", "bleibt", "blieb", "sei", "seien",
  "wäre", "als", "wie", "und", "oder", "pro", "je", "mal", "aber", "denn", "sondern", "doch", "dass",
  "weil", "wenn", "ob", "obwohl", "da", "damit", "sodass",
]);

// Prepositions by the case they govern
export const DATIVE: ReadonlySet<string> = new Set([
  "mit", "nach", "bei", "seit", "von", "zu", "aus", "gegenüber", "in", "an", "auf", "unter", "über",
  "vor", "hinter", "neben", "zwischen", "ab",
]);
export const ACCUSATIVE: ReadonlySet<string> = new Set(["für", "durch", "gegen", "ohne", "um", "bis"]);
export const GENITIVE: ReadonlySet<string> = new Set([
  "wegen", "während", "trotz", "statt", "innerhalb", "außerhalb",
]);

// Words before a date (am 12. 3., Freitag, 7. 6. 2019), and before a year (im Jahr 1945, and months)
export const DATE_CUES: ReadonlySet<string> = new Set([
  "am", "vom", "zum", "bis", "ab", "seit", "den", "der", "termin", "termine", "montag", "dienstag", "mittwoch",
  "donnerstag", "freitag", "samstag", "sonntag",
]);
// Words before a code, whose digits read one by one even in groups: Code 302 118
export const CODE_WORDS: ReadonlySet<string> = new Set(["code", "pin", "tan"]);
// Words before a version or a section number, which is never a date: Version 3.8.10, Kapitel 7.1.12, § 4.1.12 (already
// read as "Paragraf"), Nr. 1.2.13 (already read as "Nummer")
export const VERSION_WORDS: ReadonlySet<string> = new Set([
  "version", "paragraph", "paragraf", "paragrafen", "abschnitt", "kapitel", "nummer", "artikel", "absatz",
  "ziffer", "anhang", "auflage", "release", "update",
]);
export const YEAR_CUES: ReadonlySet<string> = new Set([
  "jahr", "jahre", "jahren", "im", "seit", "bis", "von", "ab", "anfang", "ende", "mitte", "sommer",
  "winter", "frühjahr", "herbst", "frühling", "anno", "januar", "februar", "märz", "april", "mai",
  "juni", "juli", "august", "september", "oktober", "november", "dezember",
]);

// Nouns which stay singular after a number: 1500 Stück. Like plural nouns, they make a 4-digit number a count.
export const MEASURE_WORDS: ReadonlySet<string> = new Set([
  "Stück", "Mal", "Prozent", "Grad", "Euro", "Dollar", "Pfund", "Kilo", "Gramm", "Paar", "Cent",
  "Franken",
]);

// Noun gender by ending: the exceptions that matter after numbers (matched as compound endings), then the rules
export const GENDERS: ReadonlyArray<readonly [string, Gender]> = [
  ["jahrhundert", Gender.NEUTER], ["jahrtausend", Gender.NEUTER], ["semester", Gender.NEUTER],
  ["mitglied", Gender.NEUTER],    ["kapitel", Gender.NEUTER],     ["quartal", Gender.NEUTER],
  ["prozent", Gender.NEUTER],     ["zimmer", Gender.NEUTER],      ["rennen", Gender.NEUTER],
  ["person", Gender.FEMININE],    ["gramm", Gender.NEUTER],       ["stück", Gender.NEUTER],
  ["spiel", Gender.NEUTER],       ["leben", Gender.NEUTER],       ["liter", Gender.MASCULINE],
  ["meter", Gender.MASCULINE],    ["monat", Gender.MASCULINE],    ["kunde", Gender.MASCULINE],
  ["junge", Gender.MASCULINE],    ["kilo", Gender.NEUTER],        ["jahr", Gender.NEUTER],
  ["kind", Gender.NEUTER],        ["glas", Gender.NEUTER],        ["haus", Gender.NEUTER],
  ["land", Gender.NEUTER],        ["buch", Gender.NEUTER],        ["bild", Gender.NEUTER],
  ["ende", Gender.NEUTER],        ["pfund", Gender.NEUTER],       ["euro", Gender.MASCULINE],
  ["name", Gender.MASCULINE],     ["käse", Gender.MASCULINE],     ["grad", Gender.MASCULINE],
  ["mal", Gender.NEUTER],         ["tor", Gender.NEUTER],         ["ei", Gender.NEUTER],
];
export const FEMININE_ENDINGS = [
  "e", "ung", "heit", "keit", "schaft", "ion", "tät", "ik", "ur", "enz", "anz", "ei", "in", "ie",
];
export const NEUTER_ENDINGS = ["chen", "lein", "ment", "um", "tum", "ma", "o"];

// Ludwig XIV. (der Vierzehnte), Kapitel III (drei), im XX. Jahrhundert (zwanzigsten)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "ludwig", "karl", "friedrich", "wilhelm", "heinrich", "otto", "rudolf", "albrecht", "maximilian", "ferdinand",
    "leopold", "joseph", "franz", "georg", "eduard", "richard", "johannes", "paul", "benedikt", "leo", "pius",
    "gregor", "klemens", "innozenz", "elisabeth", "katharina", "maria", "viktoria", "philipp", "napoleon",
    "alexander", "nikolaus", "peter", "iwan", "konstantin", "ramses", "elizabeth", "gustav", "thutmosis", "alfonso",
    "charles", "victoria", "catherine", "mary", "george", "edward", "henry", "william", "louis", "john", "philip",
    "frederick", "nicholas",
  ]),
  before: new Set([
    "kapitel", "teil", "band", "buch", "akt", "szene", "abschnitt", "artikel", "anhang", "phase", "stufe", "klasse",
    "staffel", "folge", "runde", "typ", "liga",
  ]),
  after: new Set([
    "jahrhundert", "jahrhunderts", "jahrhunderte", "jahrhunderten", "jahrtausend", "jahrtausends", "weltkrieg",
    "weltkriegs", "weltkrieges", "vatikanische", "vatikanischen",
  ]),
};

// Names with a regnal number which are feminine: Elisabeth die Zweite
export const FEMININE_NAMES: ReadonlySet<string> = new Set([
  "elisabeth", "elizabeth", "katharina", "maria", "viktoria", "victoria", "catherine", "mary",
]);
// Titles between a regnal name and the word which gives it its case: von Papst Pius VI.
export const TITLES: ReadonlySet<string> = new Set([
  "papst", "kaiser", "kaiserin", "könig", "königin", "zar", "zarin", "herzog", "fürst", "prinz", "pharao",
]);

// --- Notation: how numbers are written ---
// Words of a text about time, which make its 3'16" minutes and seconds, and a lone 25″ seconds
export const PRIME_CUES: ReadonlySet<string> = new Set([
  "zeit", "lauf", "rennen", "rekord", "etappe", "vorsprung", "rückstand", "bestzeit", "marathon",
  "minuten", "sekunden", "sieger", "siegerin", "gesamtwertung", "lief", "laufen", "gelaufen",
]);

// Words around a 6'2" which make it feet and inches: Er ist 6'2" groß
export const HEIGHT_CUES: ReadonlySet<string> = new Set(["groß", "größe", "misst", "körpergröße"]);

// A time or a height written with prime marks: hours, minutes, seconds, and tenths to thousandths of a second; feet
// and inches
export const PRIME_UNITS: Readonly<Record<Prime, Forms>> = {
  [Prime.HOUR]: { one: "Stunde", many: "Stunden" }, [Prime.MINUTE]: { one: "Minute", many: "Minuten" },
  [Prime.SECOND]: { one: "Sekunde", many: "Sekunden" }, [Prime.FOOT]: UNITS["ft"], [Prime.INCH]: UNITS["″"],
};
export const SECOND_FRACTIONS = ["Zehntel", "Hundertstel", "Tausendstel"] as const;

// Words after hours, minutes, and seconds, which the reading says: 02:02:23 Uhr, 13:46:36 Stunden
export const SECONDS_SUFFIXES: Keys = ["Uhr", "Stunden", "Std.", "h"];

// What an amount is counted by after a slash (pro and the singular): 12 €/kg, zwölf Euro pro Kilogramm
export const PER: Readonly<Record<string, string>> = {
  h: "pro Stunde", "Std.": "pro Stunde", Stunde: "pro Stunde", min: "pro Minute", "Min.": "pro Minute",
  s: "pro Sekunde", sec: "pro Sekunde", "Sek.": "pro Sekunde", Tag: "pro Tag", Woche: "pro Woche", Monat: "pro Monat",
  "Mon.": "pro Monat", Jahr: "pro Jahr", kg: "pro Kilogramm", g: "pro Gramm", t: "pro Tonne", l: "pro Liter",
  L: "pro Liter", ml: "pro Milliliter", km: "pro Kilometer", m: "pro Meter", "m²": "pro Quadratmeter",
  m2: "pro Quadratmeter", qm: "pro Quadratmeter", "m³": "pro Kubikmeter", m3: "pro Kubikmeter", ha: "pro Hektar",
  kWh: "pro Kilowattstunde", MWh: "pro Megawattstunde", oz: "pro Unze", Person: "pro Person", "Stück": "pro Stück",
  "St.": "pro Stück", Pack: "pro Packung",
};

export const NOTATION = notation({
  groupSeparators: ".   '’", decimalSeparators: ",.", timeSeparators: ":.", timeSuffixes: ["Uhr"],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, shortSeasons: true, per: PER,
  codeCues: ["nummer", "fall", "rechnung", "zahlung", "referenz", "id", "pin", "tan", "code"],
  durationCues: ["dauer", "lang"],
  durationPhrases: ["dauer beträgt", "dauer betrug", "dauer ist", "dauer war", "dauerte nur", "dauerte knapp",
                    "dauerte rund", "dauerte genau"],
  minuteWords: ["Minuten", "Min", "min"],
  versions: new Set(["version", "release", "update"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2
export const JOINERS: Joiners = {
  point: "Punkt", dot: "Punkt", range: " bis ", by: "mal", score: " zu ", minus: "minus", plus: "plus",
  fraction: " ", rating: "von",
  between: new Map([["zwischen", " und "]]),
};

// Starts of words of sport, which make a pair like a clock time a score: mit 31:32 (15:21) (fünfzehn zu einundzwanzig)
export const SPORT_WORDS: Keys = [
  "spiel", "halbzeit", "tore", "treffer", "sieg", "verlor", "niederlage", "führ", "liga", "mannschaft",
  "punkte", "satz", "handball", "fußball", "gewann", "partie", "pause", "endstand", "heimniederlage",
  "heimsieg", "auswärts", "unterlag",
];

// Words before a clock time: um 15:21
export const TIME_WORDS: ReadonlySet<string> = new Set(["um", "ab", "bis", "von", "zwischen", "gegen"]);

// 1.5.2024, 1.5., 12. 3.: the year is optional, a dot closes the month
export const DATE_FORMAT = dateFormat({
  separators: ".", boundaries: ".,", yearRequired: false, closingSeparator: true, spaced: true,
});

// 90er, 90ern, 90ers
export const DECADE_SUFFIXES = ["er", "ern", "ers"];

// Ordinal endings written after the digits: am 3ten, zum 20sten, dem 121tem
export const ORDINAL_SUFFIXES: Keys = ["te", "ten", "tem", "ter", "tes", "ste", "sten", "stem", "ster", "stes"];
export const DECADE_FORMAT = suffixFormat({ boundaries: ".,-" });

// Words before "§" which take its plural: im § 5 (in dem Paragrafen)
const PARAGRAPH_PLURALS: ReadonlySet<string> = new Set([
  "im", "vom", "zum", "beim", "dem", "des", "den",
]);

export const SYMBOLS: Readings = {
  "&": ["und"],       "€": ["Euro"],      "$": ["Dollar"],    "£": ["Pfund"],    "+": ["plus"],
  "=": ["gleich"],    "@": ["at"],        "%": ["Prozent"],   "°": ["Grad"],     "#": [{ words: "Sharp", when: afterNote }, "Hashtag"],
  "²": ["Quadrat"],   "³": ["hoch drei"], "¹": ["hoch eins"], "π": ["Pi"],       "×": ["mal"], "÷": ["geteilt durch"],
  "½": ["ein halb"],  "§§": ["Paragrafen"], "§": [{ words: "Paragrafen", when: afterAny([...PARAGRAPH_PLURALS]) }, "Paragraf"],
  "≥": ["größer oder gleich"],
  "≤": ["kleiner oder gleich"],
  "±": ["plus minus"],
  "+/-": ["plus minus"],
  // Only before a number: p<0.05, ~$145, but <i>, ->, Año~
  "<": [{ words: "kleiner als", when: comparesName }, { words: "weniger als", when: beforeValue }],
  ">": [{ words: "größer als", when: comparesName }, { words: "mehr als", when: beforeValue }],
  "~": [{ words: "ungefähr", when: beforeValue }],
  "≈": [{ words: "ungefähr", when: beforeValue }],
};

// Days of a month, the word before a month abbreviation in a date: 2. Jan. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => [String(i + 1), String(i + 1).padStart(2, "0")]).flat();

// Places and saints after St., read Sankt even after a number: 3 St. Gallen
const SAINTS: ReadonlySet<string> = new Set([
  "Andreasberg", "Anton", "Augustin", "Blasien", "Florian", "Gallen", "Georg", "Georgen", "Gilgen", "Goar",
  "Goarshausen", "Gotthard", "Ingbert", "Jakob", "Johann", "Lambrecht", "Leonhard", "Lorenz", "Lorenzen",
  "Margarethen", "Marien", "Martin", "Michael", "Moritz", "Nikolaus", "Pauli", "Peter", "Petersburg", "Pölten",
  "Ulrich", "Valentin", "Veit", "Vith", "Wendel", "Wolfgang"
]);

// St. Pauli: Sankt before a name, but not after a number (5 St. Äpfel counts pieces) unless it's a known saint
function saint(context: Context): boolean {
  const before = context.before();
  return beforeName(context) && (before === "" || !isDigit(before.at(-1)!) || SAINTS.has(context.after()));
}

// The weekdays, by their abbreviations
const WEEKDAY_ABBREVIATIONS: ReadonlyArray<readonly [string, string]> = [
  ["Mo", "Montag"], ["Di", "Dienstag"], ["Mi", "Mittwoch"], ["Do", "Donnerstag"], ["Fr", "Freitag"],
  ["Sa", "Samstag"], ["So", "Sonntag"],
];

// A weekday after bis, ab, am, or seit, before a date, or beside another: bis Fr., am Mo. 5. Mai, Mo.-Fr., Sa.
const afterWeekdayWord = afterAny(["bis", "ab", "am", "seit"]);
const besideWeekday = besideOther(WEEKDAY_ABBREVIATIONS);
function weekday(context: Context): boolean {
  return afterWeekdayWord(context) || beforeNumber(context) || besideWeekday(context);
}

const TERMS_BASE: Terms = {
  abbreviations: {
    // A compass point after degrees: 35° N
    N: [{ words: "Nord", when: afterDegrees }],
    S: [{ words: "Süd", when: afterDegrees }],
    O: [{ words: "Ost", when: afterDegrees }],
    E: [{ words: "Ost", when: afterDegrees }],
    W: [{ words: "West", when: afterDegrees }],
    "vs.": ["gegen"],
    "#": [{ words: "Nummer", when: beforeNumber }],
    "No.": [{ words: "Nummer", when: beforeNumber }],
    // Before a number only: Abs. 5
    "Abs.": [{ words: "Absatz", when: beforeNumber }],
    "Nr.": ["Nummer"],
    "Tel.": ["Telefon"],
    "i.V.m.": ["in Verbindung mit"],
    "incl.": ["inklusive"],
    "St.": [{ words: "Sankt", when: saint }],
    "S.": [{ words: "Seite", when: beforeNumber }],
    "Art.": [{ words: "Artikel", when: beforeNumber }],
    "Kap.": [{ words: "Kapitel", when: beforeNumber }],
    "Bd.": [{ words: "Band", when: beforeNumber }],
    // After a day: 2. Jan. 2003
    "Jan.": [{ words: "Januar", when: afterAny(DAYS) }],
    "Feb.": [{ words: "Februar", when: afterAny(DAYS) }],
    "Mär.": [{ words: "März", when: afterAny(DAYS) }],
    "Apr.": [{ words: "April", when: afterAny(DAYS) }],
    "Jun.": [{ words: "Juni", when: afterAny(DAYS) }],
    "Jul.": [{ words: "Juli", when: afterAny(DAYS) }],
    "Aug.": [{ words: "August", when: afterAny(DAYS) }],
    "Sep.": [{ words: "September", when: afterAny(DAYS) }],
    "Sept.": [{ words: "September", when: afterAny(DAYS) }],
    "Okt.": [{ words: "Oktober", when: afterAny(DAYS) }],
    "Nov.": [{ words: "November", when: afterAny(DAYS) }],
    "Dez.": [{ words: "Dezember", when: afterAny(DAYS) }],
    "jan.": [{ words: "Januar", when: afterAny(DAYS) }],
    "feb.": [{ words: "Februar", when: afterAny(DAYS) }],
    "mär.": [{ words: "März", when: afterAny(DAYS) }],
    "apr.": [{ words: "April", when: afterAny(DAYS) }],
    "jun.": [{ words: "Juni", when: afterAny(DAYS) }],
    "jul.": [{ words: "Juli", when: afterAny(DAYS) }],
    "aug.": [{ words: "August", when: afterAny(DAYS) }],
    "sep.": [{ words: "September", when: afterAny(DAYS) }],
    "sept.": [{ words: "September", when: afterAny(DAYS) }],
    "okt.": [{ words: "Oktober", when: afterAny(DAYS) }],
    "nov.": [{ words: "November", when: afterAny(DAYS) }],
    "dez.": [{ words: "Dezember", when: afterAny(DAYS) }],
    // Anywhere
    "ca.": ["circa"],
    "z.B.": ["zum Beispiel"],
    "z. B.": ["zum Beispiel"],
    "d.h.": ["das heißt"],
    "d. h.": ["das heißt"],
    "bzw.": ["beziehungsweise"],
    "usw.": ["und so weiter"],
    "u.a.": ["unter anderem"],
    "u. a.": ["unter anderem"],
    "z.T.": ["zum Teil"],
    "z. T.": ["zum Teil"],
    "ggf.": ["gegebenenfalls"],
    "evtl.": ["eventuell"],
    "inkl.": ["inklusive"],
    "vgl.": ["vergleiche"],
    "etc.": ["et cetera"],
    "Dr.": ["Doktor"],
    "Prof.": ["Professor"],
    "Mr.": ["Mister"],
    "Mrs.": ["Misses"],
    "Ms.": ["Miss"],
    "MwSt.": ["Mehrwertsteuer"],
    "Mwst.": ["Mehrwertsteuer"],
    "Abb.": ["Abbildung"],
    "Fig.": [{ words: "Figur", when: beforeNumber }],
    "gem.": ["gemäß"],
    "a. M.": ["am Main"],
    "a.M.": ["am Main"],
    "mind.": ["mindestens"],
    "Az.": ["Aktenzeichen"],
    "v. Chr.": ["vor Christus"],
    "n. Chr.": ["nach Christus"],
    "Vj.": ["Vorjahr"],
    "Jahrb.": ["Jahrbuch"],
    "erm.": ["ermäßigt"],
    "rel.": ["relative"],
    "Jg.": ["Jahrgang"],
    "Tbl.": ["Tablette"],
    "tgl.": ["täglich"],
    "Str.": ["Straße"],
    "Hr.": ["Herr"],
    "Kpt.": ["Kapitän"],
    "Vorauss.": [{ words: "Voraussichtliche", when: beforeName }, "Voraussichtlich"],
    "vorauss.": [{ words: "voraussichtliche", when: beforeName }, "voraussichtlich"],
    // Before a name: Mt. Everest
    "Mt.": [{ words: "Mount", when: beforeName }],
    // Freitag after bis, Frau before a name: Fr. Lopez ist bis Fr. im Urlaub
    "Mo.": [{ words: "Montag", when: weekday }],
    "Di.": [{ words: "Dienstag", when: weekday }],
    "Mi.": [{ words: "Mittwoch", when: weekday }],
    "Do.": [{ words: "Donnerstag", when: weekday }],
    "Fr.": [{ words: "Freitag", when: weekday }, { words: "Frau", when: beforeName }],
    "Sa.": [{ words: "Samstag", when: weekday }],
    "So.": [{ words: "Sonntag", when: weekday }],
  },
  web: { dot: "Punkt", at: "at", slash: "Schrägstrich", hyphen: "Bindestrich", underscore: "Unterstrich", backslash: "Backslash", colon: "Doppelpunkt", tilde: "Tilde",
    digits: ["null", "eins", "zwei", "drei", "vier", "fünf", "sechs", "sieben", "acht", "neun"],
  },
  closing: new Set(["usw.", "etc."]),
  suffixes: [["str.", "straße"], ["pl.", "platz"]],
};

export const TERMS: Terms = (() => {
  const abbreviations: Record<string, Readings[string]> = { ...TERMS_BASE.abbreviations };
  const closing = new Set(TERMS_BASE.closing);
  addWeekdays(abbreviations, closing, WEEKDAY_ABBREVIATIONS, "", " bis ");
  return { ...TERMS_BASE, abbreviations, closing };
})();
