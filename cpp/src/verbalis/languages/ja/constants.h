#pragma once

#include <verbalis/steps/normalize.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/unicode.h>

#include <array>
#include <string>

namespace verbalis::languages::ja {

using ::verbalis::steps::Characters;
using ::verbalis::steps::Terms;

// The default classes, full-width ASCII as ASCII (１２，３４５円 -> 12,345円, ＮＨＫ -> NHK), and the units written as
// one square character (６㍍ -> 6メートル)
inline const Characters kCharacters = [] {
  Characters characters = ::verbalis::steps::kDefaultCharacters;
  for (char32_t c = U'！'; c <= U'～'; c++) {
    characters.push_back({std::u32string(1, c), std::u32string(1, c - 0xFEE0)});
  }
  characters.insert(characters.end(), {
    {U"−", U"-"}, {U"￥", U"¥"}, {U"º", U"°"},
    {U"㍍", U"メートル"}, {U"㌔", U"キロ"}, {U"㌢", U"センチ"}, {U"㍉", U"ミリ"}, {U"㌧", U"トン"}, {U"㌫", U"パーセント"},
    {U"㌦", U"ドル"}, {U"㌣", U"セント"}, {U"㌃", U"アール"}, {U"㌶", U"ヘクタール"}, {U"㍑", U"リットル"},
    {U"㌘", U"グラム"}, {U"㌽", U"ポイント"}, {U"㌍", U"カロリー"}, {U"㌖", U"キロメートル"}, {U"㌕", U"キログラム"},
    {U"㌻", U"ページ"}, {U"㎞", U"km"}, {U"㎏", U"kg"}, {U"㎝", U"cm"}, {U"㎜", U"mm"}, {U"㎡", U"m²"},
    {U"㍻", U"平成"}, {U"㍼", U"昭和"}, {U"㍽", U"大正"}, {U"㍾", U"明治"}, {U"㋿", U"令和"}
  });
  return characters;
}();

// Digits as a number says them: "3勝0敗" -> "三勝零敗", "1.50" -> "一点五零"
inline const std::array<std::u32string, 10> kDigits = {
  U"零", U"一", U"二", U"三", U"四", U"五", U"六", U"七", U"八", U"九"
};

// 0 in a code read digit by digit, as news reads it: "03-1234" -> "ゼロ三の一二三四"
inline const std::u32string kCodeZero = U"ゼロ";

// Unit of each digit of a group of four, and of each group: 1234 5678 -> 千二百三十四万五千六百七十八
inline const std::array<std::u32string, 4> kDigitUnits = {U"", U"十", U"百", U"千"};
inline const std::array<std::u32string, 5> kGroupUnits = {U"", U"万", U"億", U"兆", U"京"};

// Decimal digits read after the point; longer fractions are truncated.
inline constexpr size_t kMaxDecimals = 16;

inline const std::u32string kNegative = U"マイナス";
inline const std::u32string kPoint = U"点";
inline const std::u32string kRangeTo = U"から";
inline const std::u32string kScore = U"対";
inline const std::u32string kFraction = U"分の";

// Times: "13:10:36" -> "十三時十分三十六秒", "0:20" -> "零時二十分"
inline const std::u32string kHour = U"時";
inline const std::u32string kMinute = U"分";
inline const std::u32string kSecond = U"秒";
inline const std::u32string kMidnight = U"零";
inline const std::u32string kMorning = U"午前";
inline const std::u32string kAfternoon = U"午後";

// Dates: "2024/5/17" -> "二千二十四年五月十七日"
inline const std::u32string kYear = U"年";
inline const std::u32string kMonth = U"月";
inline const std::u32string kDay = U"日";
inline const std::u32string kDecade = U"年代"; // "1980s" -> "千九百八十年代"
// Days of the week in brackets, which make a pair of numbers before them a date: "5/17(水)"
inline constexpr std::u32string_view kWeekdays = U"月火水木金土日";

// Kanji digits, as in a postal code or a year: "一九八九年"
inline constexpr std::u32string_view kKanjiDigits = U"〇一二三四五六七八九";

// A wave dash is から after a number or one of these words, before a number, a ")", or a word of the other table:
// "10日~15日", "9時~翌4時", "27日(火)~7月3日", "下旬~4月", "昨夜~今朝", "500円~)", "70°~90°"; not "(月~金)". After a
// bracket, also before a number in kanji: "(火)~三月"
inline constexpr std::u32string_view kRangeEnds = U"年月日時分秒半旬円万億兆人歳代夜満%°)";
inline constexpr std::u32string_view kKanjiNumerals = U"〇一二三四五六七八九十百千";
inline const auto kRangeStarts = std::to_array<std::u32string>({U"翌", U"午前", U"午後", U"約", U"今", U")"});

// Words right after a number and a ・, which make the ・ a list, not a decimal point: "21・22日", "1・2位"
inline constexpr std::u32string_view kListWords = U"日月年時位回";
// Words right after a pair of numbers, which keep it a decimal even when it reads like a date: "1・12％", "4・3倍"
inline constexpr std::u32string_view kDecimalWords = U"%倍度万億兆秒ポ";

// Words before a number that make it a code read digit by digit: "TEL 35-8587" -> "TEL 三五の八五八七"
inline const auto kDigitCues = std::to_array<std::u32string>({
  U"TEL", U"Tel", U"tel", U"FAX", U"Fax", U"電話", U"番号", U"〒", U"郵便番号"
});
// Numbers that are counts, though 番号 ends them: "背番号83" -> "背番号八十三", "車両番号は114 - 119"
inline const auto kCountCues = std::to_array<std::u32string>({U"背番号", U"車両番号"});
// An ISBN, read digit by digit: "ISBN 4-09-259066-0" -> "ISBN 四-〇九-二五九〇六六-〇"
inline const auto kIsbnCues = std::to_array<std::u32string>({U"ISBN"});
// Words between a cue and its number: "電話は0197"
inline const auto kCueLinks = std::to_array<std::u32string>({U"は", U": ", U":", U" ", U"."});

// Words a few characters before two numbers that make them an address: "3丁目1-1" -> "三丁目一の一", "千住3-92"
inline const auto kAddressCues = std::to_array<std::u32string>({U"丁目", U"区", U"町", U"村", U"市"});
inline const std::u32string kAddressJoint = U"の";
// A postal code: "〒103-0001" -> "郵便番号一〇三の〇〇〇一"
inline const std::u32string kPostalCode = U"郵便番号";

// Words read in place of a sign between words, as written around it: "満腹 & 満足" -> "満腹 アンド 満足", "虫&糞" ->
// "虫アンド糞", "A vs B" -> "A 対 B". "+" between spaces or Japanese words ("コロナ禍 + 大雪", "おつまみ+ライス"), "×"
// between spaces, and "&" between spaces or not between Latin letters ("Donation & Charity", but "Q&A").
inline const std::u32string kAnd = U"アンド";
inline const std::u32string kPlus = U"プラス";
inline const std::u32string kTimes = U"かける";
inline const std::u32string kVersus = U"対";
inline const std::u32string kPercentWord = U"パーセント"; // After 数: "数%"
inline const std::u32string kNumber = U"ナンバー";       // "No.1" -> "ナンバーワン", "No.5" -> "ナンバー五"
inline const std::u32string kOne = U"ワン";
// A page: "p.131" -> "ページ百三十一", "pp.183-184" -> "百八十三ページから百八十四ページ"
inline const std::u32string kPage = U"ページ";
inline const std::u32string kWon = U"ウォン"; // A W priced in yen: "5000W(約542円)"
// Roman numerals written as one character: "α7Ⅳ" -> "α7四"
inline constexpr std::u32string_view kRomans = U"ⅠⅡⅢⅣⅤⅥⅦⅧⅨⅩⅪⅫ";
// Greek letters, small and capital, and their names, read alone: "Δ 24" -> "デルタ 24", "2ω" -> "2オメガ"; but "α7",
// "αシリーズ", "α-STATION"
inline constexpr std::u32string_view kGreekSmall = U"αβγδεζηθικλμνξοπρστυφχψω";
inline constexpr std::u32string_view kGreekCapital = U"ΑΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩ";
inline const auto kGreekNames = std::to_array<std::u32string>({
  U"アルファ", U"ベータ", U"ガンマ", U"デルタ", U"イプシロン", U"ゼータ", U"イータ", U"シータ", U"イオタ", U"カッパ", U"ラムダ",
  U"ミュー", U"ニュー", U"クサイ", U"オミクロン", U"パイ", U"ロー", U"シグマ", U"タウ", U"ウプシロン", U"ファイ", U"カイ", U"プサイ", U"オメガ"
});
// Roman numerals in letters, up to 39, read after a model number or in a citation: "α7S III" -> "α7S 三",
// "III, 42" -> "三, 42"; else as written: "Intef II"
inline const auto kRomanUnits = std::to_array<std::u32string>({
  U"", U"I", U"II", U"III", U"IV", U"V", U"VI", U"VII", U"VIII", U"IX"
});
// English ordinal suffixes, read in English up to 99: "1st Single" -> "ファースト Single", "25th" ->
// "トゥエンティフィフス", "20th" -> "トゥエンティエス"; a longer number keeps its suffix as written
inline const auto kOrdinals = std::to_array<std::u32string>({U"st", U"nd", U"rd", U"th"});
inline const auto kEnglishOrdinals = std::to_array<std::u32string>({
  U"",
  U"ファースト", U"セカンド", U"サード", U"フォース", U"フィフス", U"シックスス", U"セブンス", U"エイス", U"ナインス", U"テンス", U"イレブンス",
  U"トゥエルフス", U"サーティーンス", U"フォーティーンス", U"フィフティーンス", U"シックスティーンス", U"セブンティーンス", U"エイティーンス", U"ナインティーンス"
});
inline const auto kEnglishTens = std::to_array<std::u32string>({
  U"", U"",
  U"トゥエンティ", U"サーティ", U"フォーティ", U"フィフティ", U"シックスティ", U"セブンティ", U"エイティ", U"ナインティ"
});
inline const std::u32string kEnglishTenth = U"エス";
// Numbers in English, after katakana or before one: "マークIII" -> "マークスリー", "2ウェイ" -> "ツーウェイ"
inline const auto kEnglishNumbers = std::to_array<std::u32string>({
  U"ゼロ", U"ワン", U"ツー", U"スリー", U"フォー", U"ファイブ", U"シックス", U"セブン", U"エイト", U"ナイン", U"テン", U"イレブン", U"トゥエルブ"
});

// Words after two numbers that make them a score: "3-1で勝利" -> "三対一で勝利"
inline const auto kScoreResults = std::to_array<std::u32string>({
  U"で", U"勝", U"負", U"敗", U"引き分け", U"下し", U"破り", U"制し", U"リード"
});

// Currencies written before a number, in the order they are tried: "$5" -> "五ドル"
struct Currency {
  std::u32string symbol;
  std::u32string name;
};
inline const auto kCurrencies = std::to_array<Currency>({
  {U"US$", U"米ドル"}, {U"HK$", U"香港ドル"}, {U"NT$", U"台湾ドル"}, {U"C$", U"カナダドル"}, {U"A$", U"豪ドル"},
  {U"S$", U"シンガポールドル"}, {U"$", U"ドル"}, {U"¥", U"円"}, {U"€", U"ユーロ"}, {U"£", U"ポンド"}, {U"₩", U"ウォン"},
  {U"₹", U"ルピー"}, {U"USD", U"ドル"}, {U"EUR", U"ユーロ"}, {U"JPY", U"円"}, {U"GBP", U"ポンド"}, {U"CNY", U"人民元"},
  {U"RMB", U"人民元"}
});

// Scale words written after the number of an amount, longest first: "$1.5万" -> "一点五万ドル"
inline const auto kScales = std::to_array<std::u32string>({U"兆", U"億", U"万", U"千"});

// Units written after a number: "25kg" -> "二十五キログラム"; "10km/h" -> "時速十キロメートル"
struct Unit {
  std::u32string symbol;
  std::u32string word;
  std::u32string per = U""; // Read before the number
};
inline const auto kUnits = std::to_array<Unit>({
  {U"km/h", U"キロメートル", U"時速"}, {U"ps", U"馬力"}, {U"PS", U"馬力"}, {U"km/s", U"キロメートル", U"秒速"}, {U"m/s", U"メートル", U"秒速"},
  {U"km²", U"平方キロメートル"}, {U"m²", U"平方メートル"}, {U"cm²", U"平方センチメートル"}, {U"m³", U"立方メートル"}, {U"ha", U"ヘクタール"},
  {U"kg", U"キログラム"}, {U"mg", U"ミリグラム"}, {U"g", U"グラム"},
  {U"km", U"キロメートル"}, {U"cm", U"センチメートル"}, {U"mm", U"ミリメートル"}, {U"nm", U"ナノメートル"},
  {U"μm", U"マイクロメートル"}, {U"m", U"メートル"},
  {U"ml", U"ミリリットル"}, {U"mL", U"ミリリットル"}, {U"L", U"リットル"}, {U"cc", U"シーシー"},
  {U"ms", U"ミリ秒"}, {U"s", U"秒"}, {U"h", U"時間"}, {U"kcal", U"キロカロリー"}, {U"Kcal", U"キロカロリー"},
  {U"℃", U"度"}, {U"°C", U"度"}, {U"℉", U"度", U"華氏"}, {U"°F", U"度", U"華氏"}, {U"°", U"度"},
  {U"kWh", U"キロワット時"}, {U"kW", U"キロワット"}, {U"W", U"ワット"}, {U"mAh", U"ミリアンペア時"}, {U"V", U"ボルト"},
  {U"kHz", U"キロヘルツ"}, {U"MHz", U"メガヘルツ"}, {U"GHz", U"ギガヘルツ"}, {U"Hz", U"ヘルツ"},
  {U"KB", U"キロバイト"}, {U"MB", U"メガバイト"}, {U"GB", U"ギガバイト"}, {U"TB", U"テラバイト"},
  {U"KiB", U"キビバイト"}, {U"MiB", U"メビバイト"}, {U"GiB", U"ギビバイト"}, {U"TiB", U"テビバイト"}, {U"PB", U"ペタバイト"},
  {U"bit", U"ビット"}, {U"kbps", U"キロビーピーエス"}, {U"Mbps", U"メガビーピーエス"}, {U"Gbps", U"ギガビーピーエス"},
  {U"Mbit", U"メガビット"}, {U"Gbit", U"ギガビット"},
  {U"kDa", U"キロダルトン"}, {U"%", U"パーセント"}, {U"€", U"ユーロ"}, {U"¢", U"セント"}, {U"x", U"倍"}
});
// A unit per another: "60€/m²" -> "六十ユーロ毎平方メートル"
inline const std::u32string kPer = U"毎";
// A length squared or cubed, its superscript lost, or an area: "2,248.0 km 2" -> "二千二百四十八点零平方キロメートル",
// "面積約2,348m" -> "面積約二千三百四十八平方メートル"
inline const auto kLengths = std::to_array<std::u32string>({U"km", U"m", U"cm", U"mm"});
inline const std::u32string kSquare = U"平方";
inline const std::u32string kCube = U"立方";
inline const std::u32string kArea = U"面積";
// A temperature in Celsius after one in Fahrenheit: "68°F (20°C)" -> "華氏六十八度 (摂氏二十度)"
inline const std::u32string kCelsius = U"摂氏";
// A magnitude before a decimal number: "M7.2" -> "マグニチュード七点二"
inline const std::u32string kMagnitude = U"マグニチュード";

// Operators between numbers, longest first: "1+2=3" -> "一プラス二イコール三". A minus counts only beside an equals sign.
struct Operator {
  std::u32string symbol;
  std::u32string word;
};
inline const auto kOperators = std::to_array<Operator>({
  {U"<=", U"以下"}, {U">=", U"以上"}, {U"≤", U"以下"}, {U"≥", U"以上"}, {U"≠", U"ノットイコール"}, {U"≈", U"ニアリーイコール"},
  {U"+", U"プラス"}, {U"=", U"イコール"}, {U"×", U"かける"}, {U"x", U"かける"}, {U"÷", U"わる"}, {U"<", U"小なり"}, {U">", U"大なり"},
  {U"-", U"マイナス"}
});
// Company forms, written short: "(株)北のまち新聞社" -> "株式会社北のまち新聞社"
inline const auto kCompanies = std::to_array<Operator>({
  {U"(株)", U"株式会社"}, {U"㈱", U"株式会社"}, {U"(有)", U"有限会社"}, {U"㈲", U"有限会社"}
});
// Short forms read as words, not after a letter or a digit, nor before a letter or a digit: "Decree No." ->
// "Decree ナンバー", "HD Ver." -> "HD バージョン", "5月のGW" -> "5月のゴールデンウィーク"
inline const auto kShortForms = std::to_array<Operator>({
  {U"No.", U"ナンバー"}, {U"Ver.", U"バージョン"}, {U"GW", U"ゴールデンウィーク"}, {U"etc", U"エトセトラ"}
});
// A hemisphere after an angle, read before it: "12°34'56\"S" -> "南緯十二度三十四分五十六秒"
inline const auto kHemispheres = std::to_array<Operator>({
  {U"N", U"北緯"}, {U"S", U"南緯"}, {U"E", U"東経"}, {U"W", U"西経"}
});

// A sign before a number, but not between two (an operator): "(+39)" -> "(プラス39)", but "C++", "1+2"
inline bool before_numeral(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  std::u32string_view tail = context.tail();
  return !tail.empty() && ::verbalis::text::unicode::isdigit(tail[0]) &&
         (head.empty() || !::verbalis::text::unicode::isdigit(head.back()));
}

// A plus between Latin letters, as in a key combination: "Ctrl+Cで"
inline bool between_letters(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  std::u32string_view tail = context.tail();
  return !head.empty() && !tail.empty() && ::verbalis::text::unicode::is_latin(head.back()) &&
         ::verbalis::text::unicode::is_latin(tail[0]);
}

// An equals sign between words, as news writes it: "CX=東映", "さん=57"; not after a bracket or closing one that
// follows a bracket ("(28)=JA職員=と"), in a name ("サン=ジル"), between numbers (an operator), or before a price in
// yen ("5000W=約542円")
inline bool equals_word(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  std::u32string_view tail = context.tail();
  auto katakana = [](char32_t c) { return c >= U'ァ' && c <= U'ー'; };
  size_t opening = head.rfind(U'=');
  bool closing = opening != std::u32string_view::npos && opening > 0 && head[opening - 1] == U')' &&
                 head.find_first_of(U"、。", opening) == std::u32string_view::npos;
  // 5 - 3 = 2, 1 - 2 = -1: numbers on both sides, maybe spaced, the right one maybe negative
  size_t left = head.find_last_not_of(U' '), right = tail.find_first_not_of(U' ');
  bool numbers = left != std::u32string_view::npos && right != std::u32string_view::npos &&
                 ::verbalis::text::unicode::isdigit(head[left]) &&
                 (::verbalis::text::unicode::isdigit(tail[right]) ||
                  (tail[right] == U'-' && right + 1 < tail.size() && ::verbalis::text::unicode::isdigit(tail[right + 1])));
  return !head.empty() && !tail.empty() && head.back() != U')' && !closing && !(katakana(head.back()) && katakana(tail[0])) &&
         !numbers && tail[0] != U'約';
}

// A comparison of a name, in Latin letters or in kanji and kana when spaced: "x > 5", "年齢 ≥ 18"
inline bool compares_term(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  bool spaced = head.size() > 1 && head.back() == U' ' && ::verbalis::text::unicode::is_cjk(head[head.size() - 2]) &&
                context.tail().starts_with(U' ');
  return ::verbalis::text::compares_name(context) || (spaced && ::verbalis::text::before_value(context));
}

inline const ::verbalis::text::Readings kSymbols = {
  {U"+", {{U"プラス", before_numeral}, {U"プラス", between_letters}}}, {U"=", {{U"イコール", equals_word}}}, {U"≈", {{U"約", before_numeral}}}, {U"±", {U"プラスマイナス"}},
  {U"@", {U"アットマーク"}}, // Outside a web address: "nikkansport.com @ mobile"
  {U"♯", {U"シャープ"}},     // A number sign: "♯2"
  {U"×", {U"かける"}},        // Between words: "VR×3D"
  // After a name, as in an equation: "x > 5" -> "x 大なり五", "年齢 ≥ 18"
  {U"<", {{U"小なり", compares_term}}}, {U">", {{U"大なり", compares_term}}},
  {U"≤", {{U"小なりイコール", compares_term}}}, {U"≥", {{U"大なりイコール", compares_term}}}
};

inline const Terms kTerms = {
  .abbreviations = {},
  .web = {.dot = U"ドット", .at = U"アットマーク", .slash = U"スラッシュ", .hyphen = U"ハイフン",
          .underscore = U"アンダーバー", .backslash = U"バックスラッシュ", .colon = U"コロン", .tilde = U"チルダ",
          .digits = {U"ゼロ", U"一", U"二", U"三", U"四", U"五", U"六", U"七", U"八", U"九"},
          .cut = true, .numbers = true},
  .closing = {}
};

} // namespace verbalis::languages::ja
