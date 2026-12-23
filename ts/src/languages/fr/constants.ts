import { dateFormat, keysOf, notation, phoneFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import { addWeekdays, type Terms } from "../../steps/terms.ts";
import { stripped, lastWords, type Context } from "../../text/context.ts";
import type { Keys } from "../../text/scan.ts";
import { afterAny, afterDegrees, afterDigit, afterOrdinal, afterPlural, beforeName, besideOther, beforeNumber, beforeValue, comparesName, type Readings, afterNote } from "../../text/readings.ts";
import { size } from "../../text/strings.ts";
import { isUpper } from "../../text/unicode.ts";
import { Prime, type Forms, type Joiners } from "../grammar.ts";

export const ONES = [
  "zéro", "un",   "deux",  "trois",  "quatre",   "cinq",   "six",   "sept",     "huit",     "neuf",
  "dix",  "onze", "douze", "treize", "quatorze", "quinze", "seize", "dix-sept", "dix-huit", "dix-neuf",
] as const;

// Tens, where 70 and 90 are built on 60 and 80: soixante-dix, quatre-vingt-dix
export const TENS = ["", "dix", "vingt", "trente", "quarante", "cinquante", "soixante", "", "quatre-vingt"] as const;

export const MONTHS = [
  "janvier", "février", "mars",      "avril",   "mai",      "juin",
  "juillet", "août",    "septembre", "octobre", "novembre", "décembre",
] as const;

export const WEEKDAYS: ReadonlySet<string> = new Set([
  "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi", "dimanche",
]);

export const CURRENCIES: Readonly<Record<string, Forms>> = {
  // Millions and billions written with the currency: 3,5 M€
  "Md€": { one: "milliard d'euros", many: "milliards d'euros" }, "Mds€": { one: "milliard d'euros", many: "milliards d'euros" }, "Md$": { one: "milliard de dollars", many: "milliards de dollars" },
  "¢": { one: "cent", many: "cents" },
  "€": { one: "euro", many: "euros" },    "$": { one: "dollar", many: "dollars" }, "£": { one: "livre", many: "livres" },
  "CHF": { one: "franc suisse", many: "francs suisses" }, "M€": { one: "million d'euros", many: "millions d'euros" },
  "€uros": { one: "euro", many: "euros" }, "US$": { one: "dollar", many: "dollars" },
  "EUR": { one: "euro", many: "euros" }, "USD": { one: "dollar américain", many: "dollars américains" }, "GBP": { one: "livre", many: "livres" },
  "PLN": { one: "zloty", many: "zlotys" }, "CZK": { one: "couronne tchèque", many: "couronnes tchèques" },
  "M$": { one: "million de dollars", many: "millions de dollars" }, "G$": { one: "milliard de dollars", many: "milliards de dollars" },
  // A price per unit: 2 000 €/mois
  "€/mois": { one: "euro par mois", many: "euros par mois" }, "€/an": { one: "euro par an", many: "euros par an" },
  "€/jour": { one: "euro par jour", many: "euros par jour" }, "€/semaine": { one: "euro par semaine", many: "euros par semaine" },
  "€/h": { one: "euro de l'heure", many: "euros de l'heure" }, "€/heure": { one: "euro de l'heure", many: "euros de l'heure" },
  "€/nuit": { one: "euro la nuit", many: "euros la nuit" }, "€/personne": { one: "euro par personne", many: "euros par personne" },
  "€/kg": { one: "euro le kilo", many: "euros le kilo" }, "€/m²": { one: "euro le mètre carré", many: "euros le mètre carré" },
  "€/l": { one: "euro le litre", many: "euros le litre" },
};

export const SCALES: Readonly<Record<string, string>> = {
  millions: "millions", million: "million", milliards: "milliards", milliard: "milliard",
  k: "mille",           K: "mille",
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "mAh": { one: "milliampère-heure", many: "milliampères-heures" },
  "x": { one: "fois", many: "fois" },
  "°F": { one: "degré Fahrenheit", many: "degrés Fahrenheit" },
  "″": { one: "pouce", many: "pouces" },
  "km":     { one: "kilomètre", many: "kilomètres" },           "m":    { one: "mètre", many: "mètres" },
  "cm":     { one: "centimètre", many: "centimètres" },         "mm":   { one: "millimètre", many: "millimètres" },
  "nm":     { one: "nanomètre", many: "nanomètres" },           "m²":   { one: "mètre carré", many: "mètres carrés" },
  "km²":    { one: "kilomètre carré", many: "kilomètres carrés" }, "m³": { one: "mètre cube", many: "mètres cubes" },
  "ha":     { one: "hectare", many: "hectares" },               "kg":   { one: "kilogramme", many: "kilogrammes" },
  "g":      { one: "gramme", many: "grammes" },                 "mg":   { one: "milligramme", many: "milligrammes" },
  "t":      { one: "tonne", many: "tonnes" },                   "l":    { one: "litre", many: "litres" },
  "L":      { one: "litre", many: "litres" },                   "cl":   { one: "centilitre", many: "centilitres" },
  "ml":     { one: "millilitre", many: "millilitres" },         "mL":   { one: "millilitre", many: "millilitres" },
  "km/h":   { one: "kilomètre par heure", many: "kilomètres par heure" }, "°C": { one: "degré Celsius", many: "degrés Celsius" },
  "°":      { one: "degré", many: "degrés" },                   "To":   { one: "téraoctet", many: "téraoctets" },
  "Go":     { one: "gigaoctet", many: "gigaoctets" },           "Mo":   { one: "mégaoctet", many: "mégaoctets" },
  "Ko":     { one: "kilooctet", many: "kilooctets" },           "GHz":  { one: "gigahertz", many: "gigahertz" },
  "MHz":    { one: "mégahertz", many: "mégahertz" },            "Hz":   { one: "hertz", many: "hertz" },
  "kW":     { one: "kilowatt", many: "kilowatts" },             "kWh":  { one: "kilowattheure", many: "kilowattheures" },
  "W":      { one: "watt", many: "watts" },                     "V":    { one: "volt", many: "volts" },
  "Mbit/s": { one: "mégabit par seconde", many: "mégabits par seconde" }, "min": { one: "minute", many: "minutes" },
  "s":      { one: "seconde", many: "secondes" },
  "ch": { one: "cheval", many: "chevaux" },
  "ko": { one: "kilooctet", many: "kilooctets" },
  "ms": { one: "milliseconde", many: "millisecondes" },
  "pts": { one: "point", many: "points" },
  "kms": { one: "kilomètre", many: "kilomètres" },
  "Ha": { one: "hectare", many: "hectares" },
  "Kg": { one: "kilogramme", many: "kilogrammes" },
  "mn": { one: "minute", many: "minutes" },
  "sec": { one: "seconde", many: "secondes" },
  "dB": { one: "décibel", many: "décibels" },
  "MVA": { one: "mégavoltampère", many: "mégavoltampères" },
  "kV": { one: "kilovolt", many: "kilovolts" },
  "Mhz": { one: "mégahertz", many: "mégahertz" },
  "Mbits/s": { one: "mégabit par seconde", many: "mégabits par seconde" },
  "Gbit/s": { one: "gigabit par seconde", many: "gigabits par seconde" },
  "° C": { one: "degré Celsius", many: "degrés Celsius" },
  "p.": { one: "page", many: "pages" },
  "pp.": { one: "page", many: "pages" },
  "Gbps": { one: "gigabit par seconde", many: "gigabits par seconde" },
  "gHz": { one: "gigahertz", many: "gigahertz" },
};

export const FRACTIONS: Fractions = {
  "1/2": "un demi", "1/3": "un tiers", "2/3": "deux tiers", "1/4": "un quart", "3/4": "trois quarts",
};

// Words after a fraction which mark it as one: 1/3 d'eau
export const FRACTION_WORDS: ReadonlySet<string> = new Set(["de", "du", "des", "d'"]);

// Conjunctions between two numbers which share the noun after the second: 1 ou 2 places
export const CONJUNCTIONS: ReadonlySet<string> = new Set(["et", "ou"]);

// Nouns in -e, -té, -tion, -sion, and -aison are feminine unless listed below or ending like a masculine noun; other
// feminine nouns are listed
export const FEMININE_NOUNS: ReadonlySet<string> = new Set([
  "fois", "voix", "nuit", "part", "dent", "main", "fleur", "mort", "photo", "vidéo", "radio", "moto",
  "eau", "loi", "foi", "fin", "faim", "peur", "mer", "cour", "tour", "souris", "noix", "paix", "croix",
  "forêt", "image", "page", "plage", "cage", "nage", "rage", "chanson", "leçon", "façon", "boisson",
  "prison", "cuisson", "sœur", "fourmi", "clé", "paroi", "tribu", "vertu", "brebis", "perdrix",
]);
export const FEMININE_ENDINGS = ["té", "tion", "sion", "aison"] as const;
export const MASCULINE_IN_E: ReadonlySet<string> = new Set([
  "horaire", "monde", "livre", "groupe", "modèle", "problème", "système", "programme", "exemple", "nombre", "membre",
  "homme", "père", "frère", "rôle", "style", "site", "espace", "service", "commerce", "couple",
  "magazine", "musée", "lycée", "verre", "chiffre", "véhicule", "stade", "poste", "signe", "rythme",
  "volume", "domaine", "vote", "texte", "téléphone", "jeune", "collège", "kilowattheure", "gramme",
  "kilogramme", "milligramme", "pourcentage", "ordre", "type", "genre", "acte", "arbre", "autre",
  "génome", "crime", "trimestre", "semestre", "siècle", "masque", "risque", "casque", "disque", "manque",
  "parc", "vice", "film", "été", "côté", "comité", "traité", "député", "pâté", "arrêté", "comté",
  "karaté", "velouté", "trophée", "hectare",
]);
export const MASCULINE_ENDINGS = ["age", "ège", "isme", "ème", "aire", "tre", "cle", "ste", "ome"] as const;

// Words after a number which are not the noun it counts
export const STOP_WORDS: ReadonlySet<string> = new Set([
  "avec", "dans", "pour", "mais", "donc", "puis", "sur", "sous", "par", "chez", "vers", "entre", "sans",
  "contre", "comme", "selon", "alors", "aussi", "déjà", "encore", "très", "plus", "moins", "tout",
  "tous", "toute", "toutes", "des", "cette", "ces", "que",
]);

export const NUMBER_WORDS: ReadonlySet<string> = new Set([
  "zéro", "un", "une", "deux", "trois", "quatre", "cinq", "six", "sept", "huit", "neuf", "dix", "onze",
  "douze", "treize", "quatorze", "quinze", "seize", "vingt", "vingts", "trente", "quarante", "cinquante",
  "soixante", "cent", "cents", "mille",
]);

// Words before a number which make it an ordinal, without the plural s of quatre-vingts and cents: les années
// quatre-vingt, page deux cent, l'an mille neuf cent
export const ORDINAL_WORDS: ReadonlySet<string> = new Set([
  "années", "année", "an", "l'an", "page", "numéro", "chapitre", "article", "chambre",
]);

// Nouns after "le 17", "la 17", "du 17" which make the number an ordinal written without its suffix: la 17 édition
export const ORDINAL_NOUNS: ReadonlySet<string> = new Set(["édition", "anniversaire", "arrondissement"]);
export const ORDINAL_ARTICLES: ReadonlySet<string> = new Set(["le", "la", "du", "au"]);

// Words before a version, which is not a date: version 3.8.10
export const VERSION_WORDS: ReadonlySet<string> = new Set(["version", "v", "ios", "android"]);

// Words before a decade written with an s: les 80s
export const DECADE_WORDS: ReadonlySet<string> = new Set(["les", "des", "aux", "dans", "années"]);

// des 80's: a decade written the English way
export const DECADE_SUFFIXES: Keys = ["'s", "’s"];

// Words before a number which make it a code: numéro 1035836, code 75001
export const CODE_WORDS: ReadonlySet<string> = new Set(["numéro", "n°", "nº", "code", "réf", "référence"]);

// Words before a time with a dot, which make it a time: à 18.30
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "à", "vers", "dès", "de", "jusqu'à", "avant", "après", "entre", "et",
]);

// Words of a text about time, which make its 3'16" and 1:51 minutes and seconds, and a lone 23″ seconds
export const PRIME_CUES: ReadonlySet<string> = new Set([
  "temps", "chrono", "chronomètre", "course", "record", "retard", "avance", "étape", "général", "vainqueur",
  "maillot", "marathon", "sprint", "finale", "demi-finales", "minutes", "secondes", "podium",
  "couru", "courir", "chronométré", "intervalle",
]);

// Words around a 6'2" which make it feet and inches: il mesure 6'2"
export const HEIGHT_CUES: ReadonlySet<string> = new Set(["mesure", "taille", "grand", "grande"]);

// A time written with prime marks: hours, minutes, and seconds; and a height, in feet and inches
export const PRIME_UNITS: Readonly<Record<Prime, Forms>> = {
  [Prime.HOUR]: { one: "heure", many: "heures" }, [Prime.MINUTE]: { one: "minute", many: "minutes" }, [Prime.SECOND]: { one: "seconde", many: "secondes" },
  [Prime.FOOT]: { one: "pied", many: "pieds" },   [Prime.INCH]: UNITS["″"],
};

// XIXe, Ier, Ire: the suffixes of an ordinal in Roman numerals
export const ROMAN_ORDINAL_SUFFIXES: Keys = ["er", "re", "ère", "e", "ème"];

// Louis XIV (quatorze), chapitre III (trois), Final Fantasy I (un), le XXI siècle (vingt et unième); XIXe and
// Ier have their own pattern
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "louis", "henri", "charles", "philippe", "françois", "jean", "paul", "jean-paul", "benoît", "léon", "pie",
    "grégoire", "clément", "innocent", "napoléon", "élisabeth", "édouard", "george", "georges", "guillaume",
    "frédéric", "nicolas", "alexandre", "pierre", "ramsès", "ferdinand", "alphonse", "carlos", "felipe",
    "victor-emmanuel", "emmanuel", "catherine", "marie", "victoria", "richard", "mehmet", "léopold", "elizabeth",
  ]),
  before: new Set([
    "chapitre", "tome", "livre", "acte", "scène", "titre", "article", "partie", "volume", "saison", "épisode",
    "annexe", "phase", "vatican", "niveau", "type", "classe", "catégorie", "l'acte",
    "l'article", "l'annexe", "l'épisode", "fantasy", "warcraft", "astron",
  ]),
  after: new Set([
    "siècle", "siècles", "millénaire", "république", "empire", "arrondissement", "congrès", "édition", "festival",
    "législature", "régiment", "corps", "armée",
  ]),
};

// Names with a regnal number which are feminine (Élisabeth Ire), and nouns after a numeral which make it feminine
export const FEMININE_NAMES: ReadonlySet<string> = new Set([
  "élisabeth", "elizabeth", "catherine", "marie", "victoria",
]);


export const FEMININE_ROMAN_NOUNS: ReadonlySet<string> = new Set([
  "république", "édition", "législature", "armée",
]);

// --- Notation: how numbers are written ---
// What an amount is counted by after a slash (par): 12 €/kg, douze euros par kilogramme
export const PER: Readonly<Record<string, string>> = {
  h: "par heure", heure: "par heure", min: "par minute", s: "par seconde", sec: "par seconde", jour: "par jour",
  j: "par jour", semaine: "par semaine", mois: "par mois", an: "par an", kg: "par kilogramme", g: "par gramme",
  t: "par tonne", tonne: "par tonne", l: "par litre", L: "par litre", ml: "par millilitre", km: "par kilomètre",
  m: "par mètre", "m²": "par mètre carré", m2: "par mètre carré", "m³": "par mètre cube", m3: "par mètre cube",
  ha: "par hectare", kWh: "par kilowattheure", MWh: "par mégawattheure", MWH: "par mégawattheure", oz: "par once",
  personne: "par personne",
};

export const NOTATION = notation({
  groupSeparators: "   .'’", decimalSeparators: ",.", timeSeparators: ":.hH", timeSuffixes: ["h", "H"],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, per: PER,
  codeCues: ["numéro", "dossier", "facture", "paiement", "référence", "id"],
  durationCues: ["dur"],
  durationPhrases: ["durée de", "durée est", "durée était", "duré seulement"],
  minuteWords: ["minutes", "min"],
  versions: new Set(["version"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2
export const JOINERS: Joiners = {
  point: "point", dot: "point", range: " à ", by: "par", score: " à ", minus: "moins", plus: "plus",
  fraction: " et ", half: " et demi", rating: "sur",
  between: new Map([["entre", " et "]]),
};

// 05/11, 05/11/2024, 1.5.2024: the year is optional
export const DATE_FORMAT = dateFormat({ separators: "./", boundaries: ".,/", yearRequired: false });

// 12-05-2024, but not 12-05, which may be a range or a score
export const DASH_DATE_FORMAT = dateFormat({ separators: "-", boundaries: ".,/" });

// 06 12 34 56 78, 06.12.34.56.78, 0612345678
export const PHONE_FORMAT = phoneFormat({
  groups: [[2, 2], [2, 2], [2, 2], [2, 2], [2, 2]], separators: " .", optionalSeparators: true,
  leadingZero: true, boundaries: ".,", closing: "",
});

// 1er, 1re, 2e, 2ème, 2nd, 3èmes
export const ORDINAL_SUFFIXES = [
  "ères", "èmes", "ère", "ere", "ème", "eme", "ers", "er", "res", "re", "es", "ndes", "nde", "nds", "nd",
  "e",    "è",
];

// 1re, 1ères: the suffixes of a feminine ordinal
export const FEMININE_ORDINAL_SUFFIXES: ReadonlySet<string> = new Set(["re", "ère", "ere", "res", "ères"]);

export const SYMBOLS: Readings = {
  // millones de US$: the dollar a number doesn't read
  "US$": ["dollars"],
  "§§": ["paragraphes"],
  "&": ["et"],       "+": ["plus"],    "=": ["égale"],   "@": ["arobase"], "%": ["pour cent"],
  "°": ["degrés"],   "§": ["paragraphe"], "#": [{ words: "sharp", when: afterNote }, "hashtag"], "²": ["carré"], "³": ["cube"],
  "π": ["pi"],       "×": ["fois"], "÷": ["divisé par"],    "½": ["un demi"], "€": ["euros"],   "$": ["dollars"],
  "£": ["livres"],   "±": ["plus ou moins"], "+/-": ["plus ou moins"], "‰": ["pour mille"],
  "≤": ["inférieur ou égal à"],
  "≥": ["supérieur ou égal à"],
  "°C": ["degrés Celsius"], "M€": ["millions d'euros"],
  // Only before a number: p<0.05, ~$145, but <i>, ->, Año~
  "<": [{ words: "inférieur à", when: comparesName }, { words: "moins de", when: beforeValue }],
  ">": [{ words: "supérieur à", when: comparesName }, { words: "plus de", when: beforeValue }],
  "~": [{ words: "environ", when: beforeValue }],
  "≈": [{ words: "environ", when: beforeValue }],
};

// Days of a month, the word before a month abbreviation in a date: 2 janv. 2003, 1er févr.
const DAYS: readonly string[] = [
  "1er", ...Array.from({ length: 31 }, (_, i) => [String(i + 1), String(i + 1).padStart(2, "0")]).flat(),
];

// XXe s., Ve s.: the century after a Roman ordinal (not after Le, De, Ce, Me)
function afterRomanOrdinal(context: Context): boolean {
  const words = lastWords(context.head(), 1);
  const word = words.length === 0 ? "" : stripped(words[words.length - 1]).join("");
  return /^([IVX]|[IVXLCDM]{2,})e$/.test(word);
}

// St-Étienne: a name after a hyphen
function beforeHyphenatedName(context: Context): boolean {
  const tail = context.tail();
  return tail.length > 1 && tail[0] === "-" && isUpper(tail[1]);
}

// M. et Mme Durand
function beforeAndMadame(context: Context): boolean {
  return context.tail().join("").startsWith(" et Mme");
}

// M. Dupont, but not the M. of J. M. Ayuso
function beforeNameNotInitial(context: Context): boolean {
  return beforeName(context) && size(context.before()) !== 1;
}

// The weekdays, by their abbreviations; mar., mer., and jeu. alone are also words (mer, jeu), so they're read only in a
// range
const WEEKDAY_ABBREVIATIONS: ReadonlyArray<readonly [string, string]> = [
  ["lun", "lundi"], ["mar", "mardi"], ["mer", "mercredi"], ["jeu", "jeudi"], ["ven", "vendredi"],
  ["sam", "samedi"], ["dim", "dimanche"],
];

// A weekday after a preposition or an article, before a day, or beside another: jusqu'à ven., le lun. 5 mai,
// lun.-ven. et sam.
const afterWeekdayWord = afterAny(["jusqu'à", "jusqu'au", "dès", "avant", "après", "le", "au", "du", "chaque"]);
const besideWeekday = besideOther(WEEKDAY_ABBREVIATIONS);
function weekday(context: Context): boolean {
  return afterWeekdayWord(context) || beforeNumber(context) || besideWeekday(context);
}

// Beside another weekday, but not after a number (le 6 mar.) or a word that makes it a noun (la mer., de jeu.): lun.,
// mer. et ven.
const afterNounWord = afterAny(["la", "de", "du", "des", "en", "un", "une"]);
function besideWeekdayOnly(context: Context): boolean {
  return besideWeekday(context) && !afterDigit(context) && !afterNounWord(context);
}

// After a feminine noun, by its ending: arrivée prév., livraison prév.
// ponytail: guesses the gender from -e and -ion, with the masculine nouns in -e listed; a gender lexicon if more matter
function afterFeminine(context: Context): boolean {
  const word = context.before();
  return (word.endsWith("e") || word.endsWith("ion")) && !MASCULINE_IN_E.has(word);
}

const TERMS_BASE: Terms = {
  abbreviations: {
    // A compass point after degrees: 35° N
    N: [{ words: "nord", when: afterDegrees }],
    S: [{ words: "sud", when: afterDegrees }],
    E: [{ words: "est", when: afterDegrees }],
    O: [{ words: "ouest", when: afterDegrees }],
    W: [{ words: "ouest", when: afterDegrees }],
    "vs.": ["contre"],
    "#": [{ words: "numéro", when: beforeNumber }],
    "No.": [{ words: "numéro", when: beforeNumber }],
    // n° 5, n° A12, le n° de réf.
    "n°": ["numéro"],
    "N°": ["numéro"],
    "nº": ["numéro"],
    "n.°": ["numéro"],
    "N.°": ["numéro"],
    "Nº": ["numéro"],
    "n.º": ["numéro"],
    "N.º": ["numéro"],
    "p.": [{ words: "page", when: beforeNumber }],
    "art.": [{ words: "article", when: beforeNumber }],
    "Art.": [{ words: "article", when: beforeNumber }],
    "pp.": [{ words: "pages", when: beforeNumber }],
    "chap.": [{ words: "chapitre", when: beforeNumber }],
    "vol.": [{ words: "volume", when: beforeNumber }],
    "fig.": [{ words: "figure", when: beforeNumber }],
    "Fig.": [{ words: "figure", when: beforeNumber }],
    "s.": [{ words: "siècle", when: afterRomanOrdinal }],
    // Before a name: M. Dupont, Dr Martin, St-Étienne
    "M.": [
      { words: "monsieur", when: beforeNameNotInitial },
      { words: "monsieur", when: beforeAndMadame },
    ],
    "Mr": [{ words: "monsieur", when: beforeName }],
    "Dr": [{ words: "docteur", when: beforeName }],
    "Dr.": [{ words: "docteur", when: beforeName }],
    "Pr": [{ words: "professeur", when: beforeName }],
    "St": [{ words: "saint", when: beforeName }, { words: "saint", when: beforeHyphenatedName }],
    "Ste": [{ words: "sainte", when: beforeName }, { words: "sainte", when: beforeHyphenatedName }],
    "Mgr": [{ words: "monseigneur", when: beforeName }],
    // After a day: 2 janv. 2003
    "janv.": [{ words: "janvier", when: afterAny(DAYS) }],
    "févr.": [{ words: "février", when: afterAny(DAYS) }],
    "fév.": [{ words: "février", when: afterAny(DAYS) }],
    "avr.": [{ words: "avril", when: afterAny(DAYS) }],
    "juil.": [{ words: "juillet", when: afterAny(DAYS) }],
    "sept.": [{ words: "septembre", when: afterAny(DAYS) }],
    "oct.": [{ words: "octobre", when: afterAny(DAYS) }],
    "nov.": [{ words: "novembre", when: afterAny(DAYS) }],
    "déc.": [{ words: "décembre", when: afterAny(DAYS) }],
    // Anywhere
    "MM.": ["messieurs"],
    "Mme": ["madame"],
    "Mmes": ["mesdames"],
    "Mlle": ["mademoiselle"],
    "Mlles": ["mesdemoiselles"],
    "Mᵐᵉ": ["madame"],
    "Mᵐᵉˢ": ["mesdames"],
    "Mˡˡᵉ": ["mademoiselle"],
    "Mˡˡᵉˢ": ["mesdemoiselles"],
    "Dʳ": ["docteur"],
    "Dʳˢ": ["docteurs"],
    "Dʳᵉ": ["docteure"],
    "Dʳᵉˢ": ["docteures"],
    "Pʳ": ["professeur"],
    "etc.": ["et cetera"],
    "Tél.": ["téléphone"],
    "tél.": ["téléphone"],
    "cf.": ["confer"],
    "env.": ["environ"],
    "c.-à-d.": ["c'est-à-dire"],
    "p. ex.": ["par exemple"],
    "J.-C.": ["Jésus-Christ"],
    "av. J.-C.": ["avant Jésus-Christ"],
    "apr. J.-C.": ["après Jésus-Christ"],
    "réf.": ["référence"],
    "Réf.": ["référence"],
    "prév.": [{ words: "prévue", when: afterFeminine }, "prévu"],
    "c. à c.": [{ words: "cuillères à café", when: afterPlural }, "cuillère à café"],
    "c. à s.": [{ words: "cuillères à soupe", when: afterPlural }, "cuillère à soupe"],
    // In an address, before a name or after a number: av. Foch, 12 av. des Chênes, bd Gambetta
    "av.": [{ words: "avenue", when: beforeName }, { words: "avenue", when: afterDigit }],
    "Av.": [{ words: "avenue", when: beforeName }, { words: "avenue", when: afterDigit }],
    bd: [{ words: "boulevard", when: beforeName }, { words: "boulevard", when: afterDigit }],
    Bd: [{ words: "boulevard", when: beforeName }, { words: "boulevard", when: afterDigit }],
    "bd.": [{ words: "boulevard", when: beforeName }, { words: "boulevard", when: afterDigit }],
    "Bd.": [{ words: "boulevard", when: beforeName }, { words: "boulevard", when: afterDigit }],
    "imp.": [{ words: "impasse", when: beforeName }, { words: "impasse", when: afterDigit }],
    Mt: [{ words: "mont", when: beforeName }],
    "Mt.": [{ words: "mont", when: beforeName }],
    sgt: [{ words: "sergent", when: beforeName }],
    Sgt: [{ words: "sergent", when: beforeName }],
    "Sgt.": [{ words: "sergent", when: beforeName }],
    // After an ordinal: au 3e ét.
    "ét.": [{ words: "étage", when: afterOrdinal }],
    "lun.": [{ words: "lundi", when: weekday }],
    // Also words (la mer., de jeu.): a weekday only beside another, lun., mer. et ven.
    "mar.": [{ words: "mardi", when: besideWeekdayOnly }],
    "mer.": [{ words: "mercredi", when: besideWeekdayOnly }],
    "jeu.": [{ words: "jeudi", when: besideWeekdayOnly }],
    "ven.": [{ words: "vendredi", when: weekday }],
    "sam.": [{ words: "samedi", when: weekday }],
    "dim.": [{ words: "dimanche", when: weekday }],
  },
  web: { dot: "point", at: "arobase", slash: "slash", hyphen: "tiret", underscore: "tiret bas", backslash: "antislash", colon: "deux-points", tilde: "tilde",
    digits: ["zéro", "un", "deux", "trois", "quatre", "cinq", "six", "sept", "huit", "neuf"],
  },
  closing: new Set(["etc."]),
};

export const TERMS: Terms = (() => {
  const abbreviations: Record<string, Readings[string]> = { ...TERMS_BASE.abbreviations };
  const closing = new Set(TERMS_BASE.closing);
  addWeekdays(abbreviations, closing, WEEKDAY_ABBREVIATIONS, "du ", " au ");
  return { ...TERMS_BASE, abbreviations, closing };
})();
