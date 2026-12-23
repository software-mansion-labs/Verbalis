import { dateFormat, keysOf, notation, phoneFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import { afterAny, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, afterDegrees, type Readings } from "../../text/readings.ts";
import { Gender, type Joiners } from "../grammar.ts";

// A noun a number counts, with its gender: un leu, doi lei; o tonă, două tone; un kilogram, două kilograme
export interface Noun {
  readonly one: string;
  readonly many: string;
  readonly gender: Gender;
}

// The numbers alone, as counted: unu, doi (două before a feminine or neuter plural)
export const ONES = [
  "zero",        "unu",          "doi",         "trei",          "patru",
  "cinci",       "șase",         "șapte",       "opt",           "nouă",
  "zece",        "unsprezece",   "doisprezece", "treisprezece",  "paisprezece",
  "cincisprezece", "șaisprezece", "șaptesprezece", "optsprezece", "nouăsprezece",
] as const;

export const TENS = [
  "", "", "douăzeci", "treizeci", "patruzeci", "cincizeci", "șaizeci", "șaptezeci", "optzeci", "nouăzeci",
] as const;

// The scales a number is said in, largest first: o mie, două mii, un milion, douăzeci de milioane
export const SCALE_NOUNS: readonly (readonly [bigint, Noun])[] = [
  [1000000000000000000n, { one: "trilion", many: "trilioane", gender: Gender.NEUTER }],
  [1000000000000000n, { one: "biliard", many: "biliarde", gender: Gender.NEUTER }],
  [1000000000000n, { one: "bilion", many: "bilioane", gender: Gender.NEUTER }],
  [1000000000n, { one: "miliard", many: "miliarde", gender: Gender.NEUTER }],
  [1000000n, { one: "milion", many: "milioane", gender: Gender.NEUTER }],
  [1000n, { one: "mie", many: "mii", gender: Gender.FEMININE }],
];

export const MONTHS = [
  "ianuarie", "februarie", "martie",     "aprilie",   "mai",       "iunie",
  "iulie",    "august",    "septembrie", "octombrie", "noiembrie", "decembrie",
] as const;

export const CURRENCIES: Readonly<Record<string, Noun>> = {
  "¢": { one: "cent", many: "cenți", gender: Gender.MASCULINE },
  "lei": { one: "leu", many: "lei", gender: Gender.MASCULINE },
  "leu": { one: "leu", many: "lei", gender: Gender.MASCULINE },
  "RON": { one: "leu", many: "lei", gender: Gender.MASCULINE },
  "MDL": { one: "leu", many: "lei", gender: Gender.MASCULINE },
  "bani": { one: "ban", many: "bani", gender: Gender.MASCULINE },
  "€": { one: "euro", many: "euro", gender: Gender.MASCULINE },
  "euro": { one: "euro", many: "euro", gender: Gender.MASCULINE },
  "EUR": { one: "euro", many: "euro", gender: Gender.MASCULINE },
  "$": { one: "dolar", many: "dolari", gender: Gender.MASCULINE },
  "USD": { one: "dolar", many: "dolari", gender: Gender.MASCULINE },
  "dolari": { one: "dolar", many: "dolari", gender: Gender.MASCULINE },
  "US$": { one: "dolar", many: "dolari", gender: Gender.MASCULINE },
  "£": { one: "liră sterlină", many: "lire sterline", gender: Gender.FEMININE },
  "GBP": { one: "liră sterlină", many: "lire sterline", gender: Gender.FEMININE },
  "CHF": { one: "franc elvețian", many: "franci elvețieni", gender: Gender.MASCULINE },
  "¥": { one: "yen", many: "yeni", gender: Gender.MASCULINE },
  "JPY": { one: "yen", many: "yeni", gender: Gender.MASCULINE },
  "ruble": { one: "rublă", many: "ruble", gender: Gender.FEMININE },
  "RUB": { one: "rublă", many: "ruble", gender: Gender.FEMININE },
  "HUF": { one: "forint", many: "forinți", gender: Gender.MASCULINE },
  "UAH": { one: "grivnă", many: "grivne", gender: Gender.FEMININE },
};

// The hundredth of a currency, by its singular: doisprezece lei și cincizeci de bani
export const CENTS: Readonly<Record<string, Noun>> = {
  "leu": { one: "ban", many: "bani", gender: Gender.MASCULINE },
  "euro": { one: "cent", many: "cenți", gender: Gender.MASCULINE },
  "dolar": { one: "cent", many: "cenți", gender: Gender.MASCULINE },
};

export const SCALES: Readonly<Record<string, Noun>> = {
  "milion": { one: "milion", many: "milioane", gender: Gender.NEUTER },
  "milioane": { one: "milion", many: "milioane", gender: Gender.NEUTER },
  "mil.": { one: "milion", many: "milioane", gender: Gender.NEUTER },
  "mil": { one: "milion", many: "milioane", gender: Gender.NEUTER },
  "mln.": { one: "milion", many: "milioane", gender: Gender.NEUTER },
  "mln": { one: "milion", many: "milioane", gender: Gender.NEUTER },
  "miliard": { one: "miliard", many: "miliarde", gender: Gender.NEUTER },
  "miliarde": { one: "miliard", many: "miliarde", gender: Gender.NEUTER },
  "mld.": { one: "miliard", many: "miliarde", gender: Gender.NEUTER },
  "mld": { one: "miliard", many: "miliarde", gender: Gender.NEUTER },
  "mii": { one: "mie", many: "mii", gender: Gender.FEMININE },
  "k": { one: "mie", many: "mii", gender: Gender.FEMININE },
};

export const UNITS: Readonly<Record<string, Noun>> = {
  "mAh": { one: "miliamper-oră", many: "miliamperi-oră", gender: Gender.MASCULINE },
  "x": { one: "dată", many: "ori", gender: Gender.FEMININE },
  "km": { one: "kilometru", many: "kilometri", gender: Gender.MASCULINE },
  "m": { one: "metru", many: "metri", gender: Gender.MASCULINE },
  "cm": { one: "centimetru", many: "centimetri", gender: Gender.MASCULINE },
  "mm": { one: "milimetru", many: "milimetri", gender: Gender.MASCULINE },
  "mp": { one: "metru pătrat", many: "metri pătrați", gender: Gender.MASCULINE },
  "m²": { one: "metru pătrat", many: "metri pătrați", gender: Gender.MASCULINE },
  "m2": { one: "metru pătrat", many: "metri pătrați", gender: Gender.MASCULINE },
  "km²": { one: "kilometru pătrat", many: "kilometri pătrați", gender: Gender.MASCULINE },
  "mc": { one: "metru cub", many: "metri cubi", gender: Gender.MASCULINE },
  "m³": { one: "metru cub", many: "metri cubi", gender: Gender.MASCULINE },
  "ha": { one: "hectar", many: "hectare", gender: Gender.NEUTER },
  "kg": { one: "kilogram", many: "kilograme", gender: Gender.NEUTER },
  "g": { one: "gram", many: "grame", gender: Gender.NEUTER },
  "gr": { one: "gram", many: "grame", gender: Gender.NEUTER },
  "mg": { one: "miligram", many: "miligrame", gender: Gender.NEUTER },
  "µg": { one: "microgram", many: "micrograme", gender: Gender.NEUTER },
  "μg": { one: "microgram", many: "micrograme", gender: Gender.NEUTER },
  "t": { one: "tonă", many: "tone", gender: Gender.FEMININE },
  "l": { one: "litru", many: "litri", gender: Gender.MASCULINE },
  "ml": { one: "mililitru", many: "mililitri", gender: Gender.MASCULINE },
  "h": { one: "oră", many: "ore", gender: Gender.FEMININE },
  "min": { one: "minut", many: "minute", gender: Gender.NEUTER },
  "s": { one: "secundă", many: "secunde", gender: Gender.FEMININE },
  "sec": { one: "secundă", many: "secunde", gender: Gender.FEMININE },
  "°C": { one: "grad Celsius", many: "grade Celsius", gender: Gender.NEUTER },
  "° C": { one: "grad Celsius", many: "grade Celsius", gender: Gender.NEUTER },
  "℃": { one: "grad Celsius", many: "grade Celsius", gender: Gender.NEUTER },
  "°F": { one: "grad Fahrenheit", many: "grade Fahrenheit", gender: Gender.NEUTER },
  "°": { one: "grad", many: "grade", gender: Gender.NEUTER },
  "km/h": { one: "kilometru pe oră", many: "kilometri pe oră", gender: Gender.MASCULINE },
  "m/s": { one: "metru pe secundă", many: "metri pe secundă", gender: Gender.MASCULINE },
  "W": { one: "watt", many: "wați", gender: Gender.MASCULINE },
  "kW": { one: "kilowatt", many: "kilowați", gender: Gender.MASCULINE },
  "KW": { one: "kilowatt", many: "kilowați", gender: Gender.MASCULINE },
  "MW": { one: "megawatt", many: "megawați", gender: Gender.MASCULINE },
  "GW": { one: "gigawatt", many: "gigawați", gender: Gender.MASCULINE },
  "kWh": { one: "kilowatt-oră", many: "kilowați-oră", gender: Gender.MASCULINE },
  "MWh": { one: "megawatt-oră", many: "megawați-oră", gender: Gender.MASCULINE },
  "GWh": { one: "gigawatt-oră", many: "gigawați-oră", gender: Gender.MASCULINE },
  "V": { one: "volt", many: "volți", gender: Gender.MASCULINE },
  "kV": { one: "kilovolt", many: "kilovolți", gender: Gender.MASCULINE },
  "Hz": { one: "hertz", many: "hertzi", gender: Gender.MASCULINE },
  "MHz": { one: "megahertz", many: "megahertzi", gender: Gender.MASCULINE },
  "GB": { one: "gigabyte", many: "gigabyți", gender: Gender.MASCULINE },
  "MB": { one: "megabyte", many: "megabyți", gender: Gender.MASCULINE },
  "TB": { one: "terabyte", many: "terabyți", gender: Gender.MASCULINE },
  "Mbps": { one: "megabit pe secundă", many: "megabiți pe secundă", gender: Gender.MASCULINE },
  "CP": { one: "cal-putere", many: "cai-putere", gender: Gender.MASCULINE },
  "dB": { one: "decibel", many: "decibeli", gender: Gender.MASCULINE },
  "kcal": { one: "kilocalorie", many: "kilocalorii", gender: Gender.FEMININE },
};

// The gender of nouns most often counted in the news, singular and plural, with the diacritics of DOOM3 (ș, ț) and
// the common forms without them; other nouns are guessed from their endings (see genderOf)
export const NOUNS: ReadonlyMap<string, Gender> = new Map<string, Gender>([
  ["an", Gender.MASCULINE], ["ani", Gender.MASCULINE], ["leu", Gender.MASCULINE], ["lei", Gender.MASCULINE],
  ["ban", Gender.MASCULINE], ["bani", Gender.MASCULINE], ["euro", Gender.MASCULINE], ["dolar", Gender.MASCULINE],
  ["dolari", Gender.MASCULINE], ["cent", Gender.MASCULINE], ["cenți", Gender.MASCULINE], ["om", Gender.MASCULINE],
  ["oameni", Gender.MASCULINE], ["copil", Gender.MASCULINE], ["copii", Gender.MASCULINE], ["metru", Gender.MASCULINE],
  ["metri", Gender.MASCULINE], ["kilometru", Gender.MASCULINE], ["kilometri", Gender.MASCULINE], ["litru", Gender.MASCULINE],
  ["litri", Gender.MASCULINE], ["pacient", Gender.MASCULINE], ["pacienți", Gender.MASCULINE], ["elev", Gender.MASCULINE],
  ["elevi", Gender.MASCULINE], ["student", Gender.MASCULINE], ["studenți", Gender.MASCULINE], ["jucător", Gender.MASCULINE],
  ["jucători", Gender.MASCULINE], ["angajat", Gender.MASCULINE], ["angajați", Gender.MASCULINE], ["cetățean", Gender.MASCULINE],
  ["cetățeni", Gender.MASCULINE], ["român", Gender.MASCULINE], ["români", Gender.MASCULINE], ["polițist", Gender.MASCULINE],
  ["polițiști", Gender.MASCULINE], ["pompier", Gender.MASCULINE], ["pompieri", Gender.MASCULINE], ["medic", Gender.MASCULINE],
  ["medici", Gender.MASCULINE], ["membru", Gender.MASCULINE], ["membri", Gender.MASCULINE], ["deputat", Gender.MASCULINE],
  ["deputați", Gender.MASCULINE], ["senator", Gender.MASCULINE], ["senatori", Gender.MASCULINE], ["candidat", Gender.MASCULINE],
  ["candidați", Gender.MASCULINE], ["turist", Gender.MASCULINE], ["turiști", Gender.MASCULINE], ["militar", Gender.MASCULINE],
  ["militari", Gender.MASCULINE], ["soldat", Gender.MASCULINE], ["soldați", Gender.MASCULINE], ["locuitor", Gender.MASCULINE],
  ["locuitori", Gender.MASCULINE], ["participant", Gender.MASCULINE], ["participanți", Gender.MASCULINE], ["bărbat", Gender.MASCULINE],
  ["bărbați", Gender.MASCULINE], ["băiat", Gender.MASCULINE], ["băieți", Gender.MASCULINE], ["frate", Gender.MASCULINE],
  ["frați", Gender.MASCULINE], ["fiu", Gender.MASCULINE], ["fii", Gender.MASCULINE], ["câine", Gender.MASCULINE],
  ["câini", Gender.MASCULINE], ["pas", Gender.MASCULINE], ["pași", Gender.MASCULINE], ["ministru", Gender.MASCULINE],
  ["miniștri", Gender.MASCULINE], ["primar", Gender.MASCULINE], ["primari", Gender.MASCULINE], ["profesor", Gender.MASCULINE],
  ["profesori", Gender.MASCULINE], ["salariat", Gender.MASCULINE], ["salariați", Gender.MASCULINE], ["vecin", Gender.MASCULINE],
  ["vecini", Gender.MASCULINE], ["pensionar", Gender.MASCULINE], ["pensionari", Gender.MASCULINE], ["suspect", Gender.MASCULINE],
  ["suspecți", Gender.MASCULINE], ["rănit", Gender.MASCULINE], ["răniți", Gender.MASCULINE], ["mort", Gender.MASCULINE],
  ["morți", Gender.MASCULINE], ["kilowatt", Gender.MASCULINE], ["kilowați", Gender.MASCULINE], ["megawați", Gender.MASCULINE],
  ["centimetri", Gender.MASCULINE], ["milimetri", Gender.MASCULINE], ["milimetru", Gender.MASCULINE], ["cai", Gender.MASCULINE],
  ["arbori", Gender.MASCULINE], ["copaci", Gender.MASCULINE], ["munți", Gender.MASCULINE], ["dinți", Gender.MASCULINE],
  ["gigabyți", Gender.MASCULINE], ["megabiți", Gender.MASCULINE], ["pacienti", Gender.MASCULINE], ["studenti", Gender.MASCULINE],
  ["angajati", Gender.MASCULINE], ["cetateni", Gender.MASCULINE], ["barbati", Gender.MASCULINE], ["politisti", Gender.MASCULINE],
  ["zi", Gender.FEMININE], ["zile", Gender.FEMININE], ["oră", Gender.FEMININE], ["ore", Gender.FEMININE],
  ["lună", Gender.FEMININE], ["luni", Gender.FEMININE], ["săptămână", Gender.FEMININE], ["săptămâni", Gender.FEMININE],
  ["saptamana", Gender.FEMININE], ["saptamani", Gender.FEMININE], ["persoană", Gender.FEMININE], ["persoane", Gender.FEMININE],
  ["femeie", Gender.FEMININE], ["femei", Gender.FEMININE], ["țară", Gender.FEMININE], ["țări", Gender.FEMININE],
  ["tari", Gender.FEMININE], ["tonă", Gender.FEMININE], ["tone", Gender.FEMININE], ["secundă", Gender.FEMININE],
  ["secunde", Gender.FEMININE], ["noapte", Gender.FEMININE], ["nopți", Gender.FEMININE], ["mașină", Gender.FEMININE],
  ["mașini", Gender.FEMININE], ["masini", Gender.FEMININE], ["familie", Gender.FEMININE], ["familii", Gender.FEMININE],
  ["mie", Gender.FEMININE], ["mii", Gender.FEMININE], ["sută", Gender.FEMININE], ["sute", Gender.FEMININE],
  ["ori", Gender.FEMININE], ["dată", Gender.FEMININE], ["lege", Gender.FEMININE], ["legi", Gender.FEMININE],
  ["carte", Gender.FEMININE], ["cărți", Gender.FEMININE], ["parte", Gender.FEMININE], ["părți", Gender.FEMININE],
  ["fată", Gender.FEMININE], ["fete", Gender.FEMININE], ["școală", Gender.FEMININE], ["școli", Gender.FEMININE],
  ["pagină", Gender.FEMININE], ["pagini", Gender.FEMININE], ["liră", Gender.FEMININE], ["lire", Gender.FEMININE],
  ["rublă", Gender.FEMININE], ["medalie", Gender.FEMININE], ["medalii", Gender.FEMININE], ["ediție", Gender.FEMININE],
  ["ediții", Gender.FEMININE], ["victorie", Gender.FEMININE], ["victorii", Gender.FEMININE], ["companie", Gender.FEMININE],
  ["companii", Gender.FEMININE], ["linie", Gender.FEMININE], ["linii", Gender.FEMININE], ["categorie", Gender.FEMININE],
  ["categorii", Gender.FEMININE], ["camere", Gender.FEMININE], ["cameră", Gender.FEMININE], ["sală", Gender.FEMININE],
  ["săli", Gender.FEMININE], ["unitate", Gender.FEMININE], ["unități", Gender.FEMININE], ["localitate", Gender.FEMININE],
  ["localități", Gender.FEMININE], ["vaccinare", Gender.FEMININE], ["doză", Gender.FEMININE], ["doze", Gender.FEMININE],
  ["kilocalorii", Gender.FEMININE], ["treime", Gender.FEMININE], ["treimi", Gender.FEMININE], ["bandă", Gender.FEMININE],
  ["benzi", Gender.FEMININE], ["bancă", Gender.FEMININE], ["bănci", Gender.FEMININE], ["stradă", Gender.FEMININE],
  ["străzi", Gender.FEMININE], ["fabrică", Gender.FEMININE], ["fabrici", Gender.FEMININE], ["mână", Gender.FEMININE],
  ["mâini", Gender.FEMININE], ["imagine", Gender.FEMININE], ["imagini", Gender.FEMININE], ["înfrângere", Gender.FEMININE],
  ["înfrângeri", Gender.FEMININE], ["alegeri", Gender.FEMININE], ["cereri", Gender.FEMININE], ["plângeri", Gender.FEMININE],
  ["seară", Gender.FEMININE], ["seri", Gender.FEMININE], ["dimineți", Gender.FEMININE], ["vacă", Gender.FEMININE],
  ["vaci", Gender.FEMININE], ["oaie", Gender.FEMININE], ["oi", Gender.FEMININE], ["floare", Gender.FEMININE],
  ["flori", Gender.FEMININE], ["soră", Gender.FEMININE], ["surori", Gender.FEMININE], ["scrisoare", Gender.FEMININE],
  ["scrisori", Gender.FEMININE], ["ou", Gender.NEUTER], ["ouă", Gender.NEUTER], ["milion", Gender.NEUTER],
  ["milioane", Gender.NEUTER], ["miliard", Gender.NEUTER], ["miliarde", Gender.NEUTER], ["procent", Gender.NEUTER],
  ["procente", Gender.NEUTER], ["kilogram", Gender.NEUTER], ["kilograme", Gender.NEUTER], ["gram", Gender.NEUTER],
  ["grame", Gender.NEUTER], ["grad", Gender.NEUTER], ["grade", Gender.NEUTER], ["minut", Gender.NEUTER],
  ["minute", Gender.NEUTER], ["hectar", Gender.NEUTER], ["hectare", Gender.NEUTER], ["loc", Gender.NEUTER],
  ["locuri", Gender.NEUTER], ["punct", Gender.NEUTER], ["puncte", Gender.NEUTER], ["caz", Gender.NEUTER],
  ["cazuri", Gender.NEUTER], ["meci", Gender.NEUTER], ["meciuri", Gender.NEUTER], ["gol", Gender.NEUTER],
  ["goluri", Gender.NEUTER], ["vot", Gender.NEUTER], ["voturi", Gender.NEUTER], ["apartament", Gender.NEUTER],
  ["apartamente", Gender.NEUTER], ["spital", Gender.NEUTER], ["spitale", Gender.NEUTER], ["sat", Gender.NEUTER],
  ["sate", Gender.NEUTER], ["județ", Gender.NEUTER], ["județe", Gender.NEUTER], ["oraș", Gender.NEUTER],
  ["orașe", Gender.NEUTER], ["etaj", Gender.NEUTER], ["etaje", Gender.NEUTER], ["proiect", Gender.NEUTER],
  ["proiecte", Gender.NEUTER], ["articol", Gender.NEUTER], ["articole", Gender.NEUTER], ["dosar", Gender.NEUTER],
  ["dosare", Gender.NEUTER], ["accident", Gender.NEUTER], ["accidente", Gender.NEUTER], ["focar", Gender.NEUTER],
  ["focare", Gender.NEUTER], ["test", Gender.NEUTER], ["teste", Gender.NEUTER], ["autoturism", Gender.NEUTER],
  ["autoturisme", Gender.NEUTER], ["vehicul", Gender.NEUTER], ["vehicule", Gender.NEUTER], ["avion", Gender.NEUTER],
  ["avioane", Gender.NEUTER], ["tren", Gender.NEUTER], ["trenuri", Gender.NEUTER], ["lucru", Gender.NEUTER],
  ["lucruri", Gender.NEUTER], ["secol", Gender.NEUTER], ["secole", Gender.NEUTER], ["deceniu", Gender.NEUTER],
  ["decenii", Gender.NEUTER], ["exemplar", Gender.NEUTER], ["exemplare", Gender.NEUTER], ["teren", Gender.NEUTER],
  ["terenuri", Gender.NEUTER], ["mandat", Gender.NEUTER], ["mandate", Gender.NEUTER], ["partid", Gender.NEUTER],
  ["partide", Gender.NEUTER],
]);

// Words after a number which are not a noun it counts, though they end like one: 2 care, 1 până
export const STOP_WORDS: ReadonlySet<string> = new Set([
  "care", "este", "aceste", "toate", "fiecare", "despre", "dintre", "printre", "între", "trebuie",
  "poate", "unde", "sale", "ale", "cele", "acele", "noastre", "voastre", "înainte", "aproape",
  "foarte", "până", "după", "dacă", "fără", "pentru", "mine", "tine", "sine", "fie",
  "face", "spune", "rămâne", "devine", "vine", "merge", "pare", "apare", "trece", "ține",
  "crește", "scade", "sunte", "inainte", "dupa", "pana", "daca", "fara", "intre", "contra",
  "asupra", "nouă", "două", "mare", "mari", "noi",
]);

// Words before a number which make it a clock hour, said in the feminine: ora două, orele douăzeci și două
export const HOUR_WORDS: ReadonlySet<string> = new Set(["ora", "orele", "orei"]);

// Words before a clock time written with a dot: ora 14.30, la 09.00
export const TIME_WORDS: ReadonlySet<string> = new Set(["ora", "orele", "orei", "la", "între"]);

// Nouns which a number after them names rather than counts, read as cardinals: locul doi, sectorul unu
export const NUMBERED_NOUNS: ReadonlySet<string> = new Set([
  "locul", "locului", "numărul", "numarul", "nr", "camera", "sectorul", "sectorului", "sector", "articolul",
  "art", "alineatul", "punctul", "capitolul", "pagina", "etapa", "grupa", "clasa", "linia", "tramvaiul",
  "autobuzul", "drumul", "dn", "dj", "sala", "lotul", "blocul", "scara", "apartamentul", "etajul",
  "poziția", "pozitia", "nivelul", "faza", "runda", "gradul", "legea", "anul", "anului", "km",
  "kilometrul", "kilometrului", "liga", "divizia", "seria", "episodul", "sezonul", "volumul", "codul", "strada",
  "str", "bulevardul", "minutul", "minutului", "ziua", "zilei", "tipul", "zona", "cartea", "numerele",
  "numărului", "sectoarele", "anii",
]);

// Words before a fraction read with "din": a numbered act (Legea nr. 55/2020, OUG 114/2018), a lottery (Loto 6/49)
export const ACT_WORDS: ReadonlySet<string> = new Set([
  "numărul", "legea", "legii", "oug", "og", "hg", "ordinul", "ordonanța", "hotărârea", "decizia",
  "decretul", "decret", "dosarul", "nr", "loto",
]);

// The words before "de" and two days, which join them with și: în noaptea de 25/26 februarie
export const NIGHT_WORDS: ReadonlySet<string> = new Set(["noaptea", "nopții", "noaptei"]);

// The words before a decade written with an apostrophe: anii '90
export const DECADE_WORDS: ReadonlySet<string> = new Set(["anii", "anilor"]);

// Starts of words of sport, which make a range of goals a score: a câștigat cu 2-1
export const SPORT_WORDS = [
  "meci", "scor", "gol", "victori", "învin", "invin", "înfrânger", "infranger", "egal", "repriz",
  "campionat", "fotbal", "handbal", "baschet", "tenis", "câștig", "castig", "semifinal", "finala", "turneu",
  "marcat", "înscris", "echipa", "echipei", "liga", "ligii", "superliga", "uefa", "set", "confrunt",
  "partida", "partidei", "duel", "medali", "sportiv",
] as const;

// Plural nouns of time after a pair of numbers, which make it a span: 2-3 zile, 10-20 ani
export const TIME_NOUNS: ReadonlySet<string> = new Set([
  "secunde", "minute", "ore", "zile", "săptămâni", "luni", "ani", "ori",
]);

// Carol I (Carol întâi), Carol al II-lea; secolul XX (secolul douăzeci), Liga I (Liga întâi)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
  "carol", "mihai", "ferdinand", "alexandru", "ștefan", "vlad", "petru", "paul", "benedict", "pius",
  "leon", "grigore", "francisc", "ludovic", "henric", "wilhelm", "frederic", "napoleon", "nicolae", "ecaterina",
  "elisabeta", "filip", "iosif", "constantin", "ioan", "ludwig", "carlos", "juan", "felipe", "george",
  "eduard", "richard", "iacob", "ivan", "mehmed", "murad", "selim", "sigismund", "rudolf", "otto",
  "gustav", "leopold", "albert", "harald", "olaf", "charles", "william", "henry", "edward", "elizabeth",
  "maximilian",
  ]),
  before: new Set([
  "secolul", "secolului", "secolele", "mileniul", "mileniului", "capitolul", "titlul", "liga", "ligii", "divizia",
  "diviziei", "clasa", "clasei", "faza", "partea", "volumul", "anexa", "categoria", "nivelul", "gradul",
  "legislatura", "dinastia", "etapa", "sectorul", "armata", "corpul", "rocky", "secțiunea", "cartea", "actul",
  "tomul",
  ]),
  after: new Set(),
};

// Feminine names, whose regnal number is feminine: Elisabeta a II-a
export const FEMININE_NAMES: ReadonlySet<string> = new Set(["ecaterina", "elisabeta", "elizabeth", "maria"]);

// The fractions which have their own words; other ones read by their denominators (o cincime, două zecimi)
export const FRACTIONS: Fractions = { "1/2": "o jumătate", "1/4": "un sfert", "3/4": "trei sferturi" };

export const DENOMINATORS: ReadonlyMap<bigint, Noun> = new Map([
  [3n, { one: "treime", many: "treimi", gender: Gender.FEMININE }],     [4n, { one: "pătrime", many: "pătrimi", gender: Gender.FEMININE }],
  [5n, { one: "cincime", many: "cincimi", gender: Gender.FEMININE }],   [6n, { one: "șesime", many: "șesimi", gender: Gender.FEMININE }],
  [7n, { one: "șeptime", many: "șeptimi", gender: Gender.FEMININE }],   [8n, { one: "optime", many: "optimi", gender: Gender.FEMININE }],
  [9n, { one: "noime", many: "noimi", gender: Gender.FEMININE }],       [10n, { one: "zecime", many: "zecimi", gender: Gender.FEMININE }],
  [100n, { one: "sutime", many: "sutimi", gender: Gender.FEMININE }],   [1000n, { one: "miime", many: "miimi", gender: Gender.FEMININE }],
]);

// Ordinal endings after a number or a Roman numeral: al 2-lea, a 2-a, al XIX-lea, a III-a
export const ORDINAL_SUFFIXES = ["-lea", "-a"] as const;

// 14.04.2022, 14/04/2022, 14-04-2022: with its year
export const DATE_FORMAT = dateFormat({ separators: "-/.", boundaries: ".,/-", shortYear: false });

// 0721 123 456, 0721.123.456, 021 312 4567: an area code with a leading zero, then the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[4, 4], [3, 3], [3, 3]], separators: " .-", leadingZero: true }),
  phoneFormat({ groups: [[3, 3], [3, 3], [4, 4]], separators: " .-", leadingZero: true }),
  phoneFormat({ groups: [[3, 3], [3, 3], [2, 2], [2, 2]], separators: " .-", leadingZero: true }),
];

// What an amount is counted by after a slash: 12 lei/kg, doisprezece lei pe kilogram
export const PER: Readonly<Record<string, string>> = {
  "h": "pe oră",
  "oră": "pe oră",
  "ora": "pe oră",
  "zi": "pe zi",
  "lună": "pe lună",
  "luna": "pe lună",
  "an": "pe an",
  "kg": "pe kilogram",
  "l": "pe litru",
  "km": "pe kilometru",
  "m": "pe metru",
  "mp": "pe metru pătrat",
  "m²": "pe metru pătrat",
  "m2": "pe metru pătrat",
  "kWh": "pe kilowatt-oră",
  "MWh": "pe megawatt-oră",
  "persoană": "pe persoană",
  "buc": "pe bucată",
  "t": "pe tonă",
  "s": "pe secundă",
  "min": "pe minut",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.",
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, per: PER,
  codeCues: ["numărul", "număr", "id"],
  durationCues: ["dur"],
  durationPhrases: ["durata de", "durată de", "durata este", "durata fost", "durat doar"],
  minuteWords: ["minute", "min"],
  versions: new Set(["versiunea", "versiune", "versiunii"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "punct", dot: "punct", range: " – ", by: "pe", score: "-", minus: "minus",
  plus: "plus", fraction: " și ", half: " și jumătate", rating: "din",
  between: new Map([["între", " și "]]),
};

export const SYMBOLS: Readings = {
  // millones de US$: the dollar a number doesn't read
  "US$": ["dolari"],
  "§§": ["paragrafele"],
  "&": ["și"],      "€": ["euro"],       "$": ["dolari"],     "£": ["lire sterline"], "+": ["plus"],
  "=": ["egal"],    "@": ["at"],         "%": ["la sută"],    "‰": ["la mie"],  "°": ["grade"],
  "#": ["diez"],    "²": ["la pătrat"],  "π": ["pi"],         "×": ["ori"], "÷": ["împărțit la"],     "½": ["o jumătate"],
  "§": ["paragraful"],
  "≥": ["mai mare sau egal cu"],
  "≤": ["mai mic sau egal cu"],
  "±": ["plus minus"],
  "+/-": ["plus minus"],
  // Only before a number: p<0.05, ~145 lei
  "<": [{ words: "mai mic decât", when: comparesName }, { words: "mai puțin de", when: beforeValue }],
  ">": [{ words: "mai mare decât", when: comparesName }, { words: "mai mult de", when: beforeValue }],
  "~": [{ words: "aproximativ", when: beforeValue }],
  "≈": [{ words: "aproximativ", when: beforeValue }],
  // Only between numbers: B*256
  "*": [{ words: "ori", when: betweenNumbers }],
};

// Days of a month, the word before a month abbreviation in a date: 2 ian. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => String(i + 1));

// A Roman numeral or an ordinal after it: sec. XX, sec. al XIX-lea
function beforeRoman(context: Context): boolean {
  const next = context.after();
  return next === "al" || (next !== "" && [...next].every((c) => "IVXLC".includes(c)));
}

// The end of a text cut after an abbreviation, which can then only be read in full: Legea nr.
function endsText(context: Context): boolean {
  return context.after() === "";
}

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "numărul", when: beforeNumber }],
    // A compass point after degrees: 35° N
    N: [{ words: "nord", when: afterDegrees }],
    S: [{ words: "sud", when: afterDegrees }],
    E: [{ words: "est", when: afterDegrees }],
    V: [{ words: "vest", when: afterDegrees }],
    W: [{ words: "vest", when: afterDegrees }],
    "fig.": [{ words: "figura", when: beforeNumber }],
    "Fig.": [{ words: "figura", when: beforeNumber }],
    "No.": [{ words: "numărul", when: beforeNumber }],
    "n°": [{ words: "numărul", when: beforeNumber }],
    "N°": [{ words: "Numărul", when: beforeNumber }],
    "nº": [{ words: "numărul", when: beforeNumber }],
    "Nº": [{ words: "Numărul", when: beforeNumber }],
    // Before a number only: nr. 5
    "nr.": [
      { words: "numărul", when: beforeNumber },
      { words: "numărul", when: endsText },
    ],
    "Nr.": [
      { words: "Numărul", when: beforeNumber },
      { words: "Numărul", when: endsText },
    ],
    "nr": [{ words: "numărul", when: beforeNumber }],
    "art.": [
      { words: "articolul", when: beforeNumber },
      { words: "articolul", when: endsText },
    ],
    "Art.": [
      { words: "Articolul", when: beforeNumber },
      { words: "Articolul", when: endsText },
    ],
    "alin.": [
      { words: "alineatul", when: beforeNumber },
      { words: "alineatul", when: endsText },
    ],
    "lit.": [{ words: "litera", when: beforeNumber }],
    "pag.": [{ words: "pagina", when: beforeNumber }],
    "p.": [{ words: "pagina", when: beforeNumber }],
    "pct.": [{ words: "punctul", when: beforeNumber }],
    "cap.": [{ words: "capitolul", when: beforeNumber }],
    "tel.": [{ words: "telefon", when: beforeNumber }],
    "ap.": [{ words: "apartamentul", when: beforeNumber }],
    "bl.": [{ words: "blocul", when: beforeNumber }],
    "sc.": [{ words: "scara", when: beforeNumber }],
    "et.": [{ words: "etajul", when: beforeNumber }],
    "km": [{ words: "kilometri", when: afterAny(["de"]) }, { words: "kilometrul", when: beforeNumber }],
    "km.": [{ words: "kilometrul", when: beforeNumber }],
    // Before a Roman numeral: sec. XX
    "sec.": [
      { words: "secolul", when: beforeRoman },
      { words: "secolul", when: endsText },
    ],
    "Sec.": [
      { words: "Secolul", when: beforeRoman },
      { words: "Secolul", when: endsText },
    ],
    // Before a name: dl. Popescu, prof. Ionescu
    "dl.": ["domnul"],
    "Dl.": ["Domnul"],
    "dl": [{ words: "domnul", when: beforeName }],
    "Dl": [{ words: "Domnul", when: beforeName }],
    "d-l": ["domnul"],
    "D-l": ["Domnul"],
    "dlui": ["domnului"],
    "d-lui": ["domnului"],
    "dna": ["doamna"],
    "dna.": ["doamna"],
    "Dna": ["Doamna"],
    "Dna.": ["Doamna"],
    "d-na": ["doamna"],
    "D-na": ["Doamna"],
    "dnei": ["doamnei"],
    "d-nei": ["doamnei"],
    "prof.": [
      { words: "profesorul", when: beforeName },
      { words: "profesorul", when: endsText },
    ],
    "Prof.": [
      { words: "Profesorul", when: beforeName },
      { words: "Profesorul", when: endsText },
    ],
    "dr.": [
      { words: "doctorul", when: beforeName },
      { words: "doctorul", when: endsText },
    ],
    "Dr.": [
      { words: "Doctorul", when: beforeName },
      { words: "Doctorul", when: endsText },
    ],
    "conf.": [{ words: "conferențiarul", when: beforeName }],
    "gen.": [{ words: "generalul", when: beforeName }],
    "col.": [{ words: "colonelul", when: beforeName }],
    "pr.": [{ words: "preotul", when: beforeName }],
    "Sf.": [{ words: "Sfântul", when: beforeName }],
    "str.": ["strada"],
    "Str.": ["Strada"],
    "bd.": ["bulevardul"],
    "Bd.": ["Bulevardul"],
    "bdul": ["bulevardul"],
    "b-dul": ["bulevardul"],
    "B-dul": ["Bulevardul"],
    "jud.": ["județul"],
    "mun.": ["municipiul"],
    // After a day: 2 ian. 2003
    "ian.": [{ words: "ianuarie", when: afterAny(DAYS) }],
    "feb.": [{ words: "februarie", when: afterAny(DAYS) }],
    "febr.": [{ words: "februarie", when: afterAny(DAYS) }],
    "mar.": [{ words: "martie", when: afterAny(DAYS) }],
    "apr.": [{ words: "aprilie", when: afterAny(DAYS) }],
    "iun.": [{ words: "iunie", when: afterAny(DAYS) }],
    "iul.": [{ words: "iulie", when: afterAny(DAYS) }],
    "aug.": [{ words: "august", when: afterAny(DAYS) }],
    "sept.": [{ words: "septembrie", when: afterAny(DAYS) }],
    "sep.": [{ words: "septembrie", when: afterAny(DAYS) }],
    "oct.": [{ words: "octombrie", when: afterAny(DAYS) }],
    "nov.": [{ words: "noiembrie", when: afterAny(DAYS) }],
    "dec.": [{ words: "decembrie", when: afterAny(DAYS) }],
    // Anywhere
    "etc.": ["etcetera"],
    "ș.a.m.d.": ["și așa mai departe"],
    "ş.a.m.d.": ["și așa mai departe"],
    "ș.a.": ["și altele"],
    "ş.a.": ["și altele"],
    "aprox.": ["aproximativ"],
    "cca.": ["circa"],
    "cca": ["circa"],
    "ca.": [{ words: "circa", when: beforeNumber }],
    "î.Hr.": ["înainte de Hristos"],
    "d.Hr.": ["după Hristos"],
    "î.e.n.": ["înaintea erei noastre"],
    "vs.": ["versus"],
    "pt": ["pentru"],
    "pt.": ["pentru"],
    "ex.": ["exemplu"],
    "max.": ["maximum"],
    "buc.": ["bucăți"],
    // A square unit without a number: lei/mp, de mp
    "mp": [{ words: "metri pătrați", when: afterAny(["de"]) }],
    "kg": [{ words: "kilograme", when: afterAny(["de"]) }],
    "ha": [{ words: "hectare", when: afterAny(["de"]) }],
    "km²": ["kilometri pătrați"],
    "m²": ["metri pătrați"],
  },
  web: { dot: "punct", at: "at", slash: "slash", hyphen: "cratimă", underscore: "underscore", backslash: "backslash", colon: "două puncte", tilde: "tildă",
    digits: ["zero", "unu", "doi", "trei", "patru", "cinci", "șase", "șapte", "opt", "nouă"],
  },
  closing: new Set(["etc.", "ș.a.", "ş.a.", "ș.a.m.d.", "ş.a.m.d."]),
};
