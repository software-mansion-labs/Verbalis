import { dateFormat, keysOf, notation, phoneFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { afterAny, beforeName, beforeNumber, beforeValue, type Readings } from "../../text/readings.ts";
import type { Context } from "../../text/context.ts";
import { isSentenceEnd } from "../../text/scan.ts";
import type { Joiners } from "../grammar.ts";

export const ONES = ["sıfır", "bir", "iki", "üç", "dört", "beş", "altı", "yedi", "sekiz", "dokuz"] as const;

export const TENS = ["", "on", "yirmi", "otuz", "kırk", "elli", "altmış", "yetmiş", "seksen", "doksan"] as const;

// Month names, capitalized as in a written date: 15 Temmuz 2016
export const MONTHS = [
  "Ocak",   "Şubat",   "Mart",   "Nisan",   "Mayıs",  "Haziran",
  "Temmuz", "Ağustos", "Eylül",  "Ekim",    "Kasım",  "Aralık",
] as const;

// The same, lowercase, as a day before them is matched: 06 Haziran
export const MONTH_KEYS = [
  "ocak",   "şubat",   "mart",   "nisan",   "mayıs",  "haziran",
  "temmuz", "ağustos", "eylül",  "ekim",    "kasım",  "aralık",
] as const;

// Currencies: Turkish says them in the singular after any number (on lira, beş dolar)
export const CURRENCIES: Readonly<Record<string, string>> = {
  "¢": "sent",
  "TL": "lira",     "₺": "lira",       "TRY": "lira",     "lira": "lira",
  "$": "dolar",     "USD": "dolar",    "dolar": "dolar",  "€": "avro",        "EUR": "avro",
  "avro": "avro",   "euro": "euro",    "Euro": "euro",    "tl": "lira",       "£": "sterlin",     "GBP": "sterlin",
  "sterlin": "sterlin", "CHF": "İsviçre frangı", "¥": "yen", "JPY": "yen",   "ruble": "ruble",
};

// The hundredth of a currency: 12,50 TL, on iki lira elli kuruş
export const CENTS: ReadonlyMap<string, string> = new Map([
  ["lira", "kuruş"], ["dolar", "sent"], ["avro", "sent"], ["euro", "sent"], ["sterlin", "peni"],
]);

export const SCALES: Readonly<Record<string, string>> = {
  "bin": "bin",         "Bin": "bin",       "milyon": "milyon", "mn": "milyon",    "milyar": "milyar",
  "mlr": "milyar",      "trilyon": "trilyon",
};

// Units: singular after any number, as every Turkish noun
export const UNITS: Readonly<Record<string, string>> = {
  "x": "kat",
  "s": "saniye", "h": "saat", "min": "dakika",
  "km": "kilometre",     "m": "metre",           "cm": "santimetre",     "mm": "milimetre",
  "m²": "metrekare",     "m2": "metrekare",      "km²": "kilometrekare", "km2": "kilometrekare",
  "m³": "metreküp",      "m3": "metreküp",       "ha": "hektar",         "kg": "kilogram",
  "gr": "gram",          "g": "gram",            "mg": "miligram",       "ton": "ton",
  "lt": "litre",         "l": "litre",           "ml": "mililitre",      "TB": "terabayt",
  "GB": "gigabayt",      "MB": "megabayt",       "Hz": "hertz",          "W": "vat",
  "kW": "kilovat",       "MW": "megavat",        "GW": "gigavat",        "kWh": "kilovatsaat",
  "MWh": "megavatsaat",  "GWh": "gigavatsaat",   "V": "volt",            "kV": "kilovolt",
  "km/sa": "kilometre bölü saat", "km/h": "kilometre bölü saat",
  "°C": "derece",        "° C": "derece",        "°": "derece",          "dk": "dakika",
  "sn": "saniye",        "dB": "desibel",        "µg": "mikrogram",      "μg": "mikrogram",
  "mAh": "miliamper saat", "km/saat": "kilometre bölü saat", "km/s": "kilometre bölü saniye",
  "cc": "santimetreküp",
  "nm": "nanometre",     "Nm": "newtonmetre",
  "Km": "kilometre",     "byte": "bayt",         "kbit": "kilobit",      "Mbit": "megabit",
  "hp": "beygir gücü",   "MP": "megapiksel",
};

export const FRACTIONS: Fractions = {
  "1/2": "yarım", "1/4": "çeyrek",
};

// Words around a clock time written with a dot: saat 14.30, TSİ 19.00, 08.12 sularında
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "saat", "saati", "tsi", "tsİ", "sabah", "akşam", "gece", "öğle", "öğlen", "öğleden",
]);
export const TIME_WORDS_AFTER: ReadonlySet<string> = new Set([
  "sularında", "sıralarında", "itibarıyla", "itibariyle", "civarında", "saatlerinde", "saatleri", "saatlerindeki",
]);

// Starts of words of sport, which make a range of goals a score: 2-1 kazandı, 1-1 berabere
export const SPORT_WORDS = [
  "maç", "gol", "galib", "yendi", "yenil", "yenen", "mağlu", "berabere", "beraberl", "skor", "lig", "kazan",
  "kaybet", "deplasman", "devre", "takım", "futbol", "basketbol", "voleybol", "final", "turnuva",
  "şampiyon", "karşılaş", "rakib", "derbi", "set", "tenis", "kupa", "üstünlü", "galip", "kaleci",
];

// Roman numerals: II. Abdülhamid (İkinci Abdülhamid), Elizabeth II, XIX. yüzyıl, Bölüm III (üç)
const ROMAN_NAMES = [
  "abdülhamid", "abdülhamit", "mehmed",  "mehmet",  "murad",    "murat",    "selim",     "ahmed",
  "ahmet",      "mahmud",     "mahmut",  "mustafa", "osman",    "bayezid",  "beyazıt",   "süleyman",
  "abdülaziz",  "abdülmecid", "abdülmecit", "charles", "louis", "lui",     "elizabeth", "george",
  "henry",      "william",    "philip",  "wilhelm", "napolyon", "leo",      "pius",      "ioannes",
  "ivan",       "petro",      "nikola",  "karl",    "ferdinand", "james",   "edward",    "richard",
  "juan",       "carlos",     "felipe",  "ludwig",  "friedrich", "frederik", "ramses",   "benedictus",
  "paul", "federico", "sultan", "aleksandr",  "katerina",   "fransuva", "harald",  "bartholomeos",
];

export const ROMAN_CUES: RomanCues = {
  names: new Set(ROMAN_NAMES),
  before: new Set(["bölüm", "kısım", "cilt", "sezon", "perde", "madde"]),
  after: new Set([
    ...ROMAN_NAMES,
    "yüzyıl", "yy", "dünya", "derece", "ordu", "kolordu", "lig",
    "dönem", "meşrutiyet", "viyana", "kurultay", "kongre", "bölge", "tümen", "tugay",
  ]),
};

// 15.07.2016, 15/07/2016: with its year
export const DATE_FORMAT = dateFormat({ separators: "./", boundaries: ".,/-", shortYear: false });

// 0532 123 45 67, 0212-123-45-67, 0545 501 7146: an area code with a leading zero, then the number in groups
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[4, 4], [3, 3], [2, 2], [2, 2]], separators: " -", leadingZero: true }),
  phoneFormat({ groups: [[4, 4], [3, 3], [4, 4]], separators: " -", leadingZero: true }),
];

// What an amount is counted by after a slash: 8 µg/kg, sekiz mikrogram bölü kilogram
export const PER: Readonly<Record<string, string>> = { "kg": "bölü kilogram" };

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.",
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, shortSeasons: true,
  per: PER,
  wholeSeconds: false,
  codeCues: ["numara", "id"],
  durationCues: ["sür"],
  minuteWords: ["dakika", "dk"],
  versions: new Set(["sürüm", "sürümü", "versiyon", "versiyonu"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1 (a hyphen: a space would group 125 118), -5,
// 2 + 2, 3 3/4, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "nokta", dot: "nokta", range: " ile ", by: "çarpı", score: "-", minus: "eksi",
  plus: "artı", fraction: " tam ", half: " buçuk", rating: "bölü",
};

// #2093 numaralı: the word after the number says "number" already, so # is dropped
function numbered(context: Context): boolean {
  return beforeNumber(context) && context.after(2) === "numaralı";
}

export const SYMBOLS: Readings = {
  "§§": ["paragraflar"],
  "&": ["ve"],       "€": ["avro"],     "$": ["dolar"],    "£": ["sterlin"], "₺": ["lira"],
  "+": ["artı"],     "=": ["eşittir"],  "@": ["et"],       "%": ["yüzde"],   "°": ["derece"],   "°C": ["derece"],
  "#": [{ words: "", when: numbered }, "diyez"],    "²": ["kare"],     "π": ["pi"],       "×": ["çarpı"], "÷": ["bölü"],   "½": ["yarım"],
  "§": ["paragraf"],
  "≥": ["büyük eşittir"],
  "≤": ["küçük eşittir"],
  "±": ["artı eksi"],
  "+/-": ["artı eksi"],
  // Only before a number: p<0.05, ~145
  "<": [{ words: "küçüktür", when: beforeValue }],
  ">": [{ words: "büyüktür", when: beforeValue }],
  "~": [{ words: "yaklaşık", when: beforeValue }],
  "≈": [{ words: "yaklaşık", when: beforeValue }],
};

// A title before a name, or ending a text cut after it: Rektörü Prof.
function beforeNameOrEnd(context: Context): boolean {
  return beforeName(context) || isSentenceEnd(context.tail(), 0);
}

export const TERMS: Terms = {
  abbreviations: {
    // Before a number only: No. 5, s. 12
    "#": [{ words: "numara", when: (context: Context) => beforeNumber(context) && !numbered(context) }],
    "No.": [{ words: "numara", when: beforeNumber }],
    "no.": [{ words: "numara", when: beforeNumber }],
    "No:": [{ words: "numara", when: beforeNumber }],
    "s.": [{ words: "sayfa", when: beforeNumber }],
    "p.": [{ words: "sayfa", when: beforeNumber }],
    "d.": [{ words: "doğum", when: beforeNumber }], // (d. 7 Ağustos 1958): born
    "md.": [{ words: "madde", when: beforeNumber }],
    "m.": [{ words: "madde", when: beforeNumber }],
    // Before a name, or at the end: Dr. Ayşe Yılmaz, Prof. Dr. Mehmet Öz
    "Dr.": [{ words: "Doktor", when: beforeNameOrEnd }],
    "Prof.": [{ words: "Profesör", when: beforeNameOrEnd }],
    "Doç.": [{ words: "Doçent", when: beforeNameOrEnd }],
    "Av.": [{ words: "Avukat", when: beforeNameOrEnd }],
    "Op.": [{ words: "Operatör", when: beforeNameOrEnd }],
    "Uzm.": [{ words: "Uzman", when: beforeNameOrEnd }],
    "Org.": [{ words: "Orgeneral", when: beforeNameOrEnd }],
    "Korg.": [{ words: "Korgeneral", when: beforeNameOrEnd }],
    "Tümg.": [{ words: "Tümgeneral", when: beforeNameOrEnd }],
    "Tuğg.": [{ words: "Tuğgeneral", when: beforeNameOrEnd }],
    "Alb.": [{ words: "Albay", when: beforeNameOrEnd }],
    "Sn.": [{ words: "Sayın", when: beforeNameOrEnd }],
    "Hz.": [{ words: "Hazreti", when: beforeNameOrEnd }],
    "St.": [{ words: "Saint", when: beforeName }],
    // Anywhere
    "vb.": ["ve benzeri"],
    "vs.": ["vesaire"],
    "vd.": ["ve diğerleri"],
    "örn.": ["örneğin"],
    "Örn.": ["Örneğin"],
    "bkz.": ["bakınız"],
    "Bkz.": ["Bakınız"],
    "bk.": ["bakınız"],
    "No'lu": ["numaralı"],
    "no'lu": ["numaralı"],
    "yy.": ["yüzyıl"],
    "yak.": ["yaklaşık"],
    "M.Ö.": [{ words: "milattan önce", when: beforeNumber }],
    "MÖ": ["milattan önce"],
    "M.S.": [{ words: "milattan sonra", when: beforeNumber }],
    "A.Ş.": ["anonim şirketi"],
    "Ltd.": ["limited"],
    "Şti.": ["şirketi"],
    "T.C.": ["Türkiye Cumhuriyeti"],
    // kaç TL: how much, in lira
    "TL": [{ words: "lira", when: afterAny(["kaç"]) }],
    "Cad.": ["Caddesi"],
    "Sok.": ["Sokağı"],
    "Mah.": ["Mahallesi"],
    "Bşk.": ["Başkanı"],
  },
  web: { dot: "nokta", at: "et", slash: "eğik çizgi", hyphen: "tire", underscore: "alt çizgi", backslash: "ters eğik çizgi", colon: "iki nokta üst üste", tilde: "tilde",
    digits: ["sıfır", "bir", "iki", "üç", "dört", "beş", "altı", "yedi", "sekiz", "dokuz"],
  },
  closing: new Set(["vb.", "vs.", "vd.", "yy.", "Şti."]),
};
