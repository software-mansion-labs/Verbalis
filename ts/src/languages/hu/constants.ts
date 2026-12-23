import { dateFormat, keysOf, notation, phoneFormat, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { afterDigit, beforeName, beforeNumber, beforeValue, type Reading, type Readings, afterNote } from "../../text/readings.ts";
import type { Context } from "../../text/context.ts";
import { str } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, toUpper } from "../../text/unicode.ts";
import type { Joiners } from "../grammar.ts";

// Ones as said alone: kettő, not két (which counts a noun)
export const ONES = ["nulla", "egy", "kettő", "három", "négy", "öt", "hat", "hét", "nyolc", "kilenc"] as const;

// Tens alone and before ones: tíz, tizenegy; húsz, huszonegy
export const TENS = ["", "tíz", "húsz", "harminc", "negyven", "ötven", "hatvan", "hetven", "nyolcvan", "kilencven"] as const;
export const TENS_BEFORE = [
  "", "tizen", "huszon", "harminc", "negyven", "ötven", "hatvan", "hetven", "nyolcvan", "kilencven",
] as const;

// The last word of a number and the ordinal it makes: kettő, tizenkettedik; száz, századik
export const ORDINAL_ENDS: ReadonlyArray<readonly [string, string]> = [
  ["kilencven", "kilencvenedik"], ["nyolcvan", "nyolcvanadik"], ["negyven", "negyvenedik"],
  ["hetven", "hetvenedik"],       ["hatvan", "hatvanadik"],     ["ötven", "ötvenedik"],
  ["harminc", "harmincadik"],     ["milliárd", "milliárdodik"], ["millió", "milliomodik"],
  ["billió", "billiomodik"],      ["három", "harmadik"],        ["kilenc", "kilencedik"],
  ["kettő", "kettedik"],          ["nyolc", "nyolcadik"],       ["négy", "negyedik"],
  ["nulla", "nulladik"],          ["húsz", "huszadik"],         ["száz", "századik"],
  ["ezer", "ezredik"],            ["egy", "egyedik"],           ["tíz", "tizedik"],
  ["hat", "hatodik"],             ["hét", "hetedik"],           ["öt", "ötödik"],
];

// The groups of three digits above a thousand, highest first (up to 18 digits: longer numbers are read digit by digit)
export const GROUPS = [
  [1000000000000000n, "billiárd"], [1000000000000n, "billió"], [1000000000n, "milliárd"],
  [1000000n, "millió"],            [1000n, "ezer"],
] as const;

// tized, század, ezred: the denominator of a decimal of so many digits
export const PLACES = ["", "tized", "század", "ezred", "tízezred", "százezred", "milliomod"] as const;

// The longest day of each month: február 30. is no date
export const DAYS = [31n, 29n, 31n, 30n, 31n, 30n, 31n, 31n, 30n, 31n, 30n, 31n] as const;

// Vowels, and the classes that decide a suffix's harmony
export const VOWELS = "aáeéiíoóöőuúüű";
export const BACK_VOWELS = "aáoóuú";
export const FRONT_VOWELS = "eéöőüű";
export const ROUNDED_VOWELS = "öőüű";
// The vowel of the possessive a day of a month takes: 20-a, 15-e, 20-án, 15-én
export const POSSESSIVE_VOWELS = "aáeé";

// The two- and three-letter consonants, doubled on their first letter: egy, eggyel; húsz, hússzal
export const DIGRAPHS = ["dzs", "gy", "sz", "cs", "ny", "ly", "zs", "ty"] as const;

// 4-három: a number word read before, not a suffix (but 5-öt, the accusative of öt, is one)
export const NUMBER_STARTS = [
  "egy",    "kettő",    "két",       "három", "négy",   "öt",      "hat",     "hét",    "nyolc",
  "kilenc", "tíz",      "tizen",     "húsz",  "huszon", "harminc", "negyven", "ötven",  "hatvan",
  "hetven", "nyolcvan", "kilencven", "száz",  "ezer",   "első",    "másod",   "harmad", "nulla",
] as const;

// The starts of the longer suffixes: 3-asok, 5-ször, 10-étől
export const SUFFIX_STARTS = [
  "es", "as", "os", "ös", "sz", "ad", "ed", "od", "öd", "áig", "éig", "ától", "étől", "jé", "já",
  "ai", "ei", "nyi",
] as const;

// One-word numbers, which fuse with a one-word unit before an adjective suffix: 5%-os, ötszázalékos
export const SIMPLE: ReadonlySet<string> = new Set([
  "egy",  "két",     "három",   "négy",  "öt",     "hat",    "hét",      "nyolc",     "kilenc", "tíz",
  "húsz", "harminc", "negyven", "ötven", "hatvan", "hetven", "nyolcvan", "kilencven", "száz",   "ezer",
]);

// Words after which a 2 is said alone (kettő), not as a count of a noun (két): 2 és 3, 2 után, 2 lett
export const ALONE: ReadonlySet<string> = new Set([
  "és",      "vagy",   "is",      "meg",     "pedig",    "a",     "az",      "egy",     "de",     "sem",
  "se",      "s",      "mint",    "közül",   "után",     "előtt", "óta",     "között",  "alatt",  "felett",
  "fölött",  "ellen",  "helyett", "mellett", "múlva",    "körül", "szerint", "volt",    "lett",   "lesz",
  "van",     "vannak", "voltak",  "lettek",  "ez",       "azaz",  "illetve", "vagyis",  "plusz",  "mínusz",
  "per",     "x",      "szor",    "egyenlő", "hogy",     "ha",    "már",     "még",     "csak",   "pont",
  "előtti",  "utáni",  "ellenére", "alá",    "fölé",     "felé",  "kezdve",  "fölötti", "feletti", "alatti",
  "közötti", "körüli", "nem",     "lehet",   "kerül",    "jön",
]);

// Month names, as written in a date: 2024. március 15.
export const MONTHS = [
  "január", "február", "március",   "április", "május",    "június",
  "július", "augusztus", "szeptember", "október", "november", "december",
] as const;

// Currencies, said after the amount wherever the symbol stands: €500, ötszáz euró
export const CURRENCIES: Readonly<Record<string, string>> = {
  "¢": "cent",
  "Ft": "forint",       "ft": "forint",       "HUF": "forint",      "forint": "forint",   "€": "euró",
  "EUR": "euró",        "euró": "euró",       "euro": "euró",       "$": "dollár",
  "USD": "dollár",      "dollár": "dollár",   "£": "font",          "GBP": "font",
  "CHF": "svájci frank", "¥": "jen",          "JPY": "jen",         "RON": "lej",
  "lej": "lej",         "PLN": "zloty",       "CZK": "cseh korona", "rubel": "rubel",
  "eFt": "ezer forint", "e Ft": "ezer forint", "MFt": "millió forint", "mFt": "millió forint",
  "M Ft": "millió forint", "mrd Ft": "milliárd forint", "Mrd Ft": "milliárd forint",
  "millió Ft": "millió forint", "milliárd Ft": "milliárd forint", "ezer Ft": "ezer forint",
};

// Scales after a number: 5 ezer, 10 millió, 3 mrd
export const SCALES: Readonly<Record<string, string>> = {
  "ezer": "ezer",       "millió": "millió",   "milliárd": "milliárd", "mrd": "milliárd",
  "Mrd": "milliárd",    "md": "milliárd",     "billió": "billió",
};

// Units, said whole after the number
export const UNITS: Readonly<Record<string, string>> = {
  "km": "kilométer",       "m": "méter",             "cm": "centiméter",     "mm": "milliméter",
  "dm": "deciméter",       "m²": "négyzetméter",     "m2": "négyzetméter",   "km²": "négyzetkilométer",
  "km2": "négyzetkilométer", "nm": "nanométer",      "µm": "mikrométer",     "m³": "köbméter",
  "m3": "köbméter",        "cm³": "köbcentiméter",   "cm3": "köbcentiméter", "ha": "hektár",
  "kg": "kilogramm",       "g": "gramm",             "dkg": "dekagramm",     "mg": "milligramm",
  "µg": "mikrogramm",      "μg": "mikrogramm",       "t": "tonna",           "l": "liter",
  "dl": "deciliter",       "cl": "centiliter",       "ml": "milliliter",     "hl": "hektoliter",
  "km/h": "kilométer per óra", "km/ó": "kilométer per óra", "m/s": "méter per másodperc",
  "°C": "Celsius-fok",     "° C": "Celsius-fok",     "C°": "Celsius-fok",  "°С": "Celsius-fok",  "C fok": "Celsius-fok",  "°": "fok",             "K": "kelvin",
  "W": "watt",             "kW": "kilowatt",         "MW": "megawatt",       "GW": "gigawatt",
  "kWh": "kilowattóra",    "MWh": "megawattóra",     "GWh": "gigawattóra",   "TWh": "terawattóra",
  "V": "volt",             "kV": "kilovolt",         "A": "amper",           "mAh": "milliamperóra",
  "Hz": "hertz",           "kHz": "kilohertz",       "MHz": "megahertz",     "GHz": "gigahertz",
  "B": "bájt",             "kB": "kilobájt",         "KB": "kilobájt",       "MB": "megabájt",
  "GB": "gigabájt",        "TB": "terabájt",         "Mbps": "megabit per másodperc",
  "MB/s": "megabájt per másodperc", "kB/s": "kilobájt per másodperc", "GB/s": "gigabájt per másodperc",
  "Mbit/s": "megabit per másodperc", "Gbit/s": "gigabit per másodperc",
  "LE": "lóerő",           "le": "lóerő",            "Nm": "newtonméter",    "dB": "decibel",
  "db": "darab",           "ó": "óra",               "perc": "perc",         "mp": "másodperc",
  "s": "másodperc",        "h": "óra",               "min": "perc",          "ms": "milliszekundum",
  "‰": "ezrelék",          "fő": "fő",               "MP": "megapixel",      "Mt": "megatonna",      "kt": "kilotonna",
};

// What an amount is counted by after a slash: Ft/hó, forint havonta
export const PER: Readonly<Record<string, string>> = {
  "hó": "havonta",  "év": "évente",  "kg": "kilogrammonként", "fő": "fejenként",
  "nap": "naponta", "db": "darabonként", "m²": "négyzetméterenként", "m2": "négyzetméterenként",
  "liter": "literenként", "l": "literenként", "óra": "óránként", "ó": "óránként",
  "hét": "hetente", "m3": "per köbméter", "m³": "per köbméter", "fõ": "fejenként",
};

// Measures after which a decimal ,5 is said as a half: 2,5 óra, két és fél óra
export const HALVES: ReadonlySet<string> = new Set([
  "óra",      "órás",     "órát",     "órán",     "órával",   "év",       "évvel",    "évet",
  "éves",     "évig",     "hónap",    "hónapot",  "hónapos",  "nap",      "napot",    "perc",
  "percet",   "kilométer", "kilométert", "kilométeres", "méter", "méteres",  "métert",   "liter",
  "litert",   "literes",  "kiló",     "kilót",    "kilogramm", "tonna",   "tonnát",   "millió",
  "milliót",  "milliárd", "milliárdot", "ezer",   "pont",     "pontot",   "gól",      "hét",
  "hetet",    "centi",    "centiméter", "fok",
]);

// Words of a street, after which a number with a dot is a house number: Kossuth utca 5.
export const STREETS: ReadonlySet<string> = new Set([
  "utca", "u", "út", "útja", "tér", "tere", "körút", "krt", "sor", "köz", "fasor", "sétány", "rakpart",
  "rakpartja", "park", "lakótelep", "dűlő", "ltp", "sgt", "sugárút", "utcai", "szám", "sz", "hrsz",
]);

// Articles, after which a lone Roman numeral ending a text is an ordinal: a XX.
export const ARTICLES: ReadonlySet<string> = new Set(["a", "az", "egy"]);

// Starts of the days of the week, as a time follows them: szombaton 19.30-kor
export const WEEKDAYS = ["hétfő", "kedd", "szerd", "csütörtök", "péntek", "szombat", "vasárnap"] as const;

// Words around a clock time written with a dot: reggel 8.30, 8.30-kor
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "reggel", "délelőtt", "délután", "este", "éjjel", "éjfél", "hajnal", "hajnali", "reggeli", "esti",
  "délutáni", "délelőtti", "kezdés", "kezdete", "kezdődik", "kezdődő", "órakor", "pontban", "de", "du",
  "kb", "körülbelül", "mintegy", "nagyjából", "kezdéssel", "kezdési", "egészen",
]);

// Common surnames that are not also given names: Kovács V. Péter opens a text with a surname and an initial,
// but Özvegye I. Lajos with a word and a king
export const SURNAMES = new Set([
  "nagy", "kovács", "tóth", "szabó", "horváth", "varga", "kiss", "molnár", "németh", "farkas",
  "balogh", "papp", "takács", "juhász", "lakatos", "mészáros", "oláh", "rácz", "fekete", "szilágyi",
  "török", "fehér", "gál", "kis", "szűcs", "kocsis", "pintér", "fodor", "szalai", "sipos",
  "magyar", "gulyás", "bíró", "katona", "balog", "boros", "fazekas", "orosz", "somogyi", "veres",
  "budai", "vincze", "hegedűs", "deák", "pap", "illés", "vass", "szőke", "fábián", "vörös",
  "lengyel", "bognár", "jónás", "szekeres", "hajdu", "halász", "székely", "gáspár", "kozma", "pásztor",
  "bakos", "dudás", "virág", "hegyi", "barta", "hajdú", "novák", "soós", "nemes", "pataki",
  "balla", "kun", "kerekes", "bodnár", "csonka", "sárközi", "szűts", "bozsó", "rigó",
]);

// Regnal names: IV. Béla, XIV. Lajos; Louis XIV (tizennegyedik Louis)
const ROMAN_NAMES = [
  "istván",   "lászló",   "béla",     "endre",    "lajos",    "mátyás",   "ferenc",   "károly",
  "józsef",   "rákóczi",  "pius",     "benedek",  "henrik",   "frigyes",  "napóleon", "erzsébet",
  "mária",    "lipót",    "ottokár",  "géza",     "andrássy", "ulászló",  "miksa",    "rudolf",
  "vilmos",   "jakab",    "györgy",   "sándor",   "miklós",   "péter",    "pál",      "leó",
  "gergely",  "ince",     "kelemen",  "orbán",    "bonifác",  "sixtus",   "luis",     "louis",
  "henry",    "charles",  "george",   "edward",   "elizabeth", "william", "richard",  "james",
  "philip",   "felipe",   "juan",     "carlos",   "ludwig",   "friedrich", "wilhelm", "ramszesz",
  "ramses",   "iván",     "katalin",  "konstantin", "jános",  "dávid",    "bertalan", "kristóf",
  "ferdinánd", "ferdinand", "izabella", "ottó", "otto", "szulejmán", "mehmed", "murád", "leopold", "jenő",
  "róbert", "gusztáv",  "vazul",    "salamon",  "kálmán",   "imre",     "zsigmond", "albert",   "sobieski",
];

export const ROMAN_CUES: RomanCues = {
  names: new Set(ROMAN_NAMES),
  before: new Set(["fejezet", "rész", "kötet", "évad", "felvonás", "cikk", "tétel", "nb"]),
  after: new Set([
    ...ROMAN_NAMES,
    "század", "századi", "századig", "században", "századból", "századtól", "évezred",
    "kerület", "kerületi", "kerületben", "világháború", "világháborúban", "világháborús",
    "osztály", "osztályú", "fokú", "rendű", "helyezett", "emelet", "em", "félév", "negyedév",
    "negyedévben", "negyedévi", "évfolyam", "liga", "díj", "korcsoport", "hadtest", "hadsereg",
    "zsinat", "kongresszus", "ker", "körzet",
  ]),
};

// 12.05.2020: the day first, as written in Transylvania and abroad
export const DATE_FORMAT = dateFormat({ separators: ".", boundaries: ".,/-", shortYear: false });

// 31/12/2024: with slashes and a four-digit year; not 5/10/15, nor 23/09, as a day and a month come month first
export const SLASH_DATE_FORMAT = dateFormat({ boundaries: ".,/-", dayFirst: false, shortYear: false });

// 06 30 123 4567, 06-30/123-4567, 06 1 234 5678: a leading zero, then the area code and the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 2], [1, 2], [3, 3], [4, 4]], separators: " -/", leadingZero: true }),
  phoneFormat({ groups: [[2, 2], [1, 2], [3, 3], [2, 2], [2, 2]], separators: " -/", leadingZero: true }),
  phoneFormat({ groups: [[2, 2], [1, 2], [7, 7]], separators: " -/", leadingZero: true }),
  // 0267 352 552, 0745-415-852: a Romanian number, read by Hungarians in Transylvania
  phoneFormat({ groups: [[4, 4], [3, 3], [3, 3]], separators: " -", leadingZero: true }),
  // +36 70/338-4534, +36 1 234 5678
  phoneFormat({ groups: [[1, 2], [3, 3], [4, 4]], separators: " /-", prefix: "+36 " }),
  phoneFormat({ groups: [[1, 2], [3, 3], [3, 3]], separators: " /-", prefix: "+36 " }),
];

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.",
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true,
  shortSeasons: true, per: PER, wholeSeconds: false,
  codeCues: ["szám", "id"],
  durationCues: ["tart", "hossz"],
  minuteWords: ["perc", "percig"],
  versions: new Set(["verzió", "verziója"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "pont", dot: "pont", range: "-", by: "x", score: "-", minus: "mínusz",
  plus: "plusz", fraction: " egész ", half: " és fél", rating: "per",
};

// 10 > 5: between two numbers, a space on each side
function compares(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  return (
    head.length > 1 && head[head.length - 1] === " " && isDigit(head[head.length - 2]) &&
    tail.length > 1 && tail[0] === " " && isDigit(tail[1])
  );
}

// 35 dollár/hónapra, 75 mikrogramm/köbméter: between a word counted by a number and the word it is per (not és/vagy)
function perUnit(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  let start = head.length;
  while (start > 0 && isAlpha(head[start - 1])) {
    start--;
  }
  const word = str(head, start);
  const digit = start > 0 && head[start - 1] === " " ? start - 1 : start;
  const next = tail[0] === " " ? 1 : 0;
  return (
    // (km/h, Ft/kg: the units, read with the numbers)
    word.length >= 3 && word !== "és" && word !== "vagy" && digit > 0 && isDigit(head[digit - 1]) &&
    tail.length > next && isAlpha(tail[next])
  );
}

export const SYMBOLS: Readings = {
  "&": ["és"],         "€": ["euró"],          "$": ["dollár"],     "£": ["font"],
  "+": ["plusz"],      "=": ["egyenlő"],       "@": ["kukac"],      "%": ["százalék"],
  "‰": ["ezrelék"],    "°": ["fok"],           "°C": ["Celsius-fok"], "#": [{ words: "sharp", when: afterNote }, "kettőskereszt"],
  "²": ["négyzet"],    "π": ["pí"],            "×": ["szor"],       "½": ["fél"],
  "§": ["paragrafus"], "§§": ["paragrafusok"], "±": ["plusz-mínusz"], "+/-": ["plusz-mínusz"],
  "≥": ["nagyobb vagy egyenlő"], "≤": ["kisebb vagy egyenlő"],
  ">=": ["nagyobb vagy egyenlő"], "<=": ["kisebb vagy egyenlő"], "≠": ["nem egyenlő"],
  "÷": ["osztva"],
  // Only before a number: p<0.05, ~145
  "<": [{ words: "kisebb, mint", when: beforeValue }, { words: "kisebb, mint", when: compares }],
  ">": [{ words: "nagyobb, mint", when: beforeValue }, { words: "nagyobb, mint", when: compares }],
  "~": [{ words: "körülbelül", when: beforeValue }],
  "/": [{ words: "per", when: perUnit }],
  "≈": [{ words: "körülbelül", when: beforeValue }],
};

// After a number, or a number and its dot: 5 o., 12. o.
function afterNumber(context: Context): boolean {
  const head = context.head();
  let end = head.length;
  while (end > 0 && (head[end - 1] === " " || head[end - 1] === ".")) {
    end--;
  }
  return end > 0 && isDigit(head[end - 1]);
}

// Before a word in lower case: 1. sz. melléklet (számú)
function beforeLower(context: Context): boolean {
  const next = context.after();
  return next !== "" && isLower(String.fromCodePoint(next.codePointAt(0)!));
}

// The abbreviations, and each one written in lower case also capitalized, as a sentence starts with it: Szept. 1-jén
function withCapitals(readings: Record<string, readonly Reading[]>): Readings {
  for (const [key, reading] of Object.entries(readings)) {
    // not c., which capitalized is an initial
    if (isLower(key[0]) && key.length > 2) {
      const capital = toUpper(key[0]) + key.slice(1);
      readings[capital] ??= reading;
    }
  }
  return readings;
}

export const TERMS: Terms = {
  abbreviations: withCapitals({
    "kb.": ["körülbelül"],
    "Kb.": ["Körülbelül"],
    "kb": [{ words: "körülbelül", when: beforeNumber }],
    "stb.": ["és a többi"],
    "ill.": ["illetve"],
    "pl.": ["például"],
    "Pl.": ["Például"],
    "dr.": ["doktor"],
    "prof.": ["professzor"],
    "Dr.": ["doktor"],
    "ún.": ["úgynevezett"],
    "Ún.": ["Úgynevezett"],
    "vö.": ["vesd össze"],
    "krt.": ["körút"],
    "pu.": ["pályaudvar"],
    "em.": ["emelet"],
    "hrsz.": ["helyrajzi szám"],
    "ker.": ["kerület"],
    "évf.": ["évfolyam"],
    "bek.": ["bekezdés"],
    "ford.": ["fordította"],
    "ifj.": ["ifjabb"],
    "id.": [{ words: "idősebb", when: beforeName }],
    "gr.": [{ words: "gróf", when: beforeName }],
    "átl.": ["átlag"],
    "mln": [{ words: "millió", when: afterNumber }],
    "özv.": ["özvegy"],
    "min.": [{ words: "perc", when: afterNumber }, "minimum"],
    "max.": ["maximum"],
    "tel.": ["telefon"],
    "Tel.": ["Telefon"],
    "Korm. rendelet": ["kormányrendelet"],
    "Korm. határozat": ["kormányhatározat"],
    "Korm.": ["kormány"],
    "Bp.": ["Budapest"],
    "Mo.": ["Magyarország"],
    "Kft.": ["káefté"],
    "kft.": ["káefté"],
    "Zrt.": ["zéerté"],
    "zrt.": ["zéerté"],
    "Nyrt.": ["enyerté"],
    "nyrt.": ["enyerté"],
    "Bt.": ["bété"],
    "Btk.": ["bétéká"],
    "Ptk.": ["pétéká"],
    "Kr. e.": ["Krisztus előtt"],
    "Kr. u.": ["Krisztus után"],
    "Kr.e.": ["Krisztus előtt"],
    "Kr.u.": ["Krisztus után"],
    "i. e.": ["időszámításunk előtt"],
    "i. sz.": ["időszámításunk szerint"],
    "i.e.": ["időszámításunk előtt"],
    "i.sz.": ["időszámításunk szerint"],
    "de.": [{ words: "délelőtt", when: beforeNumber }],
    "du.": [{ words: "délután", when: beforeNumber }],
    "sz.": [{ words: "számú", when: beforeLower }, "szám"],
    "o.": [{ words: "oldal", when: afterNumber }],
    "u.": [{ words: "utca", when: beforeNumber }],
    "szerk.": [{ words: "szerkesztette", when: beforeName }, "szerkesztő"],
    "c.": ["című"],
    "ld.": ["lásd"],
    "vs.": ["versus"],
    "km/órás": ["kilométer per órás"],
    "km/óra": ["kilométer per óra"],
    "km/órával": ["kilométer per órával"],
    "km/órát": ["kilométer per órát"],
    "db.": [{ words: "darab", when: afterDigit }],
    "Ft.": [{ words: "forint", when: afterDigit }],
    "jan.": ["január"],
    "febr.": ["február"],
    "márc.": ["március"],
    "ápr.": ["április"],
    "máj.": ["május"],
    "jún.": ["június"],
    "júl.": ["július"],
    "aug.": ["augusztus"],
    "szept.": ["szeptember"],
    "okt.": ["október"],
    "nov.": ["november"],
    "dec.": ["december"],
  }),
  web: { dot: "pont", at: "kukac", slash: "per", hyphen: "kötőjel", underscore: "alulvonás", backslash: "fordított perjel", colon: "kettőspont", tilde: "tilde",
    digits: ["nulla", "egy", "kettő", "három", "négy", "öt", "hat", "hét", "nyolc", "kilenc"],
    cut: true, cutBare: true, www: "vévévé", numbers: true, loneNumbers: true, domains: new Set(["hu"]),
  },
  closing: new Set(["stb.", "kb.", "pl.", "ill.", "Kft.", "Zrt.", "Nyrt.", "Bt."]),
};
