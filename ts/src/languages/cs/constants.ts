import { dateFormat, keysOf, notation, phoneFormat, suffixFormat } from "../../numbers/formats.ts";
import type { Characters } from "../../steps/normalize.ts";
import type { Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import { afterAny, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Condition, type Reading, type Readings, afterNote } from "../../text/readings.ts";
import type { Keys } from "../../text/scan.ts";
import { contains, size, toLower } from "../../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isUpper, isWord } from "../../text/unicode.ts";
import { Case, Gender, type Joiners } from "../grammar.ts";

// A noun's forms after a number, singular then plural, each in the order of Case, its gender, and whether it names
// a living being (which takes jednoho in the accusative: viděl jednoho hráče)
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

// A hard masculine noun from its stem: metr, metru, metry, metrů.
function masculine(s: string): Noun {
  return {
    singular: [s, `${s}u`, `${s}u`, s, `${s}em`, `${s}u`],
    plural: [`${s}y`, `${s}ů`, `${s}ům`, `${s}y`, `${s}y`, `${s}ech`],
    gender: Gender.MASCULINE,
  };
}

// A hard feminine noun from its stem: hodina, hodině, hodin.
export function feminine(s: string): Noun {
  return {
    singular: [`${s}a`, `${s}y`, `${s}ě`, `${s}u`, `${s}ou`, `${s}ě`],
    plural: [`${s}y`, s, `${s}ám`, `${s}y`, `${s}ami`, `${s}ách`],
    gender: Gender.FEMININE,
  };
}

// A noun followed by words that don't inflect: stupeň Celsia, kilometr za hodinu
function followed(base: Noun, words: string): Noun {
  return {
    singular: base.singular.map((form) => `${form} ${words}`),
    plural: base.plural.map((form) => `${form} ${words}`),
    gender: base.gender,
  };
}

// A noun with an adjective after it, from the adjective's twelve forms: metr čtvereční, metrů čtverečních
function qualified(base: Noun, adjective: string): Noun {
  const forms = noun(adjective, base.gender);
  return {
    singular: base.singular.map((form, c) => `${form} ${forms.singular[c]}`),
    plural: base.plural.map((form, c) => `${form} ${forms.plural[c]}`),
    gender: base.gender,
  };
}

// --- Number words ---

export const ZERO = ["nula", "nuly", "nule", "nulu", "nulou", "nule"] as const;

// "1" by gender (masculine, feminine, neuter), each in the order of Case
export const ONE = [
  ["jeden", "jednoho", "jednomu", "jeden", "jedním", "jednom"],
  ["jedna", "jedné", "jedné", "jednu", "jednou", "jedné"],
  ["jedno", "jednoho", "jednomu", "jedno", "jedním", "jednom"],
] as const;

// 2, 3 and 4 in the order of Case (2 in the nominative and accusative is masculine: dvě otherwise)
export const FEW = [
  ["dva", "dvou", "dvěma", "dva", "dvěma", "dvou"],
  ["tři", "tří", "třem", "tři", "třemi", "třech"],
  ["čtyři", "čtyř", "čtyřem", "čtyři", "čtyřmi", "čtyřech"],
] as const;

// From 5 to 19 and the tens: the nominative and accusative, then the form of every other case
export const ONES = [
  ["", ""], ["", ""], ["", ""], ["", ""], ["", ""],
  ["pět", "pěti"],           ["šest", "šesti"],         ["sedm", "sedmi"],         ["osm", "osmi"],
  ["devět", "devíti"],       ["deset", "deseti"],       ["jedenáct", "jedenácti"], ["dvanáct", "dvanácti"],
  ["třináct", "třinácti"],   ["čtrnáct", "čtrnácti"],   ["patnáct", "patnácti"],   ["šestnáct", "šestnácti"],
  ["sedmnáct", "sedmnácti"], ["osmnáct", "osmnácti"],   ["devatenáct", "devatenácti"],
] as const;

export const TENS = [
  ["", ""], ["", ""], ["dvacet", "dvaceti"], ["třicet", "třiceti"], ["čtyřicet", "čtyřiceti"],
  ["padesát", "padesáti"], ["šedesát", "šedesáti"], ["sedmdesát", "sedmdesáti"], ["osmdesát", "osmdesáti"],
  ["devadesát", "devadesáti"],
] as const;

export const HUNDRED = ["sto", "sta", "stu", "sto", "stem", "stu"] as const;

export const THOUSAND = noun("tisíc tisíce tisíci tisíc tisícem tisíci tisíce tisíc tisícům tisíce tisíci tisících", Gender.MASCULINE);
export const MILLION = noun("milion milionu milionu milion milionem milionu miliony milionů milionům miliony miliony milionech", Gender.MASCULINE);
export const BILLION = feminine("miliard");
export const TRILLION = noun("bilion bilionu bilionu bilion bilionem bilionu biliony bilionů bilionům biliony biliony bilionech", Gender.MASCULINE);

// Ordinals in the masculine nominative; one in -ý takes hard endings, one in -í soft ones
export const ORDINAL_ONES = [
  "nultý",      "první",      "druhý",      "třetí",       "čtvrtý",     "pátý",      "šestý",
  "sedmý",      "osmý",       "devátý",     "desátý",      "jedenáctý",  "dvanáctý",  "třináctý",
  "čtrnáctý",   "patnáctý",   "šestnáctý",  "sedmnáctý",   "osmnáctý",   "devatenáctý",
] as const;

export const ORDINAL_TENS = [
  "", "", "dvacátý", "třicátý", "čtyřicátý", "padesátý", "šedesátý", "sedmdesátý", "osmdesátý", "devadesátý",
] as const;

export const ORDINAL_HUNDREDS = [
  "", "stý", "dvoustý", "třístý", "čtyřstý", "pětistý", "šestistý", "sedmistý", "osmistý", "devítistý",
] as const;

// Adjective endings, hard (-ý) then soft (-í): masculine, feminine, neuter, and plural (neuter: šedesátá léta), each in
// the order of Case
export const ORDINAL_ENDINGS = [
  [["ý", "ého", "ému", "ý", "ým", "ém"],
   ["á", "é", "é", "ou", "ou", "é"],
   ["é", "ého", "ému", "é", "ým", "ém"],
   ["á", "ých", "ým", "á", "ými", "ých"]],
  [["í", "ího", "ímu", "í", "ím", "ím"],
   ["í", "í", "í", "í", "í", "í"],
   ["í", "ího", "ímu", "í", "ím", "ím"],
   ["í", "ích", "ím", "í", "ími", "ích"]],
] as const;

// The forms of 1 to 4 inside a compound word: jednoletý, dvoudenní, třímístný, čtyřhra
export const COMBINING = ["", "jedno", "dvou", "tří", "čtyř"] as const;

export const DIGITS = ["nula", "jedna", "dva", "tři", "čtyři", "pět", "šest", "sedm", "osm", "devět"] as const;

// Denominators of fractions: a feminine stem (třetina, dvě třetiny, pět třetin)
export const DENOMINATORS = [
  "", "", "polovin", "třetin", "čtvrtin", "pětin", "šestin", "sedmin", "osmin", "devítin", "desetin",
] as const;

// Months in the order of Case: leden, ledna, lednu, leden, lednem, lednu
export const MONTHS = [
  ["leden", "ledna", "lednu", "leden", "lednem", "lednu"],
  ["únor", "února", "únoru", "únor", "únorem", "únoru"],
  ["březen", "března", "březnu", "březen", "březnem", "březnu"],
  ["duben", "dubna", "dubnu", "duben", "dubnem", "dubnu"],
  ["květen", "května", "květnu", "květen", "květnem", "květnu"],
  ["červen", "června", "červnu", "červen", "červnem", "červnu"],
  ["červenec", "července", "červenci", "červenec", "červencem", "červenci"],
  ["srpen", "srpna", "srpnu", "srpen", "srpnem", "srpnu"],
  ["září", "září", "září", "září", "zářím", "září"],
  ["říjen", "října", "říjnu", "říjen", "říjnem", "říjnu"],
  ["listopad", "listopadu", "listopadu", "listopad", "listopadem", "listopadu"],
  ["prosinec", "prosince", "prosinci", "prosinec", "prosincem", "prosinci"],
] as const;

// --- Nouns counted by numbers ---

const KORUNA = feminine("korun");
const HALER = noun("haléř haléře haléři haléř haléřem haléři haléře haléřů haléřům haléře haléři haléřích", Gender.MASCULINE);
const EURO = noun("euro eura euru euro eurem euru eura eur eurům eura eury eurech", Gender.NEUTER);
const DOLLAR = masculine("dolar");
const CENT = masculine("cent");
// USD: americký dolar, amerických dolarů
const US_DOLLAR: Noun = {
  singular: ["americký dolar", "amerického dolaru", "americkému dolaru", "americký dolar", "americkým dolarem", "americkém dolaru"],
  plural: ["americké dolary", "amerických dolarů", "americkým dolarům", "americké dolary", "americkými dolary", "amerických dolarech"],
  gender: Gender.MASCULINE,
};
const ZLOTY = noun("zlatý zlatého zlatému zlatý zlatým zlatém zlaté zlatých zlatým zlaté zlatými zlatých", Gender.MASCULINE);
const POUND = noun("libra libry libře libru librou libře libry liber librám libry librami librách", Gender.FEMININE);
export const PERCENT = noun("procento procenta procentu procento procentem procentu procenta procent procentům procenta procenty procentech", Gender.NEUTER);
export const HOUR = feminine("hodin");
const MINUTE = feminine("minut");
export const SECOND = feminine("sekund");
export const ARC_SECOND = feminine("vteřin");
const DEGREE = noun("stupeň stupně stupni stupeň stupněm stupni stupně stupňů stupňům stupně stupni stupních", Gender.MASCULINE);

const SQUARE = "čtvereční čtverečního čtverečnímu čtvereční čtverečním čtverečním čtvereční čtverečních čtverečním čtvereční čtverečními čtverečních";
const CUBIC = "krychlový krychlového krychlovému krychlový krychlovým krychlovém krychlové krychlových krychlovým krychlové krychlovými krychlových";

export const CURRENCIES: Readonly<Record<string, Noun>> = {
  "¢": CENT,
  "Kč": KORUNA, "CZK": KORUNA, "€": EURO, "EUR": EURO, "$": DOLLAR, "US$": DOLLAR, "USD": US_DOLLAR, "zl.": ZLOTY,
  "£": POUND, "GBP": POUND, "CHF": masculine("frank"), "¥": masculine("jen"), "JPY": masculine("jen"),
};

// The hundredth of a currency: 249,50 Kč dvě stě čtyřicet devět korun padesát haléřů
export const HUNDREDTHS: ReadonlyMap<string, Noun> = new Map([
  ["Kč", HALER], ["CZK", HALER], ["€", CENT], ["EUR", CENT], ["$", CENT], ["US$", CENT], ["USD", CENT],
]);

export const SCALES: Readonly<Record<string, Noun>> = {
  "tis.": THOUSAND, "mil.": MILLION, "mld.": BILLION, "mld": BILLION,
  // 40 milion nahrávek: a scale written in the singular after a larger count, read in its form (čtyřicet milionů)
  "milion": MILLION, "milión": MILLION, "miliarda": BILLION,
};

// Scales written out after an amount with its currency before it: $15.5bn, £60 milionů, $1,2 miliard
export const SCALE_WORDS: Readonly<Record<string, Noun>> = {
  "bn": BILLION, "million": MILLION, "billion": BILLION, "milion": MILLION, "milionu": MILLION,
  "miliony": MILLION, "milionů": MILLION, "milión": MILLION, "miliónů": MILLION,
  "miliarda": BILLION, "miliardy": BILLION, "miliard": BILLION,
};

export const UNITS: Readonly<Record<string, Noun>> = {
  "mAh": feminine("miliampérhodin"),
  "x": noun("krát krát krát krát krát krát krát krát krát krát krát krát", Gender.MASCULINE),
  "°F": followed(DEGREE, "Fahrenheita"), "s": SECOND,
  "km": masculine("kilometr"), "m": masculine("metr"), "cm": masculine("centimetr"),
  "mm": masculine("milimetr"), "m²": qualified(masculine("metr"), SQUARE),
  "m2": qualified(masculine("metr"), SQUARE), "km²": qualified(masculine("kilometr"), SQUARE),
  "km2": qualified(masculine("kilometr"), SQUARE), "m³": qualified(masculine("metr"), CUBIC),
  "m3": qualified(masculine("metr"), CUBIC), "ha": masculine("hektar"),
  "kg": masculine("kilogram"), "g": masculine("gram"), "mg": masculine("miligram"),
  "µg": masculine("mikrogram"), "μg": masculine("mikrogram"), "t": feminine("tun"),
  "l": masculine("litr"), "ml": masculine("mililitr"), "W": masculine("watt"),
  "kW": masculine("kilowatt"), "MW": masculine("megawatt"), "GW": masculine("gigawatt"),
  "kWh": feminine("kilowatthodin"), "MWh": feminine("megawatthodin"), "GWh": feminine("gigawatthodin"),
  "V": masculine("volt"), "kV": masculine("kilovolt"), "Hz": masculine("hertz"),
  "MB": masculine("megabajt"), "GB": masculine("gigabajt"), "TB": masculine("terabajt"),
  "dB": masculine("decibel"), "Torr": masculine("torr"), "px": masculine("pixel"), "pix": masculine("pixel"), "Mpx": masculine("megapixel"),
  "km/h": followed(masculine("kilometr"), "za hodinu"),
  "m/s": followed(masculine("metr"), "za sekundu"),
  "°C": followed(DEGREE, "Celsia"), "° C": followed(DEGREE, "Celsia"), "°": DEGREE,
  "h": HOUR, "min": MINUTE, "min.": MINUTE, "ks": masculine("kus"),
};

// Nouns an ordinal agrees with, in the singular: 48. kole, 4. řady, 19. století
export const ORDINAL_NOUNS: readonly Noun[] = [
  feminine("minut"), feminine("řad"), feminine("sezon"), feminine("sezón"), feminine("etap"), feminine("vln"),
  feminine("tříd"), feminine("třetin"), feminine("kapitol"), feminine("epizod"),
  noun("liga ligy lize ligu ligou lize - - - - - -", Gender.FEMININE),
  noun("válka války válce válku válkou válce - - - - - -", Gender.FEMININE),
  noun("příčka příčky příčce příčku příčkou příčce - - - - - -", Gender.FEMININE),
  noun("republika republiky republice republiku republikou republice - - - - - -", Gender.FEMININE),
  noun("dávka dávky dávce dávku dávkou dávce - - - - - -", Gender.FEMININE),
  noun("část části části část částí části - - - - - -", Gender.FEMININE),
  noun("kategorie kategorie kategorii kategorii kategorií kategorii - - - - - -", Gender.FEMININE),
  noun("pozice pozice pozici pozici pozicí pozici - - - - - -", Gender.FEMININE),
  noun("divize divize divizi divizi divizí divizi - - - - - -", Gender.FEMININE),
  noun("verze verze verzi verzi verzí verzi - - - - - -", Gender.FEMININE),
  noun("série série sérii sérii sérií sérii - - - - - -", Gender.FEMININE),
  noun("fáze fáze fázi fázi fází fázi - - - - - -", Gender.FEMININE),
  noun("generace generace generaci generaci generací generaci - - - - - -", Gender.FEMININE),
  noun("ročník ročníku ročníku ročník ročníkem ročníku - - - - - -", Gender.MASCULINE),
  noun("den dne dni den dnem dni - - - - - -", Gender.MASCULINE),
  noun("týden týdne týdnu týden týdnem týdnu - - - - - -", Gender.MASCULINE),
  noun("rok roku roku rok rokem roce - - - - - -", Gender.MASCULINE),
  noun("zápas zápasu zápasu zápas zápasem zápase - - - - - -", Gender.MASCULINE),
  noun("stupeň stupně stupni stupeň stupněm stupni - - - - - -", Gender.MASCULINE),
  noun("díl dílu dílu díl dílem dílu - - - - - -", Gender.MASCULINE),
  noun("poločas poločasu poločasu poločas poločasem poločase - - - - - -", Gender.MASCULINE),
  noun("set setu setu set setem setu - - - - - -", Gender.MASCULINE),
  noun("měsíc měsíce měsíci měsíc měsícem měsíci - - - - - -", Gender.MASCULINE),
  noun("článek článku článku článek článkem článku - - - - - -", Gender.MASCULINE),
  noun("odstavec odstavce odstavci odstavec odstavcem odstavci - - - - - -", Gender.MASCULINE),
  noun("bod bodu bodu bod bodem bodu - - - - - -", Gender.MASCULINE),
  noun("závod závodu závodu závod závodem závodě - - - - - -", Gender.MASCULINE),
  noun("turnaj turnaje turnaji turnaj turnajem turnaji - - - - - -", Gender.MASCULINE),
  noun("pokus pokusu pokusu pokus pokusem pokusu - - - - - -", Gender.MASCULINE),
  noun("kolo kola kolu kolo kolem kole - - - - - -", Gender.NEUTER),
  noun("předkolo předkola předkolu předkolo předkolem předkole - - - - - -", Gender.NEUTER),
  noun("místo místa místu místo místem místě - - - - - -", Gender.NEUTER),
  noun("patro patra patru patro patrem patře - - - - - -", Gender.NEUTER),
  noun("století století století století stoletím století - - - - - -", Gender.NEUTER),
  noun("výročí výročí výročí výročí výročím výročí - - - - - -", Gender.NEUTER),
  noun("pololetí pololetí pololetí pololetí pololetím pololetí - - - - - -", Gender.NEUTER),
  noun("čtvrtletí čtvrtletí čtvrtletí čtvrtletí čtvrtletím čtvrtletí - - - - - -", Gender.NEUTER),
  noun("vydání vydání vydání vydání vydáním vydání - - - - - -", Gender.NEUTER),
  noun("utkání utkání utkání utkání utkáním utkání - - - - - -", Gender.NEUTER),
  noun("období období období období obdobím období - - - - - -", Gender.NEUTER),
  noun("zasedání zasedání zasedání zasedání zasedáním zasedání - - - - - -", Gender.NEUTER),
  noun("mistrovství mistrovství mistrovství mistrovství mistrovstvím mistrovství - - - - - -", Gender.NEUTER),
  noun("pokračování pokračování pokračování pokračování pokračováním pokračování - - - - - -", Gender.NEUTER),
];

// The forms of "léta" after a decade: 90. let devadesátých let, v 90. letech
export const YEARS = noun("- - - - - - léta let letům léta lety letech", Gender.NEUTER);

// Nouns with no singular, which an ordinal agrees with in the plural: 54. narozenin (padesátých čtvrtých narozenin)
export const PLURAL_NOUNS: readonly Noun[] = [
  noun("- - - - - - narozeniny narozenin narozeninám narozeniny narozeninami narozeninách", Gender.FEMININE),
];

// Days of the week between two listed dates: od soboty 8. do středy 12. června
export const WEEKDAYS: ReadonlySet<string> = new Set([
  "pondělí", "úterý", "středa", "středy", "středu", "čtvrtek", "čtvrtka", "pátek", "pátku", "sobota",
  "soboty", "sobotu", "neděle", "neděli",
]);

// Starts of words of odds and ratios, which make 2,5:1 a ratio (dvě celé pět ku jedné) rather than a score
export const RATIO_WORDS: Keys = ["kurz", "šance", "poměr"];

// Starts of nouns whose gender the number before them agrees with (1 and 2), beyond what their endings say
export const NOUN_STEMS: ReadonlyArray<readonly [string, Gender]> = [
  ["kilometr", Gender.MASCULINE], ["kilogram", Gender.MASCULINE], ["lid", Gender.MASCULINE],
  ["korun", Gender.FEMININE],  ["hodin", Gender.FEMININE],  ["minut", Gender.FEMININE],
  ["sekund", Gender.FEMININE], ["miliard", Gender.FEMININE], ["tun", Gender.FEMININE],
  ["žen", Gender.FEMININE],    ["osob", Gender.FEMININE],   ["stran", Gender.FEMININE],
  ["firm", Gender.FEMININE],   ["země", Gender.FEMININE],   ["škol", Gender.FEMININE],
  ["dět", Gender.FEMININE],    ["věc", Gender.FEMININE],    ["noc", Gender.FEMININE],
  ["medail", Gender.FEMININE], ["branky", Gender.FEMININE], ["brank", Gender.FEMININE],
  ["třetin", Gender.FEMININE], ["čtvrtin", Gender.FEMININE], ["polovin", Gender.FEMININE],
  ["sezon", Gender.FEMININE],  ["sezón", Gender.FEMININE],  ["etap", Gender.FEMININE],
  ["lig", Gender.FEMININE],    ["skupin", Gender.FEMININE], ["akci", Gender.FEMININE],
  ["cen", Gender.FEMININE],    ["výhr", Gender.FEMININE],   ["prohr", Gender.FEMININE],
  ["porážk", Gender.FEMININE], ["míle", Gender.FEMININE],   ["libr", Gender.FEMININE],
  ["proc", Gender.NEUTER],     ["eur", Gender.NEUTER],      ["míst", Gender.NEUTER],
  ["kol", Gender.NEUTER],      ["měst", Gender.NEUTER],     ["aut", Gender.NEUTER],
  ["vozid", Gender.NEUTER],    ["letad", Gender.NEUTER],    ["slov", Gender.NEUTER],
  ["dítě", Gender.NEUTER],     ["stolet", Gender.NEUTER],   ["výročí", Gender.NEUTER],
  ["utkání", Gender.NEUTER],   ["kila", Gender.NEUTER],      ["vejc", Gender.NEUTER],
  ["tisíc", Gender.MASCULINE], ["milion", Gender.MASCULINE], ["měsíc", Gender.MASCULINE],
  ["kilo", Gender.NEUTER],
];

// Nouns numbers count, generated from a table of their forms that two models wrote and agreed on (a third judged
// where they didn't): the noun after a number tells it its gender and case
export const NOUNS: readonly Noun[] = [
  noun("adresa adresy adrese adresu adresou adrese adresy adres adresám adresy adresami adresách", Gender.FEMININE),
  noun("asistence asistence asistenci asistenci asistencí asistenci asistence asistencí asistencím asistence asistencemi asistencích", Gender.FEMININE),
  noun("auto auta autu auto autem autě auta aut autům auta auty autech", Gender.NEUTER),
  noun("automobil automobilu automobilu automobil automobilem automobilu automobily automobilů automobilům automobily automobily automobilech", Gender.MASCULINE),
  noun("bilion bilionu bilionu bilion bilionem bilionu biliony bilionů bilionům biliony biliony bilionech", Gender.MASCULINE),
  noun("bit bitu bitu bit bitem bitu bity bitů bitům bity bity bitech", Gender.MASCULINE),
  noun("bod bodu bodu bod bodem bodu body bodů bodům body body bodech", Gender.MASCULINE),
  noun("branka branky brance branku brankou brance branky branek brankám branky brankami brankách", Gender.FEMININE),
  noun("budova budovy budově budovu budovou budově budovy budov budovám budovy budovami budovách", Gender.FEMININE),
  noun("byt bytu bytu byt bytem bytu byty bytů bytům byty byty bytech", Gender.MASCULINE),
  noun("cent centu centu cent centem centu centy centů centům centy centy centech", Gender.MASCULINE),
  noun("centimetr centimetru centimetru centimetr centimetrem centimetru centimetry centimetrů centimetrům centimetry centimetry centimetrech", Gender.MASCULINE),
  noun("cestující cestujícího cestujícímu cestujícího cestujícím cestujícím cestující cestujících cestujícím cestující cestujícími cestujících", Gender.MASCULINE, true),
  noun("civilista civilisty civilistovi civilistu civilistou civilistovi civilisté civilistů civilistům civilisty civilisty civilistech", Gender.MASCULINE, true),
  noun("den dne dni den dnem dni dny dní dnům dny dny dnech", Gender.MASCULINE),
  noun("divák diváka divákovi diváka divákem divákovi diváci diváků divákům diváky diváky divácích", Gender.MASCULINE, true),
  noun("dolar dolaru dolaru dolar dolarem dolaru dolary dolarů dolarům dolary dolary dolarech", Gender.MASCULINE),
  noun("domácnost domácnosti domácnosti domácnost domácností domácnosti domácnosti domácností domácnostem domácnosti domácnostmi domácnostech", Gender.FEMININE),
  noun("doskok doskoku doskoku doskok doskokem doskoku doskoky doskoků doskokům doskoky doskoky doskocích", Gender.MASCULINE),
  noun("dron dronu dronu dron dronem dronu drony dronů dronům drony drony dronech", Gender.MASCULINE),
  noun("druh druhu druhu druh druhem druhu druhy druhů druhům druhy druhy druzích", Gender.MASCULINE),
  noun("díl dílu dílu díl dílem dílu díly dílů dílům díly díly dílech", Gender.MASCULINE),
  noun("dílo díla dílu dílo dílem díle díla děl dílům díla díly dílech", Gender.NEUTER),
  noun("dítě dítěte dítěti dítě dítětem dítěti děti dětí dětem děti dětmi dětech", Gender.NEUTER),
  noun("dům domu domu dům domem domě domy domů domům domy domy domech", Gender.MASCULINE),
  noun("epizoda epizody epizodě epizodu epizodou epizodě epizody epizod epizodám epizody epizodami epizodách", Gender.FEMININE),
  noun("euro eura euru euro eurem euru eura eur eurům eura eury eurech", Gender.NEUTER),
  noun("europoslanec europoslance europoslanci europoslance europoslancem europoslanci europoslanci europoslanců europoslancům europoslance europoslanci europoslancích", Gender.MASCULINE, true),
  noun("fanoušek fanouška fanouškovi fanouška fanouškem fanouškovi fanoušci fanoušků fanouškům fanoušky fanoušky fanoušcích", Gender.MASCULINE, true),
  noun("film filmu filmu film filmem filmu filmy filmů filmům filmy filmy filmech", Gender.MASCULINE),
  noun("firma firmy firmě firmu firmou firmě firmy firem firmám firmy firmami firmách", Gender.FEMININE),
  noun("fotografie fotografie fotografii fotografii fotografií fotografii fotografie fotografií fotografiím fotografie fotografiemi fotografiích", Gender.FEMININE),
  noun("gram gramu gramu gram gramem gramu gramy gramů gramům gramy gramy gramech", Gender.MASCULINE),
  noun("gól gólu gólu gól gólem gólu góly gólů gólům góly góly gólech", Gender.MASCULINE),
  noun("haléř haléře haléři haléř haléřem haléři haléře haléřů haléřům haléře haléři haléřích", Gender.MASCULINE),
  noun("hasič hasiče hasičovi hasiče hasičem hasičovi hasiči hasičů hasičům hasiče hasiči hasičích", Gender.MASCULINE, true),
  noun("hektar hektaru hektaru hektar hektarem hektaru hektary hektarů hektarům hektary hektary hektarech", Gender.MASCULINE),
  noun("hlas hlasu hlasu hlas hlasem hlasu hlasy hlasů hlasům hlasy hlasy hlasech", Gender.MASCULINE),
  noun("hodina hodiny hodině hodinu hodinou hodině hodiny hodin hodinám hodiny hodinami hodinách", Gender.FEMININE),
  noun("host hosta hostu hosta hostem hostu hosté hostů hostům hosty hosty hostech", Gender.MASCULINE, true),
  noun("hráč hráče hráčovi hráče hráčem hráčovi hráči hráčů hráčům hráče hráči hráčích", Gender.MASCULINE, true),
  noun("jedinec jedince jedinci jedince jedincem jedinci jedinci jedinců jedincům jedince jedinci jedincích", Gender.MASCULINE, true),
  noun("jednotka jednotky jednotce jednotku jednotkou jednotce jednotky jednotek jednotkám jednotky jednotkami jednotkách", Gender.FEMININE),
  noun("jezdec jezdce jezdci jezdce jezdcem jezdci jezdci jezdců jezdcům jezdce jezdci jezdcích", Gender.MASCULINE, true),
  noun("kapela kapely kapele kapelu kapelou kapele kapely kapel kapelám kapely kapelami kapelách", Gender.FEMININE),
  noun("kilo kila kilu kilo kilem kilu kila kil kilům kila kily kilech", Gender.NEUTER),
  noun("kilogram kilogramu kilogramu kilogram kilogramem kilogramu kilogramy kilogramů kilogramům kilogramy kilogramy kilogramech", Gender.MASCULINE),
  noun("kilometr kilometru kilometru kilometr kilometrem kilometru kilometry kilometrů kilometrům kilometry kilometry kilometrech", Gender.MASCULINE),
  noun("kilowatt kilowattu kilowattu kilowatt kilowattem kilowattu kilowatty kilowattů kilowattům kilowatty kilowatty kilowattech", Gender.MASCULINE),
  noun("klient klienta klientovi klienta klientem klientovi klienti klientů klientům klienty klienty klientech", Gender.MASCULINE, true),
  noun("klub klubu klubu klub klubem klubu kluby klubů klubům kluby kluby klubech", Gender.MASCULINE),
  noun("kniha knihy knize knihu knihou knize knihy knih knihám knihy knihami knihách", Gender.FEMININE),
  noun("kolo kola kolu kolo kolem kole kola kol kolům kola koly kolech", Gender.NEUTER),
  noun("kopie kopie kopii kopii kopií kopii kopie kopií kopiím kopie kopiemi kopiích", Gender.FEMININE),
  noun("koruna koruny koruně korunu korunou koruně koruny korun korunám koruny korunami korunách", Gender.FEMININE),
  noun("kus kusu kusu kus kusem kusu kusy kusů kusům kusy kusy kusech", Gender.MASCULINE),
  noun("křeslo křesla křeslu křeslo křeslem křesle křesla křesel křeslům křesla křesly křeslech", Gender.NEUTER),
  noun("kůň koně koni koně koněm koni koně koní koním koně koňmi koních", Gender.MASCULINE, true),
  noun("let letu letu let letem letu lety letů letům lety lety letech", Gender.MASCULINE),
  noun("letadlo letadla letadlu letadlo letadlem letadle letadla letadel letadlům letadla letadly letadlech", Gender.NEUTER),
  noun("letoun letounu letounu letoun letounem letounu letouny letounů letounům letouny letouny letounech", Gender.MASCULINE),
  noun("libra libry libře libru librou libře libry liber librám libry librami librách", Gender.FEMININE),
  noun("litr litru litru litr litrem litru litry litrů litrům litry litry litrech", Gender.MASCULINE),
  noun("lokomotiva lokomotivy lokomotivě lokomotivu lokomotivou lokomotivě lokomotivy lokomotiv lokomotivám lokomotivy lokomotivami lokomotivách", Gender.FEMININE),
  noun("loď lodi lodi loď lodí lodi lodě lodí lodím lodě loděmi lodích", Gender.FEMININE),
  noun("lékař lékaře lékaři lékaře lékařem lékaři lékaři lékařů lékařům lékaře lékaři lékařích", Gender.MASCULINE, true),
  noun("lůžko lůžka lůžku lůžko lůžkem lůžku lůžka lůžek lůžkům lůžka lůžky lůžkách", Gender.NEUTER),
  noun("mandát mandátu mandátu mandát mandátem mandátu mandáty mandátů mandátům mandáty mandáty mandátech", Gender.MASCULINE),
  noun("megawatt megawattu megawattu megawatt megawattem megawattu megawatty megawattů megawattům megawatty megawatty megawattech", Gender.MASCULINE),
  noun("metr metru metru metr metrem metru metry metrů metrům metry metry metrech", Gender.MASCULINE),
  noun("migrant migranta migrantovi migranta migrantem migrantovi migranti migrantů migrantům migranty migranty migrantech", Gender.MASCULINE, true),
  noun("miliarda miliardy miliardě miliardu miliardou miliardě miliardy miliard miliardám miliardy miliardami miliardách", Gender.FEMININE),
  noun("milimetr milimetru milimetru milimetr milimetrem milimetru milimetry milimetrů milimetrům milimetry milimetry milimetrech", Gender.MASCULINE),
  noun("milion milionu milionu milion milionem milionu miliony milionů milionům miliony miliony milionech", Gender.MASCULINE),
  noun("minuta minuty minutě minutu minutou minutě minuty minut minutám minuty minutami minutách", Gender.FEMININE),
  noun("muž muže muži muže mužem muži muži mužů mužům muže muži mužích", Gender.MASCULINE, true),
  noun("míle míle míli míli mílí míli míle mil mílím míle mílemi mílích", Gender.FEMININE),
  noun("místo místa místu místo místem místě místa míst místům místa místy místech", Gender.NEUTER),
  noun("město města městu město městem městě města měst městům města městy městech", Gender.NEUTER),
  noun("měsíc měsíce měsíci měsíc měsícem měsíci měsíce měsíců měsícům měsíce měsíci měsících", Gender.MASCULINE),
  noun("nit nitu nitu nit nitem nitu nity nitů nitům nity nity nitech", Gender.MASCULINE),
  noun("náboj náboje náboji náboj nábojem náboji náboje nábojů nábojům náboje náboji nábojích", Gender.MASCULINE),
  noun("návštěvník návštěvníka návštěvníkovi návštěvníka návštěvníkem návštěvníkovi návštěvníci návštěvníků návštěvníkům návštěvníky návštěvníky návštěvnících", Gender.MASCULINE, true),
  noun("obec obce obci obec obcí obci obce obcí obcím obce obcemi obcích", Gender.FEMININE),
  noun("obyvatel obyvatele obyvateli obyvatele obyvatelem obyvateli obyvatelé obyvatel obyvatelům obyvatele obyvateli obyvatelích", Gender.MASCULINE, true),
  noun("občan občana občanovi občana občanem občanovi občané občanů občanům občany občany občanech", Gender.MASCULINE, true),
  noun("oběť oběti oběti oběť obětí oběti oběti obětí obětem oběti oběťmi obětech", Gender.FEMININE),
  noun("odběratel odběratele odběrateli odběratele odběratelem odběrateli odběratelé odběratelů odběratelům odběratele odběrateli odběratelích", Gender.MASCULINE, true),
  noun("osoba osoby osobě osobu osobou osobě osoby osob osobám osoby osobami osobách", Gender.FEMININE),
  noun("pacient pacienta pacientovi pacienta pacientem pacientovi pacienti pacientů pacientům pacienty pacienty pacientech", Gender.MASCULINE, true),
  noun("palec palce palci palec palcem palci palce palců palcům palce palci palcích", Gender.MASCULINE),
  noun("pasažér pasažéra pasažérovi pasažéra pasažérem pasažérovi pasažéři pasažérů pasažérům pasažéry pasažéry pasažérech", Gender.MASCULINE, true),
  noun("podpis podpisu podpisu podpis podpisem podpisu podpisy podpisů podpisům podpisy podpisy podpisech", Gender.MASCULINE),
  noun("pokus pokusu pokusu pokus pokusem pokusu pokusy pokusů pokusům pokusy pokusy pokusech", Gender.MASCULINE),
  noun("policista policisty policistovi policistu policistou policistovi policisté policistů policistům policisty policisty policistech", Gender.MASCULINE, true),
  noun("poslanec poslance poslanci poslance poslancem poslanci poslanci poslanců poslancům poslance poslanci poslancích", Gender.MASCULINE, true),
  noun("pracovník pracovníka pracovníkovi pracovníka pracovníkem pracovníkovi pracovníci pracovníků pracovníkům pracovníky pracovníky pracovnících", Gender.MASCULINE, true),
  noun("procento procenta procentu procento procentem procentu procenta procent procentům procenta procenty procentech", Gender.NEUTER),
  noun("projekt projektu projektu projekt projektem projektu projekty projektů projektům projekty projekty projektech", Gender.MASCULINE),
  noun("promile promile promile promile promile promile promile promile promile promile promile promile", Gender.NEUTER),
  noun("pár páru páru pár párem páru páry párů párům páry páry párech", Gender.MASCULINE),
  noun("píseň písně písni píseň písní písni písně písní písním písně písněmi písních", Gender.FEMININE),
  noun("případ případu případu případ případem případu případy případů případům případy případy případech", Gender.MASCULINE),
  noun("příslušník příslušníka příslušníkovi příslušníka příslušníkem příslušníkovi příslušníci příslušníků příslušníkům příslušníky příslušníky příslušnících", Gender.MASCULINE, true),
  noun("raketa rakety raketě raketu raketou raketě rakety raket raketám rakety raketami raketách", Gender.FEMININE),
  noun("respondent respondenta respondentovi respondenta respondentem respondentovi respondenti respondentů respondentům respondenty respondenty respondentech", Gender.MASCULINE, true),
  noun("rodina rodiny rodině rodinu rodinou rodině rodiny rodin rodinám rodiny rodinami rodinách", Gender.FEMININE),
  noun("rok roku roku rok rokem roce roky let letům roky lety letech", Gender.MASCULINE),
  noun("rubl rublu rublu rubl rublem rublu rubly rublů rublům rubly rubly rublech", Gender.MASCULINE),
  noun("sekunda sekundy sekundě sekundu sekundou sekundě sekundy sekund sekundám sekundy sekundami sekundách", Gender.FEMININE),
  noun("setina setiny setině setinu setinou setině setiny setin setinám setiny setinami setinách", Gender.FEMININE),
  noun("seč seče seči seč sečí seči seče sečí sečím seče sečemi sečích", Gender.FEMININE),
  noun("skupina skupiny skupině skupinu skupinou skupině skupiny skupin skupinám skupiny skupinami skupinách", Gender.FEMININE),
  noun("snímek snímku snímku snímek snímkem snímku snímky snímků snímkům snímky snímky snímcích", Gender.MASCULINE),
  noun("společnost společnosti společnosti společnost společností společnosti společnosti společností společnostem společnosti společnostmi společnostech", Gender.FEMININE),
  noun("sport sportu sportu sport sportem sportu sporty sportů sportům sporty sporty sportech", Gender.MASCULINE),
  noun("sportovec sportovce sportovci sportovce sportovcem sportovci sportovci sportovců sportovcům sportovce sportovci sportovcích", Gender.MASCULINE, true),
  noun("stanice stanice stanici stanici stanicí stanici stanice stanic stanicím stanice stanicemi stanicích", Gender.FEMININE),
  noun("start startu startu start startem startu starty startů startům starty starty startech", Gender.MASCULINE),
  noun("stopa stopy stopě stopu stopou stopě stopy stop stopám stopy stopami stopách", Gender.FEMININE),
  noun("strana strany straně stranu stranou straně strany stran stranám strany stranami stranách", Gender.FEMININE),
  noun("stroj stroje stroji stroj strojem stroji stroje strojů strojům stroje stroji strojích", Gender.MASCULINE),
  noun("student studenta studentovi studenta studentem studentovi studenti studentů studentům studenty studenty studentech", Gender.MASCULINE, true),
  noun("stupeň stupně stupni stupeň stupněm stupni stupně stupňů stupňům stupně stupni stupních", Gender.MASCULINE),
  noun("stát státu státu stát státem státu státy států státům státy státy státech", Gender.MASCULINE),
  noun("střela střely střele střelu střelou střele střely střel střelám střely střelami střelách", Gender.FEMININE),
  noun("svazek svazku svazku svazek svazkem svazku svazky svazků svazkům svazky svazky svazcích", Gender.MASCULINE),
  noun("tank tanku tanku tank tankem tanku tanky tanků tankům tanky tanky tancích", Gender.MASCULINE),
  noun("test testu testu test testem testu testy testů testům testy testy testech", Gender.MASCULINE),
  noun("tisíc tisíce tisíci tisíc tisícem tisíci tisíce tisíců tisícům tisíce tisíci tisících", Gender.MASCULINE),
  noun("titul titulu titulu titul titulem titulu tituly titulů titulům tituly tituly titulech", Gender.MASCULINE),
  noun("tuna tuny tuně tunu tunou tuně tuny tun tunám tuny tunami tunách", Gender.FEMININE),
  noun("týden týdne týdnu týden týdnem týdnu týdny týdnů týdnům týdny týdny týdnech", Gender.MASCULINE),
  noun("tým týmu týmu tým týmem týmu týmy týmů týmům týmy týmy týmech", Gender.MASCULINE),
  noun("tělo těla tělu tělo tělem těle těla těl tělům těla těly tělech", Gender.NEUTER),
  noun("událost události události událost událostí události události událostí událostem události událostmi událostech", Gender.FEMININE),
  noun("uprchlík uprchlíka uprchlíkovi uprchlíka uprchlíkem uprchlíkovi uprchlíci uprchlíků uprchlíkům uprchlíky uprchlíky uprchlících", Gender.MASCULINE, true),
  noun("utkání utkání utkání utkání utkáním utkání utkání utkání utkáním utkání utkáními utkáních", Gender.NEUTER),
  noun("uzel uzlu uzlu uzel uzlem uzlu uzly uzlů uzlům uzly uzly uzlech", Gender.MASCULINE),
  noun("vesnice vesnice vesnici vesnici vesnicí vesnici vesnice vesnic vesnicím vesnice vesnicemi vesnicích", Gender.FEMININE),
  noun("voják vojáka vojákovi vojáka vojákem vojákovi vojáci vojáků vojákům vojáky vojáky vojácích", Gender.MASCULINE, true),
  noun("volitel volitele voliteli volitele volitelem voliteli volitelé volitelů volitelům volitele voliteli volitelích", Gender.MASCULINE, true),
  noun("volič voliče voliči voliče voličem voliči voliči voličů voličům voliče voliči voličích", Gender.MASCULINE, true),
  noun("vozidlo vozidla vozidlu vozidlo vozidlem vozidle vozidla vozidel vozidlům vozidla vozidly vozidlech", Gender.NEUTER),
  noun("vteřina vteřiny vteřině vteřinu vteřinou vteřině vteřiny vteřin vteřinám vteřiny vteřinami vteřinách", Gender.FEMININE),
  noun("vzorek vzorku vzorku vzorek vzorkem vzorku vzorky vzorků vzorkům vzorky vzorky vzorcích", Gender.MASCULINE),
  noun("vítězství vítězství vítězství vítězství vítězstvím vítězství vítězství vítězství vítězstvím vítězství vítězstvími vítězstvích", Gender.NEUTER),
  noun("výhra výhry výhře výhru výhrou výhře výhry výher výhrám výhry výhrami výhrách", Gender.FEMININE),
  noun("výjezd výjezdu výjezdu výjezd výjezdem výjezdu výjezdy výjezdů výjezdům výjezdy výjezdy výjezdech", Gender.MASCULINE),
  noun("vězeň vězně vězni vězně vězněm vězni vězni vězňů vězňům vězně vězni vězních", Gender.MASCULINE, true),
  noun("vůz vozu vozu vůz vozem vozu vozy vozů vozům vozy vozy vozech", Gender.MASCULINE),
  noun("yard yardu yardu yard yardem yardu yardy yardů yardům yardy yardy yardech", Gender.MASCULINE),
  noun("zaměstnanec zaměstnance zaměstnanci zaměstnance zaměstnancem zaměstnanci zaměstnanci zaměstnanců zaměstnancům zaměstnance zaměstnanci zaměstnancích", Gender.MASCULINE, true),
  noun("zastupitel zastupitele zastupiteli zastupitele zastupitelem zastupiteli zastupitelé zastupitelů zastupitelům zastupitele zastupiteli zastupitelích", Gender.MASCULINE, true),
  noun("země země zemi zemi zemí zemi země zemí zemím země zeměmi zemích", Gender.FEMININE),
  noun("zlotý zlotého zlotému zlotý zlotým zlotém zloté zlotých zlotým zloté zlotými zlotých", Gender.MASCULINE),
  noun("znak znaku znaku znak znakem znaku znaky znaků znakům znaky znaky znacích", Gender.MASCULINE),
  noun("zvíře zvířete zvířeti zvíře zvířetem zvířeti zvířata zvířat zvířatům zvířata zvířaty zvířatech", Gender.NEUTER),
  noun("zákon zákona zákonu zákon zákonem zákonu zákony zákonů zákonům zákony zákony zákonech", Gender.MASCULINE),
  noun("zákrok zákroku zákroku zákrok zákrokem zákroku zákroky zákroků zákrokům zákroky zákroky zákrocích", Gender.MASCULINE),
  noun("zápas zápasu zápasu zápas zápasem zápasu zápasy zápasů zápasům zápasy zápasy zápasech", Gender.MASCULINE),
  noun("zásah zásahu zásahu zásah zásahem zásahu zásahy zásahů zásahům zásahy zásahy zásazích", Gender.MASCULINE),
  noun("závod závodu závodu závod závodem závodě závody závodů závodům závody závody závodech", Gender.MASCULINE),
  noun("závodník závodníka závodníkovi závodníka závodníkem závodníkovi závodníci závodníků závodníkům závodníky závodníky závodnících", Gender.MASCULINE, true),
  noun("úmrtí úmrtí úmrtí úmrtí úmrtím úmrtí úmrtí úmrtí úmrtím úmrtí úmrtími úmrtích", Gender.NEUTER),
  noun("účastník účastníka účastníkovi účastníka účastníkem účastníkovi účastníci účastníků účastníkům účastníky účastníky účastnících", Gender.MASCULINE, true),
  noun("člen člena členovi člena členem členovi členové členů členům členy členy členech", Gender.MASCULINE, true),
  noun("člověk člověka člověku člověka člověkem člověku lidé lidí lidem lidi lidmi lidech", Gender.MASCULINE, true),
  noun("článek článku článku článek článkem článku články článků článkům články články článcích", Gender.MASCULINE),
  noun("číslo čísla číslu číslo číslem čísle čísla čísel číslům čísla čísly číslech", Gender.NEUTER),
  noun("škola školy škole školu školou škole školy škol školám školy školami školách", Gender.FEMININE),
  noun("žena ženy ženě ženu ženou ženě ženy žen ženám ženy ženami ženách", Gender.FEMININE),
  noun("život života životu život životem životě životy životů životům životy životy životech", Gender.MASCULINE),
  noun("žádost žádosti žádosti žádost žádostí žádosti žádosti žádostí žádostem žádosti žádostmi žádostech", Gender.FEMININE),
  noun("žák žáka žákovi žáka žákem žákovi žáci žáků žákům žáky žáky žácích", Gender.MASCULINE, true),
  // nouns from cs.jsonl: begin
  noun("album alba albu album albem albu alba alb albům alba alby albech", Gender.NEUTER),
  noun("bar baru baru bar barem baru bary barů barům bary bary barech", Gender.MASCULINE),
  noun("barva barvy barvě barvu barvou barvě barvy barev barvám barvy barvami barvách", Gender.FEMININE),
  noun("chlapec chlapce chlapci chlapce chlapcem chlapci chlapci chlapců chlapcům chlapce chlapci chlapcích", Gender.MASCULINE, true),
  noun("dveře dveří dveřím dveře dveřmi dveřích dveře dveří dveřím dveře dveřmi dveřích", Gender.FEMININE),
  noun("délka délky délce délku délkou délce délky délek délkám délky délkami délkách", Gender.FEMININE),
  noun("dívka dívky dívce dívku dívkou dívce dívky dívek dívkám dívky dívkami dívkách", Gender.FEMININE),
  noun("incident incidentu incidentu incident incidentem incidentu incidenty incidentů incidentům incidenty incidenty incidentech", Gender.MASCULINE),
  noun("kombinace kombinace kombinaci kombinaci kombinací kombinaci kombinace kombinací kombinacím kombinace kombinacemi kombinacích", Gender.FEMININE),
  noun("král krále králi krále králem králi králové králů králům krále králi králích", Gender.MASCULINE, true),
  noun("linka linky lince linku linkou lince linky linek linkám linky linkami linkách", Gender.FEMININE),
  noun("mluvčí mluvčího mluvčímu mluvčího mluvčím mluvčím mluvčí mluvčích mluvčím mluvčí mluvčími mluvčích", Gender.MASCULINE, true),
  noun("množství množství množství množství množstvím množství množství množství množstvím množství množstvími množstvích", Gender.NEUTER),
  noun("model modelu modelu model modelem modelu modely modelů modelům modely modely modelech", Gender.MASCULINE),
  noun("motor motoru motoru motor motorem motoru motory motorů motorům motory motory motorech", Gender.MASCULINE),
  noun("neděle neděle neděli neděli nedělí neděli neděle nedělí nedělím neděle nedělemi nedělích", Gender.FEMININE),
  noun("návrh návrhu návrhu návrh návrhem návrhu návrhy návrhů návrhům návrhy návrhy návrzích", Gender.MASCULINE),
  noun("obránce obránce obránci obránce obráncem obránci obránci obránců obráncům obránce obránci obráncích", Gender.MASCULINE, true),
  noun("obyvatelstvo obyvatelstva obyvatelstvu obyvatelstvo obyvatelstvem obyvatelstvu obyvatelstva obyvatelstev obyvatelstvům obyvatelstva obyvatelstvy obyvatelstvech", Gender.NEUTER),
  noun("pozemek pozemku pozemku pozemek pozemkem pozemku pozemky pozemků pozemkům pozemky pozemky pozemcích", Gender.MASCULINE),
  noun("prodloužení prodloužení prodloužení prodloužení prodloužením prodloužení prodloužení prodloužení prodloužením prodloužení prodlouženími prodlouženích", Gender.NEUTER),
  noun("průměr průměru průměru průměr průměrem průměru průměry průměrů průměrům průměry průměry průměrech", Gender.MASCULINE),
  noun("příčka příčky příčce příčku příčkou příčce příčky příček příčkám příčky příčkami příčkách", Gender.FEMININE),
  noun("ráže ráže ráži ráži ráží ráži ráže ráží rážím ráže rážemi rážích", Gender.FEMININE),
  noun("sdružení sdružení sdružení sdružení sdružením sdružení sdružení sdružení sdružením sdružení sdruženími sdruženích", Gender.NEUTER),
  noun("senátor senátora senátorovi senátora senátorem senátorovi senátoři senátorů senátorům senátory senátory senátorech", Gender.MASCULINE, true),
  noun("sestra sestry sestře sestru sestrou sestře sestry sester sestrám sestry sestrami sestrách", Gender.FEMININE),
  noun("syn syna synovi syna synem synovi synové synů synům syny syny synech", Gender.MASCULINE, true),
  noun("sezona sezony sezoně sezonu sezonou sezoně sezony sezon sezonám sezony sezonami sezonách", Gender.FEMININE),
  noun("slunce slunce slunci slunce sluncem slunci slunce sluncí sluncím slunce slunci sluncích", Gender.NEUTER),
  noun("stránka stránky stránce stránku stránkou stránce stránky stránek stránkám stránky stránkami stránkách", Gender.FEMININE),
  noun("světlo světla světlu světlo světlem světle světla světel světlům světla světly světlech", Gender.NEUTER),
  noun("série série sérii sérii sérií sérii série sérií sériím série sériemi sériích", Gender.FEMININE),
  noun("tajemství tajemství tajemství tajemství tajemstvím tajemství tajemství tajemství tajemstvím tajemství tajemstvími tajemstvích", Gender.NEUTER),
  noun("vejce vejce vejci vejce vejcem vejci vejce vajec vejcím vejce vejci vejcích", Gender.NEUTER),
  noun("vydání vydání vydání vydání vydáním vydání vydání vydání vydáním vydání vydáními vydáních", Gender.NEUTER),
  noun("zpráva zprávy zprávě zprávu zprávou zprávě zprávy zpráv zprávám zprávy zprávami zprávách", Gender.FEMININE),
  noun("území území území území územím území území území územím území územími územích", Gender.NEUTER),
  noun("šance šance šanci šanci šancí šanci šance šancí šancím šance šancemi šancích", Gender.FEMININE),
  // nouns from cs.jsonl: end
];

// The nouns of NOUNS by each of their forms: hráče -> hráč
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

// Words between a preposition and the number it governs: do téměř 2000, o zhruba 5
export const PARTICLES: ReadonlySet<string> = new Set([
  "téměř", "zhruba", "asi", "přibližně", "cirka", "skoro", "takřka", "nejméně", "nejvíce", "minimálně",
  "maximálně", "alespoň", "aspoň", "celkem", "pouze", "jen", "jenom", "ještě", "už", "již", "minus",
  "plus", "+", "pouhých", "necelých", "dalších", "více", "méně", "než", "jak",
]);

// Endings of adjectives in an oblique case, which agree with the number after them: posledních 60 let, z celkových 500
export const ADJECTIVE_ENDINGS = ["ých", "ích", "ými", "ími", "ého", "ího", "ému", "ímu", "ém", "ým", "ím"] as const;

// Endings of adjectives between a number and its noun: 1 bitevní loď, 201 ligových utkáních
export const NOUN_ADJECTIVE_ENDINGS = [
  "ý", "á", "é", "í", "ou", "ých", "ích", "ými", "ími", "ého", "ího", "ému", "ímu", "ém", "ým", "ím",
] as const;

// The prepositions after which a dash apart from a number is its minus sign: až –8 °C, na –20 °C
export const SIGN_PREPOSITIONS: ReadonlySet<string> = new Set(["až", "na", "do", "od", "k", "ke", "pod", "při"]);

// Words joining a number to an earlier one, which shares its case: mezi 13 a 9 °C, od 5 do 10
export const COORDINATORS: ReadonlySet<string> = new Set(["a", "až", "nebo", "či", "i", "-", "–"]);

// Prepositions by the case they give a number. v, na, o, po and za take two (see the readings).
export const PREPOSITION_CASES: ReadonlyMap<string, Case> = new Map([
  ["do", Case.GENITIVE],       ["od", Case.GENITIVE],       ["ode", Case.GENITIVE],
  ["z", Case.GENITIVE],        ["ze", Case.GENITIVE],       ["věku", Case.GENITIVE],       ["u", Case.GENITIVE],
  ["bez", Case.GENITIVE],      ["během", Case.GENITIVE],    ["kolem", Case.GENITIVE],
  ["okolo", Case.GENITIVE],    ["podle", Case.GENITIVE],    ["dle", Case.GENITIVE],
  ["kromě", Case.GENITIVE],    ["vedle", Case.GENITIVE],    ["včetně", Case.GENITIVE],
  ["místo", Case.GENITIVE],    ["ohledně", Case.GENITIVE],  ["pomocí", Case.GENITIVE],
  ["nad", Case.ACCUSATIVE],    ["pod", Case.ACCUSATIVE],    ["oproti", Case.DATIVE],
  ["naproti", Case.DATIVE],    ["napříč", Case.GENITIVE],   ["výši", Case.GENITIVE],
  ["výše", Case.GENITIVE],     ["rozmezí", Case.GENITIVE],
  // Verbs which govern the number after them: týká se 39 skutků
  ["týká", Case.GENITIVE],     ["týkají", Case.GENITIVE],   ["týkal", Case.GENITIVE],
  ["týkala", Case.GENITIVE],   ["týkat", Case.GENITIVE],
  // Nouns of a measure which govern the number after them: při teplotě 70 °C, o šířce 1/10
  ["teplotě", Case.GENITIVE],  ["šířce", Case.GENITIVE],   ["vzdálenosti", Case.GENITIVE],
  ["hloubkách", Case.GENITIVE], ["schodkem", Case.GENITIVE],
  // autor 24 bodů; odpovídá 30° (třiceti stupňům)
  ["autor", Case.GENITIVE],    ["autorem", Case.GENITIVE],  ["odpovídá", Case.DATIVE],
  ["odpovídají", Case.DATIVE],
  ["k", Case.DATIVE],          ["ke", Case.DATIVE],         ["ku", Case.DATIVE],
  ["díky", Case.DATIVE],       ["kvůli", Case.DATIVE],      ["proti", Case.DATIVE],
  ["vůči", Case.DATIVE],       ["pro", Case.ACCUSATIVE],    ["přes", Case.ACCUSATIVE],
  ["skrz", Case.ACCUSATIVE],   ["mimo", Case.ACCUSATIVE],   ["za", Case.ACCUSATIVE],
  ["s", Case.INSTRUMENTAL],    ["se", Case.INSTRUMENTAL],   ["před", Case.INSTRUMENTAL],
  ["mezi", Case.INSTRUMENTAL], ["při", Case.LOCATIVE],      ["po", Case.LOCATIVE],
  ["v", Case.LOCATIVE],        ["ve", Case.LOCATIVE],       ["na", Case.LOCATIVE],
  ["o", Case.LOCATIVE],
]);

// Prepositions which take the accusative as well as the locative: v pět hodin, na dva roky, o tři body
export const ACCUSATIVE_PREPOSITIONS: ReadonlySet<string> = new Set(["v", "ve", "na", "o", "za"]);

// Words for a year before its number, which stays in the nominative: v roce 2014, z roku 1965, v letech 1921–1922
export const YEAR_WORDS: ReadonlySet<string> = new Set(["roce", "roku", "rok", "rokem", "léta", "letech", "lety"]);

// Nouns a number counts, which make a year-like number after a preposition a count: do 2000 korun
export const COUNT_NOUNS: ReadonlySet<string> = new Set([
  "korun", "lidí", "obyvatel", "osob", "let", "eur", "hodin", "minut", "dní", "žen", "dětí", "míst",
  "aut", "vozidel", "tun", "kusů", "stran", "firem", "slov", "hlasů", "procent", "metrů", "kilometrů",
]);

// Endings of nouns a number counts in an oblique plural, which make a year-like number a count: na 1500 kilometrech
export const COUNT_ENDINGS = ["ů", "ech", "ích", "ách", "ům", "ám", "ami", "emi"] as const;

// Instrumental plurals of the nouns numbers count most, which the number agrees with: vede 60 procenty
export const INSTRUMENTALS: ReadonlySet<string> = new Set(["procenty", "lety", "eury"]);

// Singular forms of hodina after a number, which make it an hour (kolem 7 hodiny: sedmé hodiny), with their case
export const HOUR_NOUNS: ReadonlyMap<string, Case> = new Map([
  ["hodiny", Case.GENITIVE], ["hodině", Case.LOCATIVE], ["hodinu", Case.ACCUSATIVE],
  ["hodinou", Case.INSTRUMENTAL],
]);

// Words after a number which are no noun it counts: 1 + 1 porci (jedna plus jedna)
export const NOT_NOUNS: ReadonlySet<string> = new Set(["plus", "minus", "krát"]);

// Words before a clock time written with a dot and no "hod.": ve 14.30
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "v", "ve", "od", "do", "kolem", "okolo", "po", "před", "mezi", "zhruba", "asi", "přibližně", "až",
]);

// Starts of words of sport, which make a pair of small numbers a score: vyhráli 3-1, prohrála 2:5 (but not "set" alone,
// which is also the hundreds of a number read already: devět set)
export const SPORT_WORDS: Keys = [
  "zápas", "utkání", "výhr", "vyhr", "prohr", "porazil", "remíz", "gól", "branek", "branka", "brank",
  "skór", "liga", "lize", "ligy", "fotbal", "hokej", "sezon", "tým", "střel", "poločas", "třetin",
  "setu", "sety", "setů", "setbol", "turnaj", "finále", "semifinále", "play-off", "extralig", "vítěz", "skóre", "nastavení", "penalt", "šach",
];

// Regnal names in the order of Case, with their gender: Karel IV., Karla IV. (Karel Čtvrtý, Karla Čtvrtého)
export const REGNAL_NAMES: ReadonlyArray<readonly [string, Gender]> = [
  ["karel karla karlovi karla karlem karlovi", Gender.MASCULINE],
  ["jan jana janovi jana janem janovi", Gender.MASCULINE],
  ["pavel pavla pavlovi pavla pavlem pavlovi", Gender.MASCULINE],
  ["václav václava václavovi václava václavem václavovi", Gender.MASCULINE],
  ["jiří jiřího jiřímu jiřího jiřím jiřím", Gender.MASCULINE],
  ["ludvík ludvíka ludvíkovi ludvíka ludvíkem ludvíkovi", Gender.MASCULINE],
  ["jindřich jindřicha jindřichovi jindřicha jindřichem jindřichovi", Gender.MASCULINE],
  ["rudolf rudolfa rudolfovi rudolfa rudolfem rudolfovi", Gender.MASCULINE],
  ["ferdinand ferdinanda ferdinandovi ferdinanda ferdinandem ferdinandovi", Gender.MASCULINE],
  ["josef josefa josefovi josefa josefem josefovi", Gender.MASCULINE],
  ["leopold leopolda leopoldovi leopolda leopoldem leopoldovi", Gender.MASCULINE],
  ["vladislav vladislava vladislavovi vladislava vladislavem vladislavovi", Gender.MASCULINE],
  ["boleslav boleslava boleslavovi boleslava boleslavem boleslavovi", Gender.MASCULINE],
  ["otakar otakara otakarovi otakara otakarem otakarovi", Gender.MASCULINE],
  ["přemysl přemysla přemyslovi přemysla přemyslem přemyslovi", Gender.MASCULINE],
  ["benedikt benedikta benediktovi benedikta benediktem benediktovi", Gender.MASCULINE],
  ["pius pia piovi pia piem piovi", Gender.MASCULINE],
  ["lev lva lvovi lva lvem lvovi", Gender.MASCULINE],
  ["eduard eduarda eduardovi eduarda eduardem eduardovi", Gender.MASCULINE],
  ["richard richarda richardovi richarda richardem richardovi", Gender.MASCULINE],
  ["jakub jakuba jakubovi jakuba jakubem jakubovi", Gender.MASCULINE],
  ["vilém viléma vilémovi viléma vilémem vilémovi", Gender.MASCULINE],
  ["fridrich fridricha fridrichovi fridricha fridrichem fridrichovi", Gender.MASCULINE],
  ["filip filipa filipovi filipa filipem filipovi", Gender.MASCULINE],
  ["mikuláš mikuláše mikulášovi mikuláše mikulášem mikulášovi", Gender.MASCULINE],
  ["petr petra petrovi petra petrem petrovi", Gender.MASCULINE],
  ["kazimír kazimíra kazimírovi kazimíra kazimírem kazimírovi", Gender.MASCULINE],
  ["alfons alfonse alfonsovi alfonse alfonsem alfonsovi", Gender.MASCULINE],
  ["klement klementa klementovi klementa klementem klementovi", Gender.MASCULINE],
  ["alexandr alexandra alexandrovi alexandra alexandrem alexandrovi", Gender.MASCULINE],
  ["amenhotep amenhotepa amenhotepovi amenhotepa amenhotepem amenhotepovi", Gender.MASCULINE],
  ["béla bély bélovi bélu bélou bélovi", Gender.MASCULINE],
  ["alžběta alžběty alžbětě alžbětu alžbětou alžbětě", Gender.FEMININE],
  ["marie marie marii marii marií marii", Gender.FEMININE],
  ["kateřina kateřiny kateřině kateřinu kateřinou kateřině", Gender.FEMININE],
];

// Forms of first names common today, after which one letter with a dot is an initial: Jan V., Petra X.
export const COMMON_NAMES: ReadonlySet<string> = new Set([
  "jan", "jana", "janovi", "janem", "petr", "petra", "petrovi", "petrem", "pavel", "pavla", "pavlovi",
  "pavlem", "jiří", "jiřího", "jiřímu", "jiřím", "josef", "josefa", "josefovi", "josefem", "jakub",
  "jakuba", "jakubovi", "jakubem", "filip", "filipa", "filipovi", "filipem", "václav", "václava",
  "václavovi", "václavem", "marie", "marii", "marií", "kateřina", "kateřiny", "kateřině", "kateřinu",
  "kateřinou", "mikuláš", "mikuláše", "mikulášovi", "mikulášem",
]);

// kapitola IV: a noun numbered by a Roman numeral after it, read as a cardinal
export const ROMAN_BEFORE: readonly string[] = [
  "kapitola", "kapitoly", "díl", "dílu", "část", "části", "ročník", "třída", "třídy", "etapa", "fáze",
];

// odstavec 1 (odst. 1): a noun a number after it labels, read as a cardinal in the nominative, odstavec jedna
export const LABEL_NOUNS: ReadonlySet<string> = new Set(["odstavec", "odstavce", "odstavci", "odstavcem"]);

// --- Notation: how numbers are written ---

// Nouns an amount with a half reads "a půl" before, by their genitive singular: osm a půl roku, jednu a půl koruny,
// dva a půl stupně, půl libry (but jedna celá pět procenta, dvě celé pět centimetru)
export const HALVES: ReadonlyMap<string, Gender> = new Map([
  ["roku", Gender.MASCULINE], ["koruny", Gender.FEMININE], ["libry", Gender.FEMININE], ["stupně", Gender.MASCULINE],
  ["kilometru", Gender.MASCULINE], ["kilogramu", Gender.MASCULINE],
]);

// What an amount is counted by after a slash: 50 Kč/kg padesát korun za kilogram
const PER: Readonly<Record<string, string>> = {
  h: "za hodinu", "hod.": "za hodinu", kg: "za kilogram", ks: "za kus", l: "za litr",
  "m²": "za metr čtvereční", m2: "za metr čtvereční", "m³": "na metr krychlový", m3: "na metr krychlový",
  "km²": "na kilometr čtvereční", km2: "na kilometr čtvereční",
  "os.": "za osobu", "měs.": "měsíčně",
  rok: "ročně", den: "za den", km: "za kilometr", kWh: "za kilowatthodinu",
  MWh: "za megawatthodinu", EUR: "za euro", "€": "za euro", USD: "za dolar",
};

export const NOTATION = notation({
  groupSeparators: "   .'’", decimalSeparators: ",.", timeSeparators: ":.",
  timeSuffixes: ["hod.", "hod"], currencies: keysOf(CURRENCIES), scales: keysOf(SCALES),
  units: keysOf(UNITS), fractions: true, per: PER,
  wholeSeconds: false,
  codeCues: ["číslo", "čísla", "čísle", "číslem", "číslu", "id"],
  durationCues: ["trv"],
  minuteWords: ["minut", "minuty", "minutách", "min"],
  versions: new Set(["verze", "verzi", "verzí"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2, 3 1/2, 4,5/5
export const JOINERS: Joiners = {
  point: "tečka", dot: "tečka", range: " až ", by: "krát", score: " ", minus: "minus",
  plus: "plus", fraction: " a ", half: " a půl", rating: "z",
  between: new Map([["mezi", " a "]]),
};

// 28.10.2024, 28. 10. 2024, 1. 5.: the year may be left out after a closing dot
export const DATE_FORMAT = dateFormat({
  separators: ".", boundaries: ".,", yearRequired: false, closingSeparator: true, spaced: true,
});

// 777 123 456 after a word of PHONE_WORDS
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[3, 3], [3, 3], [3, 3]], separators: " ", boundaries: "", closing: "" }),
];

// Words before a phone number written with spaces, which else reads as a count: telefon 777 123 456
export const PHONE_WORDS: ReadonlySet<string> = new Set([
  "telefon", "telefonu", "telefonní", "číslo", "čísle", "čísla", "linka", "linky", "lince", "linku",
  "infolinka", "infolinky", "infolince", "infolinku", "mobil", "mobilu", "volejte", "zavolejte", "sms",
  "whatsapp", "kontakt",
]);

// 2020 r.: a year with "roku" after it
export const YEAR_SUFFIXES: Keys = ["r."];
export const YEAR_FORMAT = suffixFormat({ space: true, sentenceDot: true });

// 1980s, '80s: osmdesátá léta
export const DECADE_SUFFIXES: Keys = ["s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

// § in the case of the preposition before it: dle § 5 (paragrafu), s § 5 (paragrafem)
const PARAGRAPH: readonly Reading[] = [
  {
    words: "paragrafu",
    when: afterAny(["dle", "podle", "z", "ze", "do", "od", "u", "v", "ve", "o", "na", "po", "při", "k", "ke", "bez",
      "kromě", "včetně"]),
  },
  { words: "paragrafem", when: afterAny(["s", "se", "před", "nad", "pod", "mezi"]) },
  "paragraf",
];

function roadClass(context: Context): boolean {
  const head = context.head();
  return beforeNumber(context) && (head.length === 0 || !isAlnum(head[head.length - 1]));
}

// Echo's classes, and Czech letters read as Windows-1252 from Windows-1250 or ISO 8859-2: nìmecký -> německý. È, ò,
// ï, and ø are letters of names too (Molière, Niccolò, Héloïse, Bjørn), so they are doubtful.
export const CHARACTERS: Characters = [
  { characters: "…", canonical: "..." }, // Ellipsis
  { characters: "«»„“”‟˝", canonical: '"' }, // Quotes
  { characters: "‘’‚‛´`ʼ", canonical: "'" }, // Apostrophes
  { characters: "\u200b\u200c\u200d\ufeff", canonical: "" }, // Invisible: zero-width space, non-joiner, joiner, BOM
  { characters: "ø", canonical: "ř", letter: true, doubtful: true }, { characters: "Ø", canonical: "Ř", letter: true, doubtful: true },
  { characters: "ì", canonical: "ě", letter: true }, { characters: "Ì", canonical: "Ě", letter: true },
  { characters: "ù", canonical: "ů", letter: true }, { characters: "Ù", canonical: "Ů", letter: true },
  { characters: "\u009d", canonical: "ť", letter: true }, { characters: "\u008d", canonical: "Ť", letter: true },
  { characters: "¹", canonical: "š", letter: true }, { characters: "¾", canonical: "ž", letter: true },
  { characters: "è", canonical: "č", letter: true, doubtful: true }, { characters: "È", canonical: "Č", letter: true, doubtful: true },
  { characters: "ò", canonical: "ň", letter: true, doubtful: true }, { characters: "Ò", canonical: "Ň", letter: true, doubtful: true },
  { characters: "ï", canonical: "ď", letter: true, doubtful: true }, { characters: "Ï", canonical: "Ď", letter: true, doubtful: true },
];

// After a scale word, and a whole word: 65 miliard USD, but not 2 miliony USDT
const AFTER_SCALE = afterAny(["milion", "milionu", "miliony", "milionů", "milión", "miliónů", "miliarda", "miliardy", "miliard"]);
function afterScaleWord(context: Context): boolean {
  const tail = context.tail();
  return AFTER_SCALE(context) && (tail.length === 0 || !isAlnum(tail[0]));
}

// Between an amount and a number: 10 dolarů x 15 milionů (2 x 3 is left to the numbers)
function afterAmount(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  if (head[head.length - 1] !== " " || tail.length < 2 || tail[0] !== " " || !isDigit(tail[1])) {
    return false;
  }
  const space = head.lastIndexOf(" ", head.length - 2);
  return space > 0 && isDigit(head[space - 1]) && isAlpha(head[head.length - 2]);
}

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
  "&": ["a"],             "+": ["plus"],            "=": ["rovná se"],   "%": ["procent"],
  "°": ["stupňů"],        "@": ["zavináč"],         "§": PARAGRAPH,   "×": ["krát"], "÷": ["děleno"],
  "€": ["eur"],           "$": ["dolarů"],          "£": ["liber"],      "²": ["na druhou"],
  "³": ["na třetí"],      "π": ["pí"],              "±": ["plus minus"], "+/-": ["plus minus"],
  "‰": ["promile"],       "½": ["polovina"],        "Kč": ["korun"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "menší než", when: comparesName }, { words: "méně než", when: beforeValue }],
  ">": [{ words: "větší než", when: comparesName }, { words: "více než", when: beforeValue }],
  "≤": [{ words: "menší nebo rovno", when: comparesName }, { words: "nejvýše", when: beforeValue }],
  "≥": [{ words: "větší nebo rovno", when: comparesName }, { words: "nejméně", when: beforeValue }],
  "~": [{ words: "přibližně", when: beforeValue }],
  "≈": [{ words: "přibližně", when: beforeValue }],
  // Only between numbers: B*256, 15*$50
  "*": [{ words: "krát", when: betweenNumbers }],
  x: [{ words: "krát", when: afterAmount }],
  // Only after a scale word: 65 miliard USD (šedesát pět miliard amerických dolarů)
  USD: [{ words: "amerických dolarů", when: afterScaleWord }],
  EUR: [{ words: "eur", when: afterScaleWord }],
  CZK: [{ words: "korun", when: afterScaleWord }],
  // A road's class before its number, apart from a word: silnice III/43328 (tři lomeno čtyřicet tři tisíce tři sta
  // dvacet osm), but not XVII/2
  "I/": [{ words: "jedna lomeno", when: roadClass }],
  "II/": [{ words: "dva lomeno", when: roadClass }],
  "III/": [{ words: "tři lomeno", when: roadClass }],
};

// The readings of an abbreviation which mostly ends a sentence, with its dot when a capitalized word follows: atd. Pak
function closing(words: string): Reading[] {
  return [{ words: `${words}.`, when: beforeName }, words];
}

// The word after it ends with one of given endings (lowercase): sv. Václava
function beforeEnding(endings: readonly string[]): Condition {
  return (context) => {
    const next = toLower(context.after());
    return endings.some((ending) => next.endsWith(ending));
  };
}

// The form of takzvaný agreeing with the words after it: tzv. migračních center (takzvaných), tzv. sdílenou zónu
// (takzvanou), tzv. Bílém domě (takzvaném); takzvaně when they don't say
const SO_CALLED_ADJECTIVES: ReadonlyArray<readonly [string, string]> = [
  ["ých", "ých"], ["ích", "ých"], ["ými", "ými"], ["ími", "ými"], ["ého", "ého"], ["ího", "ého"],
  ["ému", "ému"], ["ímu", "ému"], ["ém", "ém"], ["ým", "ým"], ["ou", "ou"], ["á", "á"], ["é", "é"],
  ["ý", "ý"],
];

function soCalled(context: Context): string {
  const written = context.after();
  let next = toLower(written);
  if (written !== "" && isDigit(String.fromCodePoint(written.codePointAt(0)!))) {
    return "takzvaný"; // tzv. 24/7
  }
  if (size(next) < 3) {
    return "takzvaně";
  }
  for (const [ending, form] of SO_CALLED_ADJECTIVES) {
    if (next.endsWith(ending)) {
      return `takzvan${form}`;
    }
  }
  if (isUpper(String.fromCodePoint(written.codePointAt(0)!))) {
    return "takzvaný"; // tzv. Solana Seeker
  }
  // A short word is no noun it agrees with: tzv. pro všechny, tzv. male to female
  if (size(next) < 5 && !next.endsWith("í")) {
    return "takzvaně";
  }
  // A soft adjective says nothing of its gender: the noun after it does (tzv. opoziční smlouvy); but before a
  // preposition the word in -í is the noun (tzv. okutí na ostro)
  if (next.endsWith("í") && size(context.after(2)) >= 3) {
    next = toLower(context.after(2));
  }
  const points = [...next];
  const last = points[points.length - 1];
  const before = context.before();
  const to = before === "k" || before === "ke";
  const into = before === "v" || before === "ve" || before === "při"; // v tzv. prime-timu
  if (next.endsWith("ři")) {
    return "takzvaní"; // tzv. bankéři
  }
  if (size(next) > 4 && next.endsWith("em")) {
    return "takzvaným"; // tzv. apexlokátorem
  }
  return last === "a" ? "takzvaná"
    : last === "u" && into ? "takzvaném"
    : last === "u" || last === "i" ? (to ? "takzvanému" : "takzvanou")
    : contains("oíyeě", last) ? "takzvané"
    : "takzvaný";
}

// The readings of tzv.: each form when soCalled gives it, capitalized after a capital T
function soCalledReadings(capital: boolean): Reading[] {
  // A callback, not a loop: Hermes shares one binding of a loop's let among the closures made in it
  const readings: Reading[] = ["ý", "á", "é", "í", "ého", "ému", "ém", "ým", "ou", "ých", "ými"].map((ending) => {
    const form = `takzvan${ending}`;
    return { words: (capital ? "T" : "t") + form.slice(1), when: (context: Context) => soCalled(context) === form };
  });
  readings.push(capital ? "Takzvaně" : "takzvaně");
  return readings;
}

// After a number: zákon č. 155/1995 Sb.
function afterNumber(context: Context): boolean {
  const before = context.before();
  return before !== "" && isDigit(String.fromCodePoint(before.codePointAt(before.length - 1)!));
}

// After 1, or after 2 to 4: 1 s. (jedna strana), 3 s. (tři strany), but 480 s. (stran)
function afterOne(context: Context): boolean {
  return context.before() === "1";
}
function afterFew(context: Context): boolean {
  return ["2", "3", "4"].includes(context.before());
}

// After an ordinal: 1. por.
function afterOrdinal(context: Context): boolean {
  const before = [...context.before()];
  return (
    before.length > 0 && (isDigit(before.at(-1)!) || (before.length > 1 && before.at(-1) === "." && isDigit(before.at(-2)!)))
  );
}

// Before a range of pages: s. 4-5, S.55-56 (strany čtyři až pět)
function beforePages(context: Context): boolean {
  const next = [...context.after()];
  const dash = next.findIndex((c) => "-–−".includes(c));
  return beforeNumber(context) && dash >= 0 && dash + 1 < next.length && isDigit(next[dash + 1]);
}

// r. before a year: v r. 2020 (v roce), od r. 2020 (od roku)
const YEAR: readonly Reading[] = [
  { words: "roce", when: (context) => beforeNumber(context) && (context.before() === "v" || context.before() === "ve") },
  { words: "roku", when: beforeNumber },
];

// Saints whose names end with -a in the nominative (sv. Anna), unlike the genitive of the others (sv. Václava)
const FEMALE_SAINTS: ReadonlySet<string> = new Set([
  "anna", "ludmila", "anežka", "kateřina", "barbora", "marie", "markéta", "zdislava", "alžběta",
  "hedvika", "klára", "terezie", "voršila", "agáta", "helena", "monika", "veronika", "magdalena",
]);

const SAINT: readonly Reading[] = [
  { words: "svatá", when: (context: Context) => FEMALE_SAINTS.has(toLower(context.after())) },
  { words: "svaté", when: beforeEnding(["y", "ě"]) },
  { words: "svatého", when: beforeEnding(["a", "e", "ího"]) },
  { words: "svatému", when: beforeEnding(["ovi"]) },
  { words: "svatým", when: beforeEnding(["em", "ím"]) },
  { words: "svatou", when: beforeEnding(["ou", "u"]) },
  "svatý",
];

export const TERMS: Terms = {
  abbreviations: {
    "#": [{ words: "číslo", when: beforeNumber }],
    "No.": [{ words: "číslo", when: beforeNumber }],
    // Before a number only: č. 5
    "č.": [{ words: "číslo", when: beforeNumber }],
    "Č.": [{ words: "Číslo", when: beforeNumber }],
    "str.": [{ words: "strana", when: beforeNumber }], // str. 224-226 too
    "Str.": [{ words: "Strany", when: beforePages }, { words: "Strana", when: beforeNumber }],
    "S.": [{ words: "Strany", when: beforePages }, { words: "Strana", when: beforeNumber }],
    "vz.": [{ words: "vzor", when: beforeNumber }],
    "s.": [{ words: "strany", when: beforePages }, { words: "strana", when: beforeNumber }, { words: "strana", when: afterOne },
      { words: "strany", when: afterFew }, { words: "stran", when: afterNumber }], // s. 52; 1 s., 3 s., 480 s.
    "odst.": [{ words: "odstavec", when: beforeNumber }],
    "r.": YEAR,
    // Before a name: Ing. Novák, sv. Václava
    "Ing.": [{ words: "inženýr", when: beforeName }],
    "Mgr.": [{ words: "magistr", when: beforeName }],
    "MUDr.": [{ words: "doktor", when: beforeName }],
    "JUDr.": [{ words: "doktor", when: beforeName }],
    "PhDr.": [{ words: "doktor", when: beforeName }],
    "RNDr.": [{ words: "doktor", when: beforeName }],
    "MVDr.": [{ words: "doktor", when: beforeName }],
    "Bc.": [{ words: "bakalář", when: beforeName }],
    "doc.": [{ words: "docent", when: beforeName }],
    "prof.": [{ words: "profesor", when: beforeName }],
    "dr.": [{ words: "doktor", when: beforeName }],
    "Dr.": [{ words: "Doktor", when: beforeName }],
    "por.": [{ words: "pořadí", when: afterOrdinal }, { words: "poručík", when: beforeName }], // 1. por.: první pořadí
    // VC Británie: Velká cena, in the case of a preposition before it: v předchozí VC Británie (velké ceně)
    "VC": [
      {
        words: "velké ceně",
        when: (context: Context) => {
          const v = (word: string) => word === "v" || word === "ve";
          return beforeName(context) && (v(context.before()) || v(context.before(2)));
        },
      },
      { words: "Velká cena", when: beforeName },
    ],
    "Prof.": [{ words: "Profesor", when: beforeName }],
    "sv.": SAINT,
    "ul.": ["ulice"],
    "nám.": ["náměstí"],
    "písm.": ["písmeno"], // písm. c)
    "tel.": ["telefon"],
    "čp.": ["číslo popisné"],
    "vyd.": ["vydání"],
    "nakl.": ["nakladatelství"],
    "roč.": ["ročník"],
    "stol.": ["století"],
    "kol.": [{ words: "kolektiv", when: afterAny(["a", "&"]) }], // Novák a kol., not všech kol.
    // Anywhere
    "např.": ["například"],
    "Např.": ["Například"],
    "tj.": ["to jest"],
    "tzn.": ["to znamená"],
    "tzv.": soCalledReadings(false),
    "Tzv.": soCalledReadings(true),
    "prodl.": ["prodloužení"],
    "Sb.": [{ words: "Sbírky", when: afterNumber }],
    // za MWh: a unit without a number
    "MWh": [{ words: "megawatthodinu", when: afterAny(["za", "na"]) }],
    "kWh": [{ words: "kilowatthodinu", when: afterAny(["za", "na"]) }],
    "atd.": closing("a tak dále"),
    "apod.": closing("a podobně"),
    "aj.": closing("a jiné"),
    "resp.": ["respektive"],
    "mj.": ["mimo jiné"],
    "Mj.": ["Mimo jiné"],
    "popř.": ["popřípadě"],
    "příp.": ["případně"],
    "zejm.": ["zejména"],
    "zač.": ["začátkem"],
    "p.a.": ["ročně"],
    "p. a.": ["ročně"],
    "vč.": ["včetně"],
    "cca": ["cirka"],
    "cca.": ["cirka"],
    "vs.": ["versus"],
    "var.": ["varieta"],
    "I/O": ["aj ou"], // Google I/O
    "pozn. red.": ["poznámka redakce"],
    "TOP 09": ["TOP devět"], // the party
    TOP09: ["TOP devět"],
    "pozn.": ["poznámka"],
    "př. n. l.": closing("před naším letopočtem"),
    "n. l.": closing("našeho letopočtu"),
    "n. m.": closing("nad mořem"), // 300 m n. m.
    "a. s.": closing("akciová společnost"),
    "s. r. o.": closing("společnost s ručením omezeným"),
    "spol. s r. o.": closing("společnost s ručením omezeným"),
  },
  web: { dot: "tečka", at: "zavináč", slash: "lomítko", hyphen: "pomlčka", underscore: "podtržítko", backslash: "zpětné lomítko", colon: "dvojtečka", tilde: "tilda",
    digits: ["nula", "jedna", "dva", "tři", "čtyři", "pět", "šest", "sedm", "osm", "devět"],
    cut: true,
    www: "www",
    numbers: true,
  },
  closing: new Set(["atd.", "apod.", "aj.", "př. n. l.", "n. l.", "n. m.", "a. s.", "s. r. o.", "spol. s r. o."]),
};
