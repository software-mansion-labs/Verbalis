#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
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

namespace verbalis::languages::da {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"nul",  U"en",     U"to",   U"tre",     U"fire",    U"fem",    U"seks",    U"syv",    U"otte",   U"ni",
  U"ti",   U"elleve", U"tolv", U"tretten", U"fjorten", U"femten", U"seksten", U"sytten", U"atten",  U"nitten"
};

// The vigesimal tens: halvtreds is half of the third score (50), tres three score (60)
inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"tyve", U"tredive", U"fyrre", U"halvtreds", U"tres", U"halvfjerds", U"firs", U"halvfems"
};

// The ordinals of 0 to 19, which the ordinals of larger numbers end in: hundrede og første, enogtyvende
inline constexpr std::array<std::u32string_view, 20> kOrdinalOnes = {
  U"nulte",   U"første",   U"anden",     U"tredje",    U"fjerde",   U"femte",     U"sjette",
  U"syvende", U"ottende",  U"niende",    U"tiende",    U"ellevte",  U"tolvte",    U"trettende",
  U"fjortende", U"femtende", U"sekstende", U"syttende", U"attende", U"nittende"
};

inline constexpr std::array<std::u32string_view, 10> kOrdinalTens = {
  U"",       U"",           U"tyvende",       U"tredivte",          U"fyrretyvende", U"halvtredsindstyvende",
  U"tresindstyvende", U"halvfjerdsindstyvende", U"firsindstyvende", U"halvfemsindstyvende"
};

// 80'erne: firserne; 00'erne: nullerne (the 2000s)
inline constexpr std::array<std::u32string_view, 10> kDecades = {
  U"nullerne", U"tierne",     U"tyverne",    U"trediverne", U"fyrrerne",
  U"halvtredserne", U"tresserne", U"halvfjerdserne", U"firserne", U"halvfemserne"
};

inline const std::vector<std::u32string> kMonths = {
  U"januar", U"februar", U"marts",     U"april",   U"maj",      U"juni",
  U"juli",   U"august",  U"september", U"oktober", U"november", U"december"
};

// Nouns of the neuter gender, which take et for 1: et år, et kilo, et mål
inline const std::unordered_set<std::u32string> kNeuter = {
  U"år",      U"barn",    U"mål",     U"point",  U"minut",   U"sekund",   U"kilo",      U"gram",    U"ton",
  U"milligram", U"mikrogram", U"sted", U"hus",   U"land",    U"stykke",   U"styk",      U"døgn",    U"kvarter",
  U"glas",    U"tal",     U"ord",     U"liv",     U"menneske", U"hold",   U"spil",      U"nummer",  U"skud",
  U"medlem",  U"parti",   U"firma",   U"selskab", U"mandat",  U"øjeblik", U"eksempel", U"forsøg",  U"projekt",
  U"procentpoint", U"styks", U"halvår", U"kvartal", U"semester", U"afsnit", U"kapitel"
};

// Currencies with the name of their hundredth: 249,50 kr., to hundrede og niogfyrre kroner og halvtreds øre
struct Currency {
  Forms name;
  std::u32string cents; // Empty if none: 2,50 pund reads with komma
};

inline const std::unordered_map<std::u32string, Currency> kCurrencies = {
  {U"¢", {{U"cent", U"cent"}, U""}},
  {U"kr.", {{U"krone", U"kroner"}, U"øre"}},        {U"kr", {{U"krone", U"kroner"}, U"øre"}},
  {U"kroner", {{U"krone", U"kroner"}, U"øre"}},     {U"DKK", {{U"krone", U"kroner"}, U"øre"}},
  {U",-", {{U"krone", U"kroner"}, U"øre"}},         {U",- kr.", {{U"krone", U"kroner"}, U"øre"}},
  {U",-kr.", {{U"krone", U"kroner"}, U"øre"}},
  {U"€", {{U"euro", U"euro"}, U"cent"}},            {U"euro", {{U"euro", U"euro"}, U"cent"}},
  {U"EUR", {{U"euro", U"euro"}, U"cent"}},          {U"$", {{U"dollar", U"dollar"}, U"cent"}},
  {U"dollar", {{U"dollar", U"dollar"}, U"cent"}},   {U"USD", {{U"dollar", U"dollar"}, U"cent"}},
  {U"£", {{U"pund", U"pund"}, U""}},                     {U"GBP", {{U"pund", U"pund"}, U""}},
  {U"SEK", {{U"svensk krone", U"svenske kroner"}, U"øre"}},
  {U"NOK", {{U"norsk krone", U"norske kroner"}, U"øre"}},
  {U"CHF", {{U"schweizerfranc", U"schweizerfranc"}, U""}}
};

inline const std::unordered_map<std::u32string, Forms> kScales = {
  {U"million", {U"million", U"millioner"}},   {U"millioner", {U"million", U"millioner"}},
  {U"mio.", {U"million", U"millioner"}},      {U"mio", {U"million", U"millioner"}},
  {U"milliard", {U"milliard", U"milliarder"}}, {U"milliarder", {U"milliard", U"milliarder"}},
  {U"mia.", {U"milliard", U"milliarder"}},    {U"mia", {U"milliard", U"milliarder"}},
  {U"billion", {U"billion", U"billioner"}},   {U"billioner", {U"billion", U"billioner"}},
  {U"mil.", {U"million", U"millioner"}},      {U"mill.", {U"million", U"millioner"}},
  {U"k", {U"tusind", U"tusind"}}
};

inline const std::unordered_map<std::u32string, Forms> kUnits = {
  {U"mAh", {U"milliamperetime", U"milliamperetimer"}},
  {U"x", {U"gang", U"gange"}},
  {U"km", {U"kilometer", U"kilometer"}},        {U"m", {U"meter", U"meter"}},
  {U"cm", {U"centimeter", U"centimeter"}},      {U"mm", {U"millimeter", U"millimeter"}},
  {U"m²", {U"kvadratmeter", U"kvadratmeter"}},  {U"m2", {U"kvadratmeter", U"kvadratmeter"}},
  {U"km²", {U"kvadratkilometer", U"kvadratkilometer"}}, {U"km2", {U"kvadratkilometer", U"kvadratkilometer"}},
  {U"m³", {U"kubikmeter", U"kubikmeter"}},      {U"m3", {U"kubikmeter", U"kubikmeter"}},
  {U"ha", {U"hektar", U"hektar"}},              {U"kg", {U"kilo", U"kilo"}},
  {U"g", {U"gram", U"gram"}},                   {U"gr", {U"gram", U"gram"}},
  {U"mg", {U"milligram", U"milligram"}},        {U"t", {U"ton", U"ton"}},
  {U"l", {U"liter", U"liter"}},                 {U"ml", {U"milliliter", U"milliliter"}},
  {U"cl", {U"centiliter", U"centiliter"}},      {U"dl", {U"deciliter", U"deciliter"}},
  {U"TB", {U"terabyte", U"terabyte"}},          {U"GB", {U"gigabyte", U"gigabyte"}},
  {U"MB", {U"megabyte", U"megabyte"}},          {U"Hz", {U"hertz", U"hertz"}},
  {U"W", {U"watt", U"watt"}},                   {U"kW", {U"kilowatt", U"kilowatt"}},
  {U"MW", {U"megawatt", U"megawatt"}},          {U"GW", {U"gigawatt", U"gigawatt"}},
  {U"kWh", {U"kilowatttime", U"kilowatttimer"}}, {U"MWh", {U"megawatttime", U"megawatttimer"}},
  {U"GWh", {U"gigawatttime", U"gigawatttimer"}}, {U"TWh", {U"terawatttime", U"terawatttimer"}},
  {U"V", {U"volt", U"volt"}},
  {U"km/t", {U"kilometer i timen", U"kilometer i timen"}}, {U"km/h", {U"kilometer i timen", U"kilometer i timen"}},
  {U"°C", {U"grad celsius", U"grader celsius"}}, {U"° C", {U"grad celsius", U"grader celsius"}},
  {U"°", {U"grad", U"grader"}},                 {U"min", {U"minut", U"minutter"}},
  {U"sek.", {U"sekund", U"sekunder"}},          {U"sek", {U"sekund", U"sekunder"}},
  {U"s", {U"sekund", U"sekunder"}},             {U"hk", {U"hestekraft", U"hestekræfter"}},
  {U"h", {U"time", U"timer"}},                  {U"°F", {U"grad fahrenheit", U"grader fahrenheit"}},
  {U"dB", {U"decibel", U"decibel"}},            {U"µg", {U"mikrogram", U"mikrogram"}},
  {U"μg", {U"mikrogram", U"mikrogram"}},        {U"kvm", {U"kvadratmeter", U"kvadratmeter"}},
  {U"MP", {U"megapixel", U"megapixel"}},        {U"EJ", {U"eksajoule", U"eksajoule"}},
  {U"atm.", {U"atmosfære", U"atmosfærer"}},    {U"atm", {U"atmosfære", U"atmosfærer"}},
  {U"°K", {U"grad kelvin", U"grader kelvin"}}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"en halv"}, {{1, 4}, U"en kvart"}, {{3, 4}, U"tre kvart"}, {{24, 7}, U"fireogtyve syv"}
};

// Words before a day and a month written with a slash: den 17/5, fra 28/3
inline const std::unordered_set<std::u32string> kDateWords = {
  U"den",    U"d",      U"fra",     U"til",    U"siden",  U"mandag", U"tirsdag",
  U"onsdag", U"torsdag", U"fredag", U"lørdag", U"søndag", U"dateret"
};

// Words before a day and a month that would otherwise be a half or a quarter: den 1/2
inline const std::unordered_set<std::u32string> kDayWords = {U"den", U"d"};

// Starts of words of sport, which make a range of goals a score: vandt 2-1, spillede 2-2
inline const Keys kSportWords = {
  U"kamp",    U"vandt",    U"vinde",    U"vinder",   U"sejr",     U"tabte",    U"nederlag", U"uafgjort", U"stilling",
  U"mål",     U"scor",     U"halvleg",  U"pause",    U"fodbold",  U"håndbold", U"holdet",   U"liga",     U"superliga",
  U"landshold", U"finale", U"slutspil", U"turnering", U"point",   U"spillede", U"match",    U"mester",   U"pokal",
  U"hjemmebane", U"udebane", U"føring", U"udlign",   U"reducer",  U"træner",   U"besejr",   U"slog",     U"klub",
  U"fck",     U"brøndby",  U"agf",      U"aab",      U"fcm",      U"league",   U"sættet",   U"tennis",   U"ishockey",
  U"semifinale", U"opgør",   U"spille",   U"fører",    U"sæt"
};

// Capitalized nouns after an ordinal, which a sentence doesn't start with: 2. Verdenskrig, 1. Division
inline const std::unordered_set<std::u32string> kOrdinalNouns = {
  U"verdenskrig", U"verdenskrigs", U"division", U"divisions", U"juledag", U"påskedag", U"pinsedag", U"advent",
  U"mosebog", U"div"
};

// Christian IV (Christian den Fjerde), kapitel IV (fire)
inline const RomanCues kRomanCues = {
  .names = {
    U"christian", U"frederik", U"margrethe", U"valdemar", U"erik", U"knud", U"hans", U"oluf", U"harald", U"gorm",
    U"sven", U"karl", U"gustav", U"henrik", U"ludvig", U"elizabeth", U"elisabeth", U"george", U"charles",
    U"napoleon", U"paul", U"johannes", U"benedikt", U"pius", U"leo", U"gregor", U"edward", U"richard", U"henry",
    U"filip", U"louis", U"peter", U"alexander", U"nikolaj", U"wilhelm", U"olav", U"haakon", U"carl", U"poul",
    U"georg", U"frans", U"otto", U"johan", U"magnus"
  },
  .before = {U"kapitel", U"del", U"bind", U"fase", U"akt", U"sæson", U"klasse", U"bilag", U"afsnit", U"side"},
  .after = {}
};

// Christian IX's: a regnal number in the genitive
inline const Keys kRomanSuffixes = {U"'s"};

// Words of approximation before a time: klokken cirka 1630
inline const std::unordered_set<std::u32string> kAbout = {U"cirka", U"ca", U"omkring", U"ved"};

// 90'erne, 1990'erne, 80'ernes, 1970s: the decades
inline const Keys kDecadeSuffixes = {U"ernes", U"erne", U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};

// 17.05.2024, 17-05-2024, 17/05/2024: with its year
inline const DateFormat kDateFormat = {
  .separators = U"-/.", .boundaries = U".,/-", .short_year = false, .suffixes = {}, .months = {}
};

// 06.07.16, 15.9.02, den 29.4.: with dots and a two-digit year or none
inline const DateFormat kDottedDateFormat = {
  .separators = U".", .boundaries = U".,/-", .year_required = false, .short_year = true, .suffixes = {},
  .full_years = true, .months = {}
};

// 12 34 56 78, 3529 9660: eight digits, said in pairs
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 2}, {2, 2}, {2, 2}, {2, 2}}, .separators = U" ", .prefix = U""},
  {.groups = {{4, 4}, {4, 4}}, .separators = U" ", .prefix = U""}
};

// What an amount is counted by after a slash: 12 kr./kg, tolv kroner per kilo
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"t", U"i timen"},       {U"time", U"i timen"},    {U"h", U"i timen"},       {U"min", U"i minuttet"},
  {U"s", U"i sekundet"},    {U"dag", U"om dagen"},    {U"døgn", U"i døgnet"},   {U"uge", U"om ugen"},
  {U"md.", U"om måneden"},  {U"måned", U"om måneden"}, {U"år", U"om året"},     {U"kg", U"per kilo"},
  {U"l", U"per liter"},     {U"km", U"per kilometer"}, {U"m", U"per meter"},    {U"m²", U"per kvadratmeter"},
  {U"m2", U"per kvadratmeter"}, {U"kWh", U"per kilowatttime"}, {U"person", U"per person"}, {U"stk.", U"per styk"}
};

inline const Notation kNotation = {
  .group_separators = U".   ", .decimal_separators = U",.", .time_separators = U":.", .time_suffixes = {},
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true, .short_seasons = true,
  .per = kPer,
  .code_cues = {U"nummer", U"id"},
  .duration_cues = {U"varede", U"varer", U"varighed"},
  .duration_phrases = {U"varighed er", U"varighed var", U"varighed på", U"varigheden er", U"varigheden var",
                       U"varede kun"},
  .minute_words = {U"minutter", U"min"},
  .versions = {U"version", U"versionen"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"punkt", .dot = U"punktum", .range = U" til ", .by = U"gange", .score = U"-", .minus = U"minus",
  .plus = U"plus", .fraction = U" og ", .half = U" og en halv", .rating = U"ud af",
  .between = {{U"mellem", U" og "}}
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::Readings;

// (*1954): a star before a year in brackets marks a birth
inline const ::verbalis::text::Condition kBorn = [](const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  return head.ends_with(U'(') && tail.size() >= 4 &&
         std::all_of(tail.begin(), tail.begin() + 4, [](char32_t c) { return ::verbalis::text::unicode::isdigit(c); });
};

inline const Readings kSymbols = {
  {U"§§", {U"paragraffer"}},
  {U"&", {U"og"}},       {U"€", {U"euro"}},        {U"$", {U"dollar"}},  {U"£", {U"pund"}},     {U"+", {U"plus"}},
  {U"=", {U"er lig med"}}, {U"@", {U"snabel-a"}},  {U"%", {U"procent"}}, {U"°", {U"grader"}},   {U"#", {{U"sharp", ::verbalis::text::after_note}, U"havelåge"}},
  {U"²", {U"i anden"}},  {U"π", {U"pi"}},          {U"×", {U"gange"}},   {U"½", {U"en halv"}},  {U"§", {U"paragraf"}},
  {U"≥", {U"større end eller lig med"}},
  {U"≤", {U"mindre end eller lig med"}},
  {U"±", {U"plus minus"}},
  {U"+/-", {U"plus minus"}},
  {U"*", {{U"gange", between_numbers}, {U"født", kBorn}}},
  {U"÷", {U"minus"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"mindre end", before_value}}},
  {U">", {{U"større end", compares_name}, {U"mere end", before_value}}},
  {U"~", {{U"cirka", before_value}}},
  {U"≈", {{U"cirka", before_value}}}
};

// Not right after a number, which reads it as a unit or a scale: mm. is med mere, but 5 mm. millimeter; tre mia. kr.
// is milliarder kroner, but 3 mia. kr. and 80,- kr. are amounts
inline const ::verbalis::text::Condition kNotAfterNumber = [](const ::verbalis::text::Context& context) {
  auto counted = [](const std::u32string& word) {
    return std::ranges::any_of(word, [](char32_t c) { return ::verbalis::text::unicode::isdigit(c); });
  };
  static const std::unordered_set<std::u32string> scales = {U"mio", U"mia", U"mil", U"mill"};
  std::u32string word = context.before();
  return !counted(word) && !(scales.contains(word) && counted(context.before(2)));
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
    // Before a number only: f. 1957, s. 12, stk. 2
    {U"f.", {{U"født", before_number}}},
    {U"s.", {{U"side", before_number}}},
    {U"kap.", {{U"kapitel", before_number}}},
    {U"d.", {{U"den", before_number}}},
    {U"stk.", {{U"stykke", before_number}, {U"styk"}}},
    {U"Stk.", {{U"Stykke", before_number}}},
    {U"S.", {{U"Side", before_number}, {U"syd", ::verbalis::text::after_degrees}}},
    // After degrees: 83° S, 173° 20′ V.
    {U"S", {{U"syd", ::verbalis::text::after_degrees}}},
    {U"N", {{U"nord", ::verbalis::text::after_degrees}}},
    {U"N.", {{U"nord", ::verbalis::text::after_degrees}}},
    {U"Ø", {{U"øst", ::verbalis::text::after_degrees}}},
    {U"Ø.", {{U"øst", ::verbalis::text::after_degrees}}},
    {U"V", {{U"vest", ::verbalis::text::after_degrees}}},
    {U"V.", {{U"vest", ::verbalis::text::after_degrees}}},
    {U"p.", {{U"side", before_number}}},
    {U"str.", {{U"størrelse", before_number}}},
    {U"kl", {{U"klokken", before_number}}},
    // After pr.: 10.000 kr. pr. kg
    {U"kg", {{U"kilo", after_any({U"pr", U"per"})}}},
    // Before a name: hr. Jensen, Skt. Hans
    {U"hr.", {{U"hr", before_name}}},
    {U"Hr.", {{U"hr", before_name}}},
    {U"dr.", {{U"doktor", before_name}}},
    {U"Dr.", {{U"doktor", before_name}}},
    {U"prof.", {{U"professor", before_name}}},
    {U"Prof.", {{U"professor", before_name}}},
    {U"Skt.", {{U"Sankt", before_name}}},
    {U"Sct.", {{U"Sankt", before_name}}},
    // After a day: 2. jan. 2003
    {U"jan.", {{U"januar", after_any(kDays)}}},
    {U"feb.", {{U"februar", after_any(kDays)}}},
    {U"mar.", {{U"marts", after_any(kDays)}}},
    {U"apr.", {{U"april", after_any(kDays)}}},
    {U"jun.", {{U"juni", after_any(kDays)}}},
    {U"jul.", {{U"juli", after_any(kDays)}}},
    {U"aug.", {{U"august", after_any(kDays)}}},
    {U"sep.", {{U"september", after_any(kDays)}}},
    {U"sept.", {{U"september", after_any(kDays)}}},
    {U"okt.", {{U"oktober", after_any(kDays)}}},
    {U"nov.", {{U"november", after_any(kDays)}}},
    {U"dec.", {{U"december", after_any(kDays)}}},
    // Not after a number, where they are a unit or a scale: mm. (med mere), tre mia. kr.
    {U"mm.", {{U"med mere", kNotAfterNumber}}},
    {U"mio.", {{U"millioner", kNotAfterNumber}}},
    {U"mia.", {{U"milliarder", kNotAfterNumber}}},
    {U"mil.", {{U"millioner", kNotAfterNumber}}},
    {U"mill.", {{U"millioner", kNotAfterNumber}}},
    {U"kr.", {{U"kroner", kNotAfterNumber}}},
    // Anywhere
    {U"nr.", {U"nummer"}},
    {U"Nr.", {U"nummer"}},
    {U"kl.", {U"klokken"}},
    {U"Kl.", {U"Klokken"}},
    {U"Bl.a.", {U"Blandt andet"}},
    {U"bl.a", {U"blandt andet"}},
    {U"F.eks.", {U"For eksempel"}},
    {U"f.eks", {U"for eksempel"}},
    {U"Ca.", {U"Cirka"}},
    {U"ca", {U"cirka"}},
    {U"hhv.", {U"henholdsvis"}},
    {U"a/s", {U"aktieselskab"}},
    {U"mdr.", {U"måneder"}},
    {U"tsk.", {U"teskefuld"}},
    {U"årh.", {U"århundrede"}},
    {U"Div.", {U"division"}},
    {U"bl.a.", {U"blandt andet"}},
    {U"Dvs.", {U"Det vil sige"}},
    {U"Adm.", {U"Administrerende"}},
    {U"adm.", {U"administrerende"}},
    {U"Dvs", {U"Det vil sige"}},
    {U"f.eks.", {U"for eksempel"}},
    {U"fx", {U"for eksempel"}},
    {U"fx.", {U"for eksempel"}},
    {U"ca.", {U"cirka"}},
    {U"omkr.", {U"omkring"}},
    {U"osv.", {U"og så videre"}},
    {U"dvs.", {U"det vil sige"}},
    {U"pga.", {U"på grund af"}},
    {U"jf.", {U"jævnfør"}},
    {U"mht.", {U"med hensyn til"}},
    {U"iflg.", {U"ifølge"}},
    {U"ifm.", {U"i forbindelse med"}},
    {U"ift.", {U"i forhold til"}},
    {U"vha.", {U"ved hjælp af"}},
    {U"inkl.", {U"inklusive"}},
    {U"ekskl.", {U"eksklusive"}},
    {U"evt.", {U"eventuelt"}},
    {U"mv.", {U"med videre"}},
    {U"m.v.", {U"med videre"}},
    {U"m.m.", {U"med mere"}},
    {U"mfl.", {U"med flere"}},
    {U"m.fl.", {U"med flere"}},
    {U"o.l.", {U"og lignende"}},
    {U"ang.", {U"angående"}},
    {U"tlf.", {U"telefon"}},
    {U"Tlf.", {U"Telefon"}},
    {U"pct.", {U"procent"}},
    {U"pr.", {U"per"}},
    {U"Pr.", {U"Per"}},
    {U"Fx", {U"For eksempel"}},
    {U"pct", {U"procent"}},
    {U"ifm", {U"i forbindelse med"}},
    {U"f.Kr.", {U"før Kristus"}},
    {U"e.Kr.", {U"efter Kristus"}},
    {U"f.v.t.", {U"før vor tidsregning"}},
    {U"e.v.t.", {U"efter vor tidsregning"}},
    {U"maks.", {U"maksimalt"}},
    {U"max.", {U"maksimalt"}},
    {U"etc.", {U"et cetera"}},
    {U"vs.", {U"versus"}},
  },
  .web = {.dot = U"punktum", .at = U"snabel-a", .slash = U"skråstreg", .hyphen = U"bindestreg",
          .underscore = U"understreg", .backslash = U"omvendt skråstreg", .colon = U"kolon", .tilde = U"tilde",
          .digits = {U"nul", U"en", U"to", U"tre", U"fire", U"fem", U"seks", U"syv", U"otte", U"ni"}},
  .closing = {U"osv.", U"mv.", U"m.v.", U"m.m.", U"mfl.", U"m.fl.", U"etc.", U"pct.", U"o.l.", U"mm.", U"mdr.",
              U"Div.", U"årh.", U"Ca.", U"S.", U"N.", U"Ø.", U"V.", U"f.Kr.", U"e.Kr.", U"f.v.t.", U"e.v.t."}
};

} // namespace verbalis::languages::da
