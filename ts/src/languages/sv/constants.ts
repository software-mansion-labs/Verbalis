import { dateFormat, keysOf, notation, phoneFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { afterAny, afterDigit, beforeName, beforeNumber, beforeValue, comparesName, afterDegrees, type Readings, afterNote } from "../../text/readings.ts";
import type { Context } from "../../text/context.ts";
import type { Forms, Joiners } from "../grammar.ts";

export const ONES = [
  "noll", "ett",  "två",  "tre",     "fyra",    "fem",    "sex",    "sju",     "åtta",  "nio",
  "tio",  "elva", "tolv", "tretton", "fjorton", "femton", "sexton", "sjutton", "arton", "nitton",
] as const;

export const TENS = ["", "", "tjugo", "trettio", "fyrtio", "femtio", "sextio", "sjuttio", "åttio", "nittio"] as const;

// The ordinals of 1 to 19, which the ordinals of larger numbers end in: hundraförsta, tjugoandra
export const ORDINAL_ONES = [
  "nollte",    "första",   "andra",    "tredje",    "fjärde",  "femte",    "sjätte",
  "sjunde",    "åttonde",  "nionde",   "tionde",    "elfte",   "tolfte",   "trettonde",
  "fjortonde", "femtonde", "sextonde", "sjuttonde", "artonde", "nittonde",
] as const;

export const MONTHS = [
  "januari", "februari", "mars",      "april",   "maj",      "juni",
  "juli",    "augusti",  "september", "oktober", "november", "december",
] as const;

// A day before one of these reads as an ordinal: 17 maj, sjuttonde maj
export const MONTH_WORDS: ReadonlySet<string> = new Set([
  "januari", "februari", "mars", "april", "maj", "juni", "juli", "augusti", "september", "oktober",
  "november", "december", "jan", "feb", "apr", "aug", "sep", "sept", "okt", "nov", "dec",
]);

// Nouns counted with ett rather than en: ett kilo, en kilometer
export const NEUTER: ReadonlySet<string> = new Set([
  "kilo", "gram", "milligram", "mikrogram", "ton", "hektar", "rum", "styck", "pund", "öre", "år", "barn",
  "hus", "land", "lag", "mål", "fall", "jobb", "företag", "liv", "ord", "steg", "nummer", "exemplar", "dygn", "set",
  "parti", "brott", "beslut", "förslag", "försök", "möte", "ställe", "kvartal", "halvår", "tillfälle",
  "hål", "slag", "varv", "skott", "exempel", "djur", "träd", "bolag", "program", "avsnitt",
]);

// Words after a 1 which aren't a noun it counts: 1 av 5, 1 och 2, 1 i protokoll
export const NOT_NOUNS: ReadonlySet<string> = new Set([
  "av", "och", "eller", "i", "till", "på", "mot", "för", "med", "om", "från", "vid", "efter", "under",
  "över", "som", "är", "var", "har", "hade", "blev",
]);

// Words before a number which it numbers, not counts: division 1, artikel 1, hennes -1
export const NUMBERED: ReadonlySet<string> = new Set([
  "division", "artikel", "nummer", "kapitel", "paragraf", "sidan", "punkt", "version", "vecka", "väg",
  "grupp", "klass", "fas", "del", "steg", "period", "omgång", "avsnitt", "säsong", "etapp", "minus", "plus",
]);

// Words before a 2-digit number after a minus which make it a year: covid -19, våren -23, februari -21
export const YEAR_WORDS: ReadonlySet<string> = new Set([
  "covid", "våren", "hösten", "sommaren", "vintern", "januari", "februari", "mars", "april", "maj",
  "juni", "juli", "augusti", "september", "oktober", "november", "december",
]);

// Prepositions before a day and month which read it as a date even where it could be a half: på 1/2, till och med 17/2
export const DATE_PREPOSITIONS: ReadonlySet<string> = new Set([
  "på", "i", "från", "till", "med", "efter", "före", "sedan", "om", "vid",
]);

// Words before a day and month written as 28/3: den 28/3, till och med 17/2 (and a newspaper: DN 28/3)
export const DATE_WORDS: ReadonlySet<string> = new Set(["den", "från", "med", "till", "sedan", "före"]);

export const CURRENCIES: Readonly<Record<string, Forms>> = {
  "¢": { one: "cent", many: "cent" },
  "kr": { one: "krona", many: "kronor" },   "kronor": { one: "krona", many: "kronor" },
  "SEK": { one: "krona", many: "kronor" },  "€": { one: "euro", many: "euro" },        "euro": { one: "euro", many: "euro" },
  "EUR": { one: "euro", many: "euro" },     "$": { one: "dollar", many: "dollar" },    "dollar": { one: "dollar", many: "dollar" },
  "USD": { one: "dollar", many: "dollar" }, "£": { one: "pund", many: "pund" },        "GBP": { one: "pund", many: "pund" },
  "NOK": { one: "norsk krona", many: "norska kronor" }, "DKK": { one: "dansk krona", many: "danska kronor" },
  "CHF": { one: "schweizisk franc", many: "schweiziska franc" },
  "US$": { one: "amerikansk dollar", many: "amerikanska dollar" },
  "C$": { one: "kanadensisk dollar", many: "kanadensiska dollar" },
  "HK$": { one: "hongkongdollar", many: "hongkongdollar" },
  // Millions and billions of kronor: 5 MSEK, 2,5 mdkr
  "MSEK": { one: "miljon kronor", many: "miljoner kronor" }, "Mkr": { one: "miljon kronor", many: "miljoner kronor" },
  "mnkr": { one: "miljon kronor", many: "miljoner kronor" }, "mkr": { one: "miljon kronor", many: "miljoner kronor" },
  "mdkr": { one: "miljard kronor", many: "miljarder kronor" }, "Mdkr": { one: "miljard kronor", many: "miljarder kronor" },
  "mSEK": { one: "miljon kronor", many: "miljoner kronor" }, "öre": { one: "öre", many: "öre" },
};

// Kronor and öre written with a colon: 25:26 kronor
export const KRONOR = ["kronor", "kr"];
export const KRONOR_WORDS: ReadonlySet<string> = new Set(["kronor", "kr"]);

// Verbs before den which make it a pronoun: på Nynäs är den 9
export const COPULAS: ReadonlySet<string> = new Set(["är", "var", "blir", "blev"]);

// The hundredths of a currency: 249,50 kr, tvåhundrafyrtionio kronor och femtio öre
export const CENTS: ReadonlyMap<string, string> = new Map([
  ["kronor", "öre"], ["euro", "cent"], ["dollar", "cent"], ["pund", "pence"],
  ["amerikanska dollar", "cent"], ["kanadensiska dollar", "cent"], ["hongkongdollar", "cent"],
]);

export const SCALES: Readonly<Record<string, Forms>> = {
  "miljon": { one: "miljon", many: "miljoner" },     "miljoner": { one: "miljon", many: "miljoner" },
  "milj.": { one: "miljon", many: "miljoner" },      "milj": { one: "miljon", many: "miljoner" },
  "mn": { one: "miljon", many: "miljoner" },         "miljard": { one: "miljard", many: "miljarder" },
  "miljarder": { one: "miljard", many: "miljarder" }, "mdr": { one: "miljard", many: "miljarder" },
  "md": { one: "miljard", many: "miljarder" },       "biljon": { one: "biljon", many: "biljoner" },
  "biljoner": { one: "biljon", many: "biljoner" },   "k": { one: "tusen", many: "tusen" },
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "mAh": { one: "milliamperetimme", many: "milliamperetimmar" },
  "x": { one: "gång", many: "gånger" },
  "h": { one: "timme", many: "timmar" },
  "°F": { one: "grad Fahrenheit", many: "grader Fahrenheit" },
  "km": { one: "kilometer", many: "kilometer" },     "m": { one: "meter", many: "meter" },
  "cm": { one: "centimeter", many: "centimeter" },   "mm": { one: "millimeter", many: "millimeter" },
  "m²": { one: "kvadratmeter", many: "kvadratmeter" }, "m2": { one: "kvadratmeter", many: "kvadratmeter" },
  "kvm": { one: "kvadratmeter", many: "kvadratmeter" }, "km²": { one: "kvadratkilometer", many: "kvadratkilometer" },
  "m³": { one: "kubikmeter", many: "kubikmeter" },   "ha": { one: "hektar", many: "hektar" },
  "kg": { one: "kilo", many: "kilo" },               "g": { one: "gram", many: "gram" },
  "mg": { one: "milligram", many: "milligram" },     "t": { one: "ton", many: "ton" },
  "l": { one: "liter", many: "liter" },              "ml": { one: "milliliter", many: "milliliter" },
  "cl": { one: "centiliter", many: "centiliter" },   "dl": { one: "deciliter", many: "deciliter" },
  "TB": { one: "terabyte", many: "terabyte" },       "GB": { one: "gigabyte", many: "gigabyte" },
  "MB": { one: "megabyte", many: "megabyte" },       "Hz": { one: "hertz", many: "hertz" },
  "W": { one: "watt", many: "watt" },                "kW": { one: "kilowatt", many: "kilowatt" },
  "MW": { one: "megawatt", many: "megawatt" },       "GW": { one: "gigawatt", many: "gigawatt" },
  "kWh": { one: "kilowattimme", many: "kilowattimmar" }, "MWh": { one: "megawattimme", many: "megawattimmar" },
  "GWh": { one: "gigawattimme", many: "gigawattimmar" }, "TWh": { one: "terawattimme", many: "terawattimmar" },
  "V": { one: "volt", many: "volt" },
  "km/h": { one: "kilometer i timmen", many: "kilometer i timmen" },
  "°C": { one: "grad Celsius", many: "grader Celsius" }, "° C": { one: "grad Celsius", many: "grader Celsius" },
  "°": { one: "grad", many: "grader" },              "tim": { one: "timme", many: "timmar" },
  "min": { one: "minut", many: "minuter" },          "s": { one: "sekund", many: "sekunder" },
  "sek": { one: "sekund", many: "sekunder" },        "hk": { one: "hästkraft", many: "hästkrafter" },
  "dB": { one: "decibel", many: "decibel" },         "µg": { one: "mikrogram", many: "mikrogram" },
  "μg": { one: "mikrogram", many: "mikrogram" },     "st": { one: "styck", many: "stycken" },
  "kcal": { one: "kilokalori", many: "kilokalorier" },
};

export const FRACTIONS: Fractions = {
  "1/2": "en halv", "24/7": "tjugofyra sju",
};

// Words before a clock time written with a dot: klockan 14.30, kl. 14.30 (kl. reads klockan first)
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "klockan", "kl", "vid", "från", "till", "mellan", "efter", "före", "innan", "sedan", "runt", "strax",
  "börjar", "startar", "spelas", "avgår", "öppnar", "stänger", // Matchen börjar 19.30: a clock time
]);

// Starts of words of sport, which make a range of goals a score: vann med 3-0, 2-2 i halvtid
export const SPORT_WORDS = [
  "match", "vann", "vinn", "vinst", "seger", "segr", "förlo", "förlust", "oavgjort", "kvitter",
  "mål", "ledning", "ledde", "resultat", "final", "semifinal", "halvtid", "halvlek", "period",
  "allsvenska", "superettan", "shl", "hockeyallsvenska", "fotboll", "hockey", "handboll", "bandy",
  "innebandy", "poäng", "tabell", "serie", "derby", "cup", "straff", "hemma", "borta", "slutsignal",
  "reducer", "utjämn", "avgjord", "set", "föll", "besegra", "slog", "slagit", "spelade", "lag", "omgång",
  "vm", "kvartsfinal", "nicka", "powerplay", "underläge", "placera", "satte", "slutade", "slutresultat",
  "siffror", "skrevs", "vunn",
];

// Words before and after a pair of small numbers which make it a score: det blev 2-0 mot, låg under med 5-0.
export const SCORE_VERBS: ReadonlySet<string> = new Set(["blev", "med", "till"]);
export const AFTER_SCORES: ReadonlySet<string> = new Set([
  "mot", "i", "efter", "för", "och", "hemma", "borta", "på", "till",
]);

// A sport whose scores read with mot: 85–65, åttiofem mot sextiofem
export const BASKET = ["basket"];

// Karl XII (Karl den tolfte), kapitel III (tre)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "karl", "carl", "gustav", "gustaf", "erik", "johan", "kristina", "oscar", "oskar", "fredrik",
    "adolf", "magnus", "olof", "birger", "sten", "ulrika", "henrik", "ludvig", "louis", "napoleon",
    "elizabeth", "elisabeth", "johannes", "paulus", "benedictus", "pius", "gregorius", "leo",
    "alexander", "george", "richard", "edward", "harald", "olav", "haakon", "christian", "frederik",
    "margrethe", "kristian", "charles", "william", "henry", "jakob", "peter", "nikolaj", "nikolaus", "filip", "felipe",
  ]),
  before: new Set(["kapitel", "division", "del", "avsnitt", "fas", "klass", "akt", "bilaga", "etapp", "säsong"]),
  after: new Set(),
};

// The queens among the names of ROMAN_CUES, whose first and second end in a: Kristina den första
export const QUEENS = new Set(["kristina", "ulrika", "elizabeth", "elisabeth", "margrethe"]);

// Ordinal endings written after the digits: 1:a, 3:e, 21:a
export const ORDINAL_SUFFIXES = [":a", ":e"];

// Endings after the digits and a colon: Teater 23:s (tjugotres), 21:an (tjugoettan), 21:ans
export const COLON_SUFFIXES = [":ans", ":an", ":s"];

// 17/5 2024, 17.5.2024: with its year
export const DATE_FORMAT = dateFormat({ separators: "/.", boundaries: ".,/-", shortYear: false });

// 08-123 456 78, 070-123 45 67, 031-12 34 56, 070-1234567: an area code with a leading zero, then the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 4], [2, 3], [2, 3], [2, 3]], separators: "- ", leadingZero: true }),
  phoneFormat({ groups: [[2, 4], [2, 3], [2, 4]], separators: "- ", leadingZero: true }),
  phoneFormat({ groups: [[2, 4], [5, 8]], separators: "-", leadingZero: true }),
];

// What an amount is counted by after a slash: 12 kr/kg, tolv kronor per kilo
export const PER: Readonly<Record<string, string>> = {
  "h": "i timmen",        "tim": "i timmen",     "timme": "i timmen",  "min": "i minuten",
  "s": "i sekunden",      "dag": "per dag",      "dygn": "per dygn",   "vecka": "per vecka",
  "mån": "i månaden",     "månad": "i månaden",  "år": "per år",       "kg": "per kilo",
  "l": "per liter",       "km": "per kilometer", "m": "per meter",     "m²": "per kvadratmeter",
  "m2": "per kvadratmeter", "kvm": "per kvadratmeter", "kWh": "per kilowattimme",
  "person": "per person", "portion": "per portion", "st": "per styck", "ha": "per hektar",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.", timeSuffixes: [],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, shortSeasons: true, per: PER,
  codeCues: ["nummer", "id"],
  durationCues: ["varade", "varar", "längd"],
  durationPhrases: ["längd är", "längd var", "längd på", "längden är", "längden var", "varade bara", "varade i"],
  minuteWords: ["minuter", "min"],
  versions: new Set(["version", "versionen"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
export const JOINERS: Joiners = {
  point: "punkt", dot: "punkt", range: " till ", by: "gånger", score: "-", minus: "minus", plus: "plus",
  fraction: " och ", half: " och en halv", rating: "av",
};

export const SYMBOLS: Readings = {
  "§§": ["paragraferna"],
  // 25:-: a round price in crowns
  ":-": [{ words: "kronor", when: afterDigit }],
  "&": ["och"],      "€": ["euro"],       "$": ["dollar"],      "£": ["pund"],    "+": ["plus"],
  "=": ["är lika med"], "@": ["snabel-a"], "%": ["procent"],     "°": ["grader"],  "#": [{ words: "sharp", when: afterNote }, "hashtagg"],
  "²": ["i kvadrat"], "π": ["pi"],        "×": ["gånger"], "÷": ["delat med"],      "½": ["en halv"], "§": ["paragraf"],
  "≥": ["större än eller lika med"],
  "≤": ["mindre än eller lika med"],
  "±": ["plus minus"],
  "+/-": ["plus minus"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "mindre än", when: beforeValue }],
  ">": [{ words: "större än", when: comparesName }, { words: "mer än", when: beforeValue }],
  "~": [{ words: "cirka", when: beforeValue }],
  "≈": [{ words: "cirka", when: beforeValue }],
};

// Numbers written as words or a half, before a unit: fyra kg, ½ dl (normalized to 1/2)
const COUNT_WORDS: readonly string[] = [
  "½", "1/2", "en", "ett", "två", "tre", "fyra", "fem", "sex", "sju", "åtta", "nio", "tio", "halv",
];

// The books of the Bible counted by an ordinal: 1 Tessalonikerbrevet, 2 Mosebok
export const BOOKS = ["brevet", "Mosebok", "Kungaboken", "Samuelsboken", "Krönikeboken"];

// Days of a month, the word before a month abbreviation in a date: 2 jan. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => String(i + 1));

// A common noun in the singular after it, by its ending: s.k. adblockeridentifiering, så kallad
function beforeCommonNoun(context: Context): boolean {
  const next = context.after();
  return next.endsWith("ing") || next.endsWith("het") || next.endsWith("tion") || next.endsWith("else");
}

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "nummer", when: beforeNumber }],
    // A compass point after degrees: 35° N
    N: [{ words: "nord", when: afterDegrees }],
    S: [{ words: "syd", when: afterDegrees }],
    "Ö": [{ words: "öst", when: afterDegrees }],
    E: [{ words: "öst", when: afterDegrees }],
    V: [{ words: "väst", when: afterDegrees }],
    W: [{ words: "väst", when: afterDegrees }],
    "fig.": [{ words: "figur", when: beforeNumber }],
    "Fig.": [{ words: "figur", when: beforeNumber }],
    "No.": [{ words: "nummer", when: beforeNumber }],
    // Before a number only: nr 5, kl. 14.30
    "nr": [{ words: "nummer", when: beforeNumber }],
    "Nr": [{ words: "nummer", when: beforeNumber }],
    "kl.": [{ words: "klockan", when: beforeNumber }],
    "kl": [{ words: "klockan", when: beforeNumber }],
    "Kl.": [{ words: "Klockan", when: beforeNumber }],
    "s.": [{ words: "sidan", when: beforeNumber }],
    "kap.": [{ words: "kapitel", when: beforeNumber }],
    "v.": [{ words: "vecka", when: beforeNumber }],
    "tel.": [{ words: "telefon", when: beforeNumber }],
    // Before a name: dr Svensson, S:t Eriksgatan
    "dr": [{ words: "doktor", when: beforeName }],
    "dr.": [{ words: "doktor", when: beforeName }],
    "Dr": [{ words: "doktor", when: beforeName }],
    "Dr.": [{ words: "doktor", when: beforeName }],
    "prof.": [{ words: "professor", when: beforeName }],
    "Prof.": [{ words: "professor", when: beforeName }],
    "S:t": [{ words: "Sankt", when: beforeName }],
    "St": [{ words: "Sankt", when: beforeName }],
    "St.": [{ words: "Sankt", when: beforeName }],
    "S:ta": [{ words: "Sankta", when: beforeName }],
    // After a day: 2 jan. 2003
    "jan.": [{ words: "januari", when: afterAny(DAYS) }],
    "feb.": [{ words: "februari", when: afterAny(DAYS) }],
    "apr.": [{ words: "april", when: afterAny(DAYS) }],
    "aug.": [{ words: "augusti", when: afterAny(DAYS) }],
    "sep.": [{ words: "september", when: afterAny(DAYS) }],
    "sept.": [{ words: "september", when: afterAny(DAYS) }],
    "okt.": [{ words: "oktober", when: afterAny(DAYS) }],
    "nov.": [{ words: "november", when: afterAny(DAYS) }],
    "dec.": [{ words: "december", when: afterAny(DAYS) }],
    // After a number written as a word: fyra kg, ½ dl
    "kg": [{ words: "kilo", when: afterAny(COUNT_WORDS) }],
    "dl": [{ words: "deciliter", when: afterAny(COUNT_WORDS) }],
    "km": [{ words: "kilometer", when: afterAny(COUNT_WORDS) }],
    // How often: en gång/vecka
    "gång/vecka": ["gång per vecka"],
    "gång/dag": ["gång per dag"],
    "gång/månad": ["gång per månad"],
    "gång/år": ["gång per år"],
    "gånger/vecka": ["gånger per vecka"],
    "gånger/dag": ["gånger per dag"],
    "gånger/år": ["gånger per år"],
    // Anywhere
    "bl.a.": ["bland annat"],
    "nr.": ["nummer"],
    "t.ex.": ["till exempel"],
    "t.ex": ["till exempel"],
    "ca": ["cirka"],
    "ca.": ["cirka"],
    "osv.": ["och så vidare"],
    "o.s.v.": ["och så vidare"],
    "dvs.": ["det vill säga"],
    "d.v.s.": ["det vill säga"],
    "dvs": ["det vill säga"],
    "pga.": ["på grund av"],
    "p.g.a.": ["på grund av"],
    "pga": ["på grund av"],
    "s.k.": [{ words: "så kallat", when: afterAny(["ett"]) }, { words: "så kallad", when: afterAny(["en"]) },
      { words: "så kallad", when: beforeCommonNoun },
      "så kallade",
    ],
    "t ex": ["till exempel"],
    "fr.o.m.": ["från och med"],
    "t.o.m.": ["till och med"],
    "m.m.": ["med mera"],
    "m.fl.": ["med flera"],
    "mfl.": ["med flera"],
    "etc.": ["etcetera"],
    "inkl.": ["inklusive"],
    "exkl.": ["exklusive"],
    "resp.": ["respektive"],
    "jfr": ["jämför"],
    "jfr.": ["jämför"],
    "f.d.": ["före detta"],
    "fd.": ["före detta"],
    "f.ö.": ["för övrigt"],
    "ang.": ["angående"],
    "enl.": ["enligt"],
    "ev.": ["eventuellt"],
    "e.Kr.": ["efter Kristus"],
    "f.Kr.": ["före Kristus"],
    "f.Kr": ["före Kristus"],
    "f. Kr.": ["före Kristus"],
    "vs.": ["versus"],
  },
  web: { dot: "punkt", at: "snabel-a", slash: "snedstreck", hyphen: "bindestreck", underscore: "understreck", backslash: "omvänt snedstreck", colon: "kolon", tilde: "tilde",
    digits: ["noll", "ett", "två", "tre", "fyra", "fem", "sex", "sju", "åtta", "nio"],
    domains: new Set(["se"]),
  },
  closing: new Set(["osv.", "o.s.v.", "etc.", "m.m.", "m.fl.", "mfl."]),
};
