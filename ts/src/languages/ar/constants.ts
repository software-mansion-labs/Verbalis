import { dateFormat, keysOf, notation, phoneFormat, suffixFormat, type Fractions } from "../../numbers/formats.ts";
import type { Characters } from "../../steps/normalize.ts";
import type { Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import type { Keys } from "../../text/scan.ts";
import { afterDigit, beforeNumber, beforeValue, type Readings } from "../../text/readings.ts";
import { isAlpha, isDigit } from "../../text/unicode.ts";
import type { Joiners } from "../grammar.ts";

// The default classes, and the Arabic-Indic and Persian digits and marks written as ASCII, which the numbers read:
// ٢٠٢٢ -> 2022, ٦٫٥ -> 6.5, ٤٠٪ -> 40%
export const CHARACTERS: Characters = [
  { characters: "…",                        canonical: "..." }, // Ellipsis
  { characters: "«»„“”‟˝",                  canonical: '"' },   // Quotes
  { characters: "‘’‚‛´`ʼ",                  canonical: "'" },   // Apostrophes
  { characters: "\u200b\u200c\u200d\ufeff", canonical: "" },    // Invisible: zero-width space, non-joiner, joiner, byte order mark
  { characters: "\u2066\u2067\u2068\u2069", canonical: "" }, // Direction isolates: 110 كلغ with a pop isolate between
  { characters: "٠۰", canonical: "0" }, { characters: "١۱", canonical: "1" }, { characters: "٢۲", canonical: "2" },
  { characters: "٣۳", canonical: "3" }, { characters: "٤۴", canonical: "4" }, { characters: "٥۵", canonical: "5" },
  { characters: "٦۶", canonical: "6" }, { characters: "٧۷", canonical: "7" }, { characters: "٨۸", canonical: "8" },
  { characters: "٩۹", canonical: "9" },
  { characters: "٫", canonical: "." }, { characters: "٬", canonical: "," }, { characters: "٪", canonical: "%" },
];

// Cardinals in the pause form, which drops the case endings: the form that counts a masculine noun, then a feminine one
export const ONES = [
  "صفر", "واحد", "اثنان", "ثلاثة", "أربعة", "خمسة", "ستة", "سبعة", "ثمانية", "تسعة", "عشرة",
] as const;
export const FEMININE_ONES = [
  "صفر", "واحدة", "اثنتان", "ثلاث", "أربع", "خمس", "ست", "سبع", "ثماني", "تسع", "عشر",
] as const;

export const TENS = ["", "", "عشرون", "ثلاثون", "أربعون", "خمسون", "ستون", "سبعون", "ثمانون", "تسعون"] as const;

export const HUNDREDS = [
  "", "مائة", "مئتان", "ثلاثمائة", "أربعمائة", "خمسمائة", "ستمائة", "سبعمائة", "ثمانمائة", "تسعمائة",
] as const;

// The forms of a noun after a number: one (1, and 100 and up), two, few (3 to 10), many (11 to 99, the accusative
// singular); a feminine noun takes the other form of 3 to 10 (ثلاث دقائق)
export interface Noun {
  readonly one: string;
  readonly two: string;
  readonly few: string;
  readonly many: string;
  readonly feminine: boolean;
}

function noun(one: string, two: string, few: string, many: string, feminine = false): Noun {
  return { one, two, few, many, feminine };
}

// The scales of the cardinals, largest first
export const CARDINAL_SCALES: ReadonlyArray<readonly [bigint, Noun]> = [
  [1000000000000n, noun("تريليون", "تريليونان", "تريليونات", "تريليونا")],
  [1000000000n, noun("مليار", "ملياران", "مليارات", "مليارا")],
  [1000000n, noun("مليون", "مليونان", "ملايين", "مليونا")],
  [1000n, noun("ألف", "ألفان", "آلاف", "ألفا")],
];

// Scales written after a number, in any of their forms: the number decides the form (3 مليون: ثلاثة ملايين)
export const SCALES: Readonly<Record<string, Noun>> = (() => {
  const scales: Record<string, Noun> = {};
  for (const [, scale] of CARDINAL_SCALES) {
    for (const form of [scale.one, scale.few, scale.many, `${scale.many.slice(0, -1)}ًا`, `${scale.many}ً`]) {
      scales[form] ??= scale;
    }
  }
  scales["ترليون"] ??= CARDINAL_SCALES[0][1];
  const billion = noun("بليون", "بليونان", "بلايين", "بليونا"); // The older name of the milliard
  scales[billion.one] ??= billion;
  scales[billion.few] ??= billion;
  return scales;
})();

export const DOLLAR = noun("دولار", "دولاران", "دولارات", "دولارا");
export const EURO = noun("يورو", "يورو", "يورو", "يورو");
const POUND = noun("جنيه إسترليني", "جنيهان إسترلينيان", "جنيهات إسترلينية", "جنيها إسترلينيا");
export const CENT = noun("سنت", "سنتان", "سنتات", "سنتا");

// Currencies: symbols, codes, and the nouns of the common ones in the forms written after a number
export const CURRENCIES: Readonly<Record<string, Noun>> = {
  "¢": CENT,
  "$": DOLLAR, "USD": DOLLAR, "€": EURO, "EUR": EURO, "£": POUND, "GBP": POUND,
  "دولار": DOLLAR, "دولارات": DOLLAR, "دولارا": DOLLAR, "دولارًا": DOLLAR, "دولاراً": DOLLAR,
  "يورو": EURO,
  "ريال": noun("ريال", "ريالان", "ريالات", "ريالا"),
  "درهم": noun("درهم", "درهمان", "دراهم", "درهما"),
  "دينار": noun("دينار", "ديناران", "دنانير", "دينارا"),
  "جنيه": noun("جنيه", "جنيهان", "جنيهات", "جنيها"),
  "دج": noun("دينار جزائري", "ديناران جزائريان", "دنانير جزائرية", "دينارا جزائريا"),
  "ل.ل.": noun("ليرة لبنانية", "ليرتان لبنانيتان", "ليرات لبنانية", "ليرة لبنانية", true),
};

// The currency signs written before an amount, also after a prefix: و$5
export const CURRENCY_SIGNS = "$€£";

const KILOMETRE = noun("كيلومتر", "كيلومتران", "كيلومترات", "كيلومترا");
const METRE = noun("متر", "متران", "أمتار", "مترا");
const CENTIMETRE = noun("سنتيمتر", "سنتيمتران", "سنتيمترات", "سنتيمترا");
const MILLIMETRE = noun("مليمتر", "مليمتران", "مليمترات", "مليمترا");
const KILOGRAM = noun("كيلوغرام", "كيلوغرامان", "كيلوغرامات", "كيلوغراما");
const GRAM = noun("غرام", "غرامان", "غرامات", "غراما");
const SQUARE_KILOMETRE = noun("كيلومتر مربع", "كيلومتران مربعان", "كيلومترات مربعة", "كيلومترا مربعا");
const SQUARE_METRE = noun("متر مربع", "متران مربعان", "أمتار مربعة", "مترا مربعا");
const CELSIUS = noun("درجة مئوية", "درجتان مئويتان", "درجات مئوية", "درجة مئوية", true);
const SPEED = noun("كيلومتر في الساعة", "كيلومتران في الساعة", "كيلومترات في الساعة", "كيلومترا في الساعة");
const MEGAWATT = noun("ميغاواط", "ميغاواط", "ميغاواط", "ميغاواط");

const KILOBYTE = noun("كيلوبايت", "كيلوبايت", "كيلوبايت", "كيلوبايت");
const MILLIGRAM = noun("مليغرام", "مليغرامان", "مليغرامات", "مليغراما");
const MICROGRAM = noun("ميكروغرام", "ميكروغرامان", "ميكروغرامات", "ميكروغراما");
const MILLILITRE = noun("مليلتر", "مليلتران", "مليلترات", "مليلترا");
// Millimetres of mercury, which the blind readers keep in one form: سبعون مليمتر زئبق
const MERCURY = noun("مليمتر زئبق", "مليمتر زئبق", "مليمتر زئبق", "مليمتر زئبق");

export const UNITS: Readonly<Record<string, Noun>> = {
  "mAh": noun("ميلي أمبير ساعة", "ميلي أمبير ساعة", "ميلي أمبير ساعة", "ميلي أمبير ساعة"),
  "x": noun("مرة", "مرتان", "مرات", "مرة", true),
  "s": noun("ثانية", "ثانيتان", "ثوان", "ثانية", true), "h": noun("ساعة", "ساعتان", "ساعات", "ساعة", true),
  "min": noun("دقيقة", "دقيقتان", "دقائق", "دقيقة", true),
  "كم": KILOMETRE,         "كلم": KILOMETRE,         "km": KILOMETRE,
  "م": METRE,              "m": METRE,
  "سم": CENTIMETRE,        "cm": CENTIMETRE,
  "مم": MILLIMETRE,        "ملم": MILLIMETRE,        "mm": MILLIMETRE,
  "كغ": KILOGRAM,          "كلغ": KILOGRAM,          "كجم": KILOGRAM,  "kg": KILOGRAM,
  "غ": GRAM,               "غم": GRAM,               "g": GRAM,
  "كم²": SQUARE_KILOMETRE, "كم2": SQUARE_KILOMETRE, "كم 2": SQUARE_KILOMETRE, "km²": SQUARE_KILOMETRE,
  "م²": SQUARE_METRE,      "م2": SQUARE_METRE,       "m²": SQUARE_METRE,
  "°C": CELSIUS,           "° C": CELSIUS,           "°م": CELSIUS,       "° م": CELSIUS,      "°س": CELSIUS,
  "°F": noun("درجة فهرنهايت", "درجتان فهرنهايت", "درجات فهرنهايت", "درجة فهرنهايت", true),
  "ha": noun("هكتار", "هكتاران", "هكتارات", "هكتارا"),
  "°": noun("درجة", "درجتان", "درجات", "درجة", true),
  "كم/س": SPEED,           "km/h": SPEED,
  "ميغاواط": MEGAWATT,     "MW": MEGAWATT,
  "GB": noun("غيغابايت", "غيغابايت", "غيغابايت", "غيغابايت"),
  "KB": KILOBYTE,          "kB": KILOBYTE,
  "MB": noun("ميغابايت", "ميغابايت", "ميغابايت", "ميغابايت"),
  "TB": noun("تيرابايت", "تيرابايت", "تيرابايت", "تيرابايت"),
  "mg": MILLIGRAM,         "ملغ": MILLIGRAM,         "ملغم": MILLIGRAM,
  "µg": MICROGRAM,         "μg": MICROGRAM,          "ml": MILLILITRE,    "mL": MILLILITRE,
  "K": noun("كلفن", "كلفنان", "كلفنات", "كلفنا"),
  "dB": noun("ديسيبل", "ديسيبلان", "ديسيبلات", "ديسيبلا"),
  "px": noun("بكسل", "بكسلان", "بكسلات", "بكسلا"),
  "mmHg": MERCURY,         "mm Hg": MERCURY,         "مم زئبق": MERCURY,       "ملم زئبق": MERCURY,
  "ك.ف": noun("كيلوفولت", "كيلوفولتان", "كيلوفولتات", "كيلوفولتا"),
};

// Eras written after a year: 1445 هـ, 2022م
export const ERAS: ReadonlyMap<string, string> = new Map([["هـ", "هجري"], ["ه", "هجري"], ["م", "ميلادي"], ["مـ", "ميلادي"], ["ق.", "قبل الميلاد"], ["ق.م", "قبل الميلاد"]]);

// Eras written out after a year, which no number counts: عام 1431 هجرية
export const ERA_WORDS: ReadonlySet<string> = new Set(["هجرية", "ميلادية"]);

export const MINUTE = noun("دقيقة", "دقيقتان", "دقائق", "دقيقة", true);

export const FRACTIONS: Fractions = {
  "1/2": "نصف", "1/3": "ثلث", "2/3": "ثلثان", "1/4": "ربع", "3/4": "ثلاثة أرباع",
};

// The hours of a clock, as feminine ordinals: 14:30, الرابعة عشرة والنصف
export const HOURS = [
  "الثانية عشرة", "الواحدة", "الثانية", "الثالثة", "الرابعة", "الخامسة", "السادسة", "السابعة", "الثامنة",
  "التاسعة", "العاشرة", "الحادية عشرة", "الثانية عشرة", "الثالثة عشرة", "الرابعة عشرة", "الخامسة عشرة",
  "السادسة عشرة", "السابعة عشرة", "الثامنة عشرة", "التاسعة عشرة", "العشرين", "الحادية والعشرين",
  "الثانية والعشرين", "الثالثة والعشرين", "الرابعة والعشرين",
] as const;

// Words a time follows, which the reading doesn't repeat: الساعة 14:30
export const CLOCK_WORDS: ReadonlySet<string> = new Set([
  "الساعة", "الساعه", "سا", "س", "للساعة", "بالساعة", "والساعة",
]);

// Ordinals, which a number after a noun it ranks reads as: الذكرى 61, الجولة الـ3, القرن 21
export const ORDINALS = [
  "", "الأول", "الثاني", "الثالث", "الرابع", "الخامس", "السادس", "السابع", "الثامن", "التاسع", "العاشر",
] as const;
export const FEMININE_ORDINALS = [
  "", "الأولى", "الثانية", "الثالثة", "الرابعة", "الخامسة", "السادسة", "السابعة", "الثامنة", "التاسعة",
  "العاشرة",
] as const;

// The ordinals of a list mark: 3., ثالثًا
export const LIST_ORDINALS = [
  "", "أولًا", "ثانيًا", "ثالثًا", "رابعًا", "خامسًا", "سادسًا", "سابعًا", "ثامنًا", "تاسعًا", "عاشرًا",
] as const;

// Nouns a number after which ranks: masculine, then feminine
export const RANKED_NOUNS: ReadonlySet<string> = new Set([
  "القرن", "المؤتمر", "الموقع", "الأسبوع", "الفصل", "البند", "الموسم", "المركز", "العدد",
  "الجزء", "الشكل", "الاجتماع", "اللواء",
]);
export const FEMININE_RANKED_NOUNS: ReadonlySet<string> = new Set([
  "الذكرى", "الجولة", "الطبعة", "النسخة", "الحلقة", "المرحلة", "البطولة", "الدورة",
  "المرتبة", "الصورة", "الخطة", "الطريقة",
]);

// Feminine nouns whose ordinals the corpus reads in the nominative: في الدقيقة 89, التاسعة والثمانون
export const NOMINATIVE_RANKED_NOUNS: ReadonlySet<string> = new Set(["الدقيقة", "المادة", "القناة"]);

// 1950s: الخمسينيات, by the tens digit of the decade
export const DECADE_SUFFIXES = ["s", "sو"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });
export const DECADES = [
  "", "", "عشرينيات", "ثلاثينيات", "أربعينيات", "خمسينيات", "ستينيات", "سبعينيات", "ثمانينيات", "تسعينيات",
] as const;

// Words a score follows: بنتيجة 3-1, بنتيجة 3/1
export const SCORE_WORDS: ReadonlySet<string> = new Set(["بنتيجة", "نتيجة", "بالنتيجة", "النتيجة"]);

// Verbs a vote follows, maybe after their subject: صوت البرلمان 22-15, اثنين وعشرين مقابل خمسة عشر
export const VOTE_WORDS: ReadonlySet<string> = new Set(["صوت", "صوتت", "وصوت", "وصوتت"]);

// Names a number after a hyphen belongs to, which isn't a minus: كوفيد -19, روسيا -1
export const CODE_NAMES: ReadonlySet<string> = new Set([
  "كوفيد", "روسيا", "هواسونغ", "إف", "إس", "شنتشو", "سخالين", "مينسك", "بي", "سو", "ميغ", "تي", "إيه",
]);

// Feminine plurals of places a count in brackets after their names agrees with: ولايات نزوى (7): سبع
export const FEMININE_PLACES: ReadonlySet<string> = new Set([
  "ولايات", "الولايات", "مدن", "المدن", "دول", "الدول", "مناطق", "المناطق", "محافظات", "المحافظات",
  "بلديات", "البلديات", "قرى", "القرى",
]);

// Plurals a list of numbers after them numbers, as feminine ordinals: الأهداف 4 و5, الرابعة والخامسة
export const LISTED_PLURALS: ReadonlySet<string> = new Set([
  "الأهداف", "الحلقات", "المواد", "الفقرات", "البنود", "الفصول", "الأبواب",
]);

// Nouns a Roman numeral numbers, even a single letter: العامل V, العاملين XI وXIII
export const FACTOR_WORDS: ReadonlySet<string> = new Set(["العامل", "العاملين", "العاملان", "والعامل"]);

export const MONTHS = [
  "يناير", "فبراير", "مارس", "أبريل", "مايو", "يونيو",
  "يوليو", "أغسطس", "سبتمبر", "أكتوبر", "نوفمبر", "ديسمبر",
] as const;

// The Hijri months, after the day of a date with هـ (1437/10/14 هـ): الرابع عشر من شوال
export const HIJRI_MONTHS = [
  "محرم", "صفر", "ربيع الأول", "ربيع الآخر", "جمادى الأولى", "جمادى الآخرة",
  "رجب", "شعبان", "رمضان", "شوال", "ذي القعدة", "ذي الحجة",
] as const;

// The first words of the months a day comes before, which it ranks: 7 أغسطس, السابع من أغسطس. The Egyptian,
// Levantine and Maghrebi names, and the Hijri ones.
export const MONTH_WORDS: ReadonlySet<string> = new Set([
  "يناير", "فبراير", "مارس", "أبريل", "ابريل", "إبريل", "مايو", "يونيو", "يوليو", "أغسطس", "اغسطس",
  "سبتمبر", "أكتوبر", "اكتوبر", "نوفمبر", "ديسمبر", "كانون", "شباط", "آذار", "اذار", "نيسان", "أيار", "ايار", "حزيران",
  "تموز", "آب", "أيلول", "ايلول", "تشرين", "جانفي", "فيفري", "أفريل", "ماي", "جوان", "جويلية", "أوت",
  "محرم", "ربيع", "جمادى", "رجب", "شعبان", "رمضان", "شوال", "ذو", "ذي",
]);

// Letters that stand for variables in an equation: ص-1, (2 ص -1)
export const VARIABLES: ReadonlySet<string> = new Set(["س", "ص", "ع"]);

// The days of the week, which a day of the month may follow alone: يومه الأربعاء 3, الثالث
export const WEEKDAYS: ReadonlySet<string> = new Set([
  "الأحد", "الاحد", "الاثنين", "الإثنين", "الثلاثاء", "الأربعاء", "الاربعاء", "الخميس", "الجمعة", "السبت",
]);

// Words a day and month written with a slash follow: يوم 14/6
export const DAY_WORDS: ReadonlySet<string> = new Set(["يوم", "بتاريخ", "تاريخ"]);

// Prefixes written onto a number: و2022, بـ20, الـ15, للـ3
export const PROCLITICS: Keys = [
  "و", "ف", "ب", "ل", "ك", "وب", "ول", "وك", "فب", "فل",
  "ال", "وال", "فال", "بال", "كال", "لل", "وبال", "ولل",
  "بـ", "لـ", "كـ", "وبـ", "ولـ", "الـ", "والـ", "فالـ", "بالـ", "للـ", "وبالـ", "وللـ",
];

// Words a number takes the genitive after, in which اثنان, the tens, and the duals end in ين: في عام ألفين وعشرين.
// Months are among them, for the year after them: مايو ألفين وأربعة وعشرين.
export const GOVERNORS: ReadonlySet<string> = new Set([
  "في", "من", "إلى", "الى", "على", "عن", "منذ", "حتى", "بعد", "قبل", "خلال", "نحو", "حوالي",
  "حوالى", "قرابة", "عام", "العام", "لعام", "سنة", "لسنة", "عامي", "بين", "مع", "بنحو", "بحوالي",
  "لنحو", "بنسبة", "نسبة", "دون", "مدى", "بمقدار", "تجاوز", "مقابل", "يقارب", "ناهز", "يناهز",
  "تحت",
  "سالب", // The minus of a number, a noun in the construct with it: -38, سالب ثمانية وثلاثين
  "بعمق", "بدرجة", "بدقة", "بفارق", "برصيد", "بطول", "بمعدل", "بواقع", "بحجم", // A measure with ب, in the construct: بعمق 32 كيلو, بعمق اثنين وثلاثين
  "ب", "بـ", "ل", "لـ", "ك", "كـ", "وب", "وبـ", "ول", "ولـ", "فب", "فل",
  "بال", "بالـ", "لل", "للـ", "وبال", "وبالـ", "ولل", "وللـ",
  "يناير", "فبراير", "مارس", "أبريل", "مايو", "يونيو", "يوليو", "أغسطس", "سبتمبر", "أكتوبر", "نوفمبر",
  "ديسمبر", "شباط", "آذار", "نيسان", "أيار", "حزيران", "تموز", "آب", "أيلول", "الأول", "الثاني",
]);

// Nouns a number after which is in the construct with them, so in the genitive: بعدد 91, بعدد واحد وتسعين
export const CONSTRUCT_NOUNS: ReadonlySet<string> = new Set([
  "عدد", "بعدد", "كل", "ارتفاع", "اجمالي", "إجمالي", "مبلغ", "مجموع", "فوز", "عمق", "طول", "عرض", "وزن",
  "مدة", "لمدة", "بمدة", "سرعة", "بسرعة", "مساحة", "بمساحة", "إعادة", "مقتل", "بمقتل", "أصل",
  "يوم", "يومي", "العمر", "طريق", "بحياة", "بمبلغ", "أرواح", "لعدد", "طيلة", "لفترة",
  "جانب", "تصدير", "وشراء", "بإتلاف", "أفضل", "رقم", "أحداث", "وإصابة",
]);

// Plurals of feminine nouns, which take the feminine form of 3 to 10 (سبع ساعات); a singular ending in ة is one too
export const FEMININE_NOUNS: ReadonlySet<string> = new Set([
  "ساعات", "سنوات", "سنين", "دقائق", "ثوان", "مرات", "حالات", "إصابات", "دول", "سيارات", "طائرات",
  "مدن", "قرى", "نساء", "فتيات", "طالبات", "شركات", "ولايات", "محافظات", "جولات", "مباريات", "ليال",
  "بطائق", "ضحايا", "غرف", "أسر", "أخريات", "دبابات", "جرعات", "مدارس", "قذائف",
  "عائلات", "مواصفات", "عربات", "حملات", "درجات", "رصاصات", "شاحنات", "عمليات",
  "مبادرات", "آليات", "مواجهات", "صفقات", "غارات", "هجمات", "ضربات", "وفيات", "سيدات",
  "سرعات", "حلقات", "لغات", "بنادق",
]);

// Nouns a number counts, in the forms the number takes, from a table two models wrote and agreed on
export const NOUNS: readonly Noun[] = [
  noun("آلية", "آليتان", "آليات", "آلية", true),
  noun("أساس", "أساسان", "أسس", "أساسا"),
  noun("أسبوع", "أسبوعان", "أسابيع", "أسبوعا"),
  noun("أسير", "أسيران", "أسرى", "أسيرا"),
  noun("ألف", "ألفان", "آلاف", "ألفا"),
  noun("أمر", "أمران", "أوامر", "أمرا"),
  noun("أنثى", "أنثيان", "إناث", "أنثى", true),
  noun("إصابة", "إصابتان", "إصابات", "إصابة", true),
  noun("إنش", "إنشان", "إنشات", "إنشا"),
  noun("اختبار", "اختباران", "اختبارات", "اختبارا"),
  noun("اسم", "اسمان", "أسماء", "اسما"),
  noun("امرأة", "امرأتان", "نساء", "امرأة", true),
  noun("بت", "بتان", "بتات", "بتا"),
  noun("برج", "برجان", "أبراج", "برجا"),
  noun("برميل", "برميلان", "براميل", "برميلا"),
  noun("بطولة", "بطولتان", "بطولات", "بطولة", true),
  noun("بلد", "بلدان", "بلاد", "بلدا"),
  noun("بلدة", "بلدتان", "بلدات", "بلدة", true),
  noun("بلدية", "بلديتان", "بلديات", "بلدية", true),
  noun("بليون", "بليونان", "بلايين", "بليونا"),
  noun("بناء", "بناءان", "أبنية", "بناء"),
  noun("بوصة", "بوصتان", "بوصات", "بوصة", true),
  noun("تاريخ", "تاريخان", "تواريخ", "تاريخا"),
  noun("تريليون", "تريليونان", "تريليونات", "تريليونا"),
  noun("تقريب", "تقريبان", "تقريبات", "تقريبا"),
  noun("توقيت", "توقيتان", "توقيتات", "توقيتا"),
  noun("ثانية", "ثانيتان", "ثوان", "ثانية", true),
  noun("جائزة", "جائزتان", "جوائز", "جائزة", true),
  noun("جامعة", "جامعتان", "جامعات", "جامعة", true),
  noun("جثة", "جثتان", "جثث", "جثة", true),
  noun("جرام", "جرامان", "جرامات", "جراما"),
  noun("جريح", "جريحان", "جرحى", "جريحا"),
  noun("جريمة", "جريمتان", "جرائم", "جريمة", true),
  noun("جزء", "جزءان", "أجزاء", "جزءا"),
  noun("جمعية", "جمعيتان", "جمعيات", "جمعية", true),
  noun("جندي", "جنديان", "جنود", "جنديا"),
  noun("جنيه", "جنيهان", "جنيهات", "جنيها"),
  noun("جهاز", "جهازان", "أجهزة", "جهازا"),
  noun("حادث", "حادثان", "حوادث", "حادثا"),
  noun("حالة", "حالتان", "حالات", "حالة", true),
  noun("حريق", "حريقان", "حرائق", "حريقا"),
  noun("حصان", "حصانان", "أحصنة", "حصانا"),
  noun("حلقة", "حلقتان", "حلقات", "حلقة", true),
  noun("حين", "حينان", "أحيان", "حينا"),
  noun("خرق", "خرقان", "خروق", "خرقا"),
  noun("دائرة", "دائرتان", "دوائر", "دائرة", true),
  noun("دبابة", "دبابتان", "دبابات", "دبابة", true),
  noun("دراسة", "دراستان", "دراسات", "دراسة", true),
  noun("درجة", "درجتان", "درجات", "درجة", true),
  noun("درهم", "درهمان", "دراهم", "درهما"),
  noun("دقيقة", "دقيقتان", "دقائق", "دقيقة", true),
  noun("دولار", "دولاران", "دولارات", "دولارا"),
  noun("دولة", "دولتان", "دول", "دولة", true),
  noun("دونم", "دونمان", "دونمات", "دونما"),
  noun("دينار", "ديناران", "دنانير", "دينارا"),
  noun("ذكر", "ذكران", "ذكور", "ذكرا"),
  noun("رئيس", "رئيسان", "رؤساء", "رئيسا"),
  noun("راكب", "راكبان", "راكبين", "راكبا"),
  noun("رجل", "رجلان", "رجال", "رجلا"),
  noun("رحلة", "رحلتان", "رحلات", "رحلة", true),
  noun("رطل", "رطلان", "أرطال", "رطلا"),
  noun("رياضي", "رياضيان", "رياضيين", "رياضيا"),
  noun("ريال", "ريالان", "ريالات", "ريالا"),
  noun("ساعة", "ساعتان", "ساعات", "ساعة", true),
  noun("سجل", "سجلان", "سجلات", "سجلا"),
  noun("سجين", "سجينان", "سجناء", "سجينا"),
  noun("سرير", "سريران", "أسرة", "سريرا"),
  noun("سفينة", "سفينتان", "سفن", "سفينة", true),
  noun("سنة", "سنتان", "سنوات", "سنة", true),
  noun("سنتيمتر", "سنتيمتران", "سنتيمترات", "سنتيمترا"),
  noun("سيارة", "سيارتان", "سيارات", "سيارة", true),
  noun("شاحنة", "شاحنتان", "شاحنات", "شاحنة", true),
  noun("شارع", "شارعان", "شوارع", "شارعا"),
  noun("شجرة", "شجرتان", "أشجار", "شجرة", true),
  noun("شخص", "شخصان", "أشخاص", "شخصا"),
  noun("شخصية", "شخصيتان", "شخصيات", "شخصية", true),
  noun("شركة", "شركتان", "شركات", "شركة", true),
  noun("شكل", "شكلان", "أشكال", "شكلا"),
  noun("شهر", "شهران", "أشهر", "شهرا"),
  noun("شهيد", "شهيدان", "شهداء", "شهيدا"),
  noun("شيكل", "شيكلان", "شواكل", "شيكلا"),
  noun("صاروخ", "صاروخان", "صواريخ", "صاروخا"),
  noun("صباح", "صباحان", "أصباح", "صباحا"),
  noun("صفحة", "صفحتان", "صفحات", "صفحة", true),
  noun("صوت", "صوتان", "أصوات", "صوتا"),
  noun("صورة", "صورتان", "صور", "صورة", true),
  noun("ضحية", "ضحيتان", "ضحايا", "ضحية", true),
  noun("ضعف", "ضعفان", "أضعاف", "ضعفا"),
  noun("طائرة", "طائرتان", "طائرات", "طائرة", true),
  noun("طالب", "طالبان", "طلاب", "طالبا"),
  noun("طالبة", "طالبتان", "طالبات", "طالبة", true),
  noun("طفل", "طفلان", "أطفال", "طفلا"),
  noun("طلب", "طلبان", "طلبات", "طلبا"),
  noun("طلقة", "طلقتان", "طلقات", "طلقة", true),
  noun("طن", "طنان", "أطنان", "طنا"),
  noun("ظهر", "ظهران", "أظهار", "ظهرا"),
  noun("عام", "عامان", "أعوام", "عاما"),
  noun("عامل", "عاملان", "عمال", "عاملا"),
  noun("عربة", "عربتان", "عربات", "عربة", true),
  noun("عسكري", "عسكريان", "عسكريين", "عسكريا"),
  noun("عضو", "عضوان", "أعضاء", "عضوا"),
  noun("عقد", "عقدان", "عقود", "عقدا"),
  noun("عقدة", "عقدتان", "عقد", "عقدة", true),
  noun("عمل", "عملان", "أعمال", "عملا"),
  noun("عملية", "عمليتان", "عمليات", "عملية", true),
  noun("عنصر", "عنصران", "عناصر", "عنصرا"),
  noun("عنوان", "عنوانان", "عناوين", "عنوانا"),
  noun("عين", "عينان", "عيون", "عينا", true),
  noun("عينة", "عينتان", "عينات", "عينة", true),
  noun("غارة", "غارتان", "غارات", "غارة", true),
  noun("غاية", "غايتان", "غايات", "غاية", true),
  noun("غرام", "غرامان", "غرامات", "غراما"),
  noun("غرفة", "غرفتان", "غرف", "غرفة", true),
  noun("فحص", "فحصان", "فحوص", "فحصا"),
  noun("فدان", "فدانان", "أفدنة", "فدانا"),
  noun("فرد", "فردان", "أفراد", "فردا"),
  noun("فرصة", "فرصتان", "فرص", "فرصة", true),
  noun("فرع", "فرعان", "فروع", "فرعا"),
  noun("فرقة", "فرقتان", "فرق", "فرقة", true),
  noun("فريق", "فريقان", "فرق", "فريقا"),
  noun("فلس", "فلسان", "فلوس", "فلسا"),
  noun("فلسطيني", "فلسطينيان", "فلسطينيين", "فلسطينيا"),
  noun("فيلم", "فيلمان", "أفلام", "فيلما"),
  noun("قتيل", "قتيلان", "قتلى", "قتيلا"),
  noun("قذيفة", "قذيفتان", "قذائف", "قذيفة", true),
  noun("قرص", "قرصان", "أقراص", "قرصا"),
  noun("قرية", "قريتان", "قرى", "قرية", true),
  noun("قضية", "قضيتان", "قضايا", "قضية", true),
  noun("قطعة", "قطعتان", "قطع", "قطعة", true),
  noun("كتاب", "كتابان", "كتب", "كتابا"),
  noun("كلفن", "كلفنان", "كلفنات", "كلفنا"),
  noun("كلمة", "كلمتان", "كلمات", "كلمة", true),
  noun("كيلوجرام", "كيلوجرامان", "كيلوجرامات", "كيلوجراما"),
  noun("كيلوغرام", "كيلوغرامان", "كيلوغرامات", "كيلوغراما"),
  noun("كيلومتر", "كيلومتران", "كيلومترات", "كيلومترا"),
  noun("لاجئ", "لاجئان", "لاجئين", "لاجئا"),
  noun("لاعب", "لاعبان", "لاعبين", "لاعبا"),
  noun("لتر", "لتران", "لترات", "لترا"),
  noun("لغة", "لغتان", "لغات", "لغة", true),
  noun("لوحة", "لوحتان", "لوحات", "لوحة", true),
  noun("ليرة", "ليرتان", "ليرات", "ليرة", true),
  noun("مؤسسة", "مؤسستان", "مؤسسات", "مؤسسة", true),
  noun("مادة", "مادتان", "مواد", "مادة", true),
  noun("ماش", "ماشيان", "مشاة", "ماشيا"),
  noun("مباراة", "مباراتان", "مباريات", "مباراة", true),
  noun("مبنى", "مبنيان", "مبان", "مبنى"),
  noun("متر", "متران", "أمتار", "مترا"),
  noun("متسابق", "متسابقان", "متسابقين", "متسابقا"),
  noun("متظاهر", "متظاهران", "متظاهرين", "متظاهرا"),
  noun("متفرج", "متفرجان", "متفرجين", "متفرجا"),
  noun("متهم", "متهمان", "متهمين", "متهما"),
  noun("مجموعة", "مجموعتان", "مجموعات", "مجموعة", true),
  noun("محافظة", "محافظتان", "محافظات", "محافظة", true),
  noun("محطة", "محطتان", "محطات", "محطة", true),
  noun("محل", "محلان", "محلات", "محلا"),
  noun("مخالفة", "مخالفتان", "مخالفات", "مخالفة", true),
  noun("مدة", "مدتان", "مدد", "مدة", true),
  noun("مدرسة", "مدرستان", "مدارس", "مدرسة", true),
  noun("مدني", "مدنيان", "مدنيين", "مدنيا"),
  noun("مدينة", "مدينتان", "مدن", "مدينة", true),
  noun("مراجعة", "مراجعتان", "مراجعات", "مراجعة", true),
  noun("مرة", "مرتان", "مرات", "مرة", true),
  noun("مرشح", "مرشحان", "مرشحين", "مرشحا"),
  noun("مركبة", "مركبتان", "مركبات", "مركبة", true),
  noun("مركز", "مركزان", "مراكز", "مركزا"),
  noun("مريض", "مريضان", "مرضى", "مريضا"),
  noun("مستشفى", "مستشفيان", "مستشفيات", "مستشفى"),
  noun("مسكن", "مسكنان", "مساكن", "مسكنا"),
  noun("مشروع", "مشروعان", "مشاريع", "مشروعا"),
  noun("مصاب", "مصابان", "مصابين", "مصابا"),
  noun("معتقل", "معتقلان", "معتقلين", "معتقلا"),
  noun("مقاتل", "مقاتلان", "مقاتلين", "مقاتلا"),
  noun("مقارنة", "مقارنتان", "مقارنات", "مقارنة", true),
  noun("مقاطعة", "مقاطعتان", "مقاطعات", "مقاطعة", true),
  noun("مقعد", "مقعدان", "مقاعد", "مقعدا"),
  noun("مليار", "ملياران", "مليارات", "مليارا"),
  noun("مليمتر", "مليمتران", "مليمترات", "مليمترا"),
  noun("مليون", "مليونان", "ملايين", "مليونا"),
  noun("منتخب", "منتخبان", "منتخبات", "منتخبا"),
  noun("منزل", "منزلان", "منازل", "منزلا"),
  noun("منشأة", "منشأتان", "منشآت", "منشأة", true),
  noun("منصب", "منصبان", "مناصب", "منصبا"),
  noun("منطقة", "منطقتان", "مناطق", "منطقة", true),
  noun("منظمة", "منظمتان", "منظمات", "منظمة", true),
  noun("مهاجر", "مهاجران", "مهاجرين", "مهاجرا"),
  noun("مواطن", "مواطنان", "مواطنين", "مواطنا"),
  noun("موسم", "موسمان", "مواسم", "موسما"),
  noun("موظف", "موظفان", "موظفين", "موظفا"),
  noun("موقع", "موقعان", "مواقع", "موقعا"),
  noun("ميدالية", "ميداليتان", "ميداليات", "ميدالية", true),
  noun("ميغاواط", "ميغاواطان", "ميغاواطات", "ميغاواطا"),
  noun("ميل", "ميلان", "أميال", "ميلا"),
  noun("ميلاد", "ميلادان", "مواليد", "ميلادا"),
  noun("نائب", "نائبان", "نواب", "نائبا"),
  noun("ناخب", "ناخبان", "ناخبين", "ناخبا"),
  noun("نانومتر", "نانومتران", "نانومترات", "نانومترا"),
  noun("نتيجة", "نتيجتان", "نتائج", "نتيجة", true),
  noun("نجم", "نجمان", "نجوم", "نجما"),
  noun("نزال", "نزالان", "نزالات", "نزالا"),
  noun("نسبة", "نسبتان", "نسب", "نسبة", true),
  noun("نسخة", "نسختان", "نسخ", "نسخة", true),
  noun("نسمة", "نسمتان", "نسمات", "نسمة", true),
  noun("نصف", "نصفان", "أنصاف", "نصفا"),
  noun("نقطة", "نقطتان", "نقاط", "نقطة", true),
  noun("هجرة", "هجرتان", "هجرات", "هجرة", true),
  noun("هدف", "هدفان", "أهداف", "هدفا"),
  noun("هكتار", "هكتاران", "هكتارات", "هكتارا"),
  noun("وثيقة", "وثيقتان", "وثائق", "وثيقة", true),
  noun("ورقة", "ورقتان", "أوراق", "ورقة", true),
  noun("وزير", "وزيران", "وزراء", "وزيرا"),
  noun("وظيفة", "وظيفتان", "وظائف", "وظيفة", true),
  noun("وفاة", "وفاتان", "وفيات", "وفاة", true),
  noun("ولاية", "ولايتان", "ولايات", "ولاية", true),
  noun("يورو", "يوروان", "يوروهات", "يورو"),
  noun("يوم", "يومان", "أيام", "يوما"),
];

// Forms of the nouns above which more often spell another word: أسرة (families, not beds), فرق (teams or units)
export const AMBIGUOUS_NOUNS: ReadonlySet<string> = new Set(["أسرة", "فرق"]);

// The gender of each form of the nouns above, also the dual after a preposition; a singular before any other form
// (عقد, a decade, not the knots of عقدة)
export const NOUN_GENDERS: ReadonlyMap<string, boolean> = (() => {
  const genders = new Map<string, boolean>();
  const add = (form: string, feminine: boolean) => genders.has(form) || genders.set(form, feminine);
  for (const noun of NOUNS) {
    add(noun.one, noun.feminine);
  }
  for (const noun of NOUNS) {
    for (const form of [noun.two, noun.two.slice(0, -2) + "ين", noun.few, noun.many]) {
      add(form, noun.feminine);
    }
  }
  for (const form of AMBIGUOUS_NOUNS) {
    genders.delete(form);
  }
  return genders;
})();

// Words after a number which aren't the noun it counts: 13 ألفا من, 13 ألفا فقط
export const PARTICLES: ReadonlySet<string> = new Set([
  "من", "في", "إلى", "الى", "على", "عن", "مع", "حتى", "منذ", "خلال", "بين", "أو", "ثم", "قد", "لا",
  "ما", "كما", "فقط", "تقريبا", "نحو", "حوالي", "عند", "لدى", "إلا", "أن", "إن", "هي", "هو", "سنويا",
  "يوميا", "شهريا", "أي", "بعد", "قبل",
]);

// Words before a year, which no noun after it counts: عام 2000 قتل
export const YEAR_WORDS: ReadonlySet<string> = new Set([
  "عام", "العام", "لعام", "بعام", "سنة", "السنة", "لسنة", "عامي", "منذ",
]);

// The genitive of the words of a number and its noun which have one: اثنان -> اثنين, عشرون -> عشرين
export const GENITIVES: ReadonlyMap<string, string> = new Map([
  ["اثنا", "اثني"],     ["اثنتا", "اثنتي"],   ["مئتا", "مئتي"],   ["عشرون", "عشرين"],
  ["ثلاثون", "ثلاثين"], ["أربعون", "أربعين"], ["خمسون", "خمسين"],   ["ستون", "ستين"],
  ["سبعون", "سبعين"],   ["ثمانون", "ثمانين"], ["تسعون", "تسعين"],
]);

// Words of about, which a range after reads without من: بنحو 30-40
export const ABOUT_WORDS: ReadonlySet<string> = new Set([
  "نحو", "بنحو", "لنحو", "حوالي", "حوالى", "بحوالي", "قرابة", "بقرابة", "معدل", "بمعدل",
]);

// Words a range after reads without من, as the words lead to it already: عام 1940-1941, في 1944-1945, فترة (2008 - 2014)
export const RANGE_WORDS: ReadonlySet<string> = new Set(["عام", "في", "فترة", "الفترة"]);

// Words of a range between years: بين 2012-2016, بين ألفين واثني عشر وألفين وستة عشر
export const BETWEEN_WORDS: ReadonlySet<string> = new Set(["بين", "عامي", "سنتي"]);

// Starts of words of sport, which make a range of goals a score: فاز 2-1
export const SPORT_WORDS = [
  "مبارا", "المبارا", "فوز", "الفوز", "بالفوز", "فاز", "تعادل", "التعادل", "هدف", "أهداف", "الأهداف",
  "الدوري", "دوري", "كأس", "منتخب", "المنتخب", "نادي", "النادي", "خسر", "هزيم", "الهزيم", "شوط",
  "الشوط", "نتيجة", "بنتيجة", "تغلب", "ملعب", "الملعب", "مونديال", "المونديال", "لاعب", "اللاعب",
  "اللقاء", "ملاعب", "بطولة", "البطولة",
];

// Words a phone number follows, which reads digit by digit: فاكس 5661894
export const PHONE_WORDS: ReadonlySet<string> = new Set([
  "هاتف", "الهاتف", "فاكس", "الفاكس", "خلوي", "جوال", "الجوال", "موبايل", "تلفون", "تليفون",
]);

// 02-6260042, 0599-111984: an area code with a leading zero, then the number
export const PHONE_FORMATS = [phoneFormat({ groups: [[2, 4], [6, 8]], separators: "-", leadingZero: true })];

// What an amount is counted by after a slash: 80 كم/ساعة
export const PER: Readonly<Record<string, string>> = {
  "ساعة": "في الساعة", "سا": "في الساعة", "كغ": "لكل كيلوغرام", "كلغ": "لكل كيلوغرام",
  "s": "في الثانية", "ث": "في الثانية", "g": "لكل غرام", "kg": "لكل كيلوغرام",
  "الساعة": "في الساعة", "دقيقة": "في الدقيقة", "لتر": "لكل لتر", "ml": "لكل مليلتر",
  "m2": "لكل متر مربع", "m²": "لكل متر مربع", "كم2": "لكل كيلومتر مربع", "كم²": "لكل كيلومتر مربع",
};

// 15/5/2024, 15-05-2024, 15.5.2024: with its year, and its era after it (6/1/2008م, 20/7/1400 هـ)
export const DATE_FORMAT = dateFormat({ separators: "/-.", boundaries: ".,/-", shortYear: false, suffixes: ["م", "مـ", "هـ", "ه"] });

export const NOTATION = notation({
  groupSeparators: ".,،", decimalSeparators: ".,،", timeSeparators: ":.", currencies: keysOf(CURRENCIES),
  scales: keysOf(SCALES), units: [...keysOf(UNITS), "هـ", "ه", "ق.", "ق.م"], fractions: true, per: PER,
  wholeSeconds: false,
  codeCues: ["رقم"],
  durationCues: ["استمر", "استغرق", "مدة", "مدته"],
  durationPhrases: ["استمرت ال", "استمر ال", "استغرق ال", "استغرقت ال", "مدة ال"],
  minuteWords: ["دقيقة", "دقائق"],
  versions: new Set(["الإصدار", "إصدار", "النسخة", "نسخة"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4.5/5
export const JOINERS: Joiners = {
  point: "نقطة", dot: "نقطة", range: " إلى ", by: "في", score: " مقابل ", minus: "سالب",
  plus: "زائد", fraction: " و", half: " ونصف", rating: "من",
};

// Between two letters or variables: A > B, س < ص
function betweenLetters(context: Context): boolean {
  const before = context.before();
  const after = context.after();
  return before !== "" && after !== "" && isAlpha([...before].at(-1)) && isAlpha([...after][0]);
}

// Between a Hijri year and the Gregorian one: 1405هـ/1985م, هجري الموافق ألف
function afterHijriYear(context: Context): boolean {
  const before = context.before();
  return isDigit([...before][0]) && (before.endsWith("هـ") || before.endsWith("ه")) && beforeNumber(context);
}

// The same with a dash written onto the Gregorian year: 1421هـ -2001م; but not 1412هـ - 1992م, which its readers keep
function beforeHijriDashYear(context: Context): boolean {
  return afterHijriYear(context) && isDigit(context.tail()[0]);
}

export const SYMBOLS: Readings = {
  "§§": ["الفقرات"], "§": ["الفقرة"],
  "&": ["و"],          "€": ["يورو"],      "$": ["دولار"],     "£": ["جنيه إسترليني"],
  "+": ["زائد"],       "=": ["يساوي"],     "@": ["آت"],        "%": ["في المائة"],
  "°": ["درجة"],       "×": ["ضرب"], "÷": ["مقسوما على"],       "±": ["زائد أو ناقص"],
  "^": ["أس"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "أقل من", when: beforeValue }, { words: "أصغر من", when: betweenLetters }],
  ">": [{ words: "أكبر من", when: beforeValue }, { words: "أكبر من", when: betweenLetters }],
  "≤": [{ words: "أصغر من أو يساوي", when: beforeValue }],
  "≥": [{ words: "أكبر من أو يساوي", when: beforeValue }],
  "~": [{ words: "حوالي", when: beforeValue }],
  "≈": [{ words: "حوالي", when: beforeValue }],
  "/": [{ words: "الموافق", when: afterHijriYear }],
  "-": [{ words: "الموافق", when: beforeHijriDashYear }],
};

// A year right before, of three digits or more, not the minutes ق. also shortens: 4500 ق., 8500-4500 ق.
function afterYear(context: Context): boolean {
  const before = [...context.before()];
  let start = before.length;
  while (start > 0 && isDigit(before[start - 1])) {
    start--;
  }
  return before.length - start >= 3 && (start === 0 || before[start - 1] === "-" || before[start - 1] === "–");
}

// Before a name, not after a number (10 د., minutes): د.سليمان, د. مي
function beforeNameWord(context: Context): boolean {
  const after = context.after();
  return after !== "" && isAlpha([...after][0]) && !isDigit(context.before().slice(-1));
}

// The same after a verb in the feminine past: وتطرقت د.جادو, الدكتورة
function afterFeminineVerb(context: Context): boolean {
  return beforeNameWord(context) && context.before().endsWith("ت");
}

// After a degree: 30 درجة م, درجة مئوية
function afterDegree(context: Context): boolean {
  return context.before() === "درجة" || context.before() === "درجات";
}

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "رقم", when: beforeNumber }],
    "No.": [{ words: "رقم", when: beforeNumber }],
    "م": [{ words: "مئوية", when: afterDegree }],
    // After a year, the era is the terms' to read, not the numbers' (which would take ق. and leave م)
    "ق.م": [{ words: "قبل الميلاد", when: afterDigit }, "قبل الميلاد"],
    "ق. م": [{ words: "قبل الميلاد", when: afterDigit }, "قبل الميلاد"],
    "ق.": [{ words: "قبل الميلاد", when: afterYear }],
    "ص.ب": ["صندوق بريد"],
    "د.": [
      { words: "الدكتورة", when: afterFeminineVerb },
      { words: "الدكتور", when: beforeNameWord },
    ],
    // A page: ص172, ص. 122
    "ص": [{ words: "صفحة", when: beforeNumber }],
    "ص.": [{ words: "صفحة", when: beforeNumber }],
    // A page of a Latin citation: Walker, p. 185; pp. 1309-1325
    "p.": [{ words: "صفحة", when: beforeNumber }],
    "pp.": [{ words: "صفحات", when: beforeNumber }],
    "pp": [{ words: "صفحات", when: beforeNumber }],
    // An edition, which the number after ranks: ط1, الطبعة الأولى
    "ط": [{ words: "الطبعة", when: beforeNumber }],
    // A volume, ranked the same: ج1, الجزء الأول
    "ج": [{ words: "الجزء", when: beforeNumber }],
  },
  web: { dot: "نقطة", at: "آت", slash: "شرطة مائلة", hyphen: "شرطة", underscore: "شرطة سفلية", backslash: "شرطة مائلة عكسية", colon: "نقطتان", tilde: "تيلدا",
    digits: ["صفر", "واحد", "اثنان", "ثلاثة", "أربعة", "خمسة", "ستة", "سبعة", "ثمانية", "تسعة"],
  },
};
