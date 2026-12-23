#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/normalize.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/strings.h>
#include <verbalis/text/unicode.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::cs {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

// A noun's forms after a number, singular then plural, each in the order of Case, its gender, and whether it names
// a living being (which takes jednoho in the accusative: viděl jednoho hráče)
struct Noun {
  std::array<std::u32string, 6> singular;
  std::array<std::u32string, 6> plural;
  Gender gender = Gender::MASCULINE;
  bool animate = false;
};

// A noun from its twelve forms, separated by spaces.
inline Noun noun(std::u32string_view forms, Gender gender, bool animate = false) {
  Noun result{.singular = {}, .plural = {}, .gender = gender, .animate = animate};
  for (size_t i = 0, start = 0; i < 12; ++i) {
    size_t end = std::min(forms.find(U' ', start), forms.size());
    (i < 6 ? result.singular[i] : result.plural[i - 6]) = forms.substr(start, end - start);
    start = end + 1;
  }
  return result;
}

// A hard masculine noun from its stem: metr, metru, metry, metrů.
inline Noun masculine(std::u32string_view stem) {
  std::u32string s(stem);
  return {.singular = {s, s + U"u", s + U"u", s, s + U"em", s + U"u"},
          .plural = {s + U"y", s + U"ů", s + U"ům", s + U"y", s + U"y", s + U"ech"},
          .gender = Gender::MASCULINE};
}

// A hard feminine noun from its stem: hodina, hodině, hodin.
inline Noun feminine(std::u32string_view stem) {
  std::u32string s(stem);
  return {.singular = {s + U"a", s + U"y", s + U"ě", s + U"u", s + U"ou", s + U"ě"},
          .plural = {s + U"y", s, s + U"ám", s + U"y", s + U"ami", s + U"ách"},
          .gender = Gender::FEMININE};
}

// A noun followed by words that don't inflect: stupeň Celsia, kilometr za hodinu
inline Noun followed(Noun base, std::u32string_view words) {
  for (size_t c = 0; c < 6; ++c) {
    base.singular[c] += U" " + std::u32string(words);
    base.plural[c] += U" " + std::u32string(words);
  }
  return base;
}

// A noun with an adjective after it, from the adjective's twelve forms: metr čtvereční, metrů čtverečních
inline Noun qualified(const Noun& base, std::u32string_view adjective) {
  Noun forms = noun(adjective, base.gender), result = base;
  for (size_t c = 0; c < 6; ++c) {
    result.singular[c] += U" " + forms.singular[c];
    result.plural[c] += U" " + forms.plural[c];
  }
  return result;
}

// --- Number words ---

inline constexpr std::array<std::u32string_view, 6> kZero = {U"nula", U"nuly", U"nule", U"nulu", U"nulou", U"nule"};

// "1" by gender (masculine, feminine, neuter), each in the order of Case
inline constexpr std::array<std::array<std::u32string_view, 6>, 3> kOne = {{
  {U"jeden", U"jednoho", U"jednomu", U"jeden", U"jedním", U"jednom"},
  {U"jedna", U"jedné", U"jedné", U"jednu", U"jednou", U"jedné"},
  {U"jedno", U"jednoho", U"jednomu", U"jedno", U"jedním", U"jednom"}
}};

// 2, 3 and 4 in the order of Case (2 in the nominative and accusative is masculine: dvě otherwise)
inline constexpr std::array<std::array<std::u32string_view, 6>, 3> kFew = {{
  {U"dva", U"dvou", U"dvěma", U"dva", U"dvěma", U"dvou"},
  {U"tři", U"tří", U"třem", U"tři", U"třemi", U"třech"},
  {U"čtyři", U"čtyř", U"čtyřem", U"čtyři", U"čtyřmi", U"čtyřech"}
}};

// From 5 to 19 and the tens: the nominative and accusative, then the form of every other case
inline constexpr std::array<std::array<std::u32string_view, 2>, 20> kOnes = {{
  {U"", U""}, {U"", U""}, {U"", U""}, {U"", U""}, {U"", U""},
  {U"pět", U"pěti"},           {U"šest", U"šesti"},         {U"sedm", U"sedmi"},         {U"osm", U"osmi"},
  {U"devět", U"devíti"},       {U"deset", U"deseti"},       {U"jedenáct", U"jedenácti"}, {U"dvanáct", U"dvanácti"},
  {U"třináct", U"třinácti"},   {U"čtrnáct", U"čtrnácti"},   {U"patnáct", U"patnácti"},   {U"šestnáct", U"šestnácti"},
  {U"sedmnáct", U"sedmnácti"}, {U"osmnáct", U"osmnácti"},   {U"devatenáct", U"devatenácti"}
}};

inline constexpr std::array<std::array<std::u32string_view, 2>, 10> kTens = {{
  {U"", U""}, {U"", U""}, {U"dvacet", U"dvaceti"}, {U"třicet", U"třiceti"}, {U"čtyřicet", U"čtyřiceti"},
  {U"padesát", U"padesáti"}, {U"šedesát", U"šedesáti"}, {U"sedmdesát", U"sedmdesáti"}, {U"osmdesát", U"osmdesáti"},
  {U"devadesát", U"devadesáti"}
}};

inline constexpr std::array<std::u32string_view, 6> kHundred = {U"sto", U"sta", U"stu", U"sto", U"stem", U"stu"};

inline const Noun kThousand = noun(U"tisíc tisíce tisíci tisíc tisícem tisíci tisíce tisíc tisícům tisíce tisíci tisících", Gender::MASCULINE);
inline const Noun kMillion = noun(U"milion milionu milionu milion milionem milionu miliony milionů milionům miliony miliony milionech", Gender::MASCULINE);
inline const Noun kBillion = feminine(U"miliard");
inline const Noun kTrillion = noun(U"bilion bilionu bilionu bilion bilionem bilionu biliony bilionů bilionům biliony biliony bilionech", Gender::MASCULINE);

// Ordinals in the masculine nominative; one in -ý takes hard endings, one in -í soft ones
inline constexpr std::array<std::u32string_view, 20> kOrdinalOnes = {
  U"nultý",      U"první",      U"druhý",      U"třetí",       U"čtvrtý",     U"pátý",      U"šestý",
  U"sedmý",      U"osmý",       U"devátý",     U"desátý",      U"jedenáctý",  U"dvanáctý",  U"třináctý",
  U"čtrnáctý",   U"patnáctý",   U"šestnáctý",  U"sedmnáctý",   U"osmnáctý",   U"devatenáctý"
};

inline constexpr std::array<std::u32string_view, 10> kOrdinalTens = {
  U"", U"", U"dvacátý", U"třicátý", U"čtyřicátý", U"padesátý", U"šedesátý", U"sedmdesátý", U"osmdesátý", U"devadesátý"
};

inline constexpr std::array<std::u32string_view, 10> kOrdinalHundreds = {
  U"", U"stý", U"dvoustý", U"třístý", U"čtyřstý", U"pětistý", U"šestistý", U"sedmistý", U"osmistý", U"devítistý"
};

// Adjective endings, hard (-ý) then soft (-í): masculine, feminine, neuter, and plural (neuter: šedesátá léta), each in
// the order of Case
inline constexpr std::array<std::array<std::array<std::u32string_view, 6>, 4>, 2> kOrdinalEndings = {{
  {{{U"ý", U"ého", U"ému", U"ý", U"ým", U"ém"},
    {U"á", U"é", U"é", U"ou", U"ou", U"é"},
    {U"é", U"ého", U"ému", U"é", U"ým", U"ém"},
    {U"á", U"ých", U"ým", U"á", U"ými", U"ých"}}},
  {{{U"í", U"ího", U"ímu", U"í", U"ím", U"ím"},
    {U"í", U"í", U"í", U"í", U"í", U"í"},
    {U"í", U"ího", U"ímu", U"í", U"ím", U"ím"},
    {U"í", U"ích", U"ím", U"í", U"ími", U"ích"}}}
}};

// The forms of 1 to 4 inside a compound word: jednoletý, dvoudenní, třímístný, čtyřhra
inline constexpr std::array<std::u32string_view, 5> kCombining = {U"", U"jedno", U"dvou", U"tří", U"čtyř"};

inline constexpr std::array<std::u32string_view, 10> kDigits = {
  U"nula", U"jedna", U"dva", U"tři", U"čtyři", U"pět", U"šest", U"sedm", U"osm", U"devět"
};

// Denominators of fractions: a feminine stem (třetina, dvě třetiny, pět třetin)
inline constexpr std::array<std::u32string_view, 11> kDenominators = {
  U"", U"", U"polovin", U"třetin", U"čtvrtin", U"pětin", U"šestin", U"sedmin", U"osmin", U"devítin", U"desetin"
};

// Months in the order of Case: leden, ledna, lednu, leden, lednem, lednu
inline const std::array<std::array<std::u32string_view, 6>, 12> kMonths = {{
  {U"leden", U"ledna", U"lednu", U"leden", U"lednem", U"lednu"},
  {U"únor", U"února", U"únoru", U"únor", U"únorem", U"únoru"},
  {U"březen", U"března", U"březnu", U"březen", U"březnem", U"březnu"},
  {U"duben", U"dubna", U"dubnu", U"duben", U"dubnem", U"dubnu"},
  {U"květen", U"května", U"květnu", U"květen", U"květnem", U"květnu"},
  {U"červen", U"června", U"červnu", U"červen", U"červnem", U"červnu"},
  {U"červenec", U"července", U"červenci", U"červenec", U"červencem", U"červenci"},
  {U"srpen", U"srpna", U"srpnu", U"srpen", U"srpnem", U"srpnu"},
  {U"září", U"září", U"září", U"září", U"zářím", U"září"},
  {U"říjen", U"října", U"říjnu", U"říjen", U"říjnem", U"říjnu"},
  {U"listopad", U"listopadu", U"listopadu", U"listopad", U"listopadem", U"listopadu"},
  {U"prosinec", U"prosince", U"prosinci", U"prosinec", U"prosincem", U"prosinci"}
}};

// --- Nouns counted by numbers ---

inline const Noun kKoruna = feminine(U"korun");
inline const Noun kHaler = noun(U"haléř haléře haléři haléř haléřem haléři haléře haléřů haléřům haléře haléři haléřích", Gender::MASCULINE);
inline const Noun kEuro = noun(U"euro eura euru euro eurem euru eura eur eurům eura eury eurech", Gender::NEUTER);
inline const Noun kDollar = masculine(U"dolar");
inline const Noun kCent = masculine(U"cent");
// USD: americký dolar, amerických dolarů
inline const Noun kUsDollar = {
  .singular = {U"americký dolar", U"amerického dolaru", U"americkému dolaru", U"americký dolar", U"americkým dolarem",
               U"americkém dolaru"},
  .plural = {U"americké dolary", U"amerických dolarů", U"americkým dolarům", U"americké dolary",
             U"americkými dolary", U"amerických dolarech"},
  .gender = Gender::MASCULINE
};
inline const Noun kZloty = noun(U"zlatý zlatého zlatému zlatý zlatým zlatém zlaté zlatých zlatým zlaté zlatými zlatých", Gender::MASCULINE);
inline const Noun kPound = noun(U"libra libry libře libru librou libře libry liber librám libry librami librách", Gender::FEMININE);
inline const Noun kPercent = noun(U"procento procenta procentu procento procentem procentu procenta procent procentům procenta procenty procentech", Gender::NEUTER);
inline const Noun kHour = feminine(U"hodin");
inline const Noun kMinute = feminine(U"minut");
inline const Noun kSecond = feminine(U"sekund");
inline const Noun kArcSecond = feminine(U"vteřin");
inline const Noun kDegree = noun(U"stupeň stupně stupni stupeň stupněm stupni stupně stupňů stupňům stupně stupni stupních", Gender::MASCULINE);

inline constexpr std::u32string_view kSquare = U"čtvereční čtverečního čtverečnímu čtvereční čtverečním čtverečním čtvereční čtverečních čtverečním čtvereční čtverečními čtverečních";
inline constexpr std::u32string_view kCubic = U"krychlový krychlového krychlovému krychlový krychlovým krychlovém krychlové krychlových krychlovým krychlové krychlovými krychlových";

inline const std::unordered_map<std::u32string, Noun> kCurrencies = {
  {U"¢", kCent},
  {U"Kč", kKoruna}, {U"CZK", kKoruna}, {U"€", kEuro}, {U"EUR", kEuro}, {U"$", kDollar}, {U"US$", kDollar},
  {U"USD", kUsDollar}, {U"zl.", kZloty}, {U"£", kPound}, {U"GBP", kPound}, {U"CHF", masculine(U"frank")}, {U"¥", masculine(U"jen")},
  {U"JPY", masculine(U"jen")}
};

// The hundredth of a currency: 249,50 Kč dvě stě čtyřicet devět korun padesát haléřů
inline const std::unordered_map<std::u32string, const Noun*> kHundredths = {
  {U"Kč", &kHaler}, {U"CZK", &kHaler}, {U"€", &kCent}, {U"EUR", &kCent}, {U"$", &kCent}, {U"US$", &kCent},
  {U"USD", &kCent}
};

inline const std::unordered_map<std::u32string, Noun> kScales = {
  {U"tis.", kThousand}, {U"mil.", kMillion}, {U"mld.", kBillion}, {U"mld", kBillion},
  // 40 milion nahrávek: a scale written in the singular after a larger count, read in its form (čtyřicet milionů)
  {U"milion", kMillion}, {U"milión", kMillion}, {U"miliarda", kBillion}
};

// Scales written out after an amount with its currency before it: $15.5bn, £60 milionů, $1,2 miliard
inline const std::unordered_map<std::u32string, Noun> kScaleWords = {
  {U"bn", kBillion}, {U"million", kMillion}, {U"billion", kBillion}, {U"milion", kMillion}, {U"milionu", kMillion},
  {U"miliony", kMillion}, {U"milionů", kMillion}, {U"milión", kMillion}, {U"miliónů", kMillion},
  {U"miliarda", kBillion}, {U"miliardy", kBillion}, {U"miliard", kBillion}
};

inline const std::unordered_map<std::u32string, Noun> kUnits = {
  {U"mAh", feminine(U"miliampérhodin")},
  {U"x", noun(U"krát krát krát krát krát krát krát krát krát krát krát krát", Gender::MASCULINE)},
  {U"km", masculine(U"kilometr")}, {U"m", masculine(U"metr")}, {U"cm", masculine(U"centimetr")},
  {U"mm", masculine(U"milimetr")}, {U"m²", qualified(masculine(U"metr"), kSquare)},
  {U"m2", qualified(masculine(U"metr"), kSquare)}, {U"km²", qualified(masculine(U"kilometr"), kSquare)},
  {U"km2", qualified(masculine(U"kilometr"), kSquare)}, {U"m³", qualified(masculine(U"metr"), kCubic)},
  {U"m3", qualified(masculine(U"metr"), kCubic)}, {U"ha", masculine(U"hektar")},
  {U"kg", masculine(U"kilogram")}, {U"g", masculine(U"gram")}, {U"mg", masculine(U"miligram")},
  {U"µg", masculine(U"mikrogram")}, {U"μg", masculine(U"mikrogram")}, {U"t", feminine(U"tun")},
  {U"l", masculine(U"litr")}, {U"ml", masculine(U"mililitr")}, {U"W", masculine(U"watt")},
  {U"kW", masculine(U"kilowatt")}, {U"MW", masculine(U"megawatt")}, {U"GW", masculine(U"gigawatt")},
  {U"kWh", feminine(U"kilowatthodin")}, {U"MWh", feminine(U"megawatthodin")}, {U"GWh", feminine(U"gigawatthodin")},
  {U"V", masculine(U"volt")}, {U"kV", masculine(U"kilovolt")}, {U"Hz", masculine(U"hertz")},
  {U"MB", masculine(U"megabajt")}, {U"GB", masculine(U"gigabajt")}, {U"TB", masculine(U"terabajt")},
  {U"dB", masculine(U"decibel")}, {U"Torr", masculine(U"torr")}, {U"px", masculine(U"pixel")}, {U"pix", masculine(U"pixel")},
  {U"Mpx", masculine(U"megapixel")}, {U"km/h", followed(masculine(U"kilometr"), U"za hodinu")},
  {U"m/s", followed(masculine(U"metr"), U"za sekundu")},
  {U"°F", followed(kDegree, U"Fahrenheita")}, {U"s", kSecond},
  {U"°C", followed(kDegree, U"Celsia")}, {U"° C", followed(kDegree, U"Celsia")}, {U"°", kDegree},
  {U"h", kHour}, {U"min", kMinute}, {U"min.", kMinute}, {U"ks", masculine(U"kus")}
};

// Nouns an ordinal agrees with, in the singular: 48. kole, 4. řady, 19. století
inline const std::vector<Noun> kOrdinalNouns = {
  feminine(U"minut"), feminine(U"řad"), feminine(U"sezon"), feminine(U"sezón"), feminine(U"etap"), feminine(U"vln"),
  feminine(U"tříd"), feminine(U"třetin"), feminine(U"kapitol"), feminine(U"epizod"),
  noun(U"liga ligy lize ligu ligou lize - - - - - -", Gender::FEMININE),
  noun(U"válka války válce válku válkou válce - - - - - -", Gender::FEMININE),
  noun(U"příčka příčky příčce příčku příčkou příčce - - - - - -", Gender::FEMININE),
  noun(U"republika republiky republice republiku republikou republice - - - - - -", Gender::FEMININE),
  noun(U"dávka dávky dávce dávku dávkou dávce - - - - - -", Gender::FEMININE),
  noun(U"část části části část částí části - - - - - -", Gender::FEMININE),
  noun(U"kategorie kategorie kategorii kategorii kategorií kategorii - - - - - -", Gender::FEMININE),
  noun(U"pozice pozice pozici pozici pozicí pozici - - - - - -", Gender::FEMININE),
  noun(U"divize divize divizi divizi divizí divizi - - - - - -", Gender::FEMININE),
  noun(U"verze verze verzi verzi verzí verzi - - - - - -", Gender::FEMININE),
  noun(U"série série sérii sérii sérií sérii - - - - - -", Gender::FEMININE),
  noun(U"fáze fáze fázi fázi fází fázi - - - - - -", Gender::FEMININE),
  noun(U"generace generace generaci generaci generací generaci - - - - - -", Gender::FEMININE),
  noun(U"ročník ročníku ročníku ročník ročníkem ročníku - - - - - -", Gender::MASCULINE),
  noun(U"den dne dni den dnem dni - - - - - -", Gender::MASCULINE),
  noun(U"týden týdne týdnu týden týdnem týdnu - - - - - -", Gender::MASCULINE),
  noun(U"rok roku roku rok rokem roce - - - - - -", Gender::MASCULINE),
  noun(U"zápas zápasu zápasu zápas zápasem zápase - - - - - -", Gender::MASCULINE),
  noun(U"stupeň stupně stupni stupeň stupněm stupni - - - - - -", Gender::MASCULINE),
  noun(U"díl dílu dílu díl dílem dílu - - - - - -", Gender::MASCULINE),
  noun(U"poločas poločasu poločasu poločas poločasem poločase - - - - - -", Gender::MASCULINE),
  noun(U"set setu setu set setem setu - - - - - -", Gender::MASCULINE),
  noun(U"měsíc měsíce měsíci měsíc měsícem měsíci - - - - - -", Gender::MASCULINE),
  noun(U"článek článku článku článek článkem článku - - - - - -", Gender::MASCULINE),
  noun(U"odstavec odstavce odstavci odstavec odstavcem odstavci - - - - - -", Gender::MASCULINE),
  noun(U"bod bodu bodu bod bodem bodu - - - - - -", Gender::MASCULINE),
  noun(U"závod závodu závodu závod závodem závodě - - - - - -", Gender::MASCULINE),
  noun(U"turnaj turnaje turnaji turnaj turnajem turnaji - - - - - -", Gender::MASCULINE),
  noun(U"pokus pokusu pokusu pokus pokusem pokusu - - - - - -", Gender::MASCULINE),
  noun(U"kolo kola kolu kolo kolem kole - - - - - -", Gender::NEUTER),
  noun(U"předkolo předkola předkolu předkolo předkolem předkole - - - - - -", Gender::NEUTER),
  noun(U"místo místa místu místo místem místě - - - - - -", Gender::NEUTER),
  noun(U"patro patra patru patro patrem patře - - - - - -", Gender::NEUTER),
  noun(U"století století století století stoletím století - - - - - -", Gender::NEUTER),
  noun(U"výročí výročí výročí výročí výročím výročí - - - - - -", Gender::NEUTER),
  noun(U"pololetí pololetí pololetí pololetí pololetím pololetí - - - - - -", Gender::NEUTER),
  noun(U"čtvrtletí čtvrtletí čtvrtletí čtvrtletí čtvrtletím čtvrtletí - - - - - -", Gender::NEUTER),
  noun(U"vydání vydání vydání vydání vydáním vydání - - - - - -", Gender::NEUTER),
  noun(U"utkání utkání utkání utkání utkáním utkání - - - - - -", Gender::NEUTER),
  noun(U"období období období období obdobím období - - - - - -", Gender::NEUTER),
  noun(U"zasedání zasedání zasedání zasedání zasedáním zasedání - - - - - -", Gender::NEUTER),
  noun(U"mistrovství mistrovství mistrovství mistrovství mistrovstvím mistrovství - - - - - -", Gender::NEUTER),
  noun(U"pokračování pokračování pokračování pokračování pokračováním pokračování - - - - - -", Gender::NEUTER)
};

// The forms of "léta" after a decade: 90. let devadesátých let, v 90. letech
inline const Noun kYears = noun(U"- - - - - - léta let letům léta lety letech", Gender::NEUTER);

// Nouns with no singular, which an ordinal agrees with in the plural: 54. narozenin (padesátých čtvrtých narozenin)
inline const std::vector<Noun> kPluralNouns = {
  noun(U"- - - - - - narozeniny narozenin narozeninám narozeniny narozeninami narozeninách", Gender::FEMININE)
};

// Days of the week between two listed dates: od soboty 8. do středy 12. června
inline const std::unordered_set<std::u32string> kWeekdays = {
  U"pondělí", U"úterý", U"středa", U"středy", U"středu", U"čtvrtek", U"čtvrtka", U"pátek", U"pátku", U"sobota",
  U"soboty", U"sobotu", U"neděle", U"neděli"
};

// Starts of words of odds and ratios, which make 2,5:1 a ratio (dvě celé pět ku jedné) rather than a score
inline const Keys kRatioWords = {U"kurz", U"šance", U"poměr"};

// Starts of nouns whose gender the number before them agrees with (1 and 2), beyond what their endings say
inline const std::vector<std::pair<std::u32string_view, Gender>> kNounStems = {
  {U"kilometr", Gender::MASCULINE}, {U"kilogram", Gender::MASCULINE}, {U"lid", Gender::MASCULINE},
  {U"korun", Gender::FEMININE},  {U"hodin", Gender::FEMININE},  {U"minut", Gender::FEMININE},
  {U"sekund", Gender::FEMININE}, {U"miliard", Gender::FEMININE}, {U"tun", Gender::FEMININE},
  {U"žen", Gender::FEMININE},    {U"osob", Gender::FEMININE},   {U"stran", Gender::FEMININE},
  {U"firm", Gender::FEMININE},   {U"země", Gender::FEMININE},   {U"škol", Gender::FEMININE},
  {U"dět", Gender::FEMININE},    {U"věc", Gender::FEMININE},    {U"noc", Gender::FEMININE},
  {U"medail", Gender::FEMININE}, {U"branky", Gender::FEMININE}, {U"brank", Gender::FEMININE},
  {U"třetin", Gender::FEMININE}, {U"čtvrtin", Gender::FEMININE}, {U"polovin", Gender::FEMININE},
  {U"sezon", Gender::FEMININE},  {U"sezón", Gender::FEMININE},  {U"etap", Gender::FEMININE},
  {U"lig", Gender::FEMININE},    {U"skupin", Gender::FEMININE}, {U"akci", Gender::FEMININE},
  {U"cen", Gender::FEMININE},    {U"výhr", Gender::FEMININE},   {U"prohr", Gender::FEMININE},
  {U"porážk", Gender::FEMININE}, {U"míle", Gender::FEMININE},   {U"libr", Gender::FEMININE},
  {U"proc", Gender::NEUTER},     {U"eur", Gender::NEUTER},      {U"míst", Gender::NEUTER},
  {U"kol", Gender::NEUTER},      {U"měst", Gender::NEUTER},     {U"aut", Gender::NEUTER},
  {U"vozid", Gender::NEUTER},    {U"letad", Gender::NEUTER},    {U"slov", Gender::NEUTER},
  {U"dítě", Gender::NEUTER},     {U"stolet", Gender::NEUTER},   {U"výročí", Gender::NEUTER},
  {U"utkání", Gender::NEUTER},   {U"kila", Gender::NEUTER},      {U"vejc", Gender::NEUTER},
  {U"tisíc", Gender::MASCULINE}, {U"milion", Gender::MASCULINE}, {U"měsíc", Gender::MASCULINE},
  {U"kilo", Gender::NEUTER}
};

// Nouns numbers count, generated from a table of their forms that two models wrote and agreed on (a third judged
// where they didn't): the noun after a number tells it its gender and case
inline const std::vector<Noun> kNouns = {
  noun(U"adresa adresy adrese adresu adresou adrese adresy adres adresám adresy adresami adresách", Gender::FEMININE),
  noun(U"asistence asistence asistenci asistenci asistencí asistenci asistence asistencí asistencím asistence asistencemi asistencích", Gender::FEMININE),
  noun(U"auto auta autu auto autem autě auta aut autům auta auty autech", Gender::NEUTER),
  noun(U"automobil automobilu automobilu automobil automobilem automobilu automobily automobilů automobilům automobily automobily automobilech", Gender::MASCULINE),
  noun(U"bilion bilionu bilionu bilion bilionem bilionu biliony bilionů bilionům biliony biliony bilionech", Gender::MASCULINE),
  noun(U"bit bitu bitu bit bitem bitu bity bitů bitům bity bity bitech", Gender::MASCULINE),
  noun(U"bod bodu bodu bod bodem bodu body bodů bodům body body bodech", Gender::MASCULINE),
  noun(U"branka branky brance branku brankou brance branky branek brankám branky brankami brankách", Gender::FEMININE),
  noun(U"budova budovy budově budovu budovou budově budovy budov budovám budovy budovami budovách", Gender::FEMININE),
  noun(U"byt bytu bytu byt bytem bytu byty bytů bytům byty byty bytech", Gender::MASCULINE),
  noun(U"cent centu centu cent centem centu centy centů centům centy centy centech", Gender::MASCULINE),
  noun(U"centimetr centimetru centimetru centimetr centimetrem centimetru centimetry centimetrů centimetrům centimetry centimetry centimetrech", Gender::MASCULINE),
  noun(U"cestující cestujícího cestujícímu cestujícího cestujícím cestujícím cestující cestujících cestujícím cestující cestujícími cestujících", Gender::MASCULINE, true),
  noun(U"civilista civilisty civilistovi civilistu civilistou civilistovi civilisté civilistů civilistům civilisty civilisty civilistech", Gender::MASCULINE, true),
  noun(U"den dne dni den dnem dni dny dní dnům dny dny dnech", Gender::MASCULINE),
  noun(U"divák diváka divákovi diváka divákem divákovi diváci diváků divákům diváky diváky divácích", Gender::MASCULINE, true),
  noun(U"dolar dolaru dolaru dolar dolarem dolaru dolary dolarů dolarům dolary dolary dolarech", Gender::MASCULINE),
  noun(U"domácnost domácnosti domácnosti domácnost domácností domácnosti domácnosti domácností domácnostem domácnosti domácnostmi domácnostech", Gender::FEMININE),
  noun(U"doskok doskoku doskoku doskok doskokem doskoku doskoky doskoků doskokům doskoky doskoky doskocích", Gender::MASCULINE),
  noun(U"dron dronu dronu dron dronem dronu drony dronů dronům drony drony dronech", Gender::MASCULINE),
  noun(U"druh druhu druhu druh druhem druhu druhy druhů druhům druhy druhy druzích", Gender::MASCULINE),
  noun(U"díl dílu dílu díl dílem dílu díly dílů dílům díly díly dílech", Gender::MASCULINE),
  noun(U"dílo díla dílu dílo dílem díle díla děl dílům díla díly dílech", Gender::NEUTER),
  noun(U"dítě dítěte dítěti dítě dítětem dítěti děti dětí dětem děti dětmi dětech", Gender::NEUTER),
  noun(U"dům domu domu dům domem domě domy domů domům domy domy domech", Gender::MASCULINE),
  noun(U"epizoda epizody epizodě epizodu epizodou epizodě epizody epizod epizodám epizody epizodami epizodách", Gender::FEMININE),
  noun(U"euro eura euru euro eurem euru eura eur eurům eura eury eurech", Gender::NEUTER),
  noun(U"europoslanec europoslance europoslanci europoslance europoslancem europoslanci europoslanci europoslanců europoslancům europoslance europoslanci europoslancích", Gender::MASCULINE, true),
  noun(U"fanoušek fanouška fanouškovi fanouška fanouškem fanouškovi fanoušci fanoušků fanouškům fanoušky fanoušky fanoušcích", Gender::MASCULINE, true),
  noun(U"film filmu filmu film filmem filmu filmy filmů filmům filmy filmy filmech", Gender::MASCULINE),
  noun(U"firma firmy firmě firmu firmou firmě firmy firem firmám firmy firmami firmách", Gender::FEMININE),
  noun(U"fotografie fotografie fotografii fotografii fotografií fotografii fotografie fotografií fotografiím fotografie fotografiemi fotografiích", Gender::FEMININE),
  noun(U"gram gramu gramu gram gramem gramu gramy gramů gramům gramy gramy gramech", Gender::MASCULINE),
  noun(U"gól gólu gólu gól gólem gólu góly gólů gólům góly góly gólech", Gender::MASCULINE),
  noun(U"haléř haléře haléři haléř haléřem haléři haléře haléřů haléřům haléře haléři haléřích", Gender::MASCULINE),
  noun(U"hasič hasiče hasičovi hasiče hasičem hasičovi hasiči hasičů hasičům hasiče hasiči hasičích", Gender::MASCULINE, true),
  noun(U"hektar hektaru hektaru hektar hektarem hektaru hektary hektarů hektarům hektary hektary hektarech", Gender::MASCULINE),
  noun(U"hlas hlasu hlasu hlas hlasem hlasu hlasy hlasů hlasům hlasy hlasy hlasech", Gender::MASCULINE),
  noun(U"hodina hodiny hodině hodinu hodinou hodině hodiny hodin hodinám hodiny hodinami hodinách", Gender::FEMININE),
  noun(U"host hosta hostu hosta hostem hostu hosté hostů hostům hosty hosty hostech", Gender::MASCULINE, true),
  noun(U"hráč hráče hráčovi hráče hráčem hráčovi hráči hráčů hráčům hráče hráči hráčích", Gender::MASCULINE, true),
  noun(U"jedinec jedince jedinci jedince jedincem jedinci jedinci jedinců jedincům jedince jedinci jedincích", Gender::MASCULINE, true),
  noun(U"jednotka jednotky jednotce jednotku jednotkou jednotce jednotky jednotek jednotkám jednotky jednotkami jednotkách", Gender::FEMININE),
  noun(U"jezdec jezdce jezdci jezdce jezdcem jezdci jezdci jezdců jezdcům jezdce jezdci jezdcích", Gender::MASCULINE, true),
  noun(U"kapela kapely kapele kapelu kapelou kapele kapely kapel kapelám kapely kapelami kapelách", Gender::FEMININE),
  noun(U"kilo kila kilu kilo kilem kilu kila kil kilům kila kily kilech", Gender::NEUTER),
  noun(U"kilogram kilogramu kilogramu kilogram kilogramem kilogramu kilogramy kilogramů kilogramům kilogramy kilogramy kilogramech", Gender::MASCULINE),
  noun(U"kilometr kilometru kilometru kilometr kilometrem kilometru kilometry kilometrů kilometrům kilometry kilometry kilometrech", Gender::MASCULINE),
  noun(U"kilowatt kilowattu kilowattu kilowatt kilowattem kilowattu kilowatty kilowattů kilowattům kilowatty kilowatty kilowattech", Gender::MASCULINE),
  noun(U"klient klienta klientovi klienta klientem klientovi klienti klientů klientům klienty klienty klientech", Gender::MASCULINE, true),
  noun(U"klub klubu klubu klub klubem klubu kluby klubů klubům kluby kluby klubech", Gender::MASCULINE),
  noun(U"kniha knihy knize knihu knihou knize knihy knih knihám knihy knihami knihách", Gender::FEMININE),
  noun(U"kolo kola kolu kolo kolem kole kola kol kolům kola koly kolech", Gender::NEUTER),
  noun(U"kopie kopie kopii kopii kopií kopii kopie kopií kopiím kopie kopiemi kopiích", Gender::FEMININE),
  noun(U"koruna koruny koruně korunu korunou koruně koruny korun korunám koruny korunami korunách", Gender::FEMININE),
  noun(U"kus kusu kusu kus kusem kusu kusy kusů kusům kusy kusy kusech", Gender::MASCULINE),
  noun(U"křeslo křesla křeslu křeslo křeslem křesle křesla křesel křeslům křesla křesly křeslech", Gender::NEUTER),
  noun(U"kůň koně koni koně koněm koni koně koní koním koně koňmi koních", Gender::MASCULINE, true),
  noun(U"let letu letu let letem letu lety letů letům lety lety letech", Gender::MASCULINE),
  noun(U"letadlo letadla letadlu letadlo letadlem letadle letadla letadel letadlům letadla letadly letadlech", Gender::NEUTER),
  noun(U"letoun letounu letounu letoun letounem letounu letouny letounů letounům letouny letouny letounech", Gender::MASCULINE),
  noun(U"libra libry libře libru librou libře libry liber librám libry librami librách", Gender::FEMININE),
  noun(U"litr litru litru litr litrem litru litry litrů litrům litry litry litrech", Gender::MASCULINE),
  noun(U"lokomotiva lokomotivy lokomotivě lokomotivu lokomotivou lokomotivě lokomotivy lokomotiv lokomotivám lokomotivy lokomotivami lokomotivách", Gender::FEMININE),
  noun(U"loď lodi lodi loď lodí lodi lodě lodí lodím lodě loděmi lodích", Gender::FEMININE),
  noun(U"lékař lékaře lékaři lékaře lékařem lékaři lékaři lékařů lékařům lékaře lékaři lékařích", Gender::MASCULINE, true),
  noun(U"lůžko lůžka lůžku lůžko lůžkem lůžku lůžka lůžek lůžkům lůžka lůžky lůžkách", Gender::NEUTER),
  noun(U"mandát mandátu mandátu mandát mandátem mandátu mandáty mandátů mandátům mandáty mandáty mandátech", Gender::MASCULINE),
  noun(U"megawatt megawattu megawattu megawatt megawattem megawattu megawatty megawattů megawattům megawatty megawatty megawattech", Gender::MASCULINE),
  noun(U"metr metru metru metr metrem metru metry metrů metrům metry metry metrech", Gender::MASCULINE),
  noun(U"migrant migranta migrantovi migranta migrantem migrantovi migranti migrantů migrantům migranty migranty migrantech", Gender::MASCULINE, true),
  noun(U"miliarda miliardy miliardě miliardu miliardou miliardě miliardy miliard miliardám miliardy miliardami miliardách", Gender::FEMININE),
  noun(U"milimetr milimetru milimetru milimetr milimetrem milimetru milimetry milimetrů milimetrům milimetry milimetry milimetrech", Gender::MASCULINE),
  noun(U"milion milionu milionu milion milionem milionu miliony milionů milionům miliony miliony milionech", Gender::MASCULINE),
  noun(U"minuta minuty minutě minutu minutou minutě minuty minut minutám minuty minutami minutách", Gender::FEMININE),
  noun(U"muž muže muži muže mužem muži muži mužů mužům muže muži mužích", Gender::MASCULINE, true),
  noun(U"míle míle míli míli mílí míli míle mil mílím míle mílemi mílích", Gender::FEMININE),
  noun(U"místo místa místu místo místem místě místa míst místům místa místy místech", Gender::NEUTER),
  noun(U"město města městu město městem městě města měst městům města městy městech", Gender::NEUTER),
  noun(U"měsíc měsíce měsíci měsíc měsícem měsíci měsíce měsíců měsícům měsíce měsíci měsících", Gender::MASCULINE),
  noun(U"nit nitu nitu nit nitem nitu nity nitů nitům nity nity nitech", Gender::MASCULINE),
  noun(U"náboj náboje náboji náboj nábojem náboji náboje nábojů nábojům náboje náboji nábojích", Gender::MASCULINE),
  noun(U"návštěvník návštěvníka návštěvníkovi návštěvníka návštěvníkem návštěvníkovi návštěvníci návštěvníků návštěvníkům návštěvníky návštěvníky návštěvnících", Gender::MASCULINE, true),
  noun(U"obec obce obci obec obcí obci obce obcí obcím obce obcemi obcích", Gender::FEMININE),
  noun(U"obyvatel obyvatele obyvateli obyvatele obyvatelem obyvateli obyvatelé obyvatel obyvatelům obyvatele obyvateli obyvatelích", Gender::MASCULINE, true),
  noun(U"občan občana občanovi občana občanem občanovi občané občanů občanům občany občany občanech", Gender::MASCULINE, true),
  noun(U"oběť oběti oběti oběť obětí oběti oběti obětí obětem oběti oběťmi obětech", Gender::FEMININE),
  noun(U"odběratel odběratele odběrateli odběratele odběratelem odběrateli odběratelé odběratelů odběratelům odběratele odběrateli odběratelích", Gender::MASCULINE, true),
  noun(U"osoba osoby osobě osobu osobou osobě osoby osob osobám osoby osobami osobách", Gender::FEMININE),
  noun(U"pacient pacienta pacientovi pacienta pacientem pacientovi pacienti pacientů pacientům pacienty pacienty pacientech", Gender::MASCULINE, true),
  noun(U"palec palce palci palec palcem palci palce palců palcům palce palci palcích", Gender::MASCULINE),
  noun(U"pasažér pasažéra pasažérovi pasažéra pasažérem pasažérovi pasažéři pasažérů pasažérům pasažéry pasažéry pasažérech", Gender::MASCULINE, true),
  noun(U"podpis podpisu podpisu podpis podpisem podpisu podpisy podpisů podpisům podpisy podpisy podpisech", Gender::MASCULINE),
  noun(U"pokus pokusu pokusu pokus pokusem pokusu pokusy pokusů pokusům pokusy pokusy pokusech", Gender::MASCULINE),
  noun(U"policista policisty policistovi policistu policistou policistovi policisté policistů policistům policisty policisty policistech", Gender::MASCULINE, true),
  noun(U"poslanec poslance poslanci poslance poslancem poslanci poslanci poslanců poslancům poslance poslanci poslancích", Gender::MASCULINE, true),
  noun(U"pracovník pracovníka pracovníkovi pracovníka pracovníkem pracovníkovi pracovníci pracovníků pracovníkům pracovníky pracovníky pracovnících", Gender::MASCULINE, true),
  noun(U"procento procenta procentu procento procentem procentu procenta procent procentům procenta procenty procentech", Gender::NEUTER),
  noun(U"projekt projektu projektu projekt projektem projektu projekty projektů projektům projekty projekty projektech", Gender::MASCULINE),
  noun(U"promile promile promile promile promile promile promile promile promile promile promile promile", Gender::NEUTER),
  noun(U"pár páru páru pár párem páru páry párů párům páry páry párech", Gender::MASCULINE),
  noun(U"píseň písně písni píseň písní písni písně písní písním písně písněmi písních", Gender::FEMININE),
  noun(U"případ případu případu případ případem případu případy případů případům případy případy případech", Gender::MASCULINE),
  noun(U"příslušník příslušníka příslušníkovi příslušníka příslušníkem příslušníkovi příslušníci příslušníků příslušníkům příslušníky příslušníky příslušnících", Gender::MASCULINE, true),
  noun(U"raketa rakety raketě raketu raketou raketě rakety raket raketám rakety raketami raketách", Gender::FEMININE),
  noun(U"respondent respondenta respondentovi respondenta respondentem respondentovi respondenti respondentů respondentům respondenty respondenty respondentech", Gender::MASCULINE, true),
  noun(U"rodina rodiny rodině rodinu rodinou rodině rodiny rodin rodinám rodiny rodinami rodinách", Gender::FEMININE),
  noun(U"rok roku roku rok rokem roce roky let letům roky lety letech", Gender::MASCULINE),
  noun(U"rubl rublu rublu rubl rublem rublu rubly rublů rublům rubly rubly rublech", Gender::MASCULINE),
  noun(U"sekunda sekundy sekundě sekundu sekundou sekundě sekundy sekund sekundám sekundy sekundami sekundách", Gender::FEMININE),
  noun(U"setina setiny setině setinu setinou setině setiny setin setinám setiny setinami setinách", Gender::FEMININE),
  noun(U"seč seče seči seč sečí seči seče sečí sečím seče sečemi sečích", Gender::FEMININE),
  noun(U"skupina skupiny skupině skupinu skupinou skupině skupiny skupin skupinám skupiny skupinami skupinách", Gender::FEMININE),
  noun(U"snímek snímku snímku snímek snímkem snímku snímky snímků snímkům snímky snímky snímcích", Gender::MASCULINE),
  noun(U"společnost společnosti společnosti společnost společností společnosti společnosti společností společnostem společnosti společnostmi společnostech", Gender::FEMININE),
  noun(U"sport sportu sportu sport sportem sportu sporty sportů sportům sporty sporty sportech", Gender::MASCULINE),
  noun(U"sportovec sportovce sportovci sportovce sportovcem sportovci sportovci sportovců sportovcům sportovce sportovci sportovcích", Gender::MASCULINE, true),
  noun(U"stanice stanice stanici stanici stanicí stanici stanice stanic stanicím stanice stanicemi stanicích", Gender::FEMININE),
  noun(U"start startu startu start startem startu starty startů startům starty starty startech", Gender::MASCULINE),
  noun(U"stopa stopy stopě stopu stopou stopě stopy stop stopám stopy stopami stopách", Gender::FEMININE),
  noun(U"strana strany straně stranu stranou straně strany stran stranám strany stranami stranách", Gender::FEMININE),
  noun(U"stroj stroje stroji stroj strojem stroji stroje strojů strojům stroje stroji strojích", Gender::MASCULINE),
  noun(U"student studenta studentovi studenta studentem studentovi studenti studentů studentům studenty studenty studentech", Gender::MASCULINE, true),
  noun(U"stupeň stupně stupni stupeň stupněm stupni stupně stupňů stupňům stupně stupni stupních", Gender::MASCULINE),
  noun(U"stát státu státu stát státem státu státy států státům státy státy státech", Gender::MASCULINE),
  noun(U"střela střely střele střelu střelou střele střely střel střelám střely střelami střelách", Gender::FEMININE),
  noun(U"svazek svazku svazku svazek svazkem svazku svazky svazků svazkům svazky svazky svazcích", Gender::MASCULINE),
  noun(U"tank tanku tanku tank tankem tanku tanky tanků tankům tanky tanky tancích", Gender::MASCULINE),
  noun(U"test testu testu test testem testu testy testů testům testy testy testech", Gender::MASCULINE),
  noun(U"tisíc tisíce tisíci tisíc tisícem tisíci tisíce tisíců tisícům tisíce tisíci tisících", Gender::MASCULINE),
  noun(U"titul titulu titulu titul titulem titulu tituly titulů titulům tituly tituly titulech", Gender::MASCULINE),
  noun(U"tuna tuny tuně tunu tunou tuně tuny tun tunám tuny tunami tunách", Gender::FEMININE),
  noun(U"týden týdne týdnu týden týdnem týdnu týdny týdnů týdnům týdny týdny týdnech", Gender::MASCULINE),
  noun(U"tým týmu týmu tým týmem týmu týmy týmů týmům týmy týmy týmech", Gender::MASCULINE),
  noun(U"tělo těla tělu tělo tělem těle těla těl tělům těla těly tělech", Gender::NEUTER),
  noun(U"událost události události událost událostí události události událostí událostem události událostmi událostech", Gender::FEMININE),
  noun(U"uprchlík uprchlíka uprchlíkovi uprchlíka uprchlíkem uprchlíkovi uprchlíci uprchlíků uprchlíkům uprchlíky uprchlíky uprchlících", Gender::MASCULINE, true),
  noun(U"utkání utkání utkání utkání utkáním utkání utkání utkání utkáním utkání utkáními utkáních", Gender::NEUTER),
  noun(U"uzel uzlu uzlu uzel uzlem uzlu uzly uzlů uzlům uzly uzly uzlech", Gender::MASCULINE),
  noun(U"vesnice vesnice vesnici vesnici vesnicí vesnici vesnice vesnic vesnicím vesnice vesnicemi vesnicích", Gender::FEMININE),
  noun(U"voják vojáka vojákovi vojáka vojákem vojákovi vojáci vojáků vojákům vojáky vojáky vojácích", Gender::MASCULINE, true),
  noun(U"volitel volitele voliteli volitele volitelem voliteli volitelé volitelů volitelům volitele voliteli volitelích", Gender::MASCULINE, true),
  noun(U"volič voliče voliči voliče voličem voliči voliči voličů voličům voliče voliči voličích", Gender::MASCULINE, true),
  noun(U"vozidlo vozidla vozidlu vozidlo vozidlem vozidle vozidla vozidel vozidlům vozidla vozidly vozidlech", Gender::NEUTER),
  noun(U"vteřina vteřiny vteřině vteřinu vteřinou vteřině vteřiny vteřin vteřinám vteřiny vteřinami vteřinách", Gender::FEMININE),
  noun(U"vzorek vzorku vzorku vzorek vzorkem vzorku vzorky vzorků vzorkům vzorky vzorky vzorcích", Gender::MASCULINE),
  noun(U"vítězství vítězství vítězství vítězství vítězstvím vítězství vítězství vítězství vítězstvím vítězství vítězstvími vítězstvích", Gender::NEUTER),
  noun(U"výhra výhry výhře výhru výhrou výhře výhry výher výhrám výhry výhrami výhrách", Gender::FEMININE),
  noun(U"výjezd výjezdu výjezdu výjezd výjezdem výjezdu výjezdy výjezdů výjezdům výjezdy výjezdy výjezdech", Gender::MASCULINE),
  noun(U"vězeň vězně vězni vězně vězněm vězni vězni vězňů vězňům vězně vězni vězních", Gender::MASCULINE, true),
  noun(U"vůz vozu vozu vůz vozem vozu vozy vozů vozům vozy vozy vozech", Gender::MASCULINE),
  noun(U"yard yardu yardu yard yardem yardu yardy yardů yardům yardy yardy yardech", Gender::MASCULINE),
  noun(U"zaměstnanec zaměstnance zaměstnanci zaměstnance zaměstnancem zaměstnanci zaměstnanci zaměstnanců zaměstnancům zaměstnance zaměstnanci zaměstnancích", Gender::MASCULINE, true),
  noun(U"zastupitel zastupitele zastupiteli zastupitele zastupitelem zastupiteli zastupitelé zastupitelů zastupitelům zastupitele zastupiteli zastupitelích", Gender::MASCULINE, true),
  noun(U"země země zemi zemi zemí zemi země zemí zemím země zeměmi zemích", Gender::FEMININE),
  noun(U"zlotý zlotého zlotému zlotý zlotým zlotém zloté zlotých zlotým zloté zlotými zlotých", Gender::MASCULINE),
  noun(U"znak znaku znaku znak znakem znaku znaky znaků znakům znaky znaky znacích", Gender::MASCULINE),
  noun(U"zvíře zvířete zvířeti zvíře zvířetem zvířeti zvířata zvířat zvířatům zvířata zvířaty zvířatech", Gender::NEUTER),
  noun(U"zákon zákona zákonu zákon zákonem zákonu zákony zákonů zákonům zákony zákony zákonech", Gender::MASCULINE),
  noun(U"zákrok zákroku zákroku zákrok zákrokem zákroku zákroky zákroků zákrokům zákroky zákroky zákrocích", Gender::MASCULINE),
  noun(U"zápas zápasu zápasu zápas zápasem zápasu zápasy zápasů zápasům zápasy zápasy zápasech", Gender::MASCULINE),
  noun(U"zásah zásahu zásahu zásah zásahem zásahu zásahy zásahů zásahům zásahy zásahy zásazích", Gender::MASCULINE),
  noun(U"závod závodu závodu závod závodem závodě závody závodů závodům závody závody závodech", Gender::MASCULINE),
  noun(U"závodník závodníka závodníkovi závodníka závodníkem závodníkovi závodníci závodníků závodníkům závodníky závodníky závodnících", Gender::MASCULINE, true),
  noun(U"úmrtí úmrtí úmrtí úmrtí úmrtím úmrtí úmrtí úmrtí úmrtím úmrtí úmrtími úmrtích", Gender::NEUTER),
  noun(U"účastník účastníka účastníkovi účastníka účastníkem účastníkovi účastníci účastníků účastníkům účastníky účastníky účastnících", Gender::MASCULINE, true),
  noun(U"člen člena členovi člena členem členovi členové členů členům členy členy členech", Gender::MASCULINE, true),
  noun(U"člověk člověka člověku člověka člověkem člověku lidé lidí lidem lidi lidmi lidech", Gender::MASCULINE, true),
  noun(U"článek článku článku článek článkem článku články článků článkům články články článcích", Gender::MASCULINE),
  noun(U"číslo čísla číslu číslo číslem čísle čísla čísel číslům čísla čísly číslech", Gender::NEUTER),
  noun(U"škola školy škole školu školou škole školy škol školám školy školami školách", Gender::FEMININE),
  noun(U"žena ženy ženě ženu ženou ženě ženy žen ženám ženy ženami ženách", Gender::FEMININE),
  noun(U"život života životu život životem životě životy životů životům životy životy životech", Gender::MASCULINE),
  noun(U"žádost žádosti žádosti žádost žádostí žádosti žádosti žádostí žádostem žádosti žádostmi žádostech", Gender::FEMININE),
  noun(U"žák žáka žákovi žáka žákem žákovi žáci žáků žákům žáky žáky žácích", Gender::MASCULINE, true),
  // nouns from cs.jsonl: begin
  noun(U"album alba albu album albem albu alba alb albům alba alby albech", Gender::NEUTER),
  noun(U"bar baru baru bar barem baru bary barů barům bary bary barech", Gender::MASCULINE),
  noun(U"barva barvy barvě barvu barvou barvě barvy barev barvám barvy barvami barvách", Gender::FEMININE),
  noun(U"chlapec chlapce chlapci chlapce chlapcem chlapci chlapci chlapců chlapcům chlapce chlapci chlapcích", Gender::MASCULINE, true),
  noun(U"dveře dveří dveřím dveře dveřmi dveřích dveře dveří dveřím dveře dveřmi dveřích", Gender::FEMININE),
  noun(U"délka délky délce délku délkou délce délky délek délkám délky délkami délkách", Gender::FEMININE),
  noun(U"dívka dívky dívce dívku dívkou dívce dívky dívek dívkám dívky dívkami dívkách", Gender::FEMININE),
  noun(U"incident incidentu incidentu incident incidentem incidentu incidenty incidentů incidentům incidenty incidenty incidentech", Gender::MASCULINE),
  noun(U"kombinace kombinace kombinaci kombinaci kombinací kombinaci kombinace kombinací kombinacím kombinace kombinacemi kombinacích", Gender::FEMININE),
  noun(U"král krále králi krále králem králi králové králů králům krále králi králích", Gender::MASCULINE, true),
  noun(U"linka linky lince linku linkou lince linky linek linkám linky linkami linkách", Gender::FEMININE),
  noun(U"mluvčí mluvčího mluvčímu mluvčího mluvčím mluvčím mluvčí mluvčích mluvčím mluvčí mluvčími mluvčích", Gender::MASCULINE, true),
  noun(U"množství množství množství množství množstvím množství množství množství množstvím množství množstvími množstvích", Gender::NEUTER),
  noun(U"model modelu modelu model modelem modelu modely modelů modelům modely modely modelech", Gender::MASCULINE),
  noun(U"motor motoru motoru motor motorem motoru motory motorů motorům motory motory motorech", Gender::MASCULINE),
  noun(U"neděle neděle neděli neděli nedělí neděli neděle nedělí nedělím neděle nedělemi nedělích", Gender::FEMININE),
  noun(U"návrh návrhu návrhu návrh návrhem návrhu návrhy návrhů návrhům návrhy návrhy návrzích", Gender::MASCULINE),
  noun(U"obránce obránce obránci obránce obráncem obránci obránci obránců obráncům obránce obránci obráncích", Gender::MASCULINE, true),
  noun(U"obyvatelstvo obyvatelstva obyvatelstvu obyvatelstvo obyvatelstvem obyvatelstvu obyvatelstva obyvatelstev obyvatelstvům obyvatelstva obyvatelstvy obyvatelstvech", Gender::NEUTER),
  noun(U"pozemek pozemku pozemku pozemek pozemkem pozemku pozemky pozemků pozemkům pozemky pozemky pozemcích", Gender::MASCULINE),
  noun(U"prodloužení prodloužení prodloužení prodloužení prodloužením prodloužení prodloužení prodloužení prodloužením prodloužení prodlouženími prodlouženích", Gender::NEUTER),
  noun(U"průměr průměru průměru průměr průměrem průměru průměry průměrů průměrům průměry průměry průměrech", Gender::MASCULINE),
  noun(U"příčka příčky příčce příčku příčkou příčce příčky příček příčkám příčky příčkami příčkách", Gender::FEMININE),
  noun(U"ráže ráže ráži ráži ráží ráži ráže ráží rážím ráže rážemi rážích", Gender::FEMININE),
  noun(U"sdružení sdružení sdružení sdružení sdružením sdružení sdružení sdružení sdružením sdružení sdruženími sdruženích", Gender::NEUTER),
  noun(U"senátor senátora senátorovi senátora senátorem senátorovi senátoři senátorů senátorům senátory senátory senátorech", Gender::MASCULINE, true),
  noun(U"sestra sestry sestře sestru sestrou sestře sestry sester sestrám sestry sestrami sestrách", Gender::FEMININE),
  noun(U"syn syna synovi syna synem synovi synové synů synům syny syny synech", Gender::MASCULINE, true),
  noun(U"sezona sezony sezoně sezonu sezonou sezoně sezony sezon sezonám sezony sezonami sezonách", Gender::FEMININE),
  noun(U"slunce slunce slunci slunce sluncem slunci slunce sluncí sluncím slunce slunci sluncích", Gender::NEUTER),
  noun(U"stránka stránky stránce stránku stránkou stránce stránky stránek stránkám stránky stránkami stránkách", Gender::FEMININE),
  noun(U"světlo světla světlu světlo světlem světle světla světel světlům světla světly světlech", Gender::NEUTER),
  noun(U"série série sérii sérii sérií sérii série sérií sériím série sériemi sériích", Gender::FEMININE),
  noun(U"tajemství tajemství tajemství tajemství tajemstvím tajemství tajemství tajemství tajemstvím tajemství tajemstvími tajemstvích", Gender::NEUTER),
  noun(U"vejce vejce vejci vejce vejcem vejci vejce vajec vejcím vejce vejci vejcích", Gender::NEUTER),
  noun(U"vydání vydání vydání vydání vydáním vydání vydání vydání vydáním vydání vydáními vydáních", Gender::NEUTER),
  noun(U"zpráva zprávy zprávě zprávu zprávou zprávě zprávy zpráv zprávám zprávy zprávami zprávách", Gender::FEMININE),
  noun(U"území území území území územím území území území územím území územími územích", Gender::NEUTER),
  noun(U"šance šance šanci šanci šancí šanci šance šancí šancím šance šancemi šancích", Gender::FEMININE),
  // nouns from cs.jsonl: end
};

// The nouns of kNouns by each of their forms: hráče -> hráč
inline const std::unordered_map<std::u32string, std::vector<const Noun*>> kNounsByForm = [] {
  std::unordered_map<std::u32string, std::vector<const Noun*>> result;
  for (const Noun& noun : kNouns) {
    for (const auto* forms : {&noun.singular, &noun.plural}) {
      for (const std::u32string& form : *forms) {
        if (auto& nouns = result[form]; std::ranges::find(nouns, &noun) == nouns.end()) {
          nouns.push_back(&noun);
        }
      }
    }
  }
  return result;
}();

// Words between a preposition and the number it governs: do téměř 2000, o zhruba 5
inline const std::unordered_set<std::u32string> kParticles = {
  U"téměř", U"zhruba", U"asi", U"přibližně", U"cirka", U"skoro", U"takřka", U"nejméně", U"nejvíce", U"minimálně",
  U"maximálně", U"alespoň", U"aspoň", U"celkem", U"pouze", U"jen", U"jenom", U"ještě", U"už", U"již", U"minus",
  U"plus", U"+", U"pouhých", U"necelých", U"dalších", U"více", U"méně", U"než", U"jak"
};

// Endings of adjectives in an oblique case, which agree with the number after them: posledních 60 let, z celkových 500
inline constexpr std::array<std::u32string_view, 11> kAdjectiveEndings = {
  U"ých", U"ích", U"ými", U"ími", U"ého", U"ího", U"ému", U"ímu", U"ém", U"ým", U"ím"
};

// Endings of adjectives between a number and its noun: 1 bitevní loď, 201 ligových utkáních
inline constexpr std::array<std::u32string_view, 16> kNounAdjectiveEndings = {
  U"ý", U"á", U"é", U"í", U"ou", U"ých", U"ích", U"ými", U"ími", U"ého", U"ího", U"ému", U"ímu", U"ém", U"ým", U"ím"
};

// The prepositions after which a dash apart from a number is its minus sign: až –8 °C, na –20 °C
inline const std::unordered_set<std::u32string> kSignPrepositions = {U"až", U"na", U"do", U"od", U"k", U"ke", U"pod", U"při"};

// Words joining a number to an earlier one, which shares its case: mezi 13 a 9 °C, od 5 do 10
inline const std::unordered_set<std::u32string> kCoordinators = {U"a", U"až", U"nebo", U"či", U"i", U"-", U"–"};

// Prepositions by the case they give a number. v, na, o, po and za take two (see the readings).
inline const std::unordered_map<std::u32string, Case> kPrepositionCases = {
  {U"do", Case::GENITIVE},       {U"od", Case::GENITIVE},       {U"ode", Case::GENITIVE},
  {U"z", Case::GENITIVE},        {U"ze", Case::GENITIVE},       {U"věku", Case::GENITIVE},       {U"u", Case::GENITIVE},
  {U"bez", Case::GENITIVE},      {U"během", Case::GENITIVE},    {U"kolem", Case::GENITIVE},
  {U"okolo", Case::GENITIVE},    {U"podle", Case::GENITIVE},    {U"dle", Case::GENITIVE},
  {U"kromě", Case::GENITIVE},    {U"vedle", Case::GENITIVE},    {U"včetně", Case::GENITIVE},
  {U"místo", Case::GENITIVE},    {U"ohledně", Case::GENITIVE},  {U"pomocí", Case::GENITIVE},
  {U"nad", Case::ACCUSATIVE},    {U"pod", Case::ACCUSATIVE},    {U"oproti", Case::DATIVE},
  {U"naproti", Case::DATIVE},    {U"napříč", Case::GENITIVE},   {U"výši", Case::GENITIVE},
  {U"výše", Case::GENITIVE},     {U"rozmezí", Case::GENITIVE},
  // Verbs which govern the number after them: týká se 39 skutků
  {U"týká", Case::GENITIVE},     {U"týkají", Case::GENITIVE},   {U"týkal", Case::GENITIVE},
  {U"týkala", Case::GENITIVE},   {U"týkat", Case::GENITIVE},
  // Nouns of a measure which govern the number after them: při teplotě 70 °C, o šířce 1/10
  {U"teplotě", Case::GENITIVE},  {U"šířce", Case::GENITIVE},   {U"vzdálenosti", Case::GENITIVE},
  {U"hloubkách", Case::GENITIVE}, {U"schodkem", Case::GENITIVE},
  // autor 24 bodů; odpovídá 30° (třiceti stupňům)
  {U"autor", Case::GENITIVE},    {U"autorem", Case::GENITIVE},  {U"odpovídá", Case::DATIVE},
  {U"odpovídají", Case::DATIVE},
  {U"k", Case::DATIVE},          {U"ke", Case::DATIVE},         {U"ku", Case::DATIVE},
  {U"díky", Case::DATIVE},       {U"kvůli", Case::DATIVE},      {U"proti", Case::DATIVE},
  {U"vůči", Case::DATIVE},       {U"pro", Case::ACCUSATIVE},    {U"přes", Case::ACCUSATIVE},
  {U"skrz", Case::ACCUSATIVE},   {U"mimo", Case::ACCUSATIVE},   {U"za", Case::ACCUSATIVE},
  {U"s", Case::INSTRUMENTAL},    {U"se", Case::INSTRUMENTAL},   {U"před", Case::INSTRUMENTAL},
  {U"mezi", Case::INSTRUMENTAL}, {U"při", Case::LOCATIVE},      {U"po", Case::LOCATIVE},
  {U"v", Case::LOCATIVE},        {U"ve", Case::LOCATIVE},       {U"na", Case::LOCATIVE},
  {U"o", Case::LOCATIVE}
};

// Prepositions which take the accusative as well as the locative: v pět hodin, na dva roky, o tři body
inline const std::unordered_set<std::u32string> kAccusativePrepositions = {U"v", U"ve", U"na", U"o", U"za"};

// Words for a year before its number, which stays in the nominative: v roce 2014, z roku 1965, v letech 1921–1922
inline const std::unordered_set<std::u32string> kYearWords = {U"roce", U"roku", U"rok", U"rokem", U"léta", U"letech", U"lety"};

// Nouns a number counts, which make a year-like number after a preposition a count: do 2000 korun
inline const std::unordered_set<std::u32string> kCountNouns = {
  U"korun", U"lidí", U"obyvatel", U"osob", U"let", U"eur", U"hodin", U"minut", U"dní", U"žen", U"dětí", U"míst",
  U"aut", U"vozidel", U"tun", U"kusů", U"stran", U"firem", U"slov", U"hlasů", U"procent", U"metrů", U"kilometrů"
};

// Endings of nouns a number counts in an oblique plural, which make a year-like number a count: na 1500 kilometrech
inline constexpr std::array<std::u32string_view, 8> kCountEndings = {
  U"ů", U"ech", U"ích", U"ách", U"ům", U"ám", U"ami", U"emi"
};

// Instrumental plurals of the nouns numbers count most, which the number agrees with: vede 60 procenty
inline const std::unordered_set<std::u32string> kInstrumentals = {U"procenty", U"lety", U"eury"};

// Singular forms of hodina after a number, which make it an hour (kolem 7 hodiny: sedmé hodiny), with their case
inline const std::unordered_map<std::u32string, Case> kHourNouns = {
  {U"hodiny", Case::GENITIVE}, {U"hodině", Case::LOCATIVE}, {U"hodinu", Case::ACCUSATIVE},
  {U"hodinou", Case::INSTRUMENTAL}
};

// Words after a number which are no noun it counts: 1 + 1 porci (jedna plus jedna)
inline const std::unordered_set<std::u32string> kNotNouns = {U"plus", U"minus", U"krát"};

// Words before a clock time written with a dot and no "hod.": ve 14.30
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"v", U"ve", U"od", U"do", U"kolem", U"okolo", U"po", U"před", U"mezi", U"zhruba", U"asi", U"přibližně", U"až"
};

// Starts of words of sport, which make a pair of small numbers a score: vyhráli 3-1, prohrála 2:5 (but not "set" alone,
// which is also the hundreds of a number read already: devět set)
inline const Keys kSportWords = {
  U"zápas", U"utkání", U"výhr", U"vyhr", U"prohr", U"porazil", U"remíz", U"gól", U"branek", U"branka", U"brank",
  U"skór", U"liga", U"lize", U"ligy", U"fotbal", U"hokej", U"sezon", U"tým", U"střel", U"poločas", U"třetin",
  U"setu", U"sety", U"setů", U"setbol", U"turnaj", U"finále", U"semifinále", U"play-off", U"extralig", U"vítěz",
  U"skóre", U"nastavení", U"penalt", U"šach"
};

// Regnal names in the order of Case, with their gender: Karel IV., Karla IV. (Karel Čtvrtý, Karla Čtvrtého)
inline const std::vector<std::pair<std::u32string_view, Gender>> kRegnalNames = {
  {U"karel karla karlovi karla karlem karlovi", Gender::MASCULINE},
  {U"jan jana janovi jana janem janovi", Gender::MASCULINE},
  {U"pavel pavla pavlovi pavla pavlem pavlovi", Gender::MASCULINE},
  {U"václav václava václavovi václava václavem václavovi", Gender::MASCULINE},
  {U"jiří jiřího jiřímu jiřího jiřím jiřím", Gender::MASCULINE},
  {U"ludvík ludvíka ludvíkovi ludvíka ludvíkem ludvíkovi", Gender::MASCULINE},
  {U"jindřich jindřicha jindřichovi jindřicha jindřichem jindřichovi", Gender::MASCULINE},
  {U"rudolf rudolfa rudolfovi rudolfa rudolfem rudolfovi", Gender::MASCULINE},
  {U"ferdinand ferdinanda ferdinandovi ferdinanda ferdinandem ferdinandovi", Gender::MASCULINE},
  {U"josef josefa josefovi josefa josefem josefovi", Gender::MASCULINE},
  {U"leopold leopolda leopoldovi leopolda leopoldem leopoldovi", Gender::MASCULINE},
  {U"vladislav vladislava vladislavovi vladislava vladislavem vladislavovi", Gender::MASCULINE},
  {U"boleslav boleslava boleslavovi boleslava boleslavem boleslavovi", Gender::MASCULINE},
  {U"otakar otakara otakarovi otakara otakarem otakarovi", Gender::MASCULINE},
  {U"přemysl přemysla přemyslovi přemysla přemyslem přemyslovi", Gender::MASCULINE},
  {U"benedikt benedikta benediktovi benedikta benediktem benediktovi", Gender::MASCULINE},
  {U"pius pia piovi pia piem piovi", Gender::MASCULINE},
  {U"lev lva lvovi lva lvem lvovi", Gender::MASCULINE},
  {U"eduard eduarda eduardovi eduarda eduardem eduardovi", Gender::MASCULINE},
  {U"richard richarda richardovi richarda richardem richardovi", Gender::MASCULINE},
  {U"jakub jakuba jakubovi jakuba jakubem jakubovi", Gender::MASCULINE},
  {U"vilém viléma vilémovi viléma vilémem vilémovi", Gender::MASCULINE},
  {U"fridrich fridricha fridrichovi fridricha fridrichem fridrichovi", Gender::MASCULINE},
  {U"filip filipa filipovi filipa filipem filipovi", Gender::MASCULINE},
  {U"mikuláš mikuláše mikulášovi mikuláše mikulášem mikulášovi", Gender::MASCULINE},
  {U"petr petra petrovi petra petrem petrovi", Gender::MASCULINE},
  {U"kazimír kazimíra kazimírovi kazimíra kazimírem kazimírovi", Gender::MASCULINE},
  {U"alfons alfonse alfonsovi alfonse alfonsem alfonsovi", Gender::MASCULINE},
  {U"klement klementa klementovi klementa klementem klementovi", Gender::MASCULINE},
  {U"alexandr alexandra alexandrovi alexandra alexandrem alexandrovi", Gender::MASCULINE},
  {U"amenhotep amenhotepa amenhotepovi amenhotepa amenhotepem amenhotepovi", Gender::MASCULINE},
  {U"béla bély bélovi bélu bélou bélovi", Gender::MASCULINE},
  {U"alžběta alžběty alžbětě alžbětu alžbětou alžbětě", Gender::FEMININE},
  {U"marie marie marii marii marií marii", Gender::FEMININE},
  {U"kateřina kateřiny kateřině kateřinu kateřinou kateřině", Gender::FEMININE}
};

// Forms of first names common today, after which one letter with a dot is an initial: Jan V., Petra X.
inline const std::unordered_set<std::u32string> kCommonNames = {
  U"jan", U"jana", U"janovi", U"janem", U"petr", U"petra", U"petrovi", U"petrem", U"pavel", U"pavla", U"pavlovi",
  U"pavlem", U"jiří", U"jiřího", U"jiřímu", U"jiřím", U"josef", U"josefa", U"josefovi", U"josefem", U"jakub",
  U"jakuba", U"jakubovi", U"jakubem", U"filip", U"filipa", U"filipovi", U"filipem", U"václav", U"václava",
  U"václavovi", U"václavem", U"marie", U"marii", U"marií", U"kateřina", U"kateřiny", U"kateřině", U"kateřinu",
  U"kateřinou", U"mikuláš", U"mikuláše", U"mikulášovi", U"mikulášem"
};

// kapitola IV: a noun numbered by a Roman numeral after it, read as a cardinal
inline const std::unordered_set<std::u32string> kRomanBefore = {
  U"kapitola", U"kapitoly", U"díl", U"dílu", U"část", U"části", U"ročník", U"třída", U"třídy", U"etapa", U"fáze"
};

// odstavec 1 (odst. 1): a noun a number after it labels, read as a cardinal in the nominative, odstavec jedna
inline const std::unordered_set<std::u32string> kLabelNouns = {U"odstavec", U"odstavce", U"odstavci", U"odstavcem"};

// --- Notation: how numbers are written ---

// Nouns an amount with a half reads "a půl" before, by their genitive singular: osm a půl roku, jednu a půl koruny,
// dva a půl stupně, půl libry (but jedna celá pět procenta, dvě celé pět centimetru)
inline const std::unordered_map<std::u32string, Gender> kHalves = {
  {U"roku", Gender::MASCULINE}, {U"koruny", Gender::FEMININE}, {U"libry", Gender::FEMININE},
  {U"stupně", Gender::MASCULINE}, {U"kilometru", Gender::MASCULINE}, {U"kilogramu", Gender::MASCULINE}
};

// What an amount is counted by after a slash: 50 Kč/kg padesát korun za kilogram
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"h", U"za hodinu"}, {U"hod.", U"za hodinu"}, {U"kg", U"za kilogram"}, {U"ks", U"za kus"}, {U"l", U"za litr"},
  {U"m²", U"za metr čtvereční"}, {U"m2", U"za metr čtvereční"}, {U"m³", U"na metr krychlový"},
  {U"m3", U"na metr krychlový"}, {U"km²", U"na kilometr čtvereční"}, {U"km2", U"na kilometr čtvereční"},
  {U"os.", U"za osobu"}, {U"měs.", U"měsíčně"},
  {U"rok", U"ročně"}, {U"den", U"za den"}, {U"km", U"za kilometr"}, {U"kWh", U"za kilowatthodinu"},
  {U"MWh", U"za megawatthodinu"}, {U"EUR", U"za euro"}, {U"€", U"za euro"}, {U"USD", U"za dolar"}
};

inline const Notation kNotation = {
  .group_separators = U" \u00a0\u202f.'’", .decimal_separators = U",.", .time_separators = U":.",
  .time_suffixes = {U"hod.", U"hod"}, .currencies = keys_of(kCurrencies), .scales = keys_of(kScales),
  .units = keys_of(kUnits), .fractions = true, .per = kPer, .whole_seconds = false,
  .code_cues = {U"číslo", U"čísla", U"čísle", U"číslem", U"číslu", U"id"},
  .duration_cues = {U"trv"},
  .minute_words = {U"minut", U"minuty", U"minutách", U"min"},
  .versions = {U"verze", U"verzi", U"verzí"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"tečka", .dot = U"tečka", .range = U" až ", .by = U"krát", .score = U" ", .minus = U"minus",
  .plus = U"plus", .fraction = U" a ", .half = U" a půl", .rating = U"z",
  .between = {{U"mezi", U" a "}}
};

// 28.10.2024, 28. 10. 2024, 1. 5.: the year may be left out after a closing dot
inline const DateFormat kDateFormat = {
  .separators = U".", .boundaries = U".,", .year_required = false, .closing_separator = true, .spaced = true
};

// 777 123 456 after a word of kPhoneWords
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{3, 3}, {3, 3}, {3, 3}}, .separators = U" ", .boundaries = U"", .closing = U""}
};

// Words before a phone number written with spaces, which else reads as a count: telefon 777 123 456
inline const std::unordered_set<std::u32string> kPhoneWords = {
  U"telefon", U"telefonu", U"telefonní", U"číslo", U"čísle", U"čísla", U"linka", U"linky", U"lince", U"linku",
  U"infolinka", U"infolinky", U"infolince", U"infolinku", U"mobil", U"mobilu", U"volejte", U"zavolejte", U"sms",
  U"whatsapp", U"kontakt"
};

// 2020 r.: a year with "roku" after it
inline const Keys kYearSuffixes = {U"r."};
inline const SuffixFormat kYearFormat = {.space = true, .sentence_dot = true};

// 1980s, '80s: osmdesátá léta
inline const Keys kDecadeSuffixes = {U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};

using ::verbalis::text::before_number;
using ::verbalis::text::before_name;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Condition;
using ::verbalis::text::Context;
using ::verbalis::text::Reading;
using ::verbalis::text::Readings;
using ::verbalis::steps::Terms;

// § in the case of the preposition before it: dle § 5 (paragrafu), s § 5 (paragrafem)
inline const std::vector<Reading> kParagraph = {
  {U"paragrafu", ::verbalis::text::after_any({U"dle", U"podle", U"z", U"ze", U"do", U"od", U"u", U"v", U"ve", U"o",
                                               U"na", U"po", U"při", U"k", U"ke", U"bez", U"kromě", U"včetně"})},
  {U"paragrafem", ::verbalis::text::after_any({U"s", U"se", U"před", U"nad", U"pod", U"mezi"})},
  {U"paragraf"}
};

inline bool road_class(const Context& context) {
  std::u32string_view head = context.head();
  return before_number(context) && (head.empty() || !::verbalis::text::unicode::isalnum(head.back()));
}

using ::verbalis::steps::Characters;

// Echo's classes, and Czech letters read as Windows-1252 from Windows-1250 or ISO 8859-2: nìmecký -> německý. È, ò,
// ï, and ø are letters of names too (Molière, Niccolò, Héloïse, Bjørn), so they are doubtful.
inline const Characters kCharacters = {
  {U"…",                U"..."}, // Ellipsis
  {U"«»„“”‟˝",          U"\""},  // Quotes
  {U"‘’‚‛´`ʼ",          U"'"},   // Apostrophes
  {U"​‌‍﻿", U""}, // Invisible: zero-width space, non-joiner, joiner, byte order mark
  {U"ø", U"ř", true, true}, {U"Ø", U"Ř", true, true}, {U"ì", U"ě", true},   {U"Ì", U"Ě", true},
  {U"ù", U"ů", true},   {U"Ù", U"Ů", true},   {U"", U"ť", true}, {U"", U"Ť", true},
  {U"¹", U"š", true},   {U"¾", U"ž", true},
  {U"è", U"č", true, true}, {U"È", U"Č", true, true}, {U"ò", U"ň", true, true}, {U"Ò", U"Ň", true, true},
  {U"ï", U"ď", true, true}, {U"Ï", U"Ď", true, true}
};

// After a scale word, and a whole word: 65 miliard USD, but not 2 miliony USDT
inline bool after_scale_word(const ::verbalis::text::Context& context) {
  static const auto after = ::verbalis::text::after_any(
      {U"milion", U"milionu", U"miliony", U"milionů", U"milión", U"miliónů", U"miliarda", U"miliardy", U"miliard"});
  std::u32string_view tail = context.tail();
  return after(context) && (tail.empty() || !::verbalis::text::unicode::isalnum(tail[0]));
}

// Between an amount and a number: 10 dolarů x 15 milionů (2 x 3 is left to the numbers)
inline bool after_amount(const Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  if (!head.ends_with(U' ') || tail.size() < 2 || tail[0] != U' ' || !::verbalis::text::unicode::isdigit(tail[1])) {
    return false;
  }
  head.remove_suffix(1);
  size_t space = head.find_last_of(U' ');
  return space != std::u32string_view::npos && space > 0 && ::verbalis::text::unicode::isdigit(head[space - 1]) &&
         ::verbalis::text::unicode::isalpha(head.back());
}

// A hashtag: a word after, not closed by another #, and no word right before (#pomoc, but C#)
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
  {U"§§", {U"paragrafy"}},
  {U"#", {{U"sharp", ::verbalis::text::after_note}, {U"hashtag", before_tag}}},
  {U"&", {U"a"}},             {U"+", {U"plus"}},            {U"=", {U"rovná se"}},   {U"%", {U"procent"}},
  {U"°", {U"stupňů"}},        {U"@", {U"zavináč"}},         {U"§", kParagraph},   {U"×", {U"krát"}}, {U"÷", {U"děleno"}},
  {U"€", {U"eur"}},           {U"$", {U"dolarů"}},          {U"£", {U"liber"}},      {U"²", {U"na druhou"}},
  {U"³", {U"na třetí"}},      {U"π", {U"pí"}},              {U"±", {U"plus minus"}}, {U"+/-", {U"plus minus"}},
  {U"‰", {U"promile"}},       {U"½", {U"polovina"}},     {U"Kč", {U"korun"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"menší než", compares_name}, {U"méně než", before_value}}},
  {U">", {{U"větší než", compares_name}, {U"více než", before_value}}},
  {U"≤", {{U"menší nebo rovno", compares_name}, {U"nejvýše", before_value}}},
  {U"≥", {{U"větší nebo rovno", compares_name}, {U"nejméně", before_value}}},
  {U"~", {{U"přibližně", before_value}}},
  {U"≈", {{U"přibližně", before_value}}},
  // Only between numbers: B*256, 15*$50
  {U"*", {{U"krát", between_numbers}}},
  {U"x", {{U"krát", after_amount}}},
  // Only after a scale word: 65 miliard USD (šedesát pět miliard amerických dolarů)
  {U"USD", {{U"amerických dolarů", after_scale_word}}},
  {U"EUR", {{U"eur", after_scale_word}}},
  {U"CZK", {{U"korun", after_scale_word}}},
  // A road's class before its number, apart from a word: silnice III/43328 (tři lomeno čtyřicet tři tisíce tři sta
  // dvacet osm), but not XVII/2
  {U"I/", {{U"jedna lomeno", road_class}}},
  {U"II/", {{U"dva lomeno", road_class}}},
  {U"III/", {{U"tři lomeno", road_class}}}
};

// The readings of an abbreviation which mostly ends a sentence, with its dot when a capitalized word follows: atd. Pak
inline std::vector<Reading> closing(std::u32string words) {
  return {{words + U".", before_name}, {words}};
}

// The word after it ends with one of given endings (lowercase): sv. Václava
inline Condition before_ending(std::vector<std::u32string> endings) {
  return [endings = std::move(endings)](const Context& context) {
    std::u32string next = ::verbalis::text::strings::to_lower(context.after());
    return std::ranges::any_of(endings, [&next](const auto& ending) { return next.ends_with(ending); });
  };
}

// The form of takzvaný agreeing with the words after it: tzv. migračních center (takzvaných), tzv. sdílenou zónu
// (takzvanou), tzv. Bílém domě (takzvaném); takzvaně when they don't say
inline std::u32string so_called(const Context& context) {
  static const std::vector<std::pair<std::u32string_view, std::u32string_view>> adjectives = {
    {U"ých", U"ých"}, {U"ích", U"ých"}, {U"ými", U"ými"}, {U"ími", U"ými"}, {U"ého", U"ého"}, {U"ího", U"ého"},
    {U"ému", U"ému"}, {U"ímu", U"ému"}, {U"ém", U"ém"}, {U"ým", U"ým"}, {U"ou", U"ou"}, {U"á", U"á"}, {U"é", U"é"},
    {U"ý", U"ý"}
  };
  std::u32string written = context.after(), next = ::verbalis::text::strings::to_lower(written);
  if (!written.empty() && ::verbalis::text::unicode::isdigit(written[0])) {
    return U"takzvaný"; // tzv. 24/7
  }
  if (next.size() < 3) {
    return U"takzvaně";
  }
  for (const auto& [ending, form] : adjectives) {
    if (next.ends_with(ending)) {
      return U"takzvan" + std::u32string(form);
    }
  }
  if (::verbalis::text::unicode::isupper(written[0])) {
    return U"takzvaný"; // tzv. Solana Seeker
  }
  // A short word is no noun it agrees with: tzv. pro všechny, tzv. male to female
  if (next.size() < 5 && !next.ends_with(U'í')) {
    return U"takzvaně";
  }
  // A soft adjective says nothing of its gender: the noun after it does (tzv. opoziční smlouvy); but before a
  // preposition the word in -í is the noun (tzv. okutí na ostro)
  if (next.ends_with(U'í') && context.after(2).size() >= 3) {
    next = ::verbalis::text::strings::to_lower(context.after(2));
  }
  char32_t last = next.back();
  std::u32string before = context.before();
  bool to = before == U"k" || before == U"ke";
  bool in = before == U"v" || before == U"ve" || before == U"při"; // v tzv. prime-timu
  if (next.ends_with(U"ři")) {
    return U"takzvaní"; // tzv. bankéři
  }
  if (next.size() > 4 && next.ends_with(U"em")) {
    return U"takzvaným"; // tzv. apexlokátorem
  }
  return last == U'a'                    ? U"takzvaná" :
         last == U'u' && in              ? U"takzvaném" :
         last == U'u' || last == U'i'    ? (to ? U"takzvanému" : U"takzvanou") :
         ::verbalis::text::strings::contains(std::u32string_view(U"oíyeě"), last) ? U"takzvané" :
                                           U"takzvaný";
}

// The readings of tzv.: each form when so_called gives it, capitalized after a capital T
inline std::vector<Reading> so_called_readings(bool capital) {
  std::vector<Reading> readings;
  for (std::u32string_view ending : {U"ý", U"á", U"é", U"í", U"ého", U"ému", U"ém", U"ým", U"ou", U"ých", U"ými"}) {
    std::u32string form = U"takzvan" + std::u32string(ending);
    readings.emplace_back((capital ? U"T" : U"t") + form.substr(1),
                          [form](const Context& context) { return so_called(context) == form; });
  }
  readings.emplace_back(capital ? U"Takzvaně" : U"takzvaně");
  return readings;
}

// After a number: zákon č. 155/1995 Sb.
inline bool after_number(const Context& context) {
  std::u32string before = context.before();
  return !before.empty() && ::verbalis::text::unicode::isdigit(before.back());
}

// After 1, or after 2 to 4: 1 s. (jedna strana), 3 s. (tři strany), but 480 s. (stran)
inline bool after_one(const Context& context) {
  return context.before() == U"1";
}
inline bool after_few(const Context& context) {
  std::u32string before = context.before();
  return before == U"2" || before == U"3" || before == U"4";
}

// After an ordinal: 1. por.
inline bool after_ordinal(const Context& context) {
  std::u32string before = context.before();
  return !before.empty() && (::verbalis::text::unicode::isdigit(before.back()) ||
                             (before.size() > 1 && before.back() == U'.' &&
                              ::verbalis::text::unicode::isdigit(before[before.size() - 2])));
}

// Before a range of pages: s. 4-5, S.55-56 (strany čtyři až pět)
inline bool before_pages(const Context& context) {
  std::u32string next = context.after();
  size_t dash = next.find_first_of(U"-–−");
  return before_number(context) && dash != std::u32string::npos && dash + 1 < next.size() &&
         ::verbalis::text::unicode::isdigit(next[dash + 1]);
}

// r. before a year: v r. 2020 (v roce), od r. 2020 (od roku)
inline const std::vector<Reading> kYear = {
  {U"roce", [](const Context& context) {
     return before_number(context) && (context.before() == U"v" || context.before() == U"ve");
   }},
  {U"roku", before_number}
};

// Saints whose names end with -a in the nominative (sv. Anna), unlike the genitive of the others (sv. Václava)
inline const std::unordered_set<std::u32string> kFemaleSaints = {
  U"anna", U"ludmila", U"anežka", U"kateřina", U"barbora", U"marie", U"markéta", U"zdislava", U"alžběta",
  U"hedvika", U"klára", U"terezie", U"voršila", U"agáta", U"helena", U"monika", U"veronika", U"magdalena"
};

inline const std::vector<Reading> kSaint = {
  {U"svatá", [](const Context& context) {
     return kFemaleSaints.contains(::verbalis::text::strings::to_lower(context.after()));
   }},
  {U"svaté", before_ending({U"y", U"ě"})},
  {U"svatého", before_ending({U"a", U"e", U"ího"})},
  {U"svatému", before_ending({U"ovi"})},
  {U"svatým", before_ending({U"em", U"ím"})},
  {U"svatou", before_ending({U"ou", U"u"})},
  {U"svatý"}
};

inline const Terms kTerms = {
  .abbreviations = {
    {U"#", {{U"číslo", before_number}}},
    {U"No.", {{U"číslo", before_number}}},
    // Before a number only: č. 5
    {U"č.", {{U"číslo", before_number}}},
    {U"Č.", {{U"Číslo", before_number}}},
    {U"str.", {{U"strana", before_number}}}, // str. 224-226 too
    {U"Str.", {{U"Strany", before_pages}, {U"Strana", before_number}}},
    {U"S.", {{U"Strany", before_pages}, {U"Strana", before_number}}},
    {U"vz.", {{U"vzor", before_number}}},
    {U"s.", {{U"strany", before_pages}, {U"strana", before_number}, {U"strana", after_one}, {U"strany", after_few},
             {U"stran", after_number}}}, // s. 52; 1 s., 3 s., 480 s.
    {U"odst.", {{U"odstavec", before_number}}},
    {U"r.", kYear},
    // Before a name: Ing. Novák, sv. Václava
    {U"Ing.", {{U"inženýr", before_name}}},
    {U"Mgr.", {{U"magistr", before_name}}},
    {U"MUDr.", {{U"doktor", before_name}}},
    {U"JUDr.", {{U"doktor", before_name}}},
    {U"PhDr.", {{U"doktor", before_name}}},
    {U"RNDr.", {{U"doktor", before_name}}},
    {U"MVDr.", {{U"doktor", before_name}}},
    {U"Bc.", {{U"bakalář", before_name}}},
    {U"doc.", {{U"docent", before_name}}},
    {U"prof.", {{U"profesor", before_name}}},
    {U"dr.", {{U"doktor", before_name}}},
    {U"Dr.", {{U"Doktor", before_name}}},
    {U"por.", {{U"pořadí", after_ordinal}, {U"poručík", before_name}}}, // 1. por.: první pořadí
    // VC Británie: Velká cena, in the case of a preposition before it: v předchozí VC Británie (velké ceně)
    {U"VC", {{U"velké ceně", [](const Context& context) {
                auto v = [](const std::u32string& word) { return word == U"v" || word == U"ve"; };
                return before_name(context) && (v(context.before()) || v(context.before(2)));
              }},
             {U"Velká cena", before_name}}},
    {U"Prof.", {{U"Profesor", before_name}}},
    {U"sv.", kSaint},
    {U"ul.", {U"ulice"}},
    {U"nám.", {U"náměstí"}},
    {U"písm.", {U"písmeno"}}, // písm. c)
    {U"tel.", {U"telefon"}},
    {U"čp.", {U"číslo popisné"}},
    {U"vyd.", {U"vydání"}},
    {U"nakl.", {U"nakladatelství"}},
    {U"roč.", {U"ročník"}},
    {U"stol.", {U"století"}},
    {U"kol.", {{U"kolektiv", ::verbalis::text::after_any({U"a", U"&"})}}}, // Novák a kol., not všech kol.
    // Anywhere
    {U"např.", {U"například"}},
    {U"Např.", {U"Například"}},
    {U"tj.", {U"to jest"}},
    {U"tzn.", {U"to znamená"}},
    {U"tzv.", so_called_readings(false)},
    {U"Tzv.", so_called_readings(true)},
    {U"prodl.", {U"prodloužení"}},
    {U"Sb.", {{U"Sbírky", after_number}}},
    // za MWh: a unit without a number
    {U"MWh", {{U"megawatthodinu", ::verbalis::text::after_any({U"za", U"na"})}}},
    {U"kWh", {{U"kilowatthodinu", ::verbalis::text::after_any({U"za", U"na"})}}},
    {U"atd.", closing(U"a tak dále")},
    {U"apod.", closing(U"a podobně")},
    {U"aj.", closing(U"a jiné")},
    {U"resp.", {U"respektive"}},
    {U"mj.", {U"mimo jiné"}},
    {U"Mj.", {U"Mimo jiné"}},
    {U"popř.", {U"popřípadě"}},
    {U"příp.", {U"případně"}},
    {U"zejm.", {U"zejména"}},
    {U"zač.", {U"začátkem"}},
    {U"p.a.", {U"ročně"}},
    {U"p. a.", {U"ročně"}},
    {U"vč.", {U"včetně"}},
    {U"cca", {U"cirka"}},
    {U"cca.", {U"cirka"}},
    {U"vs.", {U"versus"}},
    {U"var.", {U"varieta"}},
    {U"I/O", {U"aj ou"}}, // Google I/O
    {U"pozn. red.", {U"poznámka redakce"}},
    {U"TOP 09", {U"TOP devět"}}, // the party
    {U"TOP09", {U"TOP devět"}},
    {U"pozn.", {U"poznámka"}},
    {U"př. n. l.", closing(U"před naším letopočtem")},
    {U"n. l.", closing(U"našeho letopočtu")},
    {U"n. m.", closing(U"nad mořem")}, // 300 m n. m.
    {U"a. s.", closing(U"akciová společnost")},
    {U"s. r. o.", closing(U"společnost s ručením omezeným")},
    {U"spol. s r. o.", closing(U"společnost s ručením omezeným")},
  },
  .web = {.dot = U"tečka", .at = U"zavináč", .slash = U"lomítko", .hyphen = U"pomlčka", .underscore = U"podtržítko", .backslash = U"zpětné lomítko", .colon = U"dvojtečka", .tilde = U"tilda",
          .digits = {U"nula", U"jedna", U"dva", U"tři", U"čtyři", U"pět", U"šest", U"sedm", U"osm", U"devět"},
          .cut = true, .www = U"www", .numbers = true},
  .closing = {U"atd.", U"apod.", U"aj.", U"př. n. l.", U"n. l.", U"n. m.", U"a. s.", U"s. r. o.", U"spol. s r. o."}
};

} // namespace verbalis::languages::cs
