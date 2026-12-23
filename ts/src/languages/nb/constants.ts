import { dateFormat, keysOf, notation, phoneFormat, suffixFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { afterAny, afterDigit, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Readings, afterNote } from "../../text/readings.ts";
import type { Forms, Joiners } from "../grammar.ts";

// The modern counting, which Språkrådet recommends: sju, tjue, tjueen
export const ONES = [
  "null", "en",     "to",   "tre",     "fire",    "fem",    "seks",    "sju",    "åtte",  "ni",
  "ti",   "elleve", "tolv", "tretten", "fjorten", "femten", "seksten", "sytten", "atten", "nitten",
] as const;

export const TENS = ["", "", "tjue", "tretti", "førti", "femti", "seksti", "sytti", "åtti", "nitti"] as const;

// The ordinals of 1 to 19, which the ordinals of larger numbers end in: tjueførste, hundre og tredje
export const ORDINAL_ONES = [
  "nullte",    "første",   "andre",     "tredje",   "fjerde",   "femte",    "sjette",
  "sjuende",   "åttende",  "niende",    "tiende",   "ellevte",  "tolvte",   "trettende",
  "fjortende", "femtende", "sekstende", "syttende", "attende",  "nittende",
] as const;

export const MONTHS = [
  "januar", "februar", "mars",      "april",   "mai",      "juni",
  "juli",   "august",  "september", "oktober", "november", "desember",
] as const;

// Currencies, with the word for a hundredth of them, if Norwegian says one: 49,50 kroner, førtini kroner og femti øre
export interface Currency {
  readonly noun: Forms;
  readonly hundredth: string;
}

const KRONE: Currency = { noun: { one: "krone", many: "kroner" }, hundredth: "øre" };
const EURO: Currency = { noun: { one: "euro", many: "euro" }, hundredth: "cent" };
const DOLLAR: Currency = { noun: { one: "dollar", many: "dollar" }, hundredth: "cent" };
const POUND: Currency = { noun: { one: "pund", many: "pund" }, hundredth: "" };

export const CURRENCIES: Readonly<Record<string, Currency>> = {
  "¢": { noun: { one: "cent", many: "cent" }, hundredth: "" },
  "kr": KRONE,      "kr.": KRONE,      "kroner": KRONE,   "NOK": KRONE,
  "€": EURO,        "euro": EURO,      "EUR": EURO,       "$": DOLLAR,
  "dollar": DOLLAR, "USD": DOLLAR,     "£": POUND,        "GBP": POUND,
  "SEK": { noun: { one: "svensk krone", many: "svenske kroner" }, hundredth: "øre" },
  "DKK": { noun: { one: "dansk krone", many: "danske kroner" }, hundredth: "øre" },
};

const MILLION: Forms = { one: "million", many: "millioner" };
const MILLIARD: Forms = { one: "milliard", many: "milliarder" };
const BILLION: Forms = { one: "billion", many: "billioner" };

export const SCALES: Readonly<Record<string, Forms>> = {
  "million": MILLION,   "millioner": MILLION,   "mill.": MILLION, "mill": MILLION, "mln.": MILLION,
  "milliard": MILLIARD, "milliarder": MILLIARD, "mrd.": MILLIARD, "mrd": MILLIARD,
  "billion": BILLION,   "billioner": BILLION,   "k": { one: "tusen", many: "tusen" },
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "mAh": { one: "milliamperetime", many: "milliamperetimer" },
  "x": { one: "gang", many: "ganger" },
  "s": { one: "sekund", many: "sekunder" },
  "h": { one: "time", many: "timer" },
  "°F": { one: "grad fahrenheit", many: "grader fahrenheit" },
  "km": { one: "kilometer", many: "kilometer" },     "m": { one: "meter", many: "meter" },
  "cm": { one: "centimeter", many: "centimeter" },   "mm": { one: "millimeter", many: "millimeter" },
  "m²": { one: "kvadratmeter", many: "kvadratmeter" }, "m2": { one: "kvadratmeter", many: "kvadratmeter" },
  "kvm": { one: "kvadratmeter", many: "kvadratmeter" }, "km²": { one: "kvadratkilometer", many: "kvadratkilometer" },
  "m³": { one: "kubikkmeter", many: "kubikkmeter" }, "ha": { one: "hektar", many: "hektar" },
  "kg": { one: "kilo", many: "kilo" },               "g": { one: "gram", many: "gram" },
  "mg": { one: "milligram", many: "milligram" },     "l": { one: "liter", many: "liter" },
  "dl": { one: "desiliter", many: "desiliter" },     "cl": { one: "centiliter", many: "centiliter" },
  "ml": { one: "milliliter", many: "milliliter" },   "TB": { one: "terabyte", many: "terabyte" },
  "GB": { one: "gigabyte", many: "gigabyte" },       "MB": { one: "megabyte", many: "megabyte" },
  "Hz": { one: "hertz", many: "hertz" },             "W": { one: "watt", many: "watt" },
  "kW": { one: "kilowatt", many: "kilowatt" },       "MW": { one: "megawatt", many: "megawatt" },
  "GW": { one: "gigawatt", many: "gigawatt" },       "kWh": { one: "kilowattime", many: "kilowattimer" },
  "MWh": { one: "megawattime", many: "megawattimer" }, "GWh": { one: "gigawattime", many: "gigawattimer" },
  "TWh": { one: "terawattime", many: "terawattimer" }, "V": { one: "volt", many: "volt" },
  "km/t": { one: "kilometer i timen", many: "kilometer i timen" }, "km/h": { one: "kilometer i timen", many: "kilometer i timen" },
  "°C": { one: "grad celsius", many: "grader celsius" }, "° C": { one: "grad celsius", many: "grader celsius" },
  "°": { one: "grad", many: "grader" },              "min": { one: "minutt", many: "minutter" },
  // 52°S, 30° N: a latitude or a longitude
  "°N": { one: "grad nord", many: "grader nord" }, "° N": { one: "grad nord", many: "grader nord" },
  "°S": { one: "grad sør", many: "grader sør" }, "° S": { one: "grad sør", many: "grader sør" },
  "°Ø": { one: "grad øst", many: "grader øst" }, "° Ø": { one: "grad øst", many: "grader øst" },
  "°V": { one: "grad vest", many: "grader vest" }, "° V": { one: "grad vest", many: "grader vest" },
  "sek": { one: "sekund", many: "sekunder" },        "hk": { one: "hestekraft", many: "hestekrefter" },
  "dB": { one: "desibel", many: "desibel" },         "µg": { one: "mikrogram", many: "mikrogram" },
  "μg": { one: "mikrogram", many: "mikrogram" },     "gr.": { one: "grad", many: "grader" },
  "pst": { one: "prosent", many: "prosent" },        "pst.": { one: "prosent", many: "prosent" },
  "kcal": { one: "kilokalori", many: "kilokalorier" }, "Mbps": { one: "megabit per sekund", many: "megabit per sekund" },
  "Gwh": { one: "gigawattime", many: "gigawattimer" },
};

export const FRACTIONS: Fractions = {
  "1/2": "en halv", "1/4": "en kvart", "3/4": "tre kvart",
  // Names: 24/7 (all the time), 7/11 (the shop), 9/11 (the attacks)
  "24/7": "tjuefire sju", "7/11": "sju elleve", "9/11": "ni elleve",
};

// Words before numbers joined by a slash, which number something: sak 6/15, gnr 26/51
export const SLASH_WORDS: ReadonlySet<string> = new Set([
  "sak", "gnr", "gnr.", "bnr", "bnr.", "nummer", "nr", "nr.", "gårdsnummer", "bruksnummer", // as terms read gnr, bnr
]);

// Days before a date written with a slash: tirsdag 6/11
export const WEEKDAYS: ReadonlySet<string> = new Set([
  "mandag", "tirsdag", "onsdag", "torsdag", "fredag", "lørdag", "søndag",
]);

// Words before a rating written with a slash: fikk 5/5, med 8/10, fem av fem
export const RATING_WORDS: ReadonlySet<string> = new Set(["fikk", "får", "fått", "ga", "gav", "gir", "med"]);

// Words before an ordinal which make it one even before a capital: den 165. Rørosmartnan
export const ARTICLES: ReadonlySet<string> = new Set(["den", "det", "de"]);

// Words before a clock time written with a dot and a one-digit hour: klokka 8.30, fra 8.00, mandag 9.15
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "kl", "kl.", "klokka", "klokken", "klokke", "fra", "til", "mellom", "og", "ved", "rundt", "omkring", "før",
  "etter", "innen", "siden", "fram", "frem", "inntil", "tiden", "tida", "avgang", "mandag", "tirsdag",
  "onsdag", "torsdag", "fredag", "lørdag", "søndag",
]);

// Compass letters after a coordinate: 86°34'N, 31°16'30V
export const COMPASS: Readonly<Record<string, string>> = {
  "N": "nord", "S": "sør", "Ø": "øst", "V": "vest", "E": "øst", "W": "vest",
};

// '70s, 90's, 1950s-tallet: an English decade, syttitallet
export const DECADE_SUFFIXES = ["s-tallet", "s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

// Words before a year: i 1843, ca. 1830 (a year before 1900 that could be a clock time needs one)
export const YEAR_WORDS: ReadonlySet<string> = new Set([
  "i", "år", "året", "fra", "til", "ca", "cirka", "siden", "før", "etter", "innen", "inntil", "rundt",
  "omkring", "mellom", "og", "høsten", "våren", "sommeren", "vinteren",
]);

// Words before an hour which "kl. 15." closes with a dot: not an ordinal
export const CLOCK_WORDS: ReadonlySet<string> = new Set(["kl", "kl.", "klokka", "klokken", "klokke"]);

// Words after a number of minutes and seconds written with a dot: 22.46 minutter is a duration, not a clock time
export const DURATION_WORDS: ReadonlySet<string> = new Set([
  "min", "min.", "minutt", "minutter", "sek", "sek.", "sekund", "sekunder",
]);

// Nouns of the neuter gender which a 1 counts: ett år, ett mål; other nouns take en
export const NEUTER_NOUNS: ReadonlySet<string> = new Set([
  "år", "barn", "mål", "poeng", "minutt", "sekund", "døgn", "kvarter", "kilo", "tonn", "hus", "land",
  "liv", "menneske", "stykk", "eksemplar", "lag", "sett", "spill", "skudd", "tilfelle", "forslag",
  "gram", "kilogram", "milligram", "pund",
]);

// Starts of words of sport, which make a range of goals a score: vant 3-0, en 2-2-kamp. Not poeng or lag,
// which also start poengtere and lage
export const SPORT_WORDS = [
  "kamp", "vant", "vinn", "seier", "seir", "tapte", "pause", "borte", "spiller", "trener", "keeper", "uavgjort", "scor", "eliteserie", "obos", "cup", "finale",
  "semifinale", "kvartfinale", "omgang", "fotball", "håndball", "hockey", "tabell", "utlign", "redusert",
  "premier", "league", "vm", "straffespark", "sluttsiffer", "hjemmekamp", "bortekamp", "borteseier",
  "hjemmeseier", "derby", "seriestart", "mål",
];

// Words after a rising range which make it one even in a text of sport: 75-80 prosent, 2-3 uker
export const RANGE_NOUNS: ReadonlySet<string> = new Set([
  "prosent", "år", "minutter", "timer", "dager", "uker", "måneder", "grader", "meter", "kilometer",
  "kroner", "personer", "ganger",
]);

// Nouns joined to a score by a hyphen: en 1-0-seier, en 3-3-kamp
export const SCORE_NOUNS = [
  "seier", "seir", "ledelse", "tap", "nederlag", "scoring", "mål", "kamp", "føring", "triumf", "resultat",
];

// Currencies written as words which also come before an amount: kr 200
export const PREFIX_CURRENCIES = ["kr"];

// Harald V (Harald den femte), kapittel III (tre)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "harald", "olav", "haakon", "håkon", "christian", "kristian", "frederik", "fredrik", "magnus",
    "sverre", "karl", "carl", "gustav", "oscar", "oskar", "elizabeth", "elisabeth", "henrik", "ludvig",
    "louis", "george", "edward", "napoleon", "benedikt", "johannes", "paul", "pius", "leo", "gregor",
    "frans", "charles", "william", "henry", "richard", "filip", "felipe", "juan", "august", "klotar", "soliman",
    "sulejman", "jacob", "jakob", "james", "erik", "eirik", "valdemar", "peter", "wilhelm", "alexander",
  ]),
  before: new Set(["kapittel", "del", "bind", "fase", "klasse", "sesong", "akt", "vedlegg", "avsnitt"]),
  after: new Set(),
};

// 17.05.2024, 17/5/2024, 17-05-2024, 3.6.15, and without the year after a closing separator: 26.02.
export const DATE_FORMAT = dateFormat({
  separators: "-/.", boundaries: ".,/-", yearRequired: false, shortYear: true, closingSeparator: true,
});

// 22 33 44 55, 915 12 345: a number of eight digits in its groups
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 2], [2, 2], [2, 2], [2, 2]], separators: " " }),
  phoneFormat({ groups: [[3, 3], [2, 2], [3, 3]], separators: " " }),
];

// What an amount is counted by after a slash: 12 kr/kg, tolv kroner kiloen
export const PER: Readonly<Record<string, string>> = {
  "t": "i timen",     "time": "i timen",   "h": "i timen",       "min": "i minuttet",
  "s": "i sekundet",  "dag": "per dag",    "døgn": "i døgnet",   "uke": "i uka",
  "mnd": "i måneden", "måned": "i måneden", "år": "i året",      "kg": "per kilo",
  "l": "per liter",   "km": "per kilometer", "m": "per meter",   "m²": "per kvadratmeter",
  "m2": "per kvadratmeter", "kWh": "per kilowattime", "person": "per person", "stk": "per stykk",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.", timeSuffixes: [],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, per: PER,
  wholeSeconds: false,
  codeCues: ["nummer", "id"],
  durationCues: ["varte", "varer", "varighet"],
  durationPhrases: ["varighet på", "varighet er", "varighet var", "varigheten er", "varigheten var", "varte bare",
                    "varte kun"],
  minuteWords: ["minutter", "min"],
  versions: new Set(["versjon", "versjonen"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
export const JOINERS: Joiners = {
  point: "punkt", dot: "punktum", range: " til ", by: "ganger", score: "-", minus: "minus", plus: "pluss",
  fraction: " og ", half: " og en halv", rating: "av",
  between: new Map([["mellom", " og "]]),
};

export const SYMBOLS: Readings = {
  "§§": ["paragrafer"],
  // €5,-, 249,-: a round price, its ",-" unsaid
  ",-": [{ words: "", when: afterDigit }],
  "&": ["og"],       "€": ["euro"],      "$": ["dollar"],  "£": ["pund"],     "+": ["pluss"],
  "=": ["er lik"],   "@": ["krøllalfa"], "%": ["prosent"], "°": ["grader"],   "#": [{ words: "sharp", when: afterNote }, "emneknagg"],
  "²": ["i andre"],  "π": ["pi"],        "×": ["ganger"], "÷": ["minus"],  "½": ["en halv"],  "§": ["paragraf"],
  "≥": ["større enn eller lik"],
  "≤": ["mindre enn eller lik"],
  "±": ["pluss minus"],
  "+/-": ["pluss minus"],
  "*": [{ words: "ganger", when: betweenNumbers }],
  // Only before a number: p<0.05, ~145 kr
  "<": [{ words: "mindre enn", when: beforeValue }],
  ">": [{ words: "større enn", when: comparesName }, { words: "mer enn", when: beforeValue }],
  "~": [{ words: "cirka", when: beforeValue }],
  "≈": [{ words: "cirka", when: beforeValue }],
};

// Days of a month, the word before a month abbreviation in a date: 2. jan. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => String(i + 1));

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "nummer", when: beforeNumber }],
    "fig.": [{ words: "figur", when: beforeNumber }],
    "Fig.": [{ words: "figur", when: beforeNumber }],
    "No.": [{ words: "nummer", when: beforeNumber }],
    // Before a number only: s. 5, kl 14; but kr. 200 is an amount
    "kr.": [{ words: "kroner", when: (context) => !beforeNumber(context) }],
    "s.": [{ words: "side", when: beforeNumber }],
    "kap.": [{ words: "kapittel", when: beforeNumber }],
    "kl": [{ words: "klokka", when: beforeNumber }],
    "nr": [{ words: "nummer", when: beforeNumber }],
    // Before a name: dr. Hansen
    "dr.": [{ words: "doktor", when: beforeName }],
    "Dr.": [{ words: "doktor", when: beforeName }],
    "prof.": [{ words: "professor", when: beforeName }],
    "Prof.": [{ words: "professor", when: beforeName }],
    // After a day: 2. jan. 2003
    "jan.": [{ words: "januar", when: afterAny(DAYS) }],
    "feb.": [{ words: "februar", when: afterAny(DAYS) }],
    "apr.": [{ words: "april", when: afterAny(DAYS) }],
    "jun.": [{ words: "juni", when: afterAny(DAYS) }],
    "jul.": [{ words: "juli", when: afterAny(DAYS) }],
    "aug.": [{ words: "august", when: afterAny(DAYS) }],
    "sep.": [{ words: "september", when: afterAny(DAYS) }],
    "sept.": [{ words: "september", when: afterAny(DAYS) }],
    "okt.": [{ words: "oktober", when: afterAny(DAYS) }],
    "nov.": [{ words: "november", when: afterAny(DAYS) }],
    "des.": [{ words: "desember", when: afterAny(DAYS) }],
    // Anywhere
    "kl.": ["klokka"],
    "nr.": ["nummer"],
    "Nr.": ["nummer"],
    "ca": ["cirka"],
    "f. eks.": ["for eksempel"],
    "f. eks": ["for eksempel"],
    "f.eks": ["for eksempel"],
    "pkt.": ["punkt"],
    "pkt": ["punkt"],
    "bl.a.": ["blant annet"],
    "f.eks.": ["for eksempel"],
    "ca.": ["cirka"],
    "osv.": ["og så videre"],
    "dvs.": ["det vil si"],
    "pga.": ["på grunn av"],
    "mht.": ["med hensyn til"],
    "ift.": ["i forhold til"],
    "ifm.": ["i forbindelse med"],
    "iflg.": ["ifølge"],
    "evt.": ["eventuelt"],
    "ev.": ["eventuelt"],
    "inkl.": ["inkludert"],
    "ekskl.": ["eksklusiv"],
    "jf.": ["jamfør"],
    "hhv.": ["henholdsvis"],
    "m.m.": ["med mer"],
    "mv.": ["med videre"],
    "o.l.": ["og lignende"],
    "etc.": ["et cetera"],
    "tlf.": ["telefon"],
    "Tlf.": ["telefon"],
    "pr.": ["per"],
    "pr": ["per"],
    "gnr.": ["gårdsnummer"],
    "gnr": ["gårdsnummer"],
    "Gnr": ["gårdsnummer"],
    "bnr.": ["bruksnummer"],
    "bnr": ["bruksnummer"],
    "t.o.m.": ["til og med"],
    "f.o.m.": ["fra og med"],
    "t.v.": ["til venstre"],
    "t.h.": ["til høyre"],
    "stk.": ["stykk"],
    "ang.": ["angående"],
    "vs.": ["versus"],
    "e.Kr.": ["etter Kristus"],
    "e.kr.": ["etter Kristus"],
    "e. Kr.": ["etter Kristus"],
    "f.Kr.": ["før Kristus"],
    "f.kr.": ["før Kristus"],
    "f. Kr.": ["før Kristus"],
    "f.v.": ["fra venstre"],
    "jr.": ["junior"],
    "Jr.": ["junior"],
    "Hr.": ["herr"],
    "moh.": ["meter over havet"],
    "moh": ["meter over havet"],
    "m.o.h.": ["meter over havet"],
    "Univ.": ["University"],
    "Ltd.": ["Limited"],
    "Ltd": ["Limited"],
    // per pers.: per person
    "pers.": [{ words: "person", when: afterAny(["per", "pr"]) }],
  },
  web: {
    dot: "punktum", at: "krøllalfa", slash: "skråstrek", hyphen: "bindestrek", underscore: "understrek", backslash: "omvendt skråstrek", colon: "kolon", tilde: "tilde",
    digits: ["null", "en", "to", "tre", "fire", "fem", "seks", "sju", "åtte", "ni"],
  },
  closing: new Set(["osv.", "etc.", "m.m.", "mv.", "o.l."]),
};
