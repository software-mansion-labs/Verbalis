#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/context.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/unicode.h>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::hu {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::text::Keys;

// Ones as said alone: kettő, not két (which counts a noun)
inline constexpr std::array<std::u32string_view, 10> kOnes = {
  U"nulla", U"egy", U"kettő", U"három", U"négy", U"öt", U"hat", U"hét", U"nyolc", U"kilenc"
};

// Tens alone and before ones: tíz, tizenegy; húsz, huszonegy
inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"tíz", U"húsz", U"harminc", U"negyven", U"ötven", U"hatvan", U"hetven", U"nyolcvan", U"kilencven"
};
inline constexpr std::array<std::u32string_view, 10> kTensBefore = {
  U"", U"tizen", U"huszon", U"harminc", U"negyven", U"ötven", U"hatvan", U"hetven", U"nyolcvan", U"kilencven"
};

// The last word of a number and the ordinal it makes: kettő, tizenkettedik; száz, századik
inline const std::vector<std::pair<std::u32string, std::u32string>> kOrdinalEnds = {
  {U"kilencven", U"kilencvenedik"}, {U"nyolcvan", U"nyolcvanadik"}, {U"negyven", U"negyvenedik"},
  {U"hetven", U"hetvenedik"},       {U"hatvan", U"hatvanadik"},     {U"ötven", U"ötvenedik"},
  {U"harminc", U"harmincadik"},     {U"milliárd", U"milliárdodik"}, {U"millió", U"milliomodik"},
  {U"billió", U"billiomodik"},      {U"három", U"harmadik"},        {U"kilenc", U"kilencedik"},
  {U"kettő", U"kettedik"},          {U"nyolc", U"nyolcadik"},       {U"négy", U"negyedik"},
  {U"nulla", U"nulladik"},          {U"húsz", U"huszadik"},         {U"száz", U"századik"},
  {U"ezer", U"ezredik"},            {U"egy", U"egyedik"},           {U"tíz", U"tizedik"},
  {U"hat", U"hatodik"},             {U"hét", U"hetedik"},           {U"öt", U"ötödik"}
};

// The groups of three digits above a thousand, highest first (up to 18 digits: longer numbers are read digit by digit)
inline constexpr std::array<std::pair<uint64_t, std::u32string_view>, 5> kGroups = {{
  {1000000000000000ULL, U"billiárd"}, {1000000000000ULL, U"billió"}, {1000000000ULL, U"milliárd"},
  {1000000ULL, U"millió"},            {1000ULL, U"ezer"}
}};

// tized, század, ezred: the denominator of a decimal of so many digits
inline constexpr std::array<std::u32string_view, 7> kPlaces = {
  U"", U"tized", U"század", U"ezred", U"tízezred", U"százezred", U"milliomod"
};

// The longest day of each month: február 30. is no date
inline constexpr std::array<uint64_t, 12> kDays = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// Vowels, and the classes that decide a suffix's harmony
inline constexpr std::u32string_view kVowels = U"aáeéiíoóöőuúüű";
inline constexpr std::u32string_view kBackVowels = U"aáoóuú";
inline constexpr std::u32string_view kFrontVowels = U"eéöőüű";
inline constexpr std::u32string_view kRoundedVowels = U"öőüű";
// The vowel of the possessive a day of a month takes: 20-a, 15-e, 20-án, 15-én
inline constexpr std::u32string_view kPossessiveVowels = U"aáeé";

// The two- and three-letter consonants, doubled on their first letter: egy, eggyel; húsz, hússzal
inline constexpr std::array<std::u32string_view, 8> kDigraphs = {
  U"dzs", U"gy", U"sz", U"cs", U"ny", U"ly", U"zs", U"ty"
};

// 4-három: a number word read before, not a suffix (but 5-öt, the accusative of öt, is one)
inline constexpr std::array<std::u32string_view, 27> kNumberStarts = {
  U"egy",    U"kettő",    U"két",       U"három", U"négy",   U"öt",      U"hat",     U"hét",    U"nyolc",
  U"kilenc", U"tíz",      U"tizen",     U"húsz",  U"huszon", U"harminc", U"negyven", U"ötven",  U"hatvan",
  U"hetven", U"nyolcvan", U"kilencven", U"száz",  U"ezer",   U"első",    U"másod",   U"harmad", U"nulla"
};

// The starts of the longer suffixes: 3-asok, 5-ször, 10-étől
inline constexpr std::array<std::u32string_view, 18> kSuffixStarts = {
  U"es", U"as", U"os", U"ös", U"sz", U"ad", U"ed", U"od", U"öd", U"áig", U"éig", U"ától", U"étől", U"jé", U"já",
  U"ai", U"ei", U"nyi"
};

// One-word numbers, which fuse with a one-word unit before an adjective suffix: 5%-os, ötszázalékos
inline const std::unordered_set<std::u32string> kSimple = {
  U"egy",  U"két",     U"három",   U"négy",  U"öt",     U"hat",    U"hét",      U"nyolc",     U"kilenc", U"tíz",
  U"húsz", U"harminc", U"negyven", U"ötven", U"hatvan", U"hetven", U"nyolcvan", U"kilencven", U"száz",   U"ezer"
};

// Words after which a 2 is said alone (kettő), not as a count of a noun (két): 2 és 3, 2 után, 2 lett
inline const std::unordered_set<std::u32string> kAlone = {
  U"és",      U"vagy",   U"is",      U"meg",     U"pedig",    U"a",     U"az",      U"egy",     U"de",     U"sem",
  U"se",      U"s",      U"mint",    U"közül",   U"után",     U"előtt", U"óta",     U"között",  U"alatt",  U"felett",
  U"fölött",  U"ellen",  U"helyett", U"mellett", U"múlva",    U"körül", U"szerint", U"volt",    U"lett",   U"lesz",
  U"van",     U"vannak", U"voltak",  U"lettek",  U"ez",       U"azaz",  U"illetve", U"vagyis",  U"plusz",  U"mínusz",
  U"per",     U"x",      U"szor",    U"egyenlő", U"hogy",     U"ha",    U"már",     U"még",     U"csak",   U"pont",
  U"előtti",  U"utáni",  U"ellenére", U"alá",    U"fölé",     U"felé",  U"kezdve",  U"fölötti", U"feletti", U"alatti",
  U"közötti", U"körüli", U"nem",     U"lehet",   U"kerül",    U"jön"
};

// Month names, as written in a date: 2024. március 15.
inline const std::vector<std::u32string> kMonths = {
  U"január", U"február", U"március",   U"április", U"május",    U"június",
  U"július", U"augusztus", U"szeptember", U"október", U"november", U"december"
};

// Currencies, said after the amount wherever the symbol stands: €500, ötszáz euró
inline const std::unordered_map<std::u32string, std::u32string> kCurrencies = {
  {U"¢", U"cent"},
  {U"Ft", U"forint"},       {U"ft", U"forint"},       {U"HUF", U"forint"},      {U"forint", U"forint"},   {U"€", U"euró"},
  {U"EUR", U"euró"},        {U"euró", U"euró"},       {U"euro", U"euró"},       {U"$", U"dollár"},
  {U"USD", U"dollár"},      {U"dollár", U"dollár"},   {U"£", U"font"},          {U"GBP", U"font"},
  {U"CHF", U"svájci frank"}, {U"¥", U"jen"},          {U"JPY", U"jen"},         {U"RON", U"lej"},
  {U"lej", U"lej"},         {U"PLN", U"zloty"},       {U"CZK", U"cseh korona"}, {U"rubel", U"rubel"},
  {U"eFt", U"ezer forint"}, {U"e Ft", U"ezer forint"}, {U"MFt", U"millió forint"}, {U"mFt", U"millió forint"},
  {U"M Ft", U"millió forint"}, {U"mrd Ft", U"milliárd forint"}, {U"Mrd Ft", U"milliárd forint"},
  {U"millió Ft", U"millió forint"}, {U"milliárd Ft", U"milliárd forint"}, {U"ezer Ft", U"ezer forint"}
};

// Scales after a number: 5 ezer, 10 millió, 3 mrd
inline const std::unordered_map<std::u32string, std::u32string> kScales = {
  {U"ezer", U"ezer"},       {U"millió", U"millió"},   {U"milliárd", U"milliárd"}, {U"mrd", U"milliárd"},
  {U"Mrd", U"milliárd"},    {U"md", U"milliárd"},     {U"billió", U"billió"}
};

// Units, said whole after the number
inline const std::unordered_map<std::u32string, std::u32string> kUnits = {
  {U"km", U"kilométer"},       {U"m", U"méter"},             {U"cm", U"centiméter"},     {U"mm", U"milliméter"},
  {U"dm", U"deciméter"},       {U"m²", U"négyzetméter"},     {U"m2", U"négyzetméter"},   {U"km²", U"négyzetkilométer"},
  {U"km2", U"négyzetkilométer"}, {U"nm", U"nanométer"},      {U"µm", U"mikrométer"},     {U"m³", U"köbméter"},
  {U"m3", U"köbméter"},        {U"cm³", U"köbcentiméter"},   {U"cm3", U"köbcentiméter"}, {U"ha", U"hektár"},
  {U"kg", U"kilogramm"},       {U"g", U"gramm"},             {U"dkg", U"dekagramm"},     {U"mg", U"milligramm"},
  {U"µg", U"mikrogramm"},      {U"μg", U"mikrogramm"},       {U"t", U"tonna"},           {U"l", U"liter"},
  {U"dl", U"deciliter"},       {U"cl", U"centiliter"},       {U"ml", U"milliliter"},     {U"hl", U"hektoliter"},
  {U"km/h", U"kilométer per óra"}, {U"km/ó", U"kilométer per óra"}, {U"m/s", U"méter per másodperc"},
  {U"°C", U"Celsius-fok"},     {U"° C", U"Celsius-fok"},     {U"C°", U"Celsius-fok"},  {U"°С", U"Celsius-fok"},  {U"C fok", U"Celsius-fok"},     {U"°", U"fok"},             {U"K", U"kelvin"},
  {U"W", U"watt"},             {U"kW", U"kilowatt"},         {U"MW", U"megawatt"},       {U"GW", U"gigawatt"},
  {U"kWh", U"kilowattóra"},    {U"MWh", U"megawattóra"},     {U"GWh", U"gigawattóra"},   {U"TWh", U"terawattóra"},
  {U"V", U"volt"},             {U"kV", U"kilovolt"},         {U"A", U"amper"},           {U"mAh", U"milliamperóra"},
  {U"Hz", U"hertz"},           {U"kHz", U"kilohertz"},       {U"MHz", U"megahertz"},     {U"GHz", U"gigahertz"},
  {U"B", U"bájt"},             {U"kB", U"kilobájt"},         {U"KB", U"kilobájt"},       {U"MB", U"megabájt"},
  {U"GB", U"gigabájt"},        {U"TB", U"terabájt"},         {U"Mbps", U"megabit per másodperc"},
  {U"MB/s", U"megabájt per másodperc"}, {U"kB/s", U"kilobájt per másodperc"}, {U"GB/s", U"gigabájt per másodperc"},
  {U"Mbit/s", U"megabit per másodperc"}, {U"Gbit/s", U"gigabit per másodperc"},
  {U"LE", U"lóerő"},           {U"le", U"lóerő"},            {U"Nm", U"newtonméter"},    {U"dB", U"decibel"},
  {U"db", U"darab"},           {U"ó", U"óra"},               {U"perc", U"perc"},         {U"mp", U"másodperc"},
  {U"s", U"másodperc"},        {U"h", U"óra"},               {U"min", U"perc"},          {U"ms", U"milliszekundum"},
  {U"‰", U"ezrelék"},          {U"fő", U"fő"},               {U"MP", U"megapixel"},               {U"Mt", U"megatonna"},      {U"kt", U"kilotonna"}
};

// What an amount is counted by after a slash: Ft/hó, forint havonta
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"hó", U"havonta"},  {U"év", U"évente"},  {U"kg", U"kilogrammonként"}, {U"fő", U"fejenként"},
  {U"nap", U"naponta"}, {U"db", U"darabonként"}, {U"m²", U"négyzetméterenként"}, {U"m2", U"négyzetméterenként"},
  {U"liter", U"literenként"}, {U"l", U"literenként"}, {U"óra", U"óránként"}, {U"ó", U"óránként"},
  {U"hét", U"hetente"}, {U"m3", U"per köbméter"}, {U"m³", U"per köbméter"}, {U"fõ", U"fejenként"}
};

// Measures after which a decimal ,5 is said as a half: 2,5 óra, két és fél óra
inline const std::unordered_set<std::u32string> kHalves = {
  U"óra",      U"órás",     U"órát",     U"órán",     U"órával",   U"év",       U"évvel",    U"évet",
  U"éves",     U"évig",     U"hónap",    U"hónapot",  U"hónapos",  U"nap",      U"napot",    U"perc",
  U"percet",   U"kilométer", U"kilométert", U"kilométeres", U"méter", U"méteres",  U"métert",   U"liter",
  U"litert",   U"literes",  U"kiló",     U"kilót",    U"kilogramm", U"tonna",   U"tonnát",   U"millió",
  U"milliót",  U"milliárd", U"milliárdot", U"ezer",   U"pont",     U"pontot",   U"gól",      U"hét",
  U"hetet",    U"centi",    U"centiméter", U"fok"
};

// Words of a street, after which a number with a dot is a house number: Kossuth utca 5.
inline const std::unordered_set<std::u32string> kStreets = {
  U"utca", U"u", U"út", U"útja", U"tér", U"tere", U"körút", U"krt", U"sor", U"köz", U"fasor", U"sétány", U"rakpart",
  U"rakpartja", U"park", U"lakótelep", U"dűlő", U"ltp", U"sgt", U"sugárút", U"utcai", U"szám", U"sz", U"hrsz"
};

// Articles, after which a lone Roman numeral ending a text is an ordinal: a XX.
inline const std::unordered_set<std::u32string> kArticles = {U"a", U"az", U"egy"};

// Starts of the days of the week, as a time follows them: szombaton 19.30-kor
inline const std::vector<std::u32string> kWeekdays = {U"hétfő", U"kedd", U"szerd", U"csütörtök", U"péntek",
                                                      U"szombat", U"vasárnap"};

// Words around a clock time written with a dot: reggel 8.30, 8.30-kor
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"reggel", U"délelőtt", U"délután", U"este", U"éjjel", U"éjfél", U"hajnal", U"hajnali", U"reggeli", U"esti",
  U"délutáni", U"délelőtti", U"kezdés", U"kezdete", U"kezdődik", U"kezdődő", U"órakor", U"pontban", U"de", U"du",
  U"kb", U"körülbelül", U"mintegy", U"nagyjából", U"kezdéssel", U"kezdési", U"egészen"
};

// Regnal names: IV. Béla, XIV. Lajos; Louis XIV (tizennegyedik Louis)
// Common surnames that are not also given names: Kovács V. Péter opens a text with a surname and an initial,
// but Özvegye I. Lajos with a word and a king
inline const std::unordered_set<std::u32string> kSurnames = {
  U"nagy", U"kovács", U"tóth", U"szabó", U"horváth", U"varga", U"kiss", U"molnár", U"németh", U"farkas",
  U"balogh", U"papp", U"takács", U"juhász", U"lakatos", U"mészáros", U"oláh", U"rácz", U"fekete", U"szilágyi",
  U"török", U"fehér", U"gál", U"kis", U"szűcs", U"kocsis", U"pintér", U"fodor", U"szalai", U"sipos",
  U"magyar", U"gulyás", U"bíró", U"katona", U"balog", U"boros", U"fazekas", U"orosz", U"somogyi", U"veres",
  U"budai", U"vincze", U"hegedűs", U"deák", U"pap", U"illés", U"vass", U"szőke", U"fábián", U"vörös",
  U"lengyel", U"bognár", U"jónás", U"szekeres", U"hajdu", U"halász", U"székely", U"gáspár", U"kozma", U"pásztor",
  U"bakos", U"dudás", U"virág", U"hegyi", U"barta", U"hajdú", U"novák", U"soós", U"nemes", U"pataki",
  U"balla", U"kun", U"kerekes", U"bodnár", U"csonka", U"sárközi", U"szűts", U"bozsó", U"rigó",
};

inline const std::unordered_set<std::u32string> kRomanNames = {
  U"istván",   U"lászló",   U"béla",     U"endre",    U"lajos",    U"mátyás",   U"ferenc",   U"károly",
  U"józsef",   U"rákóczi",  U"pius",     U"benedek",  U"henrik",   U"frigyes",  U"napóleon", U"erzsébet",
  U"mária",    U"lipót",    U"ottokár",  U"géza",     U"andrássy", U"ulászló",  U"miksa",    U"rudolf",
  U"vilmos",   U"jakab",    U"györgy",   U"sándor",   U"miklós",   U"péter",    U"pál",      U"leó",
  U"gergely",  U"ince",     U"kelemen",  U"orbán",    U"bonifác",  U"sixtus",   U"luis",     U"louis",
  U"henry",    U"charles",  U"george",   U"edward",   U"elizabeth", U"william", U"richard",  U"james",
  U"philip",   U"felipe",   U"juan",     U"carlos",   U"ludwig",   U"friedrich", U"wilhelm", U"ramszesz",
  U"ramses",   U"iván",     U"katalin",  U"konstantin", U"jános",  U"dávid",    U"bertalan", U"kristóf",
  U"ferdinánd", U"ferdinand", U"izabella", U"ottó", U"otto", U"szulejmán", U"mehmed", U"murád", U"leopold", U"jenő",
  U"róbert", U"gusztáv",  U"vazul",    U"salamon",  U"kálmán",   U"imre",     U"zsigmond", U"albert",   U"sobieski"
};

inline const RomanCues kRomanCues = {
  .names = kRomanNames,
  .before = {U"fejezet", U"rész", U"kötet", U"évad", U"felvonás", U"cikk", U"tétel", U"nb"},
  .after = [] {
    std::unordered_set<std::u32string> after = kRomanNames;
    after.insert({U"század", U"századi", U"századig", U"században", U"századból", U"századtól", U"évezred",
                  U"kerület", U"kerületi", U"kerületben", U"világháború", U"világháborúban", U"világháborús",
                  U"osztály", U"osztályú", U"fokú", U"rendű", U"helyezett", U"emelet", U"em", U"félév", U"negyedév",
                  U"negyedévben", U"negyedévi", U"évfolyam", U"liga", U"díj", U"korcsoport", U"hadtest", U"hadsereg",
                  U"zsinat", U"kongresszus", U"ker", U"körzet"});
    return after;
  }()
};

// 12.05.2020: the day first, as written in Transylvania and abroad
inline const DateFormat kDateFormat = {.separators = U".", .boundaries = U".,/-", .short_year = false};

// 31/12/2024: with slashes and a four-digit year; not 5/10/15, nor 23/09, as a day and a month come month first
inline const DateFormat kSlashDateFormat = {.boundaries = U".,/-", .day_first = false, .short_year = false};

// 06 30 123 4567, 06-30/123-4567, 06 1 234 5678: a leading zero, then the area code and the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 2}, {1, 2}, {3, 3}, {4, 4}}, .separators = U" -/", .leading_zero = true},
  {.groups = {{2, 2}, {1, 2}, {3, 3}, {2, 2}, {2, 2}}, .separators = U" -/", .leading_zero = true},
  {.groups = {{2, 2}, {1, 2}, {7, 7}}, .separators = U" -/", .leading_zero = true},
  // 0267 352 552, 0745-415-852: a Romanian number, read by Hungarians in Transylvania
  {.groups = {{4, 4}, {3, 3}, {3, 3}}, .separators = U" -", .leading_zero = true},
  // +36 70/338-4534, +36 1 234 5678
  {.groups = {{1, 2}, {3, 3}, {4, 4}}, .separators = U" /-", .prefix = U"+36 "},
  {.groups = {{1, 2}, {3, 3}, {3, 3}}, .separators = U" /-", .prefix = U"+36 "}
};

inline const Notation kNotation = {
  .group_separators = U". \u00a0\u202f", .decimal_separators = U",.", .time_separators = U":.",
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .short_seasons = true, .per = kPer, .whole_seconds = false,
  .code_cues = {U"szám", U"id"},
  .duration_cues = {U"tart", U"hossz"},
  .minute_words = {U"perc", U"percig"},
  .versions = {U"verzió", U"verziója"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"pont", .dot = U"pont", .range = U"-", .by = U"x", .score = U"-", .minus = U"mínusz",
  .plus = U"plusz", .fraction = U" egész ", .half = U" és fél", .rating = U"per"
};

using ::verbalis::text::after_digit;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::Readings;

// 10 > 5: between two numbers, a space on each side
inline bool compares(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  return head.size() > 1 && head.back() == U' ' && ::verbalis::text::unicode::isdigit(head[head.size() - 2]) &&
         tail.size() > 1 && tail[0] == U' ' && ::verbalis::text::unicode::isdigit(tail[1]);
}

// 35 dollár/hónapra, 75 mikrogramm/köbméter: between a word counted by a number and the word it is per (not és/vagy)
inline bool per_unit(const ::verbalis::text::Context& context) {
  namespace unicode = ::verbalis::text::unicode;
  std::u32string_view head = context.head(), tail = context.tail();
  size_t start = head.size();
  while (start > 0 && unicode::isalpha(head[start - 1])) {
    --start;
  }
  std::u32string_view word = head.substr(start);
  size_t digit = start > 0 && head[start - 1] == U' ' ? start - 1 : start;
  size_t next = tail.starts_with(U' ') ? 1 : 0;
  // (km/h, Ft/kg: the units, read with the numbers)
  return word.size() >= 3 && word != U"és" && word != U"vagy" && digit > 0 && unicode::isdigit(head[digit - 1]) &&
         tail.size() > next && unicode::isalpha(tail[next]);
}

inline const Readings kSymbols = {
  {U"&", {U"és"}},         {U"€", {U"euró"}},          {U"$", {U"dollár"}},     {U"£", {U"font"}},
  {U"+", {U"plusz"}},      {U"=", {U"egyenlő"}},       {U"@", {U"kukac"}},      {U"%", {U"százalék"}},
  {U"‰", {U"ezrelék"}},    {U"°", {U"fok"}},           {U"°C", {U"Celsius-fok"}}, {U"#", {{U"sharp", ::verbalis::text::after_note}, U"kettőskereszt"}},
  {U"²", {U"négyzet"}},    {U"π", {U"pí"}},            {U"×", {U"szor"}},       {U"½", {U"fél"}},
  {U"§", {U"paragrafus"}}, {U"§§", {U"paragrafusok"}}, {U"±", {U"plusz-mínusz"}}, {U"+/-", {U"plusz-mínusz"}},
  {U"≥", {U"nagyobb vagy egyenlő"}}, {U"≤", {U"kisebb vagy egyenlő"}},
  {U">=", {U"nagyobb vagy egyenlő"}}, {U"<=", {U"kisebb vagy egyenlő"}}, {U"≠", {U"nem egyenlő"}},
  {U"÷", {U"osztva"}},
  // Only before a number: p<0.05, ~145
  {U"<", {{U"kisebb, mint", before_value}, {U"kisebb, mint", compares}}},
  {U">", {{U"nagyobb, mint", before_value}, {U"nagyobb, mint", compares}}},
  {U"~", {{U"körülbelül", before_value}}},
  {U"/", {{U"per", per_unit}}},
  {U"≈", {{U"körülbelül", before_value}}}
};

using ::verbalis::steps::Terms;

// After a number, or a number and its dot: 5 o., 12. o.
inline bool after_number(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  while (!head.empty() && (head.back() == U' ' || head.back() == U'.')) {
    head.remove_suffix(1);
  }
  return !head.empty() && ::verbalis::text::unicode::isdigit(head.back());
}

// Before a word in lower case: 1. sz. melléklet (számú)
inline bool before_lower(const ::verbalis::text::Context& context) {
  std::u32string next = context.after();
  return !next.empty() && ::verbalis::text::unicode::islower(next[0]);
}

// The abbreviations, and each one written in lower case also capitalized, as a sentence starts with it: Szept. 1-jén
inline Readings with_capitals(Readings readings) {
  Readings capitals;
  for (const auto& [key, reading] : readings) {
    if (::verbalis::text::unicode::islower(key[0]) && key.size() > 2) { // not c., which capitalized is an initial
      std::u32string capital = key;
      capital[0] = ::verbalis::text::unicode::toupper(capital[0]);
      capitals.emplace(capital, reading);
    }
  }
  readings.merge(capitals);
  return readings;
}

inline const Terms kTerms = {
  .abbreviations = with_capitals({
    {U"kb.", {U"körülbelül"}},
    {U"Kb.", {U"Körülbelül"}},
    {U"kb", {{U"körülbelül", before_number}}},
    {U"stb.", {U"és a többi"}},
    {U"ill.", {U"illetve"}},
    {U"pl.", {U"például"}},
    {U"Pl.", {U"Például"}},
    {U"dr.", {U"doktor"}},
    {U"prof.", {U"professzor"}},
    {U"Dr.", {U"doktor"}},
    {U"ún.", {U"úgynevezett"}},
    {U"Ún.", {U"Úgynevezett"}},
    {U"vö.", {U"vesd össze"}},
    {U"krt.", {U"körút"}},
    {U"pu.", {U"pályaudvar"}},
    {U"em.", {U"emelet"}},
    {U"hrsz.", {U"helyrajzi szám"}},
    {U"ker.", {U"kerület"}},
    {U"évf.", {U"évfolyam"}},
    {U"bek.", {U"bekezdés"}},
    {U"ford.", {U"fordította"}},
    {U"ifj.", {U"ifjabb"}},
    {U"id.", {{U"idősebb", before_name}}},
    {U"gr.", {{U"gróf", before_name}}},
    {U"átl.", {U"átlag"}},
    {U"mln", {{U"millió", after_number}}},
    {U"özv.", {U"özvegy"}},
    {U"min.", {{U"perc", after_number}, {U"minimum"}}},
    {U"max.", {U"maximum"}},
    {U"tel.", {U"telefon"}},
    {U"Tel.", {U"Telefon"}},
    {U"Korm. rendelet", {U"kormányrendelet"}},
    {U"Korm. határozat", {U"kormányhatározat"}},
    {U"Korm.", {U"kormány"}},
    {U"Bp.", {U"Budapest"}},
    {U"Mo.", {U"Magyarország"}},
    {U"Kft.", {U"káefté"}},
    {U"kft.", {U"káefté"}},
    {U"Zrt.", {U"zéerté"}},
    {U"zrt.", {U"zéerté"}},
    {U"Nyrt.", {U"enyerté"}},
    {U"nyrt.", {U"enyerté"}},
    {U"Bt.", {U"bété"}},
    {U"Btk.", {U"bétéká"}},
    {U"Ptk.", {U"pétéká"}},
    {U"Kr. e.", {U"Krisztus előtt"}},
    {U"Kr. u.", {U"Krisztus után"}},
    {U"Kr.e.", {U"Krisztus előtt"}},
    {U"Kr.u.", {U"Krisztus után"}},
    {U"i. e.", {U"időszámításunk előtt"}},
    {U"i. sz.", {U"időszámításunk szerint"}},
    {U"i.e.", {U"időszámításunk előtt"}},
    {U"i.sz.", {U"időszámításunk szerint"}},
    {U"de.", {{U"délelőtt", before_number}}},
    {U"du.", {{U"délután", before_number}}},
    {U"sz.", {{U"számú", before_lower}, {U"szám"}}},
    {U"o.", {{U"oldal", after_number}}},
    {U"u.", {{U"utca", ::verbalis::text::before_number}}},
    {U"szerk.", {{U"szerkesztette", before_name}, {U"szerkesztő"}}},
    {U"c.", {U"című"}},
    {U"ld.", {U"lásd"}},
    {U"vs.", {U"versus"}},
    {U"km/órás", {U"kilométer per órás"}},
    {U"km/óra", {U"kilométer per óra"}},
    {U"km/órával", {U"kilométer per órával"}},
    {U"km/órát", {U"kilométer per órát"}},
    {U"db.", {{U"darab", ::verbalis::text::after_digit}}},
    {U"Ft.", {{U"forint", ::verbalis::text::after_digit}}},
    {U"jan.", {U"január"}},
    {U"febr.", {U"február"}},
    {U"márc.", {U"március"}},
    {U"ápr.", {U"április"}},
    {U"máj.", {U"május"}},
    {U"jún.", {U"június"}},
    {U"júl.", {U"július"}},
    {U"aug.", {U"augusztus"}},
    {U"szept.", {U"szeptember"}},
    {U"okt.", {U"október"}},
    {U"nov.", {U"november"}},
    {U"dec.", {U"december"}},
  }),
  .web = {.dot = U"pont", .at = U"kukac", .slash = U"per", .hyphen = U"kötőjel", .underscore = U"alulvonás", .backslash = U"fordított perjel", .colon = U"kettőspont", .tilde = U"tilde",
          .digits = {U"nulla", U"egy", U"kettő", U"három", U"négy", U"öt", U"hat", U"hét", U"nyolc", U"kilenc"},
          .cut = true, .cut_bare = true, .www = U"vévévé", .numbers = true, .lone_numbers = true, .domains = {U"hu"}},
  .closing = {U"stb.", U"kb.", U"pl.", U"ill.", U"Kft.", U"Zrt.", U"Nyrt.", U"Bt."}
};

} // namespace verbalis::languages::hu
