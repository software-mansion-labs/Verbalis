#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/context.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/scan.h>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::tr {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::text::Keys;

inline constexpr std::array<std::u32string_view, 10> kOnes = {
  U"sıfır", U"bir", U"iki", U"üç", U"dört", U"beş", U"altı", U"yedi", U"sekiz", U"dokuz"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"on", U"yirmi", U"otuz", U"kırk", U"elli", U"altmış", U"yetmiş", U"seksen", U"doksan"
};

// Month names, capitalized as in a written date: 15 Temmuz 2016
inline const std::vector<std::u32string> kMonths = {
  U"Ocak",   U"Şubat",   U"Mart",   U"Nisan",   U"Mayıs",  U"Haziran",
  U"Temmuz", U"Ağustos", U"Eylül",  U"Ekim",    U"Kasım",  U"Aralık"
};

// The same, lowercase, as a day before them is matched: 06 Haziran
inline const std::vector<std::u32string> kMonthKeys = {
  U"ocak",   U"şubat",   U"mart",   U"nisan",   U"mayıs",  U"haziran",
  U"temmuz", U"ağustos", U"eylül",  U"ekim",    U"kasım",  U"aralık"
};

// Currencies: Turkish says them in the singular after any number (on lira, beş dolar)
inline const std::unordered_map<std::u32string, std::u32string> kCurrencies = {
  {U"¢", U"sent"},
  {U"TL", U"lira"},     {U"₺", U"lira"},       {U"TRY", U"lira"},     {U"lira", U"lira"},
  {U"$", U"dolar"},     {U"USD", U"dolar"},    {U"dolar", U"dolar"},  {U"€", U"avro"},        {U"EUR", U"avro"},
  {U"avro", U"avro"},   {U"euro", U"euro"},    {U"Euro", U"euro"},    {U"tl", U"lira"},       {U"£", U"sterlin"},     {U"GBP", U"sterlin"},
  {U"sterlin", U"sterlin"}, {U"CHF", U"İsviçre frangı"}, {U"¥", U"yen"}, {U"JPY", U"yen"},   {U"ruble", U"ruble"}
};

// The hundredth of a currency: 12,50 TL, on iki lira elli kuruş
inline const std::unordered_map<std::u32string, std::u32string> kCents = {
  {U"lira", U"kuruş"}, {U"dolar", U"sent"}, {U"avro", U"sent"}, {U"euro", U"sent"}, {U"sterlin", U"peni"}
};

inline const std::unordered_map<std::u32string, std::u32string> kScales = {
  {U"bin", U"bin"},         {U"Bin", U"bin"},       {U"milyon", U"milyon"}, {U"mn", U"milyon"},    {U"milyar", U"milyar"},
  {U"mlr", U"milyar"},      {U"trilyon", U"trilyon"}
};

// Units: singular after any number, as every Turkish noun
inline const std::unordered_map<std::u32string, std::u32string> kUnits = {
  {U"x", U"kat"},
  {U"km", U"kilometre"},     {U"m", U"metre"},           {U"cm", U"santimetre"},     {U"mm", U"milimetre"},
  {U"m²", U"metrekare"},     {U"m2", U"metrekare"},      {U"km²", U"kilometrekare"}, {U"km2", U"kilometrekare"},
  {U"m³", U"metreküp"},      {U"m3", U"metreküp"},       {U"ha", U"hektar"},         {U"kg", U"kilogram"},
  {U"gr", U"gram"},          {U"g", U"gram"},            {U"mg", U"miligram"},       {U"ton", U"ton"},
  {U"lt", U"litre"},         {U"l", U"litre"},           {U"ml", U"mililitre"},      {U"TB", U"terabayt"},
  {U"GB", U"gigabayt"},      {U"MB", U"megabayt"},       {U"Hz", U"hertz"},          {U"W", U"vat"},
  {U"kW", U"kilovat"},       {U"MW", U"megavat"},        {U"GW", U"gigavat"},        {U"kWh", U"kilovatsaat"},
  {U"MWh", U"megavatsaat"},  {U"GWh", U"gigavatsaat"},   {U"V", U"volt"},            {U"kV", U"kilovolt"},
  {U"km/sa", U"kilometre bölü saat"}, {U"km/h", U"kilometre bölü saat"},
  {U"°C", U"derece"},        {U"° C", U"derece"},        {U"°", U"derece"},          {U"dk", U"dakika"},
  {U"s", U"saniye"}, {U"h", U"saat"}, {U"min", U"dakika"},
  {U"sn", U"saniye"},        {U"dB", U"desibel"},        {U"µg", U"mikrogram"},      {U"μg", U"mikrogram"},
  {U"mAh", U"miliamper saat"}, {U"km/saat", U"kilometre bölü saat"}, {U"km/s", U"kilometre bölü saniye"},
  {U"cc", U"santimetreküp"},
  {U"nm", U"nanometre"},     {U"Nm", U"newtonmetre"},
  {U"Km", U"kilometre"},     {U"byte", U"bayt"},         {U"kbit", U"kilobit"},      {U"Mbit", U"megabit"},
  {U"hp", U"beygir gücü"},   {U"MP", U"megapiksel"}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"yarım"}, {{1, 4}, U"çeyrek"}
};

// Words around a clock time written with a dot: saat 14.30, TSİ 19.00, 08.12 sularında
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"saat", U"saati", U"tsi", U"tsİ", U"sabah", U"akşam", U"gece", U"öğle", U"öğlen", U"öğleden"
};
inline const std::unordered_set<std::u32string> kTimeWordsAfter = {
  U"sularında", U"sıralarında", U"itibarıyla", U"itibariyle", U"civarında", U"saatlerinde", U"saatleri", U"saatlerindeki"
};

// Starts of words of sport, which make a range of goals a score: 2-1 kazandı, 1-1 berabere
inline const Keys kSportWords = {
  U"maç", U"gol", U"galib", U"yendi", U"yenil", U"yenen", U"mağlu", U"berabere", U"beraberl", U"skor", U"lig", U"kazan",
  U"kaybet", U"deplasman", U"devre", U"takım", U"futbol", U"basketbol", U"voleybol", U"final", U"turnuva",
  U"şampiyon", U"karşılaş", U"rakib", U"derbi", U"set", U"tenis", U"kupa", U"üstünlü", U"galip", U"kaleci"
};

// Roman numerals: II. Abdülhamid (İkinci Abdülhamid), Elizabeth II, XIX. yüzyıl, Bölüm III (üç)
inline const std::unordered_set<std::u32string> kRomanNames = {
  U"abdülhamid", U"abdülhamit", U"mehmed",  U"mehmet",  U"murad",    U"murat",    U"selim",     U"ahmed",
  U"ahmet",      U"mahmud",     U"mahmut",  U"mustafa", U"osman",    U"bayezid",  U"beyazıt",   U"süleyman",
  U"abdülaziz",  U"abdülmecid", U"abdülmecit", U"charles", U"louis", U"lui",     U"elizabeth", U"george",
  U"henry",      U"william",    U"philip",  U"wilhelm", U"napolyon", U"leo",      U"pius",      U"ioannes",
  U"ivan",       U"petro",      U"nikola",  U"karl",    U"ferdinand", U"james",   U"edward",    U"richard",
  U"juan",       U"carlos",     U"felipe",  U"ludwig",  U"friedrich", U"frederik", U"ramses",   U"benedictus",
  U"paul", U"federico", U"sultan", U"aleksandr",  U"katerina",   U"fransuva", U"harald",  U"bartholomeos"
};

inline const RomanCues kRomanCues = {
  .names = kRomanNames,
  .before = {U"bölüm", U"kısım", U"cilt", U"sezon", U"perde", U"madde"},
  .after = [] {
    std::unordered_set<std::u32string> after = kRomanNames;
    after.insert({U"yüzyıl", U"yy", U"dünya", U"derece", U"ordu", U"kolordu", U"lig",
                  U"dönem", U"meşrutiyet", U"viyana", U"kurultay", U"kongre", U"bölge", U"tümen", U"tugay"});
    return after;
  }()
};

// 15.07.2016, 15/07/2016: with its year
inline const DateFormat kDateFormat = {.separators = U"./", .boundaries = U".,/-", .short_year = false};

// 0532 123 45 67, 0212-123-45-67, 0545 501 7146: an area code with a leading zero, then the number in groups
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{4, 4}, {3, 3}, {2, 2}, {2, 2}}, .separators = U" -", .leading_zero = true},
  {.groups = {{4, 4}, {3, 3}, {4, 4}}, .separators = U" -", .leading_zero = true}
};

// What an amount is counted by after a slash: 8 µg/kg, sekiz mikrogram bölü kilogram
inline const std::unordered_map<std::u32string, std::u32string> kPer = {{U"kg", U"bölü kilogram"}};

inline const Notation kNotation = {
  .group_separators = U". \u00a0\u202f", .decimal_separators = U",.", .time_separators = U":.",
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true, .short_seasons = true,
  .per = kPer, .whole_seconds = false,
  .code_cues = {U"numara", U"id"},
  .duration_cues = {U"sür"},
  .minute_words = {U"dakika", U"dk"},
  .versions = {U"sürüm", U"sürümü", U"versiyon", U"versiyonu"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1 (a hyphen: a space would group 125 118), -5,
// 2 + 2, 3 3/4, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"nokta", .dot = U"nokta", .range = U" ile ", .by = U"çarpı", .score = U"-", .minus = U"eksi",
  .plus = U"artı", .fraction = U" tam ", .half = U" buçuk", .rating = U"bölü"
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::Readings;

// #2093 numaralı: the word after the number says "number" already, so # is dropped
inline bool numbered(const ::verbalis::text::Context& context) {
  return before_number(context) && context.after(2) == U"numaralı";
}

inline const Readings kSymbols = {
  {U"§§", {U"paragraflar"}},
  {U"&", {U"ve"}},       {U"€", {U"avro"}},     {U"$", {U"dolar"}},    {U"£", {U"sterlin"}}, {U"₺", {U"lira"}},
  {U"+", {U"artı"}},     {U"=", {U"eşittir"}},  {U"@", {U"et"}},       {U"%", {U"yüzde"}},   {U"°", {U"derece"}},   {U"°C", {U"derece"}},
  {U"#", {{U"", numbered}, U"diyez"}},    {U"²", {U"kare"}},     {U"π", {U"pi"}},       {U"×", {U"çarpı"}}, {U"÷", {U"bölü"}},   {U"½", {U"yarım"}},
  {U"§", {U"paragraf"}},
  {U"≥", {U"büyük eşittir"}},
  {U"≤", {U"küçük eşittir"}},
  {U"±", {U"artı eksi"}},
  {U"+/-", {U"artı eksi"}},
  // Only before a number: p<0.05, ~145
  {U"<", {{U"küçüktür", before_value}}},
  {U">", {{U"büyüktür", before_value}}},
  {U"~", {{U"yaklaşık", before_value}}},
  {U"≈", {{U"yaklaşık", before_value}}}
};

using ::verbalis::steps::Terms;

// A title before a name, or ending a text cut after it: Rektörü Prof.
inline bool before_name_or_end(const ::verbalis::text::Context& context) {
  return before_name(context) || ::verbalis::text::is_sentence_end(context.tail(), 0);
}

inline const Terms kTerms = {
  .abbreviations = {
    // Before a number only: No. 5, s. 12
    {U"#", {{U"numara", [](const ::verbalis::text::Context& context) { return before_number(context) && !numbered(context); }}}},
    {U"No.", {{U"numara", before_number}}},
    {U"no.", {{U"numara", before_number}}},
    {U"No:", {{U"numara", before_number}}},
    {U"s.", {{U"sayfa", before_number}}},
    {U"p.", {{U"sayfa", before_number}}},
    {U"d.", {{U"doğum", before_number}}}, // (d. 7 Ağustos 1958): born
    {U"md.", {{U"madde", before_number}}},
    {U"m.", {{U"madde", before_number}}},
    // Before a name, or at the end: Dr. Ayşe Yılmaz, Prof. Dr. Mehmet Öz
    {U"Dr.", {{U"Doktor", before_name_or_end}}},
    {U"Prof.", {{U"Profesör", before_name_or_end}}},
    {U"Doç.", {{U"Doçent", before_name_or_end}}},
    {U"Av.", {{U"Avukat", before_name_or_end}}},
    {U"Op.", {{U"Operatör", before_name_or_end}}},
    {U"Uzm.", {{U"Uzman", before_name_or_end}}},
    {U"Org.", {{U"Orgeneral", before_name_or_end}}},
    {U"Korg.", {{U"Korgeneral", before_name_or_end}}},
    {U"Tümg.", {{U"Tümgeneral", before_name_or_end}}},
    {U"Tuğg.", {{U"Tuğgeneral", before_name_or_end}}},
    {U"Alb.", {{U"Albay", before_name_or_end}}},
    {U"Sn.", {{U"Sayın", before_name_or_end}}},
    {U"Hz.", {{U"Hazreti", before_name_or_end}}},
    {U"St.", {{U"Saint", before_name}}},
    // Anywhere
    {U"vb.", {U"ve benzeri"}},
    {U"vs.", {U"vesaire"}},
    {U"vd.", {U"ve diğerleri"}},
    {U"örn.", {U"örneğin"}},
    {U"Örn.", {U"Örneğin"}},
    {U"bkz.", {U"bakınız"}},
    {U"Bkz.", {U"Bakınız"}},
    {U"bk.", {U"bakınız"}},
    {U"No'lu", {U"numaralı"}},
    {U"no'lu", {U"numaralı"}},
    {U"yy.", {U"yüzyıl"}},
    {U"yak.", {U"yaklaşık"}},
    {U"M.Ö.", {{U"milattan önce", before_number}}},
    {U"MÖ", {U"milattan önce"}},
    {U"M.S.", {{U"milattan sonra", before_number}}},
    {U"A.Ş.", {U"anonim şirketi"}},
    {U"Ltd.", {U"limited"}},
    {U"Şti.", {U"şirketi"}},
    {U"T.C.", {U"Türkiye Cumhuriyeti"}},
    // kaç TL: how much, in lira
    {U"TL", {{U"lira", after_any({U"kaç"})}}},
    {U"Cad.", {U"Caddesi"}},
    {U"Sok.", {U"Sokağı"}},
    {U"Mah.", {U"Mahallesi"}},
    {U"Bşk.", {U"Başkanı"}},
  },
  .web = {.dot = U"nokta", .at = U"et", .slash = U"eğik çizgi", .hyphen = U"tire", .underscore = U"alt çizgi", .backslash = U"ters eğik çizgi", .colon = U"iki nokta üst üste", .tilde = U"tilde",
          .digits = {U"sıfır", U"bir", U"iki", U"üç", U"dört", U"beş", U"altı", U"yedi", U"sekiz", U"dokuz"}},
  .closing = {U"vb.", U"vs.", U"vd.", U"yy.", U"Şti."}
};

} // namespace verbalis::languages::tr
