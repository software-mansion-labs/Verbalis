import {
  dateFormat,
  keysOf,
  notation,
  phoneFormat,
  suffixFormat,
  type Fractions,
  type RomanCues,
} from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { afterAny, beforeName, beforeNumber, beforeValue, betweenNumbers, type Readings, afterNote } from "../../text/readings.ts";
import type { Context } from "../../text/context.ts";
import { isAlpha, isDigit, isUpper } from "../../text/unicode.ts";
import type { Joiners } from "../grammar.ts";

export const ONES = [
  "nol", "satu", "dua", "tiga", "empat", "lima", "enam", "tujuh", "delapan", "sembilan",
] as const;

// Scales from juta up, said with "satu" (satu juta, satu miliar): only seratus and seribu take "se-"
export const LARGE_SCALES = [
  [1000000000000000000n, "kuintiliun"], [1000000000000000n, "kuadriliun"], [1000000000000n, "triliun"],
  [1000000000n, "miliar"], [1000000n, "juta"],
] as const;

// Capitalized, as Indonesian writes them
export const MONTHS = [
  "Januari", "Februari", "Maret",     "April",   "Mei",      "Juni",
  "Juli",    "Agustus",  "September", "Oktober", "November", "Desember",
] as const;

// Days of the week, which make a bare day and month in parentheses a date: Sabtu (18/11)
export const WEEKDAYS: ReadonlySet<string> = new Set([
  "senin", "selasa", "rabu", "kamis", "jumat", "jum'at", "sabtu", "minggu", "ahad",
]);

// Currencies, said after the amount: Rp 10.000, sepuluh ribu rupiah
export const CURRENCIES: Readonly<Record<string, string>> = {
  "¢": "sen",
  "Rp": "rupiah",        "Rp.": "rupiah",      "IDR": "rupiah",     "$": "dolar",
  "US$": "dolar AS",     "AS$": "dolar AS",    "USD": "dolar AS",    "S$": "dolar Singapura", "SGD": "dolar Singapura",
  "A$": "dolar Australia", "AUD": "dolar Australia", "HKD": "dolar Hong Kong", "€": "euro",
  "EUR": "euro",         "£": "pound sterling", "GBP": "pound sterling", "¥": "yen",
  "JPY": "yen",          "RM": "ringgit",      "MYR": "ringgit",    "CNY": "yuan",
  "SAR": "riyal",
};

// Currencies written as letters which also precede an amount: Rp10 ribu, RM 50
export const CURRENCY_WORDS = ["Rp", "RM"];

export const SCALES: Readonly<Record<string, string>> = {
  "ribu": "ribu",       "Ribu": "ribu",       "rb": "ribu",       "juta": "juta",
  "Juta": "juta",       "jt": "juta",         "miliar": "miliar", "Miliar": "miliar",
  "milyar": "miliar",   "Milyar": "miliar",   "triliun": "triliun", "Triliun": "triliun",
};

// Indonesian nouns have no plural after a number: lima kilometer
export const UNITS: Readonly<Record<string, string>> = {
  "s": "detik", "h": "jam", "min": "menit",
  "km": "kilometer",        "Km": "kilometer",       "m": "meter",           "cm": "sentimeter",
  "mm": "milimeter",        "km²": "kilometer persegi", "km2": "kilometer persegi",
  "m²": "meter persegi",    "m2": "meter persegi",   "m³": "meter kubik",    "m3": "meter kubik",
  "ha": "hektare",          "kg": "kilogram",        "Kg": "kilogram",       "Gr": "gram",        "g": "gram",            "gr": "gram",
  "mg": "miligram",         "l": "liter",            "L": "liter",           "ml": "mililiter",
  "°C": "derajat Celsius",  "° C": "derajat Celsius", "℃": "derajat Celsius", "°": "derajat",
  "°F": "derajat Fahrenheit", "° F": "derajat Fahrenheit", "℉": "derajat Fahrenheit",
  "km/jam": "kilometer per jam", "km/h": "kilometer per jam", "mph": "mil per jam",
  "W": "watt",              "kW": "kilowatt",        "MW": "megawatt",       "GW": "gigawatt",
  "kWh": "kilowatt jam",    "MWh": "megawatt jam",   "GWh": "gigawatt jam",  "V": "volt",
  "kV": "kilovolt",         "Hz": "hertz",           "MHz": "megahertz",     "GHz": "gigahertz",
  "KB": "kilobita",         "MB": "megabita",        "GB": "gigabita",       "TB": "terabita",
  "Mbps": "megabit per detik", "Gbps": "gigabit per detik", "mAh": "miliampere jam",
  "dB": "desibel",          "MP": "megapiksel",      "x": "kali",
};

export const FRACTIONS: Fractions = {
  "1/2": "setengah", "1/4": "seperempat", "3/4": "tiga perempat",
  // Names, not fractions: 9/11, 24/7
  "9/11": "sembilan sebelas", "24/7": "dua puluh empat tujuh", "50/50": "lima puluh lima puluh",
};

// The compass after a coordinate: 7° 1′8″ LS (Lintang Selatan), 7°38'10.2"S
export const COMPASS: Readonly<Record<string, string>> = {
  "LU": "Lintang Utara", "LS": "Lintang Selatan", "BT": "Bujur Timur", "BB": "Bujur Barat",
  "N": "Lintang Utara",  "S": "Lintang Selatan",  "E": "Bujur Timur",  "W": "Bujur Barat",
};

// Words before a clock time written with a dot: pukul 08.30
export const TIME_WORDS: ReadonlySet<string> = new Set(["pukul", "jam", "pkl", "pkl."]);

// Time zones after a clock time: 19.00 WIB, and the first word of their reading (19.00 Waktu Indonesia Barat)
export const TIME_ZONES: ReadonlySet<string> = new Set(["wib", "wita", "wit", "waktu"]);

// Words before a hyphen set apart from them and glued to a number, which is no minus: covid -19, ke -32
export const SPACED_HYPHEN_WORDS: ReadonlySet<string> = new Set(["covid", "ke"]);

// Words which join the two clock times of a span: pukul 19.00 hingga 22.00, 08.00 s.d. 12.00 (sampai dengan)
export const RANGE_WORDS: ReadonlySet<string> = new Set(["sampai", "hingga", "dengan", "dan"]);

// Starts of words of sport, which make a range of goals a score: menang 2-1, skor 1-1; no "gol" or "tim", which
// start "golongan" and "timur"
export const SPORT_WORDS = [
  "skor", "menang", "kemenangan", "kalah", "kekalahan", "imbang", "laga", "pertandingan", "bertanding",
  "gim", "unggul", "keunggulan", "mengalahkan", "menaklukkan", "takluk", "menekuk", "membungkam",
  "kedudukan", "klasemen", "sepak", "liga", "turnamen", "final", "semifinal", "babak", "timnas",
  "mencetak", "penalti", "kiper", "striker", "juara",
];

// Nouns after a pair of numbers which make it a span, even in a text of sport: 2-3 hari, 50-60 persen
export const SPAN_NOUNS: ReadonlySet<string> = new Set([
  "detik", "menit", "jam", "hari", "minggu", "pekan", "bulan", "tahun", "kali", "persen",
]);

// Paus Yohanes Paulus II (Paus Yohanes Paulus Kedua), Perang Dunia II, bab III (bab tiga), abad XXI
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "elizabeth", "elisabeth", "charles", "george", "william", "henry", "louis", "napoleon", "edward",
    "richard", "james", "philip", "felipe", "juan", "carlos", "alfonso", "willem", "leopold", "albert",
    "frederick", "frederik", "peter", "nicholas", "alexander", "ivan", "mehmed", "mehmet", "murad",
    "selim", "abdullah", "hassan", "ramses", "paulus", "yohanes", "benediktus", "pius", "leo",
    "gregorius", "klemens", "fransiskus", "buwono", "hamengkubuwono", "hamengkubuwana", "pakubuwono",
    "pakubuwana", "mangkunegara", "alam", "dunia",
  ]),
  before: new Set(["bab", "jilid", "tahap", "golongan", "kelas", "komisi", "kodam", "seri", "sesi", "angkatan",
                   "gelombang", "zona", "tingkat", "eselon", "kuartal", "triwulan", "semester", "pelita",
                   "divisi", "grup", "tipe", "level", "sektor", "rayon", "wilayah", "abad"]),
  after: new Set(),
};

// 1st, 5th, 30th: an ordinal written in English (pertama, kelima, ketiga puluh)
export const ORDINAL_SUFFIXES = ["st", "nd", "rd", "th"];

// 1990-an, 30-an, 1990an, and in English 1840s, '80s, 70's: tens, said with -an (tiga puluhan)
export const DECADE_SUFFIXES = ["-an", "an", "s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true });

// 17-08-1945, 17/8/1945, 17.08.1945: with its year
export const DATE_FORMAT = dateFormat({ separators: "-/.", boundaries: ".,/-", shortYear: false });

// 0812-3456-7890, 0812 3456 7890, 021-1234567, (021) 1234567: an area code with a leading zero, then the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[3, 4], [3, 4], [3, 5]], separators: "- ", leadingZero: true }),
  phoneFormat({ groups: [[3, 4], [6, 8]], separators: "- ", leadingZero: true }),
  phoneFormat({ groups: [[3, 4], [6, 8]], separators: " ", parenthesized: true, leadingZero: true }),
];

// What an amount is counted by after a slash: 80 km/jam, delapan puluh kilometer per jam
export const PER: Readonly<Record<string, string>> = {
  "jam": "per jam",     "h": "per jam",       "detik": "per detik", "menit": "per menit",
  "hari": "per hari",   "bulan": "per bulan", "tahun": "per tahun", "kg": "per kilogram",
  "l": "per liter",     "liter": "per liter", "km": "per kilometer", "m": "per meter",
  "m2": "per meter persegi", "m²": "per meter persegi", "orang": "per orang", "ton": "per ton",
  "gram": "per gram",   "kWh": "per kilowatt jam",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.",
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, per: PER,
  wholeSeconds: false,
  codeCues: ["nomor", "id"],
  durationCues: ["berlangsung", "durasi", "selama"],
  minuteWords: ["menit"],
  versions: new Set(["versi"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/4, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "titik", dot: "titik", range: " sampai ", by: "kali", score: " ", minus: "minus", plus: "plus",
  fraction: " ", half: " setengah", rating: "dari",
};

// 7°27' - 7°50', 80%-90%, 30.000 °C - 50.000 °C, 15 April – 3 Mei: a dash after a measure or a date, before a
// number, is a span
function afterMeasure(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  let last = head.length - 1;
  while (last >= 0 && head[last] === " ") last--;
  let next = 0;
  while (next < tail.length && tail[next] === " ") next++;
  if (last <= 0 || next === tail.length || !isDigit(tail[next])) {
    return false;
  }
  if ("'\"′″%".includes(head[last])) {
    return isDigit(head[last - 1]);
  }
  const start = head.lastIndexOf(" ", last);
  const word = head.slice(start + 1, last + 1).join("");
  const number = context.before(2);
  return (
    (Object.hasOwn(UNITS, word) || (MONTHS as readonly string[]).includes(word)) && number !== "" && /^[0-9.,]+$/.test(number)
  );
}

export const SYMBOLS: Readings = {
  "§§": ["pasal"],
  "&": ["dan"],      "€": ["euro"],      "$": ["dolar"],     "£": ["pound sterling"],
  "+": ["plus"],     "=": ["sama dengan"], "@": ["et"],      "%": ["persen"],
  "°": ["derajat"],  "#": [{ words: "sharp", when: afterNote }, "tagar"],     "²": ["kuadrat"],   "π": ["pi"],
  "×": ["kali"], "÷": ["dibagi"],     "½": ["setengah"],  "§": ["pasal"],
  "≥": ["lebih dari atau sama dengan"],
  "≤": ["kurang dari atau sama dengan"],
  "±": ["kurang lebih"],
  "+/-": ["kurang lebih"],
  // Rp10.000,-: no cents
  ",-": [""],
  // Only before a number: p<0.05, ~Rp145
  "<": [{ words: "kurang dari", when: beforeValue }],
  ">": [{ words: "lebih dari", when: beforeValue }],
  "~": [{ words: "sekitar", when: beforeValue }],
  "≈": [{ words: "sekitar", when: beforeValue }],
  "-": [{ words: "sampai", when: afterMeasure }],
  "–": [{ words: "sampai", when: afterMeasure }],
  // Only between numbers: B*256
  "*": [{ words: "kali", when: betweenNumbers }],
};

// H Anang, H. Sulaiman, H SN Prana: a word of two letters or more after, which is a name, not an initial (H. W. Koch),
// nor after a noun the letter labels (Grup H Piala Dunia)
// Nouns a letter labels, after which H is that letter: Grup H, Blok H, Vitamin H
const LABEL_WORDS: ReadonlySet<string> = new Set(["grup", "blok", "vitamin", "kelompok", "huruf", "kelas", "tipe", "gedung", "ruang", "zona", "sektor", "pasal", "ayat", "lantai", "seri", "pintu", "jalur"]);

function beforeFullName(context: Context): boolean {
  const word = [...context.after()];
  return word.length > 1 && isUpper(word[0]) && isAlpha(word[1]) && !LABEL_WORDS.has(context.before());
}

export const TERMS: Terms = {
  abbreviations: {
    // Before a number only: No. 5, KM 57
    "#": [{ words: "nomor", when: beforeNumber }],
    "No.": [{ words: "nomor", when: beforeNumber }],
    "no.": [{ words: "nomor", when: beforeNumber }],
    "No": [{ words: "nomor", when: beforeNumber }],
    "hlm.": [{ words: "halaman", when: beforeNumber }],
    "Hlm.": [{ words: "halaman", when: beforeNumber }],
    "hal.": [{ words: "halaman", when: beforeNumber }],
    "Hal.": [{ words: "Halaman", when: beforeNumber }],
    "p.": [{ words: "halaman", when: beforeNumber }],
    "KM": [{ words: "kilometer", when: beforeNumber }],
    "Km": [{ words: "kilometer", when: beforeNumber }],
    "pkl.": [{ words: "pukul", when: beforeNumber }],
    "pkl": [{ words: "pukul", when: beforeNumber }],
    "Pkl.": [{ words: "pukul", when: beforeNumber }],
    // After per: Rp6.800 per Kg
    "kg": [{ words: "kilogram", when: afterAny(["per"]) }],
    "Kg": [{ words: "kilogram", when: afterAny(["per"]) }],
    // Before a name: Jl. Sudirman, dr. Terawan
    "Jl.": ["Jalan"],
    "Jln.": ["Jalan"],
    "Jl": [{ words: "Jalan", when: beforeName }],
    "Gg.": [{ words: "Gang", when: beforeName }],
    "dr.": [{ words: "dokter", when: beforeName }],
    "drg.": [{ words: "dokter gigi", when: beforeName }],
    "Dr.": [{ words: "doktor", when: beforeName }],
    "Prof.": [{ words: "profesor", when: beforeName }],
    "Ir.": [{ words: "insinyur", when: beforeName }],
    "Hj.": [{ words: "Hajah", when: beforeName }],
    "H.": [{ words: "Haji", when: beforeFullName }],
    "H": [{ words: "Haji", when: beforeFullName }],
    "K.H.": [{ words: "Kiai Haji", when: beforeName }],
    "Bpk.": [{ words: "Bapak", when: beforeName }],
    "Sdr.": [{ words: "Saudara", when: beforeName }],
    "Kab.": [{ words: "Kabupaten", when: beforeName }],
    "Kec.": [{ words: "Kecamatan", when: beforeName }],
    "Kel.": [{ words: "Kelurahan", when: beforeName }],
    "Prov.": [{ words: "Provinsi", when: beforeName }],
    // Anywhere
    "dll.": ["dan lain-lain"],
    "dll": ["dan lain-lain"],
    "dsb.": ["dan sebagainya"],
    "dsb": ["dan sebagainya"],
    "dst.": ["dan seterusnya"],
    "dkk.": ["dan kawan-kawan"],
    "dkk": ["dan kawan-kawan"],
    "tsb.": ["tersebut"],
    "tsb": ["tersebut"],
    "yg": ["yang"],
    "dgn": ["dengan"],
    "utk": ["untuk"],
    "tdk": ["tidak"],
    "a.n.": ["atas nama"],
    "a.l.": ["antara lain"],
    "s.d.": ["sampai dengan"],
    "s/d": ["sampai dengan"],
    "tgl.": ["tanggal"],
    "vs": ["versus"],
    "vs.": ["versus"],
    // Time zones, said in full
    "WIB": ["Waktu Indonesia Barat"],
    "Wib": ["Waktu Indonesia Barat"],
    "wib": ["Waktu Indonesia Barat"],
    "WITA": ["Waktu Indonesia Tengah"],
    "Wita": ["Waktu Indonesia Tengah"],
    "wita": ["Waktu Indonesia Tengah"],
    "WIT": ["Waktu Indonesia Timur"],
  },
  web: { dot: "titik", at: "et", slash: "garis miring", hyphen: "strip", underscore: "garis bawah", backslash: "garis miring terbalik", colon: "titik dua", tilde: "tilde",
    digits: ["nol", "satu", "dua", "tiga", "empat", "lima", "enam", "tujuh", "delapan", "sembilan"],
    www: "we-we-we",
  },
  closing: new Set(["dll.", "dsb.", "dst.", "dkk.", "tsb."]),
};
