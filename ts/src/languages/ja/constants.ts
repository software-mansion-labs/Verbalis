import { DEFAULT_CHARACTERS, type Characters } from "../../steps/normalize.ts";
import type { Terms } from "../../steps/terms.ts";
import type { Context } from "../../text/context.ts";
import { beforeValue, comparesName, type Readings } from "../../text/readings.ts";
import { isCjk, isDigit, isLatin } from "../../text/unicode.ts";

// The default classes, full-width ASCII as ASCII (１２，３４５円 -> 12,345円, ＮＨＫ -> NHK), and the units written as
// one square character (６㍍ -> 6メートル)
export const CHARACTERS: Characters = [
  ...DEFAULT_CHARACTERS,
  ...Array.from({ length: 0xff5e - 0xff01 + 1 }, (_, k) => ({
    characters: String.fromCodePoint(0xff01 + k),
    canonical: String.fromCodePoint(0x21 + k),
  })),
  { characters: "−", canonical: "-" }, { characters: "￥", canonical: "¥" }, { characters: "º", canonical: "°" },
  { characters: "㍍", canonical: "メートル" }, { characters: "㌔", canonical: "キロ" }, { characters: "㌢", canonical: "センチ" },
  { characters: "㍉", canonical: "ミリ" }, { characters: "㌧", canonical: "トン" }, { characters: "㌫", canonical: "パーセント" },
  { characters: "㌦", canonical: "ドル" }, { characters: "㌣", canonical: "セント" }, { characters: "㌃", canonical: "アール" },
  { characters: "㌶", canonical: "ヘクタール" }, { characters: "㍑", canonical: "リットル" }, { characters: "㌘", canonical: "グラム" },
  { characters: "㌽", canonical: "ポイント" }, { characters: "㌍", canonical: "カロリー" }, { characters: "㌖", canonical: "キロメートル" },
  { characters: "㌕", canonical: "キログラム" }, { characters: "㌻", canonical: "ページ" }, { characters: "㎞", canonical: "km" },
  { characters: "㎏", canonical: "kg" }, { characters: "㎝", canonical: "cm" }, { characters: "㎜", canonical: "mm" },
  { characters: "㎡", canonical: "m²" },
  { characters: "㍻", canonical: "平成" }, { characters: "㍼", canonical: "昭和" }, { characters: "㍽", canonical: "大正" },
  { characters: "㍾", canonical: "明治" }, { characters: "㋿", canonical: "令和" },
];

// Digits as a number says them: "3勝0敗" -> "三勝零敗", "1.50" -> "一点五零"
export const DIGITS = ["零", "一", "二", "三", "四", "五", "六", "七", "八", "九"] as const;

// 0 in a code read digit by digit, as news reads it: "03-1234" -> "ゼロ三の一二三四"
export const CODE_ZERO = "ゼロ";

// Unit of each digit of a group of four, and of each group: 1234 5678 -> 千二百三十四万五千六百七十八
export const DIGIT_UNITS = ["", "十", "百", "千"] as const;
export const GROUP_UNITS = ["", "万", "億", "兆", "京"] as const;

// Decimal digits read after the point; longer fractions are truncated.
export const MAX_DECIMALS = 16;

export const NEGATIVE = "マイナス";
export const POINT = "点";
export const RANGE_TO = "から";
export const SCORE = "対";
export const FRACTION = "分の";

// Times: "13:10:36" -> "十三時十分三十六秒", "0:20" -> "零時二十分"
export const HOUR = "時";
export const MINUTE = "分";
export const SECOND = "秒";
export const MIDNIGHT = "零";
export const MORNING = "午前";
export const AFTERNOON = "午後";

// Dates: "2024/5/17" -> "二千二十四年五月十七日"
export const YEAR = "年";
export const MONTH = "月";
export const DAY = "日";
export const DECADE = "年代"; // "1980s" -> "千九百八十年代"
// Days of the week in brackets, which make a pair of numbers before them a date: "5/17(水)"
export const WEEKDAYS = "月火水木金土日";

// Kanji digits, as in a postal code or a year: "一九八九年"
export const KANJI_DIGITS = "〇一二三四五六七八九";

// A wave dash is から after a number or one of these words, before a number, a ")", or a word of the other table:
// "10日~15日", "9時~翌4時", "27日(火)~7月3日", "下旬~4月", "昨夜~今朝", "500円~)", "70°~90°"; not "(月~金)". After a
// bracket, also before a number in kanji: "(火)~三月"
export const RANGE_ENDS = "年月日時分秒半旬円万億兆人歳代夜満%°)";
export const KANJI_NUMERALS = "〇一二三四五六七八九十百千";
export const RANGE_STARTS = ["翌", "午前", "午後", "約", "今", ")"] as const;

// Words right after a number and a ・, which make the ・ a list, not a decimal point: "21・22日", "1・2位"
export const LIST_WORDS = "日月年時位回";
// Words right after a pair of numbers, which keep it a decimal even when it reads like a date: "1・12％", "4・3倍"
export const DECIMAL_WORDS = "%倍度万億兆秒ポ";

// Words before a number that make it a code read digit by digit: "TEL 35-8587" -> "TEL 三五の八五八七"
export const DIGIT_CUES = ["TEL", "Tel", "tel", "FAX", "Fax", "電話", "番号", "〒", "郵便番号"] as const;
// Numbers that are counts, though 番号 ends them: "背番号83" -> "背番号八十三", "車両番号は114 - 119"
export const COUNT_CUES: readonly string[] = ["背番号", "車両番号"];
// An ISBN, read digit by digit: "ISBN 4-09-259066-0" -> "ISBN 四-〇九-二五九〇六六-〇"
export const ISBN_CUES = ["ISBN"] as const;
// Words between a cue and its number: "電話は0197"
export const CUE_LINKS = ["は", ": ", ":", " ", "."] as const;

// Words a few characters before two numbers that make them an address: "3丁目1-1" -> "三丁目一の一", "千住3-92"
export const ADDRESS_CUES = ["丁目", "区", "町", "村", "市"] as const;
export const ADDRESS_JOINT = "の";
// A postal code: "〒103-0001" -> "郵便番号一〇三の〇〇〇一"
export const POSTAL_CODE = "郵便番号";

// Words read in place of a sign between words, as written around it: "満腹 & 満足" -> "満腹 アンド 満足", "虫&糞" ->
// "虫アンド糞", "A vs B" -> "A 対 B". "+" between spaces or Japanese words ("コロナ禍 + 大雪", "おつまみ+ライス"), "×"
// between spaces, and "&" between spaces or not between Latin letters ("Donation & Charity", but "Q&A").
export const AND = "アンド";
export const PLUS = "プラス";
export const TIMES = "かける";
export const VERSUS = "対";
export const PERCENT_WORD = "パーセント"; // After 数: "数%"
export const NUMBER = "ナンバー"; // "No.1" -> "ナンバーワン", "No.5" -> "ナンバー五"
export const ONE = "ワン";
// A page: "p.131" -> "ページ百三十一", "pp.183-184" -> "百八十三ページから百八十四ページ"
export const PAGE = "ページ";
export const WON = "ウォン"; // A W priced in yen: "5000W(約542円)"
// Roman numerals written as one character: "α7Ⅳ" -> "α7四"
export const ROMANS = "ⅠⅡⅢⅣⅤⅥⅦⅧⅨⅩⅪⅫ";
// Greek letters, small and capital, and their names, read alone: "Δ 24" -> "デルタ 24", "2ω" -> "2オメガ"; but "α7",
// "αシリーズ", "α-STATION"
export const GREEK_SMALL = "αβγδεζηθικλμνξοπρστυφχψω";
export const GREEK_CAPITAL = "ΑΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩ";
export const GREEK_NAMES = ["アルファ", "ベータ", "ガンマ", "デルタ", "イプシロン", "ゼータ", "イータ", "シータ", "イオタ", "カッパ", "ラムダ", "ミュー", "ニュー", "クサイ", "オミクロン", "パイ", "ロー", "シグマ", "タウ", "ウプシロン", "ファイ", "カイ", "プサイ", "オメガ"] as const;
// Roman numerals in letters, up to 39, read after a model number or in a citation: "α7S III" -> "α7S 三",
// "III, 42" -> "三, 42"; else as written: "Intef II"
export const ROMAN_UNITS = ["", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX"] as const;
// English ordinal suffixes, read in English up to 99: "1st Single" -> "ファースト Single", "25th" ->
// "トゥエンティフィフス", "20th" -> "トゥエンティエス"; a longer number keeps its suffix as written
export const ORDINALS = ["st", "nd", "rd", "th"] as const;
export const ENGLISH_ORDINALS = ["", "ファースト", "セカンド", "サード", "フォース", "フィフス", "シックスス", "セブンス", "エイス", "ナインス", "テンス", "イレブンス", "トゥエルフス", "サーティーンス", "フォーティーンス", "フィフティーンス", "シックスティーンス", "セブンティーンス", "エイティーンス", "ナインティーンス"] as const;
export const ENGLISH_TENS = ["", "", "トゥエンティ", "サーティ", "フォーティ", "フィフティ", "シックスティ", "セブンティ", "エイティ", "ナインティ"] as const;
export const ENGLISH_TENTH = "エス";
// Numbers in English, after katakana or before one: "マークIII" -> "マークスリー", "2ウェイ" -> "ツーウェイ"
export const ENGLISH_NUMBERS = ["ゼロ", "ワン", "ツー", "スリー", "フォー", "ファイブ", "シックス", "セブン", "エイト", "ナイン", "テン", "イレブン", "トゥエルブ"] as const;

// Words after two numbers that make them a score: "3-1で勝利" -> "三対一で勝利"
export const SCORE_RESULTS = ["で", "勝", "負", "敗", "引き分け", "下し", "破り", "制し", "リード"] as const;

// Currencies written before a number, in the order they are tried: "$5" -> "五ドル"
export interface Currency {
  symbol: string;
  name: string;
}
export const CURRENCIES: readonly Currency[] = [
  { symbol: "US$", name: "米ドル" }, { symbol: "HK$", name: "香港ドル" }, { symbol: "NT$", name: "台湾ドル" },
  { symbol: "C$", name: "カナダドル" }, { symbol: "A$", name: "豪ドル" }, { symbol: "S$", name: "シンガポールドル" },
  { symbol: "$", name: "ドル" }, { symbol: "¥", name: "円" }, { symbol: "€", name: "ユーロ" }, { symbol: "£", name: "ポンド" },
  { symbol: "₩", name: "ウォン" }, { symbol: "₹", name: "ルピー" }, { symbol: "USD", name: "ドル" },
  { symbol: "EUR", name: "ユーロ" }, { symbol: "JPY", name: "円" }, { symbol: "GBP", name: "ポンド" },
  { symbol: "CNY", name: "人民元" }, { symbol: "RMB", name: "人民元" },
];

// Scale words written after the number of an amount, longest first: "$1.5万" -> "一点五万ドル"
export const SCALES = ["兆", "億", "万", "千"] as const;

// Units written after a number: "25kg" -> "二十五キログラム"; "10km/h" -> "時速十キロメートル"
export interface Unit {
  symbol: string;
  word: string;
  per: string; // Read before the number
}
function unit(symbol: string, word: string, per = ""): Unit {
  return { symbol, word, per };
}
export const UNITS: readonly Unit[] = [
  unit("km/h", "キロメートル", "時速"), unit("ps", "馬力"), unit("PS", "馬力"), unit("km/s", "キロメートル", "秒速"),
  unit("m/s", "メートル", "秒速"),
  unit("km²", "平方キロメートル"), unit("m²", "平方メートル"), unit("cm²", "平方センチメートル"), unit("m³", "立方メートル"), unit("ha", "ヘクタール"),
  unit("kg", "キログラム"), unit("mg", "ミリグラム"), unit("g", "グラム"),
  unit("km", "キロメートル"), unit("cm", "センチメートル"), unit("mm", "ミリメートル"), unit("nm", "ナノメートル"),
  unit("μm", "マイクロメートル"), unit("m", "メートル"),
  unit("ml", "ミリリットル"), unit("mL", "ミリリットル"), unit("L", "リットル"), unit("cc", "シーシー"),
  unit("ms", "ミリ秒"), unit("s", "秒"), unit("h", "時間"), unit("kcal", "キロカロリー"), unit("Kcal", "キロカロリー"),
  unit("℃", "度"), unit("°C", "度"), unit("℉", "度", "華氏"), unit("°F", "度", "華氏"), unit("°", "度"),
  unit("kWh", "キロワット時"), unit("kW", "キロワット"), unit("W", "ワット"), unit("mAh", "ミリアンペア時"), unit("V", "ボルト"),
  unit("kHz", "キロヘルツ"), unit("MHz", "メガヘルツ"), unit("GHz", "ギガヘルツ"), unit("Hz", "ヘルツ"),
  unit("KB", "キロバイト"), unit("MB", "メガバイト"), unit("GB", "ギガバイト"), unit("TB", "テラバイト"),
  unit("KiB", "キビバイト"), unit("MiB", "メビバイト"), unit("GiB", "ギビバイト"), unit("TiB", "テビバイト"), unit("PB", "ペタバイト"),
  unit("bit", "ビット"), unit("kbps", "キロビーピーエス"), unit("Mbps", "メガビーピーエス"), unit("Gbps", "ギガビーピーエス"),
  unit("Mbit", "メガビット"), unit("Gbit", "ギガビット"),
  unit("kDa", "キロダルトン"), unit("%", "パーセント"), unit("€", "ユーロ"), unit("¢", "セント"), unit("x", "倍"),
];
// A unit per another: "60€/m²" -> "六十ユーロ毎平方メートル"
export const PER = "毎";
// A length squared or cubed, its superscript lost, or an area: "2,248.0 km 2" -> "二千二百四十八点零平方キロメートル",
// "面積約2,348m" -> "面積約二千三百四十八平方メートル"
export const LENGTHS: readonly string[] = ["km", "m", "cm", "mm"];
export const SQUARE = "平方";
export const CUBE = "立方";
export const AREA = "面積";
// A temperature in Celsius after one in Fahrenheit: "68°F (20°C)" -> "華氏六十八度 (摂氏二十度)"
export const CELSIUS = "摂氏";
// A magnitude before a decimal number: "M7.2" -> "マグニチュード七点二"
export const MAGNITUDE = "マグニチュード";

// Operators between numbers, longest first: "1+2=3" -> "一プラス二イコール三". A minus counts only beside an equals sign.
export interface Operator {
  symbol: string;
  word: string;
}
export const OPERATORS: readonly Operator[] = [
  { symbol: "<=", word: "以下" }, { symbol: ">=", word: "以上" }, { symbol: "≤", word: "以下" }, { symbol: "≥", word: "以上" },
  { symbol: "≠", word: "ノットイコール" }, { symbol: "≈", word: "ニアリーイコール" }, { symbol: "+", word: "プラス" },
  { symbol: "=", word: "イコール" }, { symbol: "×", word: "かける" }, { symbol: "x", word: "かける" }, { symbol: "÷", word: "わる" },
  { symbol: "<", word: "小なり" }, { symbol: ">", word: "大なり" }, { symbol: "-", word: "マイナス" },
];
// Company forms, written short: "(株)北のまち新聞社" -> "株式会社北のまち新聞社"
export const COMPANIES: readonly Operator[] = [
  { symbol: "(株)", word: "株式会社" }, { symbol: "㈱", word: "株式会社" }, { symbol: "(有)", word: "有限会社" },
  { symbol: "㈲", word: "有限会社" },
];
// Short forms read as words, not after a letter or a digit, nor before a letter or a digit: "Decree No." ->
// "Decree ナンバー", "HD Ver." -> "HD バージョン", "5月のGW" -> "5月のゴールデンウィーク"
export const SHORT_FORMS: readonly Operator[] = [
  { symbol: "No.", word: "ナンバー" }, { symbol: "Ver.", word: "バージョン" }, { symbol: "GW", word: "ゴールデンウィーク" },
  { symbol: "etc", word: "エトセトラ" },
];
// A hemisphere after an angle, read before it: "12°34'56\"S" -> "南緯十二度三十四分五十六秒"
export const HEMISPHERES: readonly Operator[] = [
  { symbol: "N", word: "北緯" }, { symbol: "S", word: "南緯" }, { symbol: "E", word: "東経" }, { symbol: "W", word: "西経" },
];

// A sign before a number, but not between two (an operator): "(+39)" -> "(プラス39)", but "C++", "1+2"
function beforeNumeral(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  return tail.length > 0 && isDigit(tail[0]) && (head.length === 0 || !isDigit(head[head.length - 1]));
}

// A plus between Latin letters, as in a key combination: "Ctrl+Cで"
function betweenLetters(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  return head.length > 0 && tail.length > 0 && isLatin(head[head.length - 1]) && isLatin(tail[0]);
}

// An equals sign between words, as news writes it: "CX=東映", "さん=57"; not after a bracket or closing one that
// follows a bracket ("(28)=JA職員=と"), in a name ("サン=ジル"), between numbers (an operator), or before a price in
// yen ("5000W=約542円")
function equalsWord(context: Context): boolean {
  const head = context.head();
  const tail = context.tail();
  const katakana = (c: string) => c >= "ァ" && c <= "ー";
  const last = head[head.length - 1];
  const opening = head.lastIndexOf("=");
  const closing = opening > 0 && head[opening - 1] === ")" && !head.slice(opening).some((c) => c === "、" || c === "。");
  // 5 - 3 = 2, 1 - 2 = -1: numbers on both sides, maybe spaced, the right one maybe negative
  let left = head.length - 1;
  while (left >= 0 && head[left] === " ") {
    left--;
  }
  let right = 0;
  while (right < tail.length && tail[right] === " ") {
    right++;
  }
  const numbers =
    left >= 0 && right < tail.length && isDigit(head[left]) &&
    (isDigit(tail[right]) || (tail[right] === "-" && isDigit(tail[right + 1])));
  return head.length > 0 && tail.length > 0 && last !== ")" && !closing && !(katakana(last) && katakana(tail[0])) &&
    !numbers && tail[0] !== "約";
}

// A comparison of a name, in Latin letters or in kanji and kana when spaced: "x > 5", "年齢 ≥ 18"
function comparesTerm(context: Context): boolean {
  const head = context.head();
  const spaced = head.length > 1 && head[head.length - 1] === " " && isCjk(head[head.length - 2]) && context.tail()[0] === " ";
  return comparesName(context) || (spaced && beforeValue(context));
}

export const SYMBOLS: Readings = {
  "+": [{ words: "プラス", when: beforeNumeral }, { words: "プラス", when: betweenLetters }], "=": [{ words: "イコール", when: equalsWord }], "≈": [{ words: "約", when: beforeNumeral }], "±": ["プラスマイナス"],
  "@": ["アットマーク"], // Outside a web address: "nikkansport.com @ mobile"
  "♯": ["シャープ"], // A number sign: "♯2"
  "×": ["かける"], // Between words: "VR×3D"
  // After a name, as in an equation: "x > 5" -> "x 大なり五", "年齢 ≥ 18"
  "<": [{ words: "小なり", when: comparesTerm }], ">": [{ words: "大なり", when: comparesTerm }],
  "≤": [{ words: "小なりイコール", when: comparesTerm }], "≥": [{ words: "大なりイコール", when: comparesTerm }],
};

export const TERMS: Terms = {
  abbreviations: {},
  web: { dot: "ドット", at: "アットマーク", slash: "スラッシュ", hyphen: "ハイフン", underscore: "アンダーバー", backslash: "バックスラッシュ", colon: "コロン", tilde: "チルダ",
    digits: ["ゼロ", "一", "二", "三", "四", "五", "六", "七", "八", "九"],
    cut: true,
    numbers: true,
  },
};
