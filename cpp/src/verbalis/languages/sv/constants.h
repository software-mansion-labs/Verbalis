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

namespace verbalis::languages::sv {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::text::Keys;

inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"noll", U"ett",  U"två",  U"tre",     U"fyra",    U"fem",    U"sex",    U"sju",    U"åtta",   U"nio",
  U"tio",  U"elva", U"tolv", U"tretton", U"fjorton", U"femton", U"sexton", U"sjutton", U"arton", U"nitton"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"tjugo", U"trettio", U"fyrtio", U"femtio", U"sextio", U"sjuttio", U"åttio", U"nittio"
};

// The ordinals of 1 to 19, which the ordinals of larger numbers end in: hundraförsta, tjugoandra
inline constexpr std::array<std::u32string_view, 20> kOrdinalOnes = {
  U"nollte",    U"första",    U"andra",     U"tredje",    U"fjärde",    U"femte",     U"sjätte",
  U"sjunde",    U"åttonde",   U"nionde",    U"tionde",    U"elfte",     U"tolfte",    U"trettonde",
  U"fjortonde", U"femtonde",  U"sextonde",  U"sjuttonde", U"artonde",   U"nittonde"
};

inline const std::vector<std::u32string> kMonths = {
  U"januari", U"februari", U"mars",      U"april",   U"maj",      U"juni",
  U"juli",    U"augusti",  U"september", U"oktober", U"november", U"december"
};

// A day before one of these reads as an ordinal: 17 maj, sjuttonde maj
inline const std::unordered_set<std::u32string> kMonthWords = {
  U"januari", U"februari", U"mars", U"april", U"maj", U"juni", U"juli", U"augusti", U"september", U"oktober",
  U"november", U"december", U"jan", U"feb", U"apr", U"aug", U"sep", U"sept", U"okt", U"nov", U"dec"
};

// Nouns counted with ett rather than en: ett kilo, en kilometer
inline const std::unordered_set<std::u32string> kNeuter = {
  U"kilo", U"gram", U"milligram", U"mikrogram", U"ton", U"hektar", U"rum", U"styck", U"pund", U"öre", U"år", U"barn",
  U"hus", U"land", U"lag", U"mål", U"fall", U"jobb", U"företag", U"liv", U"ord", U"steg", U"nummer", U"exemplar", U"dygn", U"set",
  U"parti", U"brott", U"beslut", U"förslag", U"försök", U"möte", U"ställe", U"kvartal", U"halvår", U"tillfälle",
  U"hål", U"slag", U"varv", U"skott", U"exempel", U"djur", U"träd", U"bolag", U"program", U"avsnitt"
};

// Words after a 1 which aren't a noun it counts: 1 av 5, 1 och 2, 1 i protokoll
inline const std::unordered_set<std::u32string> kNotNouns = {
  U"av", U"och", U"eller", U"i", U"till", U"på", U"mot", U"för", U"med", U"om", U"från", U"vid", U"efter", U"under",
  U"över", U"som", U"är", U"var", U"har", U"hade", U"blev"
};

// Words before a number which it numbers, not counts: division 1, artikel 1, hennes -1
inline const std::unordered_set<std::u32string> kNumbered = {
  U"division", U"artikel", U"nummer", U"kapitel", U"paragraf", U"sidan", U"punkt", U"version", U"vecka", U"väg",
  U"grupp", U"klass", U"fas", U"del", U"steg", U"period", U"omgång", U"avsnitt", U"säsong", U"etapp", U"minus", U"plus"
};

// Words before a 2-digit number after a minus which make it a year: covid -19, våren -23, februari -21
inline const std::unordered_set<std::u32string> kYearWords = {
  U"covid", U"våren", U"hösten", U"sommaren", U"vintern", U"januari", U"februari", U"mars", U"april", U"maj",
  U"juni", U"juli", U"augusti", U"september", U"oktober", U"november", U"december"
};

// Prepositions before a day and month which read it as a date even where it could be a half: på 1/2, till och med 17/2
inline const std::unordered_set<std::u32string> kDatePrepositions = {
  U"på", U"i", U"från", U"till", U"med", U"efter", U"före", U"sedan", U"om", U"vid"
};

// Words before a day and month written as 28/3: den 28/3, till och med 17/2 (and a newspaper: DN 28/3)
inline const std::unordered_set<std::u32string> kDateWords = {U"den", U"från", U"med", U"till", U"sedan", U"före"};

inline const std::unordered_map<std::u32string, Forms> kCurrencies = {
  {U"¢", {U"cent", U"cent"}},
  {U"kr", {U"krona", U"kronor"}},       {U"kronor", {U"krona", U"kronor"}},
  {U"SEK", {U"krona", U"kronor"}},      {U"€", {U"euro", U"euro"}},          {U"euro", {U"euro", U"euro"}},
  {U"EUR", {U"euro", U"euro"}},         {U"$", {U"dollar", U"dollar"}},      {U"dollar", {U"dollar", U"dollar"}},
  {U"USD", {U"dollar", U"dollar"}},     {U"£", {U"pund", U"pund"}},          {U"GBP", {U"pund", U"pund"}},
  {U"NOK", {U"norsk krona", U"norska kronor"}}, {U"DKK", {U"dansk krona", U"danska kronor"}},
  {U"CHF", {U"schweizisk franc", U"schweiziska franc"}},
  {U"US$", {U"amerikansk dollar", U"amerikanska dollar"}}, {U"C$", {U"kanadensisk dollar", U"kanadensiska dollar"}},
  {U"HK$", {U"hongkongdollar", U"hongkongdollar"}},
  // Millions and billions of kronor: 5 MSEK, 2,5 mdkr
  {U"MSEK", {U"miljon kronor", U"miljoner kronor"}}, {U"Mkr", {U"miljon kronor", U"miljoner kronor"}},
  {U"mnkr", {U"miljon kronor", U"miljoner kronor"}}, {U"mkr", {U"miljon kronor", U"miljoner kronor"}},
  {U"mdkr", {U"miljard kronor", U"miljarder kronor"}}, {U"Mdkr", {U"miljard kronor", U"miljarder kronor"}},
  {U"mSEK", {U"miljon kronor", U"miljoner kronor"}}, {U"öre", {U"öre", U"öre"}}
};

// Kronor and öre written with a colon: 25:26 kronor
inline const Keys kKronor = {U"kronor", U"kr"};
inline const std::unordered_set<std::u32string> kKronorWords = {U"kronor", U"kr"};

// Verbs before den which make it a pronoun: på Nynäs är den 9
inline const std::unordered_set<std::u32string> kCopulas = {U"är", U"var", U"blir", U"blev"};

// The hundredths of a currency: 249,50 kr, tvåhundrafyrtionio kronor och femtio öre
inline const std::unordered_map<std::u32string, std::u32string> kCents = {
  {U"kronor", U"öre"}, {U"euro", U"cent"}, {U"dollar", U"cent"}, {U"pund", U"pence"}, {U"amerikanska dollar", U"cent"},
  {U"kanadensiska dollar", U"cent"}, {U"hongkongdollar", U"cent"}
};

inline const std::unordered_map<std::u32string, Forms> kScales = {
  {U"miljon", {U"miljon", U"miljoner"}},   {U"miljoner", {U"miljon", U"miljoner"}},
  {U"milj.", {U"miljon", U"miljoner"}},    {U"milj", {U"miljon", U"miljoner"}},
  {U"mn", {U"miljon", U"miljoner"}},       {U"miljard", {U"miljard", U"miljarder"}},
  {U"miljarder", {U"miljard", U"miljarder"}}, {U"mdr", {U"miljard", U"miljarder"}},
  {U"md", {U"miljard", U"miljarder"}},     {U"biljon", {U"biljon", U"biljoner"}},
  {U"biljoner", {U"biljon", U"biljoner"}}, {U"k", {U"tusen", U"tusen"}}
};

inline const std::unordered_map<std::u32string, Forms> kUnits = {
  {U"mAh", {U"milliamperetimme", U"milliamperetimmar"}},
  {U"x", {U"gång", U"gånger"}},
  {U"km", {U"kilometer", U"kilometer"}},     {U"m", {U"meter", U"meter"}},
  {U"cm", {U"centimeter", U"centimeter"}},   {U"mm", {U"millimeter", U"millimeter"}},
  {U"m²", {U"kvadratmeter", U"kvadratmeter"}}, {U"m2", {U"kvadratmeter", U"kvadratmeter"}},
  {U"kvm", {U"kvadratmeter", U"kvadratmeter"}}, {U"km²", {U"kvadratkilometer", U"kvadratkilometer"}},
  {U"m³", {U"kubikmeter", U"kubikmeter"}},   {U"ha", {U"hektar", U"hektar"}},
  {U"kg", {U"kilo", U"kilo"}},               {U"g", {U"gram", U"gram"}},
  {U"mg", {U"milligram", U"milligram"}},     {U"t", {U"ton", U"ton"}},
  {U"l", {U"liter", U"liter"}},              {U"ml", {U"milliliter", U"milliliter"}},
  {U"cl", {U"centiliter", U"centiliter"}},   {U"dl", {U"deciliter", U"deciliter"}},
  {U"TB", {U"terabyte", U"terabyte"}},       {U"GB", {U"gigabyte", U"gigabyte"}},
  {U"MB", {U"megabyte", U"megabyte"}},       {U"Hz", {U"hertz", U"hertz"}},
  {U"W", {U"watt", U"watt"}},                {U"kW", {U"kilowatt", U"kilowatt"}},
  {U"MW", {U"megawatt", U"megawatt"}},       {U"GW", {U"gigawatt", U"gigawatt"}},
  {U"kWh", {U"kilowattimme", U"kilowattimmar"}}, {U"MWh", {U"megawattimme", U"megawattimmar"}},
  {U"GWh", {U"gigawattimme", U"gigawattimmar"}}, {U"TWh", {U"terawattimme", U"terawattimmar"}},
  {U"V", {U"volt", U"volt"}},
  {U"km/h", {U"kilometer i timmen", U"kilometer i timmen"}},
  {U"°C", {U"grad Celsius", U"grader Celsius"}}, {U"° C", {U"grad Celsius", U"grader Celsius"}},
  {U"°", {U"grad", U"grader"}},              {U"tim", {U"timme", U"timmar"}},
  {U"min", {U"minut", U"minuter"}},          {U"s", {U"sekund", U"sekunder"}},
  {U"h", {U"timme", U"timmar"}},             {U"°F", {U"grad Fahrenheit", U"grader Fahrenheit"}},
  {U"sek", {U"sekund", U"sekunder"}},        {U"hk", {U"hästkraft", U"hästkrafter"}},
  {U"dB", {U"decibel", U"decibel"}},         {U"µg", {U"mikrogram", U"mikrogram"}},
  {U"μg", {U"mikrogram", U"mikrogram"}},     {U"st", {U"styck", U"stycken"}},
  {U"kcal", {U"kilokalori", U"kilokalorier"}}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"en halv"}, {{24, 7}, U"tjugofyra sju"}
};

// Words before a clock time written with a dot: klockan 14.30, kl. 14.30 (kl. reads klockan first)
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"klockan", U"kl", U"vid", U"från", U"till", U"mellan", U"efter", U"före", U"innan", U"sedan", U"runt", U"strax",
  U"börjar", U"startar", U"spelas", U"avgår", U"öppnar", U"stänger" // Matchen börjar 19.30: a clock time
};

// Starts of words of sport, which make a range of goals a score: vann med 3-0, 2-2 i halvtid
inline const Keys kSportWords = {
  U"match", U"vann", U"vinn", U"vinst", U"seger", U"segr", U"förlo", U"förlust", U"oavgjort", U"kvitter",
  U"mål", U"ledning", U"ledde", U"resultat", U"final", U"semifinal", U"halvtid", U"halvlek", U"period",
  U"allsvenska", U"superettan", U"shl", U"hockeyallsvenska", U"fotboll", U"hockey", U"handboll", U"bandy",
  U"innebandy", U"poäng", U"tabell", U"serie", U"derby", U"cup", U"straff", U"hemma", U"borta", U"slutsignal",
  U"reducer", U"utjämn", U"avgjord", U"set", U"föll", U"besegra", U"slog", U"slagit", U"spelade", U"lag", U"omgång",
  U"vm", U"kvartsfinal", U"nicka", U"powerplay", U"underläge", U"placera", U"satte", U"slutade", U"slutresultat",
  U"siffror", U"skrevs", U"vunn"
};

// Words before and after a pair of small numbers which make it a score: det blev 2-0 mot, låg under med 5-0.
inline const std::unordered_set<std::u32string> kScoreVerbs = {U"blev", U"med", U"till"};
inline const std::unordered_set<std::u32string> kAfterScores = {
  U"mot", U"i", U"efter", U"för", U"och", U"hemma", U"borta", U"på", U"till"
};

// A sport whose scores read with mot: 85–65, åttiofem mot sextiofem
inline const Keys kBasket = {U"basket"};

// Karl XII (Karl den tolfte), kapitel III (tre)
inline const RomanCues kRomanCues = {
  .names = {
    U"karl", U"carl", U"gustav", U"gustaf", U"erik", U"johan", U"kristina", U"oscar", U"oskar", U"fredrik",
    U"adolf", U"magnus", U"olof", U"birger", U"sten", U"ulrika", U"henrik", U"ludvig", U"louis", U"napoleon",
    U"elizabeth", U"elisabeth", U"johannes", U"paulus", U"benedictus", U"pius", U"gregorius", U"leo",
    U"alexander", U"george", U"richard", U"edward", U"harald", U"olav", U"haakon", U"christian", U"frederik",
    U"margrethe", U"kristian", U"charles", U"william", U"henry", U"jakob", U"peter", U"nikolaj", U"nikolaus", U"filip", U"felipe"
  },
  .before = {U"kapitel", U"division", U"del", U"avsnitt", U"fas", U"klass", U"akt", U"bilaga", U"etapp", U"säsong"},
  .after = {}
};

// The queens among the names of kRomanCues, whose first and second end in a: Kristina den första
inline const std::unordered_set<std::u32string> kQueens = {
  U"kristina", U"ulrika", U"elizabeth", U"elisabeth", U"margrethe"
};

// Ordinal endings written after the digits: 1:a, 3:e, 21:a
inline const Keys kOrdinalSuffixes = {U":a", U":e"};

// Endings after the digits and a colon: Teater 23:s (tjugotres), 21:an (tjugoettan), 21:ans
inline const Keys kColonSuffixes = {U":ans", U":an", U":s"};

// 17/5 2024, 17.5.2024: with its year
inline const DateFormat kDateFormat = {.separators = U"/.", .boundaries = U".,/-", .short_year = false};

// 08-123 456 78, 070-123 45 67, 031-12 34 56, 070-1234567: an area code with a leading zero, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 4}, {2, 3}, {2, 3}, {2, 3}}, .separators = U"- ", .leading_zero = true},
  {.groups = {{2, 4}, {2, 3}, {2, 4}}, .separators = U"- ", .leading_zero = true},
  {.groups = {{2, 4}, {5, 8}}, .separators = U"-", .leading_zero = true}
};

// What an amount is counted by after a slash: 12 kr/kg, tolv kronor per kilo
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"h", U"i timmen"},        {U"tim", U"i timmen"},     {U"timme", U"i timmen"},  {U"min", U"i minuten"},
  {U"s", U"i sekunden"},      {U"dag", U"per dag"},      {U"dygn", U"per dygn"},   {U"vecka", U"per vecka"},
  {U"mån", U"i månaden"},     {U"månad", U"i månaden"},  {U"år", U"per år"},       {U"kg", U"per kilo"},
  {U"l", U"per liter"},       {U"km", U"per kilometer"}, {U"m", U"per meter"},     {U"m²", U"per kvadratmeter"},
  {U"m2", U"per kvadratmeter"}, {U"kvm", U"per kvadratmeter"}, {U"kWh", U"per kilowattimme"},
  {U"person", U"per person"}, {U"portion", U"per portion"}, {U"st", U"per styck"}, {U"ha", U"per hektar"}
};

inline const Notation kNotation = {
  .group_separators = U".   ", .decimal_separators = U",.", .time_separators = U":.", .time_suffixes = {},
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true, .short_seasons = true,
  .per = kPer,
  .code_cues = {U"nummer", U"id"},
  .duration_cues = {U"varade", U"varar", U"längd"},
  .duration_phrases = {U"längd är", U"längd var", U"längd på", U"längden är", U"längden var", U"varade bara",
                       U"varade i"},
  .minute_words = {U"minuter", U"min"},
  .versions = {U"version", U"versionen"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"punkt", .dot = U"punkt", .range = U" till ", .by = U"gånger", .score = U"-", .minus = U"minus",
  .plus = U"plus", .fraction = U" och ", .half = U" och en halv", .rating = U"av"
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::after_digit;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::Readings;

inline const Readings kSymbols = {
  {U"§§", {U"paragraferna"}},
  // 25:-: a round price in crowns
  {U":-", {{U"kronor", after_digit}}},
  {U"&", {U"och"}},      {U"€", {U"euro"}},       {U"$", {U"dollar"}},      {U"£", {U"pund"}},   {U"+", {U"plus"}},
  {U"=", {U"är lika med"}}, {U"@", {U"snabel-a"}}, {U"%", {U"procent"}},     {U"°", {U"grader"}}, {U"#", {{U"sharp", ::verbalis::text::after_note}, U"hashtagg"}},
  {U"²", {U"i kvadrat"}}, {U"π", {U"pi"}},        {U"×", {U"gånger"}}, {U"÷", {U"delat med"}},      {U"½", {U"en halv"}}, {U"§", {U"paragraf"}},
  {U"≥", {U"större än eller lika med"}},
  {U"≤", {U"mindre än eller lika med"}},
  {U"±", {U"plus minus"}},
  {U"+/-", {U"plus minus"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"mindre än", before_value}}},
  {U">", {{U"större än", compares_name}, {U"mer än", before_value}}},
  {U"~", {{U"cirka", before_value}}},
  {U"≈", {{U"cirka", before_value}}}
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

// Numbers written as words or a half, before a unit: fyra kg, ½ dl (normalized to 1/2)
inline const std::unordered_set<std::u32string> kCountWords = {
  U"½", U"1/2", U"en", U"ett", U"två", U"tre", U"fyra", U"fem", U"sex", U"sju", U"åtta", U"nio", U"tio", U"halv"
};

// The books of the Bible counted by an ordinal: 1 Tessalonikerbrevet, 2 Mosebok
inline const Keys kBooks = {U"brevet", U"Mosebok", U"Kungaboken", U"Samuelsboken", U"Krönikeboken"};

// A common noun in the singular after it, by its ending: s.k. adblockeridentifiering, så kallad
inline bool before_common_noun(const ::verbalis::text::Context& context) {
  std::u32string next = context.after();
  return next.ends_with(U"ing") || next.ends_with(U"het") || next.ends_with(U"tion") || next.ends_with(U"else");
}

inline const Terms kTerms = {
  .abbreviations = {
    {U"#", {{U"nummer", before_number}}},
    // A compass point after degrees: 35° N
    {U"N", {{U"nord", ::verbalis::text::after_degrees}}},
    {U"S", {{U"syd", ::verbalis::text::after_degrees}}},
    {U"Ö", {{U"öst", ::verbalis::text::after_degrees}}},
    {U"E", {{U"öst", ::verbalis::text::after_degrees}}},
    {U"V", {{U"väst", ::verbalis::text::after_degrees}}},
    {U"W", {{U"väst", ::verbalis::text::after_degrees}}},
    {U"fig.", {{U"figur", before_number}}},
    {U"Fig.", {{U"figur", before_number}}},
    {U"No.", {{U"nummer", before_number}}},
    // Before a number only: nr 5, kl. 14.30
    {U"nr", {{U"nummer", before_number}}},
    {U"Nr", {{U"nummer", before_number}}},
    {U"kl.", {{U"klockan", before_number}}},
    {U"kl", {{U"klockan", before_number}}},
    {U"Kl.", {{U"Klockan", before_number}}},
    {U"s.", {{U"sidan", before_number}}},
    {U"kap.", {{U"kapitel", before_number}}},
    {U"v.", {{U"vecka", before_number}}},
    {U"tel.", {{U"telefon", before_number}}},
    // Before a name: dr Svensson, S:t Eriksgatan
    {U"dr", {{U"doktor", before_name}}},
    {U"dr.", {{U"doktor", before_name}}},
    {U"Dr", {{U"doktor", before_name}}},
    {U"Dr.", {{U"doktor", before_name}}},
    {U"prof.", {{U"professor", before_name}}},
    {U"Prof.", {{U"professor", before_name}}},
    {U"S:t", {{U"Sankt", before_name}}},
    {U"St", {{U"Sankt", before_name}}},
    {U"St.", {{U"Sankt", before_name}}},
    {U"S:ta", {{U"Sankta", before_name}}},
    // After a day: 2 jan. 2003
    {U"jan.", {{U"januari", after_any(kDays)}}},
    {U"feb.", {{U"februari", after_any(kDays)}}},
    {U"apr.", {{U"april", after_any(kDays)}}},
    {U"aug.", {{U"augusti", after_any(kDays)}}},
    {U"sep.", {{U"september", after_any(kDays)}}},
    {U"sept.", {{U"september", after_any(kDays)}}},
    {U"okt.", {{U"oktober", after_any(kDays)}}},
    {U"nov.", {{U"november", after_any(kDays)}}},
    {U"dec.", {{U"december", after_any(kDays)}}},
    // After a number written as a word: fyra kg, ½ dl
    {U"kg", {{U"kilo", after_any(kCountWords)}}},
    {U"dl", {{U"deciliter", after_any(kCountWords)}}},
    {U"km", {{U"kilometer", after_any(kCountWords)}}},
    // How often: en gång/vecka
    {U"gång/vecka", {U"gång per vecka"}},
    {U"gång/dag", {U"gång per dag"}},
    {U"gång/månad", {U"gång per månad"}},
    {U"gång/år", {U"gång per år"}},
    {U"gånger/vecka", {U"gånger per vecka"}},
    {U"gånger/dag", {U"gånger per dag"}},
    {U"gånger/år", {U"gånger per år"}},
    // Anywhere
    {U"bl.a.", {U"bland annat"}},
    {U"nr.", {U"nummer"}},
    {U"t.ex.", {U"till exempel"}},
    {U"t.ex", {U"till exempel"}},
    {U"ca", {U"cirka"}},
    {U"ca.", {U"cirka"}},
    {U"osv.", {U"och så vidare"}},
    {U"o.s.v.", {U"och så vidare"}},
    {U"dvs.", {U"det vill säga"}},
    {U"d.v.s.", {U"det vill säga"}},
    {U"dvs", {U"det vill säga"}},
    {U"pga.", {U"på grund av"}},
    {U"p.g.a.", {U"på grund av"}},
    {U"pga", {U"på grund av"}},
    {U"s.k.", {{U"så kallat", after_any({U"ett"})}, {U"så kallad", after_any({U"en"})},
                {U"så kallad", before_common_noun}, U"så kallade"}},
    {U"t ex", {U"till exempel"}},
    {U"fr.o.m.", {U"från och med"}},
    {U"t.o.m.", {U"till och med"}},
    {U"m.m.", {U"med mera"}},
    {U"m.fl.", {U"med flera"}},
    {U"mfl.", {U"med flera"}},
    {U"etc.", {U"etcetera"}},
    {U"inkl.", {U"inklusive"}},
    {U"exkl.", {U"exklusive"}},
    {U"resp.", {U"respektive"}},
    {U"jfr", {U"jämför"}},
    {U"jfr.", {U"jämför"}},
    {U"f.d.", {U"före detta"}},
    {U"fd.", {U"före detta"}},
    {U"f.ö.", {U"för övrigt"}},
    {U"ang.", {U"angående"}},
    {U"enl.", {U"enligt"}},
    {U"ev.", {U"eventuellt"}},
    {U"e.Kr.", {U"efter Kristus"}},
    {U"f.Kr.", {U"före Kristus"}},
    {U"f.Kr", {U"före Kristus"}},
    {U"f. Kr.", {U"före Kristus"}},
    {U"vs.", {U"versus"}},
  },
  .web = {.dot = U"punkt", .at = U"snabel-a", .slash = U"snedstreck", .hyphen = U"bindestreck",
          .underscore = U"understreck", .backslash = U"omvänt snedstreck", .colon = U"kolon", .tilde = U"tilde",
          .digits = {U"noll", U"ett", U"två", U"tre", U"fyra", U"fem", U"sex", U"sju", U"åtta", U"nio"},
          .domains = {U"se"}},
  .closing = {U"osv.", U"o.s.v.", U"etc.", U"m.m.", U"m.fl.", U"mfl."}
};

} // namespace verbalis::languages::sv
