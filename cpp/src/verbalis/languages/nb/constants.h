#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/readings.h>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::nb {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

// The modern counting, which Språkrådet recommends: sju, tjue, tjueen
inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"null", U"en",    U"to",    U"tre",     U"fire",    U"fem",    U"seks",    U"sju",    U"åtte",   U"ni",
  U"ti",   U"elleve", U"tolv", U"tretten", U"fjorten", U"femten", U"seksten", U"sytten", U"atten", U"nitten"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"tjue", U"tretti", U"førti", U"femti", U"seksti", U"sytti", U"åtti", U"nitti"
};

// The ordinals of 1 to 19, which the ordinals of larger numbers end in: tjueførste, hundre og tredje
inline constexpr std::array<std::u32string_view, 20> kOrdinalOnes = {
  U"nullte",    U"første",    U"andre",    U"tredje",     U"fjerde",     U"femte",     U"sjette",
  U"sjuende",   U"åttende",   U"niende",   U"tiende",     U"ellevte",    U"tolvte",    U"trettende",
  U"fjortende", U"femtende",  U"sekstende", U"syttende",  U"attende",    U"nittende"
};

inline const std::vector<std::u32string> kMonths = {
  U"januar", U"februar", U"mars",      U"april",   U"mai",      U"juni",
  U"juli",   U"august",  U"september", U"oktober", U"november", U"desember"
};

// Currencies, with the word for a hundredth of them, if Norwegian says one: 49,50 kroner, førtini kroner og femti øre
struct Currency {
  Forms noun = {};
  std::u32string_view hundredth = U"";
};

inline const std::unordered_map<std::u32string, Currency> kCurrencies = {
  {U"¢", {{U"cent", U"cent"}, U""}},
  {U"kr", {{U"krone", U"kroner"}, U"øre"}},    {U"kr.", {{U"krone", U"kroner"}, U"øre"}},
  {U"kroner", {{U"krone", U"kroner"}, U"øre"}}, {U"NOK", {{U"krone", U"kroner"}, U"øre"}},
  {U"€", {{U"euro", U"euro"}, U"cent"}},       {U"euro", {{U"euro", U"euro"}, U"cent"}},
  {U"EUR", {{U"euro", U"euro"}, U"cent"}},     {U"$", {{U"dollar", U"dollar"}, U"cent"}},
  {U"dollar", {{U"dollar", U"dollar"}, U"cent"}}, {U"USD", {{U"dollar", U"dollar"}, U"cent"}},
  {U"£", {{U"pund", U"pund"}, U""}},           {U"GBP", {{U"pund", U"pund"}, U""}},
  {U"SEK", {{U"svensk krone", U"svenske kroner"}, U"øre"}},
  {U"DKK", {{U"dansk krone", U"danske kroner"}, U"øre"}}
};

inline const std::unordered_map<std::u32string, Forms> kScales = {
  {U"million", {U"million", U"millioner"}},   {U"millioner", {U"million", U"millioner"}},
  {U"mill.", {U"million", U"millioner"}},     {U"mill", {U"million", U"millioner"}},
  {U"mln.", {U"million", U"millioner"}},      {U"milliard", {U"milliard", U"milliarder"}},
  {U"milliarder", {U"milliard", U"milliarder"}}, {U"mrd.", {U"milliard", U"milliarder"}},
  {U"mrd", {U"milliard", U"milliarder"}},     {U"billion", {U"billion", U"billioner"}},
  {U"billioner", {U"billion", U"billioner"}}, {U"k", {U"tusen", U"tusen"}}
};

inline const std::unordered_map<std::u32string, Forms> kUnits = {
  {U"mAh", {U"milliamperetime", U"milliamperetimer"}},
  {U"x", {U"gang", U"ganger"}},
  {U"km", {U"kilometer", U"kilometer"}},     {U"m", {U"meter", U"meter"}},
  {U"cm", {U"centimeter", U"centimeter"}},   {U"mm", {U"millimeter", U"millimeter"}},
  {U"m²", {U"kvadratmeter", U"kvadratmeter"}}, {U"m2", {U"kvadratmeter", U"kvadratmeter"}},
  {U"kvm", {U"kvadratmeter", U"kvadratmeter"}}, {U"km²", {U"kvadratkilometer", U"kvadratkilometer"}},
  {U"m³", {U"kubikkmeter", U"kubikkmeter"}}, {U"ha", {U"hektar", U"hektar"}},
  {U"kg", {U"kilo", U"kilo"}},               {U"g", {U"gram", U"gram"}},
  {U"mg", {U"milligram", U"milligram"}},     {U"l", {U"liter", U"liter"}},
  {U"dl", {U"desiliter", U"desiliter"}},     {U"cl", {U"centiliter", U"centiliter"}},
  {U"ml", {U"milliliter", U"milliliter"}},   {U"TB", {U"terabyte", U"terabyte"}},
  {U"GB", {U"gigabyte", U"gigabyte"}},       {U"MB", {U"megabyte", U"megabyte"}},
  {U"Hz", {U"hertz", U"hertz"}},             {U"W", {U"watt", U"watt"}},
  {U"kW", {U"kilowatt", U"kilowatt"}},       {U"MW", {U"megawatt", U"megawatt"}},
  {U"GW", {U"gigawatt", U"gigawatt"}},       {U"kWh", {U"kilowattime", U"kilowattimer"}},
  {U"MWh", {U"megawattime", U"megawattimer"}}, {U"GWh", {U"gigawattime", U"gigawattimer"}},
  {U"TWh", {U"terawattime", U"terawattimer"}}, {U"V", {U"volt", U"volt"}},
  {U"km/t", {U"kilometer i timen", U"kilometer i timen"}}, {U"km/h", {U"kilometer i timen", U"kilometer i timen"}},
  {U"°C", {U"grad celsius", U"grader celsius"}}, {U"° C", {U"grad celsius", U"grader celsius"}},
  {U"°", {U"grad", U"grader"}},              {U"min", {U"minutt", U"minutter"}},
  // 52°S, 30° N: a latitude or a longitude
  {U"°N", {U"grad nord", U"grader nord"}}, {U"° N", {U"grad nord", U"grader nord"}},
  {U"°S", {U"grad sør", U"grader sør"}}, {U"° S", {U"grad sør", U"grader sør"}},
  {U"°Ø", {U"grad øst", U"grader øst"}}, {U"° Ø", {U"grad øst", U"grader øst"}},
  {U"°V", {U"grad vest", U"grader vest"}}, {U"° V", {U"grad vest", U"grader vest"}},
  {U"sek", {U"sekund", U"sekunder"}},        {U"hk", {U"hestekraft", U"hestekrefter"}},
  {U"s", {U"sekund", U"sekunder"}},          {U"h", {U"time", U"timer"}},
  {U"°F", {U"grad fahrenheit", U"grader fahrenheit"}},
  {U"dB", {U"desibel", U"desibel"}},         {U"µg", {U"mikrogram", U"mikrogram"}},
  {U"μg", {U"mikrogram", U"mikrogram"}},     {U"gr.", {U"grad", U"grader"}},
  {U"pst", {U"prosent", U"prosent"}},        {U"pst.", {U"prosent", U"prosent"}},
  {U"kcal", {U"kilokalori", U"kilokalorier"}}, {U"Mbps", {U"megabit per sekund", U"megabit per sekund"}},
  {U"Gwh", {U"gigawattime", U"gigawattimer"}}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"en halv"}, {{1, 4}, U"en kvart"}, {{3, 4}, U"tre kvart"},
  // Names: 24/7 (all the time), 7/11 (the shop), 9/11 (the attacks)
  {{24, 7}, U"tjuefire sju"}, {{7, 11}, U"sju elleve"}, {{9, 11}, U"ni elleve"}
};

// Words before numbers joined by a slash, which number something: sak 6/15, gnr 26/51
inline const std::unordered_set<std::u32string> kSlashWords = {
  U"sak", U"gnr", U"gnr.", U"bnr", U"bnr.", U"nummer", U"nr", U"nr.", U"gårdsnummer", U"bruksnummer" // as terms read gnr, bnr
};

// Days before a date written with a slash: tirsdag 6/11
inline const std::unordered_set<std::u32string> kWeekdays = {
  U"mandag", U"tirsdag", U"onsdag", U"torsdag", U"fredag", U"lørdag", U"søndag"
};

// Words before a rating written with a slash: fikk 5/5, med 8/10, fem av fem
inline const std::unordered_set<std::u32string> kRatingWords = {
  U"fikk", U"får", U"fått", U"ga", U"gav", U"gir", U"med"
};

// Words before an ordinal which make it one even before a capital: den 165. Rørosmartnan
inline const std::unordered_set<std::u32string> kArticles = {U"den", U"det", U"de"};

// Words before a clock time written with a dot and a one-digit hour: klokka 8.30, fra 8.00, mandag 9.15
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"kl", U"kl.", U"klokka", U"klokken", U"klokke", U"fra", U"til", U"mellom", U"og", U"ved", U"rundt", U"omkring", U"før",
  U"etter", U"innen", U"siden", U"fram", U"frem", U"inntil", U"tiden", U"tida", U"avgang", U"mandag", U"tirsdag",
  U"onsdag", U"torsdag", U"fredag", U"lørdag", U"søndag"
};

// Compass letters after a coordinate: 86°34'N, 31°16'30V
inline const std::unordered_map<std::u32string, std::u32string> kCompass = {
  {U"N", U"nord"}, {U"S", U"sør"}, {U"Ø", U"øst"}, {U"V", U"vest"}, {U"E", U"øst"}, {U"W", U"vest"}
};

// '70s, 90's, 1950s-tallet: an English decade, syttitallet
inline const Keys kDecadeSuffixes = {U"s-tallet", U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};

// Words before a year: i 1843, ca. 1830 (a year before 1900 that could be a clock time needs one)
inline const std::unordered_set<std::u32string> kYearWords = {
  U"i", U"år", U"året", U"fra", U"til", U"ca", U"cirka", U"siden", U"før", U"etter", U"innen", U"inntil", U"rundt",
  U"omkring", U"mellom", U"og", U"høsten", U"våren", U"sommeren", U"vinteren"
};

// Words before an hour which "kl. 15." closes with a dot: not an ordinal
inline const std::unordered_set<std::u32string> kClockWords = {U"kl", U"kl.", U"klokka", U"klokken", U"klokke"};

// Words after a number of minutes and seconds written with a dot: 22.46 minutter is a duration, not a clock time
inline const std::unordered_set<std::u32string> kDurationWords = {
  U"min", U"min.", U"minutt", U"minutter", U"sek", U"sek.", U"sekund", U"sekunder"
};

// Nouns of the neuter gender which a 1 counts: ett år, ett mål; other nouns take en
inline const std::unordered_set<std::u32string> kNeuterNouns = {
  U"år", U"barn", U"mål", U"poeng", U"minutt", U"sekund", U"døgn", U"kvarter", U"kilo", U"tonn", U"hus", U"land",
  U"liv", U"menneske", U"stykk", U"eksemplar", U"lag", U"sett", U"spill", U"skudd", U"tilfelle", U"forslag",
  U"gram", U"kilogram", U"milligram", U"pund"
};

// Starts of words of sport, which make a range of goals a score: vant 3-0, en 2-2-kamp. Not poeng or lag,
// which also start poengtere and lage
inline const Keys kSportWords = {
  U"kamp", U"vant", U"vinn", U"seier", U"seir", U"tapte", U"pause", U"borte", U"spiller", U"trener", U"keeper", U"uavgjort", U"scor", U"eliteserie", U"obos", U"cup", U"finale",
  U"semifinale", U"kvartfinale", U"omgang", U"fotball", U"håndball", U"hockey", U"tabell", U"utlign", U"redusert",
  U"premier", U"league", U"vm", U"straffespark", U"sluttsiffer", U"hjemmekamp", U"bortekamp", U"borteseier",
  U"hjemmeseier", U"derby", U"seriestart", U"mål"
};

// Words after a rising range which make it one even in a text of sport: 75-80 prosent, 2-3 uker
inline const std::unordered_set<std::u32string> kRangeNouns = {
  U"prosent", U"år", U"minutter", U"timer", U"dager", U"uker", U"måneder", U"grader", U"meter", U"kilometer",
  U"kroner", U"personer", U"ganger"
};

// Nouns joined to a score by a hyphen: en 1-0-seier, en 3-3-kamp
inline const Keys kScoreNouns = {
  U"seier", U"seir", U"ledelse", U"tap", U"nederlag", U"scoring", U"mål", U"kamp", U"føring", U"triumf", U"resultat"
};

// Currencies written as words which also come before an amount: kr 200
inline const Keys kPrefixCurrencies = {U"kr"};

// Harald V (Harald den femte), kapittel III (tre)
inline const RomanCues kRomanCues = {
  .names = {
    U"harald", U"olav", U"haakon", U"håkon", U"christian", U"kristian", U"frederik", U"fredrik", U"magnus",
    U"sverre", U"karl", U"carl", U"gustav", U"oscar", U"oskar", U"elizabeth", U"elisabeth", U"henrik", U"ludvig",
    U"louis", U"george", U"edward", U"napoleon", U"benedikt", U"johannes", U"paul", U"pius", U"leo", U"gregor",
    U"frans", U"charles", U"william", U"henry", U"richard", U"filip", U"felipe", U"juan", U"august", U"klotar", U"soliman",
    U"sulejman", U"jacob", U"jakob", U"james", U"erik", U"eirik", U"valdemar", U"peter", U"wilhelm", U"alexander"
  },
  .before = {U"kapittel", U"del", U"bind", U"fase", U"klasse", U"sesong", U"akt", U"vedlegg", U"avsnitt"},
  .after = {}
};

// 17.05.2024, 17/5/2024, 17-05-2024, 3.6.15, and without the year after a closing separator: 26.02.
inline const DateFormat kDateFormat = {
  .separators = U"-/.", .boundaries = U".,/-", .year_required = false, .short_year = true, .closing_separator = true
};

// 22 33 44 55, 915 12 345: a number of eight digits in its groups
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 2}, {2, 2}, {2, 2}, {2, 2}}, .separators = U" "},
  {.groups = {{3, 3}, {2, 2}, {3, 3}}, .separators = U" "}
};

// What an amount is counted by after a slash: 12 kr/kg, tolv kroner kiloen
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"t", U"i timen"},     {U"time", U"i timen"},   {U"h", U"i timen"},       {U"min", U"i minuttet"},
  {U"s", U"i sekundet"},  {U"dag", U"per dag"},    {U"døgn", U"i døgnet"},   {U"uke", U"i uka"},
  {U"mnd", U"i måneden"}, {U"måned", U"i måneden"}, {U"år", U"i året"},     {U"kg", U"per kilo"},
  {U"l", U"per liter"},   {U"km", U"per kilometer"}, {U"m", U"per meter"},   {U"m²", U"per kvadratmeter"},
  {U"m2", U"per kvadratmeter"}, {U"kWh", U"per kilowattime"}, {U"person", U"per person"}, {U"stk", U"per stykk"}
};

inline const Notation kNotation = {
  .group_separators = U".   ", .decimal_separators = U",.", .time_separators = U":.", .time_suffixes = {},
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .per = kPer, .whole_seconds = false,
  .code_cues = {U"nummer", U"id"},
  .duration_cues = {U"varte", U"varer", U"varighet"},
  .duration_phrases = {U"varighet på", U"varighet er", U"varighet var", U"varigheten er", U"varigheten var",
                       U"varte bare", U"varte kun"},
  .minute_words = {U"minutter", U"min"},
  .versions = {U"versjon", U"versjonen"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"punkt", .dot = U"punktum", .range = U" til ", .by = U"ganger", .score = U"-", .minus = U"minus",
  .plus = U"pluss", .fraction = U" og ", .half = U" og en halv", .rating = U"av",
  .between = {{U"mellom", U" og "}}
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::after_digit;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Context;
using ::verbalis::text::Readings;

inline const Readings kSymbols = {
  {U"§§", {U"paragrafer"}},
  // €5,-, 249,-: a round price, its ",-" unsaid
  {U",-", {{U"", after_digit}}},
  {U"&", {U"og"}},       {U"€", {U"euro"}},      {U"$", {U"dollar"}},  {U"£", {U"pund"}},     {U"+", {U"pluss"}},
  {U"=", {U"er lik"}},   {U"@", {U"krøllalfa"}}, {U"%", {U"prosent"}}, {U"°", {U"grader"}},   {U"#", {{U"sharp", ::verbalis::text::after_note}, U"emneknagg"}},
  {U"²", {U"i andre"}},  {U"π", {U"pi"}},        {U"×", {U"ganger"}}, {U"÷", {U"minus"}},  {U"½", {U"en halv"}},  {U"§", {U"paragraf"}},
  {U"≥", {U"større enn eller lik"}},
  {U"≤", {U"mindre enn eller lik"}},
  {U"±", {U"pluss minus"}},
  {U"+/-", {U"pluss minus"}},
  {U"*", {{U"ganger", between_numbers}}},
  // Only before a number: p<0.05, ~145 kr
  {U"<", {{U"mindre enn", before_value}}},
  {U">", {{U"større enn", compares_name}, {U"mer enn", before_value}}},
  {U"~", {{U"cirka", before_value}}},
  {U"≈", {{U"cirka", before_value}}}
};

// Days of a month, the word before a month abbreviation in a date: 2. jan. 2003
inline const std::unordered_set<std::u32string> kDays = [] {
  std::unordered_set<std::u32string> days;
  for (char32_t day = 1; day <= 31; day++) {
    std::u32string tens(1, U'0' + day / 10), ones(1, U'0' + day % 10);
    days.insert(day < 10 ? ones : tens + ones);
  }
  return days;
}();

using ::verbalis::steps::Terms;

inline const Terms kTerms = {
  .abbreviations = {
    {U"#", {{U"nummer", before_number}}},
    {U"fig.", {{U"figur", before_number}}},
    {U"Fig.", {{U"figur", before_number}}},
    {U"No.", {{U"nummer", before_number}}},
    // Before a number only: s. 5, kl 14; but kr. 200 is an amount
    {U"kr.", {{U"kroner", [](const Context& context) { return !before_number(context); }}}},
    {U"s.", {{U"side", before_number}}},
    {U"kap.", {{U"kapittel", before_number}}},
    {U"kl", {{U"klokka", before_number}}},
    {U"nr", {{U"nummer", before_number}}},
    // Before a name: dr. Hansen
    {U"dr.", {{U"doktor", before_name}}},
    {U"Dr.", {{U"doktor", before_name}}},
    {U"prof.", {{U"professor", before_name}}},
    {U"Prof.", {{U"professor", before_name}}},
    // After a day: 2. jan. 2003
    {U"jan.", {{U"januar", after_any(kDays)}}},
    {U"feb.", {{U"februar", after_any(kDays)}}},
    {U"apr.", {{U"april", after_any(kDays)}}},
    {U"jun.", {{U"juni", after_any(kDays)}}},
    {U"jul.", {{U"juli", after_any(kDays)}}},
    {U"aug.", {{U"august", after_any(kDays)}}},
    {U"sep.", {{U"september", after_any(kDays)}}},
    {U"sept.", {{U"september", after_any(kDays)}}},
    {U"okt.", {{U"oktober", after_any(kDays)}}},
    {U"nov.", {{U"november", after_any(kDays)}}},
    {U"des.", {{U"desember", after_any(kDays)}}},
    // Anywhere
    {U"kl.", {U"klokka"}},
    {U"nr.", {U"nummer"}},
    {U"Nr.", {U"nummer"}},
    {U"ca", {U"cirka"}},
    {U"f. eks.", {U"for eksempel"}},
    {U"f. eks", {U"for eksempel"}},
    {U"f.eks", {U"for eksempel"}},
    {U"pkt.", {U"punkt"}},
    {U"pkt", {U"punkt"}},
    {U"bl.a.", {U"blant annet"}},
    {U"f.eks.", {U"for eksempel"}},
    {U"ca.", {U"cirka"}},
    {U"osv.", {U"og så videre"}},
    {U"dvs.", {U"det vil si"}},
    {U"pga.", {U"på grunn av"}},
    {U"mht.", {U"med hensyn til"}},
    {U"ift.", {U"i forhold til"}},
    {U"ifm.", {U"i forbindelse med"}},
    {U"iflg.", {U"ifølge"}},
    {U"evt.", {U"eventuelt"}},
    {U"ev.", {U"eventuelt"}},
    {U"inkl.", {U"inkludert"}},
    {U"ekskl.", {U"eksklusiv"}},
    {U"jf.", {U"jamfør"}},
    {U"hhv.", {U"henholdsvis"}},
    {U"m.m.", {U"med mer"}},
    {U"mv.", {U"med videre"}},
    {U"o.l.", {U"og lignende"}},
    {U"etc.", {U"et cetera"}},
    {U"tlf.", {U"telefon"}},
    {U"pr.", {U"per"}},
    {U"pr", {U"per"}},
    {U"gnr.", {U"gårdsnummer"}},
    {U"gnr", {U"gårdsnummer"}},
    {U"Gnr", {U"gårdsnummer"}},
    {U"bnr.", {U"bruksnummer"}},
    {U"bnr", {U"bruksnummer"}},
    {U"Tlf.", {U"telefon"}},
    {U"t.o.m.", {U"til og med"}},
    {U"f.o.m.", {U"fra og med"}},
    {U"t.v.", {U"til venstre"}},
    {U"t.h.", {U"til høyre"}},
    {U"stk.", {U"stykk"}},
    {U"ang.", {U"angående"}},
    {U"vs.", {U"versus"}},
    {U"e.Kr.", {U"etter Kristus"}},
    {U"e.kr.", {U"etter Kristus"}},
    {U"e. Kr.", {U"etter Kristus"}},
    {U"f.Kr.", {U"før Kristus"}},
    {U"f.kr.", {U"før Kristus"}},
    {U"f. Kr.", {U"før Kristus"}},
    {U"f.v.", {U"fra venstre"}},
    {U"jr.", {U"junior"}},
    {U"Jr.", {U"junior"}},
    {U"Hr.", {U"herr"}},
    {U"moh.", {U"meter over havet"}},
    {U"moh", {U"meter over havet"}},
    {U"m.o.h.", {U"meter over havet"}},
    {U"Univ.", {U"University"}},
    {U"Ltd.", {U"Limited"}},
    {U"Ltd", {U"Limited"}},
    // per pers.: per person
    {U"pers.", {{U"person", after_any({U"per", U"pr"})}}},
  },
  .web = {.dot = U"punktum", .at = U"krøllalfa", .slash = U"skråstrek", .hyphen = U"bindestrek", .underscore = U"understrek", .backslash = U"omvendt skråstrek", .colon = U"kolon", .tilde = U"tilde",
          .digits = {U"null", U"en", U"to", U"tre", U"fire", U"fem", U"seks", U"sju", U"åtte", U"ni"}},
  .closing = {U"osv.", U"etc.", U"m.m.", U"mv.", U"o.l."}
};

} // namespace verbalis::languages::nb
