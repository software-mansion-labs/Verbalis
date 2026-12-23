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

namespace verbalis::languages::nl {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"nul",  U"een",  U"twee",   U"drie",    U"vier",     U"vijf",     U"zes",     U"zeven",     U"acht",     U"negen",
  U"tien", U"elf",  U"twaalf", U"dertien", U"veertien", U"vijftien", U"zestien", U"zeventien", U"achttien", U"negentien"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"twintig", U"dertig", U"veertig", U"vijftig", U"zestig", U"zeventig", U"tachtig", U"negentig"
};

// The ordinals of 1 to 19, which the ordinals of larger numbers end in: honderdeerste, eenentwintigste
inline constexpr std::array<std::u32string_view, 20> kOrdinalOnes = {
  U"nulde",  U"eerste", U"tweede",   U"derde",     U"vierde",     U"vijfde",     U"zesde",     U"zevende",
  U"achtste", U"negende", U"tiende",  U"elfde",     U"twaalfde",   U"dertiende",  U"veertiende", U"vijftiende",
  U"zestiende", U"zeventiende", U"achttiende", U"negentiende"
};

inline const std::vector<std::u32string> kMonths = {
  U"januari", U"februari", U"maart",     U"april",   U"mei",      U"juni",
  U"juli",    U"augustus", U"september", U"oktober", U"november", U"december"
};

// Currencies: Dutch says them in the singular after any number (tien euro, vijf dollar)
inline const std::unordered_map<std::u32string, std::u32string> kCurrencies = {
  {U"¢", U"cent"},
  {U"€", U"euro"},    {U"euro", U"euro"},     {U"EUR", U"euro"},  {U"$", U"dollar"}, {U"dollar", U"dollar"},
  {U"USD", U"dollar"}, {U"£", U"pond"},        {U"GBP", U"pond"},  {U"CHF", U"Zwitserse frank"},
  {U"¥", U"yen"},     {U"JPY", U"yen"}
};

inline const std::unordered_map<std::u32string, Forms> kScales = {
  {U"miljoen", {U"miljoen", U"miljoen"}}, {U"mln.", {U"miljoen", U"miljoen"}}, {U"mln", {U"miljoen", U"miljoen"}},
  {U"miljard", {U"miljard", U"miljard"}}, {U"mld.", {U"miljard", U"miljard"}}, {U"mld", {U"miljard", U"miljard"}},
  {U"mrd.", {U"miljard", U"miljard"}},   {U"mrd", {U"miljard", U"miljard"}},
  {U"biljoen", {U"biljoen", U"biljoen"}}, {U"k", {U"duizend", U"duizend"}}
};

inline const std::unordered_map<std::u32string, Forms> kUnits = {
  {U"mAh", {U"milliampère-uur", U"milliampère-uur"}},
  {U"km", {U"kilometer", U"kilometer"}},     {U"m", {U"meter", U"meter"}},
  {U"cm", {U"centimeter", U"centimeter"}},   {U"mm", {U"millimeter", U"millimeter"}},
  {U"m²", {U"vierkante meter", U"vierkante meter"}}, {U"m2", {U"vierkante meter", U"vierkante meter"}},
  {U"km²", {U"vierkante kilometer", U"vierkante kilometer"}}, {U"m³", {U"kubieke meter", U"kubieke meter"}},
  {U"ha", {U"hectare", U"hectare"}},         {U"kg", {U"kilo", U"kilo"}},
  {U"g", {U"gram", U"gram"}},                {U"gr", {U"gram", U"gram"}},
  {U"mg", {U"milligram", U"milligram"}},     {U"t", {U"ton", U"ton"}},
  {U"l", {U"liter", U"liter"}},              {U"ml", {U"milliliter", U"milliliter"}},
  {U"cl", {U"centiliter", U"centiliter"}},   {U"dl", {U"deciliter", U"deciliter"}},
  {U"TB", {U"terabyte", U"terabyte"}},       {U"GB", {U"gigabyte", U"gigabyte"}},
  {U"MB", {U"megabyte", U"megabyte"}},       {U"Hz", {U"hertz", U"hertz"}},
  {U"W", {U"watt", U"watt"}},                {U"kW", {U"kilowatt", U"kilowatt"}},
  {U"MW", {U"megawatt", U"megawatt"}},       {U"GW", {U"gigawatt", U"gigawatt"}},
  {U"kWh", {U"kilowattuur", U"kilowattuur"}}, {U"MWh", {U"megawattuur", U"megawattuur"}},
  {U"GWh", {U"gigawattuur", U"gigawattuur"}}, {U"V", {U"volt", U"volt"}},
  {U"km/u", {U"kilometer per uur", U"kilometer per uur"}}, {U"km/h", {U"kilometer per uur", U"kilometer per uur"}},
  {U"°C", {U"graad Celsius", U"graden Celsius"}}, {U"° C", {U"graad Celsius", U"graden Celsius"}},
  {U"°", {U"graad", U"graden"}},             {U"u", {U"uur", U"uur"}},
  {U"min", {U"minuut", U"minuten"}},         {U"s", {U"seconde", U"seconden"}},
  {U"h", {U"uur", U"uur"}},                  {U"°F", {U"graad Fahrenheit", U"graden Fahrenheit"}},
  {U"sec", {U"seconde", U"seconden"}},       {U"pk", {U"pk", U"pk"}},
  {U"dB", {U"decibel", U"decibel"}},         {U"µg", {U"microgram", U"microgram"}},
  {U"μg", {U"microgram", U"microgram"}},     {U"ct", {U"cent", U"cent"}},
  {U"℃", {U"graad Celsius", U"graden Celsius"}}, {U"x", {U"keer", U"keer"}},
  {U"ft", {U"voet", U"voet"}},               {U"hl", {U"hectoliter", U"hectoliter"}},
  {U"kcal", {U"kilocalorie", U"kilocalorieën"}}, {U"MHz", {U"megahertz", U"megahertz"}},
  {U"Gb", {U"gigabit", U"gigabit"}},         {U"Gbit", {U"gigabit", U"gigabit"}}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"een half"}, {{1, 4}, U"een kwart"}, {{3, 4}, U"drie kwart"},
  // Names, not fractions: 9/11, 24/7
  {{9, 11}, U"negen elf"}, {{24, 7}, U"vierentwintig zeven"}, {{50, 50}, U"vijftig vijftig"}
};

// Words before a clock time written with a dot and no "uur": om 14.30
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"om", U"vanaf", U"tot", U"tussen", U"rond", U"omstreeks", U"sinds", U"na", U"voor"
};

// Starts of words of sport, which make a range of goals a score: won met 3-0, een 2-2-gelijkspel; no "uit" or
// "wint", which start "uiteindelijk" and "winter"
inline const Keys kSportWords = {
  U"wedstrijd", U"won", U"winnen", U"winst", U"verlo", U"verlies", U"gelijk", U"uitslag", U"zege",
  U"nederlaag", U"doelpunt", U"goal", U"competitie", U"duel", U"eredivisie", U"finale", U"rust", U"voetbal",
  U"elftal", U"ploeg", U"thuis", U"uitwedstrijd", U"uitduel", U"stand", U"score", U"match", U"kampioen", U"club", U"scoor", U"kopte",
  U"game", U"tussenstand", U"voorsprong", U"minuut", U"league", U"atp", U"set", U"gewonnen", U"overwinning",
  U"versloeg", U"tiebreak", U"achterstand"
};

// Willem III (Willem de Derde), hoofdstuk III (drie)
inline const RomanCues kRomanCues = {
  .names = {
    U"willem", U"karel", U"lodewijk", U"filips", U"hendrik", U"frederik", U"leopold", U"albert", U"boudewijn",
    U"napoleon", U"elizabeth", U"elisabeth", U"jacobus", U"johannes", U"paulus", U"benedictus", U"pius", U"gregorius",
    U"leo", U"alexander", U"nicolaas", U"peter", U"george", U"richard", U"eduard", U"maximiliaan", U"jozef",
    U"margrethe", U"edward", U"eugenius", U"necho", U"burnaburiash", U"clemens",
    U"martinus", U"mohammed", U"anton", U"koenraad", U"floris", U"ivan", U"kuno", U"kassapa", U"otto", U"rudolf",
    U"ferdinand", U"gustaaf", U"christiaan", U"johan", U"jan", U"dirk", U"arnulf", U"sigismund", U"haakon", U"olav",
    U"harald", U"erik", U"magnus", U"alfonso", U"pedro", U"juan", U"felipe", U"umberto", U"mehmet", U"murad",
    U"selim", U"abdullah", U"hassan", U"constantijn", U"justinianus", U"theodosius", U"innocentius", U"urbanus",
    U"bonifatius", U"sixtus", U"adrianus", U"celestinus", U"ramses", U"thoetmosis", U"amenhotep", U"ptolemaeus",
    U"catharina", U"victoria", U"maria", U"jakob", U"hugo", U"boleslaw", U"casimir", U"wenceslaus", U"christian",
    U"henri"
  },
  // Cabinets read as cardinals: Rutte IV (Rutte vier), Balkenende II
  .before = {U"hoofdstuk", U"deel", U"boek", U"fase", U"klasse", U"seizoen", U"akte", U"bijlage", U"titel", U"rutte",
             U"balkenende", U"kok", U"lubbers", U"drees", U"schoof", U"kabinet-rutte", U"superbowl", U"bowl"},
  .after = {U"eeuw"}
};

// Plural nouns of time after a pair of numbers, which make it a range: 2/3 dagen, 10-20 jaar
inline const std::unordered_set<std::u32string> kTimeNouns = {
  U"seconden", U"minuten", U"uur", U"dagen", U"weken", U"maanden", U"jaar", U"jaren", U"keer"
};

// 60er jaren: zestiger jaren
inline const Keys kDecadeSuffixes = {U"er", U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};

// Ordinal endings written after the digits: 1e, 2de, 8ste
inline const Keys kOrdinalSuffixes = {U"ste", U"de", U"e"};

// 21-03-2024, 21/3/2024, 21.03.2024: with its year
inline const DateFormat kDateFormat = {.separators = U"-/.", .boundaries = U".,/-", .short_year = false};

// 020-1234567, 06-12345678, 06 12345678: an area code with a leading zero, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 4}, {6, 8}}, .separators = U"- ", .leading_zero = true},
  // 06-233 70 623, 0800-7070
  {.groups = {{2, 4}, {2, 3}, {2, 3}, {2, 3}}, .separators = U"- ", .leading_zero = true},
  // 088-877 9003
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .separators = U"- ", .leading_zero = true},
  {.groups = {{4, 4}, {4, 4}}, .separators = U"-", .leading_zero = true}
};

// What an amount is counted by after a slash: 12 €/kg, twaalf euro per kilo
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"u", U"per uur"},       {U"uur", U"per uur"},     {U"h", U"per uur"},     {U"min", U"per minuut"},
  {U"s", U"per seconde"},   {U"dag", U"per dag"},     {U"week", U"per week"}, {U"maand", U"per maand"},
  {U"jaar", U"per jaar"},   {U"kg", U"per kilo"},     {U"l", U"per liter"},   {U"km", U"per kilometer"},
  {U"m", U"per meter"},     {U"m²", U"per vierkante meter"}, {U"m2", U"per vierkante meter"},
  {U"kWh", U"per kilowattuur"}, {U"persoon", U"per persoon"}, {U"stuk", U"per stuk"}
};

inline const Notation kNotation = {
  .group_separators = U". \u00a0\u202f", .decimal_separators = U",.", .time_separators = U":.u", .time_suffixes = {U"uur", U"u"},
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .per = kPer,
  .code_cues = {U"nummer", U"id"},
  .duration_cues = {U"duur", U"duurde"},
  .duration_phrases = {U"duur van", U"duur is", U"duur was", U"duurde maar", U"duurde slechts", U"duurde ruim",
                       U"duurde bijna"},
  .minute_words = {U"minuten", U"min"},
  .versions = {U"versie"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"punt", .dot = U"punt", .range = U" tot ", .by = U"bij", .score = U"-", .minus = U"min", .plus = U"plus",
  .fraction = U" en ", .half = U" en een half", .rating = U"uit",
  .between = {{U"tussen", U" en "}}
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::after_digit;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Readings;

inline const Readings kSymbols = {
  {U"§§", {U"paragrafen"}},
  // €5,-, 249,-: a round price, its ",-" unsaid
  {U",-", {{U"", after_digit}}},
  {U"&", {U"en"}},      {U"€", {U"euro"}},       {U"$", {U"dollar"}},     {U"£", {U"pond"}},    {U"+", {U"plus"}},
  {U"=", {U"is"}},      {U"@", {U"apenstaartje"}}, {U"%", {U"procent"}},  {U"°", {U"graden"}},  {U"#", {{U"sharp", ::verbalis::text::after_note}, U"hekje"}},
  {U"²", {U"kwadraat"}}, {U"π", {U"pi"}},        {U"×", {U"keer"}}, {U"÷", {U"gedeeld door"}},       {U"½", {U"een half"}}, {U"§", {U"paragraaf"}},
  {U"≥", {U"groter dan of gelijk aan"}},
  {U"≤", {U"kleiner dan of gelijk aan"}},
  {U"±", {U"plusminus"}},
  {U"+/-", {U"plusminus"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"kleiner dan", compares_name}, {U"minder dan", before_value}}},
  {U">", {{U"groter dan", compares_name}, {U"meer dan", before_value}}},
  {U"~", {{U"ongeveer", before_value}}},
  {U"≈", {{U"ongeveer", before_value}}},
  // Only between numbers: B*256, 15*$50
  {U"*", {{U"keer", between_numbers}}}
};

// Days of a month, the word before a month abbreviation in a date: 2 jan. 2003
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
    // A compass point after degrees: 35° N
    {U"N", {{U"noord", ::verbalis::text::after_degrees}}},
    {U"Z", {{U"zuid", ::verbalis::text::after_degrees}}},
    {U"S", {{U"zuid", ::verbalis::text::after_degrees}}},
    {U"O", {{U"oost", ::verbalis::text::after_degrees}}},
    {U"E", {{U"oost", ::verbalis::text::after_degrees}}},
    {U"W", {{U"west", ::verbalis::text::after_degrees}}},
    {U"fig.", {{U"figuur", before_number}}},
    {U"Fig.", {{U"figuur", before_number}}},
    // Before a number only: nr. 5
    {U"nr.", {{U"nummer", before_number}}},
    {U"Nr.", {{U"nummer", before_number}}},
    {U"blz.", {{U"bladzijde", before_number}}},
    {U"p.", {{U"pagina", before_number}}},
    {U"pag.", {{U"pagina", before_number}}},
    {U"pp.", {{U"pagina's", before_number}}},
    {U"art.", {{U"artikel", before_number}}},
    {U"Art.", {{U"artikel", before_number}}},
    {U"hfst.", {{U"hoofdstuk", before_number}}},
    {U"#", {{U"nummer", before_number}}},
    {U"No.", {{U"nummer", before_number}}},
    {U"ca", {{U"circa", before_number}}},
    // Before a name: dhr. Jansen, St. Maarten
    {U"dhr.", {U"de heer"}},
    {U"Dhr.", {U"de heer"}},
    {U"mevr.", {U"mevrouw"}},
    {U"Mevr.", {U"mevrouw"}},
    {U"mr.", {{U"meester", before_name}}},
    {U"Mr.", {{U"meester", before_name}}},
    {U"dr.", {{U"doctor", before_name}}},
    {U"Dr.", {{U"doctor", before_name}}},
    {U"drs.", {{U"doctorandus", before_name}}},
    {U"ir.", {{U"ingenieur", before_name}}},
    {U"ing.", {{U"ingenieur", before_name}}},
    {U"prof.", {{U"professor", before_name}}},
    {U"Prof.", {{U"professor", before_name}}},
    {U"St.", {{U"Sint", before_name}}},
    {U"mgr", {{U"monseigneur", before_name}}},
    {U"mgr.", {{U"monseigneur", before_name}}},
    {U"Jr.", {U"junior"}},
    // After a day: 2 jan. 2003
    {U"jan.", {{U"januari", after_any(kDays)}}},
    {U"feb.", {{U"februari", after_any(kDays)}}},
    {U"mrt.", {{U"maart", after_any(kDays)}}},
    {U"apr.", {{U"april", after_any(kDays)}}},
    {U"jun.", {{U"juni", after_any(kDays)}}},
    {U"jul.", {{U"juli", after_any(kDays)}}},
    {U"aug.", {{U"augustus", after_any(kDays)}}},
    {U"sep.", {{U"september", after_any(kDays)}}},
    {U"sept.", {{U"september", after_any(kDays)}}},
    {U"okt.", {{U"oktober", after_any(kDays)}}},
    {U"nov.", {{U"november", after_any(kDays)}}},
    {U"dec.", {{U"december", after_any(kDays)}}},
    // Anywhere
    {U"o.a.", {U"onder andere"}},
    {U"bijv.", {U"bijvoorbeeld"}},
    {U"bv.", {U"bijvoorbeeld"}},
    {U"d.w.z.", {U"dat wil zeggen"}},
    {U"enz.", {U"enzovoort"}},
    {U"e.d.", {U"en dergelijke"}},
    {U"etc.", {U"et cetera"}},
    {U"ca.", {U"circa"}},
    {U"ipv", {U"in plaats van"}},
    {U"itt", {U"in tegenstelling tot"}},
    {U"oa", {U"onder andere"}},
    {U"enz", {U"enzovoort"}},
    {U"d.d.", {U"de dato"}},
    {U"proc.", {U"procent"}},
    {U"p/u", {U"per uur"}},
    {U"i.p.v.", {U"in plaats van"}},
    {U"m.b.t.", {U"met betrekking tot"}},
    {U"t.o.v.", {U"ten opzichte van"}},
    {U"i.v.m.", {U"in verband met"}},
    {U"m.u.v.", {U"met uitzondering van"}},
    {U"t/m", {U"tot en met"}},
    {U"incl.", {U"inclusief"}},
    {U"excl.", {U"exclusief"}},
    {U"max.", {U"maximaal"}},
    {U"resp.", {U"respectievelijk"}},
    {U"ong.", {U"ongeveer"}},
    {U"tel.", {{U"telefoon", before_number}}}, // but "Wacht een tel."
    {U"jl.", {U"jongstleden"}},
    {U"a.s.", {U"aanstaande"}},
    {U"vs.", {U"versus"}},
    // A square unit without a number: inwoners per km², de m2
    {U"km²", {U"vierkante kilometer"}},
    {U"m²", {U"vierkante meter"}},
    {U"m2", {{U"vierkante meter", after_any({U"per", U"de"})}}},
  },
  .web = {.dot = U"punt", .at = U"apenstaartje", .slash = U"slash", .hyphen = U"streepje", .underscore = U"underscore", .backslash = U"backslash", .colon = U"dubbele punt", .tilde = U"tilde",
          .digits = {U"nul", U"een", U"twee", U"drie", U"vier", U"vijf", U"zes", U"zeven", U"acht", U"negen"}},
  .closing = {U"enz.", U"etc."}
};

} // namespace verbalis::languages::nl
