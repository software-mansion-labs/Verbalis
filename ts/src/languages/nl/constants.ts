import { dateFormat, keysOf, notation, phoneFormat, suffixFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { afterAny, afterDigit, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, afterDegrees, type Readings, afterNote } from "../../text/readings.ts";
import type { Forms, Joiners } from "../grammar.ts";

export const ONES = [
  "nul",  "een",  "twee",   "drie",    "vier",     "vijf",     "zes",     "zeven",     "acht",     "negen",
  "tien", "elf",  "twaalf", "dertien", "veertien", "vijftien", "zestien", "zeventien", "achttien", "negentien",
] as const;

export const TENS = ["", "", "twintig", "dertig", "veertig", "vijftig", "zestig", "zeventig", "tachtig", "negentig"] as const;

// The ordinals of 1 to 19, which the ordinals of larger numbers end in: honderdeerste, eenentwintigste
export const ORDINAL_ONES = [
  "nulde",  "eerste", "tweede",   "derde",     "vierde",     "vijfde",     "zesde",     "zevende",
  "achtste", "negende", "tiende",  "elfde",     "twaalfde",   "dertiende",  "veertiende", "vijftiende",
  "zestiende", "zeventiende", "achttiende", "negentiende",
] as const;

export const MONTHS = [
  "januari", "februari", "maart",     "april",   "mei",      "juni",
  "juli",    "augustus", "september", "oktober", "november", "december",
] as const;

// Currencies: Dutch says them in the singular after any number (tien euro, vijf dollar)
export const CURRENCIES: Readonly<Record<string, string>> = {
  "¢": "cent",
  "€": "euro",    "euro": "euro",     "EUR": "euro",  "$": "dollar", "dollar": "dollar",
  "USD": "dollar", "£": "pond",        "GBP": "pond",  "CHF": "Zwitserse frank",
  "¥": "yen",     "JPY": "yen",
};

export const SCALES: Readonly<Record<string, Forms>> = {
  "miljoen": { one: "miljoen", many: "miljoen" }, "mln.": { one: "miljoen", many: "miljoen" }, "mln": { one: "miljoen", many: "miljoen" },
  "miljard": { one: "miljard", many: "miljard" }, "mld.": { one: "miljard", many: "miljard" }, "mld": { one: "miljard", many: "miljard" },
  "mrd.": { one: "miljard", many: "miljard" },   "mrd": { one: "miljard", many: "miljard" },
  "biljoen": { one: "biljoen", many: "biljoen" }, "k": { one: "duizend", many: "duizend" },
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "mAh": { one: "milliampère-uur", many: "milliampère-uur" },
  "h": { one: "uur", many: "uur" },
  "°F": { one: "graad Fahrenheit", many: "graden Fahrenheit" },
  "km": { one: "kilometer", many: "kilometer" },     "m": { one: "meter", many: "meter" },
  "cm": { one: "centimeter", many: "centimeter" },   "mm": { one: "millimeter", many: "millimeter" },
  "m²": { one: "vierkante meter", many: "vierkante meter" }, "m2": { one: "vierkante meter", many: "vierkante meter" },
  "km²": { one: "vierkante kilometer", many: "vierkante kilometer" }, "m³": { one: "kubieke meter", many: "kubieke meter" },
  "ha": { one: "hectare", many: "hectare" },         "kg": { one: "kilo", many: "kilo" },
  "g": { one: "gram", many: "gram" },                "gr": { one: "gram", many: "gram" },
  "mg": { one: "milligram", many: "milligram" },     "t": { one: "ton", many: "ton" },
  "l": { one: "liter", many: "liter" },              "ml": { one: "milliliter", many: "milliliter" },
  "cl": { one: "centiliter", many: "centiliter" },   "dl": { one: "deciliter", many: "deciliter" },
  "TB": { one: "terabyte", many: "terabyte" },       "GB": { one: "gigabyte", many: "gigabyte" },
  "MB": { one: "megabyte", many: "megabyte" },       "Hz": { one: "hertz", many: "hertz" },
  "W": { one: "watt", many: "watt" },                "kW": { one: "kilowatt", many: "kilowatt" },
  "MW": { one: "megawatt", many: "megawatt" },       "GW": { one: "gigawatt", many: "gigawatt" },
  "kWh": { one: "kilowattuur", many: "kilowattuur" }, "MWh": { one: "megawattuur", many: "megawattuur" },
  "GWh": { one: "gigawattuur", many: "gigawattuur" }, "V": { one: "volt", many: "volt" },
  "km/u": { one: "kilometer per uur", many: "kilometer per uur" }, "km/h": { one: "kilometer per uur", many: "kilometer per uur" },
  "°C": { one: "graad Celsius", many: "graden Celsius" }, "° C": { one: "graad Celsius", many: "graden Celsius" },
  "°": { one: "graad", many: "graden" },             "u": { one: "uur", many: "uur" },
  "min": { one: "minuut", many: "minuten" },         "s": { one: "seconde", many: "seconden" },
  "sec": { one: "seconde", many: "seconden" },       "pk": { one: "pk", many: "pk" },
  "dB": { one: "decibel", many: "decibel" },         "µg": { one: "microgram", many: "microgram" },
  "μg": { one: "microgram", many: "microgram" },     "ct": { one: "cent", many: "cent" },
  "℃": { one: "graad Celsius", many: "graden Celsius" }, "x": { one: "keer", many: "keer" },
  "ft": { one: "voet", many: "voet" },               "hl": { one: "hectoliter", many: "hectoliter" },
  "kcal": { one: "kilocalorie", many: "kilocalorieën" }, "MHz": { one: "megahertz", many: "megahertz" },
  "Gb": { one: "gigabit", many: "gigabit" },         "Gbit": { one: "gigabit", many: "gigabit" },
};

export const FRACTIONS: Fractions = {
  "1/2": "een half", "1/4": "een kwart", "3/4": "drie kwart",
  // Names, not fractions: 9/11, 24/7
  "9/11": "negen elf", "24/7": "vierentwintig zeven", "50/50": "vijftig vijftig",
};

// Words before a clock time written with a dot and no "uur": om 14.30
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "om", "vanaf", "tot", "tussen", "rond", "omstreeks", "sinds", "na", "voor",
]);

// Starts of words of sport, which make a range of goals a score: won met 3-0, een 2-2-gelijkspel; no "uit" or
// "wint", which start "uiteindelijk" and "winter"
export const SPORT_WORDS = [
  "wedstrijd", "won", "winnen", "winst", "verlo", "verlies", "gelijk", "uitslag", "zege",
  "nederlaag", "doelpunt", "goal", "competitie", "duel", "eredivisie", "finale", "rust", "voetbal",
  "elftal", "ploeg", "thuis", "uitwedstrijd", "uitduel", "stand", "score", "match", "kampioen", "club", "scoor", "kopte",
  "game", "tussenstand", "voorsprong", "minuut", "league", "atp", "set", "gewonnen", "overwinning",
  "versloeg", "tiebreak", "achterstand",
];

// Willem III (Willem de Derde), hoofdstuk III (drie)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "willem", "karel", "lodewijk", "filips", "hendrik", "frederik", "leopold", "albert", "boudewijn",
    "napoleon", "elizabeth", "elisabeth", "jacobus", "johannes", "paulus", "benedictus", "pius", "gregorius",
    "leo", "alexander", "nicolaas", "peter", "george", "richard", "eduard", "maximiliaan", "jozef",
    "margrethe", "edward", "eugenius", "necho", "burnaburiash", "clemens",
    "martinus", "mohammed", "anton", "koenraad", "floris", "ivan", "kuno", "kassapa", "otto", "rudolf", "ferdinand",
    "gustaaf", "christiaan", "johan", "jan", "dirk", "arnulf", "sigismund", "haakon", "olav", "harald", "erik",
    "magnus", "alfonso", "pedro", "juan", "felipe", "umberto", "mehmet", "murad", "selim", "abdullah", "hassan",
    "constantijn", "justinianus", "theodosius", "innocentius", "urbanus", "bonifatius", "sixtus", "adrianus",
    "celestinus", "ramses", "thoetmosis", "amenhotep", "ptolemaeus", "catharina", "victoria", "maria", "jakob",
    "hugo", "boleslaw", "casimir", "wenceslaus", "christian", "henri",
  ]),
  // Cabinets read as cardinals: Rutte IV (Rutte vier), Balkenende II
  before: new Set(["hoofdstuk", "deel", "boek", "fase", "klasse", "seizoen", "akte", "bijlage", "titel", "rutte",
                   "balkenende", "kok", "lubbers", "drees", "schoof", "kabinet-rutte", "superbowl", "bowl"]),
  after: new Set(["eeuw"]),
};

// Plural nouns of time after a pair of numbers, which make it a range: 2/3 dagen, 10-20 jaar
export const TIME_NOUNS: ReadonlySet<string> = new Set([
  "seconden", "minuten", "uur", "dagen", "weken", "maanden", "jaar", "jaren", "keer",
]);

// 60er jaren: zestiger jaren
export const DECADE_SUFFIXES = ["er", "s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

// Ordinal endings written after the digits: 1e, 2de, 8ste
export const ORDINAL_SUFFIXES = ["ste", "de", "e"];

// 21-03-2024, 21/3/2024, 21.03.2024: with its year
export const DATE_FORMAT = dateFormat({ separators: "-/.", boundaries: ".,/-", shortYear: false });

// 020-1234567, 06-12345678, 06 12345678: an area code with a leading zero, then the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 4], [6, 8]], separators: "- ", leadingZero: true }),
  // 06-233 70 623, 0800-7070
  phoneFormat({ groups: [[2, 4], [2, 3], [2, 3], [2, 3]], separators: "- ", leadingZero: true }),
  // 088-877 9003
  phoneFormat({ groups: [[3, 3], [3, 3], [4, 4]], separators: "- ", leadingZero: true }),
  phoneFormat({ groups: [[4, 4], [4, 4]], separators: "-", leadingZero: true }),
];

// What an amount is counted by after a slash: 12 €/kg, twaalf euro per kilo
export const PER: Readonly<Record<string, string>> = {
  "u": "per uur",       "uur": "per uur",     "h": "per uur",     "min": "per minuut",
  "s": "per seconde",   "dag": "per dag",     "week": "per week", "maand": "per maand",
  "jaar": "per jaar",   "kg": "per kilo",     "l": "per liter",   "km": "per kilometer",
  "m": "per meter",     "m²": "per vierkante meter", "m2": "per vierkante meter",
  "kWh": "per kilowattuur", "persoon": "per persoon", "stuk": "per stuk",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.u", timeSuffixes: ["uur", "u"],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, per: PER,
  codeCues: ["nummer", "id"],
  durationCues: ["duur", "duurde"],
  durationPhrases: ["duur van", "duur is", "duur was", "duurde maar", "duurde slechts", "duurde ruim", "duurde bijna"],
  minuteWords: ["minuten", "min"],
  versions: new Set(["versie"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
export const JOINERS: Joiners = {
  point: "punt", dot: "punt", range: " tot ", by: "bij", score: "-", minus: "min", plus: "plus",
  fraction: " en ", half: " en een half", rating: "uit",
  between: new Map([["tussen", " en "]]),
};

export const SYMBOLS: Readings = {
  "§§": ["paragrafen"],
  // €5,-, 249,-: a round price, its ",-" unsaid
  ",-": [{ words: "", when: afterDigit }],
  "&": ["en"],      "€": ["euro"],       "$": ["dollar"],     "£": ["pond"],    "+": ["plus"],
  "=": ["is"],      "@": ["apenstaartje"], "%": ["procent"],  "°": ["graden"],  "#": [{ words: "sharp", when: afterNote }, "hekje"],
  "²": ["kwadraat"], "π": ["pi"],        "×": ["keer"], "÷": ["gedeeld door"],       "½": ["een half"], "§": ["paragraaf"],
  "≥": ["groter dan of gelijk aan"],
  "≤": ["kleiner dan of gelijk aan"],
  "±": ["plusminus"],
  "+/-": ["plusminus"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "kleiner dan", when: comparesName }, { words: "minder dan", when: beforeValue }],
  ">": [{ words: "groter dan", when: comparesName }, { words: "meer dan", when: beforeValue }],
  "~": [{ words: "ongeveer", when: beforeValue }],
  "≈": [{ words: "ongeveer", when: beforeValue }],
  // Only between numbers: B*256, 15*$50
  "*": [{ words: "keer", when: betweenNumbers }],
};

// Days of a month, the word before a month abbreviation in a date: 2 jan. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => String(i + 1));

export const TERMS: Terms = {
  abbreviations: {
    // A compass point after degrees: 35° N
    N: [{ words: "noord", when: afterDegrees }],
    Z: [{ words: "zuid", when: afterDegrees }],
    S: [{ words: "zuid", when: afterDegrees }],
    O: [{ words: "oost", when: afterDegrees }],
    E: [{ words: "oost", when: afterDegrees }],
    W: [{ words: "west", when: afterDegrees }],
    "fig.": [{ words: "figuur", when: beforeNumber }],
    "Fig.": [{ words: "figuur", when: beforeNumber }],
    // Before a number only: nr. 5
    "nr.": [{ words: "nummer", when: beforeNumber }],
    "Nr.": [{ words: "nummer", when: beforeNumber }],
    "blz.": [{ words: "bladzijde", when: beforeNumber }],
    "p.": [{ words: "pagina", when: beforeNumber }],
    "pag.": [{ words: "pagina", when: beforeNumber }],
    "pp.": [{ words: "pagina's", when: beforeNumber }],
    "art.": [{ words: "artikel", when: beforeNumber }],
    "Art.": [{ words: "artikel", when: beforeNumber }],
    "hfst.": [{ words: "hoofdstuk", when: beforeNumber }],
    "#": [{ words: "nummer", when: beforeNumber }],
    "No.": [{ words: "nummer", when: beforeNumber }],
    "ca": [{ words: "circa", when: beforeNumber }],
    // Before a name: dhr. Jansen, St. Maarten
    "dhr.": ["de heer"],
    "Dhr.": ["de heer"],
    "mevr.": ["mevrouw"],
    "Mevr.": ["mevrouw"],
    "mr.": [{ words: "meester", when: beforeName }],
    "Mr.": [{ words: "meester", when: beforeName }],
    "dr.": [{ words: "doctor", when: beforeName }],
    "Dr.": [{ words: "doctor", when: beforeName }],
    "drs.": [{ words: "doctorandus", when: beforeName }],
    "ir.": [{ words: "ingenieur", when: beforeName }],
    "ing.": [{ words: "ingenieur", when: beforeName }],
    "prof.": [{ words: "professor", when: beforeName }],
    "Prof.": [{ words: "professor", when: beforeName }],
    "St.": [{ words: "Sint", when: beforeName }],
    "mgr": [{ words: "monseigneur", when: beforeName }],
    "mgr.": [{ words: "monseigneur", when: beforeName }],
    "Jr.": ["junior"],
    // After a day: 2 jan. 2003
    "jan.": [{ words: "januari", when: afterAny(DAYS) }],
    "feb.": [{ words: "februari", when: afterAny(DAYS) }],
    "mrt.": [{ words: "maart", when: afterAny(DAYS) }],
    "apr.": [{ words: "april", when: afterAny(DAYS) }],
    "jun.": [{ words: "juni", when: afterAny(DAYS) }],
    "jul.": [{ words: "juli", when: afterAny(DAYS) }],
    "aug.": [{ words: "augustus", when: afterAny(DAYS) }],
    "sep.": [{ words: "september", when: afterAny(DAYS) }],
    "sept.": [{ words: "september", when: afterAny(DAYS) }],
    "okt.": [{ words: "oktober", when: afterAny(DAYS) }],
    "nov.": [{ words: "november", when: afterAny(DAYS) }],
    "dec.": [{ words: "december", when: afterAny(DAYS) }],
    // Anywhere
    "o.a.": ["onder andere"],
    "bijv.": ["bijvoorbeeld"],
    "bv.": ["bijvoorbeeld"],
    "d.w.z.": ["dat wil zeggen"],
    "enz.": ["enzovoort"],
    "e.d.": ["en dergelijke"],
    "etc.": ["et cetera"],
    "ca.": ["circa"],
    "ipv": ["in plaats van"],
    "itt": ["in tegenstelling tot"],
    "oa": ["onder andere"],
    "enz": ["enzovoort"],
    "d.d.": ["de dato"],
    "proc.": ["procent"],
    "p/u": ["per uur"],
    "i.p.v.": ["in plaats van"],
    "m.b.t.": ["met betrekking tot"],
    "t.o.v.": ["ten opzichte van"],
    "i.v.m.": ["in verband met"],
    "m.u.v.": ["met uitzondering van"],
    "t/m": ["tot en met"],
    "incl.": ["inclusief"],
    "excl.": ["exclusief"],
    "max.": ["maximaal"],
    "resp.": ["respectievelijk"],
    "ong.": ["ongeveer"],
    "tel.": [{ words: "telefoon", when: beforeNumber }], // but "Wacht een tel."
    "jl.": ["jongstleden"],
    "a.s.": ["aanstaande"],
    "vs.": ["versus"],
    // A square unit without a number: inwoners per km², de m2
    "km²": ["vierkante kilometer"],
    "m²": ["vierkante meter"],
    "m2": [{ words: "vierkante meter", when: afterAny(["per", "de"]) }],
  },
  web: { dot: "punt", at: "apenstaartje", slash: "slash", hyphen: "streepje", underscore: "underscore", backslash: "backslash", colon: "dubbele punt", tilde: "tilde",
    digits: ["nul", "een", "twee", "drie", "vier", "vijf", "zes", "zeven", "acht", "negen"],
  },
  closing: new Set(["enz.", "etc."]),
};
