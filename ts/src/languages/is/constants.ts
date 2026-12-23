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
import type { Context } from "../../text/context.ts";
import { digitsEnd, isDigitAfter, skipSpace, type Keys } from "../../text/scan.ts";
import { afterAny, afterDigit, beforeName, beforeNumber, beforeValue, comparesName, betweenNumbers, type Readings, afterNote } from "../../text/readings.ts";
import { toLower } from "../../text/strings.ts";
import { isDigit, isLower } from "../../text/unicode.ts";
import { Case, Gender, type Joiners } from "../grammar.ts";

// The numbers below 20 as said on their own, in the neuter: eitt, tvö, þrjú, fjögur
export const ONES = [
  "núll", "eitt",   "tvö",   "þrjú",     "fjögur",   "fimm",     "sex",    "sjö",     "átta",  "níu",
  "tíu",  "ellefu", "tólf",  "þrettán",  "fjórtán",  "fimmtán",  "sextán", "sautján", "átján", "nítján",
] as const;

export const TENS = ["", "", "tuttugu", "þrjátíu", "fjörutíu", "fimmtíu", "sextíu", "sjötíu", "áttatíu", "níutíu"] as const;

// 1 to 4 by case (as Case: nominative, genitive, dative, accusative) and gender (masculine, feminine, neuter)
export const INFLECTED: readonly (readonly (readonly string[])[])[] = [
  [["einn", "ein", "eitt"], ["eins", "einnar", "eins"], ["einum", "einni", "einu"], ["einn", "eina", "eitt"]],
  [["tveir", "tvær", "tvö"], ["tveggja", "tveggja", "tveggja"], ["tveimur", "tveimur", "tveimur"], ["tvo", "tvær", "tvö"]],
  [["þrír", "þrjár", "þrjú"], ["þriggja", "þriggja", "þriggja"], ["þremur", "þremur", "þremur"], ["þrjá", "þrjár", "þrjú"]],
  [["fjórir", "fjórar", "fjögur"], ["fjögurra", "fjögurra", "fjögurra"], ["fjórum", "fjórum", "fjórum"], ["fjóra", "fjórar", "fjögur"]],
];

// hálfur by case and gender, as INFLECTED: tveir og hálfur, tvo og hálfan
export const HALF: readonly (readonly string[])[] = [
  ["hálfur", "hálf", "hálft"], ["hálfs", "hálfrar", "hálfs"], ["hálfum", "hálfri", "hálfu"],
  ["hálfan", "hálfa", "hálft"],
];

// The stems of the ordinals below 20 and of the tens, which take the weak endings: fyrst-i, þriðj-a, tuttugast-a.
// 2 is annar, strong (ANNAR).
export const ORDINAL_STEMS = [
  "núllt",   "fyrst",    "",         "þriðj",    "fjórð",    "fimmt",   "sjött",    "sjöund",  "áttund",  "níund",
  "tíund",   "elleft",   "tólft",    "þrettánd", "fjórtánd", "fimmtánd", "sextánd", "sautjánd", "átjánd", "nítjánd",
] as const;

export const ORDINAL_TENS = [
  "", "", "tuttugast", "þrítugast", "fertugast", "fimmtugast", "sextugast", "sjötugast", "áttugast", "nítugast",
] as const;

// annar by case and gender, as INFLECTED
export const ANNAR: readonly (readonly string[])[] = [
  ["annar", "önnur", "annað"], ["annars", "annarrar", "annars"], ["öðrum", "annarri", "öðru"],
  ["annan", "aðra", "annað"],
];

export const MONTHS = [
  "janúar", "febrúar", "mars",      "apríl",   "maí",      "júní",
  "júlí",   "ágúst",   "september", "október", "nóvember", "desember",
] as const;

// A noun a number counts: its gender, and its forms in the singular, then the plural, each by Case (nominative,
// genitive, dative, accusative). A number agrees with it: tveir dagar, tvær krónur, tvö ár.
export interface Noun {
  readonly gender: Gender;
  readonly forms: readonly string[];
}

export const METRE: Noun = { gender: Gender.MASCULINE, forms: ["metri", "metra", "metra", "metra", "metrar", "metra", "metrum", "metra"] };
export const KILOMETRE: Noun = { gender: Gender.MASCULINE, forms: ["kílómetri", "kílómetra", "kílómetra", "kílómetra", "kílómetrar", "kílómetra", "kílómetrum", "kílómetra"] };
export const CENTIMETRE: Noun = { gender: Gender.MASCULINE, forms: ["sentímetri", "sentímetra", "sentímetra", "sentímetra", "sentímetrar", "sentímetra", "sentímetrum", "sentímetra"] };
export const MILLIMETRE: Noun = { gender: Gender.MASCULINE, forms: ["millimetri", "millimetra", "millimetra", "millimetra", "millimetrar", "millimetra", "millimetrum", "millimetra"] };
export const SQUARE_METRE: Noun = { gender: Gender.MASCULINE, forms: ["fermetri", "fermetra", "fermetra", "fermetra", "fermetrar", "fermetra", "fermetrum", "fermetra"] };
export const SQUARE_KILOMETRE: Noun = { gender: Gender.MASCULINE, forms: ["ferkílómetri", "ferkílómetra", "ferkílómetra", "ferkílómetra", "ferkílómetrar", "ferkílómetra", "ferkílómetrum", "ferkílómetra"] };
export const HECTARE: Noun = { gender: Gender.MASCULINE, forms: ["hektari", "hektara", "hektara", "hektara", "hektarar", "hektara", "hekturum", "hektara"] };
export const LITRE: Noun = { gender: Gender.MASCULINE, forms: ["lítri", "lítra", "lítra", "lítra", "lítrar", "lítra", "lítrum", "lítra"] };
export const MILLILITRE: Noun = { gender: Gender.MASCULINE, forms: ["millilítri", "millilítra", "millilítra", "millilítra", "millilítrar", "millilítra", "millilítrum", "millilítra"] };
export const KILO: Noun = { gender: Gender.NEUTER, forms: ["kíló", "kílós", "kílói", "kíló", "kíló", "kílóa", "kílóum", "kíló"] };
export const GRAM: Noun = { gender: Gender.NEUTER, forms: ["gramm", "gramms", "grammi", "gramm", "grömm", "gramma", "grömmum", "grömm"] };
export const TONNE: Noun = { gender: Gender.NEUTER, forms: ["tonn", "tonns", "tonni", "tonn", "tonn", "tonna", "tonnum", "tonn"] };
export const DEGREE: Noun = { gender: Gender.FEMININE, forms: ["gráða", "gráðu", "gráðu", "gráðu", "gráður", "gráða", "gráðum", "gráður"] };
export const HOUR: Noun = { gender: Gender.FEMININE, forms: ["klukkustund", "klukkustundar", "klukkustund", "klukkustund", "klukkustundir", "klukkustunda", "klukkustundum", "klukkustundir"] };
export const MINUTE: Noun = { gender: Gender.FEMININE, forms: ["mínúta", "mínútu", "mínútu", "mínútu", "mínútur", "mínútna", "mínútum", "mínútur"] };
export const SECOND_NOUN: Noun = { gender: Gender.FEMININE, forms: ["sekúnda", "sekúndu", "sekúndu", "sekúndu", "sekúndur", "sekúndna", "sekúndum", "sekúndur"] };
export const WATT: Noun = { gender: Gender.NEUTER, forms: ["vatt", "vatts", "vatti", "vatt", "vött", "vatta", "vöttum", "vött"] };
export const MILLIBAR: Noun = { gender: Gender.NEUTER, forms: ["millibar", "millibars", "millibari", "millibar", "millibör", "millibara", "millibörum", "millibör"] };
export const KILOWATT: Noun = { gender: Gender.NEUTER, forms: ["kílóvatt", "kílóvatts", "kílóvatti", "kílóvatt", "kílóvött", "kílóvatta", "kílóvöttum", "kílóvött"] };
export const MEGAWATT: Noun = { gender: Gender.NEUTER, forms: ["megavatt", "megavatts", "megavatti", "megavatt", "megavött", "megavatta", "megavöttum", "megavött"] };
export const MILLIGRAM: Noun = { gender: Gender.NEUTER, forms: ["milligramm", "milligramms", "milligrammi", "milligramm", "milligrömm", "milligramma", "milligrömmum", "milligrömm"] };
export const KILOWATT_HOUR: Noun = { gender: Gender.FEMININE, forms: ["kílóvattstund", "kílóvattstundar", "kílóvattstund", "kílóvattstund", "kílóvattstundir", "kílóvattstunda", "kílóvattstundum", "kílóvattstundir"] };
export const TEASPOON: Noun = { gender: Gender.FEMININE, forms: ["teskeið", "teskeiðar", "teskeið", "teskeið", "teskeiðar", "teskeiða", "teskeiðum", "teskeiðar"] };
export const TERAWATT_HOUR: Noun = { gender: Gender.FEMININE, forms: ["teravattstund", "teravattstundar", "teravattstund", "teravattstund", "teravattstundir", "teravattstunda", "teravattstundum", "teravattstundir"] };
export const MILLIVOLT: Noun = { gender: Gender.NEUTER, forms: ["millivolt", "millivolts", "millivolti", "millivolt", "millivolt", "millivolta", "millivoltum", "millivolt"] };
export const MICROSIEMENS_PER_CM: Noun = { gender: Gender.NEUTER, forms: ["míkrósíemens á sentímetra", "míkrósíemens á sentímetra", "míkrósíemens á sentímetra", "míkrósíemens á sentímetra", "míkrósíemens á sentímetra", "míkrósíemens á sentímetra", "míkrósíemens á sentímetra", "míkrósíemens á sentímetra"] };
export const NEWTON_METRE: Noun = { gender: Gender.MASCULINE, forms: ["njútonmetri", "njútonmetra", "njútonmetra", "njútonmetra", "njútonmetrar", "njútonmetra", "njútonmetrum", "njútonmetra"] };
export const GIGAWATT_HOUR: Noun = { gender: Gender.FEMININE, forms: ["gígavattstund", "gígavattstundar", "gígavattstund", "gígavattstund", "gígavattstundir", "gígavattstunda", "gígavattstundum", "gígavattstundir"] };
export const ATMOSPHERE: Noun = { gender: Gender.FEMININE, forms: ["loftþyngd", "loftþyngdar", "loftþyngd", "loftþyngd", "loftþyngdir", "loftþyngda", "loftþyngdum", "loftþyngdir"] };
export const YARD: Noun = { gender: Gender.NEUTER, forms: ["yard", "yards", "yardi", "yard", "yard", "yarda", "yördum", "yard"] };
export const KELVIN: Noun = { gender: Gender.NEUTER, forms: ["kelvin", "kelvins", "kelvini", "kelvin", "kelvin", "kelvina", "kelvinum", "kelvin"] };
export const GIGABIT_PER_SECOND: Noun = { gender: Gender.NEUTER, forms: ["gígabit á sekúndu", "gígabits á sekúndu", "gígabiti á sekúndu", "gígabit á sekúndu", "gígabit á sekúndu", "gígabita á sekúndu", "gígabitum á sekúndu", "gígabit á sekúndu"] };
export const PAGE: Noun = { gender: Gender.FEMININE, forms: ["síða", "síðu", "síðu", "síðu", "síður", "síðna", "síðum", "síður"] };
export const QUARTER: Noun = { gender: Gender.MASCULINE, forms: ["fjórðungur", "fjórðungs", "fjórðungi", "fjórðung", "fjórðungar", "fjórðunga", "fjórðungum", "fjórðunga"] };
export const PERCENT: Noun = { gender: Gender.NEUTER, forms: ["prósent", "prósents", "prósenti", "prósent", "prósent", "prósenta", "prósentum", "prósent"] };
export const KRONA: Noun = { gender: Gender.FEMININE, forms: ["króna", "krónu", "krónu", "krónu", "krónur", "króna", "krónum", "krónur"] };
export const EURO: Noun = { gender: Gender.FEMININE, forms: ["evra", "evru", "evru", "evru", "evrur", "evra", "evrum", "evrur"] };
export const DOLLAR: Noun = { gender: Gender.MASCULINE, forms: ["dollari", "dollars", "dollara", "dollara", "dollarar", "dollara", "dollurum", "dollara"] };
export const US_DOLLAR: Noun = { gender: Gender.MASCULINE, forms: ["bandaríkjadalur", "bandaríkjadals", "bandaríkjadal", "bandaríkjadal", "bandaríkjadalir", "bandaríkjadala", "bandaríkjadölum", "bandaríkjadali"] };
export const POUND: Noun = { gender: Gender.NEUTER, forms: ["pund", "punds", "pundi", "pund", "pund", "punda", "pundum", "pund"] };
export const THOUSAND: Noun = { gender: Gender.NEUTER, forms: ["þúsund", "þúsunds", "þúsundi", "þúsund", "þúsund", "þúsunda", "þúsundum", "þúsund"] };
export const MILLION: Noun = { gender: Gender.FEMININE, forms: ["milljón", "milljónar", "milljón", "milljón", "milljónir", "milljóna", "milljónum", "milljónir"] };
export const BILLION: Noun = { gender: Gender.FEMININE, forms: ["billjón", "billjónar", "billjón", "billjón", "billjónir", "billjóna", "billjónum", "billjónir"] };
export const MILLIARD: Noun = { gender: Gender.MASCULINE, forms: ["milljarður", "milljarðs", "milljarði", "milljarð", "milljarðar", "milljarða", "milljörðum", "milljarða"] };

// Nouns which often follow a number, besides the units, currencies and scales: their gender and case decide the
// number's form (tveimur dögum, þrjár vikur)
export const NOUNS: readonly Noun[] = [
  // nouns from is.jsonl: begin
  { gender: Gender.MASCULINE, forms: ["biti", "bita", "bita", "bita", "bitar", "bita", "bitum", "bita"] },
  { gender: Gender.MASCULINE, forms: ["bær", "bæjar", "bæ", "bæ", "bæir", "bæja", "bæjum", "bæi"] },
  { gender: Gender.MASCULINE, forms: ["bíll", "bíls", "bíl", "bíl", "bílar", "bíla", "bílum", "bíla"] },
  { gender: Gender.MASCULINE, forms: ["dagur", "dags", "degi", "dag", "dagar", "daga", "dögum", "daga"] },
  { gender: Gender.MASCULINE, forms: ["dalur", "dals", "dal", "dal", "dalir", "dala", "dölum", "dali"] },
  { gender: Gender.MASCULINE, forms: ["einstaklingur", "einstaklings", "einstaklingi", "einstakling", "einstaklingar", "einstaklinga", "einstaklingum", "einstaklinga"] },
  { gender: Gender.MASCULINE, forms: ["eyrir", "eyris", "eyri", "eyri", "aurar", "aura", "aurum", "aura"] },
  { gender: Gender.MASCULINE, forms: ["farþegi", "farþega", "farþega", "farþega", "farþegar", "farþega", "farþegum", "farþega"] },
  { gender: Gender.MASCULINE, forms: ["fiskur", "fisks", "fiski", "fisk", "fiskar", "fiska", "fiskum", "fiska"] },
  { gender: Gender.MASCULINE, forms: ["fugl", "fugls", "fugli", "fugl", "fuglar", "fugla", "fuglum", "fugla"] },
  { gender: Gender.MASCULINE, forms: ["fulltrúi", "fulltrúa", "fulltrúa", "fulltrúa", "fulltrúar", "fulltrúa", "fulltrúum", "fulltrúa"] },
  { gender: Gender.MASCULINE, forms: ["félagsmaður", "félagsmanns", "félagsmanni", "félagsmann", "félagsmenn", "félagsmanna", "félagsmönnum", "félagsmenn"] },
  { gender: Gender.MASCULINE, forms: ["gestur", "gests", "gesti", "gest", "gestir", "gesta", "gestum", "gesti"] },
  { gender: Gender.MASCULINE, forms: ["hermaður", "hermanns", "hermanni", "hermann", "hermenn", "hermanna", "hermönnum", "hermenn"] },
  { gender: Gender.MASCULINE, forms: ["hluti", "hluta", "hluta", "hluta", "hlutar", "hluta", "hlutum", "hluta"] },
  { gender: Gender.MASCULINE, forms: ["hlutur", "hlutar", "hlut", "hlut", "hlutir", "hluta", "hlutum", "hluti"] },
  { gender: Gender.MASCULINE, forms: ["hreppur", "hrepps", "hrepp", "hrepp", "hreppar", "hreppa", "hreppum", "hreppa"] },
  { gender: Gender.MASCULINE, forms: ["háskólakennari", "háskólakennara", "háskólakennara", "háskólakennara", "háskólakennarar", "háskólakennara", "háskólakennurum", "háskólakennara"] },
  { gender: Gender.MASCULINE, forms: ["karl", "karls", "karli", "karl", "karlar", "karla", "körlum", "karla"] },
  { gender: Gender.MASCULINE, forms: ["kennari", "kennara", "kennara", "kennara", "kennarar", "kennara", "kennurum", "kennara"] },
  { gender: Gender.MASCULINE, forms: ["keppandi", "keppanda", "keppanda", "keppanda", "keppendur", "keppenda", "keppendum", "keppendur"] },
  { gender: Gender.MASCULINE, forms: ["klukkutími", "klukkutíma", "klukkutíma", "klukkutíma", "klukkutímar", "klukkutíma", "klukkutímum", "klukkutíma"] },
  { gender: Gender.MASCULINE, forms: ["landsleikur", "landsleiks", "landsleik", "landsleik", "landsleikir", "landsleikja", "landsleikjum", "landsleiki"] },
  { gender: Gender.MASCULINE, forms: ["lax", "lax", "laxi", "lax", "laxar", "laxa", "löxum", "laxa"] },
  { gender: Gender.MASCULINE, forms: ["leikmaður", "leikmanns", "leikmanni", "leikmann", "leikmenn", "leikmanna", "leikmönnum", "leikmenn"] },
  { gender: Gender.MASCULINE, forms: ["leikur", "leiks", "leik", "leik", "leikir", "leikja", "leikjum", "leiki"] },
  { gender: Gender.MASCULINE, forms: ["listi", "lista", "lista", "lista", "listar", "lista", "listum", "lista"] },
  { gender: Gender.MASCULINE, forms: ["lögreglumaður", "lögreglumanns", "lögreglumanni", "lögreglumann", "lögreglumenn", "lögreglumanna", "lögreglumönnum", "lögreglumenn"] },
  { gender: Gender.MASCULINE, forms: ["maður", "manns", "manni", "mann", "menn", "manna", "mönnum", "menn"] },
  { gender: Gender.MASCULINE, forms: ["meðlimur", "meðlims", "meðlim", "meðlim", "meðlimir", "meðlima", "meðlimum", "meðlimi"] },
  { gender: Gender.MASCULINE, forms: ["miðill", "miðils", "miðli", "miðil", "miðlar", "miðla", "miðlum", "miðla"] },
  { gender: Gender.MASCULINE, forms: ["mánuður", "mánaðar", "mánuði", "mánuð", "mánuðir", "mánaða", "mánuðum", "mánuði"] },
  { gender: Gender.MASCULINE, forms: ["nemandi", "nemanda", "nemanda", "nemanda", "nemendur", "nemenda", "nemendum", "nemendur"] },
  { gender: Gender.MASCULINE, forms: ["punktur", "punkts", "punkti", "punkt", "punktar", "punkta", "punktum", "punkta"] },
  { gender: Gender.MASCULINE, forms: ["ríkisdalur", "ríkisdals", "ríkisdal", "ríkisdal", "ríkisdalir", "ríkisdala", "ríkisdölum", "ríkisdali"] },
  { gender: Gender.MASCULINE, forms: ["rúmmetri", "rúmmetra", "rúmmetra", "rúmmetra", "rúmmetrar", "rúmmetra", "rúmmetrum", "rúmmetra"] },
  { gender: Gender.MASCULINE, forms: ["samningur", "samnings", "samningi", "samning", "samningar", "samninga", "samningum", "samninga"] },
  { gender: Gender.MASCULINE, forms: ["sentimetri", "sentimetra", "sentimetra", "sentimetra", "sentimetrar", "sentimetra", "sentimetrum", "sentimetra"] },
  { gender: Gender.MASCULINE, forms: ["sigur", "sigurs", "sigri", "sigur", "sigrar", "sigra", "sigrum", "sigra"] },
  { gender: Gender.MASCULINE, forms: ["skildingur", "skildings", "skildingi", "skilding", "skildingar", "skildinga", "skildingum", "skildinga"] },
  { gender: Gender.MASCULINE, forms: ["snúningur", "snúnings", "snúningi", "snúning", "snúningar", "snúninga", "snúningum", "snúninga"] },
  { gender: Gender.MASCULINE, forms: ["starfsmaður", "starfsmanns", "starfsmanni", "starfsmann", "starfsmenn", "starfsmanna", "starfsmönnum", "starfsmenn"] },
  { gender: Gender.MASCULINE, forms: ["staður", "staðar", "stað", "stað", "staðir", "staða", "stöðum", "staði"] },
  { gender: Gender.MASCULINE, forms: ["tími", "tíma", "tíma", "tíma", "tímar", "tíma", "tímum", "tíma"] },
  { gender: Gender.MASCULINE, forms: ["vetur", "vetrar", "vetri", "vetur", "vetur", "vetra", "vetrum", "vetur"] },
  { gender: Gender.MASCULINE, forms: ["vinningur", "vinnings", "vinningi", "vinning", "vinningar", "vinninga", "vinningum", "vinninga"] },
  { gender: Gender.MASCULINE, forms: ["áhorfandi", "áhorfanda", "áhorfanda", "áhorfanda", "áhorfendur", "áhorfenda", "áhorfendum", "áhorfendur"] },
  { gender: Gender.MASCULINE, forms: ["íbúi", "íbúa", "íbúa", "íbúa", "íbúar", "íbúa", "íbúum", "íbúa"] },
  { gender: Gender.MASCULINE, forms: ["íslendingur", "íslendings", "íslendingi", "íslending", "íslendingar", "íslendinga", "íslendingum", "íslendinga"] },
  { gender: Gender.MASCULINE, forms: ["ökumaður", "ökumanns", "ökumanni", "ökumann", "ökumenn", "ökumanna", "ökumönnum", "ökumenn"] },
  { gender: Gender.MASCULINE, forms: ["þingmaður", "þingmanns", "þingmanni", "þingmann", "þingmenn", "þingmanna", "þingmönnum", "þingmenn"] },
  { gender: Gender.MASCULINE, forms: ["þáttur", "þáttar", "þætti", "þátt", "þættir", "þátta", "þáttum", "þætti"] },
  { gender: Gender.FEMININE, forms: ["blaðsíða", "blaðsíðu", "blaðsíðu", "blaðsíðu", "blaðsíður", "blaðsíðna", "blaðsíðum", "blaðsíður"] },
  { gender: Gender.FEMININE, forms: ["bygging", "byggingar", "byggingu", "byggingu", "byggingar", "bygginga", "byggingum", "byggingar"] },
  { gender: Gender.FEMININE, forms: ["bók", "bókar", "bók", "bók", "bækur", "bóka", "bókum", "bækur"] },
  { gender: Gender.FEMININE, forms: ["eining", "einingar", "einingu", "einingu", "einingar", "eininga", "einingum", "einingar"] },
  { gender: Gender.FEMININE, forms: ["evrópukeppni", "evrópukeppni", "evrópukeppni", "evrópukeppni", "evrópukeppnir", "evrópukeppna", "evrópukeppnum", "evrópukeppnir"] },
  { gender: Gender.FEMININE, forms: ["ey", "eyjar", "ey", "ey", "eyjar", "eyja", "eyjum", "eyjar"] },
  { gender: Gender.FEMININE, forms: ["ferð", "ferðar", "ferð", "ferð", "ferðir", "ferða", "ferðum", "ferðir"] },
  { gender: Gender.FEMININE, forms: ["flaug", "flaugar", "flaug", "flaug", "flaugar", "flauga", "flaugum", "flaugar"] },
  { gender: Gender.FEMININE, forms: ["flugvél", "flugvélar", "flugvél", "flugvél", "flugvélar", "flugvéla", "flugvélum", "flugvélar"] },
  { gender: Gender.FEMININE, forms: ["grein", "greinar", "grein", "grein", "greinar", "greina", "greinum", "greinar"] },
  { gender: Gender.FEMININE, forms: ["gröf", "grafar", "gröf", "gröf", "grafir", "grafa", "gröfum", "grafir"] },
  { gender: Gender.FEMININE, forms: ["hæð", "hæðar", "hæð", "hæð", "hæðir", "hæða", "hæðum", "hæðir"] },
  { gender: Gender.FEMININE, forms: ["jörð", "jarðar", "jörðu", "jörð", "jarðir", "jarða", "jörðum", "jarðir"] },
  { gender: Gender.FEMININE, forms: ["klukka", "klukku", "klukku", "klukku", "klukkur", "klukkna", "klukkum", "klukkur"] },
  { gender: Gender.FEMININE, forms: ["kona", "konu", "konu", "konu", "konur", "kvenna", "konum", "konur"] },
  { gender: Gender.FEMININE, forms: ["kosning", "kosningar", "kosningu", "kosningu", "kosningar", "kosninga", "kosningum", "kosningar"] },
  { gender: Gender.FEMININE, forms: ["kvikmynd", "kvikmyndar", "kvikmynd", "kvikmynd", "kvikmyndir", "kvikmynda", "kvikmyndum", "kvikmyndir"] },
  { gender: Gender.FEMININE, forms: ["lína", "línu", "línu", "línu", "línur", "lína", "línum", "línur"] },
  { gender: Gender.FEMININE, forms: ["mynd", "myndar", "mynd", "mynd", "myndir", "mynda", "myndum", "myndir"] },
  { gender: Gender.FEMININE, forms: ["míla", "mílu", "mílu", "mílu", "mílur", "mílna", "mílum", "mílur"] },
  { gender: Gender.FEMININE, forms: ["plata", "plötu", "plötu", "plötu", "plötur", "platna", "plötum", "plötur"] },
  { gender: Gender.FEMININE, forms: ["prósenta", "prósentu", "prósentu", "prósentu", "prósentur", "prósentna", "prósentum", "prósentur"] },
  { gender: Gender.FEMININE, forms: ["sjómíla", "sjómílu", "sjómílu", "sjómílu", "sjómílur", "sjómílna", "sjómílum", "sjómílur"] },
  { gender: Gender.FEMININE, forms: ["stoðsending", "stoðsendingar", "stoðsendingu", "stoðsendingu", "stoðsendingar", "stoðsendinga", "stoðsendingum", "stoðsendingar"] },
  { gender: Gender.FEMININE, forms: ["stúlka", "stúlku", "stúlku", "stúlku", "stúlkur", "stúlkna", "stúlkum", "stúlkur"] },
  { gender: Gender.FEMININE, forms: ["sveitarstjórnarkosning", "sveitarstjórnarkosningar", "sveitarstjórnarkosningu", "sveitarstjórnarkosningu", "sveitarstjórnarkosningar", "sveitarstjórnarkosninga", "sveitarstjórnarkosningum", "sveitarstjórnarkosningar"] },
  { gender: Gender.FEMININE, forms: ["sýsla", "sýslu", "sýslu", "sýslu", "sýslur", "sýslna", "sýslum", "sýslur"] },
  { gender: Gender.FEMININE, forms: ["tegund", "tegundar", "tegund", "tegund", "tegundir", "tegunda", "tegundum", "tegundir"] },
  { gender: Gender.FEMININE, forms: ["tomma", "tommu", "tommu", "tommu", "tommur", "tomma", "tommum", "tommur"] },
  { gender: Gender.FEMININE, forms: ["umsókn", "umsóknar", "umsókn", "umsókn", "umsóknir", "umsókna", "umsóknum", "umsóknir"] },
  { gender: Gender.FEMININE, forms: ["verslun", "verslunar", "verslun", "verslun", "verslanir", "verslana", "verslunum", "verslanir"] },
  { gender: Gender.FEMININE, forms: ["vika", "viku", "viku", "viku", "vikur", "vikna", "vikum", "vikur"] },
  { gender: Gender.FEMININE, forms: ["vél", "vélar", "vél", "vél", "vélar", "véla", "vélum", "vélar"] },
  { gender: Gender.FEMININE, forms: ["íbúð", "íbúðar", "íbúð", "íbúð", "íbúðir", "íbúða", "íbúðum", "íbúðir"] },
  { gender: Gender.FEMININE, forms: ["öld", "aldar", "öld", "öld", "aldir", "alda", "öldum", "aldir"] },
  { gender: Gender.NEUTER, forms: ["atkvæði", "atkvæðis", "atkvæði", "atkvæði", "atkvæði", "atkvæða", "atkvæðum", "atkvæði"] },
  { gender: Gender.NEUTER, forms: ["atriði", "atriðis", "atriði", "atriði", "atriði", "atriða", "atriðum", "atriði"] },
  { gender: Gender.NEUTER, forms: ["barn", "barns", "barni", "barn", "börn", "barna", "börnum", "börn"] },
  { gender: Gender.NEUTER, forms: ["bindi", "bindis", "bindi", "bindi", "bindi", "binda", "bindum", "bindi"] },
  { gender: Gender.NEUTER, forms: ["blað", "blaðs", "blaði", "blað", "blöð", "blaða", "blöðum", "blöð"] },
  { gender: Gender.NEUTER, forms: ["dýr", "dýrs", "dýri", "dýr", "dýr", "dýra", "dýrum", "dýr"] },
  { gender: Gender.NEUTER, forms: ["egg", "eggs", "eggi", "egg", "egg", "eggja", "eggjum", "egg"] },
  { gender: Gender.NEUTER, forms: ["eintak", "eintaks", "eintaki", "eintak", "eintök", "eintaka", "eintökum", "eintök"] },
  { gender: Gender.NEUTER, forms: ["fet", "fets", "feti", "fet", "fet", "feta", "fetum", "fet"] },
  { gender: Gender.NEUTER, forms: ["frákast", "frákasts", "frákasti", "frákast", "fráköst", "frákasta", "fráköstum", "fráköst"] },
  { gender: Gender.NEUTER, forms: ["fræ", "fræs", "fræi", "fræ", "fræ", "fræja", "fræjum", "fræ"] },
  { gender: Gender.NEUTER, forms: ["fyrirtæki", "fyrirtækis", "fyrirtæki", "fyrirtæki", "fyrirtæki", "fyrirtækja", "fyrirtækjum", "fyrirtæki"] },
  { gender: Gender.NEUTER, forms: ["herbergi", "herbergis", "herbergi", "herbergi", "herbergi", "herbergja", "herbergjum", "herbergi"] },
  { gender: Gender.NEUTER, forms: ["hestafl", "hestafls", "hestafli", "hestafl", "hestöfl", "hestafla", "hestöflum", "hestöfl"] },
  { gender: Gender.NEUTER, forms: ["hundrað", "hundraðs", "hundraði", "hundrað", "hundruð", "hundraða", "hundruðum", "hundruð"] },
  { gender: Gender.NEUTER, forms: ["hérað", "héraðs", "héraði", "hérað", "héruð", "héraða", "héruðum", "héruð"] },
  { gender: Gender.NEUTER, forms: ["högg", "höggs", "höggi", "högg", "högg", "högga", "höggum", "högg"] },
  { gender: Gender.NEUTER, forms: ["hús", "húss", "húsi", "hús", "hús", "húsa", "húsum", "hús"] },
  { gender: Gender.NEUTER, forms: ["jafntefli", "jafnteflis", "jafntefli", "jafntefli", "jafntefli", "jafntefla", "jafnteflum", "jafntefli"] },
  { gender: Gender.NEUTER, forms: ["lag", "lags", "lagi", "lag", "lög", "laga", "lögum", "lög"] },
  { gender: Gender.NEUTER, forms: ["land", "lands", "landi", "land", "lönd", "landa", "löndum", "lönd"] },
  { gender: Gender.NEUTER, forms: ["lið", "liðs", "liði", "lið", "lið", "liða", "liðum", "lið"] },
  { gender: Gender.NEUTER, forms: ["mark", "marks", "marki", "mark", "mörk", "marka", "mörkum", "mörk"] },
  { gender: Gender.NEUTER, forms: ["morð", "morðs", "morði", "morð", "morð", "morða", "morðum", "morð"] },
  { gender: Gender.NEUTER, forms: ["mál", "máls", "máli", "mál", "mál", "mála", "málum", "mál"] },
  { gender: Gender.NEUTER, forms: ["orð", "orðs", "orði", "orð", "orð", "orða", "orðum", "orð"] },
  { gender: Gender.NEUTER, forms: ["par", "pars", "pari", "par", "pör", "para", "pörum", "pör"] },
  { gender: Gender.NEUTER, forms: ["prósentustig", "prósentustigs", "prósentustigi", "prósentustig", "prósentustig", "prósentustiga", "prósentustigum", "prósentustig"] },
  { gender: Gender.NEUTER, forms: ["ríki", "ríkis", "ríki", "ríki", "ríki", "ríkja", "ríkjum", "ríki"] },
  { gender: Gender.NEUTER, forms: ["skip", "skips", "skipi", "skip", "skip", "skipa", "skipum", "skip"] },
  { gender: Gender.NEUTER, forms: ["skipti", "skiptis", "skipti", "skipti", "skipti", "skipta", "skiptum", "skipti"] },
  { gender: Gender.NEUTER, forms: ["skot", "skots", "skoti", "skot", "skot", "skota", "skotum", "skot"] },
  { gender: Gender.NEUTER, forms: ["sport", "sports", "sporti", "sport", "sport", "sporta", "sportum", "sport"] },
  { gender: Gender.NEUTER, forms: ["starf", "starfs", "starfi", "starf", "störf", "starfa", "störfum", "störf"] },
  { gender: Gender.NEUTER, forms: ["stig", "stigs", "stigi", "stig", "stig", "stiga", "stigum", "stig"] },
  { gender: Gender.NEUTER, forms: ["stykki", "stykkis", "stykki", "stykki", "stykki", "stykkja", "stykkjum", "stykki"] },
  { gender: Gender.NEUTER, forms: ["sveitarfélag", "sveitarfélags", "sveitarfélagi", "sveitarfélag", "sveitarfélög", "sveitarfélaga", "sveitarfélögum", "sveitarfélög"] },
  { gender: Gender.NEUTER, forms: ["svæði", "svæðis", "svæði", "svæði", "svæði", "svæða", "svæðum", "svæði"] },
  { gender: Gender.NEUTER, forms: ["sæti", "sætis", "sæti", "sæti", "sæti", "sæta", "sætum", "sæti"] },
  { gender: Gender.NEUTER, forms: ["tal", "tals", "tali", "tal", "töl", "tala", "tölum", "töl"] },
  { gender: Gender.NEUTER, forms: ["tap", "taps", "tapi", "tap", "töp", "tapa", "töpum", "töp"] },
  { gender: Gender.NEUTER, forms: ["tungumál", "tungumáls", "tungumáli", "tungumál", "tungumál", "tungumála", "tungumálum", "tungumál"] },
  { gender: Gender.NEUTER, forms: ["tákn", "tákns", "tákni", "tákn", "tákn", "tákna", "táknum", "tákn"] },
  { gender: Gender.NEUTER, forms: ["umdæmi", "umdæmis", "umdæmi", "umdæmi", "umdæmi", "umdæma", "umdæmum", "umdæmi"] },
  { gender: Gender.NEUTER, forms: ["verk", "verks", "verki", "verk", "verk", "verka", "verkum", "verk"] },
  { gender: Gender.NEUTER, forms: ["ár", "árs", "ári", "ár", "ár", "ára", "árum", "ár"] },
  { gender: Gender.NEUTER, forms: ["þingsæti", "þingsætis", "þingsæti", "þingsæti", "þingsæti", "þingsæta", "þingsætum", "þingsæti"] },
  { gender: Gender.NEUTER, forms: ["þorp", "þorps", "þorpi", "þorp", "þorp", "þorpa", "þorpum", "þorp"] },
  { gender: Gender.NEUTER, forms: ["þrep", "þreps", "þrepi", "þrep", "þrep", "þrepa", "þrepum", "þrep"] },
  // nouns from is.jsonl: end
  { gender: Gender.MASCULINE, forms: ["áratugur", "áratugar", "áratug", "áratug", "áratugir", "áratuga", "áratugum", "áratugi"] },
  { gender: Gender.MASCULINE, forms: ["kafli", "kafla", "kafla", "kafla", "kaflar", "kafla", "köflum", "kafla"] },
  { gender: Gender.MASCULINE, forms: ["flokkur", "flokks", "flokki", "flokk", "flokkar", "flokka", "flokkum", "flokka"] },
  { gender: Gender.MASCULINE, forms: ["bekkur", "bekkjar", "bekk", "bekk", "bekkir", "bekkja", "bekkjum", "bekki"] },
  { gender: Gender.MASCULINE, forms: ["riðill", "riðils", "riðli", "riðil", "riðlar", "riðla", "riðlum", "riðla"] },
  { gender: Gender.MASCULINE, forms: ["titill", "titils", "titli", "titil", "titlar", "titla", "titlum", "titla"] },
  { gender: Gender.MASCULINE, forms: ["sonur", "sonar", "syni", "son", "synir", "sona", "sonum", "syni"] },
  { gender: Gender.FEMININE, forms: ["dóttir", "dóttur", "dóttur", "dóttur", "dætur", "dætra", "dætrum", "dætur"] },
  { gender: Gender.FEMININE, forms: ["deild", "deildar", "deild", "deild", "deildir", "deilda", "deildum", "deildir"] },
  { gender: Gender.FEMININE, forms: ["þjóð", "þjóðar", "þjóð", "þjóð", "þjóðir", "þjóða", "þjóðum", "þjóðir"] },
  { gender: Gender.FEMININE, forms: ["borg", "borgar", "borg", "borg", "borgir", "borga", "borgum", "borgir"] },
  { gender: Gender.FEMININE, forms: ["umferð", "umferðar", "umferð", "umferð", "umferðir", "umferða", "umferðum", "umferðir"] },
  { gender: Gender.FEMININE, forms: ["útgáfa", "útgáfu", "útgáfu", "útgáfu", "útgáfur", "útgáfna", "útgáfum", "útgáfur"] },
  { gender: Gender.FEMININE, forms: ["eyja", "eyju", "eyju", "eyju", "eyjar", "eyja", "eyjum", "eyjar"] },
  { gender: Gender.FEMININE, forms: ["þáttaröð", "þáttaraðar", "þáttaröð", "þáttaröð", "þáttaraðir", "þáttaraða", "þáttaröðum", "þáttaraðir"] },
  { gender: Gender.FEMININE, forms: ["sería", "seríu", "seríu", "seríu", "seríur", "sería", "seríum", "seríur"] },
  { gender: Gender.NEUTER, forms: ["félag", "félags", "félagi", "félag", "félög", "félaga", "félögum", "félög"] },
  { gender: Gender.NEUTER, forms: ["tímabil", "tímabils", "tímabili", "tímabil", "tímabil", "tímabila", "tímabilum", "tímabil"] },
  { gender: Gender.NEUTER, forms: ["fylki", "fylkis", "fylki", "fylki", "fylki", "fylkja", "fylkjum", "fylki"] },
  { gender: Gender.FEMININE, forms: ["breiðskífa", "breiðskífu", "breiðskífu", "breiðskífu", "breiðskífur", "breiðskífna", "breiðskífum", "breiðskífur"] },
  { gender: Gender.FEMININE, forms: ["stjórn", "stjórnar", "stjórn", "stjórn", "stjórnir", "stjórna", "stjórnum", "stjórnir"] },
  { gender: Gender.FEMININE, forms: ["tilraun", "tilraunar", "tilraun", "tilraun", "tilraunir", "tilrauna", "tilraunum", "tilraunir"] },
  { gender: Gender.FEMININE, forms: ["sending", "sendingar", "sendingu", "sendingu", "sendingar", "sendinga", "sendingum", "sendingar"] },
  { gender: Gender.MASCULINE, forms: ["skipverji", "skipverja", "skipverja", "skipverja", "skipverjar", "skipverja", "skipverjum", "skipverja"] },
  { gender: Gender.MASCULINE, forms: ["sjóliði", "sjóliða", "sjóliða", "sjóliða", "sjóliðar", "sjóliða", "sjóliðum", "sjóliða"] },
  { gender: Gender.MASCULINE, forms: ["leikari", "leikara", "leikara", "leikara", "leikarar", "leikara", "leikurum", "leikara"] },
  { gender: Gender.MASCULINE, forms: ["skóli", "skóla", "skóla", "skóla", "skólar", "skóla", "skólum", "skóla"] },
  { gender: Gender.MASCULINE, forms: ["bátur", "báts", "bát", "bát", "bátar", "báta", "bátum", "báta"] },
  { gender: Gender.MASCULINE, forms: ["háhyrningur", "háhyrnings", "háhyrningi", "háhyrning", "háhyrningar", "háhyrninga", "háhyrningum", "háhyrninga"] },
  { gender: Gender.MASCULINE, forms: ["þátttakandi", "þátttakanda", "þátttakanda", "þátttakanda", "þátttakendur", "þátttakenda", "þátttakendum", "þátttakendur"] },
  { gender: Gender.FEMININE, forms: ["planta", "plöntu", "plöntu", "plöntu", "plöntur", "plantna", "plöntum", "plöntur"] },
  { gender: Gender.MASCULINE, forms: ["hiti", "hita", "hita", "hita", "hitar", "hita", "hitum", "hita"] },
  { gender: Gender.NEUTER, forms: ["líkneski", "líkneskis", "líkneski", "líkneski", "líkneski", "líkneskja", "líkneskjum", "líkneski"] },
  METRE, KILOMETRE, CENTIMETRE, MILLIMETRE, SQUARE_METRE, SQUARE_KILOMETRE, HECTARE, LITRE, KILO, GRAM, TONNE, DEGREE, HOUR, MINUTE, SECOND_NOUN, PERCENT, KRONA, EURO, DOLLAR, POUND, THOUSAND, MILLION, MILLIARD, MILLIGRAM, KILOWATT_HOUR, TEASPOON, PAGE,
];

// Currencies by symbol, code, or abbreviation
// Subjects, after which á is the verb eiga: Ég á 1 hest
export const SUBJECT_PRONOUNS: ReadonlySet<string> = new Set(["ég", "þú", "hann", "hún", "það", "við", "þið", "þeir", "þær", "þau"]);

export const CURRENCIES: Readonly<Record<string, Noun>> = {
  "¢": { gender: Gender.NEUTER, forms: ["sent", "sents", "senti", "sent", "sent", "senta", "sentum", "sent"] },
  "kr.": KRONA, "kr": KRONA, "ISK": KRONA, "€": EURO, "EUR": EURO,
  "$": DOLLAR,  "US$": US_DOLLAR, "USD": DOLLAR, "£": POUND, "GBP": POUND,
};

// Scales, abbreviated (3 millj., 2,5 ma. kr., 500 þús. kr.) or in full, in any form ($30 milljónir)
export const SCALES: Readonly<Record<string, Noun>> = {
  "millj.": MILLION, "ma.": MILLIARD, "þús.": THOUSAND, "þús": THOUSAND, "M": MILLION,
  // Only after a currency: €4m, 4m €
  "m": MILLION, "bn": MILLIARD,
  ...Object.fromEntries(MILLION.forms.map((form) => [form, MILLION])),
  ...Object.fromEntries(MILLIARD.forms.map((form) => [form, MILLIARD])),
};

// °C is said "gráður", without "á Celsíus", as the blind readers say it
export const UNITS: Readonly<Record<string, Noun>> = {
  "mAh": { gender: Gender.FEMININE, forms: ["milliamperstund", "milliamperstundar", "milliamperstund", "milliamperstund", "milliamperstundir", "milliamperstunda", "milliamperstundum", "milliamperstundir"] },
  "x": { gender: Gender.NEUTER, forms: ["sinni", "sinni", "sinni", "sinni", "sinnum", "sinnum", "sinnum", "sinnum"] },
  "s": SECOND_NOUN, "h": HOUR, "min": MINUTE,
  "km": KILOMETRE, "m": METRE, "cm": CENTIMETRE, "sm": CENTIMETRE, "mm": MILLIMETRE,
  "m²": SQUARE_METRE, "m2": SQUARE_METRE, "fm": SQUARE_METRE, "km²": SQUARE_KILOMETRE, "km2": SQUARE_KILOMETRE,
  "ha": HECTARE, "l": LITRE, "ml": MILLILITRE, "kg": KILO, "g": GRAM, "t": TONNE,
  "°C": DEGREE, "° C": DEGREE, "°": DEGREE, "klst.": HOUR, "klst": HOUR, "mín.": MINUTE,
  "sek.": SECOND_NOUN, "mg": MILLIGRAM, "gr": GRAM, "gr.": GRAM, "°c": DEGREE, "° c": DEGREE,
  "kWh": KILOWATT_HOUR, "GWst": GIGAWATT_HOUR, "atm": ATMOSPHERE, "atm.": ATMOSPHERE, "yd": YARD,
  "K": KELVIN, "Gbit/s": GIGABIT_PER_SECOND, "tsk": TEASPOON, "s.": PAGE, "W": WATT, "kW": KILOWATT, "MW": MEGAWATT,
  "kw": KILOWATT, "mín": MINUTE, "mb": MILLIBAR, "℃": DEGREE, "TWh": TERAWATT_HOUR,
  "TWst": TERAWATT_HOUR, "mV": MILLIVOLT, "µS/cm": MICROSIEMENS_PER_CM, "μS/cm": MICROSIEMENS_PER_CM,
  "Nm": NEWTON_METRE,
};

// Prepositions (and articles) before a number, with the case they give it
export const PREPOSITIONS: ReadonlyMap<string, Case> = new Map<string, Case>([
  ["frá", Case.DATIVE],    ["af", Case.DATIVE],      ["úr", Case.DATIVE],       ["hjá", Case.DATIVE],
  ["ásamt", Case.DATIVE],  ["gegn", Case.DATIVE],    ["samkvæmt", Case.DATIVE], ["nálægt", Case.DATIVE],
  ["þeim", Case.DATIVE],   ["til", Case.GENITIVE],   ["án", Case.GENITIVE],     ["meðal", Case.GENITIVE],
  ["vegna", Case.GENITIVE], ["auk", Case.GENITIVE],  ["milli", Case.GENITIVE],  ["innan", Case.GENITIVE],
  ["þess", Case.GENITIVE], ["um", Case.ACCUSATIVE],  ["gegnum", Case.ACCUSATIVE], ["kringum", Case.ACCUSATIVE],
  ["umfram", Case.ACCUSATIVE], ["þann", Case.ACCUSATIVE],
  // Adjectives and pronouns which give the case of a feminine noun after: á miðri 19. öld, nær alla 20. öld
  ["miðri", Case.DATIVE], ["ofanverðri", Case.DATIVE], ["öndverðri", Case.DATIVE], ["allri", Case.DATIVE],
  ["alla", Case.ACCUSATIVE], ["miðja", Case.ACCUSATIVE], ["allrar", Case.GENITIVE], ["miðrar", Case.GENITIVE],
  // Dative or accusative: the noun after decides (see EITHER_CASE), else this case
  ["í", Case.DATIVE],      ["á", Case.DATIVE],       ["með", Case.DATIVE],      ["við", Case.DATIVE],
  ["eftir", Case.ACCUSATIVE], ["fyrir", Case.ACCUSATIVE], ["undir", Case.ACCUSATIVE], ["yfir", Case.ACCUSATIVE],
]);
export const EITHER_CASE: ReadonlySet<string> = new Set([
  "í", "á", "með", "við", "eftir", "fyrir", "undir", "yfir",
]);

// Starts of adjectives of measure, which take a measure in the genitive: tveggja sentímetra langt, tíu metra há
export const MEASURE_WORDS: Keys = [
  "lang", "löng", "há", "breið", "breit", "djúp", "þykk", "víð", "gaml", "gömul", "sver", "mjó",
];

// Forms of vera and verða, after which a measure is nominative: Laukurinn er 2 sm, tveir sentímetrar
export const COPULAS: ReadonlySet<string> = new Set([
  "er", "eru", "var", "voru", "verður", "verða", "varð", "urðu", "sé", "séu", "væri", "væru",
]);

// What may close a measure after er, which is then nominative: er 2 sm, er 3 m (10 fet), er 1.600 m² og
export const CLOSING: ReadonlySet<string> = new Set(["", ",", ".", ";", ")", "(", "og", "en", "eða"]);

// What a measure after er gives with að or á, which also leaves it nominative: er 105,6 m að hæð, verður 15-40 sm á hæð
export const DIMENSIONS: ReadonlySet<string> = new Set([
  "hæð", "stærð", "lengd", "breidd", "dýpt", "þyngd", "þvermál", "flatarmál", "ummál",
]);

// Endings of the definite article, longest first: öldinni, aldarinnar, áratugnum, sætinu
export const ARTICLES: readonly string[] = [
  "innar", "inni", "inum", "inna", "ins", "inn", "ina", "inu", "num", "ið", "in",
];

// Words between two numbers which share the noun after the second: 5 til 10 daga, 12. eða 13. öld
export const LINKS: ReadonlySet<string> = new Set(["til", "og", "eða"]);

export const FRACTIONS: Fractions = {
  "1/2": "hálfur", "1/3": "einn þriðji", "2/3": "tveir þriðju", "1/4": "einn fjórði",
  "3/4": "þrír fjórðu",
};

// Words before a clock time written with a dot: klukkan 14.30
export const TIME_WORDS: ReadonlySet<string> = new Set([
  "klukkan", "kl", "um", "frá", "til", "milli", "og",
]);

// Starts of words of sport, which make a range of goals a score: vann 3-0, 2-2 jafntefli
export const SPORT_WORDS: Keys = [
  "leik", "sigr", "sigur", "vann", "unnu", "tap", "jafntefl", "mark", "mörk", "úrslit", "deild",
  "keppni", "bikar", "knattspyrn", "fótbolt", "handbolt", "körfubolt", "skora", "umferð", "hálfleik",
  "staðan", "viðureign", "meistar", "riðil", "riðl", "leiktíð", "mótherj", "heimalið", "útivell", "lokatöl",
];

// Kristján IX (Kristján níundi), kafli III (þrjú)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "kristján", "friðrik", "hinrik", "karl", "lúðvík", "georg", "játvarður", "vilhjálmur", "jóhannes",
    "píus", "benedikt", "gústaf", "ólafur", "hákon", "eiríkur", "magnús", "pétur", "filippus", "leó",
    "gregoríus", "páll", "loðvík", "napóleón", "ptólemajos", "júlíus", "júlíusi", "ottó", "ottos",
    "klemens", "maximilian", "louis", "leópold", "alfons", "ríkharður", "ríkharði", "róberts",
    "símon", "stefán", "khosraú", "ranavalona", "alfons", "anakletusi", "hróðgeiri", "baldvins", "hinriks", "karls", "friðriks", "kristjáns", "filippusar", "jakob", "alexander", "nikulás", "elísabet", "margrét", "kristín", "viktoría",
    "maría", "kleópatra", "jakobs", "sjapurs", "pippín", "otto", "jan", "engelbert", "vilhjálmi", "alexanders", "jóhannesar",
    "játvarðs", "játvarði", "játvarð", "eiríks", "ólafs", "georgs", "vilhjálms", "lúðvíks", "gústafs", "páls",
    "péturs", "benedikts", "kristjáni", "friðriki", "karli", "hinriki",
  ]),
  before: new Set(["mynd", "myndar", "bækur", "kafli", "kafla", "hluti", "hluta", "bindi", "þáttur", "viðauki", "grein", "sæti", "bls", "síða", "blaðsíða"]),
  after: new Set(),
};
export const FEMININE_NAMES: ReadonlySet<string> = new Set([
  "elísabet", "margrét", "kristín", "viktoría", "katrín", "anna", "jóhanna", "ingibjörg", "ranavalona", "maría",
  "kleópatra", "guðrún", "sigríður", "sigrún", "þórunn", "steinunn", "ragnheiður", "hildur", "valgerður",
]);
// Names whose s belongs to the nominative, not a genitive: Louis II, Alfons 12., Ptólemajos III
export const NOMINATIVE_NAMES: ReadonlySet<string> = new Set([
  "louis", "alfons", "ptólemajos", "ptolemajos", "anakletus",
]);

// Ordinal endings written after the digits: 5ta, 9da
export const ORDINAL_SUFFIXES: Keys = ["ta", "da"];

// Compass letters after a coordinate: 39°29'43N, 31°16'30V
export const COMPASS: Readonly<Record<string, string>> = {
  "N": "norður", "S": "suður", "A": "austur", "V": "vestur", "E": "austur", "W": "vestur",
};

// 1980s, '80s, 90's: a decade
export const DECADE_SUFFIXES: Keys = ["s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

// áratugurinn by Case, as INFLECTED: níunda áratugarins
export const DECADE: readonly string[] = ["áratugurinn", "áratugarins", "áratugnum", "áratuginn"];

// 21-03-2024, 21/3/2024, 21.03.2024: with its year
export const DATE_FORMAT = dateFormat({ separators: "-/.", boundaries: ".,/-", shortYear: false });

// 555 1234, 555-1234: seven digits in two groups
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[3, 3], [4, 4]], separators: "- " }),
];

// What an amount is counted by after a slash: 90 km/klst., níutíu kílómetrar á klukkustund
export const PER: Readonly<Record<string, string>> = {
  "klst.": "á klukkustund", "klst": "á klukkustund", "h": "á klukkustund", "s": "á sekúndu",
  "kg": "á kíló", "ári": "á ári", "m²": "á fermetra", "m2": "á fermetra", "m³": "á rúmmetra",
  "m3": "á rúmmetra",
};

export const NOTATION = notation({
  groupSeparators: ".   ", decimalSeparators: ",.", timeSeparators: ":.", timeSuffixes: [],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, per: PER,
  wholeSeconds: false,
  codeCues: ["númer", "id"],
  durationCues: ["stóð", "lengd"],
  durationPhrases: ["stóð í", "stóð yfir", "lengd er", "lengd var", "lengdin er", "lengdin var"],
  minuteWords: ["mínútur", "mín"],
  versions: new Set(["útgáfa", "útgáfu", "útgáfan", "útgáfuna"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
export const JOINERS: Joiners = {
  point: "punktur", dot: "punktur", range: " til ", by: "sinnum", score: "-", minus: "mínus",
  plus: "plús", fraction: " og ", half: " og hálfur", rating: "af",
};

// (e. gothic metal): the language a word is given in, which the blind readers say "enska"
function afterParenthesis(context: Context): boolean {
  return context.head().at(-1) === "(";
}

// & inside an English name, which the blind readers say "and": Wells Fargo & Co., Gore & Associates, The Adventures of
// Pete & Pete; but Hugo & Luigi, Póstur & sími: og
const ENGLISH_AFTER: ReadonlySet<string> = new Set(["co", "company", "associates", "sons", "inc", "ltd", "me"]);
const ENGLISH_BEFORE: ReadonlySet<string> = new Set(["of", "the"]);
function englishName(context: Context): boolean {
  return ENGLISH_AFTER.has(toLower(context.after())) || ENGLISH_BEFORE.has(context.before(2));
}

// A comparison of a symbol, read with a neuter adjective: x > 5 (x stærra en fimm); after a word, whose gender the
// adjective would need, the sign reads as an adverb: pantanir > 10.000 kr. (pantanir meira en tíu þúsund krónur)
function comparesSymbol(context: Context): boolean {
  const word = context.before();
  return comparesName(context) && !(word.length >= 3 && [...word].every((c) => isLower(c)));
}

export const SYMBOLS: Readings = {
  "§§": ["greinar"],
  "&": [{ words: "and", when: englishName }, "og"],       "€": ["evrur"],     "$": ["dollarar"],  "£": ["pund"],     "+": ["plús"],
  "=": ["jafnt og"], "@": ["hjá"],       "%": ["prósent"],   "°": ["gráður"],   "#": [{ words: "sharp", when: afterNote }, "myllumerki"],
  "²": ["í öðru veldi"], "π": ["pí"],    "×": ["sinnum"], "÷": ["deilt með"],    "½": ["hálfur"],   "§": ["grein"],
  "≥": ["stærra en eða jafnt og"],
  "≤": ["minna en eða jafnt og"],
  "±": ["plús mínus"],
  "+/-": ["plús mínus"],
  "*": [{ words: "sinnum", when: betweenNumbers }],
  // Only before a number: p<0.05, ~€145
  "<": [{ words: "minna en", when: beforeValue }],
  ">": [{ words: "stærra en", when: comparesSymbol }, { words: "meira en", when: beforeValue }],
  "~": [{ words: "um það bil", when: beforeValue }],
  "≈": [{ words: "um það bil", when: beforeValue }],
};

// Days of a month, the word before a month abbreviation in a date: 2. jan. 2003
const DAYS: readonly string[] = Array.from({ length: 31 }, (_, i) => String(i + 1));

// Not right after a number: (sem ma. ...), but 3 ma. kr.
function notAfterNumber(context: Context): boolean {
  const word = context.before();
  return word === "" || !isDigit(word[word.length - 1]);
}

// The name before, or before the parenthesis, or before where it is from: Smári Egilsson, f.; Hrafn Ágúst (f.;
// Birgitta frá Svíþjóð (f.
function nameBefore(context: Context): string {
  const k = context.before() === "" && context.head().at(-1) === "(" ? 2 : 1;
  return context.before(context.before(k + 1) === "frá" ? k + 2 : k);
}

// After a woman's name: Jóhanna Sigurðardóttir (f., Heilög Birgitta (f.
function afterWoman(context: Context): boolean {
  const name = nameBefore(context);
  return name.endsWith("dóttir") || (afterParenthesis(context) && (name.endsWith("a") || FEMININE_NAMES.has(name)));
}

// After a man's name, or any word but a woman's name before a parenthesis: Hrafn Ágúst (f.
function afterMan(context: Context): boolean {
  return nameBefore(context).endsWith("son") || afterParenthesis(context);
}

// The word after is one of these: sl. sumar
function beforeAny(words: readonly string[]): (context: Context) => boolean {
  const set = new Set(words);
  return (context) => set.has(toLower(context.after()));
}

// Before a range of numbers: bls. 237-275, blaðsíður
function beforeRange(context: Context): boolean {
  const tail = context.tail();
  const end = skipSpace(tail, digitsEnd(tail, skipSpace(tail, 0)));
  return (
    beforeNumber(context) &&
    end < tail.length &&
    (tail[end] === "-" || tail[end] === "–") &&
    isDigitAfter(tail, skipSpace(tail, end + 1))
  );
}

export const TERMS: Terms = {
  abbreviations: {
    "vs.": ["gegn"],
    "#": [{ words: "númer", when: beforeNumber }],
    "No.": [{ words: "númer", when: beforeNumber }],
    // Before a number only: nr. 5, bls. 110
    "nr.": [{ words: "númer", when: beforeNumber }],
    "Nr.": [{ words: "númer", when: beforeNumber }],
    "bls.": [
      { words: "blaðsíður", when: beforeRange },
      { words: "blaðsíða", when: beforeNumber },
    ],
    bls: [
      { words: "blaðsíður", when: beforeRange },
      { words: "blaðsíða", when: beforeNumber },
    ],
    Bls: [
      { words: "Blaðsíður", when: beforeRange },
      { words: "Blaðsíða", when: beforeNumber },
    ],
    "e.": [{ words: "enska", when: afterParenthesis }],
    "kl.": [{ words: "klukkan", when: beforeNumber }],
    "kl": [{ words: "klukkan", when: beforeNumber }],
    "kl:": [{ words: "klukkan", when: beforeNumber }],
    "Kl.": [{ words: "klukkan", when: beforeNumber }],
    // After a day or before a year: 2. jan. 2003, des. 1946
    "jan.": [{ words: "janúar", when: afterAny(DAYS) }, { words: "janúar", when: beforeNumber }],
    "febr.": [{ words: "febrúar", when: afterAny(DAYS) }, { words: "febrúar", when: beforeNumber }],
    "feb.": [{ words: "febrúar", when: afterAny(DAYS) }, { words: "febrúar", when: beforeNumber }],
    "mar.": [{ words: "mars", when: afterAny(DAYS) }, { words: "mars", when: beforeNumber }],
    "apr.": [{ words: "apríl", when: afterAny(DAYS) }, { words: "apríl", when: beforeNumber }],
    "jún.": [{ words: "júní", when: afterAny(DAYS) }, { words: "júní", when: beforeNumber }],
    "júl.": [{ words: "júlí", when: afterAny(DAYS) }, { words: "júlí", when: beforeNumber }],
    "ág.": [{ words: "ágúst", when: afterAny(DAYS) }, { words: "ágúst", when: beforeNumber }],
    "ágú.": [{ words: "ágúst", when: afterAny(DAYS) }, { words: "ágúst", when: beforeNumber }],
    "sept.": [{ words: "september", when: afterAny(DAYS) }, { words: "september", when: beforeNumber }],
    "okt.": [{ words: "október", when: afterAny(DAYS) }, { words: "október", when: beforeNumber }],
    "nóv.": [{ words: "nóvember", when: afterAny(DAYS) }, { words: "nóvember", when: beforeNumber }],
    "des.": [{ words: "desember", when: afterAny(DAYS) }, { words: "desember", when: beforeNumber }],
    "des": [{ words: "desember", when: afterAny(DAYS) }],
    // Short genitives after a number: 3ja ára, 4ra liða
    "2ja": ["tveggja"],
    "3ja": ["þriggja"],
    "4ra": ["fjögurra"],
    // ma. is a scale after a number (3 ma. kr.), meðal annars elsewhere
    "ma.": [{ words: "meðal annars", when: notAfterNumber }],
    "gr.": [{ words: "gr.", when: afterDigit }, "grein"], // 500 gr. sykur: grams, for the numbers step
    "St.": [{ words: "Sankti", when: beforeName }],
    "m.kr.": ["milljónir króna"],
    "mkv.": ["mælikvarða"],
    "ísl.": ["íslenska"],
    "þ. e.": ["það er"],
    // Born, after a man's or a woman's name: Smári Egilsson, f. 1960; Jóhanna Sigurðardóttir (f.
    "f.": [
      { words: "fædd", when: afterWoman },
      { words: "fæddur", when: afterMan },
    ],
    // Married, likewise: (g. Önnu)
    "g.": [
      { words: "gift", when: afterWoman },
      { words: "giftur", when: afterMan },
    ],
    "Dr.": [{ words: "doktor", when: beforeName }],
    "dr.": [{ words: "doktor", when: beforeName }],
    "dr. jur.": ["doktor juris"],
    // Last: sl. föstudag, sl. sumar, sl. viku
    "sl.": [
      { words: "síðastliðið", when: beforeAny(["sumar", "ár", "haust", "vor", "kjörtímabil"]) },
      { words: "síðastliðna", when: beforeAny(["viku", "helgi", "nótt", "öld"]) },
      "síðastliðinn",
    ],
    "Inc.": ["Incorporated"],
    // 2,5 milljón krónur: an amount of millions counts crowns in the genitive, tvær komma fimm milljónir króna
    "milljón krónur": ["milljón króna"],
    "gráður C": ["gráður á Celsíus"],
    "gráðum C": ["gráðum á Celsíus"],
    "gráðu C": ["gráðu á Celsíus"],
    "gráða C": ["gráða á Celsíus"],
    // Anywhere
    "t.d.": ["til dæmis"],
    "o.s.frv.": ["og svo framvegis"],
    "þ.e.a.s.": ["það er að segja"],
    "þ.e.": ["það er"],
    "m.a.": ["meðal annars"],
    "u.þ.b.": ["um það bil"],
    "o.fl.": ["og fleira"],
    "ofl.": ["og fleira"],
    "hf.": ["hlutafélag"],
    "ehf.": ["einkahlutafélag"],
    "Rvík": ["Reykjavík"],
    "o.þ.h.": ["og þess háttar"],
    "þ.á m.": ["þar á meðal"],
    "þ.á.m.": ["þar á meðal"],
    "þ.m.t.": ["þar með talið"],
    "a.m.k.": ["að minnsta kosti"],
    "m.a.s.": ["meira að segja"],
    "e.t.v.": ["ef til vill"],
    "s.s.": ["svo sem"],
    "sbr.": ["samanber"],
    "skv.": ["samkvæmt"],
    "f.Kr.": ["fyrir Krist"],
    "e.Kr.": ["eftir Krist"],
    "ca.": ["um það bil"],
    "f. Kr.": ["fyrir Krist"],
    "e. Kr.": ["eftir Krist"],
    // (útg.): the editor, after a name; útg. 1978: the edition
    "útg.": [{ words: "útgefandi", when: afterParenthesis }, "útgáfa"],
    // í 13. tbl.: in the dative after í
    "tbl.": [{ words: "tölublaði", when: (context: Context) => context.before(2) === "í" }, "tölublað"],
    "kvk": ["kvenna"],
    "Sr.": [{ words: "Séra", when: beforeName }],
  },
  web: { dot: "punktur", at: "hjá", slash: "skástrik", hyphen: "bandstrik", underscore: "undirstrik", backslash: "öfugt skástrik", colon: "tvípunktur", tilde: "tilda", www: "www",
    digits: ["núll", "eitt", "tvö", "þrjú", "fjögur", "fimm", "sex", "sjö", "átta", "níu"],
  },
  closing: new Set(["o.s.frv.", "o.fl.", "ofl.", "o.þ.h.", "f.Kr.", "e.Kr.", "f. Kr.", "e. Kr.", "hf.", "ehf."]),
};
