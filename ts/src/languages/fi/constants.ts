import { dateFormat, keysOf, notation, phoneFormat, suffixFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import type { Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import { beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Readings, afterNote } from "../../text/readings.ts";
import type { Keys } from "../../text/scan.ts";
import { isDigit, isSpace } from "../../text/unicode.ts";
import type { Joiners } from "../grammar.ts";

/**
 * A word as its cases are built: the nominative, the weak stem (the genitive, the inessive, the adessive...), the
 * strong stem (the illative and the essive), and the partitive, whose last vowel gives the vowel harmony.
 * kaksi: kahden, kahdessa, kahteen, kahtena, kahta
 */
export interface Word {
  readonly nominative: string;
  readonly weak: string;
  readonly strong: string;
  readonly partitive: string;
}

function word(nominative: string, weak: string, strong: string, partitive: string): Word {
  return { nominative, weak, strong, partitive };
}

// 0 to 10
export const ONES: readonly Word[] = [
  word("nolla",     "nolla",     "nolla",     "nollaa"),
  word("yksi",      "yhde",      "yhte",      "yhtä"),
  word("kaksi",     "kahde",     "kahte",     "kahta"),
  word("kolme",     "kolme",     "kolme",     "kolmea"),
  word("neljä",     "neljä",     "neljä",     "neljää"),
  word("viisi",     "viide",     "viite",     "viittä"),
  word("kuusi",     "kuude",     "kuute",     "kuutta"),
  word("seitsemän", "seitsemä",  "seitsemä",  "seitsemää"),
  word("kahdeksan", "kahdeksa",  "kahdeksa",  "kahdeksaa"),
  word("yhdeksän",  "yhdeksä",   "yhdeksä",   "yhdeksää"),
  word("kymmenen",  "kymmene",   "kymmene",   "kymmentä"),
];

// The name of a channel or a series numbered 1: TV1:ssä, TV ykkösessä
export const ONE = word("ykkönen", "ykköse", "ykköse", "ykköstä");

export const HUNDRED = word("sata", "sada", "sata", "sataa");
export const THOUSAND = word("tuhat", "tuhanne", "tuhante", "tuhatta");

// Scales above a thousand, said apart: kaksi miljoonaa viisisataatuhatta
export const LARGE_SCALES: ReadonlyArray<readonly [bigint, Word]> = [
  [1000000000000000000n, word("triljoona", "triljoona", "triljoona", "triljoonaa")],
  [1000000000000000n,    word("biljardi",  "biljardi",  "biljardi",  "biljardia")],
  [1000000000000n,       word("biljoona",  "biljoona",  "biljoona",  "biljoonaa")],
  [1000000000n,          word("miljardi",  "miljardi",  "miljardi",  "miljardia")],
  [1000000n,             word("miljoona",  "miljoona",  "miljoona",  "miljoonaa")],
];

// The ordinals of 0 to 10; 1 and 2 end a number (kahdeskymmenesensimmäinen) but are yhdes and kahdes inside one
export const ORDINAL_ONES: readonly Word[] = [
  word("nollas",      "nollanne",      "nollante",      "nollatta"),
  word("ensimmäinen", "ensimmäise",    "ensimmäise",    "ensimmäistä"),
  word("toinen",      "toise",         "toise",         "toista"),
  word("kolmas",      "kolmanne",      "kolmante",      "kolmatta"),
  word("neljäs",      "neljänne",      "neljänte",      "neljättä"),
  word("viides",      "viidenne",      "viidente",      "viidettä"),
  word("kuudes",      "kuudenne",      "kuudente",      "kuudetta"),
  word("seitsemäs",   "seitsemänne",   "seitsemänte",   "seitsemättä"),
  word("kahdeksas",   "kahdeksanne",   "kahdeksante",   "kahdeksatta"),
  word("yhdeksäs",    "yhdeksänne",    "yhdeksänte",    "yhdeksättä"),
  word("kymmenes",    "kymmenenne",    "kymmenente",    "kymmenettä"),
];

export const ONETH = word("yhdes", "yhdenne", "yhdente", "yhdettä");
export const TWOTH = word("kahdes", "kahdenne", "kahdente", "kahdetta");
export const HUNDREDTH = word("sadas", "sadanne", "sadante", "sadatta");
export const THOUSANDTH = word("tuhannes", "tuhannenne", "tuhannente", "tuhannetta");
export const MILLIONTH = word("miljoonas", "miljoonanne", "miljoonante", "miljoonatta");

// Months in the nominative; a date says them in the partitive: kuudes joulukuuta
export const MONTHS = [
  "tammikuu", "helmikuu", "maaliskuu", "huhtikuu", "toukokuu",  "kesäkuu",
  "heinäkuu", "elokuu",   "syyskuu",   "lokakuu",  "marraskuu", "joulukuu",
] as const;

// The part of a fraction: kolmasosa, kolmasosaa, kolmasosan
export const PART = word("osa", "osa", "osa", "osaa");
export const PERCENT = word("prosentti", "prosenti", "prosentti", "prosenttia");
export const CENT = word("sentti", "senti", "sentti", "senttiä");
// A degree Celsius in a case: -30 °C:ssä, miinus kolmessakymmenessä celsiusasteessa
export const CELSIUS = word("celsiusaste", "celsiusastee", "celsiusastee", "celsiusastetta");

// Currencies, with the euro and the dollar read with their cents: viisi euroa viisikymmentä senttiä
export const CURRENCIES: Readonly<Record<string, Word>> = {
  "¢": CENT,
  "€":   word("euro", "euro", "euro", "euroa"),             "EUR": word("euro", "euro", "euro", "euroa"),
  "$":   word("dollari", "dollari", "dollari", "dollaria"), "USD": word("dollari", "dollari", "dollari", "dollaria"),
  "£":   word("punta", "punna", "punta", "puntaa"),         "GBP": word("punta", "punna", "punta", "puntaa"),
  "¥":   word("jeni", "jeni", "jeni", "jeniä"),             "JPY": word("jeni", "jeni", "jeni", "jeniä"),
  "SEK": word("kruunu", "kruunu", "kruunu", "kruunua"),     "snt": word("sentti", "senti", "sentti", "senttiä"),
};

// Scales written short: 5 milj. euroa, 2 mrd. €
export const SCALES: Readonly<Record<string, Word>> = {
  "milj.": word("miljoona", "miljoona", "miljoona", "miljoonaa"),
  "milj":  word("miljoona", "miljoona", "miljoona", "miljoonaa"),
  "mrd.":  word("miljardi", "miljardi", "miljardi", "miljardia"),
  "mrd":   word("miljardi", "miljardi", "miljardi", "miljardia"),
  "mljd.": word("miljardi", "miljardi", "miljardi", "miljardia"),
  "tuh.":  word("tuhat", "tuhanne", "tuhante", "tuhatta"),
};

export const UNITS: Readonly<Record<string, Word>> = {
  "mAh": word("milliampeeritunti", "milliampeeritunni", "milliampeeritunti", "milliampeerituntia"),
  "x": word("kerta", "kerra", "kerta", "kertaa"),
  "°F": word("fahrenheitaste", "fahrenheitastee", "fahrenheitastee", "fahrenheitastetta"),
  "km":  word("kilometri", "kilometri", "kilometri", "kilometriä"),
  "m":   word("metri", "metri", "metri", "metriä"),
  "cm":  word("senttimetri", "senttimetri", "senttimetri", "senttimetriä"),
  "mm":  word("millimetri", "millimetri", "millimetri", "millimetriä"),
  "km²": word("neliökilometri", "neliökilometri", "neliökilometri", "neliökilometriä"),
  "m²":  word("neliömetri", "neliömetri", "neliömetri", "neliömetriä"),
  "m2":  word("neliömetri", "neliömetri", "neliömetri", "neliömetriä"),
  "m³":  word("kuutiometri", "kuutiometri", "kuutiometri", "kuutiometriä"),
  "ha":  word("hehtaari", "hehtaari", "hehtaari", "hehtaaria"),
  "kg":  word("kilogramma", "kilogramma", "kilogramma", "kilogrammaa"),
  "g":   word("gramma", "gramma", "gramma", "grammaa"),
  "mg":  word("milligramma", "milligramma", "milligramma", "milligrammaa"),
  "t":   word("tonni", "tonni", "tonni", "tonnia"),
  "tn":  word("tonni", "tonni", "tonni", "tonnia"),
  "l":   word("litra", "litra", "litra", "litraa"),
  "dl":  word("desilitra", "desilitra", "desilitra", "desilitraa"),
  "ml":  word("millilitra", "millilitra", "millilitra", "millilitraa"),
  "TB":  word("teratavu", "teratavu", "teratavu", "teratavua"),
  "GB":  word("gigatavu", "gigatavu", "gigatavu", "gigatavua"),
  "MB":  word("megatavu", "megatavu", "megatavu", "megatavua"),
  "Gt":  word("gigatavu", "gigatavu", "gigatavu", "gigatavua"),
  "Mt":  word("megatavu", "megatavu", "megatavu", "megatavua"),
  "kt":  word("kilotavu", "kilotavu", "kilotavu", "kilotavua"),
  "Hz":  word("hertsi", "hertsi", "hertsi", "hertsiä"),
  "W":   word("watti", "wati", "watti", "wattia"),
  "kW":  word("kilowatti", "kilowati", "kilowatti", "kilowattia"),
  "MW":  word("megawatti", "megawati", "megawatti", "megawattia"),
  "GW":  word("gigawatti", "gigawati", "gigawatti", "gigawattia"),
  "kWh": word("kilowattitunti", "kilowattitunni", "kilowattitunti", "kilowattituntia"),
  "MWh": word("megawattitunti", "megawattitunni", "megawattitunti", "megawattituntia"),
  "GWh": word("gigawattitunti", "gigawattitunni", "gigawattitunti", "gigawattituntia"),
  "TWh": word("terawattitunti", "terawattitunni", "terawattitunti", "terawattituntia"),
  "V":   word("voltti", "volti", "voltti", "volttia"),
  "°C":  word("aste", "astee", "astee", "astetta"),
  "° C": word("aste", "astee", "astee", "astetta"),
  "℃":   word("aste", "astee", "astee", "astetta"),
  "°":   word("aste", "astee", "astee", "astetta"),
  "°N":  word("aste", "astee", "astee", "astetta"),
  "° N": word("aste", "astee", "astee", "astetta"),
  "°S":  word("aste", "astee", "astee", "astetta"),
  "° S": word("aste", "astee", "astee", "astetta"),
  "°E":  word("aste", "astee", "astee", "astetta"),
  "° E": word("aste", "astee", "astee", "astetta"),
  "°W":  word("aste", "astee", "astee", "astetta"),
  "° W": word("aste", "astee", "astee", "astetta"),
  "h":   word("tunti", "tunni", "tunti", "tuntia"),
  "min": word("minuutti", "minuuti", "minuutti", "minuuttia"),
  "s":   word("sekunti", "sekunni", "sekunti", "sekuntia"),
  "hv":  word("hevosvoima", "hevosvoima", "hevosvoima", "hevosvoimaa"),
  "dB":  word("desibeli", "desibeli", "desibeli", "desibeliä"),
  "px":  word("pikseli", "pikseli", "pikseli", "pikseliä"),
  "§":   word("pykälä", "pykälä", "pykälä", "pykälää"),
  "kpl": word("kappale", "kappalee", "kappalee", "kappaletta"),
  "as.": word("asukas", "asukkaa", "asukkaa", "asukasta"),
};

/**
 * Nouns often counted, whose case decides the case of the number before them where the ending alone can't (the -sta
 * of viidestä prosentista is also the partitive of viisi ihmistä). A word ending in one of their forms is taken as a
 * compound of it: neliömetrillä.
 */
export const NOUNS: readonly Word[] = [
  word("prosentti", "prosenti", "prosentti", "prosenttia"), word("euro", "euro", "euro", "euroa"),
  word("sentti", "senti", "sentti", "senttiä"),             word("dollari", "dollari", "dollari", "dollaria"),
  word("vuosi", "vuode", "vuote", "vuotta"),                word("kuukausi", "kuukaude", "kuukaute", "kuukautta"),
  word("vuorokausi", "vuorokaude", "vuorokaute", "vuorokautta"), word("viikko", "viiko", "viikko", "viikkoa"),
  word("päivä", "päivä", "päivä", "päivää"),                word("tunti", "tunni", "tunti", "tuntia"),
  word("minuutti", "minuuti", "minuutti", "minuuttia"),     word("sekunti", "sekunni", "sekunti", "sekuntia"),
  word("kerta", "kerra", "kerta", "kertaa"),                word("henkilö", "henkilö", "henkilö", "henkilöä"),
  word("ihminen", "ihmise", "ihmise", "ihmistä"),           word("asukas", "asukkaa", "asukkaa", "asukasta"),
  word("lapsi", "lapse", "lapse", "lasta"),                 word("nainen", "naise", "naise", "naista"),
  word("mies", "miehe", "miehe", "miestä"),                 word("metri", "metri", "metri", "metriä"),
  word("kilo", "kilo", "kilo", "kiloa"),                    word("tonni", "tonni", "tonni", "tonnia"),
  word("litra", "litra", "litra", "litraa"),                word("aste", "astee", "astee", "astetta"),
  word("piste", "pistee", "pistee", "pistettä"),            word("maali", "maali", "maali", "maalia"),
  word("ottelu", "ottelu", "ottelu", "ottelua"),            word("ääni", "ääne", "ääne", "ääntä"),
  word("paikka", "paika", "paikka", "paikkaa"),             word("kunta", "kunna", "kunta", "kuntaa"),
  word("kaupunki", "kaupungi", "kaupunki", "kaupunkia"),    word("talo", "talo", "talo", "taloa"),
  word("luokka", "luoka", "luokka", "luokkaa"),             word("kierros", "kierrokse", "kierrokse", "kierrosta"),
  word("tapaus", "tapaukse", "tapaukse", "tapausta"),       word("jäsen", "jäsene", "jäsene", "jäsentä"),
  word("potilas", "potilaa", "potilaa", "potilasta"),       word("kappale", "kappalee", "kappalee", "kappaletta"),
  word("hehtaari", "hehtaari", "hehtaari", "hehtaaria"),    word("miljoona", "miljoona", "miljoona", "miljoonaa"),
  word("miljardi", "miljardi", "miljardi", "miljardia"),    word("sija", "sija", "sija", "sijaa"),
  word("työntekijä", "työntekijä", "työntekijä", "työntekijää"), word("pelaaja", "pelaaja", "pelaaja", "pelaajaa"),
  word("opiskelija", "opiskelija", "opiskelija", "opiskelijaa"), word("osallistuja", "osallistuja", "osallistuja", "osallistujaa"),
];

// Words after a number which look inflected but are not what it counts: klo 12 mennessä, 3 vastaan, 5 jälkeen
export const NOT_COUNTED: ReadonlySet<string> = new Set([
  "alkaen", "asti", "saakka", "lähtien", "mennessä", "jälkeen", "aikana", "aikaan", "välillä", "kanssa",
  "vuoksi", "takia", "lisäksi", "ennen", "sitten", "mukaan", "verran", "vastaan", "ilman", "varten",
  "kautta", "luona", "alla", "yllä", "päällä", "sisällä", "kesken", "myöten", "maissa", "tienoilla",
  "paikkeilla", "kieppeillä", "aikoihin", "joukossa", "joukosta", "joukkoon", "osalta", "puolella",
  "puolelta", "puolesta", "ohella", "ympärillä", "edellä", "takana", "jäljessä", "kuluttua", "kuluessa",
  "päästä", "yhteensä", "kaikkiaan", "ainoastaan", "kokonaan", "takaisin", "enemmän", "vähemmän",
  "aiemmin", "myöhemmin", "aikaisemmin", "yhdessä", "ollessa", "ollen", "aamulla", "illalla", "yöllä",
  "päivällä", "aamupäivällä", "iltapäivällä", "jossa", "josta", "johon", "jolla", "jolta", "jolle",
  "jonka", "joiden", "joissa", "joista", "joihin", "joilla", "joille", "missä", "mistä", "mihin",
  "millä", "miltä", "mille", "minkä", "siinä", "siitä", "siihen", "sillä", "siltä", "sille", "tässä",
  "tästä", "tähän", "tällä", "tältä", "tälle", "tämän", "niissä", "niistä", "niihin", "niillä",
  "niille", "niiden", "heidän", "meidän", "teidän", "hänen", "minun", "sinun", "kuin", "niin",
  "lukemin",
]);

// Words before a number which make it a name or a label, said in the nominative: kello 12, sivulla 5, numero 3
export const LABELS: ReadonlySet<string> = new Set([
  "kello", "klo", "numero", "numerossa", "numeroon", "numerosta", "nro", "sivu", "sivulla", "sivulta", "sivun", "luku", "luvussa", "kohta",
  "kohdassa", "pykälä", "pykälän", "pykälässä", "artikla", "artiklan", "artiklassa", "linja", "linjan",
  "linjalla", "versio", "versiossa", "huone", "huoneessa", "tie", "tiellä", "valtatie", "valtatiellä",
  "kantatie", "kantatiellä", "sija", "sijalla", "sijalle", "sijalta", "ryhmä", "ryhmässä", "kanava",
  "kanavalla", "raita", "vaalipiiri", "lohko", "lohkossa",
]);

// Starts of words before a year, which make a four-digit number a year, said in the nominative: vuonna 2022 aikana
// A league's tier after a Roman numeral: III-divisioonan, kolmannen divisioonan
export const TIERS: Keys = ["-divisioona", "-divisioonan", "-divisioonassa", "-divisioonaan", "-divisioonasta"];

export const YEAR_CUES: Keys = [
  "vuo", "kausi", "kauden", "kaudella", "kaudesta", "kauteen", "keväällä", "kesällä", "syksyllä",
  "talvella", "keväänä", "kesänä", "syksynä", "talvena", "tammikuu", "helmikuu", "maaliskuu", "huhtikuu",
  "toukokuu", "kesäkuu", "heinäkuu", "elokuu", "syyskuu", "lokakuu", "marraskuu", "joulukuu",
];

// Parts of the names of military units, which an ordinal before them agrees with: 6. Jääkärirykmentistä
export const TROOPS: readonly string[] = ["rykment", "pataljoon", "prikaat", "divisioon", "armeijakun", "laivue", "komppani"];

// Starts of words of sport and votes, which make a range of small numbers a score: voitti 3–1, äänin 7–4
export const SPORT_WORDS: Keys = [
  "ottelu", "voit", "häv", "tappio", "maali", "tasapel", "tasoit", "johto", "johdo", "erässä", "erän",
  "jatkoaj", "liiga", "peli", "finaali", "välierä", "joukkue", "äänin", "lopputulos",
  "lukemin", "yhteismaalein", "maalein", "kaatui", "turnau", "kavens", "karkas", "puoliaja", "vieraissa",
  "kotikentä", "veikkausliiga", "nhl", "khl", "mestaruus", "cup", "osuma", "rangaistuslauka", "sarja",
  "kotijoukkue", "vierasjoukkue", "tilanteessa", "tilanne", "murska", "murjo", "kukist", "kaatoi", "nujersi",
];

// Kustaa III (Kustaa kolmas), osa III (osa kolme), II maailmansota (toinen maailmansota)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "kustaa", "kaarle", "juhana", "eerik", "erik", "aleksanteri", "nikolai", "pietari", "katariina",
    "elisabet", "elisabeth", "kristian", "fredrik", "frederik", "olavi", "olav", "ludvig", "henrik",
    "yrjö", "edvard", "vilhelm", "wilhelm", "frans", "leopold", "napoleon", "paavali", "johannes",
    "benedictus", "pius", "leo", "gregorius", "sigismund", "ivan", "aleksei", "kristiina", "filip",
    "ludvig", "maria", "ramses", "harald", "haakon", "magnus", "margareeta", "margrethe", "kaarlo",
    "george", "charles", "richard", "henry", "edward", "james", "william", "louis", "ludvik", "otto",
    "rudolf", "ferdinand", "umberto", "vittorio", "juan", "carlos", "felipe", "alfonso", "mehmed",
    "selim", "abdullah", "hussein", "faisal", "innocentius", "urbanus", "clemens", "bonifatius", "konstantin", "kambyses",
    "malcolm", "albrekt", "ahmed", "demetrios", "sixtus", "isabel",
  ]),
  before: new Set(["osa", "osassa", "osan", "luku", "luvussa", "vaihe", "kausi", "liite", "kirja", "nide"]),
  after: new Set([
    "maailmansota", "maailmansodan", "maailmansodassa", "maailmansotaa", "maailmansodasta",
    "maailmansotaan", "vuosisata", "vuosisadan", "vuosisadalla",
  ]),
};

// The 80s, Rollin 40s, MNet 20's: an English decade, said in English after "the" or a name
export const DECADE_SUFFIXES = ["s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true });
export const ENGLISH_DECADES = [
  "twenties", "thirties", "forties", "fifties", "sixties", "seventies", "eighties", "nineties",
];

// 6.12.1917, 6.12.: the day, the month, and maybe the year, with a dot closing the month
export const DATE_FORMAT = dateFormat({
  separators: ".", boundaries: ".,", yearRequired: false, shortYear: false, closingSeparator: true,
});

// 040 123 4567, 0295 416 194, 09-123 4567, 050-1234567: an area code with a leading zero, then the number
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 4], [3, 4], [3, 4]], separators: "- ", leadingZero: true }),
  phoneFormat({ groups: [[2, 3], [6, 8]], separators: "-", leadingZero: true }),
];

// A compass point after degrees, read after them: 4°W, neljä astetta läntistä pituutta; 70°49′S
export const COMPASS: Readonly<Record<string, string>> = {
  N: "pohjoista leveyttä", S: "eteläistä leveyttä", E: "itäistä pituutta", W: "läntistä pituutta",
};

// What an amount is counted by after a slash: 80 km/h, viisi euroa kilolta
export const PER: Readonly<Record<string, string>> = {
  "h": "tunnissa",      "t": "tunnissa",       "s": "sekunnissa",      "min": "minuutissa",
  "kk": "kuukaudessa",  "v": "vuodessa",       "vrk": "vuorokaudessa", "kg": "kilolta",
  "l": "litralta",      "km": "kilometriltä",  "m²": "neliömetriltä",  "m2": "neliömetriltä",
  "kWh": "kilowattitunnilta", "MWh": "megawattitunnilta", "hlö": "henkilöltä", "k": "kuukaudessa",
  "ha": "hehtaarilta",  "ha/v": "hehtaarilta vuodessa",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.",
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, shortSeasons: true, per: PER,
  codeCues: ["numero", "id"],
  durationCues: ["kest"],
  durationPhrases: ["kesto on", "kesto oli", "kesti vain", "kesti noin"],
  minuteWords: ["minuuttia", "min"],
  versions: new Set(["versio", "version", "versiota"]),
});

// Words between numbers: 2.0.1, 10.0.0.51, 1920x1080, 3–1, -5, 2 + 2, 3 1/2; ranges are read in their cases
export const JOINERS: Joiners = {
  point: "piste", dot: "piste", range: " ", by: "kertaa", score: "-", minus: "miinus",
  plus: "plus", fraction: " ja ", half: " ja puoli",
};

export const FRACTIONS: Fractions = {
  "1/2": "puoli", "1/4": "neljännes", "3/4": "kolme neljäsosaa",
  // Names, not fractions: 24/7
  "24/7": "kaksikymmentäneljä seitsemän",
};

// A minus standing apart before degrees, not a dash between two numbers: - 31 astetta
function beforeDegrees(context: Context): boolean {
  const head = context.head(), tail = context.tail();
  const previous = [...context.before()];
  return (
    (head.length === 0 || isSpace(head[head.length - 1])) &&
    (previous.length === 0 || !isDigit(previous[previous.length - 1])) &&
    tail.length >= 2 &&
    tail[0] === " " &&
    isDigit(tail[1]) &&
    context.after(2).startsWith("aste")
  );
}

// A prime after minutes with a decimal, which CoordinatePattern leaves: 24°57,3', viisikymmentäseitsemän pilkku kolme
// minuuttia
function afterDecimalMinutes(context: Context): boolean {
  const previous = [...context.before()];
  const head = context.head();
  const degree = previous.indexOf("°");
  return (
    degree >= 0 &&
    previous.indexOf(",", degree) >= 0 &&
    isDigit(previous[previous.length - 1]) &&
    head.length > 0 &&
    isDigit(head[head.length - 1])
  );
}

export const SYMBOLS: Readings = {
  "§§": ["pykälät"],
  "&": ["ja"],      "€": ["euroa"],      "$": ["dollaria"],  "£": ["puntaa"],   "+": ["plus"],
  "=": ["on yhtä kuin"], "@": ["ät"],    "%": ["prosenttia"], "°": ["astetta"], "#": [{ words: "sharp", when: afterNote }, "risuaita"],
  "²": ["toiseen"], "π": ["pii"],        "×": ["kertaa"], "÷": ["jaettuna luvulla"],     "½": ["puoli"],   "§": ["pykälä"],
  "±": ["plus miinus"],
  "‰": ["promillea"],
  "+/-": ["plus miinus"],
  "≥": ["suurempi tai yhtä suuri kuin"],
  "≤": ["pienempi tai yhtä suuri kuin"],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "pienempi kuin", when: comparesName }, { words: "alle", when: beforeValue }],
  ">": [{ words: "suurempi kuin", when: comparesName }, { words: "yli", when: beforeValue }],
  "~": [{ words: "noin", when: beforeValue }],
  "≈": [{ words: "noin", when: beforeValue }],
  // Only between numbers: B*256
  "*": [{ words: "kertaa", when: betweenNumbers }],
  "-": [{ words: "miinus", when: beforeDegrees }],
  "'": [{ words: "minuuttia", when: afterDecimalMinutes }],
  "′": [{ words: "minuuttia", when: afterDecimalMinutes }],
};

// After a number: 5 v. (vuotta); mm. (muun muassa) is not, but 5 mm. is
function afterNumber(context: Context): boolean {
  const previous = [...context.before()];
  return previous.length > 0 && isDigit(previous[previous.length - 1]);
}

function notAfterNumber(context: Context): boolean {
  return !afterNumber(context);
}

// Before a four-digit year or a day of a month: s. 1950, s. 28. elokuuta (syntynyt), k. 2006 (kuollut); but s. 45 (sivu)
function beforeYear(context: Context): boolean {
  const next = context.after();
  const digits = next.length > 0 && [...next].every((c) => isDigit(c));
  return (
    digits &&
    ((next.length === 4 && (next[0] === "1" || next[0] === "2")) ||
      (next.length <= 2 && context.after(2).endsWith("kuuta")))
  );
}

// Before a phone number: p. 040 123 (puhelin), but p. 229 is a page
function beforePhone(context: Context): boolean {
  const next = context.after();
  return next.length >= 2 && next[0] === "0" && isDigit(next[1]);
}

// Before a date: la 29.1.
function beforeDate(context: Context): boolean {
  const next = context.after();
  return next.length > 0 && isDigit(next[0]) && next.includes(".");
}

export const TERMS: Terms = {
  abbreviations: {
    "vs.": [{ words: "versus", when: beforeName }, { words: "versus", when: beforeNumber }], // but vs. kaupunginjohtaja: virkaa tekevä
    "#": [{ words: "numero", when: beforeNumber }],
    "No.": [{ words: "numero", when: beforeNumber }],
    // Before a number only: klo 8, n. 50, nro 5
    "klo": [{ words: "kello", when: beforeNumber }],
    "Klo": [{ words: "Kello", when: beforeNumber }],
    "n.": [{ words: "noin", when: beforeNumber }],
    "nro": [{ words: "numero", when: beforeNumber }],
    "nro.": [{ words: "numero", when: beforeNumber }],
    Nro: [{ words: "numero", when: beforeNumber }],
    "n:o": [{ words: "numero", when: beforeNumber }],
    nrot: [{ words: "numerot", when: beforeNumber }],
    "v.": [{ words: "vuonna", when: beforeNumber }, { words: "vuotta", when: afterNumber }],
    "s.": [{ words: "syntynyt", when: beforeYear }, { words: "sivu", when: beforeNumber }],
    "k.": [{ words: "kuollut", when: beforeYear }],
    // An element after its mass number, in a case: 238 U:a (uraania)
    "U:a": [{ words: "uraania", when: afterNumber }],
    "Pu:ta": [{ words: "plutoniumia", when: afterNumber }],
    "C:tä": [{ words: "hiiltä", when: afterNumber }],
    "puh.": [{ words: "puhelin", when: beforeNumber }],
    "p.": [{ words: "puhelin", when: beforePhone }],
    "P.": [{ words: "puhelin", when: beforePhone }],
    // A weekday before a date: la 29.1. (lauantaina); a range of weekdays: ma-pe (maanantaista perjantaihin)
    "ma": [{ words: "maanantaina", when: beforeDate }],
    "ti": [{ words: "tiistaina", when: beforeDate }],
    "ke": [{ words: "keskiviikkona", when: beforeDate }],
    "to": [{ words: "torstaina", when: beforeDate }],
    "pe": [{ words: "perjantaina", when: beforeDate }],
    "la": [{ words: "lauantaina", when: beforeDate }],
    "su": [{ words: "sunnuntaina", when: beforeDate }],
    "ma-pe": ["maanantaista perjantaihin"],
    "ma-to": ["maanantaista torstaihin"],
    "ma-la": ["maanantaista lauantaihin"],
    "ma-su": ["maanantaista sunnuntaihin"],
    "ti-pe": ["tiistaista perjantaihin"],
    "pe-su": ["perjantaista sunnuntaihin"],
    "la-su": ["lauantaista sunnuntaihin"],
    // Before a name: prof. Virtanen, tri Lehtonen
    "prof.": [{ words: "professori", when: beforeName }],
    "Prof.": [{ words: "professori", when: beforeName }],
    "tri": [{ words: "tohtori", when: beforeName }],
    "dos.": [{ words: "dosentti", when: beforeName }],
    "Dr.": [{ words: "tohtori", when: beforeName }],
    // Anywhere
    "esim.": ["esimerkiksi"],
    "Esim.": ["Esimerkiksi"],
    "mm.": [{ words: "muun muassa", when: notAfterNumber }],
    "Mm.": ["Muun muassa"],
    "ns.": ["niin sanottu"],
    "jne.": ["ja niin edelleen"],
    "ym.": ["ynnä muuta"],
    "yms.": ["ynnä muuta sellaista"],
    "tms.": ["tai muuta sellaista"],
    "ts.": ["toisin sanoen"],
    "vrt.": ["vertaa"],
    "ks.": ["katso"],
    "ko.": ["kyseinen"],
    "ent.": ["entinen"],
    "lk.": ["luokka"],
    "eKr.": ["ennen Kristusta"],
    "jKr.": ["jälkeen Kristuksen"],
    "eaa.": ["ennen ajanlaskun alkua"],
    "eaa": ["ennen ajanlaskun alkua"],
    "jaa.": ["jälkeen ajanlaskun alun"],
    "Oy": ["osakeyhtiö"],
    "Oy:n": ["osakeyhtiön"],
    "Oyj": ["julkinen osakeyhtiö"],
    "Oyj:n": ["julkisen osakeyhtiön"],
    "ry": ["rekisteröity yhdistys"],
    "ry:n": ["rekisteröidyn yhdistyksen"],
    "pj.": ["puheenjohtaja"],
    "huom.": ["huomaa"],
    "o.s.": ["omaa sukua"],
  },
  web: { dot: "piste", at: "ät", slash: "kauttaviiva", hyphen: "viiva", underscore: "alaviiva", backslash: "kenoviiva", colon: "kaksoispiste", tilde: "tilde",
    digits: ["nolla", "yksi", "kaksi", "kolme", "neljä", "viisi", "kuusi", "seitsemän", "kahdeksan", "yhdeksän"],
    www: "www",
  },
  closing: new Set(["jne.", "ym.", "yms.", "tms.", "eaa.", "jaa."]),
};
