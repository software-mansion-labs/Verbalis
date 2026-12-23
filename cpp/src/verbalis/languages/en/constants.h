#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/context.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::en {

using ::verbalis::numbers::DateFormat;
using ::verbalis::text::Keys;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;

inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"zero",    U"one",     U"two",       U"three",    U"four",     U"five",    U"six",       U"seven",    U"eight",    U"nine",
  U"ten",     U"eleven",  U"twelve",    U"thirteen", U"fourteen", U"fifteen", U"sixteen",   U"seventeen",U"eighteen", U"nineteen"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"twenty", U"thirty", U"forty", U"fifty", U"sixty", U"seventy", U"eighty", U"ninety"
};

// Scale words, largest first
inline const std::vector<std::pair<uint64_t, std::u32string>> kScaleWords = {
  {1000000000000000000ULL, U"quintillion"}, {1000000000000000ULL, U"quadrillion"}, {1000000000000ULL, U"trillion"},
  {1000000000ULL, U"billion"}, {1000000ULL, U"million"}, {1000ULL, U"thousand"}
};

// The scales of groups of three digits, from the thousands: 124,444,234,854,823,834,553
inline const std::vector<std::u32string> kGroupScales = {
  U"thousand", U"million", U"billion", U"trillion", U"quadrillion", U"quintillion", U"sextillion", U"septillion"
};

// Ordinals which are not formed with "th": cardinal word -> ordinal word
inline const std::unordered_map<std::u32string, std::u32string> kIrregularOrdinals = {
  {U"one",   U"first"},  {U"two",   U"second"}, {U"three", U"third"},  {U"five",  U"fifth"},
  {U"eight", U"eighth"}, {U"nine",  U"ninth"},  {U"twelve", U"twelfth"}
};

inline const std::vector<std::u32string> kMonths = {
  U"January", U"February", U"March",     U"April",   U"May",      U"June",
  U"July",    U"August",   U"September", U"October", U"November", U"December"
};

inline const std::unordered_map<std::u32string, Forms> kCurrencies = {
  {U"¢", {U"cent", U"cents"}},
  {U"$", {U"dollar", U"dollars"}}, {U"€", {U"euro", U"euros"}}, {U"£", {U"pound", U"pounds"}}, {U"¥", {U"yen", U"yen"}},
  {U"₩", {U"won", U"won"}},        {U"US$", {U"US dollar", U"US dollars"}}, {U"$US", {U"US dollar", U"US dollars"}},
  {U"C$", {U"Canadian dollar", U"Canadian dollars"}}, {U"A$", {U"Australian dollar", U"Australian dollars"}},
  {U"AU$", {U"Australian dollar", U"Australian dollars"}}, {U"NZ$", {U"New Zealand dollar", U"New Zealand dollars"}},
  {U"S$", {U"Singapore dollar", U"Singapore dollars"}}, {U"HK$", {U"Hong Kong dollar", U"Hong Kong dollars"}},
  {U"₹", {U"rupee", U"rupees"}},
  {U"Rs.", {U"rupee", U"rupees"}},
  {U"Rs", {U"rupee", U"rupees"}},
  {U"₦", {U"naira", U"naira"}},
  {U"₱", {U"peso", U"pesos"}},
  {U"Dh", {U"dirham", U"dirhams"}},
  {U"EUR", {U"euro", U"euros"}}, {U"USD", {U"US dollar", U"US dollars"}}, {U"GBP", {U"pound", U"pounds"}},
  {U"PLN", {U"zloty", U"zlotys"}}, {U"CHF", {U"Swiss franc", U"Swiss francs"}}, {U"CZK", {U"Czech koruna", U"Czech korunas"}}
};
inline const Keys kCurrencyKeys = keys_of(kCurrencies);

// Currencies written as words which also precede an amount, with a space: Rs 5,000
inline const Keys kCurrencyWords = {U"Rs"};

// What an amount is counted by after a slash: $20/mo, twenty dollars per month; $12/kg
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"mo", U"month"}, {U"month", U"month"}, {U"yr", U"year"}, {U"year", U"year"}, {U"wk", U"week"},
  {U"week", U"week"}, {U"d", U"day"},     {U"day", U"day"},   {U"hr", U"hour"},  {U"h", U"hour"},
  {U"hour", U"hour"}, {U"min", U"minute"}, {U"kg", U"kilogram"}, {U"lb", U"pound"}, {U"g", U"gram"},
  {U"person", U"person"}, {U"night", U"night"}, {U"share", U"share"}, {U"barrel", U"barrel"}, {U"bbl", U"barrel"},
  {U"oz", U"ounce"}, {U"ton", U"ton"}, {U"tonne", U"tonne"}, {U"gallon", U"gallon"}, {U"kWh", U"kilowatt-hour"},
  {U"MWh", U"megawatt-hour"}, {U"s", U"second"}, {U"sec", U"second"}, {U"t", U"ton"}, {U"ha", U"hectare"},
  {U"dL", U"deciliter"}, {U"serving", U"serving"}
};
inline const Keys kPerKeys = keys_of(kPer);

// The hundredth of a currency: $4.99, four dollars and ninety-nine cents
inline const std::unordered_map<std::u32string, Forms> kCents = {
  {U"$", {U"cent", U"cents"}}, {U"€", {U"cent", U"cents"}}, {U"£", {U"penny", U"pence"}}, {U"US$", {U"cent", U"cents"}},
  {U"$US", {U"cent", U"cents"}}, {U"C$", {U"cent", U"cents"}},  {U"A$", {U"cent", U"cents"}},
  {U"AU$", {U"cent", U"cents"}}, {U"NZ$", {U"cent", U"cents"}}, {U"S$", {U"cent", U"cents"}}, {U"HK$", {U"cent", U"cents"}},
  {U"EUR", {U"cent", U"cents"}}, {U"USD", {U"cent", U"cents"}}, {U"GBP", {U"penny", U"pence"}}
};

inline const std::unordered_map<std::u32string, std::u32string> kScales = {
  {U"thousand", U"thousand"}, {U"million", U"million"}, {U"billion", U"billion"}, {U"trillion", U"trillion"},
  {U"k", U"thousand"},        {U"K", U"thousand"},      {U"M", U"million"},       {U"bn", U"billion"},
  {U"Million", U"million"},   {U"Billion", U"billion"}, {U"Trillion", U"trillion"},
  // Only after a currency: $30b, £7.45m
  {U"b", U"billion"},         {U"B", U"billion"},       {U"m", U"million"},
  {U"mn", U"million"},
  {U"tn", U"trillion"},
  {U"mln", U"million"},
  // Indian: Rs 112 crore, Rs 6 Lakh
  {U"crore", U"crore"}, {U"lakh", U"lakh"}, {U"Lakh", U"lakh"}
};

inline const std::unordered_map<std::u32string, Forms> kUnits = {
  {U"km",   {U"kilometer", U"kilometers"}},           {U"m",    {U"meter", U"meters"}},
  {U"cm",   {U"centimeter", U"centimeters"}},         {U"mm",   {U"millimeter", U"millimeters"}},
  {U"nm",   {U"nanometer", U"nanometers"}},           {U"m²",   {U"square meter", U"square meters"}},
  {U"km²",  {U"square kilometer", U"square kilometers"}}, {U"m³", {U"cubic meter", U"cubic meters"}},
  {U"kg",   {U"kilogram", U"kilograms"}},             {U"g",    {U"gram", U"grams"}},
  {U"mg",   {U"milligram", U"milligrams"}},           {U"lb",   {U"pound", U"pounds"}},
  {U"lbs",  {U"pound", U"pounds"}},                   {U"oz",   {U"ounce", U"ounces"}},
  {U"ft",   {U"foot", U"feet"}},                      {U"l",    {U"liter", U"liters"}},
  {U"L",    {U"liter", U"liters"}},                   {U"ml",   {U"milliliter", U"milliliters"}},
  {U"mL",   {U"milliliter", U"milliliters"}},         {U"TB",   {U"terabyte", U"terabytes"}},
  {U"GB",   {U"gigabyte", U"gigabytes"}},             {U"MB",   {U"megabyte", U"megabytes"}},
  {U"KB",   {U"kilobyte", U"kilobytes"}},             {U"kB",   {U"kilobyte", U"kilobytes"}},
  {U"Hz",   {U"hertz", U"hertz"}},                    {U"kHz",  {U"kilohertz", U"kilohertz"}},
  {U"MHz",  {U"megahertz", U"megahertz"}},            {U"GHz",  {U"gigahertz", U"gigahertz"}},
  {U"W",    {U"watt", U"watts"}},                     {U"kW",   {U"kilowatt", U"kilowatts"}},
  {U"kWh",  {U"kilowatt-hour", U"kilowatt-hours"}},   {U"V",    {U"volt", U"volts"}},
  {U"mph",  {U"mile per hour", U"miles per hour"}},   {U"km/h", {U"kilometer per hour", U"kilometers per hour"}},
  {U"°C",   {U"degree Celsius", U"degrees Celsius"}}, {U"°F",   {U"degree Fahrenheit", U"degrees Fahrenheit"}},
  {U"°",    {U"degree", U"degrees"}}, {U"″", {U"inch", U"inches"}},
  {U"m2",   {U"square meter", U"square meters"}},     {U"km2",  {U"square kilometer", U"square kilometers"}},
  {U"cm2",  {U"square centimeter", U"square centimeters"}}, {U"cm²", {U"square centimeter", U"square centimeters"}},
  {U"mm²",  {U"square millimeter", U"square millimeters"}}, {U"m3", {U"cubic meter", U"cubic meters"}},
  {U"cm3",  {U"cubic centimeter", U"cubic centimeters"}}, {U"cm³", {U"cubic centimeter", U"cubic centimeters"}},
  {U"km³",  {U"cubic kilometer", U"cubic kilometers"}}, {U"cc",   {U"cubic centimeter", U"cubic centimeters"}},
  {U"μm",   {U"micrometer", U"micrometers"}},         {U"µm",   {U"micrometer", U"micrometers"}},
  {U"Mbps", {U"megabit per second", U"megabits per second"}}, {U"mbps", {U"megabit per second", U"megabits per second"}},
  {U"Gbps", {U"gigabit per second", U"gigabits per second"}}, {U"kbps", {U"kilobit per second", U"kilobits per second"}},
  {U"KG",   {U"kilogram", U"kilograms"}},             {U"Kg",   {U"kilogram", U"kilograms"}},
  {U"C", {U"degree Celsius", U"degrees Celsius"}},
  {U"℃", {U"degree Celsius", U"degrees Celsius"}},
  {U"℉", {U"degree Fahrenheit", U"degrees Fahrenheit"}},
  {U"hr", {U"hour", U"hours"}},
  {U"h", {U"hour", U"hours"}},
  {U"s", {U"second", U"seconds"}},
  {U"min", {U"minute", U"minutes"}},
  {U"mins", {U"minute", U"minutes"}},
  {U"sq ft", {U"square foot", U"square feet"}},
  {U"Sq. ft.", {U"square foot", U"square feet"}},
  {U"sq. ft.", {U"square foot", U"square feet"}},
  {U"sq m", {U"square meter", U"square meters"}},
  {U"SF", {U"square foot", U"square feet"}},
  {U"pc", {U"percent", U"percent"}},
  {U"bhp", {U"brake horsepower", U"brake horsepower"}},
  {U"mAh", {U"milliamp-hour", U"milliamp-hours"}},
  {U"MeV", {U"mega electron volt", U"mega electron volts"}},
  {U"ms", {U"millisecond", U"milliseconds"}},
  {U"tbsp", {U"tablespoon", U"tablespoons"}},
  {U"tsp", {U"teaspoon", U"teaspoons"}},
  {U"ha", {U"hectare", U"hectares"}},
  {U"bpd", {U"barrel per day", U"barrels per day"}},
  {U"yrs", {U"year", U"years"}},
  {U"㎡", {U"square meter", U"square meters"}},
  {U"MW", {U"megawatt", U"megawatts"}},
  {U"GW", {U"gigawatt", U"gigawatts"}},
  {U"MWh", {U"megawatt-hour", U"megawatt-hours"}},
  {U"GWh", {U"gigawatt-hour", U"gigawatt-hours"}},
  {U"Nm", {U"newton-meter", U"newton-meters"}}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"one half"}, {{1, 3}, U"one third"}, {{2, 3}, U"two thirds"}, {{1, 4}, U"one quarter"},
  {{3, 4}, U"three quarters"}
};

// Words after a fraction which mark it as one: 1/3 of
inline const std::unordered_set<std::u32string> kFractionWords = {U"of"};

inline const Keys kTimeSuffixes = {U"a.m.", U"p.m.", U"a.m", U"p.m", U"am.", U"pm.", U"am", U"pm", U"AM", U"PM",
                                   U"EST", U"EDT", U"CST", U"CDT", U"MST", U"MDT", U"PST", U"PDT", U"GMT", U"UTC"};

// Words before a number read digit by digit: PIN 1234, card ending in 8876
inline const std::unordered_set<std::u32string> kSpellingWords = {
  U"pin", U"otp", U"code", U"passcode", U"password", U"cvv", U"cvc", U"zip"
};

// Words before a range: aged 1-59, sizes 0-14 (not "from", which NeMo reads "from two - ten")
inline const std::unordered_set<std::u32string> kRangeWords = {U"aged", U"ages", U"sizes", U"between"};

// Words around betting odds, read "to one": on 2/1, a 25/1 shot
inline const std::unordered_set<std::u32string> kOddsWords = {U"on", U"a", U"an", U"shot", U"favourite", U"favorite"};

// Words before a win-loss record, which keeps its "-": went 16-15
inline const std::unordered_set<std::u32string> kRecordWords = {U"went", U"go", U"goes", U"going"};

// Words around 24-7 which make it a score, not "around the clock": won 24-7, a 24-7 lead
inline const std::unordered_set<std::u32string> kScoreWords = {U"won", U"beat", U"lost", U"led", U"trailed", U"defeated", U"win", U"lead", U"victory", U"loss", U"defeat"};

// Words around 911 which make it the emergency number (nine one one): called 911, 911 calls; else a count (911 people)
inline const std::unordered_set<std::u32string> kCallWords = {U"call", U"called", U"calling", U"calls", U"dial", U"dialed", U"dialled", U"dialing", U"dialling"};
inline const std::unordered_set<std::u32string> kEmergencyWords = {U"call", U"calls", U"caller", U"callers", U"dispatcher", U"dispatchers", U"dispatch", U"communicator", U"communicators", U"operator", U"operators", U"center", U"centre", U"system", U"line", U"service", U"emergency"};

// Words right before a slashed day and month without a year which make it a date, besides a month: ships on 14/03,
// moved to 23/09, Monday 14/03; else it reads as written (Vietnam 14/11, a score)
inline const std::unordered_set<std::u32string> kDateCues = {U"on", U"to", U"from", U"until", U"till", U"by", U"since", U"before", U"after", U"for", U"between", U"through", U"due", U"dated", U"shipped", U"ships", U"monday", U"tuesday", U"wednesday", U"thursday", U"friday", U"saturday", U"sunday", U"mon", U"tue", U"wed", U"thu", U"fri", U"sat", U"sun"};
// Words right after one which make it the start of a range of dates: 01/07 to 30/09
inline const std::unordered_set<std::u32string> kDateRangeWords = {U"to", U"until", U"till", U"through"};

// Months, also abbreviated (lowercase)
inline const std::unordered_set<std::u32string> kMonthWords = {
  U"january", U"february", U"march", U"april", U"may", U"june", U"july", U"august", U"september", U"october",
  U"november", U"december", U"jan", U"feb", U"mar", U"apr", U"jun", U"jul", U"aug", U"sep", U"sept", U"oct",
  U"nov", U"dec"
};

// Words after a number which make it a year: 340 AD, 44 BC
inline const std::unordered_set<std::u32string> kEras = {
  U"ad", U"a.d", U"a.d.", U"bc", U"b.c", U"b.c.", U"bce", U"b.c.e", U"b.c.e.", U"ce", U"c.e", U"c.e."
};

// Words before a 4-digit number which make it a year: in 1999, since 1999 (and months)
inline const std::unordered_set<std::u32string> kYearCues = {
  U"in", U"of", U"since", U"from", U"by", U"until", U"till", U"circa", U"year", U"the", U"during", U"before",
  U"after", U"early", U"late", U"mid"
};

inline const std::unordered_set<std::u32string> kIrregularPlurals = {
  U"people", U"children", U"men", U"women", U"feet", U"persons"
};

// Words before a time with a dot, which make it a time: at 10.30
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"at", U"from", U"until", U"till", U"to", U"by", U"around", U"about", U"before", U"after", U"since", U"between",
  U"and", U"is", U"it's", U"or"
};

// Words after a number which make it an amount, not a time: at 1.50 times, 2.53 percent
inline const std::unordered_set<std::u32string> kAmountWords = {U"times", U"percent"};

// A time written with prime marks (hours, minutes, seconds), and a height in feet and inches: 1'27"23, 5'9"
inline const Forms kInch = {U"inch", U"inches"};
inline const std::unordered_map<Prime, Forms> kPrimeUnits = {
  {Prime::HOUR, {U"hour", U"hours"}}, {Prime::MINUTE, {U"minute", U"minutes"}}, {Prime::SECOND, {U"second", U"seconds"}},
  {Prime::FOOT, {U"foot", U"feet"}}, {Prime::INCH, kInch},
};

// Words after an amount that do not make it an adjective ("$5 a month" vs "a $5 bill")
inline const std::unordered_set<std::u32string> kStopWords = {
  U"a", U"an", U"the", U"and", U"or", U"but", U"nor", U"in", U"on", U"at", U"to", U"for", U"of", U"per", U"with",
  U"from", U"by", U"into", U"than", U"more", U"less", U"each", U"every", U"is", U"are", U"was", U"were", U"be",
  U"been", U"will", U"would", U"can", U"could", U"should", U"may", U"might", U"must", U"plus", U"minus", U"times",
  U"anyway", U"now", U"then", U"so", U"that", U"this", U"these", U"those", U"it", U"if", U"when", U"which", U"who",
  U"what", U"where", U"why", U"how", U"you", U"i", U"we", U"they", U"he", U"she", U"as", U"up", U"down", U"off",
  U"out", U"over", U"under", U"about", U"around", U"after", U"before", U"back", U"away", U"ago", U"versus", U"vs",
  U"too", U"also", U"only", U"just", U"even", U"still", U"yet", U"already", U"not", U"no", U"there", U"here",
  U"all", U"both", U"while", U"because", U"since", U"until", U"though", U"although", U"unless", U"has", U"have",
  U"had", U"do", U"does", U"did", U"get", U"got", U"instead", U"worth", U"today", U"tomorrow", U"tonight",
  U"outside", U"inside", U"apart", U"ahead", U"behind", U"above", U"below", U"long", U"wide", U"high", U"tall",
  U"deep", U"old", U"later", U"earlier", U"overall", U"last", U"next", U"this",
  // 6.6 mm thick, 20 km northwest, £12 upfront, £209,474 made up
  U"thick", U"thin", U"far", U"near", U"nearby", U"north", U"south", U"east", U"west", U"northwest", U"northeast", U"southwest", U"southeast", U"upfront", U"worldwide", U"pa", U"apiece", U"total", U"made", U"paid", U"spent", U"lost", U"won", U"left", U"raised",
  // $15 million towards
  U"towards", U"toward",
  // 911 km across
  U"across", U"along", U"through", U"between", U"beyond", U"within", U"without"
};

// Henry VIII (the Eighth), Chapter IV (four), the XXI century (twenty-first)
inline const RomanCues kRomanCues = {
  .names = {
    U"henry", U"francis", U"edward", U"george", U"william", U"richard", U"charles", U"james", U"elizabeth", U"mary", U"victoria",
    U"anne", U"john", U"paul", U"benedict", U"leo", U"pius", U"gregory", U"clement", U"innocent", U"louis", U"philip",
    U"frederick", U"alexander", U"nicholas", U"peter", U"ivan", U"catherine", U"napoleon", U"ferdinand", U"alfonso",
    U"carlos", U"felipe", U"wilhelm", U"ludwig", U"constantine", U"ramesses"
  },
  .before = {
    U"chapter", U"part", U"volume", U"book", U"act", U"scene", U"section", U"article", U"appendix", U"phase",
    U"stage", U"level", U"war", U"season", U"episode", U"bowl", U"vatican", U"type", U"class", U"grade",
    U"category", U"tier", U"mark"
  },
  .after = {U"century", U"centuries", U"millennium"}
};

// --- Notation: how numbers are written ---
inline const Notation kNotation = {
  .group_separators = U",", .decimal_separators = U".", .time_separators = U":.", .time_suffixes = kTimeSuffixes,
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .whole_seconds = false,
  .code_cues = {U"number", U"case", U"invoice", U"payment", U"ticket", U"reference", U"ref", U"id", U"pin"},
  .duration_cues = {U"last", U"long", U"duration", U"took", U"runtime"},
  .duration_phrases = {U"duration is", U"duration was", U"duration of", U"runtime is", U"runtime was", U"runtime of",
                       U"lasted only", U"lasted just", U"lasted about", U"lasted around", U"lasted nearly"},
  .minute_words = {U"minutes", U"mins", U"min"},
  .versions = {U"version", U"release", U"ver"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2
inline const Joiners kJoiners = {
  .point = U"point", .dot = U"dot", .range = U" to ", .by = U"by", .score = U" to ", .minus = U"minus", .plus = U"plus",
  .fraction = U" and ", .half = U" and a half", .rating = U"out of",
  .between = {{U"between", U" and "}}
};

// 27.03.2026, 27-03-2026, 17.02.16: a two-digit year is in the 2000s up to 29 (3.8.10 is a version)
inline const DateFormat kDateFormat = {.separators = U".-", .boundaries = U".,/-", .year_pivot = 30};

// 1-555-123-4567, (555) 123-4567, 555.123.4567, 555 123 4567, 555-1234: the longest first, each its own pass
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{3, 3}, {3, 3}, {4, 4}, {1, 4}}}, // With an extension: 123-123-5678-1111
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .prefix = U"1-"},
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .parenthesized = true},
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .separators = U"."},
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .separators = U" "},
  {.groups = {{3, 5}, {3, 4}, {3, 4}}, .separators = U" ", .leading_zero = true}, // UK: 0800 169 3845, 0207 946 0018
  {.groups = {{3, 3}, {4, 4}}},
  {.groups = {{3, 3}, {2, 2}, {4, 4}}} // A Social Security number: 123-45-6789
};

// 21st, 2nd, 3rd, 4th
inline const Keys kOrdinalSuffixes = {U"st", U"nd", U"rd", U"th"};

// 1990s, '90s, 90's
inline const Keys kDecadeSuffixes = {U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};

using ::verbalis::text::Readings;

using ::verbalis::text::before_value;

// A hashtag: a word after, not closed by another #, and no word right before (#WorldCup, but C#)
inline bool before_tag(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  size_t end = 0;
  while (end < tail.size() && ::verbalis::text::unicode::isword(tail[end])) {
    end++;
  }
  return (head.empty() || !::verbalis::text::unicode::isword(head.back())) && !tail.empty() &&
         ::verbalis::text::unicode::isalpha(tail[0]) && (end == tail.size() || tail[end] != U'#');
}

inline const Readings kSymbols = {
  {U"§§", {U"sections"}},
  {U"&", {U"and"}},      {U"+", {U"plus"}},    {U"=", {U"equals"}},  {U"@", {U"at"}},      {U"%", {U"percent"}},
  {U"°", {U"degrees"}},  {U"#", {{U"sharp", ::verbalis::text::after_note}, {U"hashtag", before_tag}, U"hash"}},    {U"²", {U"squared"}}, {U"³", {U"cubed"}},   {U"π", {U"pi"}},
  {U"×", {U"times"}}, {U"÷", {U"divided by"}},    {U"±", {U"plus or minus"}}, {U"½", {U"one half"}},
  {U"§", {U"section"}},    {U"$", {U"dollar"}}, {U"€", {U"euro"}},
  {U"£", {U"pound"}},      {U"¥", {U"yen"}},      {U"₩", {U"won"}},
  {U"+/-", {U"plus or minus"}},
  // Only before a number: p<0.05, ~$145, but <i>, ->, Año~
  {U"<", {{U"less than", before_value}}},
  {U">", {{U"greater than", before_value}}},
  {U"≤", {{U"less than or equal to", before_value}}},
  {U"≥", {{U"greater than or equal to", before_value}}},
  {U"~", {{U"approximately", before_value}}},
  {U"≈", {{U"approximately", before_value}}}
};

using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::steps::Terms;

// Before a word read with a vowel first: a ~60% (an approximately sixty percent), a approx. 5
inline bool before_approximately(const ::verbalis::text::Context& context) {
  std::u32string_view tail = context.tail();
  return tail.starts_with(U" approx.") ||
         ((tail.starts_with(U" ~") || tail.starts_with(U" ≈")) && ::verbalis::text::before_value(::verbalis::text::Context(tail, {1, 2})));
}

// After the name of a street: 1428 Elm St., on 5th St.; on Main St. unless a name follows (Ascension St. Joseph),
// and not at the start of a sentence (Visit St. Louis)
inline bool after_street(const ::verbalis::text::Context& context) {
  namespace unicode = ::verbalis::text::unicode;
  auto words = ::verbalis::text::last_words(context.head(), 2);
  if (words.size() < 2) {
    return false;
  }
  std::u32string_view name = words.back(), before = words[words.size() - 2];
  bool ordinal = name.size() > 2 && unicode::isdigit(name[0]) &&
                 (name.ends_with(U"st") || name.ends_with(U"nd") || name.ends_with(U"rd") || name.ends_with(U"th"));
  bool numbered = unicode::isdigit(before.back()) && unicode::isupper(name[0]);
  bool named = unicode::isupper(name[0]) && !::verbalis::text::strings::contains(std::u32string_view(U".!?"), before.back()) &&
               !::verbalis::text::before_name(context);
  return ordinal || numbered || named;
}

// A digit right before, possibly before a space: 25 Sept., 25 jul 2012
inline bool after_number(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  if (!head.empty() && head.back() == U' ') {
    head.remove_suffix(1);
  }
  return !head.empty() && ::verbalis::text::unicode::isdigit(head.back());
}

// Not before more of a date: 9/11, but not 9/11/01
inline bool undated(const ::verbalis::text::Context& context) {
  std::u32string_view tail = context.tail();
  return tail.empty() || (tail[0] != U'/' && !::verbalis::text::unicode::isdigit(tail[0]));
}

// Before a number, but not between the day and the year of a date, which the date pattern reads: Jan-2020, not
// 5-Jan-20
inline bool before_year(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  bool dated = head.size() > 1 && head.back() == U'-' && ::verbalis::text::unicode::isdigit(head[head.size() - 2]);
  return !dated && before_number(context);
}

// Between a house number and a capitalized name: 708 N 1st St, 1211 E Arques Ave
inline bool between_number_and_street(const ::verbalis::text::Context& context) {
  std::u32string_view tail = context.tail();
  size_t next = tail.find_first_not_of(U' ');
  bool street = next != std::u32string_view::npos && next > 0 &&
                (::verbalis::text::unicode::isupper(tail[next]) || ::verbalis::text::unicode::isdigit(tail[next]));
  return after_number(context) && street;
}

// Before a ZIP code, possibly after a comma: Santa Clara, CA 95051
inline bool before_zip(const ::verbalis::text::Context& context) {
  std::u32string_view tail = context.tail();
  size_t start = tail.starts_with(U",") ? 1 : 0;
  if (start >= tail.size() || tail[start] != U' ') {
    return false;
  }
  size_t digits = start + 1, end = digits;
  while (end < tail.size() && ::verbalis::text::unicode::isdigit(tail[end])) {
    end++;
  }
  return end - digits == 5 && (end == tail.size() || !::verbalis::text::unicode::isword(tail[end]));
}

// At the end of an address, after its town: 123 Main St, Springfield, IL.
inline bool after_town(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  if (!head.ends_with(U", ") || !(tail.empty() || ::verbalis::text::strings::contains(std::u32string_view(U".,;)!?"), tail[0]))) {
    return false;
  }
  head.remove_suffix(2);
  size_t comma = head.rfind(U", ");
  if (comma == std::u32string_view::npos || !::verbalis::text::unicode::isupper(head[comma + 2])) {
    return false;
  }
  return std::ranges::any_of(head.substr(0, comma), ::verbalis::text::unicode::isdigit);
}

// Two-letter codes of the US states, read before a ZIP code
inline const std::vector<std::pair<std::u32string, std::u32string>> kStates = {
  {U"AL", U"Alabama"}, {U"AK", U"Alaska"}, {U"AZ", U"Arizona"}, {U"AR", U"Arkansas"}, {U"CA", U"California"},
  {U"CO", U"Colorado"}, {U"CT", U"Connecticut"}, {U"DE", U"Delaware"}, {U"FL", U"Florida"}, {U"GA", U"Georgia"},
  {U"HI", U"Hawaii"}, {U"ID", U"Idaho"}, {U"IL", U"Illinois"}, {U"IN", U"Indiana"}, {U"IA", U"Iowa"},
  {U"KS", U"Kansas"}, {U"KY", U"Kentucky"}, {U"LA", U"Louisiana"}, {U"ME", U"Maine"}, {U"MD", U"Maryland"},
  {U"MA", U"Massachusetts"}, {U"MI", U"Michigan"}, {U"MN", U"Minnesota"}, {U"MS", U"Mississippi"},
  {U"MO", U"Missouri"}, {U"MT", U"Montana"}, {U"NE", U"Nebraska"}, {U"NV", U"Nevada"}, {U"NH", U"New Hampshire"},
  {U"NJ", U"New Jersey"}, {U"NM", U"New Mexico"}, {U"NY", U"New York"}, {U"NC", U"North Carolina"},
  {U"ND", U"North Dakota"}, {U"OH", U"Ohio"}, {U"OK", U"Oklahoma"}, {U"OR", U"Oregon"}, {U"PA", U"Pennsylvania"},
  {U"RI", U"Rhode Island"}, {U"SC", U"South Carolina"}, {U"SD", U"South Dakota"}, {U"TN", U"Tennessee"},
  {U"TX", U"Texas"}, {U"UT", U"Utah"}, {U"VT", U"Vermont"}, {U"VA", U"Virginia"}, {U"WA", U"Washington"},
  {U"WV", U"West Virginia"}, {U"WI", U"Wisconsin"}, {U"WY", U"Wyoming"}, {U"DC", U"D C"}
};

// The AP abbreviations of the US states, read after a town and a comma: Talent, Ore., CHICAGO, Ill.
inline const std::vector<std::pair<std::u32string, std::u32string>> kApStates = {
  {U"Ala.", U"Alabama"}, {U"Ariz.", U"Arizona"}, {U"Ark.", U"Arkansas"}, {U"Calif.", U"California"},
  {U"Colo.", U"Colorado"}, {U"Conn.", U"Connecticut"}, {U"Del.", U"Delaware"}, {U"Fla.", U"Florida"},
  {U"Ga.", U"Georgia"}, {U"Ill.", U"Illinois"}, {U"Ind.", U"Indiana"}, {U"Kan.", U"Kansas"}, {U"Ky.", U"Kentucky"},
  {U"La.", U"Louisiana"}, {U"Md.", U"Maryland"}, {U"Mass.", U"Massachusetts"}, {U"Mich.", U"Michigan"},
  {U"Minn.", U"Minnesota"}, {U"Miss.", U"Mississippi"}, {U"Mo.", U"Missouri"}, {U"Mont.", U"Montana"},
  {U"Neb.", U"Nebraska"}, {U"Nev.", U"Nevada"}, {U"N.H.", U"New Hampshire"}, {U"N.J.", U"New Jersey"},
  {U"N.M.", U"New Mexico"}, {U"N.Y.", U"New York"}, {U"N.C.", U"North Carolina"}, {U"N.D.", U"North Dakota"},
  {U"Okla.", U"Oklahoma"}, {U"Ore.", U"Oregon"}, {U"Pa.", U"Pennsylvania"}, {U"R.I.", U"Rhode Island"},
  {U"S.C.", U"South Carolina"}, {U"S.D.", U"South Dakota"}, {U"Tenn.", U"Tennessee"}, {U"Tex.", U"Texas"},
  {U"Vt.", U"Vermont"}, {U"Va.", U"Virginia"}, {U"Wash.", U"Washington"}, {U"W.Va.", U"West Virginia"},
  {U"Wis.", U"Wisconsin"}, {U"Wyo.", U"Wyoming"}
};

// After a town and a comma: Talent, Ore.
inline bool after_place(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head();
  return head.size() > 2 && head.ends_with(U", ") && ::verbalis::text::unicode::isupper(::verbalis::text::last_words(head, 1).back()[0]);
}

// After the name of a company, not before a hyphen: Wells Fargo & Co, Eli Lilly And Co; not Co-Ordinator
inline bool after_company(const ::verbalis::text::Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  if (tail.starts_with(U'-') || !head.ends_with(U' ') || head.ends_with(U", ")) {
    return false;
  }
  auto words = ::verbalis::text::last_words(head, 1);
  return !words.empty() && (words.back() == U"&" || words.back() == U"and" || ::verbalis::text::unicode::isupper(words.back()[0]));
}

// Street types after the name of a street: Laguna Ct, San Tomas Expy
inline const std::vector<std::pair<std::u32string, std::u32string>> kStreetTypes = {
  {U"Ave", U"Avenue"}, {U"Blvd", U"Boulevard"}, {U"Rd", U"Road"}, {U"Ct", U"Court"}, {U"Ln", U"Lane"},
  {U"Pkwy", U"Parkway"}, {U"Hwy", U"Highway"}, {U"hwy", U"Highway"}, {U"Expy", U"Expressway"}, {U"Dr", U"Drive"},
  {U"St", U"Street"}, {U"st", U"Street"}, {U"Pl", U"Place"}, {U"Sq", U"Square"}, {U"Ter", U"Terrace"}
};

// Near a street or a state, without a house number: at NW 15th Avenue, 11th St NW, SE Colorado
inline bool around_street(const ::verbalis::text::Context& context) {
  namespace strings = ::verbalis::text::strings;
  std::u32string next = context.after(), previous = context.before();
  bool ordinal = next.size() > 2 && ::verbalis::text::unicode::isdigit(next[0]) &&
                 (next.ends_with(U"st") || next.ends_with(U"nd") || next.ends_with(U"rd") || next.ends_with(U"th"));
  bool state = std::ranges::any_of(kStates, [&](const auto& entry) { return entry.second == next; });
  bool street = std::ranges::any_of(kStreetTypes, [&](const auto& entry) {
    return strings::to_lower(entry.first) == previous || strings::to_lower(entry.second) == previous;
  });
  return ordinal || state || street;
}

// Directions between a house number and its street
inline const std::vector<std::pair<std::u32string, std::u32string>> kDirections = {
  {U"N", U"North"}, {U"S", U"South"}, {U"E", U"East"}, {U"W", U"West"}, {U"NE", U"Northeast"},
  {U"NW", U"Northwest"}, {U"SE", U"Southeast"}, {U"SW", U"Southwest"}
};

// Month abbreviations and their names
inline const std::vector<std::pair<std::u32string, std::u32string>> kMonthAbbreviations = {
  {U"Jan", U"January"}, {U"Feb", U"February"}, {U"Mar", U"March"},    {U"Apr", U"April"},
  {U"Jun", U"June"},    {U"Jul", U"July"},     {U"Aug", U"August"},   {U"Sep", U"September"},
  {U"Sept", U"September"}, {U"Oct", U"October"}, {U"Nov", U"November"}, {U"Dec", U"December"}
};

// The weekdays, by their abbreviations
inline const std::vector<std::pair<std::u32string, std::u32string>> kWeekdayAbbreviations = {
  {U"Mon", U"Monday"}, {U"Tue", U"Tuesday"}, {U"Tues", U"Tuesday"}, {U"Wed", U"Wednesday"}, {U"Thu", U"Thursday"},
  {U"Thur", U"Thursday"}, {U"Thurs", U"Thursday"}, {U"Fri", U"Friday"}, {U"Sat", U"Saturday"}, {U"Sun", U"Sunday"}
};

// A weekday after a preposition, before a date, or beside another: until Fri., on Mon. 5 May, Mon.-Fri., closed Sat.
inline bool weekday(const ::verbalis::text::Context& context) {
  static const auto after = ::verbalis::text::after_any(
      {U"until", U"till", U"on", U"by", U"from", U"through", U"thru", U"to", U"before", U"after", U"every", U"next",
       U"last"});
  static const auto beside = ::verbalis::text::beside_other(kWeekdayAbbreviations);
  return after(context) || before_number(context) || beside(context);
}

// A lowercase word after: Est. arrival
inline bool before_word(const ::verbalis::text::Context& context) {
  std::u32string word = context.after();
  return !word.empty() && ::verbalis::text::unicode::islower(word[0]);
}

inline const Terms kTermsBase = {
  .abbreviations = {
    // Before a number only: No. 5, #5
    {U"#", {{U"number", before_number}}},
    {U"No.", {{U"number", before_number}}},
    {U"no.", {{U"number", before_number}}},
    {U"Nos.", {{U"numbers", before_number}}},
    {U"vol.", {{U"volume", before_number}}},
    {U"Tel.", {{U"telephone", before_number}}},
    {U"Vol.", {{U"volume", before_number}}},
    {U"p.", {{U"page", before_number}}},
    {U"pp.", {{U"pages", before_number}}},
    {U"ch.", {{U"chapter", before_number}}},
    {U"Ch.", {{U"chapter", before_number}}},
    {U"fig.", {{U"figure", before_number}}},
    {U"Fig.", {{U"figure", before_number}}},
    // Anywhere
    {U"401(k)", {U"four oh one k"}},
    {U"9/11", {{U"September eleventh", undated}}},
    {U"e.g.", {U"for example"}},
    {U"i.e.", {U"that is"}},
    {U"etc.", {U"et cetera"}},
    {U"vs.", {U"versus"}},
    {U"Mr.", {U"Mister"}},
    {U"Mrs.", {U"Missus"}},
    {U"Dr.", {{U"Doctor", before_name}}},
    // Titles and company names, which the readers say in full: Dr Harries, Gov. Lamont, Harvest Health, Inc.
    {U"Dr", {{U"Doctor", before_name}}},
    {U"Mr", {{U"Mister", before_name}}},
    {U"Mrs", {{U"Missus", before_name}}},
    {U"Prof", {{U"Professor", before_name}}},
    {U"Prof.", {{U"Professor", before_name}}},
    {U"Rev.", {{U"Reverend", before_name}}},
    {U"Gov.", {{U"Governor", before_name}}},
    {U"Rep.", {{U"Representative", before_name}}},
    {U"Sgt.", {{U"Sergeant", before_name}}},
    {U"Capt.", {{U"Captain", before_name}}},
    {U"Lt.", {{U"Lieutenant", before_name}}},
    {U"Col.", {{U"Colonel", before_name}}},
    {U"Gen.", {{U"General", before_name}}},
    {U"Sen.", {{U"Senator", before_name}}},
    {U"Jr", {U"Junior"}},
    {U"Jr.", {U"Junior"}},
    {U"Inc", {U"Incorporated"}},
    {U"Inc.", {U"Incorporated"}},
    {U"Co", {{U"Company", after_company}}},
    {U"Co.", {{U"Company", after_company}}},
    {U"St.", {{U"Street", after_street}, {U"Saint", before_name}, U"Street"}},
    {U"&c.", {U"et cetera"}},
    {U"&c", {U"et cetera"}},
    {U"No", {{U"number", before_number}}},
    {U"approx.", {U"approximately"}},
    // After an ordinal: the 3rd fl.
    {U"fl.", {{U"floor", ::verbalis::text::after_ordinal}}},
    {U"Fl.", {{U"floor", ::verbalis::text::after_ordinal}}},
    {U"ref. no.", {U"reference number"}},
    {U"Ref. no.", {U"reference number"}},
    {U"Ref. No.", {U"reference number"}},
    {U"ref.", {{U"reference", before_number}}},
    {U"Ref.", {{U"reference", before_number}}},
    // Est. 1990, but Est. arrival
    {U"Est.", {{U"Established", before_number}, {U"Estimated", before_word}}},
    {U"est.", {{U"estimated", before_word}}},
    {U"Mt.", {{U"Mount", before_name}}},
    {U"Mt", {{U"Mount", before_name}}},
    {U"a", {{U"an", before_approximately}}},
    {U"A", {{U"An", before_approximately}}},
  },
  .web = {.dot = U"dot", .at = U"at", .slash = U"slash", .hyphen = U"dash", .underscore = U"underscore",
          .backslash = U"backslash", .colon = U"colon", .tilde = U"tilde", .word_paths = true,
          .digits = {U"zero", U"one", U"two", U"three", U"four", U"five", U"six", U"seven", U"eight", U"nine"}}
};

// With the month abbreviations around a number: Jan 15, jan. 15, JAN 15 2020, Jan-15; 25 Sept., 25 jul 2012 (but not
// "mar", a verb, in lowercase)
inline const Terms kTerms = [] {
  Terms terms = kTermsBase;
  for (const auto& [abbreviation, name] : kMonthAbbreviations) {
    std::u32string lower = ::verbalis::text::strings::to_lower(abbreviation);
    std::u32string upper;
    for (char32_t c : abbreviation) {
      upper += ::verbalis::text::unicode::toupper(c);
    }
    for (const auto& form : {abbreviation, lower, upper}) {
      if (form == U"mar") {
        continue;
      }
      for (const auto& key : {form, form + U"."}) {
        terms.abbreviations[key] = {{name, before_number}, {name, after_number}};
      }
      terms.abbreviations[form + U"-"] = {{name, before_year}};
    }
  }
  for (const auto& [abbreviation, name] : kWeekdayAbbreviations) {
    terms.abbreviations[abbreviation + U"."] = {{name, weekday}};
  }
  ::verbalis::steps::add_weekdays(terms, kWeekdayAbbreviations, U"", U" to ");
  for (const auto& [code, state] : kStates) {
    terms.abbreviations[code] = {{state, before_zip}, {state, after_town}};
  }
  for (const auto& [abbreviation, name] : kStreetTypes) {
    for (const auto& key : {abbreviation, abbreviation + U"."}) {
      auto& readings = terms.abbreviations[key];
      readings.insert(readings.begin(), {name, after_street});
    }
  }
  for (const auto& [abbreviation, state] : kApStates) {
    terms.abbreviations[abbreviation] = {{state, after_place}};
    terms.closing.insert(abbreviation);
  }
  terms.closing.insert({U"etc.", U"St.", U"Jr.", U"Inc."});
  for (const auto& [abbreviation, name] : kStreetTypes) {
    terms.closing.insert(abbreviation + U".");
  }
  // NE: Northeast around a street, beside Nebraska after a town
  for (const auto& [abbreviation, name] : kDirections) {
    for (const auto& key : {abbreviation, abbreviation + U"."}) {
      auto& readings = terms.abbreviations[key];
      readings.push_back({name, between_number_and_street});
      readings.push_back({name, around_street});
      readings.push_back({name, ::verbalis::text::after_degrees});
    }
  }
  return terms;
}();

} // namespace verbalis::languages::en
