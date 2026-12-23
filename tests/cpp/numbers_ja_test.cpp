#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

namespace {
std::u32string numbers(std::u32string_view text) {
  return verbalize("ja", text, only(&Options::numbers));
}
} // namespace

REGISTER_TEST(numbers_ja_cardinal_test) {
  ASSERT_EQUALS(U"零", numbers(U"0"));
  ASSERT_EQUALS(U"十", numbers(U"10"));
  ASSERT_EQUALS(U"百十", numbers(U"110"));
  ASSERT_EQUALS(U"千", numbers(U"1000"));
  ASSERT_EQUALS(U"千百", numbers(U"1100"));
  ASSERT_EQUALS(U"一万", numbers(U"10000"));
  ASSERT_EQUALS(U"百万円", numbers(U"1,000,000円"));
  ASSERT_EQUALS(U"一千万", numbers(U"10000000"));
  ASSERT_EQUALS(U"千百万", numbers(U"11000000"));
  ASSERT_EQUALS(U"一千億千", numbers(U"100000001000"));
  ASSERT_EQUALS(U"二億五千万", numbers(U"2億5000万"));
  ASSERT_EQUALS(U"三点五", numbers(U"3.5"));
  ASSERT_EQUALS(U"三点零五", numbers(U"3.05"));
  ASSERT_EQUALS(U"マイナス五度", numbers(U"-5度"));
  ASSERT_EQUALS(U"三人、五本、二回、第三章", numbers(U"3人、5本、2回、第3章"));
  ASSERT_EQUALS(U"七十二万二千五百五十円", numbers(U"７２万２５５０円"));
  ASSERT_EQUALS(U"十一点零八秒、十一点零八秒、八時間、千九百九十年代", verbalize("ja", U"11.08 s、11.08s、8h、1990s"));
  return true;
}

REGISTER_TEST(numbers_ja_special_forms_test) {
  ASSERT_EQUALS(U"二千二十四年五月十七日", numbers(U"2024年5月17日"));
  ASSERT_EQUALS(U"二千二十四年五月十七日", numbers(U"2024/5/17"));
  ASSERT_EQUALS(U"五月十七日(水)", numbers(U"5/17(水)"));
  ASSERT_EQUALS(U"三分の一", numbers(U"1/3"));
  ASSERT_EQUALS(U"令和六年", numbers(U"令和6年"));
  ASSERT_EQUALS(U"十四時三十分、十四時三十分、午後二時半", numbers(U"14時30分、14:30、午後2時半"));
  ASSERT_EQUALS(U"零時二十分", numbers(U"0:20"));
  ASSERT_EQUALS(U"十時から十八時", numbers(U"10:00~18:00"));
  ASSERT_EQUALS(U"四月二十八日から五月七日", numbers(U"4/28~5/7"));
  ASSERT_EQUALS(U"五ドル、百円、四十パーセント", numbers(U"$5、¥100、40%"));
  ASSERT_EQUALS(U"十キロメートル、五キログラム、二十五度、時速百キロメートル", numbers(U"10km、5kg、25℃、100km/h"));
  ASSERT_EQUALS(U"十から十五、十から十五", numbers(U"10〜15、10-15"));
  ASSERT_EQUALS(U"二対一で勝った", numbers(U"2-1で勝った"));
  ASSERT_EQUALS(U"ゼロ三の一二三四の五六七八", numbers(U"03-1234-5678"));
  ASSERT_EQUALS(U"ゼロ一九七の三四の二四九八", numbers(U"0197(34)2498"));
  ASSERT_EQUALS(U"三点一パーセント、二十一・二十二日、三・十一", numbers(U"3・1%、21・22日、3・11"));
  ASSERT_EQUALS(U"W杯二千二十二", numbers(U"W杯2022"));
  return true;
}

REGISTER_TEST(numbers_ja_pipeline_test) {
  // Full-width digits and signs, square units, and a full-width dash between numbers
  ASSERT_EQUALS(U"平均は七十二万二千五百五十円で、三点一パーセント増、六メートル。",
                verbalize("ja", U"平均は７２万２５５０円で、３・１％増、６㍍。"));
  ASSERT_EQUALS(U"チームは二対一で勝った", verbalize("ja", U"チームは２―１で勝った"));
  ASSERT_EQUALS(U"CX イコール東映、さん(二十八)=JA職員=と、サン=ジル、VR かける三D",
                verbalize("ja", U"CX＝東映、さん（２８）＝ＪＡ職員＝と、サン＝ジル、VR×3D"));
  ASSERT_EQUALS(U"info アットマーク example ドット com", verbalize("ja", U"info@example.com"));
  return true;
}

REGISTER_TEST(numbers_ja_corpus_review_test) {
  ASSERT_EQUALS(U"二千六年二月、二十三日午前九時から午後五時、昨夜から今朝",
                numbers(U"06年2月、23日午前9時~午後5時、昨夜~今朝"));
  ASSERT_EQUALS(U"三丁目一の一、郵便番号一〇三の〇〇〇一", numbers(U"3丁目1-1、〒103-0001"));
  ASSERT_EQUALS(U"四点一八ポイント、八点二万キロメートル、一グラム十一円", numbers(U"4・18ポイント、8.2万km、1g11円"));
  ASSERT_EQUALS(U"満腹 アンド 満足、コロナ禍 プラス 大雪、山王工業対湘北",
                numbers(U"満腹 & 満足、コロナ禍 + 大雪、山王工業vs湘北"));
  ASSERT_EQUALS(U"ナンバーワン、α七四、数パーセント、セカンド", numbers(U"No.1、α7Ⅳ、数%、2nd"));
  ASSERT_EQUALS(U"虫アンド糞、七から十センチ、十五から十七日、五千ウォン(約五百四十二円)、PD十八ワット",
                numbers(U"虫&糞、七~十センチ、十五~十七日、5000W(約542円)、PD18W"));
  ASSERT_EQUALS(U"千九百八十九年、おつまみプラスライス、人気ナンバーワン、五月三十日から来年",
                numbers(U"一九八九年、おつまみ+ライス、人気NO1、5月30日~来年"));
  return true;
}

// Conventions of the blind dev readers (2026-12-03)
REGISTER_TEST(numbers_ja_blind_readers_test) {
  ASSERT_EQUALS(U"ISBN 四-〇九-二五九〇六六-〇、〇〇七", numbers(U"ISBN 4-09-259066-0、007"));
  ASSERT_EQUALS(U"千九百八十年デビュー、二千十年から二千十一年", numbers(U"'80デビュー、'10-'11"));
  ASSERT_EQUALS(U"九月十四日から十八日、千八百四十五年から千八百七十九年、七十度から九十度",
                numbers(U"9月14日 - 18日、1845年 -1879年、70°~90°"));
  ASSERT_EQUALS(U"Windows 八/八点一、iPhone 八/八 Plus、五月十七日", numbers(U"Windows 8/8.1、iPhone 8/8 Plus、5/17"));
  ASSERT_EQUALS(U"-千九百八十年代-、「ERO -二千十二 version-」、マイナス十度",
                numbers(U"-1980年代-、「ERO -2012 version-」、-10℃"));
  ASSERT_EQUALS(U"α七S 三、Xperia 一 二、三, 四十二、Part 二", numbers(U"α7S III、Xperia 1 II、III, 42、Part II"));
  ASSERT_EQUALS(U"八十年代、MP零二、火から土、月曜から金曜、午後四時から六時、華氏マイナス四十度",
                numbers(U"'80年代、MP02、火~土、月曜 - 金曜、午後4~6時、-40°F"));
  ASSERT_EQUALS(U"w w w ドット hkc 二十二 ドット com スラッシュ 二万三千六百五十六",
                verbalize("ja", U"http://www.hkc22.com/23656"));
  ASSERT_EQUALS(U"(十一月十六日から十一月二十二日)", numbers(U"(11/16-11/22)"));
  ASSERT_EQUALS(U"TOTAL六百六十二プラス百二十、一プラス二イコール三", numbers(U"TOTAL662+120、1+2=3"));
  ASSERT_EQUALS(U"(七十六メートル)、二百三十 W Road", numbers(U"(76 m)、230 W Road"));
  ASSERT_EQUALS(U"(十分の九点五)", numbers(U"(9.5/10)"));
  ASSERT_EQUALS(U"一点十二点十三点零、八点二点四、v一点二点三", numbers(U"1.12.13.0、8.2.4、v1.2.3"));
  ASSERT_EQUALS(U"九億六千万ドル、一点五万ドル", numbers(U"$9億6,000万ドル、$1.5万"));
  ASSERT_EQUALS(U"J一一二〇プラス〇六四一、SGR 一九三五プラス二一五四", numbers(U"J1120+0641、SGR 1935+2154"));
  ASSERT_EQUALS(U"ページ十七、百八十三ページから百八十四ページ、P二", numbers(U"P.17、pp.183-184、P2"));
  ASSERT_EQUALS(U"二十七日から二十八日、一月から三月、二千十四年から二千十八年、五から十日間、五から十年",
                numbers(U"27~28日、1-3月、2014~18年、5~10日間、5-10年"));
  ASSERT_EQUALS(U"ブラックオプス 三、鉄(三)、二.四十九、ストリートファイターツー、Fafnir 二、XX社、(Intef II)",
                numbers(U"ブラックオプス III、鉄(III)、II.49、ストリートファイターII、Fafnir II、XX社、(Intef II)"));
  ASSERT_EQUALS(U"ツーウェイ、ワンツーフィニッシュ、七月三日、第二帖、三時二分、一万円、十秒零四、十万",
                numbers(U"2ウェイ、1-2フィニッシュ、07月03日、第02帖、0302時、1万0000円、10秒04、10.0万"));
  ASSERT_EQUALS(U"一千万人、六万一千円、千円", numbers(U"1000万人、6万1000円、1000円"));
  ASSERT_EQUALS(U"マグニチュード七点零、華氏九十五度、十平方キロメートル、一メートル九十七センチメートル、三百馬力",
                numbers(U"M7・0、95 F、10平方km、1m97cm、300ps"));
  ASSERT_EQUALS(U"五百円からと、二十四日からとなる、九時三十分から正午、五百円~、水曜日から土曜日",
                numbers(U"500円~と、24日~となる、9時30分~正午、500円~、水曜日〜土曜日"));
  ASSERT_EQUALS(U"デルタ 二十四、二オメガ、ラムダと、α七S、αシリーズ、α-STATION",
                numbers(U"Δ 24、2ω、λと、α7S、αシリーズ、α-STATION"));
  ASSERT_EQUALS(U"ファースト Single、セブンスアルバム、トゥエンティフィフス、トゥエンティエス、100th",
                numbers(U"1st Single、7thアルバム、25th、20th、100th"));
  ASSERT_EQUALS(U"L -二十九、APQ -百二十開発、気温 マイナス五度", numbers(U"L -29、APQ -120開発、気温 -5℃"));
  ASSERT_EQUALS(U"浜松町二の四の一、目黒区八雲一の一の一に、足立区千住三の九十二、区で三対一で",
                numbers(U"浜松町2 -4-1、目黒区八雲1 -1-1に、足立区千住3-92、区で3-1で"));
  ASSERT_EQUALS(U"締切:二月二十八日、発売日:二千七年九月二十日", numbers(U"締切:2/28、発売日:2007.09.20"));
  ASSERT_EQUALS(U"nikkansport ドット com アットマーク mobile", verbalize("ja", U"nikkansport.com @ mobile"));
  ASSERT_EQUALS(U"N四十三度、三百六十度VR、北緯二十一度五十四分零秒、東経百三十五度二十二分五十秒",
                numbers(U"N43°、360°VR、北緯21°54'00、東経135°22'50\""));
  ASSERT_EQUALS(U"千九百八十年代、六十年代 Dream、七十年代、T四百九十s、TOKYO二千二十s、三点零秒",
                numbers(U"1980s、60's Dream、'70s、T490s、TOKYO2020s、3.0s"));
  ASSERT_EQUALS(U"Wiley アンド Sons、馬場アンド ジャンボ、Q&A", verbalize("ja", U"Wiley & Sons、馬場& ジャンボ、Q&A"));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_ja_review_test) {
  ASSERT_EQUALS(U"十点零五パーセント", verbalize("ja", U"10.05%"));
  ASSERT_EQUALS(U"五マイナス三イコール二", verbalize("ja", U"5 - 3 = 2"));
  ASSERT_EQUALS(U"一マイナス二イコールマイナス一", verbalize("ja", U"1 - 2 = -1"));
  ASSERT_EQUALS(U"A 対 B", verbalize("ja", U"A vs. B"));
  ASSERT_EQUALS(U"一点五倍, 三かける四, 零x一F", verbalize("ja", U"1.5x, 3x4, 0x1F"));
  ASSERT_EQUALS(U"零点五", verbalize("ja", U".5"));
  ASSERT_EQUALS(U"気温はプラス三度です。", verbalize("ja", U"気温は+3℃です。"));
  ASSERT_EQUALS(U"Oslo マイナス七度, マイナス五ユーロ", verbalize("ja", U"Oslo -7°C, -€5"));
  ASSERT_EQUALS(U"十時、十時、十二時三十分", verbalize("ja", U"10:00h、10.00h、12h30"));
  ASSERT_EQUALS(U"五分三十秒、六'二\"", verbalize("ja", U"5'30\"、6'2\""));
  ASSERT_EQUALS(U"千九百九十-二千年代", verbalize("ja", U"1990–2000s"));
  ASSERT_EQUALS(U"Boeing 七百三十七-八百", verbalize("ja", U"Boeing 737-800"));
  ASSERT_EQUALS(U"五から十ユーロ", verbalize("ja", U"€5-10"));
  return true;
}

// A dotted date with its year last, day first; not two decimals
REGISTER_TEST(numbers_ja_dotted_date_test) {
  ASSERT_EQUALS(U"二千二十年五月十二日", verbalize("ja", U"12.05.2020"));
  return true;
}

// No number has two decimal points: 2.000.000 is grouped
REGISTER_TEST(numbers_ja_dotted_thousands_test) {
  ASSERT_EQUALS(U"二百万", verbalize("ja", U"2.000.000"));
  return true;
}

// A spaced dash between percentages is a range
REGISTER_TEST(numbers_ja_percent_range_test) {
  ASSERT_EQUALS(U"五十パーセントから七十パーセント", verbalize("ja", U"50% - 70%"));
  return true;
}

REGISTER_TEST(numbers_ja_symbol_test) {
  ASSERT_EQUALS(U"対象は年齢大なりイコール十八 の方に限ります。", verbalize("ja", U"対象は年齢 ≥ 18 の方に限ります。"));
  // Comparison signs after a name, as in an equation
  ASSERT_EQUALS(U"x 大なり五", verbalize("ja", U"x > 5"));
  // ¢ after a number reads as セント
  ASSERT_EQUALS(U"五十セントです", verbalize("ja", U"50¢です"));
  return true;
}

REGISTER_TEST(numbers_ja_number_sign_test) {
  // # before a number reads as ナンバー
  ASSERT_EQUALS(U"チケットナンバー千二百三十四", verbalize("ja", U"チケット#1234"));
  // A hyphenated code after it reads digit by digit, not as a minus
  ASSERT_EQUALS(U"ナンバー二ゼロ二六の七七", verbalize("ja", U"#2026-77"));
  return true;
}

// A spaced comparison after kanji, a key combination, a duration before 分, and a code after No. and a space
REGISTER_TEST(numbers_ja_reverb_pass_test) {
  ASSERT_EQUALS(U"対象は年齢大なりイコール十八 の方です。", verbalize("ja", U"対象は年齢 ≥ 18 の方です。"));
  ASSERT_EQUALS(U"Ctrl プラス Cでコピーします。", verbalize("ja", U"Ctrl+Cでコピーします。"));
  ASSERT_EQUALS(U"動画の長さは四十八分十二秒です。", verbalize("ja", U"動画の長さは48:12分です。"));
  ASSERT_EQUALS(U"ナンバー二ゼロ二六のゼロ四一七の件です。", verbalize("ja", U"No. 2026-0417の件です。"));
  return true;
}

} // namespace verbalis::test
