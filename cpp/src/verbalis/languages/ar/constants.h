#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/normalize.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::ar {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::Fractions;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::steps::Characters;
using ::verbalis::text::Keys;

// The default classes, and the Arabic-Indic and Persian digits and marks written as ASCII, which the numbers read:
// ٢٠٢٢ -> 2022, ٦٫٥ -> 6.5, ٤٠٪ -> 40%
inline const Characters kCharacters = {
  {U"…",                          U"..."}, // Ellipsis
  {U"«»„“”‟˝",                    U"\""},  // Quotes
  {U"‘’‚‛´`ʼ",                    U"'"},   // Apostrophes
  {U"\u200b\u200c\u200d\ufeff", U""},   // Invisible: zero-width space, non-joiner, joiner, byte order mark
  {U"\u2066\u2067\u2068\u2069", U""}, // Direction isolates: 110 كلغ with a pop isolate between
  {U"٠۰", U"0"}, {U"١۱", U"1"}, {U"٢۲", U"2"}, {U"٣۳", U"3"}, {U"٤۴", U"4"},
  {U"٥۵", U"5"}, {U"٦۶", U"6"}, {U"٧۷", U"7"}, {U"٨۸", U"8"}, {U"٩۹", U"9"},
  {U"٫", U"."}, {U"٬", U","}, {U"٪", U"%"}
};

// Cardinals in the pause form, which drops the case endings: the form that counts a masculine noun, then a feminine one
inline constexpr std::array<std::u32string_view, 11> kOnes = {
  U"صفر", U"واحد", U"اثنان", U"ثلاثة", U"أربعة", U"خمسة", U"ستة", U"سبعة", U"ثمانية", U"تسعة", U"عشرة"
};
inline constexpr std::array<std::u32string_view, 11> kFeminineOnes = {
  U"صفر", U"واحدة", U"اثنتان", U"ثلاث", U"أربع", U"خمس", U"ست", U"سبع", U"ثماني", U"تسع", U"عشر"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"عشرون", U"ثلاثون", U"أربعون", U"خمسون", U"ستون", U"سبعون", U"ثمانون", U"تسعون"
};

inline constexpr std::array<std::u32string_view, 10> kHundreds = {
  U"", U"مائة", U"مئتان", U"ثلاثمائة", U"أربعمائة", U"خمسمائة", U"ستمائة", U"سبعمائة", U"ثمانمائة", U"تسعمائة"
};

// The forms of a noun after a number: one (1, and 100 and up), two, few (3 to 10), many (11 to 99, the accusative
// singular); a feminine noun takes the other form of 3 to 10 (ثلاث دقائق)
struct Noun {
  std::u32string one;
  std::u32string two;
  std::u32string few;
  std::u32string many;
  bool feminine;
};

// The scales of the cardinals, largest first
inline const std::vector<std::pair<uint64_t, Noun>> kCardinalScales = {
  {1000000000000ULL, {U"تريليون", U"تريليونان", U"تريليونات", U"تريليونا", false}},
  {1000000000ULL, {U"مليار", U"ملياران", U"مليارات", U"مليارا", false}},
  {1000000ULL, {U"مليون", U"مليونان", U"ملايين", U"مليونا", false}},
  {1000ULL, {U"ألف", U"ألفان", U"آلاف", U"ألفا", false}}
};

// Scales written after a number, in any of their forms: the number decides the form (3 مليون: ثلاثة ملايين)
inline const std::unordered_map<std::u32string, Noun> kScales = [] {
  std::unordered_map<std::u32string, Noun> scales;
  for (const auto& [value, noun] : kCardinalScales) {
    for (const auto& form : {noun.one, noun.few, noun.many, noun.many.substr(0, noun.many.size() - 1) + U"ًا",
                             noun.many + U"ً"}) {
      scales.emplace(form, noun);
    }
  }
  scales.emplace(U"ترليون", kCardinalScales[0].second);
  const Noun billion = {U"بليون", U"بليونان", U"بلايين", U"بليونا", false}; // The older name of the milliard
  scales.emplace(billion.one, billion);
  scales.emplace(billion.few, billion);
  return scales;
}();

inline const Noun kDollar = {U"دولار", U"دولاران", U"دولارات", U"دولارا", false};
inline const Noun kEuro = {U"يورو", U"يورو", U"يورو", U"يورو", false};
inline const Noun kPound = {U"جنيه إسترليني", U"جنيهان إسترلينيان", U"جنيهات إسترلينية", U"جنيها إسترلينيا", false};
inline const Noun kCent = {U"سنت", U"سنتان", U"سنتات", U"سنتا", false};

// Currencies: symbols, codes, and the nouns of the common ones in the forms written after a number
inline const std::unordered_map<std::u32string, Noun> kCurrencies = {
  {U"¢", kCent},
  {U"$", kDollar}, {U"USD", kDollar}, {U"€", kEuro}, {U"EUR", kEuro}, {U"£", kPound}, {U"GBP", kPound},
  {U"دولار", kDollar}, {U"دولارات", kDollar}, {U"دولارا", kDollar}, {U"دولارًا", kDollar}, {U"دولاراً", kDollar},
  {U"يورو", kEuro},
  {U"ريال", {U"ريال", U"ريالان", U"ريالات", U"ريالا", false}},
  {U"درهم", {U"درهم", U"درهمان", U"دراهم", U"درهما", false}},
  {U"دينار", {U"دينار", U"ديناران", U"دنانير", U"دينارا", false}},
  {U"جنيه", {U"جنيه", U"جنيهان", U"جنيهات", U"جنيها", false}},
  {U"دج", {U"دينار جزائري", U"ديناران جزائريان", U"دنانير جزائرية", U"دينارا جزائريا", false}},
  {U"ل.ل.", {U"ليرة لبنانية", U"ليرتان لبنانيتان", U"ليرات لبنانية", U"ليرة لبنانية", true}}
};

// The currency signs written before an amount, also after a prefix: و$5
inline constexpr std::u32string_view kCurrencySigns = U"$€£";

inline const Noun kKilometre = {U"كيلومتر", U"كيلومتران", U"كيلومترات", U"كيلومترا", false};
inline const Noun kMetre = {U"متر", U"متران", U"أمتار", U"مترا", false};
inline const Noun kCentimetre = {U"سنتيمتر", U"سنتيمتران", U"سنتيمترات", U"سنتيمترا", false};
inline const Noun kMillimetre = {U"مليمتر", U"مليمتران", U"مليمترات", U"مليمترا", false};
inline const Noun kKilogram = {U"كيلوغرام", U"كيلوغرامان", U"كيلوغرامات", U"كيلوغراما", false};
inline const Noun kGram = {U"غرام", U"غرامان", U"غرامات", U"غراما", false};
inline const Noun kSquareKilometre = {U"كيلومتر مربع", U"كيلومتران مربعان", U"كيلومترات مربعة", U"كيلومترا مربعا",
                                      false};
inline const Noun kSquareMetre = {U"متر مربع", U"متران مربعان", U"أمتار مربعة", U"مترا مربعا", false};
inline const Noun kCelsius = {U"درجة مئوية", U"درجتان مئويتان", U"درجات مئوية", U"درجة مئوية", true};
inline const Noun kSpeed = {U"كيلومتر في الساعة", U"كيلومتران في الساعة", U"كيلومترات في الساعة",
                            U"كيلومترا في الساعة", false};

inline const Noun kKilobyte = {U"كيلوبايت", U"كيلوبايت", U"كيلوبايت", U"كيلوبايت", false};
inline const Noun kMilligram = {U"مليغرام", U"مليغرامان", U"مليغرامات", U"مليغراما", false};
inline const Noun kMicrogram = {U"ميكروغرام", U"ميكروغرامان", U"ميكروغرامات", U"ميكروغراما", false};
inline const Noun kMillilitre = {U"مليلتر", U"مليلتران", U"مليلترات", U"مليلترا", false};

// Millimetres of mercury, which the blind readers keep in one form: سبعون مليمتر زئبق
inline const Noun kMercury = {U"مليمتر زئبق", U"مليمتر زئبق", U"مليمتر زئبق", U"مليمتر زئبق", false};

inline const std::unordered_map<std::u32string, Noun> kUnits = {
  {U"mAh", {U"ميلي أمبير ساعة", U"ميلي أمبير ساعة", U"ميلي أمبير ساعة", U"ميلي أمبير ساعة", false}},
  {U"x", {U"مرة", U"مرتان", U"مرات", U"مرة", true}},
  {U"كم", kKilometre},      {U"كلم", kKilometre},      {U"km", kKilometre},
  {U"م", kMetre},           {U"m", kMetre},
  {U"سم", kCentimetre},     {U"cm", kCentimetre},
  {U"مم", kMillimetre},     {U"ملم", kMillimetre},     {U"mm", kMillimetre},
  {U"كغ", kKilogram},       {U"كلغ", kKilogram},       {U"كجم", kKilogram},  {U"kg", kKilogram},
  {U"غ", kGram},            {U"غم", kGram},            {U"g", kGram},
  {U"كم²", kSquareKilometre}, {U"كم2", kSquareKilometre}, {U"كم 2", kSquareKilometre}, {U"km²", kSquareKilometre},
  {U"م²", kSquareMetre},    {U"م2", kSquareMetre},     {U"m²", kSquareMetre},
  {U"°C", kCelsius},        {U"° C", kCelsius},        {U"°م", kCelsius},       {U"° م", kCelsius},      {U"°س", kCelsius},
  {U"°F", {U"درجة فهرنهايت", U"درجتان فهرنهايت", U"درجات فهرنهايت", U"درجة فهرنهايت", true}},
  {U"s", {U"ثانية", U"ثانيتان", U"ثوان", U"ثانية", true}}, {U"h", {U"ساعة", U"ساعتان", U"ساعات", U"ساعة", true}},
  {U"min", {U"دقيقة", U"دقيقتان", U"دقائق", U"دقيقة", true}},
  {U"ha", {U"هكتار", U"هكتاران", U"هكتارات", U"هكتارا", false}},
  {U"°", {U"درجة", U"درجتان", U"درجات", U"درجة", true}},
  {U"كم/س", kSpeed},        {U"km/h", kSpeed},
  {U"ميغاواط", {U"ميغاواط", U"ميغاواط", U"ميغاواط", U"ميغاواط", false}},
  {U"MW", {U"ميغاواط", U"ميغاواط", U"ميغاواط", U"ميغاواط", false}},
  {U"GB", {U"غيغابايت", U"غيغابايت", U"غيغابايت", U"غيغابايت", false}},
  {U"KB", kKilobyte},       {U"kB", kKilobyte},
  {U"MB", {U"ميغابايت", U"ميغابايت", U"ميغابايت", U"ميغابايت", false}},
  {U"TB", {U"تيرابايت", U"تيرابايت", U"تيرابايت", U"تيرابايت", false}},
  {U"mg", kMilligram},      {U"ملغ", kMilligram},      {U"ملغم", kMilligram},
  {U"µg", kMicrogram},      {U"μg", kMicrogram},       {U"ml", kMillilitre},    {U"mL", kMillilitre},
  {U"K", {U"كلفن", U"كلفنان", U"كلفنات", U"كلفنا", false}},
  {U"dB", {U"ديسيبل", U"ديسيبلان", U"ديسيبلات", U"ديسيبلا", false}},
  {U"px", {U"بكسل", U"بكسلان", U"بكسلات", U"بكسلا", false}},
  {U"mmHg", kMercury},      {U"mm Hg", kMercury},      {U"مم زئبق", kMercury},    {U"ملم زئبق", kMercury},
  {U"ك.ف", {U"كيلوفولت", U"كيلوفولتان", U"كيلوفولتات", U"كيلوفولتا", false}}
};

// Eras written after a year: 1445 هـ, 2022م
inline const std::unordered_map<std::u32string, std::u32string> kEras = {{U"هـ", U"هجري"}, {U"ه", U"هجري"}, {U"م", U"ميلادي"}, {U"مـ", U"ميلادي"}, {U"ق.", U"قبل الميلاد"}, {U"ق.م", U"قبل الميلاد"}};

// Eras written out after a year, which no number counts: عام 1431 هجرية
inline const std::unordered_set<std::u32string> kEraWords = {U"هجرية", U"ميلادية"};

inline const Noun kMinute = {U"دقيقة", U"دقيقتان", U"دقائق", U"دقيقة", true};

inline const Fractions kFractions = {
  {{1, 2}, U"نصف"}, {{1, 3}, U"ثلث"}, {{2, 3}, U"ثلثان"}, {{1, 4}, U"ربع"}, {{3, 4}, U"ثلاثة أرباع"}
};

// The hours of a clock, as feminine ordinals: 14:30, الرابعة عشرة والنصف
inline constexpr std::array<std::u32string_view, 25> kHours = {
  U"الثانية عشرة", U"الواحدة", U"الثانية", U"الثالثة", U"الرابعة", U"الخامسة", U"السادسة", U"السابعة", U"الثامنة",
  U"التاسعة", U"العاشرة", U"الحادية عشرة", U"الثانية عشرة", U"الثالثة عشرة", U"الرابعة عشرة", U"الخامسة عشرة",
  U"السادسة عشرة", U"السابعة عشرة", U"الثامنة عشرة", U"التاسعة عشرة", U"العشرين", U"الحادية والعشرين",
  U"الثانية والعشرين", U"الثالثة والعشرين", U"الرابعة والعشرين"
};

// Words a time follows, which the reading doesn't repeat: الساعة 14:30
inline const std::unordered_set<std::u32string> kClockWords = {
  U"الساعة", U"الساعه", U"سا", U"س", U"للساعة", U"بالساعة", U"والساعة"
};

// Ordinals, which a number after a noun it ranks reads as: الذكرى 61, الجولة الـ3, القرن 21
inline constexpr std::array<std::u32string_view, 11> kOrdinals = {
  U"", U"الأول", U"الثاني", U"الثالث", U"الرابع", U"الخامس", U"السادس", U"السابع", U"الثامن", U"التاسع", U"العاشر"
};
inline constexpr std::array<std::u32string_view, 11> kFeminineOrdinals = {
  U"", U"الأولى", U"الثانية", U"الثالثة", U"الرابعة", U"الخامسة", U"السادسة", U"السابعة", U"الثامنة", U"التاسعة",
  U"العاشرة"
};

// The ordinals of a list mark: 3., ثالثًا
inline constexpr std::array<std::u32string_view, 11> kListOrdinals = {
  U"", U"أولًا", U"ثانيًا", U"ثالثًا", U"رابعًا", U"خامسًا", U"سادسًا", U"سابعًا", U"ثامنًا", U"تاسعًا", U"عاشرًا"
};

// Nouns a number after which ranks: masculine, then feminine
inline const std::unordered_set<std::u32string> kRankedNouns = {
  U"القرن", U"المؤتمر", U"الموقع", U"الأسبوع", U"الفصل", U"البند", U"الموسم", U"المركز", U"العدد",
  U"الجزء", U"الشكل", U"الاجتماع", U"اللواء"
};
inline const std::unordered_set<std::u32string> kFeminineRankedNouns = {
  U"الذكرى", U"الجولة", U"الطبعة", U"النسخة", U"الحلقة", U"المرحلة", U"البطولة", U"الدورة",
  U"المرتبة", U"الصورة", U"الخطة", U"الطريقة"
};

// Feminine nouns whose ordinals the corpus reads in the nominative: في الدقيقة 89, التاسعة والثمانون
inline const std::unordered_set<std::u32string> kNominativeRankedNouns = {U"الدقيقة", U"المادة", U"القناة"};

// 1950s: الخمسينيات, by the tens digit of the decade; also with the و of the next one written onto it (1830sو 1840s)
inline const Keys kDecadeSuffixes = {U"s", U"sو"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};
inline constexpr std::array<std::u32string_view, 10> kDecades = {
  U"", U"", U"عشرينيات", U"ثلاثينيات", U"أربعينيات", U"خمسينيات", U"ستينيات", U"سبعينيات", U"ثمانينيات", U"تسعينيات"
};

// Words a score follows: بنتيجة 3-1, بنتيجة 3/1
inline const std::unordered_set<std::u32string> kScoreWords = {U"بنتيجة", U"نتيجة", U"بالنتيجة", U"النتيجة"};

// Verbs a vote follows, maybe after their subject: صوت البرلمان 22-15, اثنين وعشرين مقابل خمسة عشر
inline const std::unordered_set<std::u32string> kVoteWords = {U"صوت", U"صوتت", U"وصوت", U"وصوتت"};

// Names a number after a hyphen belongs to, which isn't a minus: كوفيد -19, روسيا -1
// Feminine plurals of places a count in brackets after their names agrees with: ولايات نزوى (7): سبع
inline const std::unordered_set<std::u32string> kFemininePlaces = {
  U"ولايات", U"الولايات", U"مدن", U"المدن", U"دول", U"الدول", U"مناطق", U"المناطق", U"محافظات", U"المحافظات",
  U"بلديات", U"البلديات", U"قرى", U"القرى"
};

// Plurals a list of numbers after them numbers, as feminine ordinals: الأهداف 4 و5, الرابعة والخامسة
inline const std::unordered_set<std::u32string> kListedPlurals = {
  U"الأهداف", U"الحلقات", U"المواد", U"الفقرات", U"البنود", U"الفصول", U"الأبواب"
};

// Nouns a Roman numeral numbers, even a single letter: العامل V, العاملين XI وXIII
inline const std::unordered_set<std::u32string> kFactorWords = {U"العامل", U"العاملين", U"العاملان", U"والعامل"};

inline const std::unordered_set<std::u32string> kCodeNames = {
  U"كوفيد", U"روسيا", U"هواسونغ", U"إف", U"إس", U"شنتشو", U"سخالين", U"مينسك", U"بي", U"سو", U"ميغ", U"تي", U"إيه"
};

inline const std::vector<std::u32string> kMonths = {
  U"يناير", U"فبراير", U"مارس", U"أبريل", U"مايو", U"يونيو",
  U"يوليو", U"أغسطس", U"سبتمبر", U"أكتوبر", U"نوفمبر", U"ديسمبر"
};

// The Hijri months, after the day of a date with هـ (1437/10/14 هـ): الرابع عشر من شوال
inline const std::vector<std::u32string> kHijriMonths = {
  U"محرم", U"صفر", U"ربيع الأول", U"ربيع الآخر", U"جمادى الأولى", U"جمادى الآخرة",
  U"رجب", U"شعبان", U"رمضان", U"شوال", U"ذي القعدة", U"ذي الحجة"
};

// The first words of the months a day comes before, which it ranks: 7 أغسطس, السابع من أغسطس. The Egyptian,
// Levantine and Maghrebi names, and the Hijri ones.
inline const std::unordered_set<std::u32string> kMonthWords = {
  U"يناير", U"فبراير", U"مارس", U"أبريل", U"ابريل", U"إبريل", U"مايو", U"يونيو", U"يوليو", U"أغسطس", U"اغسطس",
  U"سبتمبر", U"أكتوبر", U"اكتوبر", U"نوفمبر", U"ديسمبر", U"كانون", U"شباط", U"آذار", U"اذار", U"نيسان", U"أيار", U"ايار", U"حزيران",
  U"تموز", U"آب", U"أيلول", U"ايلول", U"تشرين", U"جانفي", U"فيفري", U"أفريل", U"ماي", U"جوان", U"جويلية", U"أوت",
  U"محرم", U"ربيع", U"جمادى", U"رجب", U"شعبان", U"رمضان", U"شوال", U"ذو", U"ذي"
};

// Letters that stand for variables in an equation: ص-1, (2 ص -1)
inline const std::unordered_set<std::u32string> kVariables = {U"س", U"ص", U"ع"};

// The days of the week, which a day of the month may follow alone: يومه الأربعاء 3, الثالث
inline const std::unordered_set<std::u32string> kWeekdays = {
  U"الأحد", U"الاحد", U"الاثنين", U"الإثنين", U"الثلاثاء", U"الأربعاء", U"الاربعاء", U"الخميس", U"الجمعة", U"السبت"
};

// Words a day and month written with a slash follow: يوم 14/6
inline const std::unordered_set<std::u32string> kDayWords = {U"يوم", U"بتاريخ", U"تاريخ"};

// Prefixes written onto a number: و2022, بـ20, الـ15, للـ3
inline const Keys kProclitics = {
  U"و", U"ف", U"ب", U"ل", U"ك", U"وب", U"ول", U"وك", U"فب", U"فل",
  U"ال", U"وال", U"فال", U"بال", U"كال", U"لل", U"وبال", U"ولل",
  U"بـ", U"لـ", U"كـ", U"وبـ", U"ولـ", U"الـ", U"والـ", U"فالـ", U"بالـ", U"للـ", U"وبالـ", U"وللـ"
};

// Words a number takes the genitive after, in which اثنان, the tens, and the duals end in ين: في عام ألفين وعشرين.
// Months are among them, for the year after them: مايو ألفين وأربعة وعشرين.
inline const std::unordered_set<std::u32string> kGovernors = {
  U"في", U"من", U"إلى", U"الى", U"على", U"عن", U"منذ", U"حتى", U"بعد", U"قبل", U"خلال", U"نحو", U"حوالي",
  U"حوالى", U"قرابة", U"عام", U"العام", U"لعام", U"سنة", U"لسنة", U"عامي", U"بين", U"مع", U"بنحو", U"بحوالي",
  U"لنحو", U"بنسبة", U"نسبة", U"دون", U"مدى", U"بمقدار", U"تجاوز", U"مقابل", U"يقارب", U"ناهز", U"يناهز",
  U"تحت",
  U"سالب", // The minus of a number, a noun in the construct with it: -38, سالب ثمانية وثلاثين
  U"بعمق", U"بدرجة", U"بدقة", U"بفارق", U"برصيد", U"بطول", U"بمعدل", U"بواقع", U"بحجم", // A measure with ب, in the construct: بعمق 32 كيلو, بعمق اثنين وثلاثين
  U"ب", U"بـ", U"ل", U"لـ", U"ك", U"كـ", U"وب", U"وبـ", U"ول", U"ولـ", U"فب", U"فل",
  U"بال", U"بالـ", U"لل", U"للـ", U"وبال", U"وبالـ", U"ولل", U"وللـ",
  U"يناير", U"فبراير", U"مارس", U"أبريل", U"مايو", U"يونيو", U"يوليو", U"أغسطس", U"سبتمبر", U"أكتوبر", U"نوفمبر",
  U"ديسمبر", U"شباط", U"آذار", U"اذار", U"نيسان", U"أيار", U"ايار", U"حزيران", U"تموز", U"آب", U"أيلول", U"الأول", U"الثاني"
};

// Nouns a number after which is in the construct with them, so in the genitive: بعدد 91, بعدد واحد وتسعين
inline const std::unordered_set<std::u32string> kConstructNouns = {
  U"عدد", U"بعدد", U"كل", U"ارتفاع", U"اجمالي", U"إجمالي", U"مبلغ", U"مجموع", U"فوز", U"عمق", U"طول", U"عرض", U"وزن",
  U"مدة", U"لمدة", U"بمدة", U"سرعة", U"بسرعة", U"مساحة", U"بمساحة", U"إعادة", U"مقتل", U"بمقتل", U"أصل",
  U"يوم", U"يومي", U"العمر", U"طريق", U"بحياة", U"بمبلغ", U"أرواح", U"لعدد", U"طيلة", U"لفترة",
  U"جانب", U"تصدير", U"وشراء", U"بإتلاف", U"أفضل", U"رقم", U"أحداث", U"وإصابة"
};

// Plurals of feminine nouns, which take the feminine form of 3 to 10 (سبع ساعات); a singular ending in ة is one too
inline const std::unordered_set<std::u32string> kFeminineNouns = {
  U"ساعات", U"سنوات", U"سنين", U"دقائق", U"ثوان", U"مرات", U"حالات", U"إصابات", U"دول", U"سيارات", U"طائرات",
  U"مدن", U"قرى", U"نساء", U"فتيات", U"طالبات", U"شركات", U"ولايات", U"محافظات", U"جولات", U"مباريات", U"ليال",
  U"بطائق", U"ضحايا", U"غرف", U"أسر", U"أخريات", U"دبابات", U"جرعات", U"مدارس", U"قذائف",
  U"عائلات", U"مواصفات", U"عربات", U"حملات", U"درجات", U"رصاصات", U"شاحنات", U"عمليات",
  U"مبادرات", U"آليات", U"مواجهات", U"صفقات", U"غارات", U"هجمات", U"ضربات", U"وفيات", U"سيدات",
  U"سرعات", U"حلقات", U"لغات", U"بنادق"
};

// Nouns a number counts, in the forms the number takes, from a table two models wrote and agreed on
inline const std::vector<Noun> kNouns = {
  {U"آلية", U"آليتان", U"آليات", U"آلية", true},
  {U"أساس", U"أساسان", U"أسس", U"أساسا", false},
  {U"أسبوع", U"أسبوعان", U"أسابيع", U"أسبوعا", false},
  {U"أسير", U"أسيران", U"أسرى", U"أسيرا", false},
  {U"ألف", U"ألفان", U"آلاف", U"ألفا", false},
  {U"أمر", U"أمران", U"أوامر", U"أمرا", false},
  {U"أنثى", U"أنثيان", U"إناث", U"أنثى", true},
  {U"إصابة", U"إصابتان", U"إصابات", U"إصابة", true},
  {U"إنش", U"إنشان", U"إنشات", U"إنشا", false},
  {U"اختبار", U"اختباران", U"اختبارات", U"اختبارا", false},
  {U"اسم", U"اسمان", U"أسماء", U"اسما", false},
  {U"امرأة", U"امرأتان", U"نساء", U"امرأة", true},
  {U"بت", U"بتان", U"بتات", U"بتا", false},
  {U"برج", U"برجان", U"أبراج", U"برجا", false},
  {U"برميل", U"برميلان", U"براميل", U"برميلا", false},
  {U"بطولة", U"بطولتان", U"بطولات", U"بطولة", true},
  {U"بلد", U"بلدان", U"بلاد", U"بلدا", false},
  {U"بلدة", U"بلدتان", U"بلدات", U"بلدة", true},
  {U"بلدية", U"بلديتان", U"بلديات", U"بلدية", true},
  {U"بليون", U"بليونان", U"بلايين", U"بليونا", false},
  {U"بناء", U"بناءان", U"أبنية", U"بناء", false},
  {U"بوصة", U"بوصتان", U"بوصات", U"بوصة", true},
  {U"تاريخ", U"تاريخان", U"تواريخ", U"تاريخا", false},
  {U"تريليون", U"تريليونان", U"تريليونات", U"تريليونا", false},
  {U"تقريب", U"تقريبان", U"تقريبات", U"تقريبا", false},
  {U"توقيت", U"توقيتان", U"توقيتات", U"توقيتا", false},
  {U"ثانية", U"ثانيتان", U"ثوان", U"ثانية", true},
  {U"جائزة", U"جائزتان", U"جوائز", U"جائزة", true},
  {U"جامعة", U"جامعتان", U"جامعات", U"جامعة", true},
  {U"جثة", U"جثتان", U"جثث", U"جثة", true},
  {U"جرام", U"جرامان", U"جرامات", U"جراما", false},
  {U"جريح", U"جريحان", U"جرحى", U"جريحا", false},
  {U"جريمة", U"جريمتان", U"جرائم", U"جريمة", true},
  {U"جزء", U"جزءان", U"أجزاء", U"جزءا", false},
  {U"جمعية", U"جمعيتان", U"جمعيات", U"جمعية", true},
  {U"جندي", U"جنديان", U"جنود", U"جنديا", false},
  {U"جنيه", U"جنيهان", U"جنيهات", U"جنيها", false},
  {U"جهاز", U"جهازان", U"أجهزة", U"جهازا", false},
  {U"حادث", U"حادثان", U"حوادث", U"حادثا", false},
  {U"حالة", U"حالتان", U"حالات", U"حالة", true},
  {U"حريق", U"حريقان", U"حرائق", U"حريقا", false},
  {U"حصان", U"حصانان", U"أحصنة", U"حصانا", false},
  {U"حلقة", U"حلقتان", U"حلقات", U"حلقة", true},
  {U"حين", U"حينان", U"أحيان", U"حينا", false},
  {U"خرق", U"خرقان", U"خروق", U"خرقا", false},
  {U"دائرة", U"دائرتان", U"دوائر", U"دائرة", true},
  {U"دبابة", U"دبابتان", U"دبابات", U"دبابة", true},
  {U"دراسة", U"دراستان", U"دراسات", U"دراسة", true},
  {U"درجة", U"درجتان", U"درجات", U"درجة", true},
  {U"درهم", U"درهمان", U"دراهم", U"درهما", false},
  {U"دقيقة", U"دقيقتان", U"دقائق", U"دقيقة", true},
  {U"دولار", U"دولاران", U"دولارات", U"دولارا", false},
  {U"دولة", U"دولتان", U"دول", U"دولة", true},
  {U"دونم", U"دونمان", U"دونمات", U"دونما", false},
  {U"دينار", U"ديناران", U"دنانير", U"دينارا", false},
  {U"ذكر", U"ذكران", U"ذكور", U"ذكرا", false},
  {U"رئيس", U"رئيسان", U"رؤساء", U"رئيسا", false},
  {U"راكب", U"راكبان", U"راكبين", U"راكبا", false},
  {U"رجل", U"رجلان", U"رجال", U"رجلا", false},
  {U"رحلة", U"رحلتان", U"رحلات", U"رحلة", true},
  {U"رطل", U"رطلان", U"أرطال", U"رطلا", false},
  {U"رياضي", U"رياضيان", U"رياضيين", U"رياضيا", false},
  {U"ريال", U"ريالان", U"ريالات", U"ريالا", false},
  {U"ساعة", U"ساعتان", U"ساعات", U"ساعة", true},
  {U"سجل", U"سجلان", U"سجلات", U"سجلا", false},
  {U"سجين", U"سجينان", U"سجناء", U"سجينا", false},
  {U"سرير", U"سريران", U"أسرة", U"سريرا", false},
  {U"سفينة", U"سفينتان", U"سفن", U"سفينة", true},
  {U"سنة", U"سنتان", U"سنوات", U"سنة", true},
  {U"سنتيمتر", U"سنتيمتران", U"سنتيمترات", U"سنتيمترا", false},
  {U"سيارة", U"سيارتان", U"سيارات", U"سيارة", true},
  {U"شاحنة", U"شاحنتان", U"شاحنات", U"شاحنة", true},
  {U"شارع", U"شارعان", U"شوارع", U"شارعا", false},
  {U"شجرة", U"شجرتان", U"أشجار", U"شجرة", true},
  {U"شخص", U"شخصان", U"أشخاص", U"شخصا", false},
  {U"شخصية", U"شخصيتان", U"شخصيات", U"شخصية", true},
  {U"شركة", U"شركتان", U"شركات", U"شركة", true},
  {U"شكل", U"شكلان", U"أشكال", U"شكلا", false},
  {U"شهر", U"شهران", U"أشهر", U"شهرا", false},
  {U"شهيد", U"شهيدان", U"شهداء", U"شهيدا", false},
  {U"شيكل", U"شيكلان", U"شواكل", U"شيكلا", false},
  {U"صاروخ", U"صاروخان", U"صواريخ", U"صاروخا", false},
  {U"صباح", U"صباحان", U"أصباح", U"صباحا", false},
  {U"صفحة", U"صفحتان", U"صفحات", U"صفحة", true},
  {U"صوت", U"صوتان", U"أصوات", U"صوتا", false},
  {U"صورة", U"صورتان", U"صور", U"صورة", true},
  {U"ضحية", U"ضحيتان", U"ضحايا", U"ضحية", true},
  {U"ضعف", U"ضعفان", U"أضعاف", U"ضعفا", false},
  {U"طائرة", U"طائرتان", U"طائرات", U"طائرة", true},
  {U"طالب", U"طالبان", U"طلاب", U"طالبا", false},
  {U"طالبة", U"طالبتان", U"طالبات", U"طالبة", true},
  {U"طفل", U"طفلان", U"أطفال", U"طفلا", false},
  {U"طلب", U"طلبان", U"طلبات", U"طلبا", false},
  {U"طلقة", U"طلقتان", U"طلقات", U"طلقة", true},
  {U"طن", U"طنان", U"أطنان", U"طنا", false},
  {U"ظهر", U"ظهران", U"أظهار", U"ظهرا", false},
  {U"عام", U"عامان", U"أعوام", U"عاما", false},
  {U"عامل", U"عاملان", U"عمال", U"عاملا", false},
  {U"عربة", U"عربتان", U"عربات", U"عربة", true},
  {U"عسكري", U"عسكريان", U"عسكريين", U"عسكريا", false},
  {U"عضو", U"عضوان", U"أعضاء", U"عضوا", false},
  {U"عقد", U"عقدان", U"عقود", U"عقدا", false},
  {U"عقدة", U"عقدتان", U"عقد", U"عقدة", true},
  {U"عمل", U"عملان", U"أعمال", U"عملا", false},
  {U"عملية", U"عمليتان", U"عمليات", U"عملية", true},
  {U"عنصر", U"عنصران", U"عناصر", U"عنصرا", false},
  {U"عنوان", U"عنوانان", U"عناوين", U"عنوانا", false},
  {U"عين", U"عينان", U"عيون", U"عينا", true},
  {U"عينة", U"عينتان", U"عينات", U"عينة", true},
  {U"غارة", U"غارتان", U"غارات", U"غارة", true},
  {U"غاية", U"غايتان", U"غايات", U"غاية", true},
  {U"غرام", U"غرامان", U"غرامات", U"غراما", false},
  {U"غرفة", U"غرفتان", U"غرف", U"غرفة", true},
  {U"فحص", U"فحصان", U"فحوص", U"فحصا", false},
  {U"فدان", U"فدانان", U"أفدنة", U"فدانا", false},
  {U"فرد", U"فردان", U"أفراد", U"فردا", false},
  {U"فرصة", U"فرصتان", U"فرص", U"فرصة", true},
  {U"فرع", U"فرعان", U"فروع", U"فرعا", false},
  {U"فرقة", U"فرقتان", U"فرق", U"فرقة", true},
  {U"فريق", U"فريقان", U"فرق", U"فريقا", false},
  {U"فلس", U"فلسان", U"فلوس", U"فلسا", false},
  {U"فلسطيني", U"فلسطينيان", U"فلسطينيين", U"فلسطينيا", false},
  {U"فيلم", U"فيلمان", U"أفلام", U"فيلما", false},
  {U"قتيل", U"قتيلان", U"قتلى", U"قتيلا", false},
  {U"قذيفة", U"قذيفتان", U"قذائف", U"قذيفة", true},
  {U"قرص", U"قرصان", U"أقراص", U"قرصا", false},
  {U"قرية", U"قريتان", U"قرى", U"قرية", true},
  {U"قضية", U"قضيتان", U"قضايا", U"قضية", true},
  {U"قطعة", U"قطعتان", U"قطع", U"قطعة", true},
  {U"كتاب", U"كتابان", U"كتب", U"كتابا", false},
  {U"كلفن", U"كلفنان", U"كلفنات", U"كلفنا", false},
  {U"كلمة", U"كلمتان", U"كلمات", U"كلمة", true},
  {U"كيلوجرام", U"كيلوجرامان", U"كيلوجرامات", U"كيلوجراما", false},
  {U"كيلوغرام", U"كيلوغرامان", U"كيلوغرامات", U"كيلوغراما", false},
  {U"كيلومتر", U"كيلومتران", U"كيلومترات", U"كيلومترا", false},
  {U"لاجئ", U"لاجئان", U"لاجئين", U"لاجئا", false},
  {U"لاعب", U"لاعبان", U"لاعبين", U"لاعبا", false},
  {U"لتر", U"لتران", U"لترات", U"لترا", false},
  {U"لغة", U"لغتان", U"لغات", U"لغة", true},
  {U"لوحة", U"لوحتان", U"لوحات", U"لوحة", true},
  {U"ليرة", U"ليرتان", U"ليرات", U"ليرة", true},
  {U"مؤسسة", U"مؤسستان", U"مؤسسات", U"مؤسسة", true},
  {U"مادة", U"مادتان", U"مواد", U"مادة", true},
  {U"ماش", U"ماشيان", U"مشاة", U"ماشيا", false},
  {U"مباراة", U"مباراتان", U"مباريات", U"مباراة", true},
  {U"مبنى", U"مبنيان", U"مبان", U"مبنى", false},
  {U"متر", U"متران", U"أمتار", U"مترا", false},
  {U"متسابق", U"متسابقان", U"متسابقين", U"متسابقا", false},
  {U"متظاهر", U"متظاهران", U"متظاهرين", U"متظاهرا", false},
  {U"متفرج", U"متفرجان", U"متفرجين", U"متفرجا", false},
  {U"متهم", U"متهمان", U"متهمين", U"متهما", false},
  {U"مجموعة", U"مجموعتان", U"مجموعات", U"مجموعة", true},
  {U"محافظة", U"محافظتان", U"محافظات", U"محافظة", true},
  {U"محطة", U"محطتان", U"محطات", U"محطة", true},
  {U"محل", U"محلان", U"محلات", U"محلا", false},
  {U"مخالفة", U"مخالفتان", U"مخالفات", U"مخالفة", true},
  {U"مدة", U"مدتان", U"مدد", U"مدة", true},
  {U"مدرسة", U"مدرستان", U"مدارس", U"مدرسة", true},
  {U"مدني", U"مدنيان", U"مدنيين", U"مدنيا", false},
  {U"مدينة", U"مدينتان", U"مدن", U"مدينة", true},
  {U"مراجعة", U"مراجعتان", U"مراجعات", U"مراجعة", true},
  {U"مرة", U"مرتان", U"مرات", U"مرة", true},
  {U"مرشح", U"مرشحان", U"مرشحين", U"مرشحا", false},
  {U"مركبة", U"مركبتان", U"مركبات", U"مركبة", true},
  {U"مركز", U"مركزان", U"مراكز", U"مركزا", false},
  {U"مريض", U"مريضان", U"مرضى", U"مريضا", false},
  {U"مستشفى", U"مستشفيان", U"مستشفيات", U"مستشفى", false},
  {U"مسكن", U"مسكنان", U"مساكن", U"مسكنا", false},
  {U"مشروع", U"مشروعان", U"مشاريع", U"مشروعا", false},
  {U"مصاب", U"مصابان", U"مصابين", U"مصابا", false},
  {U"معتقل", U"معتقلان", U"معتقلين", U"معتقلا", false},
  {U"مقاتل", U"مقاتلان", U"مقاتلين", U"مقاتلا", false},
  {U"مقارنة", U"مقارنتان", U"مقارنات", U"مقارنة", true},
  {U"مقاطعة", U"مقاطعتان", U"مقاطعات", U"مقاطعة", true},
  {U"مقعد", U"مقعدان", U"مقاعد", U"مقعدا", false},
  {U"مليار", U"ملياران", U"مليارات", U"مليارا", false},
  {U"مليمتر", U"مليمتران", U"مليمترات", U"مليمترا", false},
  {U"مليون", U"مليونان", U"ملايين", U"مليونا", false},
  {U"منتخب", U"منتخبان", U"منتخبات", U"منتخبا", false},
  {U"منزل", U"منزلان", U"منازل", U"منزلا", false},
  {U"منشأة", U"منشأتان", U"منشآت", U"منشأة", true},
  {U"منصب", U"منصبان", U"مناصب", U"منصبا", false},
  {U"منطقة", U"منطقتان", U"مناطق", U"منطقة", true},
  {U"منظمة", U"منظمتان", U"منظمات", U"منظمة", true},
  {U"مهاجر", U"مهاجران", U"مهاجرين", U"مهاجرا", false},
  {U"مواطن", U"مواطنان", U"مواطنين", U"مواطنا", false},
  {U"موسم", U"موسمان", U"مواسم", U"موسما", false},
  {U"موظف", U"موظفان", U"موظفين", U"موظفا", false},
  {U"موقع", U"موقعان", U"مواقع", U"موقعا", false},
  {U"ميدالية", U"ميداليتان", U"ميداليات", U"ميدالية", true},
  {U"ميغاواط", U"ميغاواطان", U"ميغاواطات", U"ميغاواطا", false},
  {U"ميل", U"ميلان", U"أميال", U"ميلا", false},
  {U"ميلاد", U"ميلادان", U"مواليد", U"ميلادا", false},
  {U"نائب", U"نائبان", U"نواب", U"نائبا", false},
  {U"ناخب", U"ناخبان", U"ناخبين", U"ناخبا", false},
  {U"نانومتر", U"نانومتران", U"نانومترات", U"نانومترا", false},
  {U"نتيجة", U"نتيجتان", U"نتائج", U"نتيجة", true},
  {U"نجم", U"نجمان", U"نجوم", U"نجما", false},
  {U"نزال", U"نزالان", U"نزالات", U"نزالا", false},
  {U"نسبة", U"نسبتان", U"نسب", U"نسبة", true},
  {U"نسخة", U"نسختان", U"نسخ", U"نسخة", true},
  {U"نسمة", U"نسمتان", U"نسمات", U"نسمة", true},
  {U"نصف", U"نصفان", U"أنصاف", U"نصفا", false},
  {U"نقطة", U"نقطتان", U"نقاط", U"نقطة", true},
  {U"هجرة", U"هجرتان", U"هجرات", U"هجرة", true},
  {U"هدف", U"هدفان", U"أهداف", U"هدفا", false},
  {U"هكتار", U"هكتاران", U"هكتارات", U"هكتارا", false},
  {U"وثيقة", U"وثيقتان", U"وثائق", U"وثيقة", true},
  {U"ورقة", U"ورقتان", U"أوراق", U"ورقة", true},
  {U"وزير", U"وزيران", U"وزراء", U"وزيرا", false},
  {U"وظيفة", U"وظيفتان", U"وظائف", U"وظيفة", true},
  {U"وفاة", U"وفاتان", U"وفيات", U"وفاة", true},
  {U"ولاية", U"ولايتان", U"ولايات", U"ولاية", true},
  {U"يورو", U"يوروان", U"يوروهات", U"يورو", false},
  {U"يوم", U"يومان", U"أيام", U"يوما", false}
};

// Forms of the nouns above which more often spell another word: أسرة (families, not beds), فرق (teams or units)
inline const std::unordered_set<std::u32string> kAmbiguousNouns = {U"أسرة", U"فرق"};

// The gender of each form of the nouns above, also the dual after a preposition; a singular before any other form
// (عقد, a decade, not the knots of عقدة)
inline const std::unordered_map<std::u32string, bool> kNounGenders = [] {
  std::unordered_map<std::u32string, bool> genders;
  for (const auto& noun : kNouns) {
    genders.emplace(noun.one, noun.feminine);
  }
  for (const auto& noun : kNouns) {
    for (const auto& form : {noun.two, noun.two.substr(0, noun.two.size() - 2) + U"ين", noun.few, noun.many}) {
      genders.emplace(form, noun.feminine);
    }
  }
  for (const auto& form : kAmbiguousNouns) {
    genders.erase(form);
  }
  return genders;
}();

// Words after a number which aren't the noun it counts: 13 ألفا من, 13 ألفا فقط
inline const std::unordered_set<std::u32string> kParticles = {
  U"من", U"في", U"إلى", U"الى", U"على", U"عن", U"مع", U"حتى", U"منذ", U"خلال", U"بين", U"أو", U"ثم", U"قد", U"لا",
  U"ما", U"كما", U"فقط", U"تقريبا", U"نحو", U"حوالي", U"عند", U"لدى", U"إلا", U"أن", U"إن", U"هي", U"هو", U"سنويا",
  U"يوميا", U"شهريا", U"أي", U"بعد", U"قبل"
};

// Words before a year, which no noun after it counts: عام 2000 قتل
inline const std::unordered_set<std::u32string> kYearWords = {
  U"عام", U"العام", U"لعام", U"بعام", U"سنة", U"السنة", U"لسنة", U"عامي", U"منذ"
};

// The genitive of the words of a number and its noun which have one: اثنان -> اثنين, عشرون -> عشرين
inline const std::unordered_map<std::u32string, std::u32string> kGenitives = {
  {U"اثنا", U"اثني"},     {U"اثنتا", U"اثنتي"},   {U"مئتا", U"مئتي"},   {U"عشرون", U"عشرين"},
  {U"ثلاثون", U"ثلاثين"}, {U"أربعون", U"أربعين"}, {U"خمسون", U"خمسين"},   {U"ستون", U"ستين"},
  {U"سبعون", U"سبعين"},   {U"ثمانون", U"ثمانين"}, {U"تسعون", U"تسعين"}
};

// Words of about, which a range after reads without من: بنحو 30-40
inline const std::unordered_set<std::u32string> kAboutWords = {
  U"نحو", U"بنحو", U"لنحو", U"حوالي", U"حوالى", U"بحوالي", U"قرابة", U"بقرابة", U"معدل", U"بمعدل"
};

// Words a range after reads without من, as the words lead to it already: عام 1940-1941, في 1944-1945, فترة (2008 - 2014)
inline const std::unordered_set<std::u32string> kRangeWords = {U"عام", U"في", U"فترة", U"الفترة"};

// Words of a range between years: بين 2012-2016, بين ألفين واثني عشر وألفين وستة عشر
inline const std::unordered_set<std::u32string> kBetweenWords = {U"بين", U"عامي", U"سنتي"};

// Starts of words of sport, which make a range of goals a score: فاز 2-1
inline const Keys kSportWords = {
  U"مبارا", U"المبارا", U"فوز", U"الفوز", U"بالفوز", U"فاز", U"تعادل", U"التعادل", U"هدف", U"أهداف", U"الأهداف",
  U"الدوري", U"دوري", U"كأس", U"منتخب", U"المنتخب", U"نادي", U"النادي", U"خسر", U"هزيم", U"الهزيم", U"شوط",
  U"الشوط", U"نتيجة", U"بنتيجة", U"تغلب", U"ملعب", U"الملعب", U"مونديال", U"المونديال", U"لاعب", U"اللاعب",
  U"اللقاء", U"ملاعب", U"بطولة", U"البطولة"
};

// Words a phone number follows, which reads digit by digit: فاكس 5661894
inline const std::unordered_set<std::u32string> kPhoneWords = {
  U"هاتف", U"الهاتف", U"فاكس", U"الفاكس", U"خلوي", U"جوال", U"الجوال", U"موبايل", U"تلفون", U"تليفون"
};

// 02-6260042, 0599-111984: an area code with a leading zero, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 4}, {6, 8}}, .separators = U"-", .leading_zero = true}
};

// What an amount is counted by after a slash: 80 كم/ساعة
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"ساعة", U"في الساعة"}, {U"سا", U"في الساعة"}, {U"كغ", U"لكل كيلوغرام"}, {U"كلغ", U"لكل كيلوغرام"},
  {U"s", U"في الثانية"}, {U"ث", U"في الثانية"}, {U"g", U"لكل غرام"}, {U"kg", U"لكل كيلوغرام"},
  {U"الساعة", U"في الساعة"}, {U"دقيقة", U"في الدقيقة"}, {U"لتر", U"لكل لتر"}, {U"ml", U"لكل مليلتر"},
  {U"m2", U"لكل متر مربع"}, {U"m²", U"لكل متر مربع"}, {U"كم2", U"لكل كيلومتر مربع"}, {U"كم²", U"لكل كيلومتر مربع"}
};

// 15/5/2024, 15-05-2024, 15.5.2024: with its year, and its era after it (6/1/2008م, 20/7/1400 هـ)
inline const DateFormat kDateFormat = {
  .separators = U"/-.", .boundaries = U".,/-", .short_year = false, .suffixes = {U"م", U"مـ", U"هـ", U"ه"}
};

inline const Notation kNotation = {
  .group_separators = U".,،", .decimal_separators = U".,،", .time_separators = U":.", .currencies = keys_of(kCurrencies),
  .scales = keys_of(kScales), .units = [] {
    Keys units = keys_of(kUnits);
    units.emplace_back(U"هـ");
    units.emplace_back(U"ه");
    units.emplace_back(U"ق.");
    units.emplace_back(U"ق.م");
    return units;
  }(),
  .fractions = true, .per = kPer, .whole_seconds = false,
  .code_cues = {U"رقم"},
  .duration_cues = {U"استمر", U"استغرق", U"مدة", U"مدته"},
  .duration_phrases = {U"استمرت ال", U"استمر ال", U"استغرق ال", U"استغرقت ال", U"مدة ال"},
  .minute_words = {U"دقيقة", U"دقائق"},
  .versions = {U"الإصدار", U"إصدار", U"النسخة", U"نسخة"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4.5/5
inline const Joiners kJoiners = {
  .point = U"نقطة", .dot = U"نقطة", .range = U" إلى ", .by = U"في", .score = U" مقابل ", .minus = U"سالب",
  .plus = U"زائد", .fraction = U" و", .half = U" ونصف", .rating = U"من"
};

using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::Readings;

// Between two letters or variables: A > B, س < ص
inline bool between_letters(const text::Context& context) {
  std::u32string before = context.before(), after = context.after();
  return !before.empty() && !after.empty() && text::unicode::isalpha(before.back()) &&
         text::unicode::isalpha(after.front());
}

// Between a Hijri year and the Gregorian one: 1405هـ/1985م, هجري الموافق ألف
inline bool after_hijri_year(const text::Context& context) {
  std::u32string before = context.before();
  return !before.empty() && text::unicode::isdigit(before[0]) && (before.ends_with(U"هـ") || before.ends_with(U'ه')) &&
         before_number(context);
}

// The same with a dash written onto the Gregorian year: 1421هـ -2001م; but not 1412هـ - 1992م, which its readers keep
inline bool before_hijri_dash_year(const text::Context& context) {
  return after_hijri_year(context) && !context.tail().empty() && text::unicode::isdigit(context.tail()[0]);
}

inline const Readings kSymbols = {
  {U"§§", {U"الفقرات"}}, {U"§", {U"الفقرة"}},
  {U"&", {U"و"}},          {U"€", {U"يورو"}},      {U"$", {U"دولار"}},     {U"£", {U"جنيه إسترليني"}},
  {U"+", {U"زائد"}},       {U"=", {U"يساوي"}},     {U"@", {U"آت"}},        {U"%", {U"في المائة"}},
  {U"°", {U"درجة"}},       {U"×", {U"ضرب"}}, {U"÷", {U"مقسوما على"}},       {U"±", {U"زائد أو ناقص"}},
  {U"^", {U"أس"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"أقل من", before_value}, {U"أصغر من", between_letters}}},
  {U">", {{U"أكبر من", before_value}, {U"أكبر من", between_letters}}},
  {U"≤", {{U"أصغر من أو يساوي", before_value}}},
  {U"≥", {{U"أكبر من أو يساوي", before_value}}},
  {U"~", {{U"حوالي", before_value}}},
  {U"≈", {{U"حوالي", before_value}}},
  {U"/", {{U"الموافق", after_hijri_year}}},
  {U"-", {{U"الموافق", before_hijri_dash_year}}}
};

using ::verbalis::steps::Terms;
using ::verbalis::text::Context;

// A year right before, of three digits or more, not the minutes ق. also shortens: 4500 ق., 8500-4500 ق.
using ::verbalis::text::after_digit; // After any number: 71 ق.م

inline bool after_year(const Context& context) {
  std::u32string before = context.before();
  size_t start = before.size();
  while (start > 0 && text::unicode::isdigit(before[start - 1])) {
    start--;
  }
  return before.size() - start >= 3 && (start == 0 || before[start - 1] == U'-' || before[start - 1] == U'–');
}

// Before a name, not after a number (10 د., minutes): د.سليمان, د. مي
inline bool before_name_word(const Context& context) {
  std::u32string after = context.after(), before = context.before();
  return !after.empty() && text::unicode::isalpha(after[0]) && (before.empty() || !text::unicode::isdigit(before.back()));
}

// The same after a verb in the feminine past: وتطرقت د.جادو, الدكتورة
inline bool after_feminine_verb(const Context& context) {
  return before_name_word(context) && context.before().ends_with(U'ت');
}

// After a degree: 30 درجة م, درجة مئوية
inline bool after_degree(const Context& context) {
  return context.before() == U"درجة" || context.before() == U"درجات";
}

inline const Terms kTerms = {
  .abbreviations = {
    {U"#", {{U"رقم", before_number}}},
    {U"No.", {{U"رقم", before_number}}},
    {U"م", {{U"مئوية", after_degree}}},
    // After a year, the era is the terms' to read, not the numbers' (which would take ق. and leave م)
    {U"ق.م", {{U"قبل الميلاد", after_digit}, {U"قبل الميلاد"}}},
    {U"ق. م", {{U"قبل الميلاد", after_digit}, {U"قبل الميلاد"}}},
    {U"ق.", {{U"قبل الميلاد", after_year}}},
    {U"ص.ب", {U"صندوق بريد"}},
    {U"د.", {{U"الدكتورة", after_feminine_verb}, {U"الدكتور", before_name_word}}},
    // A page: ص172, ص. 122
    {U"ص", {{U"صفحة", before_number}}},
    {U"ص.", {{U"صفحة", before_number}}},
    // A page of a Latin citation: Walker, p. 185; pp. 1309-1325
    {U"p.", {{U"صفحة", before_number}}},
    {U"pp.", {{U"صفحات", before_number}}},
    {U"pp", {{U"صفحات", before_number}}},
    // An edition, which the number after ranks: ط1, الطبعة الأولى
    {U"ط", {{U"الطبعة", before_number}}},
    // A volume, ranked the same: ج1, الجزء الأول
    {U"ج", {{U"الجزء", before_number}}},
  },
  .web = {.dot = U"نقطة", .at = U"آت", .slash = U"شرطة مائلة", .hyphen = U"شرطة", .underscore = U"شرطة سفلية", .backslash = U"شرطة مائلة عكسية", .colon = U"نقطتان", .tilde = U"تيلدا",
          .digits = {U"صفر", U"واحد", U"اثنان", U"ثلاثة", U"أربعة", U"خمسة", U"ستة", U"سبعة", U"ثمانية", U"تسعة"}}
};

} // namespace verbalis::languages::ar
