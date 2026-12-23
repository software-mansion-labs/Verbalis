import { dateFormat, keysOf, notation, phoneFormat, suffixFormat, type Fractions, type RomanCues } from "../../numbers/formats.ts";
import { addWeekdays, type Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import { afterAny, afterDegrees, afterOrdinal, afterPlural, beforeName, besideOther, beforeNumber, beforeValue, betweenNumbers, type Readings, afterNote } from "../../text/readings.ts";
import type { Keys } from "../../text/scan.ts";
import { startsWith, toLower } from "../../text/strings.ts";
import { Prime, type Forms, type Joiners } from "../grammar.ts";

// Brazilian forms: dezesseis, bilhão
export const ONES = [
  "zero",  "um",   "dois",  "três",  "quatro",  "cinco",  "seis",      "sete",      "oito",    "nove",
  "dez",   "onze", "doze",  "treze", "catorze", "quinze", "dezesseis", "dezessete", "dezoito", "dezenove",
] as const;

export const TENS = [
  "", "", "vinte", "trinta", "quarenta", "cinquenta", "sessenta", "setenta", "oitenta", "noventa",
] as const;

export const HUNDREDS = [
  "",           "cento",      "duzentos",   "trezentos",  "quatrocentos",
  "quinhentos", "seiscentos", "setecentos", "oitocentos", "novecentos",
] as const;

// Ordinal stems, completed by -o or -a: vigésima primeira
export const ORDINAL_ONES = [
  "", "primeir", "segund", "terceir", "quart", "quint", "sext", "sétim", "oitav", "non",
] as const;
export const ORDINAL_TENS = [
  "",             "décim",     "vigésim",     "trigésim",  "quadragésim",
  "quinquagésim", "sexagésim", "septuagésim", "octogésim", "nonagésim",
] as const;
export const ORDINAL_HUNDREDS = [
  "",             "centésim",    "ducentésim",     "trecentésim",   "quadringentésim",
  "quingentésim", "sexcentésim", "septingentésim", "octingentésim", "noningentésim",
] as const;

export const MONTHS: readonly string[] = [
  "janeiro", "fevereiro", "março",    "abril",   "maio",     "junho",
  "julho",   "agosto",    "setembro", "outubro", "novembro", "dezembro",
];

export const CURRENCIES: Readonly<Record<string, Forms>> = {
  // Millions and billions written with the currency: 3,5 M€
  "M€": { one: "milhão de euros", many: "milhões de euros" }, "M$": { one: "milhão de dólares", many: "milhões de dólares" },
  "Md€": { one: "bilhão de euros", many: "bilhões de euros" },
  "¢": { one: "centavo", many: "centavos" },
  "R$": { one: "real", many: "reais" }, "US$": { one: "dólar", many: "dólares" }, "$": { one: "dólar", many: "dólares" },
  "€": { one: "euro", many: "euros" },  "£": { one: "libra", many: "libras" }, EUR: { one: "euro", many: "euros" },
  USD: { one: "dólar americano", many: "dólares americanos" }, GBP: { one: "libra", many: "libras" }, PLN: { one: "zloty", many: "zlotys" },
  CHF: { one: "franco suíço", many: "francos suíços" }, CZK: { one: "coroa checa", many: "coroas checas" },
  // A currency written as a word after a number, read as a decimal: 66,23 euros
  euros: { one: "euro", many: "euros" },
};

// Full words are kept as written; abbreviations take the singular below 2
export const SCALES: Readonly<Record<string, Forms>> = {
  "mil": { one: "mil", many: "mil" },             "k": { one: "mil", many: "mil" },          "K": { one: "mil", many: "mil" },
  "milhão": { one: "milhão", many: "milhão" },    "milhões": { one: "milhões", many: "milhões" },
  "bilhão": { one: "bilhão", many: "bilhão" },    "bilhões": { one: "bilhões", many: "bilhões" },
  "trilhão": { one: "trilhão", many: "trilhão" }, "trilhões": { one: "trilhões", many: "trilhões" },
  "mi": { one: "milhão", many: "milhões" },       "bi": { one: "bilhão", many: "bilhões" },
  "tri": { one: "trilhão", many: "trilhões" },
};

export const UNITS: Readonly<Record<string, Forms>> = {
  "mAh": { one: "miliampere-hora", many: "miliamperes-hora" },
  "x": { one: "vez", many: "vezes" },
  "″": { one: "polegada", many: "polegadas" },
  "km":   { one: "quilômetro", many: "quilômetros" },        "m":    { one: "metro", many: "metros" },
  "cm":   { one: "centímetro", many: "centímetros" },        "mm":   { one: "milímetro", many: "milímetros" },
  "nm":   { one: "nanômetro", many: "nanômetros" },          "m²":   { one: "metro quadrado", many: "metros quadrados" },
  "km²":  { one: "quilômetro quadrado", many: "quilômetros quadrados" }, "m³": { one: "metro cúbico", many: "metros cúbicos" },
  "ha":   { one: "hectare", many: "hectares" },              "kg":   { one: "quilo", many: "quilos" },
  "g":    { one: "grama", many: "gramas" },                  "mg":   { one: "miligrama", many: "miligramas" },
  "t":    { one: "tonelada", many: "toneladas" },            "l":    { one: "litro", many: "litros" },
  "L":    { one: "litro", many: "litros" },                  "ml":   { one: "mililitro", many: "mililitros" },
  "mL":   { one: "mililitro", many: "mililitros" },          "TB":   { one: "terabyte", many: "terabytes" },
  "GB":   { one: "gigabyte", many: "gigabytes" },            "MB":   { one: "megabyte", many: "megabytes" },
  "KB":   { one: "kilobyte", many: "kilobytes" },            "Hz":   { one: "hertz", many: "hertz" },
  "kHz":  { one: "quilohertz", many: "quilohertz" },         "MHz":  { one: "megahertz", many: "megahertz" },
  "GHz":  { one: "gigahertz", many: "gigahertz" },           "W":    { one: "watt", many: "watts" },
  "kW":   { one: "quilowatt", many: "quilowatts" },          "kWh":  { one: "quilowatt-hora", many: "quilowatts-hora" },
  "V":    { one: "volt", many: "volts" },                    "km/h": { one: "quilômetro por hora", many: "quilômetros por hora" },
  "mph":  { one: "milha por hora", many: "milhas por hora" }, "°C":  { one: "grau Celsius", many: "graus Celsius" }, "°F": { one: "grau Fahrenheit", many: "graus Fahrenheit" },
  "°":    { one: "grau", many: "graus" },                    "min":  { one: "minuto", many: "minutos" },
  "s":    { one: "segundo", many: "segundos" },              "mmol": { one: "milimole", many: "milimoles" },
  "Kb":   { one: "quilobyte", many: "quilobytes" },          "ton":  { one: "tonelada", many: "toneladas" },
  "kgs":  { one: "quilo", many: "quilos" },                  "Km":   { one: "quilômetro", many: "quilômetros" },
  "cv":   { one: "cavalo", many: "cavalos" },
};

export const FRACTIONS: Fractions = {
  "1/2": "meio", "1/3": "um terço", "2/3": "dois terços", "1/4": "um quarto", "3/4": "três quartos",
};

// Words after a fraction which mark it as one: 1/3 da
export const FRACTION_WORDS: ReadonlySet<string> = new Set(["de", "do", "da", "dos", "das"]);

// Words before a day and a month without a year which make them a date: dia 15/9, quinta-feira (16/3)
export const DATE_WORDS: ReadonlySet<string> = new Set([
  "dia", "dias", "em", "até", "desde", "hoje", "ontem", "amanhã", "data", "sábado", "domingo",
]);

// Words before a zero-padded day, which reads without its zero: dia 05 (cinco)
export const DAY_WORDS: ReadonlySet<string> = new Set(["dia", "dias"]);

// Words before a dotted number which make it a reference, whose dot reads "ponto": Figura 3.18, Marcos 16.15
export const REFERENCE_WORDS: ReadonlySet<string> = new Set([
  "figura", "fig", "tabela", "quadro", "gráfico", "capítulo", "cap", "seção", "secção", "cláusula", "parágrafo",
  "artigo", "art", "item", "cf", "versão", "mateus", "mt", "marcos", "mc", "lucas", "lc", "joão", "jo",
  "génesis", "gênesis", "gn", "êxodo", "ex", "salmo", "salmos", "sl", "romanos", "rm", "atos", "at",
  "isaías", "is", "apocalipse", "ap",
]);

// Words before a number and a year after a slash, which is not a fraction: Lei 15/98, nº 913/2010
export const LAW_WORDS: ReadonlySet<string> = new Set([
  "lei", "decreto", "decreto-lei", "portaria", "processo", "proc", "resolução", "despacho", "emenda",
  "parecer", "acórdão", "número", "nº", "n.º",
]);

// Scale words which take "de" before a currency: um milhão de reais, but dez mil reais
export const SCALE_WORDS = ["milhão", "milhões", "bilhão", "bilhões", "trilhão", "trilhões"] as const;

// Words of a text about time, which make its 2'14" minutes and seconds, and a lone 25″ seconds
export const PRIME_CUES: ReadonlySet<string> = new Set([
  "tempo", "corrida", "prova", "cronómetro", "cronômetro", "recorde", "vantagem", "etapa", "classificação",
  "maratona", "minutos", "segundos", "pódio", "vídeo", "filme", "duração", "correu", "correr", "marca",
]);

// Words around a lone 10' which make it minutes: aos 6′ do segundo tempo
export const MINUTE_CUES: ReadonlySet<string> = new Set(["tempo"]);

// The tenths to thousandths of a second of a time written with prime marks
export const SECOND_FRACTIONS: readonly Forms[] = [
  { one: "décimo", many: "décimos" }, { one: "centésimo", many: "centésimos" }, { one: "milésimo", many: "milésimos" },
];

// Words around a 5'5" which make it feet and inches: ele mede 5'5"
export const HEIGHT_CUES: ReadonlySet<string> = new Set(["mede", "altura", "alto", "alta"]);

// A time or a height written with prime marks
export const PRIME_UNITS: Readonly<Record<Prime, Forms>> = {
  [Prime.HOUR]: { one: "hora", many: "horas" }, [Prime.MINUTE]: { one: "minuto", many: "minutos" }, [Prime.SECOND]: { one: "segundo", many: "segundos" },
  [Prime.FOOT]: { one: "pé", many: "pés" },     [Prime.INCH]: UNITS["″"],
};

// Words before an hour, which make it feminine: às duas, das dez
export const HOUR_WORDS: ReadonlySet<string> = new Set(["às", "à", "as", "das", "pelas"]);

// Parts of the day after "da": duas da tarde
export const DAY_PARTS: ReadonlySet<string> = new Set(["manhã", "tarde", "noite", "madrugada"]);

// Legal headings, after which an ordinal from 10 on reads as a cardinal: artigo 80º, artigo oitenta
export const HEADINGS: ReadonlySet<string> = new Set(["artigo", "art", "parágrafo", "capítulo", "inciso"]);

// Nouns in -a are feminine unless listed below; other feminine nouns are listed or end like one
export const MASCULINE_IN_A: ReadonlySet<string> = new Set([
  "dia", "mapa", "problema", "sistema", "programa", "tema", "idioma", "clima", "planeta", "poema",
  "cometa", "drama", "esquema", "sofá", "diagrama", "teorema", "telefonema", "cinema", "prisma",
  "pijama", "aroma", "dilema", "fantasma", "panorama", "enigma", "dogma", "carisma", "atleta", "guia",
  "pila", "grama", "quilograma", "miligrama", "micrograma", "motorista", "regista", "jornalista", "turista",
  "artista", "ciclista", "especialista", "analista", "economista",
]);
export const FEMININE_NOUNS: ReadonlySet<string> = new Set([
  "vez", "mão", "foto", "moto", "mulher", "flor", "noite", "tarde", "parte", "gente", "lei", "luz",
  "voz", "paz", "rede", "sede", "fase", "base", "frase", "classe", "chave", "fonte", "mente", "morte",
  "sorte", "ponte", "árvore", "nuvem", "ordem", "série", "espécie", "superfície", "cor", "dor", "mãe",
  "pele", "neve", "febre", "carne", "torre", "hora", "semana", "polegada", "lição", "colher",
]);
export const FEMININE_ENDINGS = ["a", "ã", "ção", "são", "dade", "tude", "gem", "ise", "ite", "ez"] as const;

// Whether a noun is feminine, by the lists above and its ending
export function feminine(noun: string): boolean {
  const word = toLower(noun);
  let singular = word;
  if (word.endsWith("ões") || word.endsWith("ães")) {
    singular = `${word.slice(0, -3)}ão`;
  } else if (word.endsWith("res") || word.endsWith("zes") || word.endsWith("les")) {
    singular = word.slice(0, -2);
  } else if (word.endsWith("s")) {
    singular = singular.slice(0, -1);
  }

  if (MASCULINE_IN_A.has(singular) || MASCULINE_IN_A.has(word)) {
    return false;
  }
  const feminineEnding = FEMININE_ENDINGS.some((e) => singular.endsWith(e));
  return FEMININE_NOUNS.has(singular) || FEMININE_NOUNS.has(word) || feminineEnding;
}

// Words before a year, which agrees with no noun after it: em 2020 havia
export const YEAR_WORDS: ReadonlySet<string> = new Set(["em", "de", "desde", "até", "ano"]);

// Words after a number which are not the noun it counts
export const STOP_WORDS: ReadonlySet<string> = new Set([
  "de", "do", "da", "dos", "das", "em", "no", "na", "nos", "nas", "com", "por", "para", "sem", "que",
  "e", "ou", "a", "o", "os", "as", "um", "uma", "uns", "umas", "é", "são", "era", "foi", "mais",
  "menos", "até", "desde", "entre", "sobre", "contra", "após", "cada", "todo", "toda", "todos", "todas",
  "este", "esta", "estes", "estas", "esse", "essa", "esses", "essas", "isso", "isto", "já", "agora",
  "quando", "onde", "muito", "também", "se", "lhe", "me", "te", "ao", "à", "aos", "às", "pelo",
  "pela", "pelos", "pelas", "não", "sim", "meu", "minha", "seu", "sua",
  "nada", "ainda", "apenas", "embora", "fora", "cerca",
]);

// D. João Iº: an ordinal marker on a Roman numeral
export const ROMAN_MARKERS: Keys = ["º", "ª", "°"];

// D. Pedro II (segundo), Bento XVI (dezesseis), século XXI (vinte e um), capítulo IV (quatro), a II Guerra (Segunda)
export const ROMAN_CUES: RomanCues = {
  names: new Set([
    "pedro", "joão", "paulo", "bento", "leão", "pio", "manuel", "afonso", "sebastião", "josé", "luís", "carlos",
    "filipe", "henrique", "dinis", "maria", "isabel", "jorge", "guilherme", "gregório", "clemente", "napoleão",
    "fernando", "duarte", "sancho", "eduardo", "elizabeth", "beatriz", "leonor", "teresa", "emanuel", "emmanuel",
  ]),
  before: new Set([
    "capítulo", "tomo", "livro", "ato", "título", "parte", "volume", "temporada", "fase", "século", "séculos",
    "vaticano", "cena", "episódio", "nível", "tipo", "classe",
  ]),
  after: new Set([
    "guerra", "congresso", "encontro", "festival", "edição", "bienal", "feira", "cimeira", "conferência", "jornada",
    "jornadas", "seminário", "simpósio", "fórum", "campeonato", "república", "olimpíada", "assembleia",
    "aniversário", "centenário", "reunião", "plano", "prémio", "prêmio", "torneio", "semana", "mostra", "corrida",
    "marcha", "salão", "colóquio", "sessão",
  ]),
};

// Names with a regnal number, and nouns after a numeral, which are feminine: D. Maria II (segunda), a II Guerra
export const FEMININE_NAMES: ReadonlySet<string> = new Set([
  "maria", "isabel", "elizabeth", "beatriz", "leonor", "teresa",
]);


export const FEMININE_ROMAN_NOUNS: ReadonlySet<string> = new Set([
  "guerra", "edição", "bienal", "feira", "cimeira", "conferência", "jornada", "jornadas", "república", "olimpíada",
  "assembleia", "reunião", "semana", "mostra", "corrida", "marcha", "sessão",
]);

// --- Notation: how numbers are written ---
// What an amount is counted by after a slash (por): 12 €/kg, doze euros por quilo
export const PER: Readonly<Record<string, string>> = {
  h: "por hora", hora: "por hora", min: "por minuto", minuto: "por minuto", s: "por segundo", dia: "por dia",
  semana: "por semana", "mês": "por mês", ano: "por ano", kg: "por quilo", g: "por grama", t: "por tonelada",
  ton: "por tonelada", l: "por litro", L: "por litro", ml: "por mililitro", mL: "por mililitro", km: "por quilômetro",
  m: "por metro", "m²": "por metro quadrado", m2: "por metro quadrado", "m³": "por metro cúbico",
  m3: "por metro cúbico", ha: "por hectare", kWh: "por quilowatt-hora", MWh: "por megawatt-hora",
  unidade: "por unidade",
};

export const NOTATION = notation({
  groupSeparators: ". \u00a0\u202f", decimalSeparators: ",.", timeSeparators: ":hH.", timeSuffixes: ["h", "hs"],
  currencies: keysOf(CURRENCIES), scales: keysOf(SCALES), units: keysOf(UNITS), fractions: true, shortSeasons: true, per: PER,
  codeCues: ["número", "caso", "fatura", "pagamento", "referência", "protocolo", "id"],
  durationCues: ["dur"],
  durationPhrases: ["duração de", "duração é", "duração foi", "durou apenas", "durou só"],
  minuteWords: ["minutos", "min"],
  versions: new Set(["versão"]),
});

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2
export const JOINERS: Joiners = {
  point: "ponto", dot: "ponto", range: " a ", by: "por", score: " a ", minus: "menos", plus: "mais",
  fraction: " e ", rating: "de",
  between: new Map([["entre", " e "]]),
};

// Starts of words of sport, which make a falling or tied range a score: venceu 5-2, empate 1-1 (cinco a dois)
export const SPORT_WORDS: Keys = [
  "jogo", "gol", "placar", "venceu", "vencer", "venceram", "vitória", "derrot", "empat", "partida",
  "campeonato", "rodada", "jornada", "futebol", "triunf", "pontos",
];

// Starts of words of sets, which make a slashed pair a score: parciais de 3/6, 6/2 e 7/6 (três a seis)
export const SET_WORDS: Keys = ["parcia", "sets"];

// 24/03/2022, 07-11-2018
export const DATE_FORMAT = dateFormat({ separators: "/-", boundaries: ".,/-", yearRequired: false, months: MONTHS });

// 15.03.2024: with dots, only with a full year
export const DOT_DATE_FORMAT = dateFormat({ separators: ".", boundaries: ".,/-", shortYear: false, months: MONTHS });

// (11) 98765-4321, 0800 644 6543, 0800-123456, 3456-7890, 213 456 789 (after a word of PHONE_WORDS): the longest first
export const PHONE_FORMATS = [
  phoneFormat({ groups: [[2, 2], [4, 5], [4, 4]], separators: " -", parenthesized: true, closing: "-" }),
  phoneFormat({ groups: [[4, 4], [3, 3], [3, 4]], separators: " -", leadingZero: true, boundaries: ".,-", closing: "-" }),
  phoneFormat({ groups: [[2, 2], [4, 5], [4, 4]], separators: " -", boundaries: ".,-", closing: "-" }),
  phoneFormat({ groups: [[4, 5], [4, 7]], separators: "-", boundaries: ".,-", closing: "-" }),
  phoneFormat({ groups: [[3, 3], [3, 3], [3, 3]], separators: " ", boundaries: ".,-", closing: "-" }),
  phoneFormat({ groups: [[3, 3], [4, 4]], separators: "-", boundaries: ".,-", closing: "-" }),
];

// Words before a phone number written with spaces, which else reads as numbers: ligue para 213 456 789
export const PHONE_WORDS: ReadonlySet<string> = new Set([
  "para", "telefone", "tel", "ligue", "contato", "contacto", "número", "whatsapp", "fax",
]);

// 1º, 2 ª, 3°, 24.º: a sign, possibly after a space; 3° is an ordinal only by its words
export const ORDINAL_SIGNS: Keys = ["º", "ª", "°", ".º", ".ª", ".°"];

// Articles before 2° which make it an ordinal (o 2° lugar, Art. 2°), not degrees (a 30°), and the feminine ones (na 5°)
export const ORDINAL_ARTICLES: ReadonlySet<string> = new Set([
  "o", "do", "no", "ao", "pelo", "à", "da", "na",
  "pela", "seu", "sua", "este", "esta", "nosso", "nossa", "artigo", "art",
]);
export const FEMININE_ORDINAL_ARTICLES: ReadonlySet<string> = new Set([
  "à", "da", "na", "pela", "sua", "esta", "nossa",
]);
// Nouns after 2° which make it an ordinal: 2° lugar, 1° andar
export const ORDINAL_NOUNS: ReadonlySet<string> = new Set([
  "lugar", "posto", "andar", "aniversário", "edição", "festival", "congresso", "concurso",
  "encontro", "jornada", "ano", "semestre", "trimestre", "bimestre", "nível", "torneio",
  "campeonato", "capítulo", "lote", "prêmio", "prémio", "etapa", "volta", "rodada",
  "secção", "seção", "distrito", "batalhão", "regimento", "grau", "dia", "semana",
  "período", "ciclo", "turno", "tempo", "round", "colocado", "colocada", "classificado",
  "classificada", "ofício", "cartório", "juizado", "vara", "mandato", "sessão", "salão",
  "simpósio", "seminário", "fórum", "certame", "convenção", "cúpula", "sargento", "tenente",
]);

// anos 90s, década de 80s, '80s, 1980s; but 30s alone is thirty seconds
export const DECADE_SUFFIXES: Keys = ["s"];
export const DECADE_FORMAT = suffixFormat({ apostrophes: true, boundaries: ".,-" });

export const ORDINAL_SIGN_FORMAT = suffixFormat({
  space: true,
  wordEnd: false,
});

export const SYMBOLS: Readings = {
  // millones de US$: the dollar a number doesn't read
  "US$": ["dólares"],
  "§§": ["parágrafos"],
  "&": ["e"],         "+": ["mais"],    "=": ["igual a"],     "@": ["arroba"],   "%": ["por cento"],
  "°": ["graus"],     "#": [{ words: "sharp", when: afterNote }, "hashtag"], "²": ["ao quadrado"], "³": ["ao cubo"],  "π": ["pi"],
  "×": ["vezes"], "÷": ["dividido por"],     "€": ["euros"],   "$": ["dólares"], "£": ["libras"],   "§": ["parágrafo"],
  "±": ["mais ou menos"], "+/-": ["mais ou menos"], "‰": ["por mil"],
  // Only before a number: p<0.05, ~$145, but <i>, ->, Año~
  "<": [{ words: "menor que", when: beforeValue }],
  ">": [{ words: "maior que", when: beforeValue }],
  "≤": [{ words: "menor ou igual a", when: beforeValue }],
  "≥": [{ words: "maior ou igual a", when: beforeValue }],
  "~": [{ words: "cerca de", when: beforeValue }],
  "≈": [{ words: "cerca de", when: beforeValue }],
};

// The weekdays, by their abbreviations, as a range names them: de segunda a sexta
const WEEKDAY_ABBREVIATIONS: ReadonlyArray<readonly [string, string]> = [
  ["seg", "segunda"], ["ter", "terça"], ["qua", "quarta"], ["qui", "quinta"], ["sex", "sexta"],
  ["sáb", "sábado"], ["dom", "domingo"],
];

// A weekday after até, na, or desde, before a day, or beside another: até sex., na seg. 5 de maio, seg.-sex. e sáb.
const afterWeekdayWord = afterAny(["até", "na", "desde"]);
const besideWeekday = besideOther(WEEKDAY_ABBREVIATIONS);
function weekday(context: Context): boolean {
  return afterWeekdayWord(context) || beforeNumber(context) || besideWeekday(context);
}

// After a feminine article, alone or joined to a preposition: a Prof. Silva, na R. Augusta
const afterFeminineArticle = afterAny(["a", "à", "da", "na", "pela", "uma", "numa", "duma"]);

// After a feminine noun: a carga máx.
function afterFeminine(context: Context): boolean {
  return feminine(context.before());
}

const TERMS_BASE: Terms = {
  abbreviations: {
    // A compass point after degrees: 35° N
    N: [{ words: "norte", when: afterDegrees }],
    S: [{ words: "sul", when: afterDegrees }],
    L: [{ words: "leste", when: afterDegrees }],
    E: [{ words: "leste", when: afterDegrees }],
    O: [{ words: "oeste", when: afterDegrees }],
    W: [{ words: "oeste", when: afterDegrees }],
    "vs.": [{ words: "versus", when: beforeName }, { words: "versus", when: beforeNumber }], // but a title cut after it: "Batman vs.
    "#": [{ words: "número", when: beforeNumber }],
    "No.": [{ words: "número", when: beforeNumber }],
    // nº 5, nº A12, o nº de ref.
    nº: ["número"],
    Nº: ["número"],
    "n.º": ["número"],
    "N.º": ["número"],
    "n°": ["número"],
    "N°": ["número"],
    "n.°": ["número"],
    "N.°": ["número"],
    "núm.": [{ words: "número", when: beforeNumber }],
    "art.": [{ words: "artigo", when: beforeNumber }],
    "Art.": [{ words: "artigo", when: beforeNumber }],
    "pág.": [{ words: "página", when: beforeNumber }],
    "§": [{ words: "parágrafo", when: beforeNumber }],
    "§§": [{ words: "parágrafos", when: beforeNumber }],
    "ext.": [{ words: "extensão", when: beforeNumber }],
    "Nº.": [{ words: "número", when: beforeNumber }],
    art: [{ words: "artigo", when: beforeNumber }],
    "cap.": [{ words: "capítulo", when: beforeNumber }],
    km: [{ words: "quilômetro", when: (c) => beforeNumber(c) && !betweenNumbers(c) }],
    KM: [{ words: "quilômetro", when: (c) => beforeNumber(c) && !betweenNumbers(c) }],
    "Av.": [{ words: "Avenida", when: beforeName }, { words: "Avenida", when: beforeNumber }],
    "av.": [{ words: "avenida", when: beforeName }],
    // Anywhere
    "cfr.": ["conforme"],
    "Telef.": ["telefone"],
    "Tel.": ["telefone"],
    "p.": [{ words: "página", when: beforeNumber }],
    "pp.": [{ words: "páginas", when: beforeNumber }],
    "Dr.": [{ words: "Doutor", when: beforeName }],
    "Sr.": [
      { words: "senhor", when: beforeName },
      { words: "senhor", when: (c) => startsWith(c.tail(), 0, " e ") },
    ],
    "Sra.": [{ words: "senhora", when: beforeName }],
    Tlm: ["telemóvel"],
    "Arq.": ["arquiteto"],
    "aprox.": ["aproximadamente"],
    "depto.": ["departamento"],
    "dpto.": ["departamento"],
    "i.e.": ["isto é"],
    "i. e.": ["isto é"],
    "Sgt.": ["sargento"],
    "Sgto.": ["sargento"],
    "Cel.": [{ words: "coronel", when: beforeName }],
    "Cmte.": ["comandante"],
    "ref.": ["referência"],
    "Ref.": ["referência"],
    "máx.": [{ words: "máxima", when: afterFeminine }, "máximo"],
    "mín.": [{ words: "mínima", when: afterFeminine }, "mínimo"],
    "col. (chá)": [{ words: "colheres de chá", when: afterPlural }, "colher de chá"],
    "col. (sopa)": [{ words: "colheres de sopa", when: afterPlural }, "colher de sopa"],
    // Before a name: Prof. Nguyen, a Prof. Silva, Sto. Amaro, na R. Augusta (but João R. Silva), Mte. Everest
    "Prof.": [
      { words: "Professora", when: (c: Context) => beforeName(c) && afterFeminineArticle(c) },
      { words: "Professor", when: beforeName },
    ],
    "Profa.": [{ words: "Professora", when: beforeName }],
    "Sto.": [{ words: "Santo", when: beforeName }],
    "R.": [{ words: "Rua", when: (c: Context) => beforeName(c) && afterFeminineArticle(c) }],
    "Sta.": [{ words: "Santa", when: beforeName }],
    "Mte.": [{ words: "Monte", when: beforeName }],
    // Before a number: vol. 2, fig. 3; after an ordinal: 3º and.
    "vol.": [{ words: "volume", when: beforeNumber }],
    "Vol.": [{ words: "volume", when: beforeNumber }],
    "fig.": [{ words: "figura", when: beforeNumber }],
    "Fig.": [{ words: "figura", when: beforeNumber }],
    "and.": [{ words: "andar", when: afterOrdinal }],
    "seg.": [{ words: "segunda-feira", when: weekday }],
    "ter.": [{ words: "terça-feira", when: weekday }],
    "qua.": [{ words: "quarta-feira", when: weekday }],
    "qui.": [{ words: "quinta-feira", when: weekday }],
    "sex.": [{ words: "sexta-feira", when: weekday }],
    "sáb.": [{ words: "sábado", when: weekday }],
    "dom.": [{ words: "domingo", when: weekday }],
  },
  web: { dot: "ponto", at: "arroba", slash: "barra", hyphen: "hífen", underscore: "sublinhado", backslash: "barra invertida", colon: "dois pontos", tilde: "til",
    digits: ["zero", "um", "dois", "três", "quatro", "cinco", "seis", "sete", "oito", "nove"],
  },
};

export const TERMS: Terms = (() => {
  const abbreviations: Record<string, Readings[string]> = { ...TERMS_BASE.abbreviations };
  const closing = new Set(TERMS_BASE.closing);
  addWeekdays(abbreviations, closing, WEEKDAY_ABBREVIATIONS, "de ", " a ");
  return { ...TERMS_BASE, abbreviations, closing };
})();
