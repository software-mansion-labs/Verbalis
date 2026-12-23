import { dateFormat, keysOf, notation, phoneFormat, suffixFormat } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import { type Context, lastWords } from "../../text/context.ts";
import { afterAny, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Condition, type Reading, type Readings, afterNote } from "../../text/readings.ts";
import type { Keys } from "../../text/scan.ts";
import { contains, size, str, toLower } from "../../text/strings.ts";
import { isAlpha, isDigit, isLower, isUpper, isWord } from "../../text/unicode.ts";
import { Case, Gender, type Joiners } from "../grammar.ts";

// A noun's forms after a number, singular then plural, each in the order of Case, its gender, and whether it names
// a living being (which takes jedného and dvoch in the accusative, dvaja in the nominative: dvaja hráči)
export interface Noun {
  readonly singular: readonly string[];
  readonly plural: readonly string[];
  readonly gender: Gender;
  readonly animate?: boolean;
}

// A noun from its twelve forms, separated by spaces.
export function noun(forms: string, gender: Gender, animate = false): Noun {
  const parts = forms.split(" ");
  return { singular: parts.slice(0, 6), plural: parts.slice(6, 12), gender, animate };
}

// A hard feminine noun from its stem and its genitive plural: tretina, tretine, tretín
function feminine(s: string, genitive: string): Noun {
  return {
    singular: [`${s}a`, `${s}y`, `${s}e`, `${s}u`, `${s}ou`, `${s}e`],
    plural: [`${s}y`, genitive, `${s}ám`, `${s}y`, `${s}ami`, `${s}ách`],
    gender: Gender.FEMININE,
  };
}

// A noun with a prefix on every form: kilometer from meter
function prefixed(prefix: string, base: Noun): Noun {
  return {
    singular: base.singular.map((form) => prefix + form),
    plural: base.plural.map((form) => prefix + form),
    gender: base.gender,
  };
}

// A noun followed by words that don't inflect: stupeň Celzia, kilometer za hodinu
function followed(base: Noun, words: string): Noun {
  return {
    singular: base.singular.map((form) => `${form} ${words}`),
    plural: base.plural.map((form) => `${form} ${words}`),
    gender: base.gender,
  };
}

// A noun with an adjective before it, from the adjective's twelve forms: štvorcový meter, štvorcových metrov; or after
// it: kilometer štvorcový
function qualified(base: Noun, adjective: string, after = false): Noun {
  const forms = noun(adjective, base.gender);
  const pair = (a: string, n: string) => (after ? `${n} ${a}` : `${a} ${n}`);
  return {
    singular: base.singular.map((form, c) => pair(forms.singular[c], form)),
    plural: base.plural.map((form, c) => pair(forms.plural[c], form)),
    gender: base.gender,
  };
}

// --- Number words ---

export const ZERO = ["nula", "nuly", "nule", "nulu", "nulou", "nule"] as const;

// "1" by gender (masculine, feminine, neuter), each in the order of Case
export const ONE = [
  ["jeden", "jedného", "jednému", "jeden", "jedným", "jednom"],
  ["jedna", "jednej", "jednej", "jednu", "jednou", "jednej"],
  ["jedno", "jedného", "jednému", "jedno", "jedným", "jednom"],
] as const;

// 2, 3 and 4 in the order of Case (2 in the nominative and accusative is masculine: dve otherwise)
export const FEW = [
  ["dva", "dvoch", "dvom", "dva", "dvoma", "dvoch"],
  ["tri", "troch", "trom", "tri", "troma", "troch"],
  ["štyri", "štyroch", "štyrom", "štyri", "štyrmi", "štyroch"],
] as const;

// 2, 3 and 4 counting men or other living beings, in the nominative: dvaja hráči, traja ľudia
export const ANIMATE = ["dvaja", "traja", "štyria"] as const;

// From 5 to 19 and the tens: the nominative and accusative, the genitive and locative, the dative, the instrumental
export const ONES = [
  ["", "", "", ""], ["", "", "", ""], ["", "", "", ""], ["", "", "", ""], ["", "", "", ""],
  ["päť", "piatich", "piatim", "piatimi"],
  ["šesť", "šiestich", "šiestim", "šiestimi"],
  ["sedem", "siedmich", "siedmim", "siedmimi"],
  ["osem", "ôsmich", "ôsmim", "ôsmimi"],
  ["deväť", "deviatich", "deviatim", "deviatimi"],
  ["desať", "desiatich", "desiatim", "desiatimi"],
  ["jedenásť", "jedenástich", "jedenástim", "jedenástimi"],
  ["dvanásť", "dvanástich", "dvanástim", "dvanástimi"],
  ["trinásť", "trinástich", "trinástim", "trinástimi"],
  ["štrnásť", "štrnástich", "štrnástim", "štrnástimi"],
  ["pätnásť", "pätnástich", "pätnástim", "pätnástimi"],
  ["šestnásť", "šestnástich", "šestnástim", "šestnástimi"],
  ["sedemnásť", "sedemnástich", "sedemnástim", "sedemnástimi"],
  ["osemnásť", "osemnástich", "osemnástim", "osemnástimi"],
  ["devätnásť", "devätnástich", "devätnástim", "devätnástimi"],
] as const;

export const TENS = [
  ["", "", "", ""], ["", "", "", ""],
  ["dvadsať", "dvadsiatich", "dvadsiatim", "dvadsiatimi"],
  ["tridsať", "tridsiatich", "tridsiatim", "tridsiatimi"],
  ["štyridsať", "štyridsiatich", "štyridsiatim", "štyridsiatimi"],
  ["päťdesiat", "päťdesiatich", "päťdesiatim", "päťdesiatimi"],
  ["šesťdesiat", "šesťdesiatich", "šesťdesiatim", "šesťdesiatimi"],
  ["sedemdesiat", "sedemdesiatich", "sedemdesiatim", "sedemdesiatimi"],
  ["osemdesiat", "osemdesiatich", "osemdesiatim", "osemdesiatimi"],
  ["deväťdesiat", "deväťdesiatich", "deväťdesiatim", "deväťdesiatimi"],
] as const;

// 1 to 9 inside a written compound: dvadsaťjeden, dvadsaťdva
export const COMPOUND_ONES = ["", "jeden", "dva", "tri", "štyri", "päť", "šesť", "sedem", "osem", "deväť"] as const;

// The hundreds, which don't decline: do dvesto eur
export const HUNDREDS = [
  "", "sto", "dvesto", "tristo", "štyristo", "päťsto", "šesťsto", "sedemsto", "osemsto", "deväťsto",
] as const;

// tisíc as a noun, after a written scale: 5 tis. eur, 1,5 tis. (jedna celá päť tisíca)
const THOUSAND = noun("tisíc tisíca tisícu tisíc tisícom tisíci tisíce tisícov tisícom tisíce tisícmi tisícoch", Gender.MASCULINE);
export const MILLION = noun("milión milióna miliónu milión miliónom milióne milióny miliónov miliónom milióny miliónmi miliónoch", Gender.MASCULINE);
export const BILLION = feminine("miliard", "miliárd");
export const TRILLION = noun("bilión bilióna biliónu bilión biliónom bilióne bilióny biliónov biliónom bilióny biliónmi biliónoch", Gender.MASCULINE);

// Ordinals in the masculine nominative; the last letter gives the endings (ý, y after a long syllable, í, i)
export const ORDINAL_ONES = [
  "nultý",      "prvý",       "druhý",      "tretí",       "štvrtý",     "piaty",      "šiesty",
  "siedmy",     "ôsmy",       "deviaty",    "desiaty",     "jedenásty",  "dvanásty",   "trinásty",
  "štrnásty",   "pätnásty",   "šestnásty",  "sedemnásty",  "osemnásty",  "devätnásty",
] as const;

export const ORDINAL_TENS = [
  "", "", "dvadsiaty", "tridsiaty", "štyridsiaty", "päťdesiaty", "šesťdesiaty", "sedemdesiaty",
  "osemdesiaty", "deväťdesiaty",
] as const;

export const ORDINAL_HUNDREDS = [
  "", "stý", "dvojstý", "trojstý", "štvorstý", "päťstý", "šesťstý", "sedemstý", "osemstý", "deväťstý",
] as const;

// Adjective endings by the last letter of the ordinal (ý, y, í, i): masculine, feminine, neuter, and plural, each in
// the order of Case
export const ORDINAL_ENDINGS = [
  [["ý", "ého", "ému", "ý", "ým", "om"],
   ["á", "ej", "ej", "ú", "ou", "ej"],
   ["é", "ého", "ému", "é", "ým", "om"],
   ["é", "ých", "ým", "é", "ými", "ých"]],
  [["y", "eho", "emu", "y", "ym", "om"],
   ["a", "ej", "ej", "u", "ou", "ej"],
   ["e", "eho", "emu", "e", "ym", "om"],
   ["e", "ych", "ym", "e", "ymi", "ych"]],
  [["í", "ieho", "iemu", "í", "ím", "om"],
   ["ia", "ej", "ej", "iu", "ou", "ej"],
   ["ie", "ieho", "iemu", "ie", "ím", "om"],
   ["ie", "ích", "ím", "ie", "ími", "ích"]],
  [["i", "eho", "emu", "i", "im", "om"],
   ["a", "ej", "ej", "u", "ou", "ej"],
   ["e", "eho", "emu", "e", "im", "om"],
   ["e", "ich", "im", "e", "imi", "ich"]],
] as const;

// The forms of 1 to 4 inside a compound word: jednoročný, dvojročný, trojčlenný, štvorhra
export const COMBINING = ["", "jedno", "dvoj", "troj", "štvor"] as const;

export const DIGITS = ["nula", "jeden", "dva", "tri", "štyri", "päť", "šesť", "sedem", "osem", "deväť"] as const;

// Denominators of fractions (jedna tretina, dve tretiny, päť tretín)
const NONE = noun("", Gender.MASCULINE);
export const DENOMINATORS: readonly Noun[] = [
  NONE, NONE,
  noun("polovica polovice polovici polovicu polovicou polovici polovice polovíc poloviciam polovice polovicami poloviciach", Gender.FEMININE),
  feminine("tretin", "tretín"), feminine("štvrtin", "štvrtín"), feminine("pätin", "pätín"),
  feminine("šestin", "šestín"), feminine("sedmin", "sedmín"), feminine("osmin", "osmín"),
  feminine("devätin", "devätín"), feminine("desatin", "desatín"),
];

// Months in the order of Case: január, januára, januáru, január, januárom, januári
export const MONTHS = [
  ["január", "januára", "januáru", "január", "januárom", "januári"],
  ["február", "februára", "februáru", "február", "februárom", "februári"],
  ["marec", "marca", "marcu", "marec", "marcom", "marci"],
  ["apríl", "apríla", "aprílu", "apríl", "aprílom", "apríli"],
  ["máj", "mája", "máju", "máj", "májom", "máji"],
  ["jún", "júna", "júnu", "jún", "júnom", "júni"],
  ["júl", "júla", "júlu", "júl", "júlom", "júli"],
  ["august", "augusta", "augustu", "august", "augustom", "auguste"],
  ["september", "septembra", "septembru", "september", "septembrom", "septembri"],
  ["október", "októbra", "októbru", "október", "októbrom", "októbri"],
  ["november", "novembra", "novembru", "november", "novembrom", "novembri"],
  ["december", "decembra", "decembru", "december", "decembrom", "decembri"],
] as const;

// --- Nouns counted by numbers ---

const KORUNA = feminine("korun", "korún");
const HALIER = noun("halier haliera halieru halier halierom halieri haliere halierov halierom haliere haliermi halieroch", Gender.MASCULINE);
const EURO = noun("euro eura euru euro eurom eure eurá eur eurám eurá eurami eurách", Gender.NEUTER);
const DOLLAR = noun("dolár dolára doláru dolár dolárom dolári doláre dolárov dolárom doláre dolármi dolároch", Gender.MASCULINE);
const CENT = noun("cent centu centu cent centom cente centy centov centom centy centmi centoch", Gender.MASCULINE);
const POUND = feminine("libr", "libier");
const FRANK = noun("frank franku franku frank frankom franku franky frankov frankom franky frankami frankoch", Gender.MASCULINE);
const YEN = noun("jen jenu jenu jen jenom jene jeny jenov jenom jeny jenmi jenoch", Gender.MASCULINE);
const FORINT = noun("forint forintu forintu forint forintom forinte forinty forintov forintom forinty forintmi forintoch", Gender.MASCULINE);
export const PERCENT = noun("percento percenta percentu percento percentom percente percentá percent percentám percentá percentami percentách", Gender.NEUTER);
export const HOUR = feminine("hodin", "hodín");
export const MINUTE = noun("minúta minúty minúte minútu minútou minúte minúty minút minútam minúty minútami minútach", Gender.FEMININE);
export const SECOND = feminine("sekund", "sekúnd");
const DEGREE = noun("stupeň stupňa stupňu stupeň stupňom stupni stupne stupňov stupňom stupne stupňami stupňoch", Gender.MASCULINE);
const METER = noun("meter metra metru meter metrom metri metre metrov metrom metre metrami metroch", Gender.MASCULINE);
const GRAM = noun("gram gramu gramu gram gramom grame gramy gramov gramom gramy gramami gramoch", Gender.MASCULINE);
const LITER = noun("liter litra litru liter litrom litri litre litrov litrom litre litrami litroch", Gender.MASCULINE);
const WATT = noun("watt wattu wattu watt wattom watte watty wattov wattom watty wattmi wattoch", Gender.MASCULINE);
const WATT_HOUR = feminine("watthodin", "watthodín");
const VOLT = noun("volt voltu voltu volt voltom volte volty voltov voltom volty voltmi voltoch", Gender.MASCULINE);
const BIT = noun("bit bitu bitu bit bitom bite bity bitov bitom bity bitmi bitoch", Gender.MASCULINE);
const JOULE = noun("joule joulu joulu joule joulom joule jouly joulov joulom jouly joulmi jouloch", Gender.MASCULINE);
const BYTE = noun("bajt bajtu bajtu bajt bajtom bajte bajty bajtov bajtom bajty bajtmi bajtoch", Gender.MASCULINE);

const SQUARE = "štvorcový štvorcového štvorcovému štvorcový štvorcovým štvorcovom štvorcové štvorcových štvorcovým štvorcové štvorcovými štvorcových";
const CUBIC = "kubický kubického kubickému kubický kubickým kubickom kubické kubických kubickým kubické kubickými kubických";

export const CURRENCIES: Readonly<Record<string, Noun>> = {
  "¢": CENT,
  "€": EURO, "EUR": EURO, "$": DOLLAR, "USD": DOLLAR, "Kč": KORUNA, "CZK": KORUNA,
  "£": POUND, "GBP": POUND, "CHF": FRANK, "¥": YEN, "JPY": YEN, "HUF": FORINT,
};

// The hundredth of a currency: 249,50 € dvesto štyridsaťdeväť eur päťdesiat centov
export const HUNDREDTHS: ReadonlyMap<string, Noun> = new Map([
  ["€", CENT], ["EUR", CENT], ["$", CENT], ["USD", CENT], ["Kč", HALIER], ["CZK", HALIER],
]);

export const SCALES: Readonly<Record<string, Noun>> = {
  "tis.": THOUSAND, "mil.": MILLION, "mld.": BILLION, "mld": BILLION,
};

export const UNITS: Readonly<Record<string, Noun>> = {
  "mAh": feminine("miliampérhodin", "miliampérhodín"),
  "x": noun("krát krát krát krát krát krát krát krát krát krát krát krát", Gender.MASCULINE),
  "°F": followed(DEGREE, "Fahrenheita"),
  "km": prefixed("kilo", METER), "m": METER, "cm": prefixed("centi", METER),
  "mm": prefixed("mili", METER), "m²": qualified(METER, SQUARE), "m2": qualified(METER, SQUARE),
  "km²": qualified(prefixed("kilo", METER), SQUARE, true),
  "km2": qualified(prefixed("kilo", METER), SQUARE, true),
  "m³": qualified(METER, CUBIC), "m3": qualified(METER, CUBIC),
  "ha": noun("hektár hektára hektáru hektár hektárom hektári hektáre hektárov hektárom hektáre hektármi hektároch", Gender.MASCULINE),
  "kg": prefixed("kilo", GRAM), "g": GRAM, "mg": prefixed("mili", GRAM),
  "µg": prefixed("mikro", GRAM), "μg": prefixed("mikro", GRAM), "t": feminine("ton", "ton"),
  "l": LITER, "ml": prefixed("mili", LITER), "W": WATT, "kW": prefixed("kilo", WATT),
  "MW": prefixed("mega", WATT), "GW": prefixed("giga", WATT), "kWh": prefixed("kilo", WATT_HOUR),
  "MWh": prefixed("mega", WATT_HOUR), "GWh": prefixed("giga", WATT_HOUR), "V": VOLT,
  "kV": prefixed("kilo", VOLT), "mV": prefixed("mili", VOLT), "nm": prefixed("nano", METER),
  "Hz": noun("hertz hertzu hertzu hertz hertzom hertzi hertzy hertzov hertzom hertzy hertzmi hertzoch", Gender.MASCULINE),
  "kHz": noun("kilohertz kilohertzu kilohertzu kilohertz kilohertzom kilohertzi kilohertzy kilohertzov kilohertzom kilohertzy kilohertzmi kilohertzoch", Gender.MASCULINE),
  "MB": prefixed("mega", BYTE), "GB": prefixed("giga", BYTE), "TB": prefixed("tera", BYTE),
  "dB": noun("decibel decibelu decibelu decibel decibelom decibeli decibely decibelov decibelom decibely decibelmi decibeloch", Gender.MASCULINE),
  "km/h": followed(prefixed("kilo", METER), "za hodinu"), "m/s": followed(METER, "za sekundu"),
  "km.h-1": followed(prefixed("kilo", METER), "za hodinu"), "m.s-1": followed(METER, "za sekundu"),
  "kbit/s": followed(prefixed("kilo", BIT), "za sekundu"), "Mbit/s": followed(prefixed("mega", BIT), "za sekundu"),
  "Gbit/s": followed(prefixed("giga", BIT), "za sekundu"), "Mb/s": followed(prefixed("mega", BIT), "za sekundu"),
  "MB/s": followed(prefixed("mega", BYTE), "za sekundu"), "GB/s": followed(prefixed("giga", BYTE), "za sekundu"),
  "GB/min": followed(prefixed("giga", BYTE), "za minútu"), "l/min": followed(LITER, "za minútu"),
  "l/s": followed(LITER, "za sekundu"), "J": JOULE, "kJ": prefixed("kilo", JOULE),
  "MJ": prefixed("mega", JOULE), "kJ/kg": followed(prefixed("kilo", JOULE), "na kilogram"),
  "kg.dm-3": followed(prefixed("kilo", GRAM), "na decimeter kubický"),
  "kg/dm3": followed(prefixed("kilo", GRAM), "na decimeter kubický"),
  "kg/m3": followed(prefixed("kilo", GRAM), "na meter kubický"),
  "g/cm3": followed(GRAM, "na centimeter kubický"), "s": SECOND,
  "°C": followed(DEGREE, "Celzia"), "° C": followed(DEGREE, "Celzia"), "°": DEGREE,
  "h": HOUR, "min": MINUTE, "min.": MINUTE,
  "ks": noun("kus kusa kusu kus kusom kuse kusy kusov kusom kusy kusmi kusoch", Gender.MASCULINE),
};

// Nouns an ordinal agrees with, in the singular: 3. kole, 4. rady, 21. storočí
export const ORDINAL_NOUNS: readonly Noun[] = [
  noun("minúta minúty minúte minútu minútou minúte - - - - - -", Gender.FEMININE),
  feminine("rad", "-"), feminine("sezón", "-"), feminine("etap", "-"), feminine("vln", "-"),
  feminine("tried", "-"), feminine("tretin", "-"), feminine("kapitol", "-"), feminine("epizód", "-"),
  feminine("lig", "-"), feminine("vojn", "-"), feminine("priečk", "-"), feminine("republik", "-"),
  feminine("dávk", "-"), feminine("hodin", "-"), feminine("stran", "-"), feminine("cen", "-"),
  feminine("fáz", "-"), feminine("štvrtin", "-"), feminine("armád", "-"), feminine("brigád", "-"),
  noun("časť časti časti časť časťou časti - - - - - -", Gender.FEMININE),
  noun("kategória kategórie kategórii kategóriu kategóriou kategórii - - - - - -", Gender.FEMININE),
  noun("pozícia pozície pozícii pozíciu pozíciou pozícii - - - - - -", Gender.FEMININE),
  noun("divízia divízie divízii divíziu divíziou divízii - - - - - -", Gender.FEMININE),
  noun("verzia verzie verzii verziu verziou verzii - - - - - -", Gender.FEMININE),
  noun("séria série sérii sériu sériou sérii - - - - - -", Gender.FEMININE),
  noun("generácia generácie generácii generáciu generáciou generácii - - - - - -", Gender.FEMININE),
  noun("polovica polovice polovici polovicu polovicou polovici - - - - - -", Gender.FEMININE),
  noun("ročník ročníka ročníku ročník ročníkom ročníku - - - - - -", Gender.MASCULINE),
  noun("deň dňa dňu deň dňom dni - - - - - -", Gender.MASCULINE),
  noun("týždeň týždňa týždňu týždeň týždňom týždni - - - - - -", Gender.MASCULINE),
  noun("rok roka roku rok rokom roku - - - - - -", Gender.MASCULINE),
  noun("zápas zápasu zápasu zápas zápasom zápase - - - - - -", Gender.MASCULINE),
  noun("stupeň stupňa stupňu stupeň stupňom stupni - - - - - -", Gender.MASCULINE),
  noun("diel dielu dielu diel dielom diele - - - - - -", Gender.MASCULINE),
  noun("polčas polčasu polčasu polčas polčasom polčase - - - - - -", Gender.MASCULINE),
  noun("set setu setu set setom sete - - - - - -", Gender.MASCULINE),
  noun("mesiac mesiaca mesiacu mesiac mesiacom mesiaci - - - - - -", Gender.MASCULINE),
  noun("článok článku článku článok článkom článku - - - - - -", Gender.MASCULINE),
  noun("odsek odseku odseku odsek odsekom odseku - - - - - -", Gender.MASCULINE),
  noun("bod bodu bodu bod bodom bode - - - - - -", Gender.MASCULINE),
  noun("závod závodu závodu závod závodom závode - - - - - -", Gender.MASCULINE),
  noun("turnaj turnaja turnaju turnaj turnajom turnaji - - - - - -", Gender.MASCULINE),
  noun("pokus pokusu pokusu pokus pokusom pokuse - - - - - -", Gender.MASCULINE),
  noun("štvrťrok štvrťroka štvrťroku štvrťrok štvrťrokom štvrťroku - - - - - -", Gender.MASCULINE),
  noun("polrok polroka polroku polrok polrokom polroku - - - - - -", Gender.MASCULINE),
  noun("kilometer kilometra kilometru kilometer kilometrom kilometri - - - - - -", Gender.MASCULINE),
  noun("kvartál kvartálu kvartálu kvartál kvartálom kvartáli - - - - - -", Gender.MASCULINE),
  noun("pluk pluku pluku pluk plukom pluku - - - - - -", Gender.MASCULINE),
  noun("kolo kola kolu kolo kolom kole - - - - - -", Gender.NEUTER),
  noun("predkolo predkola predkolu predkolo predkolom predkole - - - - - -", Gender.NEUTER),
  noun("miesto miesta miestu miesto miestom mieste - - - - - -", Gender.NEUTER),
  noun("poschodie poschodia poschodiu poschodie poschodím poschodí - - - - - -", Gender.NEUTER),
  noun("storočie storočia storočiu storočie storočím storočí - - - - - -", Gender.NEUTER),
  noun("tisícročie tisícročia tisícročiu tisícročie tisícročím tisícročí - - - - - -", Gender.NEUTER),
  noun("výročie výročia výročiu výročie výročím výročí - - - - - -", Gender.NEUTER),
  noun("obdobie obdobia obdobiu obdobie obdobím období - - - - - -", Gender.NEUTER),
  noun("vydanie vydania vydaniu vydanie vydaním vydaní - - - - - -", Gender.NEUTER),
  noun("zasadnutie zasadnutia zasadnutiu zasadnutie zasadnutím zasadnutí - - - - - -", Gender.NEUTER),
  noun("pokračovanie pokračovania pokračovaniu pokračovanie pokračovaním pokračovaní - - - - - -", Gender.NEUTER),
];

// The forms of "roky" after a decade: 80. roky osemdesiate roky, v 90. rokoch
export const YEARS = noun("- - - - - - roky rokov rokom roky rokmi rokoch", Gender.MASCULINE);

// Nouns with no singular, which an ordinal agrees with in the plural: 54. narodeniny (päťdesiate štvrté narodeniny)
export const PLURAL_NOUNS: readonly Noun[] = [
  noun("- - - - - - narodeniny narodenín narodeninám narodeniny narodeninami narodeninách", Gender.FEMININE),
  noun("- - - - - - majstrovstvá majstrovstiev majstrovstvám majstrovstvá majstrovstvami majstrovstvách", Gender.NEUTER),
  noun("- - - - - - hry hier hrám hry hrami hrách", Gender.FEMININE),
];

// Days of the week between two listed dates: od soboty 8. do stredy 12. júna
export const WEEKDAYS: ReadonlySet<string> = new Set([
  "pondelok", "pondelka", "utorok", "utorka", "streda", "stredy", "stredu", "štvrtok", "štvrtka",
  "piatok", "piatka", "sobota", "soboty", "sobotu", "nedeľa", "nedele", "nedeľu",
]);

// Time zones after a clock time: 12.37.26 UT
// Nouns of a citation, as terms read them, whose number is a label: odsek jeden, článok tri
export const CITATION_NOUNS: ReadonlySet<string> = new Set(["odsek", "odseku", "článok", "článku", "bod", "bodu", "paragraf", "paragrafu"]);

// With the first word terms read SEČ and SELČ with: 12.37.26 SEČ
export const TIME_ZONES: ReadonlySet<string> = new Set(["UT", "UTC", "SEČ", "SELČ", "stredoeurópskeho"]);

// Starts of words of odds and ratios, which make 2,5:1 a ratio (dve celé päť ku jednej) rather than a score
export const RATIO_WORDS: Keys = ["kurz", "šanc", "pomer"];

// Starts of nouns whose gender the number before them agrees with (1 and 2), beyond what their endings say
export const NOUN_STEMS: ReadonlyArray<readonly [string, Gender]> = [
  ["kilometr", Gender.MASCULINE], ["kilogram", Gender.MASCULINE], ["tisíc", Gender.MASCULINE],
  ["milión", Gender.MASCULINE],   ["mesiac", Gender.MASCULINE],
  ["korún", Gender.FEMININE],  ["korun", Gender.FEMININE],  ["hodín", Gender.FEMININE],
  ["hodin", Gender.FEMININE],  ["minút", Gender.FEMININE],  ["sekúnd", Gender.FEMININE],
  ["sekund", Gender.FEMININE], ["miliárd", Gender.FEMININE], ["miliard", Gender.FEMININE],
  ["ton", Gender.FEMININE],    ["žien", Gender.FEMININE],   ["žen", Gender.FEMININE],
  ["osôb", Gender.FEMININE],   ["osob", Gender.FEMININE],   ["strán", Gender.FEMININE],
  ["stran", Gender.FEMININE],  ["firm", Gender.FEMININE],   ["krajin", Gender.FEMININE],
  ["krajín", Gender.FEMININE], ["škôl", Gender.FEMININE],   ["škol", Gender.FEMININE],
  ["vec", Gender.FEMININE],    ["noc", Gender.FEMININE],    ["medail", Gender.FEMININE],
  ["tretin", Gender.FEMININE], ["štvrtin", Gender.FEMININE], ["polovic", Gender.FEMININE],
  ["sezón", Gender.FEMININE],  ["etap", Gender.FEMININE],   ["lig", Gender.FEMININE],
  ["skupin", Gender.FEMININE], ["akci", Gender.FEMININE],   ["cen", Gender.FEMININE],
  ["výhr", Gender.FEMININE],   ["prehr", Gender.FEMININE],  ["porážk", Gender.FEMININE],
  ["míľ", Gender.FEMININE],    ["libr", Gender.FEMININE],   ["obc", Gender.FEMININE],
  ["perc", Gender.NEUTER],     ["eur", Gender.NEUTER],      ["miest", Gender.NEUTER],
  ["kol", Gender.NEUTER],      ["mest", Gender.NEUTER],     ["áut", Gender.NEUTER],
  ["aut", Gender.NEUTER],      ["vozid", Gender.NEUTER],    ["lietad", Gender.NEUTER],
  ["slov", Gender.NEUTER],     ["dieť", Gender.NEUTER],     ["det", Gender.NEUTER],
  ["storoč", Gender.NEUTER],   ["výroč", Gender.NEUTER],    ["vajc", Gender.NEUTER],
];

// Nouns numbers count most in news, written for this table: the noun after a number tells it its gender, its case,
// and whether it names living beings
export const NOUNS: readonly Noun[] = [
  noun("auto auta autu auto autom aute autá áut autám autá autami autách", Gender.NEUTER),
  noun("bod bodu bodu bod bodom bode body bodov bodom body bodmi bodoch", Gender.MASCULINE),
  noun("brankár brankára brankárovi brankára brankárom brankárovi brankári brankárov brankárom brankárov brankármi brankároch", Gender.MASCULINE, true),
  noun("brat brata bratovi brata bratom bratovi bratia bratov bratom bratov bratmi bratoch", Gender.MASCULINE, true),
  noun("budova budovy budove budovu budovou budove budovy budov budovám budovy budovami budovách", Gender.FEMININE),
  noun("byt bytu bytu byt bytom byte byty bytov bytom byty bytmi bytoch", Gender.MASCULINE),
  noun("cent centu centu cent centom cente centy centov centom centy centmi centoch", Gender.MASCULINE),
  noun("človek človeka človeku človeka človekom človeku ľudia ľudí ľuďom ľudí ľuďmi ľuďoch", Gender.MASCULINE, true),
  noun("člen člena členovi člena členom členovi členovia členov členom členov členmi členoch", Gender.MASCULINE, true),
  noun("deň dňa dňu deň dňom dni dni dní dňom dni dňami dňoch", Gender.MASCULINE),
  noun("dieťa dieťaťa dieťaťu dieťa dieťaťom dieťati deti detí deťom deti deťmi deťoch", Gender.NEUTER),
  noun("divák diváka divákovi diváka divákom divákovi diváci divákov divákom divákov divákmi divákoch", Gender.MASCULINE, true),
  noun("dolár dolára doláru dolár dolárom dolári doláre dolárov dolárom doláre dolármi dolároch", Gender.MASCULINE),
  noun("dom domu domu dom domom dome domy domov domom domy domami domoch", Gender.MASCULINE),
  noun("euro eura euru euro eurom eure eurá eur eurám eurá eurami eurách", Gender.NEUTER),
  noun("firma firmy firme firmu firmou firme firmy firiem firmám firmy firmami firmách", Gender.FEMININE),
  noun("gól gólu gólu gól gólom góle góly gólov gólom góly gólmi góloch", Gender.MASCULINE),
  noun("hasič hasiča hasičovi hasiča hasičom hasičovi hasiči hasičov hasičom hasičov hasičmi hasičoch", Gender.MASCULINE, true),
  noun("hlas hlasu hlasu hlas hlasom hlase hlasy hlasov hlasom hlasy hlasmi hlasoch", Gender.MASCULINE),
  noun("hodina hodiny hodine hodinu hodinou hodine hodiny hodín hodinám hodiny hodinami hodinách", Gender.FEMININE),
  noun("hráč hráča hráčovi hráča hráčom hráčovi hráči hráčov hráčom hráčov hráčmi hráčoch", Gender.MASCULINE, true),
  noun("chlapec chlapca chlapcovi chlapca chlapcom chlapcovi chlapci chlapcov chlapcom chlapcov chlapcami chlapcoch", Gender.MASCULINE, true),
  noun("kandidát kandidáta kandidátovi kandidáta kandidátom kandidátovi kandidáti kandidátov kandidátom kandidátov kandidátmi kandidátoch", Gender.MASCULINE, true),
  noun("kilogram kilogramu kilogramu kilogram kilogramom kilograme kilogramy kilogramov kilogramom kilogramy kilogramami kilogramoch", Gender.MASCULINE),
  noun("kilometer kilometra kilometru kilometer kilometrom kilometri kilometre kilometrov kilometrom kilometre kilometrami kilometroch", Gender.MASCULINE),
  noun("kolega kolegu kolegovi kolegu kolegom kolegovi kolegovia kolegov kolegom kolegov kolegami kolegoch", Gender.MASCULINE, true),
  noun("koruna koruny korune korunu korunou korune koruny korún korunám koruny korunami korunách", Gender.FEMININE),
  noun("krajina krajiny krajine krajinu krajinou krajine krajiny krajín krajinám krajiny krajinami krajinách", Gender.FEMININE),
  noun("kus kusa kusu kus kusom kuse kusy kusov kusom kusy kusmi kusoch", Gender.MASCULINE),
  noun("lekár lekára lekárovi lekára lekárom lekárovi lekári lekárov lekárom lekárov lekármi lekároch", Gender.MASCULINE, true),
  noun("liter litra litru liter litrom litri litre litrov litrom litre litrami litroch", Gender.MASCULINE),
  noun("mesiac mesiaca mesiacu mesiac mesiacom mesiaci mesiace mesiacov mesiacom mesiace mesiacmi mesiacoch", Gender.MASCULINE),
  noun("mesto mesta mestu mesto mestom meste mestá miest mestám mestá mestami mestách", Gender.NEUTER),
  noun("meter metra metru meter metrom metri metre metrov metrom metre metrami metroch", Gender.MASCULINE),
  noun("miesto miesta miestu miesto miestom mieste miesta miest miestam miesta miestami miestach", Gender.NEUTER),
  noun("miliarda miliardy miliarde miliardu miliardou miliarde miliardy miliárd miliardám miliardy miliardami miliardách", Gender.FEMININE),
  noun("milión milióna miliónu milión miliónom milióne milióny miliónov miliónom milióny miliónmi miliónoch", Gender.MASCULINE),
  noun("minúta minúty minúte minútu minútou minúte minúty minút minútam minúty minútami minútach", Gender.FEMININE),
  noun("mladík mladíka mladíkovi mladíka mladíkom mladíkovi mladíci mladíkov mladíkom mladíkov mladíkmi mladíkoch", Gender.MASCULINE, true),
  noun("muž muža mužovi muža mužom mužovi muži mužov mužom mužov mužmi mužoch", Gender.MASCULINE, true),
  noun("obec obce obci obec obcou obci obce obcí obciam obce obcami obciach", Gender.FEMININE),
  noun("obyvateľ obyvateľa obyvateľovi obyvateľa obyvateľom obyvateľovi obyvatelia obyvateľov obyvateľom obyvateľov obyvateľmi obyvateľoch", Gender.MASCULINE, true),
  noun("obeť obete obeti obeť obeťou obeti obete obetí obetiam obete obeťami obetiach", Gender.FEMININE),
  noun("osoba osoby osobe osobu osobou osobe osoby osôb osobám osoby osobami osobách", Gender.FEMININE),
  noun("otec otca otcovi otca otcom otcovi otcovia otcov otcom otcov otcami otcoch", Gender.MASCULINE, true),
  noun("pacient pacienta pacientovi pacienta pacientom pacientovi pacienti pacientov pacientom pacientov pacientmi pacientoch", Gender.MASCULINE, true),
  noun("percento percenta percentu percento percentom percente percentá percent percentám percentá percentami percentách", Gender.NEUTER),
  noun("policajt policajta policajtovi policajta policajtom policajtovi policajti policajtov policajtom policajtov policajtmi policajtoch", Gender.MASCULINE, true),
  noun("poslanec poslanca poslancovi poslanca poslancom poslancovi poslanci poslancov poslancom poslancov poslancami poslancoch", Gender.MASCULINE, true),
  noun("priateľ priateľa priateľovi priateľa priateľom priateľovi priatelia priateľov priateľom priateľov priateľmi priateľoch", Gender.MASCULINE, true),
  noun("prípad prípadu prípadu prípad prípadom prípade prípady prípadov prípadom prípady prípadmi prípadoch", Gender.MASCULINE),
  noun("rok roka roku rok rokom roku roky rokov rokom roky rokmi rokoch", Gender.MASCULINE),
  noun("sekunda sekundy sekunde sekundu sekundou sekunde sekundy sekúnd sekundám sekundy sekundami sekundách", Gender.FEMININE),
  noun("strana strany strane stranu stranou strane strany strán stranám strany stranami stranách", Gender.FEMININE),
  noun("stupeň stupňa stupňu stupeň stupňom stupni stupne stupňov stupňom stupne stupňami stupňoch", Gender.MASCULINE),
  noun("študent študenta študentovi študenta študentom študentovi študenti študentov študentom študentov študentmi študentoch", Gender.MASCULINE, true),
  noun("štát štátu štátu štát štátom štáte štáty štátov štátom štáty štátmi štátoch", Gender.MASCULINE),
  noun("tím tímu tímu tím tímom tíme tímy tímov tímom tímy tímami tímoch", Gender.MASCULINE),
  noun("tona tony tone tonu tonou tone tony ton tonám tony tonami tonách", Gender.FEMININE),
  noun("týždeň týždňa týždňu týždeň týždňom týždni týždne týždňov týždňom týždne týždňami týždňoch", Gender.MASCULINE),
  noun("učiteľ učiteľa učiteľovi učiteľa učiteľom učiteľovi učitelia učiteľov učiteľom učiteľov učiteľmi učiteľoch", Gender.MASCULINE, true),
  noun("úmrtie úmrtia úmrtiu úmrtie úmrtím úmrtí úmrtia úmrtí úmrtiam úmrtia úmrtiami úmrtiach", Gender.NEUTER),
  noun("vojak vojaka vojakovi vojaka vojakom vojakovi vojaci vojakov vojakom vojakov vojakmi vojakoch", Gender.MASCULINE, true),
  noun("vozidlo vozidla vozidlu vozidlo vozidlom vozidle vozidlá vozidiel vozidlám vozidlá vozidlami vozidlách", Gender.NEUTER),
  noun("zamestnanec zamestnanca zamestnancovi zamestnanca zamestnancom zamestnancovi zamestnanci zamestnancov zamestnancom zamestnancov zamestnancami zamestnancoch", Gender.MASCULINE, true),
  noun("zápas zápasu zápasu zápas zápasom zápase zápasy zápasov zápasom zápasy zápasmi zápasoch", Gender.MASCULINE),
  noun("žena ženy žene ženu ženou žene ženy žien ženám ženy ženami ženách", Gender.FEMININE),
  // nouns from sk.jsonl: begin
  noun("asistencia asistencie asistencii asistenciu asistenciou asistencii asistencie asistencií asistenciám asistencie asistenciami asistenciách", Gender.FEMININE),
  noun("bojovník bojovníka bojovníkovi bojovníka bojovníkom bojovníkovi bojovníci bojovníkov bojovníkom bojovníkov bojovníkmi bojovníkoch", Gender.MASCULINE, true),
  noun("domácnosť domácnosti domácnosti domácnosť domácnosťou domácnosti domácnosti domácností domácnostiam domácnosti domácnosťami domácnostiach", Gender.FEMININE),
  noun("energia energie energii energiu energiou energii energie energií energiám energie energiami energiách", Gender.FEMININE),
  noun("epizóda epizódy epizóde epizódu epizódou epizóde epizódy epizód epizódam epizódy epizódami epizódach", Gender.FEMININE),
  noun("exemplár exemplára exempláru exemplár exemplárom exemplári exempláre exemplárov exemplárom exempláre exemplármi exemplároch", Gender.MASCULINE),
  noun("kaliber kalibra kalibru kaliber kalibrom kalibri kalibre kalibrov kalibrom kalibre kalibrami kalibroch", Gender.MASCULINE),
  noun("katedra katedry katedre katedru katedrou katedre katedry katedier katedrám katedry katedrami katedrách", Gender.FEMININE),
  noun("kniha knihy knihe knihu knihou knihe knihy kníh knihám knihy knihami knihách", Gender.FEMININE),
  noun("lietadlo lietadla lietadlu lietadlo lietadlom lietadle lietadlá lietadiel lietadlám lietadlá lietadlami lietadlách", Gender.NEUTER),
  noun("loď lode lodi loď loďou lodi lode lodí lodiam lode loďami lodiach", Gender.FEMININE),
  noun("magnitúda magnitúdy magnitúde magnitúdu magnitúdou magnitúde magnitúdy magnitúd magnitúdam magnitúdy magnitúdami magnitúdach", Gender.FEMININE),
  noun("múzeum múzea múzeu múzeum múzeom múzeu múzeá múzeí múzeám múzeá múzeami múzeách", Gender.NEUTER),
  noun("podpora podpory podpore podporu podporou podpore podpory podpôr podporám podpory podporami podporách", Gender.FEMININE),
  noun("pomoc pomoci pomoci pomoc pomocou pomoci pomoci pomocí pomociam pomoci pomocami pomociach", Gender.FEMININE),
  noun("port portu portu port portom porte porty portov portom porty portmi portoch", Gender.MASCULINE),
  noun("predseda predsedu predsedovi predsedu predsedom predsedovi predsedovia predsedov predsedom predsedov predsedami predsedoch", Gender.MASCULINE, true),
  noun("pretek preteku preteku pretek pretekom preteku preteky pretekov pretekom preteky pretekmi pretekoch", Gender.MASCULINE),
  noun("profesor profesora profesorovi profesora profesorom profesorovi profesori profesorov profesorom profesorov profesormi profesoroch", Gender.MASCULINE, true),
  noun("režisér režiséra režisérovi režiséra režisérom režisérovi režiséri režisérov režisérom režisérov režisérmi režiséroch", Gender.MASCULINE, true),
  noun("sestra sestry sestre sestru sestrou sestre sestry sestier sestrám sestry sestrami sestrách", Gender.FEMININE),
  noun("sezóna sezóny sezóne sezónu sezónou sezóne sezóny sezón sezónam sezóny sezónami sezónach", Gender.FEMININE),
  noun("stroj stroja stroju stroj strojom stroji stroje strojov strojom stroje strojmi strojoch", Gender.MASCULINE),
  noun("syn syna synovi syna synom synovi synovia synov synom synov synmi synoch", Gender.MASCULINE, true),
  noun("súd súdu súdu súd súdom súde súdy súdov súdom súdy súdmi súdoch", Gender.MASCULINE),
  noun("test testu testu test testom teste testy testov testom testy testami testoch", Gender.MASCULINE),
  noun("trolejbus trolejbusu trolejbusu trolejbus trolejbusom trolejbuse trolejbusy trolejbusov trolejbusom trolejbusy trolejbusmi trolejbusoch", Gender.MASCULINE),
  noun("turista turistu turistovi turistu turistom turistovi turisti turistov turistom turistov turistami turistoch", Gender.MASCULINE, true),
  noun("typ typu typu typ typom type typy typov typom typy typmi typoch", Gender.MASCULINE),
  noun("vedúci vedúceho vedúcemu vedúceho vedúcim vedúcom vedúci vedúcich vedúcim vedúcich vedúcimi vedúcich", Gender.MASCULINE, true),
  noun("zákon zákona zákonu zákon zákonom zákone zákony zákonov zákonom zákony zákonmi zákonoch", Gender.MASCULINE),
  noun("územie územia územiu územie územím území územia území územiam územia územiami územiach", Gender.NEUTER),
  noun("časopis časopisu časopisu časopis časopisom časopise časopisy časopisov časopisom časopisy časopismi časopisoch", Gender.MASCULINE),
  noun("časť časti časti časť časťou časti časti častí častiam časti časťami častiach", Gender.FEMININE),
  noun("štart štartu štartu štart štartom štarte štarty štartov štartom štarty štartmi štartoch", Gender.MASCULINE),
  // nouns from sk.jsonl: end
];

// The nouns of NOUNS by each of their forms: hráča -> hráč
export const NOUNS_BY_FORM: ReadonlyMap<string, readonly Noun[]> = (() => {
  const result = new Map<string, Noun[]>();
  for (const noun of NOUNS) {
    for (const form of [...noun.singular, ...noun.plural]) {
      const nouns = result.get(form) ?? [];
      if (!nouns.includes(noun)) {
        nouns.push(noun);
      }
      result.set(form, nouns);
    }
  }
  return result;
})();

// Words between a preposition and the number it governs: do takmer 2000, o zhruba 5
export const PARTICLES: ReadonlySet<string> = new Set([
  "takmer", "zhruba", "asi", "približne", "cirka", "skoro", "najmenej", "najviac", "nanajvýš",
  "minimálne", "maximálne", "aspoň", "celkom", "celkovo", "iba", "len", "ešte", "už", "mínus", "plus",
  "necelých", "ďalších", "viac", "menej", "než", "ako", "vyše",
]);

// Endings of adjectives in an oblique case, which agree with the number after them: posledných 60 rokov, z celkových 500
export const ADJECTIVE_ENDINGS = [
  "ých", "ych", "ích", "ich", "ými", "ymi", "ími", "imi", "ého", "eho", "ému", "emu", "ým", "ym", "ím",
] as const;

// Endings of adjectives between a number and its noun: 1 bojová loď, 201 ligových zápasoch
export const NOUN_ADJECTIVE_ENDINGS = [
  "ý", "á", "é", "í", "ú", "ou", "ých", "ych", "ích", "ich", "ými", "ymi", "ími", "imi", "ého",
  "eho", "ému", "emu", "ým", "ym", "ím", "ej", "om",
] as const;

// Words joining a number to an earlier one, which shares its case: medzi 13 a 9 °C, od 5 do 10
export const COORDINATORS: ReadonlySet<string> = new Set(["a", "až", "alebo", "či", "i", "aj", "-", "–"]);

// Prepositions by the case they give a number. v, na, o, po and za take two (see the readings).
export const PREPOSITION_CASES: ReadonlyMap<string, Case> = new Map([
  ["do", Case.GENITIVE],       ["od", Case.GENITIVE],       ["odo", Case.GENITIVE],
  ["z", Case.GENITIVE],        ["zo", Case.GENITIVE],       ["veku", Case.GENITIVE],       ["u", Case.GENITIVE],
  ["bez", Case.GENITIVE],      ["počas", Case.GENITIVE],    ["okolo", Case.GENITIVE],
  ["podľa", Case.GENITIVE],    ["okrem", Case.GENITIVE],    ["vedľa", Case.GENITIVE],
  ["vrátane", Case.GENITIVE],  ["namiesto", Case.GENITIVE], ["ohľadom", Case.GENITIVE],
  ["pomocou", Case.GENITIVE],  ["spomedzi", Case.GENITIVE], ["mimo", Case.GENITIVE],
  ["priebehu", Case.GENITIVE],
  ["úrovni", Case.GENITIVE],
  ["nad", Case.ACCUSATIVE],    ["pod", Case.ACCUSATIVE],    ["oproti", Case.DATIVE],
  ["naproti", Case.DATIVE],
  // Verbs which govern the number after them: týka sa 39 prípadov
  ["týka", Case.GENITIVE],     ["týkajú", Case.GENITIVE],   ["týkal", Case.GENITIVE],
  ["týkala", Case.GENITIVE],
  ["k", Case.DATIVE],          ["ku", Case.DATIVE],         ["vďaka", Case.DATIVE],
  ["kvôli", Case.DATIVE],      ["proti", Case.DATIVE],      ["voči", Case.DATIVE],
  ["napriek", Case.DATIVE],    ["pre", Case.ACCUSATIVE],    ["cez", Case.ACCUSATIVE],
  ["za", Case.ACCUSATIVE],
  ["s", Case.INSTRUMENTAL],    ["so", Case.INSTRUMENTAL],   ["pred", Case.INSTRUMENTAL],
  ["medzi", Case.INSTRUMENTAL], ["pri", Case.LOCATIVE],     ["po", Case.LOCATIVE],
  ["v", Case.LOCATIVE],        ["vo", Case.LOCATIVE],       ["na", Case.LOCATIVE],
  ["o", Case.LOCATIVE],
]);

// Prepositions which take the accusative as well as the locative: v piatok, na dva roky, o tri body
export const ACCUSATIVE_PREPOSITIONS: ReadonlySet<string> = new Set(["v", "vo", "na", "o", "za"]);

// Words for a year before its number, which stays in the nominative: v roku 2014, z roku 1965
export const YEAR_WORDS: ReadonlySet<string> = new Set(["roku", "rok", "roka", "rokom"]);

// Nouns a number counts, which make a year-like number after a preposition a count: do 2000 eur
export const COUNT_NOUNS: ReadonlySet<string> = new Set([
  "korún", "ľudí", "obyvateľov", "osôb", "rokov", "eur", "hodín", "minút", "dní", "žien", "detí",
  "miest", "áut", "vozidiel", "ton", "kusov", "strán", "firiem", "slov", "hlasov", "percent", "metrov",
  "kilometrov", "mužov", "prípadov", "bodov",
]);

// Endings of nouns a number counts in an oblique plural, which make a year-like number a count: na 1500 kilometroch
export const COUNT_ENDINGS = ["ov", "och", "ách", "ach", "iach", "ám", "am", "iam", "ami", "mi"] as const;

// Singular forms of hodina after a number, which make it an hour (okolo 7 hodiny: siedmej hodiny), with their case
export const HOUR_NOUNS: ReadonlyMap<string, Case> = new Map([
  ["hodiny", Case.GENITIVE], ["hodine", Case.LOCATIVE], ["hodinu", Case.ACCUSATIVE],
  ["hodinou", Case.INSTRUMENTAL],
]);

// Words after a number which are no noun it counts: 1 + 1 porcia (jeden plus jeden)
export const NOT_NOUNS: ReadonlySet<string> = new Set(["plus", "mínus", "krát"]);

// Words before a clock time written with a dot and no "hod.": o 14.30
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "o", "v", "vo", "od", "do", "okolo", "po", "pred", "medzi", "zhruba", "asi", "približne", "až",
  "k", "ku", "na",
]);

// Words after a clock time which name its hour: od 9.00 do 19.00 hodín
export const HOUR_WORDS: ReadonlySet<string> = new Set(["hodín", "hodine", "hodiny", "hod", "h"]);

// Starts of words of sport, which make a pair of small numbers a score: vyhrali 3-1, prehrala 2:5
export const SPORT_WORDS: Keys = [
  "zápas", "výhr", "vyhr", "prehr", "porazil", "remíz", "gól", "skór", "lig", "futbal", "hokej",
  "sezón", "tím", "strel", "polčas", "tretin", "setu", "sety", "setov", "setbal", "turnaj", "finále",
  "semifinále", "play-off", "extralig", "víťaz", "zvíťaz", "predĺžen", "penalt", "nájazd",
];

// Regnal names in the order of Case, with their gender: Karol IV., Karola IV. (Karol Štvrtý, Karola Štvrtého)
export const REGNAL_NAMES: ReadonlyArray<readonly [string, Gender]> = [
  ["karol karola karolovi karola karolom karolovi", Gender.MASCULINE],
  ["ján jána jánovi jána jánom jánovi", Gender.MASCULINE],
  ["pavol pavla pavlovi pavla pavlom pavlovi", Gender.MASCULINE],
  ["václav václava václavovi václava václavom václavovi", Gender.MASCULINE],
  ["juraj juraja jurajovi juraja jurajom jurajovi", Gender.MASCULINE],
  ["ľudovít ľudovíta ľudovítovi ľudovíta ľudovítom ľudovítovi", Gender.MASCULINE],
  ["henrich henricha henrichovi henricha henrichom henrichovi", Gender.MASCULINE],
  ["rudolf rudolfa rudolfovi rudolfa rudolfom rudolfovi", Gender.MASCULINE],
  ["ferdinand ferdinanda ferdinandovi ferdinanda ferdinandom ferdinandovi", Gender.MASCULINE],
  ["jozef jozefa jozefovi jozefa jozefom jozefovi", Gender.MASCULINE],
  ["leopold leopolda leopoldovi leopolda leopoldom leopoldovi", Gender.MASCULINE],
  ["ladislav ladislava ladislavovi ladislava ladislavom ladislavovi", Gender.MASCULINE],
  ["vladislav vladislava vladislavovi vladislava vladislavom vladislavovi", Gender.MASCULINE],
  ["boleslav boleslava boleslavovi boleslava boleslavom boleslavovi", Gender.MASCULINE],
  ["otakar otakara otakarovi otakara otakarom otakarovi", Gender.MASCULINE],
  ["benedikt benedikta benediktovi benedikta benediktom benediktovi", Gender.MASCULINE],
  ["pius pia piovi pia piom piovi", Gender.MASCULINE],
  ["lev leva levovi leva levom levovi", Gender.MASCULINE],
  ["eduard eduarda eduardovi eduarda eduardom eduardovi", Gender.MASCULINE],
  ["richard richarda richardovi richarda richardom richardovi", Gender.MASCULINE],
  ["jakub jakuba jakubovi jakuba jakubom jakubovi", Gender.MASCULINE],
  ["viliam viliama viliamovi viliama viliamom viliamovi", Gender.MASCULINE],
  ["fridrich fridricha fridrichovi fridricha fridrichom fridrichovi", Gender.MASCULINE],
  ["filip filipa filipovi filipa filipom filipovi", Gender.MASCULINE],
  ["mikuláš mikuláša mikulášovi mikuláša mikulášom mikulášovi", Gender.MASCULINE],
  ["peter petra petrovi petra petrom petrovi", Gender.MASCULINE],
  ["ondrej ondreja ondrejovi ondreja ondrejom ondrejovi", Gender.MASCULINE],
  ["belo belu belovi belu belom belovi", Gender.MASCULINE],
  ["štefan štefana štefanovi štefana štefanom štefanovi", Gender.MASCULINE],
  ["žigmund žigmunda žigmundovi žigmunda žigmundom žigmundovi", Gender.MASCULINE],
  ["matej mateja matejovi mateja matejom matejovi", Gender.MASCULINE],
  ["gejza gejzu gejzovi gejzu gejzom gejzovi", Gender.MASCULINE],
  ["alžbeta alžbety alžbete alžbetu alžbetou alžbete", Gender.FEMININE],
  ["mária márie márii máriu máriou márii", Gender.FEMININE],
  ["katarína kataríny kataríne katarínu katarínou kataríne", Gender.FEMININE],
];

// Forms of first names common today, after which one letter with a dot is an initial: Ján V., Petra X.
export const COMMON_NAMES: ReadonlySet<string> = new Set([
  "ján", "jána", "jánovi", "jánom", "peter", "petra", "petrovi", "petrom", "pavol", "pavla", "pavlovi",
  "pavlom", "juraj", "juraja", "jurajovi", "jurajom", "jozef", "jozefa", "jozefovi", "jozefom", "jakub",
  "jakuba", "jakubovi", "jakubom", "filip", "filipa", "filipovi", "filipom", "štefan", "štefana",
  "štefanovi", "štefanom", "mária", "márie", "márii", "máriu", "máriou", "katarína", "kataríny",
  "kataríne", "katarínu", "katarínou", "mikuláš", "mikuláša", "mikulášovi", "mikulášom",
]);

// kapitola IV: a noun numbered by a Roman numeral after it, read as a cardinal
export const ROMAN_BEFORE: readonly string[] = [
  "kapitola", "kapitoly", "diel", "dielu", "časť", "časti", "ročník", "trieda", "triedy", "etapa", "fáza",
  "model", "modelu", "bratislava", "bratislave", "bratislavy", "košice", "košiciach",
];

// --- Notation: how numbers are written ---

// What an amount is counted by after a slash: 50 €/kg päťdesiat eur za kilogram
const PER: Readonly<Record<string, string>> = {
  h: "za hodinu", "hod.": "za hodinu", kg: "za kilogram", ks: "za kus", l: "za liter",
  "m²": "za štvorcový meter", m2: "za štvorcový meter", "m³": "za kubický meter",
  m3: "za kubický meter", "os.": "za osobu", s: "za sekundu", min: "za minútu", "mes.": "mesačne",
  rok: "ročne", "deň": "za deň", km: "za kilometer", kWh: "za kilowatthodinu",
  MWh: "za megawatthodinu", EUR: "za euro", "€": "za euro", USD: "za dolár",
};

export const NOTATION = notation({
  groupSeparators: "   .", decimalSeparators: ",.", timeSeparators: ":.",
  timeSuffixes: ["hod.", "hod", "h"], currencies: keysOf(CURRENCIES), scales: keysOf(SCALES),
  units: keysOf(UNITS), fractions: true, per: PER,
  codeCues: ["číslo", "čísla", "čísle", "číslom", "číslu", "id"],
  durationCues: ["trv"],
  minuteWords: ["minút", "minúty", "minútach", "min"],
  versions: new Set(["verzia", "verzie", "verziu", "verzii"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "bodka", dot: "bodka", range: " až ", by: "krát", score: " ", minus: "mínus",
  plus: "plus", fraction: " a ", half: " a pol", rating: "z",
  between: new Map([["medzi", " a "]]),
};

// 28.10.2024, 28. 10. 2024, 1. 5.: the year may be left out after a closing dot
export const DATE_FORMAT = dateFormat({
  separators: ".", boundaries: ".,", yearRequired: false, closingSeparator: true, spaced: true,
});

// 0905 123 456 and 905 123 456 after a word of PHONE_WORDS
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[4, 4], [3, 3], [3, 3]], separators: " ", boundaries: "", closing: "" }),
  phoneFormat({ groups: [[3, 3], [3, 3], [3, 3]], separators: " ", boundaries: "", closing: "" }),
];

// Words before a phone number written with spaces, which else reads as a count: telefón 0905 123 456
export const PHONE_WORDS: ReadonlySet<string> = new Set([
  "telefón", "telefónu", "telefónne", "telefónnom", "číslo", "čísle", "čísla", "linka", "linky", "linke",
  "linku", "infolinka", "infolinky", "infolinke", "infolinku", "mobil", "mobilu", "volajte", "zavolajte",
  "sms", "whatsapp", "kontakt",
]);

// 2020 r.: a year with "roku" after it
export const YEAR_SUFFIXES: Keys = ["r."];
export const YEAR_FORMAT = suffixFormat({ space: true, sentenceDot: true });

// 1980s, '80s: osemdesiate roky
export const DECADE_SUFFIXES: Keys = ["s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

// The words before § that put it in the genitive: podľa § 5, v zmysle § 5, ustanovenia § 5 (paragrafu)
const PARAGRAPH_GENITIVE: readonly string[] = ["podľa", "z", "zo", "do", "od", "u", "v", "vo", "o", "na", "po", "pri",
  "k", "ku", "bez", "okrem", "vrátane", "zmysle", "ustanovenia"];

// § in the case of the preposition before it: podľa § 5 (paragrafu), s § 5 (paragrafom)
const PARAGRAPH: readonly Reading[] = [
  { words: "paragrafu", when: afterAny(PARAGRAPH_GENITIVE) },
  { words: "paragrafom", when: afterAny(["s", "so", "pred", "nad", "pod", "medzi"]) },
  "paragraf",
];

// A hashtag: a word after, not closed by another #, and no word right before (#pomoc, but C#)
function beforeTag(context: Context): boolean {
  const head = context.head(), tail = context.tail();
  let end = 0;
  while (end < tail.length && isWord(tail[end])) {
    end++;
  }
  return (head.length === 0 || !isWord(head[head.length - 1])) && isAlpha(tail[0]) && tail[end] !== "#";
}

export const SYMBOLS: Readings = {
  "§§": ["paragrafy"],
  "#": [{ words: "sharp", when: afterNote }, { words: "hashtag", when: beforeTag }],
  "&": ["a"],             "+": ["plus"],            "=": ["rovná sa"],   "%": ["percent"],
  "°": ["stupňov"],       "@": ["zavináč"],         "§": PARAGRAPH,     "×": ["krát"], "÷": ["delené"],
  "€": ["eur"],           "$": ["dolárov"],         "£": ["libier"],     "²": ["na druhú"],
  "³": ["na tretiu"],     "π": ["pí"],              "±": ["plus mínus"], "+/-": ["plus mínus"],
  "‰": ["promile"],       "½": ["polovica"],        "Kč": ["korún"],
  // Per unit after a word: osôb/km²
  "/km²": ["na kilometer štvorcový"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "menšie ako", when: comparesName }, { words: "menej ako", when: beforeValue }],
  ">": [{ words: "väčšie ako", when: comparesName }, { words: "viac ako", when: beforeValue }],
  "≤": [{ words: "menšie alebo rovné", when: comparesName }, { words: "najviac", when: beforeValue }],
  "≥": [{ words: "väčšie alebo rovné", when: comparesName }, { words: "najmenej", when: beforeValue }],
  "~": [{ words: "približne", when: beforeValue }],
  "≈": [{ words: "približne", when: beforeValue }],
  // Only between numbers: B*256, 15*$50
  "*": [{ words: "krát", when: betweenNumbers }],
};

// The readings of an abbreviation which mostly ends a sentence, with its dot when a capitalized word follows: atď. Potom
function closing(words: string): Reading[] {
  return [{ words: `${words}.`, when: beforeName }, words];
}

// The word after it ends with one of given endings (lowercase): sv. Martina
function beforeEnding(endings: readonly string[]): Condition {
  return (context) => {
    const next = toLower(context.after());
    return endings.some((ending) => next.endsWith(ending));
  };
}

// The form of takzvaný agreeing with the words after it: tzv. migračných centier (takzvaných), tzv. sivú zónu
// (takzvanú), v tzv. Bielom dome (takzvanom); takzvane when they don't say
const SO_CALLED_ADJECTIVES: ReadonlyArray<readonly [string, string]> = [
  ["ých", "ých"], ["ych", "ých"], ["ích", "ých"], ["ými", "ými"], ["ymi", "ými"], ["ími", "ými"],
  ["ého", "ého"], ["eho", "ého"], ["ému", "ému"], ["emu", "ému"], ["ým", "ým"], ["ym", "ým"],
  ["ím", "ým"], ["ej", "ej"], ["ou", "ou"], ["iu", "ú"], ["ú", "ú"], ["á", "á"], ["é", "é"],
  ["ý", "ý"],
];

const PLACES: ReadonlySet<string> = new Set(["v", "vo", "na", "o", "po", "pri"]);

function soCalled(context: Context): string {
  const written = context.after();
  let next = toLower(written);
  const before = context.before();
  // A text cut after tzv.: takzvaný, or takzvaných after a genitive plural (jedným zo symbolov tzv.), takzvaného after
  // a noun in the genitive or locative (porušenia, zavedení, príležitosti, začiatku tzv.), takzvaným after an
  // instrumental or stať sa (uznávaným tzv., stal sa tzv.)
  if (written === "") {
    const plural = before === "z" || before === "zo" || before.endsWith("ov") || before.endsWith("ich") ||
      before.endsWith("ých");
    const genitive = before.endsWith("ia") || before.endsWith("í") || before.endsWith("ti") || before.endsWith("ku");
    const instrumental = before.endsWith("ým") || before.startsWith("stal");
    return plural ? "takzvaných" : genitive ? "takzvaného" : instrumental ? "takzvaným" : "takzvaný";
  }
  if (size(next) < 3) {
    return "takzvane";
  }
  // v tzv. sivom pásme: -om after a preposition of place is an adjective's locative, else a noun's instrumental
  if (next.endsWith("om")) {
    return PLACES.has(before) ? "takzvanom" : "takzvaným";
  }
  for (const [ending, form] of SO_CALLED_ADJECTIVES) {
    if (next.endsWith(ending)) {
      return `takzvan${form}`;
    }
  }
  if (isUpper(String.fromCodePoint(written.codePointAt(0)!))) {
    return "takzvaný"; // tzv. Solana Seeker
  }
  // A short word is no noun it agrees with: tzv. pre všetkých, tzv. male to female
  if (size(next) < 5 && !next.endsWith("í")) {
    return "takzvane";
  }
  // A soft adjective says nothing of its gender: the noun after it does (tzv. cudzí kapitál)
  if (next.endsWith("í") && size(context.after(2)) >= 3) {
    next = toLower(context.after(2));
  }
  if (next.endsWith("ov")) {
    return "takzvaných"; // tzv. migrantov
  }
  const points = [...next];
  const last = points[points.length - 1];
  const to = before === "k" || before === "ku";
  return last === "a" ? "takzvaná"
    : last === "u" ? (to ? "takzvanému" : "takzvanú")
    : contains("oeyi", last) ? "takzvané"
    : "takzvaný";
}

// The readings of tzv.: each form when soCalled gives it, capitalized after a capital T
function soCalledReadings(capital: boolean): Reading[] {
  // A callback, not a loop: Hermes shares one binding of a loop's let among the closures made in it
  const readings: Reading[] = ["ý", "á", "é", "ého", "ému", "om", "ým", "ou", "ú", "ej", "ých", "ými"].map((ending) => {
    const form = `takzvan${ending}`;
    return { words: (capital ? "T" : "t") + form.slice(1), when: (context: Context) => soCalled(context) === form };
  });
  readings.push(capital ? "Takzvane" : "takzvane");
  return readings;
}

// After a number: zákon č. 25/2006 Z. z.
function afterNumber(context: Context): boolean {
  const before = context.before();
  return before !== "" && isDigit(String.fromCodePoint(before.codePointAt(before.length - 1)!));
}

// Saints whose names end with -a in the nominative (sv. Anna), unlike the genitive of the others (sv. Martina)
const FEMALE_SAINTS: ReadonlySet<string> = new Set([
  "anna", "ľudmila", "alžbeta", "katarína", "barbora", "mária", "margita", "klára", "terézia", "agáta",
  "helena", "monika", "veronika", "magdaléna", "zdislava",
]);

const SAINT: readonly Reading[] = [
  { words: "svätá", when: (context: Context) => FEMALE_SAINTS.has(toLower(context.after())) },
  { words: "svätému", when: beforeEnding(["ovi"]) },
  { words: "svätým", when: beforeEnding(["om"]) },
  { words: "svätou", when: beforeEnding(["ou"]) },
  { words: "svätej", when: beforeEnding(["y", "e", "i"]) },
  { words: "svätého", when: beforeEnding(["a"]) },
  // A text cut after sv. (obraz sv.): the readers guess the genitive
  { words: "svätého", when: (context: Context) => context.after() === "" },
  { words: "svätú", when: beforeEnding(["u"]) },
  "svätý",
];

// A text cut after a paragraph's number (§ 2 ods., § 19 zák.): the readers read the genitive (odseku, zákona)
// A lettered item of a law: písm. a)
function beforeItem(context: Context): boolean {
  const tail = context.tail();
  let letter = 0;
  while (letter < tail.length && tail[letter] === " ") {
    letter++;
  }
  return letter + 1 < tail.length && isLower(tail[letter]) && tail[letter + 1] === ")";
}

function cutAfterParagraph(context: Context): boolean {
  const number = context.before();
  return context.after() === "" && number !== "" && str(context.head()).endsWith(`§ ${number} `);
}

// ods. after a paragraph in the genitive: podľa § 86 ods. 2 (paragrafu osemdesiatšesť odseku dva)
function afterGenitiveParagraph(context: Context): boolean {
  const head = str(context.head());
  const mark = head.lastIndexOf("§");
  const number = mark < 0 ? "" : head.slice(mark + 1);
  if (![...number].some(isDigit) || ![...number].every((c) => c === " " || isDigit(c))) {
    return false;
  }
  const word = head.slice(0, mark).replace(/ +$/, "").split(" ").pop()!;
  return PARAGRAPH_GENITIVE.includes(toLower(word));
}

// The form of storočie that stor. after an ordinal takes, from the word before the ordinal (past a coordinated one: v
// 8. a 9. stor.): v 6. stor. (storočí), zo 7. stor. and z konca 17. stor. (storočia), (17. stor. (storočie)
const CENTURY_FORMS = ["storočie", "storočia", "storočiu", "storočie", "storočím", "storočí"];

function century(context: Context): string {
  const ordinal = context.before();
  if (ordinal === "" || ![...ordinal].every(isDigit)) {
    return "";
  }
  const k = context.before(2) === "a" || context.before(2) === "až" ? 4 : 2;
  const words = lastWords(context.head(), k);
  if (words.length < k || words[words.length + 1 - k][0] === "(") {
    return CENTURY_FORMS[0];
  }
  const word = context.before(k);
  if (word === "v" || word === "vo" || word === "na" || word === "o" || word === "po" || word === "pri") {
    return CENTURY_FORMS[5];
  }
  return CENTURY_FORMS[PREPOSITION_CASES.get(word) ?? Case.GENITIVE];
}

// st. only after an ordinal (18. st.), as 4 st. is degrees
function centuryReadings(ordinal = false): Reading[] {
  return ["storočie", "storočia", "storočiu", "storočím", "storočí"].map((form) => ({
    words: form,
    when: (context: Context) => century(context) === form && (!ordinal || str(context.head()).replace(/ +$/, "").endsWith(".")),
  }));
}

// s. after a number of pages, before ISBN or the next entry of a list: 404 s. ISBN (štyristoštyri strán), 4 s. *
function pages(context: Context): string {
  const number = context.before();
  const tail = context.tail();
  let start = 0;
  while (start < tail.length && tail[start] === " ") {
    start++;
  }
  if (
    number === "" ||
    size(number) > 6 ||
    ![...number].every(isDigit) ||
    !(tail[start] === "*" || context.after() === "ISBN")
  ) {
    return "";
  }
  const n = Number(number);
  return n === 1 ? "strana" : n >= 2 && n <= 4 ? "strany" : "strán";
}

function pageReadings(): Reading[] {
  return ["strana", "strany", "strán"].map((form) => ({
    words: form,
    when: (context: Context) => pages(context) === form,
  }));
}

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "číslo", when: beforeNumber }],
    "No.": [{ words: "číslo", when: beforeNumber }],
    // Before a number only: č. 5
    "č.": [{ words: "číslo", when: beforeNumber }],
    "Č.": [{ words: "Číslo", when: beforeNumber }],
    "str.": [{ words: "strana", when: beforeNumber }],
    "s.": [...pageReadings(), { words: "strana", when: beforeNumber }],
    s: pageReadings(),
    "ods.": [
      { words: "odseku", when: cutAfterParagraph },
      { words: "odseku", when: afterGenitiveParagraph },
      { words: "odsek", when: beforeNumber },
    ],
    "zák.": [{ words: "zákona", when: cutAfterParagraph }],
    "písm.": [{ words: "písmeno", when: beforeName }, { words: "písmeno", when: beforeItem }],
    "r.": [{ words: "roku", when: beforeNumber }],
    // After an ordinal: 19. stor.
    "stor.": centuryReadings(),
    "st.": centuryReadings(true),
    // Before a name: Ing. Novák, sv. Martina
    "Ing.": [{ words: "inžinier", when: beforeName }, "inžinier"],
    "Mgr.": [{ words: "magister", when: beforeName }],
    "MUDr.": [{ words: "doktor", when: beforeName }],
    "JUDr.": [{ words: "doktor", when: beforeName }],
    "PhDr.": [{ words: "doktor", when: beforeName }],
    "RNDr.": [{ words: "doktor", when: beforeName }],
    "MVDr.": [{ words: "doktor", when: beforeName }],
    "PaedDr.": [{ words: "doktor", when: beforeName }],
    "Bc.": [{ words: "bakalár", when: beforeName }],
    "doc.": [{ words: "docent", when: beforeName }],
    "prof.": [{ words: "profesor", when: beforeName }],
    "Prof.": [{ words: "Profesor", when: beforeName }],
    "sv.": SAINT,
    "ul.": ["ulica"],
    "nám.": ["námestie"],
    "tel.": ["telefón"],
    // Anywhere
    "napr.": ["napríklad"],
    "Napr.": ["Napríklad"],
    "tj.": ["to jest"],
    "t. j.": ["to jest"],
    "tzn.": ["to znamená"],
    "tzv.": soCalledReadings(false),
    "Tzv.": soCalledReadings(true),
    "Z. z.": [{ words: "Zbierky zákonov", when: afterNumber }],
    "Z.z.": [{ words: "Zbierky zákonov", when: afterNumber }],
    "p. a.": ["ročne"],
    // za MWh: a unit without a number
    "MWh": [{ words: "megawatthodinu", when: afterAny(["za", "na"]) }],
    "kWh": [{ words: "kilowatthodinu", when: afterAny(["za", "na"]) }],
    // bol /h: a unit whose number was lost
    "/h": ["za hodinu"],
    "/s": ["za sekundu"],
    "atď.": closing("a tak ďalej"),
    "a pod.": closing("a podobne"),
    "resp.": ["respektíve"],
    "popr.": ["poprípade"],
    "príp.": ["prípadne"],
    "vrát.": ["vrátane"],
    "cca": ["približne"],
    "cca.": ["približne"],
    "Cca": ["Približne"],
    "Cca.": ["Približne"],
    "vs.": ["versus"],
    "SEČ": ["stredoeurópskeho času"],
    "SELČ": ["stredoeurópskeho letného času"],
    "pozn. red.": ["poznámka redakcie"],
    "pozn.": ["poznámka"],
    "pred n. l.": closing("pred naším letopočtom"),
    "pr. n. l.": closing("pred naším letopočtom"),
    "n. l.": closing("nášho letopočtu"),
    "pred Kr.": closing("pred Kristom"),
    "pr. Kr.": closing("pred Kristom"),
    "vyd.": ["vydanie"],
    "Vyd.": ["Vydanie"],
    "obj.": ["objemových"],
    "s. str.": ["sensu stricto"],
    "j. g. š.": closing("južnej geografickej šírky"),
    "s. g. š.": closing("severnej geografickej šírky"),
    "v. g. d.": closing("východnej geografickej dĺžky"),
    "z. g. d.": closing("západnej geografickej dĺžky"),
    "j.g.š.": closing("južnej geografickej šírky"),
    "s.g.š.": closing("severnej geografickej šírky"),
    "v.g.d.": closing("východnej geografickej dĺžky"),
    "z.g.d.": closing("západnej geografickej dĺžky"),
    "jzš.": closing("južnej zemepisnej šírky"),
    "szš.": closing("severnej zemepisnej šírky"),
    "vzd.": closing("východnej zemepisnej dĺžky"),
    "zzd.": closing("západnej zemepisnej dĺžky"),
    "po Kr.": closing("po Kristovi"),
    "a. s.": closing("akciová spoločnosť"),
    "s. r. o.": closing("spoločnosť s ručením obmedzeným"),
    "spol. s r. o.": closing("spoločnosť s ručením obmedzeným"),
  },
  web: { dot: "bodka", at: "zavináč", slash: "lomka", hyphen: "pomlčka", underscore: "podčiarkovník", backslash: "spätná lomka", colon: "dvojbodka", tilde: "tilda",
    digits: ["nula", "jeden", "dva", "tri", "štyri", "päť", "šesť", "sedem", "osem", "deväť"],
    domains: new Set(["sk", "cz"]),
  },
  closing: new Set([
    "atď.", "a pod.", "pred n. l.", "pr. n. l.", "n. l.", "pred Kr.", "pr. Kr.", "po Kr.", "a. s.", "s. r. o.",
    "spol. s r. o.", "j. g. š.", "s. g. š.", "v. g. d.", "z. g. d.", "j.g.š.", "s.g.š.", "v.g.d.", "z.g.d.", "jzš.",
    "szš.", "vzd.", "zzd.",
  ]),
};
