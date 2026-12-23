import { dateFormat, keysOf, notation, phoneFormat } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { lastWords, type Context } from "../../text/context.ts";
import { afterDigit, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Readings } from "../../text/readings.ts";
import type { Keys } from "../../text/scan.ts";
import { isAlpha, isDigit, isLower, isUpper } from "../../text/unicode.ts";
import { Gender, type Joiners } from "../grammar.ts";

type Forms = readonly [string, string, string];

// The forms of a noun a number counts, in the nominative, accusative, and genitive: ένας τόνος, τρεις τόνους, τριών
// τόνων
export interface Noun {
  readonly gender: Gender;
  readonly one: Forms;
  readonly many: Forms;
}

// A noun that doesn't decline: ευρώ, μεγαβάτ
function fixed(gender: Gender, word: string): Noun {
  return { gender, one: [word, word, word], many: [word, word, word] };
}

function noun(gender: Gender, one: Forms, many: Forms): Noun {
  return { gender, one, many };
}

// ------------------------
// ----- Number words -----
// ------------------------

// 0-19 in the neuter nominative; 1, 3, 4, 13, and 14 decline (see cardinal in greek.ts)
export const ONES = [
  "μηδέν",    "ένα",       "δύο",      "τρία",     "τέσσερα",  "πέντε",    "έξι",       "επτά",
  "οκτώ",     "εννέα",     "δέκα",     "έντεκα",   "δώδεκα",   "δεκατρία", "δεκατέσσερα", "δεκαπέντε",
  "δεκαέξι",  "δεκαεπτά",  "δεκαοκτώ", "δεκαεννέα",
] as const;

export const TENS = [
  "", "δέκα", "είκοσι", "τριάντα", "σαράντα", "πενήντα", "εξήντα", "εβδομήντα", "ογδόντα", "ενενήντα",
] as const;

// 200-900, without their endings: διακόσι-οι/-ες/-α; the genitive moves the accent: διακοσίων
export const HUNDREDS = [
  "", "", "διακόσι", "τριακόσι", "τετρακόσι", "πεντακόσι", "εξακόσι", "επτακόσι", "οκτακόσι", "εννιακόσι",
] as const;
export const HUNDREDS_GENITIVE = [
  "", "", "διακοσί", "τριακοσί", "τετρακοσί", "πεντακοσί", "εξακοσί", "επτακοσί", "οκτακοσί", "εννιακοσί",
] as const;

const TRILLION = noun(Gender.NEUTER,
  ["τρισεκατομμύριο", "τρισεκατομμύριο", "τρισεκατομμυρίου"],
  ["τρισεκατομμύρια", "τρισεκατομμύρια", "τρισεκατομμυρίων"]);
const BILLION = noun(Gender.NEUTER,
  ["δισεκατομμύριο", "δισεκατομμύριο", "δισεκατομμυρίου"],
  ["δισεκατομμύρια", "δισεκατομμύρια", "δισεκατομμυρίων"]);
const MILLION = noun(Gender.NEUTER,
  ["εκατομμύριο", "εκατομμύριο", "εκατομμυρίου"],
  ["εκατομμύρια", "εκατομμύρια", "εκατομμυρίων"]);

// The scales above a thousand, largest first: neuter nouns, counted in the neuter
export const SCALE_NOUNS: readonly (readonly [bigint, Noun])[] = [
  [1000000000000n, TRILLION],
  [1000000000n, BILLION],
  [1000000n, MILLION],
];

// The thousands from 2000 on: a feminine noun, counted in the feminine (τρεις χιλιάδες)
export const THOUSANDS = noun(Gender.FEMININE, ["χιλιάδα", "χιλιάδα", "χιλιάδας"], ["χιλιάδες", "χιλιάδες", "χιλιάδων"]);

// Ordinal stems, which take the endings of ORDINAL_ENDINGS: πρώτ-ος; the stems in -οστ take them stressed (εικοστ-ός)
export const ORDINAL_ONES = [
  "", "πρώτ", "δεύτερ", "τρίτ", "τέταρτ", "πέμπτ", "έκτ", "έβδομ", "όγδο", "ένατ", "δέκατ", "ενδέκατ",
  "δωδέκατ",
] as const;
export const ORDINAL_TENS = [
  "", "δέκατ", "εικοστ", "τριακοστ", "τεσσαρακοστ", "πεντηκοστ", "εξηκοστ", "εβδομηκοστ", "ογδοηκοστ",
  "ενενηκοστ",
] as const;
// 1000-9000: χιλιοστός, δισχιλιοστός, τρισχιλιοστός
export const ORDINAL_THOUSANDS = [
  "", "χιλιοστ", "δισχιλιοστ", "τρισχιλιοστ", "τετρακισχιλιοστ", "πεντακισχιλιοστ", "εξακισχιλιοστ", "επτακισχιλιοστ",
  "οκτακισχιλιοστ", "εννεακισχιλιοστ",
] as const;
export const ORDINAL_HUNDREDS = [
  "", "εκατοστ", "διακοσιοστ", "τριακοσιοστ", "τετρακοσιοστ", "πεντακοσιοστ", "εξακοσιοστ", "επτακοσιοστ",
  "οκτακοσιοστ", "εννιακοσιοστ",
] as const;

// The endings of an ordinal as written after its digits (1ος, 1η, 1ου), unstressed and stressed: πρώτου, εικοστού
export const ORDINAL_ENDINGS: ReadonlyMap<string, readonly [string, string]> = new Map([
  ["ος", ["ος", "ός"]],   ["ός", ["ος", "ός"]],   ["ο", ["ο", "ό"]],     ["ό", ["ο", "ό"]],
  ["ον", ["ο", "ό"]],     ["ην", ["η", "ή"]],     ["ου", ["ου", "ού"]],   ["ού", ["ου", "ού"]],  ["οι", ["οι", "οί"]],
  ["οί", ["οι", "οί"]],   ["ους", ["ους", "ούς"]], ["ούς", ["ους", "ούς"]], ["ων", ["ων", "ών"]],
  ["ών", ["ων", "ών"]],   ["η", ["η", "ή"]],     ["ή", ["η", "ή"]],     ["ης", ["ης", "ής"]],
  ["ής", ["ης", "ής"]],   ["ες", ["ες", "ές"]],   ["ές", ["ες", "ές"]],  ["α", ["α", "ά"]],
  ["ά", ["α", "ά"]],      ["ᵒˢ", ["ος", "ός"]],   ["ᵒ", ["ο", "ό"]],     ["ᵃ", ["α", "ά"]],
]);
export const ORDINAL_SUFFIXES: Keys = [...ORDINAL_ENDINGS.keys()];

// The first parts of words made with a number (45χρονος: σαρανταπεντάχρονος), stressed before the rest of the word:
// the ones, then the tens alone (τριαντάχρονος) and before a one (τριαντα-πεντάχρονος)
export const COMBINING_ONES = [
  "",          "ενά",        "δυά",       "τριά",      "τετρά",     "πεντά",     "εξά",
  "επτά",      "οκτά",       "εννιά",     "δεκά",      "εντεκά",    "δωδεκά",    "δεκατριά",
  "δεκατετρά", "δεκαπεντά",  "δεκαεξά",   "δεκαεπτά",  "δεκαοκτά",  "δεκαεννιά",
] as const;
export const COMBINING_TENS = [
  "", "δεκά", "εικοσά", "τριαντά", "σαραντά", "πενηντά", "εξηντά", "εβδομηντά", "ογδοντά", "ενενηντά",
] as const;
export const COMBINING_TENS_BEFORE = [
  "", "δεκα", "εικοσι", "τριαντα", "σαραντα", "πενηντα", "εξηντα", "εβδομηντα", "ογδοντα", "ενενηντα",
] as const;

// The hundreds before -άρι: 100άρι κατοστάρι, 500άρι πεντακοσάρι
export const HUNDREDS_BEFORE_ARI = [
  "", "κατοστ", "διακοσ", "τριακοσ", "τετρακοσ", "πεντακοσ", "εξακοσ", "επτακοσ", "οκτακοσ", "εννιακοσ",
] as const;

// The first parts of the learned compounds, unstressed: διήμερο, τριετία, πενθήμερο, δεκαπλάσιο
export const LEARNED_ONES = [
  "", "μον", "δι", "τρι", "τετρα", "πεντα", "εξα", "επτα", "οκτα", "εννεα", "δεκα", "ενδεκα", "δωδεκα",
] as const;

// The words a number glued to them makes: 45χρονος, 3ήμερο, 24ωρο; whether they take the stressed first parts
// (σαρανταπεντάχρονος) or the learned ones (τριήμερο)
export const COMPOUND_STEMS: readonly (readonly [string, boolean])[] = [
  ["χρον", true], ["ωρ", true],   ["άρ", true],    ["ετ", false],    ["ήμερ", false], ["μην", true],
  ["πλάσι", false], ["μελ", false], ["κύλινδρ", false], ["όροφ", false], ["θέσι", false], ["ψήφι", false],
];

// ------------------
// ----- Months -----
// ------------------

// The days of each month, February with the 29th of a leap year
export const DAYS = [31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31] as const;

// The months in the genitive, as dates read them
export const MONTHS = [
  "Ιανουαρίου", "Φεβρουαρίου", "Μαρτίου",     "Απριλίου",  "Μαΐου",      "Ιουνίου",
  "Ιουλίου",    "Αυγούστου",   "Σεπτεμβρίου", "Οκτωβρίου", "Νοεμβρίου", "Δεκεμβρίου",
] as const;

// The words of the months as written after a day, lowercase: 15 Μαρτίου, 3 Μαΐου, 5 Ιαν.
export const MONTH_WORDS: ReadonlySet<string> = new Set([
  "ιανουαρίου", "φεβρουαρίου", "μαρτίου", "απριλίου", "μαΐου", "μαίου", "ιουνίου", "ιουλίου", "αυγούστου",
  "σεπτεμβρίου", "οκτωβρίου", "νοεμβρίου", "δεκεμβρίου", "μαρτ", "ιαν", "φεβ", "φεβρ", "μαρ", "απρ", "ιουν", "ιουλ",
  "αυγ", "σεπ", "σεπτ", "οκτ", "νοε", "νοεμ", "δεκ",
]);

// --------------------------
// ----- Counted things -----
// --------------------------

const EURO = fixed(Gender.NEUTER, "ευρώ");
const DOLLAR = noun(Gender.NEUTER, ["δολάριο", "δολάριο", "δολαρίου"], ["δολάρια", "δολάρια", "δολαρίων"]);
const DRACHMA = noun(Gender.FEMININE, ["δραχμή", "δραχμή", "δραχμής"], ["δραχμές", "δραχμές", "δραχμών"]);

export const CURRENCIES: Readonly<Record<string, Noun>> = {
  "¢": fixed(Gender.NEUTER, "σεντ"),
  "€": EURO,
  "ευρώ": EURO,
  "$": DOLLAR,
  "δολ.": DOLLAR,
  "£": noun(Gender.FEMININE, ["λίρα", "λίρα", "λίρας"], ["λίρες", "λίρες", "λιρών"]),
  "¥": fixed(Gender.NEUTER, "γιεν"),
  "δρχ.": DRACHMA,
  "δρχ": DRACHMA,
};

// The hundredth of a currency, by its singular: τέσσερα ευρώ και εβδομήντα εννέα λεπτά
export const CENTS: ReadonlyMap<string, Noun> = new Map([
  ["ευρώ", noun(Gender.NEUTER, ["λεπτό", "λεπτό", "λεπτού"], ["λεπτά", "λεπτά", "λεπτών"])],
  ["δολάριο", fixed(Gender.NEUTER, "σεντ")],
]);

export const SCALES: Readonly<Record<string, Noun>> = {
  "εκατ.": MILLION,
  "εκατ": MILLION,
  "εκ.": MILLION,
  "εκ": MILLION,
  "δισ.": BILLION,
  "δισεκ.": BILLION,
  "δισ": BILLION,
  "τρισ.": TRILLION,
  "τρισ": TRILLION,
  "δις": BILLION,
  "χιλ.": THOUSANDS,
  "χιλ": THOUSANDS,
  "εκατομμύρια": MILLION,
  "εκατομμύριο": MILLION,
  "δισεκατομμύρια": BILLION,
  "δισεκατομμύριο": BILLION,
};

const KILOMETRE = noun(Gender.NEUTER, ["χιλιόμετρο", "χιλιόμετρο", "χιλιομέτρου"], ["χιλιόμετρα", "χιλιόμετρα", "χιλιομέτρων"]);
const METRE = noun(Gender.NEUTER, ["μέτρο", "μέτρο", "μέτρου"], ["μέτρα", "μέτρα", "μέτρων"]);
export const CENTIMETRE = noun(Gender.NEUTER, ["εκατοστό", "εκατοστό", "εκατοστού"], ["εκατοστά", "εκατοστά", "εκατοστών"]);
const MILLIMETRE = noun(Gender.NEUTER, ["χιλιοστό", "χιλιοστό", "χιλιοστού"], ["χιλιοστά", "χιλιοστά", "χιλιοστών"]);
const KILO = noun(Gender.NEUTER, ["κιλό", "κιλό", "κιλού"], ["κιλά", "κιλά", "κιλών"]);
const GRAM = noun(Gender.NEUTER, ["γραμμάριο", "γραμμάριο", "γραμμαρίου"], ["γραμμάρια", "γραμμάρια", "γραμμαρίων"]);
const TONNE = noun(Gender.MASCULINE, ["τόνος", "τόνο", "τόνου"], ["τόνοι", "τόνους", "τόνων"]);
const LITRE = noun(Gender.NEUTER, ["λίτρο", "λίτρο", "λίτρου"], ["λίτρα", "λίτρα", "λίτρων"]);
const SQUARE_METRE = noun(Gender.NEUTER,
  ["τετραγωνικό μέτρο", "τετραγωνικό μέτρο", "τετραγωνικού μέτρου"],
  ["τετραγωνικά μέτρα", "τετραγωνικά μέτρα", "τετραγωνικών μέτρων"]);
const SQUARE_KILOMETRE = noun(Gender.NEUTER,
  ["τετραγωνικό χιλιόμετρο", "τετραγωνικό χιλιόμετρο", "τετραγωνικού χιλιομέτρου"],
  ["τετραγωνικά χιλιόμετρα", "τετραγωνικά χιλιόμετρα", "τετραγωνικών χιλιομέτρων"]);
const CUBIC_METRE = noun(Gender.NEUTER,
  ["κυβικό μέτρο", "κυβικό μέτρο", "κυβικού μέτρου"],
  ["κυβικά μέτρα", "κυβικά μέτρα", "κυβικών μέτρων"]);
const SPEED = noun(Gender.NEUTER,
  ["χιλιόμετρο την ώρα", "χιλιόμετρο την ώρα", "χιλιομέτρου την ώρα"],
  ["χιλιόμετρα την ώρα", "χιλιόμετρα την ώρα", "χιλιομέτρων την ώρα"]);
const CELSIUS = noun(Gender.MASCULINE,
  ["βαθμός Κελσίου", "βαθμό Κελσίου", "βαθμού Κελσίου"],
  ["βαθμοί Κελσίου", "βαθμούς Κελσίου", "βαθμών Κελσίου"]);
const DEGREE = noun(Gender.MASCULINE, ["βαθμός", "βαθμό", "βαθμού"], ["βαθμοί", "βαθμούς", "βαθμών"]);
export const ANGLE = noun(Gender.FEMININE, ["μοίρα", "μοίρα", "μοίρας"], ["μοίρες", "μοίρες", "μοιρών"]);
export const HOUR = noun(Gender.FEMININE, ["ώρα", "ώρα", "ώρας"], ["ώρες", "ώρες", "ωρών"]);
export const MINUTE = noun(Gender.NEUTER, ["λεπτό", "λεπτό", "λεπτού"], ["λεπτά", "λεπτά", "λεπτών"]);
export const SECOND = noun(Gender.NEUTER,
  ["δευτερόλεπτο", "δευτερόλεπτο", "δευτερολέπτου"],
  ["δευτερόλεπτα", "δευτερόλεπτα", "δευτερολέπτων"]);
const HORSEPOWER = noun(Gender.MASCULINE, ["ίππος", "ίππο", "ίππου"], ["ίπποι", "ίππους", "ίππων"]);
const KILOWATT_HOUR = noun(Gender.FEMININE,
  ["κιλοβατώρα", "κιλοβατώρα", "κιλοβατώρας"],
  ["κιλοβατώρες", "κιλοβατώρες", "κιλοβατωρών"]);
const MEGAWATT_HOUR = noun(Gender.FEMININE,
  ["μεγαβατώρα", "μεγαβατώρα", "μεγαβατώρας"],
  ["μεγαβατώρες", "μεγαβατώρες", "μεγαβατωρών"]);
const GIGAWATT_HOUR = noun(Gender.FEMININE,
  ["γιγαβατώρα", "γιγαβατώρα", "γιγαβατώρας"],
  ["γιγαβατώρες", "γιγαβατώρες", "γιγαβατωρών"]);
const HECTARE = noun(Gender.NEUTER, ["εκτάριο", "εκτάριο", "εκταρίου"], ["εκτάρια", "εκτάρια", "εκταρίων"]);
const STREMMA = noun(Gender.NEUTER, ["στρέμμα", "στρέμμα", "στρέμματος"], ["στρέμματα", "στρέμματα", "στρεμμάτων"]);
const RICHTER = fixed(Gender.NEUTER, "Ρίχτερ");

export const UNITS: Readonly<Record<string, Noun>> = {
  "mAh": noun(Gender.NEUTER, ["μιλιαμπερώριο", "μιλιαμπερώριο", "μιλιαμπερωρίου"], ["μιλιαμπερώρια", "μιλιαμπερώρια", "μιλιαμπερωρίων"]),
  "km": KILOMETRE,        "χλμ.": KILOMETRE,       "χλμ": KILOMETRE,        "χιλμ.": KILOMETRE,
  "Km": KILOMETRE,        "Χμ": KILOMETRE,         "μ": METRE,              "m": METRE,              "μ.": METRE,             "cm": CENTIMETRE,
  "mm": MILLIMETRE,       "kg": KILO,              "κιλ.": KILO,            "Kg": KILO,
  "g": GRAM,              "γρ.": GRAM,             "γρ": GRAM,              "gr": GRAM,
  "t": TONNE,             "τόν.": TONNE,           "l": LITRE,              "λτ.": LITRE,
  "lt": LITRE,            "m²": SQUARE_METRE,      "m2": SQUARE_METRE,      "τ.μ.": SQUARE_METRE,
  "τ.μ": SQUARE_METRE,    "τμ": SQUARE_METRE,      "km²": SQUARE_KILOMETRE, "τ.χλμ.": SQUARE_KILOMETRE,
  "τ.χλμ": SQUARE_KILOMETRE, "m³": CUBIC_METRE,    "κ.μ.": CUBIC_METRE,     "ha": HECTARE,
  "στρ.": STREMMA,        "km/h": SPEED,           "χλμ./ώρα": SPEED,       "χλμ/ώρα": SPEED,
  "χλμ/h": SPEED,         "°C": CELSIUS,           "° C": CELSIUS,          "℃": CELSIUS,            "C": CELSIUS,
  "°": DEGREE,            "h": HOUR,               "min": MINUTE,           "s": SECOND,
  "sec": SECOND,          "δλ.": SECOND,
  "Nm": noun(Gender.NEUTER, ["νιουτονόμετρο", "νιουτονόμετρο", "νιουτονομέτρου"], ["νιουτονόμετρα", "νιουτονόμετρα", "νιουτονομέτρων"]),
             "τ. χιλ.": SQUARE_KILOMETRE, "τ.χιλ.": SQUARE_KILOMETRE,
  "hp": HORSEPOWER,        "HP": HORSEPOWER,        "PS": HORSEPOWER,
  "kWh": KILOWATT_HOUR,   "MWh": MEGAWATT_HOUR,    "GWh": GIGAWATT_HOUR,
  "ml": noun(Gender.NEUTER, ["χιλιοστόλιτρο", "χιλιοστόλιτρο", "χιλιοστολίτρου"],
    ["χιλιοστόλιτρα", "χιλιοστόλιτρα", "χιλιοστολίτρων"]),
  "mg": noun(Gender.NEUTER, ["χιλιοστόγραμμο", "χιλιοστόγραμμο", "χιλιοστογράμμου"],
    ["χιλιοστόγραμμα", "χιλιοστόγραμμα", "χιλιοστογράμμων"]),
  "°F": fixed(Gender.MASCULINE, "βαθμοί Φαρενάιτ"),
  "W": fixed(Gender.NEUTER, "βατ"),         "kW": fixed(Gender.NEUTER, "κιλοβάτ"),
  "MW": fixed(Gender.NEUTER, "μεγαβάτ"),    "GW": fixed(Gender.NEUTER, "γιγαβάτ"),
  "V": fixed(Gender.NEUTER, "βολτ"),        "kV": fixed(Gender.NEUTER, "κιλοβόλτ"),
  "Hz": fixed(Gender.NEUTER, "χερτζ"),      "MHz": fixed(Gender.NEUTER, "μεγαχέρτζ"),
  "GHz": fixed(Gender.NEUTER, "γιγαχέρτζ"), "GB": fixed(Gender.NEUTER, "γκιγκαμπάιτ"),
  "MB": fixed(Gender.NEUTER, "μεγκαμπάιτ"), "TB": fixed(Gender.NEUTER, "τεραμπάιτ"),
  "KB": fixed(Gender.NEUTER, "κιλομπάιτ"),  "Mbps": fixed(Gender.NEUTER, "μεγκαμπίτ ανά δευτερόλεπτο"),
  "Gbps": fixed(Gender.NEUTER, "γκιγκαμπίτ ανά δευτερόλεπτο"),
  "dB": fixed(Gender.NEUTER, "ντεσιμπέλ"),  "R": RICHTER,
  "Ρ": RICHTER,            "K": fixed(Gender.NEUTER, "Κέλβιν"),
};

// What an amount is counted by after a slash: 5,87€/τ., πέντε ευρώ και ογδόντα επτά λεπτά ανά τόνο
export const PER: Readonly<Record<string, string>> = {
  "h": "την ώρα",          "ώρα": "την ώρα",          "kg": "ανά κιλό",     "κιλό": "το κιλό",
  "τ.": "ανά τόνο",        "τόνο": "ανά τόνο",        "t": "ανά τόνο",      "l": "ανά λίτρο",
  "λίτρο": "το λίτρο",    "km": "ανά χιλιόμετρο",    "m²": "ανά τετραγωνικό μέτρο",
  "τ.μ.": "ανά τετραγωνικό μέτρο", "τμ": "ανά τετραγωνικό μέτρο", "MWh": "ανά μεγαβατώρα",
  "kWh": "ανά κιλοβατώρα", "μετοχή": "ανά μετοχή",    "άτομο": "ανά άτομο", "μήνα": "τον μήνα",
  "έτος": "ανά έτος",      "ημέρα": "την ημέρα",      "s": "ανά δευτερόλεπτο",
  "βράδυ": "το βράδυ",    "διανυκτέρευση": "ανά διανυκτέρευση",
};

// The gender of words that follow numbers, where their endings don't tell it (see genderOf)
export const NOUNS: ReadonlyMap<string, Gender> = new Map([
  ["άνδρες", Gender.MASCULINE], ["άντρες", Gender.MASCULINE], ["άνδρα", Gender.MASCULINE],
  ["άντρα", Gender.MASCULINE], ["μήνες", Gender.MASCULINE], ["μήνα", Gender.MASCULINE], ["αγώνες", Gender.MASCULINE],
  ["αγώνα", Gender.MASCULINE], ["αιώνες", Gender.MASCULINE], ["αιώνα", Gender.MASCULINE],
  ["πρόσφυγες", Gender.MASCULINE], ["τραυματίες", Gender.MASCULINE], ["ήρωες", Gender.MASCULINE],
  ["ασθενείς", Gender.MASCULINE], ["γονείς", Gender.MASCULINE], ["συγγραφείς", Gender.MASCULINE],
  ["νικητές", Gender.MASCULINE], ["παππούδες", Gender.MASCULINE], ["γείτονες", Gender.MASCULINE],
  ["χειμώνες", Gender.MASCULINE], ["σεισμούς", Gender.MASCULINE], ["πόντους", Gender.MASCULINE],
  ["γύρους", Gender.MASCULINE], ["συμμετέχοντες", Gender.MASCULINE], ["ερωτηθέντες", Gender.MASCULINE],
  ["επιζώντες", Gender.MASCULINE], ["διαγωνιζόμενους", Gender.MASCULINE],
  // Masculine nouns in the accusative singular, which end like neuters (-ο) or not like a noun (-έ): έναν φίλο
  ["φίλο", Gender.MASCULINE], ["καφέ", Gender.MASCULINE], ["τόνο", Gender.MASCULINE], ["χρόνο", Gender.MASCULINE],
  ["λόγο", Gender.MASCULINE], ["δρόμο", Gender.MASCULINE], ["άνθρωπο", Gender.MASCULINE], ["γιο", Gender.MASCULINE],
  ["αδελφό", Gender.MASCULINE], ["αδερφό", Gender.MASCULINE], ["σκύλο", Gender.MASCULINE], ["στόχο", Gender.MASCULINE],
  ["ρόλο", Gender.MASCULINE], ["τίτλο", Gender.MASCULINE], ["κύκλο", Gender.MASCULINE], ["πόντο", Gender.MASCULINE],
  ["βαθμό", Gender.MASCULINE], ["μισθό", Gender.MASCULINE], ["θάνατο", Gender.MASCULINE], ["νεκρό", Gender.MASCULINE],
  ["καναπέ", Gender.MASCULINE],
  ["ψήφος", Gender.FEMININE],
  ["ψήφοι", Gender.FEMININE], ["ψήφους", Gender.FEMININE], ["ψήφων", Gender.FEMININE], ["κατηγορίας", Gender.FEMININE], ["ασίστ", Gender.FEMININE], ["ασσίστ", Gender.FEMININE], ["οδός", Gender.FEMININE],
  ["οδοί", Gender.FEMININE], ["μέθοδος", Gender.FEMININE], ["μέθοδοι", Gender.FEMININE],
  ["περίοδος", Gender.FEMININE], ["περίοδοι", Gender.FEMININE], ["είσοδος", Gender.FEMININE],
  ["έξοδος", Gender.FEMININE], ["νήσος", Gender.FEMININE], ["νήσοι", Gender.FEMININE],
  ["διάλεκτος", Gender.FEMININE], ["νύχτες", Gender.FEMININE], ["χωρών", Gender.FEMININE],
  ["ημερών", Gender.FEMININE], ["ωρών", Gender.FEMININE], ["εβδομάδων", Gender.FEMININE],
  ["χιλιάδων", Gender.FEMININE], ["θέσεων", Gender.FEMININE], ["μονάδων", Gender.FEMININE],
  ["γυναικών", Gender.FEMININE], ["οικογενειών", Gender.FEMININE], ["ομάδων", Gender.FEMININE],
  ["περιπτώσεων", Gender.FEMININE], ["δόσεων", Gender.FEMININE], ["πόλεων", Gender.FEMININE],
  ["επιχειρήσεων", Gender.FEMININE], ["κατοικιών", Gender.FEMININE], ["σελίδων", Gender.FEMININE],
  ["φορών", Gender.FEMININE], ["μοιρών", Gender.FEMININE], ["λιρών", Gender.FEMININE], ["δραχμών", Gender.FEMININE],
  ["κιλοβατωρών", Gender.FEMININE], ["νικών", Gender.FEMININE], ["ήττες", Gender.FEMININE],
  ["εθνική", Gender.FEMININE], ["εθνικής", Gender.FEMININE], ["έτος", Gender.NEUTER],
  ["μέρος", Gender.NEUTER], ["μέγεθος", Gender.NEUTER], ["βάρος", Gender.NEUTER], ["ύψος", Gender.NEUTER],
  ["μήκος", Gender.NEUTER], ["πλάτος", Gender.NEUTER], ["κόστος", Gender.NEUTER], ["έτη", Gender.NEUTER],
  ["μέλη", Gender.NEUTER], ["κράτη", Gender.NEUTER], ["λάθη", Gender.NEUTER], ["είδη", Gender.NEUTER],
  ["πάθη", Gender.NEUTER], ["ευρώ", Gender.NEUTER], ["γκολ", Gender.NEUTER], ["ματς", Gender.NEUTER],
  ["σετ", Gender.NEUTER], ["πόδια", Gender.NEUTER], ["εκατομμύρια", Gender.NEUTER], ["εκατομμύριο", Gender.NEUTER],
  ["δισεκατομμύρια", Gender.NEUTER], ["δισεκατομμύριο", Gender.NEUTER], ["τοις", Gender.NEUTER],
  ["εκατομμυρίων", Gender.NEUTER], ["δισεκατομμυρίων", Gender.NEUTER], ["ετών", Gender.NEUTER],
  ["χρόνων", Gender.NEUTER], ["ατόμων", Gender.NEUTER], ["παιδιών", Gender.NEUTER], ["μελών", Gender.NEUTER],
  ["στρεμμάτων", Gender.NEUTER], ["μέτρων", Gender.NEUTER], ["κρουσμάτων", Gender.NEUTER], ["λεπτών", Gender.NEUTER],
  ["έτους", Gender.NEUTER], ["ανθρώπων", Gender.MASCULINE], ["ανδρών", Gender.MASCULINE],
  ["μηνών", Gender.MASCULINE], ["αγώνων", Gender.MASCULINE], ["βαθμών", Gender.MASCULINE],
  ["τόνων", Gender.MASCULINE], ["κατοίκων", Gender.MASCULINE], ["πολιτών", Gender.MASCULINE],
  ["εργαζομένων", Gender.MASCULINE], ["μαθητών", Gender.MASCULINE], ["φοιτητών", Gender.MASCULINE],
  ["βουλευτών", Gender.MASCULINE], ["ασθενών", Gender.MASCULINE], ["επιβατών", Gender.MASCULINE],
  ["νεκρών", Gender.MASCULINE], ["αιώνων", Gender.MASCULINE], ["ίππων", Gender.MASCULINE],
  ["πόντων", Gender.MASCULINE], ["γύρων", Gender.MASCULINE], ["σεισμών", Gender.MASCULINE],
  ["ορόφων", Gender.MASCULINE], ["δήμων", Gender.MASCULINE], ["μεταναστών", Gender.MASCULINE],
  ["προσφύγων", Gender.MASCULINE], ["τραυματιών", Gender.MASCULINE], ["παικτών", Gender.MASCULINE],
  ["θανάτων", Gender.MASCULINE],
]);

// Words after a number that are not what it counts: articles, prepositions, pronouns, conjunctions, verbs
export const STOP_WORDS: ReadonlySet<string> = new Set([
  "ο", "η", "το", "οι", "τα", "του", "της", "των", "τον", "την", "τη", "τους", "τις", "στο", "στη", "στην", "στον",
  "στα", "στις", "στους", "στου", "στης", "και", "ή", "με", "σε", "για", "από", "ως", "έως", "μέχρι", "κατά", "μετά",
  "πριν", "προς", "παρά", "χωρίς", "ανά", "που", "ότι", "όταν", "ενώ", "αλλά", "όμως", "μας", "σας", "μου", "σου",
  "είναι", "ήταν", "έχει", "έχουν", "είχε", "είχαν", "θα", "να", "δεν", "μη", "μην", "όπως", "εκ", "εις", "επί",
  "υπό", "περί", "αντί", "μέσα", "πάνω", "κάτω", "περίπου", "ακόμα", "ακόμη", "μόνο", "μόλις", "πια", "πλέον",
  "τότε", "εδώ", "εκεί", "πως", "αυτά", "αυτές", "αυτοί", "αυτούς", "όλα", "όλες", "όλοι", "όλους", "κ", "κα",
  "ενός", "μιας", "μίας", "ένα", "μία", "μια", "έναν", "ένας", "όσο", "όσα", "όσες", "όσοι", "ίδια", "ίδιες",
  "ίδιοι", "μεταξύ", "έναντι", "σύμφωνα", "λόγω", "μέσω", "εντός", "εκτός", "πλην", "συν", "μείον", "επίσης",
  "σχεδόν", "ήδη", "αν", "εάν",
]);

// Words before a number that put it in the genitive: των τριών χωρών, αξίας τριακοσίων ευρώ
export const GENITIVE_WORDS: ReadonlySet<string> = new Set([
  "των", "του", "της", "αξίας", "ύψους", "ηλικίας", "κόστους", "ποσού", "βάρους", "μήκους", "πλάτους", "εμβαδού",
  "διάρκειας", "συνόλου", "ισχύος", "χωρητικότητας", "δυναμικότητας", "προϋπολογισμού", "έκτασης", "απόστασης",
  "βάθους", "τζίρου", "περισσότερων", "λιγότερων", "κεφαλαίου", "τιμής", "εντός", "ποινής", "προστίμου",
  "δανείου", "στρεμμάτων",
]);

// Prepositions that put a number in the genitive, even past its sign: μεταξύ +2°C, έναντι 350.000 ευρώ
export const GENITIVE_PREPOSITIONS: ReadonlySet<string> = new Set(["μεταξύ", "έναντι"]);

// Words before a number that put it in the accusative: σε τρεις τόνους, για έναν μήνα
export const ACCUSATIVE_WORDS: ReadonlySet<string> = new Set([
  "τον", "τους", "την", "τη", "τις", "στον", "στους", "στην", "στη", "στις", "σε", "για", "με", "από", "κατά",
  "μέχρι", "έως", "ως", "προς", "παρά", "μετά", "χωρίς", "ανά", "στο", "στα", "το", "τα", "έφτασε", "φτάνει",
  "ξεπερνά", "ξεπέρασε", "έχει", "είχε", "έχουν", "είχαν",
]);

// Articles before a number, with the gender they give it when no noun follows: τα τρία, τις τέσσερις
export const ARTICLES: ReadonlyMap<string, Gender> = new Map([
  ["ο", Gender.MASCULINE], ["τον", Gender.MASCULINE], ["στον", Gender.MASCULINE], ["τους", Gender.MASCULINE],
  ["στους", Gender.MASCULINE], ["η", Gender.FEMININE], ["την", Gender.FEMININE], ["τη", Gender.FEMININE],
  ["της", Gender.FEMININE], ["στην", Gender.FEMININE], ["στη", Gender.FEMININE], ["τις", Gender.FEMININE],
  ["στις", Gender.FEMININE], ["το", Gender.NEUTER], ["στο", Gender.NEUTER], ["τα", Gender.NEUTER],
  ["στα", Gender.NEUTER], ["του", Gender.NEUTER],
]);

// Words before a number that make it a clock hour, read in the feminine: στις τρεις, ώρα μία
export const HOUR_WORDS: ReadonlySet<string> = new Set([
  "στις", "τις", "ώρα", "ώρες", "ωρών", "ώρας", "μέχρι", "έως", "ως", "από", "και", "μεταξύ",
]);

// Words that make a dotted number a clock time: στις 10.00
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "στις", "τις", "ώρα", "ώρες", "ώρας",
]);

// Words before a number that names something, which is read in the neuter: άρθρο τέσσερα, σελίδα είκοσι ένα
export const NUMBERED_NOUNS: ReadonlySet<string> = new Set([
  "άρθρο", "άρθρου", "σελίδα", "σελ", "αριθμός", "αριθμό", "αριθμού", "αρ", "κεφάλαιο", "κεφ", "παράγραφος",
  "παράγραφο", "παρ", "γραμμή", "γραμμής", "λεωφορείο", "πλατφόρμα", "θέση", "θέσης", "νούμερο", "νο", "κανάλι",
  "πύλη", "αίθουσα", "τηλέφωνο", "τηλ", "οδός", "οδού", "λεωφόρος", "λεωφόρου", "κωδικός", "κωδικό", "έκδοση",
  "σειρά", "ομάδα", "όμιλος", "ομίλου", "τάξη", "τμήμα", "επεισόδιο", "φάση", "κατηγορία", "νόμος", "νόμου", "νόμο",
  "απόφαση", "αποφάσεως", "πίνακας", "σχήμα", "εικόνα", "σημείο", "διάδρομος", "δωμάτιο", "πτέρυγα", "κουτί", "έτος",
  "ετών",
]);

// Words before a slash and a year that make it a law or a decision: ν. 4412/2016, νόμου τέσσερις χιλιάδες ... του
export const LAW_WORDS: ReadonlySet<string> = new Set([
  "ν", "νόμος", "νόμου", "νόμο", "νόμων", "απόφαση", "απόφασης", "αποφάσεως", "κυα", "πδ", "π.δ", "εγκύκλιο",
  "εγκύκλιος", "φεκ", "ν.δ", "διάταγμα", "αριθμ", "υα", "αρ", "πράξη", "πράξης", "οδηγία", "οδηγίας",
  "κανονισμός", "κανονισμού",
]);

// Words before a pair of numbers that make it a score: με 2-1, το 3-0, ισόπαλη 0-0
export const SCORE_WORDS: ReadonlySet<string> = new Set([
  "σκορ", "νίκη", "ήττα", "στο", "με", "το", "ισόπαλη", "ισοπαλία", "τελικό",
]);

// The school a grade belongs to, which makes its numeral a feminine τάξη: η Γ΄ Λυκείου, Τρίτη Δημοτικού
export const SCHOOLS: ReadonlySet<string> = new Set([
  "λυκείου", "γυμνασίου", "δημοτικού", "νηπιαγωγείου",
]);

// Common nouns a numeral after them numbers, read as an ordinal agreeing with them, never as a ruler's name:
// Κτίριο Β΄, Παγκόσμιος Πόλεμος II, όροφος II
export const NUMBERED_THINGS: ReadonlySet<string> = new Set([
  "πόλεμος", "πολέμου", "πόλεμο", "κτίριο", "κτιρίου", "όροφος", "ορόφου", "όροφο", "τόμος", "τόμου", "τόμο",
  "κεφάλαιο", "κεφαλαίου", "μέρος", "μέρους", "βιβλίο", "βιβλίου", "πράξη", "πράξης", "σκηνή", "σκηνής", "πρόγραμμα",
  "προγράμματος", "σχέδιο", "σχεδίου", "γύρος", "γύρου", "γύρο", "στάδιο", "σταδίου", "επεισόδιο", "επεισοδίου", "στροφή", "στροφής", "κατηγορίας", "τομέας", "τομέα", "διάταγμα",
  "διατάγματος", "παράρτημα", "παραρτήματος", "άρθρο", "άρθρου", "τεύχος", "τεύχους", "συνέδριο", "συνεδρίου",
  "πακέτο", "πακέτου", "μνημόνιο", "μνημονίου", "σύνταγμα", "συντάγματος", "πύργος", "πύργου", "πύργο", "θάλαμος",
  "θαλάμου", "θάλαμο", "κανονισμός", "κανονισμού", "πίνακας", "πίνακα", "διάδρομος", "διαδρόμου", "διάδρομο", "νόμος",
  "νόμου", "νόμο", "σταθμός", "σταθμού", "σταθμό", "στόλος", "στόλου", "στόλο", "λόχος", "λόχου", "λόχο", "τάγμα",
  "τάγματος", "σώμα", "σώματος", "κύκλος", "κύκλου", "κύκλο", "μέτωπο", "μετώπου", "κεφάλι", "εξάμηνο", "εξαμήνου",
]);

// Nouns that number groups, after which a letter or numeral stays one: Όμιλος Β΄, ΠΑΟΚ Β΄
export const GROUP_WORDS: ReadonlySet<string> = new Set([
  "όμιλος", "ομίλου", "όμιλο", "ομάδα", "ομάδας", "εθνική", "εθνικής", "κατηγορία", "κατηγορίας", "τάξη", "τάξης",
  "τάξεως", "φάση", "φάσης", "ζώνη", "ζώνης", "σειρά", "σειράς", "μέρος", "μέρους", "πτέρυγα", "τομέας", "τομέα",
  "τμήμα", "τμήματος", "βαθμίδα", "βαθμίδας", "κλάση", "έκδοση", "τύπος", "τύπου", "λυκείου", "γυμνασίου",
  "δημοτικού",
]);

// Nouns a Roman numeral after them numbers, with their gender: Άρθρο XXIX, κατηγορία III
export const ROMAN_NUMBERED: ReadonlyMap<string, Gender> = new Map([
  ["άρθρο", Gender.NEUTER], ["κεφάλαιο", Gender.NEUTER], ["μέρος", Gender.NEUTER], ["κατηγορία", Gender.FEMININE],
  ["τόμος", Gender.MASCULINE], ["παράρτημα", Gender.NEUTER],
]);

// The article of a regnal ordinal, by gender and case: Κάρολος ο Τρίτος, του Καρόλου του Τρίτου
export const REGNAL_ARTICLES = [["ο", "τον", "του"], ["η", "την", "της"], ["το", "το", "του"]] as const;

// Half, and one and a half, by gender and case: μισός, μισή, μισό; ενάμισης, μιάμιση, ενάμισι
export const HALVES = [["μισός", "μισό", "μισού"], ["μισή", "μισή", "μισής"], ["μισό", "μισό", "μισού"]] as const;
export const ONE_AND_HALF = [
  ["ενάμισης", "ενάμιση", "ενάμιση"], ["μιάμιση", "μιάμιση", "μιάμισης"], ["ενάμισι", "ενάμισι", "ενάμισι"],
] as const;

// Words before a padded number that make it an end of a range, read without its zero: από 07 έως 17
export const RANGE_WORDS: ReadonlySet<string> = new Set(["από", "έως", "μέχρι"]);

// Words before a number with an s that make it a decade: τα 70s, the 80s
export const DECADE_WORDS: ReadonlySet<string> = new Set(["τα", "στα", "των", "the", "και"]);

// Words before a four-digit number that make it a year rather than a count: το 2024, από 1821
export const YEAR_WORDS: ReadonlySet<string> = new Set(["το", "του", "στο", "από", "μέχρι", "έως", "ως"]);

// Words between a number and the word that gives it its case: των περίπου τριών
export const MODIFIER_WORDS: ReadonlySet<string> = new Set(["περίπου", "σχεδόν", "τουλάχιστον"]);

// Words of a length, which make εκ. centimetres: μήκος 30 εκ., διαστάσεις 52×31 εκ.
export const LENGTH_WORDS: Keys = ["μήκ", "ύψ", "πλάτ", "φάρδ", "βάθ", "διάστασ", "διαστάσ", "ανάστημ", "περίμετρ"];

// Nouns whose measure after them is in the genitive: σε θερμοκρασία 100 °C, εκατό βαθμών
export const MEASURE_NOUNS: ReadonlySet<string> = new Set(["θερμοκρασία"]);

// Starts of words of temperature, which make a glued C Celsius and a ° a degree, not an angle: θερμοκρασίες 35C
export const TEMPERATURE_WORDS: Keys = ["θερμ", "βαθμ", "κρύο", "ζέστ", "καύσων"];

// A sign before a number, as written or already read: έως +12 °C, μεταξύ +2°C
export const SIGN_WORDS: ReadonlySet<string> = new Set(["+", "-", "μείον", "συν"]);

// Starts of words of shots, which make a fraction the shots made of those taken: 7/24 εύστοχα σουτ
export const SHOT_WORDS: Keys = ["πόντ", "σουτ", "δίποντ", "τρίποντ", "βολ", "εύστοχ", "αήττητ"];

// Starts of words of sport, which make a range of goals a score: νίκη με 2-1
export const SPORT_WORDS: Keys = [
  "νίκ", "ήττ", "ισοπαλ", "σκορ", "γκολ", "αγών", "αγωνι", "ματς", "πρωτάθλ", "ποδοσφ", "μπάσκετ", "βόλεϊ", "τένις",
  "ομάδ", "νίκησ", "επικράτ", "ηττήθ", "ημιτέλ", "τελικ", "ημίχρον", "πέναλτ", "κύπελλ", "λιγκ", "φιλικ", "σετ",
  "ροζ", "κερδ", "ολυμπιακ", "παναθην", "πλέι", "γκέιμ", "νικ", "ισόπαλ", "έχασ", "κέρδισ", "ηττ",
];

// Weekdays, after which a day and a month are a date: την Πέμπτη (2/12)
export const WEEKDAYS: ReadonlySet<string> = new Set([
  "δευτέρα", "τρίτη", "τετάρτη", "πέμπτη", "παρασκευή", "σάββατο", "κυριακή", "δευτέρας", "τρίτης", "τετάρτης",
  "πέμπτης", "παρασκευής", "σαββάτου", "κυριακής",
]);

// Names of queens and empresses, which make a regnal numeral feminine: Ελισάβετ Β΄, η Δευτέρα
export const FEMININE_NAMES: ReadonlySet<string> = new Set([
  "ελισάβετ", "αικατερίνη", "αικατερίνης", "μαρία", "μαρίας", "ειρήνη", "ειρήνης", "βικτωρία", "βικτωρίας",
  "θεοδώρα", "θεοδώρας", "άννα", "άννας",
]);

// Names of rulers and popes, and the title πάπας, whose numeral is their regnal number: Κάρολος Γ΄, του Λουδοβίκου
// ΙΔ΄, πάπας Πίος ΙΒ΄
export const REGNAL_NAMES: ReadonlySet<string> = new Set([
  "κάρολος", "καρόλου", "κάρολο", "κωνσταντίνος", "κωνσταντίνου", "κωνσταντίνο", "γεώργιος", "γεωργίου", "γεώργιο",
  "παύλος", "παύλου", "παύλο", "λουδοβίκος", "λουδοβίκου", "λουδοβίκο", "ερρίκος", "ερρίκου", "ερρίκο", "φίλιππος",
  "φιλίππου", "φίλιππο", "βενέδικτος", "βενεδίκτου", "βενέδικτο", "λέων", "λέοντος", "λέοντα", "όθων", "όθωνα",
  "αλέξανδρος", "αλεξάνδρου", "αλέξανδρο", "ναπολέων", "ναπολέοντα", "ιουστινιανός", "ιουστινιανού", "ιουστινιανό",
  "μιχαήλ", "βασίλειος", "βασιλείου", "βασίλειο", "ιωάννης", "ιωάννη", "πίος", "πίου", "πίο", "νικόλαος", "νικολάου",
  "νικόλαο", "γουλιέλμος", "γουλιέλμου", "γουλιέλμο", "εδουάρδος", "εδουάρδου", "εδουάρδο", "φρειδερίκος",
  "φρειδερίκου", "φρειδερίκο", "ριχάρδος", "ριχάρδου", "ριχάρδο", "γρηγόριος", "γρηγορίου", "γρηγόριο",
  "ιννοκέντιος", "ιννοκεντίου", "κλήμης", "κλήμεντος", "ουρβανός", "ουρβανού", "αλφόνσος", "αλφόνσου", "πέτρος",
  "πέτρου", "πέτρο", "ιάκωβος", "ιακώβου", "ιάκωβο", "ρωμανός", "ρωμανού", "θεοδόσιος", "θεοδοσίου", "θεοδόσιο",
  "ηράκλειος", "ανδρόνικος", "ανδρονίκου", "ανδρόνικο", "μανουήλ", "ισαάκιος", "ισαακίου", "φαρνάβαζος",
  "πτολεμαίος", "πτολεμαίου", "πτολεμαίο", "αντίοχος", "αντιόχου", "αντίοχο", "σέλευκος", "σελεύκου", "σέλευκο",
  "δαρείος", "δαρείου", "δαρείο", "ξέρξης", "ξέρξη", "αρταξέρξης", "αρταξέρξη", "ραμσής", "ραμσή", "φερδινάνδος",
  "φερδινάνδου", "κάρλος", "ρούντολφ", "ιβάν", "μωάμεθ", "μεχμέτ", "σουλεϊμάν", "φραγκίσκος", "φραγκίσκου",
  "ουμβέρτος", "βίκτωρ", "γουσταύος", "όσκαρ", "χάκων", "όλαφ", "ελισάβετ", "αικατερίνη", "αικατερίνης", "μαρία",
  "βικτωρία", "θεοδώρα", "ειρήνη", "άννα", "πάπα", "πάπας", "κόμνηνος", "ιουλιανός", "ουάλεντινιανός",
  "ουαλεντινιανός", "γιουστινιανός", "κωνστάντιος", "μαυρίκιος", "ηρακλής", "ευμένης", "αμύντας", "περδίκκας",
  "αρχέλαος", "αμενχοτέπ", "τούθμωσις", "σέτι", "ροβέρτος", "ροβέρτου", "ιωσήφ",
]);

// Greek numerals written with a keraia (Β΄, ΙΕ΄): the letters and their values
export const GREEK_NUMERALS: ReadonlyMap<string, bigint> = new Map([
  ["Α", 1n],  ["Β", 2n],  ["Γ", 3n],  ["Δ", 4n],  ["Ε", 5n],  ["Ϛ", 6n],  ["Ζ", 7n],  ["Η", 8n],  ["Θ", 9n],
  ["Ι", 10n], ["Κ", 20n], ["Λ", 30n], ["Μ", 40n], ["Ν", 50n], ["Ξ", 60n], ["Ο", 70n], ["Π", 80n], ["Ρ", 100n],
]);

// The marks of a Greek numeral: the keraia, the tonos and the apostrophes written in its place
export const KERAIAS = "΄ʹ'’´";
// The apostrophes among them, which also mark an elided vowel: μ' αρέσει, θ' ανέβω
export const APOSTROPHES = "'’";
// The apostrophes before a short year or a decade: '80, ’90s, ᾽90s
export const DECADE_MARKS = "'’‘᾽";

// Words before a lowercase letter with an apostrophe that make it an item of a list: περίπτωση β'
export const LIST_WORDS: ReadonlySet<string> = new Set([
  "περίπτωση", "περίπτωσης", "περιπτώσεις", "υποπερίπτωση", "παράγραφος", "παραγράφου", "εδάφιο", "εδαφίου",
  "στοιχείο", "στοιχείου",
]);

// The names of the letters, which number the items of a list: παρ. β΄, περίπτωση βήτα
export const LETTER_NAMES: ReadonlyMap<string, string> = new Map([
  ["α", "άλφα"],  ["β", "βήτα"],  ["γ", "γάμα"],   ["δ", "δέλτα"], ["ε", "έψιλον"], ["ζ", "ζήτα"],
  ["η", "ήτα"],   ["θ", "θήτα"],  ["ι", "γιώτα"],  ["κ", "κάπα"],  ["λ", "λάμδα"],  ["μ", "μι"],
]);

// -------------------
// ----- Formats -----
// -------------------

// 19/12/2024, 19.12.2024, 19-12-2024, 29/05/24: the day first, and a two-digit year in full
export const DATE_FORMAT = dateFormat({ separators: "/.-", boundaries: ".,/-", fullYears: true });

// 210 3456789, 231 046 7490, 2810 123456, 23230 41079: an area code, then the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[3, 3], [3, 3], [4, 4]], separators: " -" }),
  phoneFormat({ groups: [[3, 3], [7, 7]], separators: " -" }),
  phoneFormat({ groups: [[4, 4], [6, 6]], separators: " -" }),
  phoneFormat({ groups: [[5, 5], [5, 5]], separators: " -" }),
  phoneFormat({ groups: [[4, 4], [3, 3], [3, 3]], separators: " -" }),
  phoneFormat({ groups: [[3, 3], [2, 2], [5, 5]], separators: " -" }),
];

export const NOTATION = notation({
  groupSeparators: ". ", decimalSeparators: ",.", timeSeparators: ":.",
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true,
  shortSeasons: true, per: PER, dimensionSigns: "x×Χχ",
  codeCues: ["αριθμός", "νούμερο", "χάσταγκ", "id"],
  durationCues: ["διήρκ", "διαρκ", "διάρκ"],
  durationPhrases: ["διάρκεια είναι", "διάρκεια ήταν", "διήρκεσε μόνο"],
  minuteWords: ["λεπτά"],
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "τελεία", dot: "τελεία", range: " έως ", by: "επί", score: " ", minus: "μείον",
  plus: "συν", fraction: " και ", rating: "στα",
};

// -------------------------------------
// ----- Symbols and abbreviations -----
// -------------------------------------

// 5,7lt/100km, 7,4 kWh/100: a slash between a number's unit and another number
function betweenUnitAndNumber(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  let letters = head.length;
  while (letters > 0 && isAlpha(head[letters - 1])) {
    letters--;
  }
  const number = letters > 0 && head[letters - 1] === " " ? letters - 1 : letters;
  return isDigit(tail[0]) && letters < head.length && number > 0 && isDigit(head[number - 1]);
}

export const SYMBOLS: Readings = {
  "&": ["και"],      "€": ["ευρώ"],          "$": ["δολάρια"],     "£": ["λίρες"],
  "+": ["συν"],      "=": ["ίσον"],          "@": ["παπάκι"],      "%": ["τοις εκατό"],
  "‰": ["τοις χιλίοις"], "°": ["βαθμοί"],    "±": ["συν πλην"],    "+/-": ["συν πλην"],
  "§": ["παράγραφος"], "§§": ["παράγραφοι"], "№": ["νούμερο"],     "½": ["μισό"],
  "×": ["επί"],      "²": ["στο τετράγωνο"],
  "≥": ["μεγαλύτερο ή ίσο από"],
  "≤": ["μικρότερο ή ίσο από"],
  "#": [{ words: "χάσταγκ", when: (context: Context) => context.after() !== "" }],
  // Only before a number: p<0.05, ~145 ευρώ
  "<": [{ words: "μικρότερο από", when: comparesName }, { words: "μικρότερο από", when: betweenNumbers }, { words: "λιγότερο από", when: beforeValue }],
  ">": [{ words: "μεγαλύτερο από", when: comparesName }, { words: "μεγαλύτερο από", when: betweenNumbers }, { words: "περισσότερο από", when: beforeValue }],
  "<=": [{ words: "μικρότερο ή ίσο από", when: betweenNumbers }, { words: "μικρότερο ή ίσο από", when: beforeValue }],
  ">=": [{ words: "μεγαλύτερο ή ίσο από", when: betweenNumbers }, { words: "μεγαλύτερο ή ίσο από", when: beforeValue }],
  "≠": [{ words: "διάφορο από", when: betweenNumbers }],
  "÷": [{ words: "διά", when: betweenNumbers }],
  "~": [{ words: "περίπου", when: beforeValue }],
  "≈": [{ words: "περίπου", when: beforeValue }],
  "/": [{ words: "ανά", when: betweenUnitAndNumber }],
  // Only between numbers: 3*4
  "*": [{ words: "επί", when: betweenNumbers }],
};

// Articles before a title, which give it its case: ο κύριος, τον κύριο, του κυρίου
const GENITIVE_ARTICLES: ReadonlySet<string> = new Set(["του", "των", "στου"]);
const ACCUSATIVE_ARTICLES: ReadonlySet<string> = new Set([
  "τον", "στον", "με", "από", "για", "σε", "προς", "κατά", "τους", "στους", "το", "στο",
]);
export const FEMININE_ARTICLES: ReadonlySet<string> = new Set(["η", "την", "τη", "στην", "στη", "της"]);

function afterGenitive(context: Context): boolean {
  return GENITIVE_ARTICLES.has(context.before()) || context.before() === "τού";
}
function afterAccusative(context: Context): boolean {
  return ACCUSATIVE_ARTICLES.has(context.before());
}
function afterFeminine(context: Context): boolean {
  return FEMININE_ARTICLES.has(context.before());
}
function afterFeminineGenitive(context: Context): boolean {
  return context.before() === "της";
}

// την υπάλληλο κ. Δέσποινα: a woman's name ends in -α, -η, or -ω, after no masculine article
function beforeFeminineName(context: Context): boolean {
  const next = context.after();
  const previous = context.before();
  return beforeName(context) && previous !== "ο" && previous !== "τον" && previous !== "του" &&
    ["α", "η", "ω", "ά", "ή", "ώ"].some((ending) => next.endsWith(ending));
}

// 19ος αι.: after an ordinal in the nominative
function afterNominativeOrdinal(context: Context): boolean {
  return context.before().endsWith("ος");
}

// περ. β΄: a lowercase letter with a keraia after it, an item of a list
function beforeListLetter(context: Context): boolean {
  const tail = context.tail();
  let i = tail[0] === " " ? 1 : 0;
  const letters = i;
  while (i < tail.length && i - letters < 2 && isLower(tail[i])) {
    i++;
  }
  return i > letters && i < tail.length && KERAIAS.includes(tail[i]);
}

// υπ' αριθμ. 1234: after υπ', αριθμόν
function afterYpo(context: Context): boolean {
  return context.before().startsWith("υπ");
}

// σελ. 45-48: before a range of pages
function beforePageRange(context: Context): boolean {
  const tail = context.tail();
  let i = tail[0] === " " ? 1 : 0;
  const digits = i;
  while (i < tail.length && isDigit(tail[i])) {
    i++;
  }
  return i > digits && i + 1 < tail.length && (tail[i] === "-" || tail[i] === "–") && isDigit(tail[i + 1]);
}

// 1 κ.σ., ένα κ.σ.: one spoonful, κουτάλι; μία κ.σ.: κουταλιά
function afterOne(context: Context): boolean {
  return context.before() === "1" || context.before() === "ένα";
}
function afterFeminineOne(context: Context): boolean {
  return context.before() === "μία" || context.before() === "μια";
}

// BriQ Properties Α.Ε.: after the name of a company, not after an article (της Α.Ε. Λάρισας, a club)
function afterCompanyName(context: Context): boolean {
  const words = lastWords(context.head(), 1); // before() is lowercase: the capital is in the head
  return words.length > 0 && isUpper(words[words.length - 1][0]);
}

// The end of a text cut after an abbreviation, which can then only be read in full: του ν.
function endsText(context: Context): boolean {
  return context.after() === "";
}

export const TERMS: Terms = {
  abbreviations: {
    // Titles before a name, in the case of the article before them
    "κ.": [
      { words: "κυρίας", when: afterFeminineGenitive }, { words: "κυρία", when: afterFeminine },
      { words: "κυρίου", when: afterGenitive }, { words: "κύριο", when: afterAccusative },
      { words: "κυρία", when: beforeFeminineName }, { words: "κύριος", when: beforeName },
    ],
    "κκ.": [
      { words: "κυρίων", when: afterGenitive }, { words: "κυρίους", when: afterAccusative },
      { words: "κύριοι", when: beforeName },
    ],
    "κα": [{ words: "κυρία", when: beforeName }],
    "κα.": [{ words: "κυρία", when: beforeName }],
    "Κα": [{ words: "Κυρία", when: beforeName }],
    "κας": [{ words: "κυρίας", when: beforeName }],
    "κας.": [{ words: "κυρίας", when: beforeName }],
    "Δρ": [{ words: "δόκτορα", when: afterAccusative }, "δόκτωρ"],
    "Δρ.": [{ words: "δόκτορα", when: afterAccusative }, "δόκτωρ"],
    "καθ.": [{ words: "καθηγητής", when: beforeName }],
    "Αγ.": [
      { words: "Αγίου", when: afterGenitive }, { words: "Αγίας", when: afterFeminineGenitive },
      { words: "Αγία", when: afterFeminine }, { words: "Άγιο", when: afterAccusative },
      { words: "Αγίου", when: beforeName },
    ],
    "Άγ.": [
      { words: "Αγίου", when: afterGenitive }, { words: "Αγίας", when: afterFeminineGenitive },
      { words: "Αγία", when: afterFeminine }, { words: "Άγιο", when: afterAccusative },
      { words: "Άγιος", when: beforeName },
    ],
    // Before a number
    "αρ.": [
      { words: "αριθμό", when: afterAccusative }, { words: "αριθμός", when: beforeNumber },
      { words: "αριθμός", when: endsText },
    ],
    "αριθμ.": [
      { words: "αριθμόν", when: afterYpo }, { words: "αριθμό", when: afterAccusative },
      { words: "αριθμός", when: beforeNumber },
    ],
    "Αρ.": [{ words: "Αριθμός", when: beforeNumber }],
    "αριθ.": [{ words: "αριθμός", when: beforeNumber }],
    "τηλ.": ["τηλέφωνο"],
    "Τηλ.": ["Τηλέφωνο"],
    "τηλ": ["τηλέφωνο"],
    "Τηλ": ["Τηλέφωνο"],
    "σελ.": [{ words: "σελίδες", when: beforePageRange }, "σελίδα"],
    "Σελ.": [{ words: "Σελίδες", when: beforePageRange }, "Σελίδα"],
    "τομ.": [{ words: "τόμος", when: beforeNumber }],
    "Τομ.": [{ words: "Τόμος", when: beforeNumber }],
    "σ.": [{ words: "σελίδα", when: beforeNumber }],
    "κεφ.": [{ words: "κεφάλαιο", when: beforeNumber }, { words: "κεφάλαιο", when: endsText }],
    "παρ.": [{ words: "παράγραφος", when: beforeNumber }],
    "ν.": [
      { words: "νόμου", when: afterGenitive }, { words: "νόμο", when: afterAccusative },
      { words: "νόμου", when: afterDigit }, { words: "νόμος", when: beforeNumber },
    ],
    "Ν.": [
      { words: "Νόμου", when: afterGenitive }, { words: "Νόμο", when: afterAccusative },
      { words: "Νόμου", when: afterDigit }, { words: "Νόμος", when: beforeNumber },
    ],
    "Νο": [{ words: "νούμερο", when: beforeNumber }],
    "No": [{ words: "νούμερο", when: beforeNumber }],
    "#": [{ words: "νούμερο", when: beforeNumber }],
    "No.": [{ words: "νούμερο", when: beforeNumber }],
    "Νο.": [{ words: "νούμερο", when: beforeNumber }],
    "no": [{ words: "νούμερο", when: beforeNumber }],
    // 19ος αι.: αιώνας; τον 5ο αι., του 15ου αι.: αιώνα
    "αι.": [{ words: "αιώνας", when: afterNominativeOrdinal }, "αιώνα"],
    // Anywhere
    "π.χ.": ["παραδείγματος χάριν"],
    "Π.χ.": ["Παραδείγματος χάριν"],
    "κ.λπ.": ["και λοιπά"],
    "κ.λ.π.": ["και λοιπά"],
    "κτλ.": ["και τα λοιπά"],
    "κτλ": ["και τα λοιπά"],
    "κλπ.": ["και λοιπά"],
    "κλπ": ["και λοιπά"],
    "κ.ά.": ["και άλλα"],
    "κ.α.": ["και άλλα"],
    "κ.ο.κ.": ["και ούτω καθεξής"],
    "κ.ε.": ["και εξής"],
    "δηλ.": ["δηλαδή"],
    "βλ.": ["βλέπε"],
    "Βλ.": ["Βλέπε"],
    "περ.": [{ words: "περίπτωση", when: beforeListLetter }, "περίπου"],
    "οδ.": ["οδός"],
    "λεωφ.": ["λεωφόρος"],
    "Λεωφ.": ["Λεωφόρος"],
    "μ.ο.": [{ words: "μέσο όρο", when: afterAccusative }, "μέσος όρος"],
    "μ.ο": [{ words: "μέσο όρο", when: afterAccusative }, "μέσος όρος"],
    "μ.ό.": [{ words: "μέσο όρο", when: afterAccusative }, "μέσος όρος"],
    "μ.ό": [{ words: "μέσο όρο", when: afterAccusative }, "μέσος όρος"],
    "κ.σ.": [
      { words: "κουτάλι της σούπας", when: afterOne }, { words: "κουταλιά της σούπας", when: afterFeminineOne },
      "κουταλιές της σούπας",
    ],
    "Τ.Κ.": ["ταχυδρομικός κώδικας"],
    "τ.κ.": ["ταχυδρομικός κώδικας"],
    "Α.Ε.": [{ words: "Ανώνυμη Εταιρεία", when: afterCompanyName }],
    "Ε.Π.Ε.": ["Εταιρεία Περιορισμένης Ευθύνης"],
    "Ο.Ε.": [{ words: "Ομόρρυθμη Εταιρεία", when: afterCompanyName }],
    "Δ/νση": ["Διεύθυνση"],
    "δ/νση": ["διεύθυνση"],
    "Δ/ντής": ["Διευθυντής"],
    "π.Χ.": ["προ Χριστού"],
    "μ.Χ.": ["μετά Χριστόν"],
    "π.μ.": ["προ μεσημβρίας"],
    "μ.μ.": ["μετά μεσημβρίας"],
    "πμ": [{ words: "προ μεσημβρίας", when: afterDigit }],
    "μμ": [{ words: "μετά μεσημβρίας", when: afterDigit }],
  },
  web: { dot: "τελεία", at: "παπάκι", slash: "κάθετος", hyphen: "παύλα", underscore: "κάτω παύλα", backslash: "ανάποδη κάθετος", colon: "άνω και κάτω τελεία", tilde: "περισπωμένη",
    digits: ["μηδέν", "ένα", "δύο", "τρία", "τέσσερα", "πέντε", "έξι", "επτά", "οκτώ", "εννέα"],
    www: "www", domains: new Set(["gr", "cy"]),
  },
  closing: new Set(["κ.λπ.", "κλπ.", "κτλ.", "κ.ά.", "κ.ο.κ.", "κ.ε.", "π.Χ.", "μ.Χ.", "π.μ.", "μ.μ."]),
};
