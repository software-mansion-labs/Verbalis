#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/context.h>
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

namespace verbalis::languages::sk {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

// A noun's forms after a number, singular then plural, each in the order of Case, its gender, and whether it names
// a living being (which takes jedného and dvoch in the accusative, dvaja in the nominative: dvaja hráči)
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

// A hard feminine noun from its stem and its genitive plural: tretina, tretine, tretín
inline Noun feminine(std::u32string_view stem, std::u32string_view genitive) {
  std::u32string s(stem);
  return {.singular = {s + U"a", s + U"y", s + U"e", s + U"u", s + U"ou", s + U"e"},
          .plural = {s + U"y", std::u32string(genitive), s + U"ám", s + U"y", s + U"ami", s + U"ách"},
          .gender = Gender::FEMININE};
}

// A noun with a prefix on every form: kilometer from meter
inline Noun prefixed(std::u32string_view prefix, Noun base) {
  for (auto* forms : {&base.singular, &base.plural}) {
    for (auto& form : *forms) {
      form.insert(0, prefix);
    }
  }
  return base;
}

// A noun followed by words that don't inflect: stupeň Celzia, kilometer za hodinu
inline Noun followed(Noun base, std::u32string_view words) {
  for (size_t c = 0; c < 6; ++c) {
    base.singular[c] += U" " + std::u32string(words);
    base.plural[c] += U" " + std::u32string(words);
  }
  return base;
}

// A noun with an adjective before it, from the adjective's twelve forms: štvorcový meter, štvorcových metrov; or after
// it: kilometer štvorcový
inline Noun qualified(const Noun& base, std::u32string_view adjective, bool after = false) {
  Noun forms = noun(adjective, base.gender), result = base;
  auto pair = [after](const std::u32string& a, const std::u32string& n) { return after ? n + U" " + a : a + U" " + n; };
  for (size_t c = 0; c < 6; ++c) {
    result.singular[c] = pair(forms.singular[c], base.singular[c]);
    result.plural[c] = pair(forms.plural[c], base.plural[c]);
  }
  return result;
}

// --- Number words ---

inline constexpr std::array<std::u32string_view, 6> kZero = {U"nula", U"nuly", U"nule", U"nulu", U"nulou", U"nule"};

// "1" by gender (masculine, feminine, neuter), each in the order of Case
inline constexpr std::array<std::array<std::u32string_view, 6>, 3> kOne = {{
  {U"jeden", U"jedného", U"jednému", U"jeden", U"jedným", U"jednom"},
  {U"jedna", U"jednej", U"jednej", U"jednu", U"jednou", U"jednej"},
  {U"jedno", U"jedného", U"jednému", U"jedno", U"jedným", U"jednom"}
}};

// 2, 3 and 4 in the order of Case (2 in the nominative and accusative is masculine: dve otherwise)
inline constexpr std::array<std::array<std::u32string_view, 6>, 3> kFew = {{
  {U"dva", U"dvoch", U"dvom", U"dva", U"dvoma", U"dvoch"},
  {U"tri", U"troch", U"trom", U"tri", U"troma", U"troch"},
  {U"štyri", U"štyroch", U"štyrom", U"štyri", U"štyrmi", U"štyroch"}
}};

// 2, 3 and 4 counting men or other living beings, in the nominative: dvaja hráči, traja ľudia
inline constexpr std::array<std::u32string_view, 3> kAnimate = {U"dvaja", U"traja", U"štyria"};

// From 5 to 19 and the tens: the nominative and accusative, the genitive and locative, the dative, the instrumental
inline constexpr std::array<std::array<std::u32string_view, 4>, 20> kOnes = {{
  {U"", U"", U"", U""}, {U"", U"", U"", U""}, {U"", U"", U"", U""}, {U"", U"", U"", U""}, {U"", U"", U"", U""},
  {U"päť", U"piatich", U"piatim", U"piatimi"},
  {U"šesť", U"šiestich", U"šiestim", U"šiestimi"},
  {U"sedem", U"siedmich", U"siedmim", U"siedmimi"},
  {U"osem", U"ôsmich", U"ôsmim", U"ôsmimi"},
  {U"deväť", U"deviatich", U"deviatim", U"deviatimi"},
  {U"desať", U"desiatich", U"desiatim", U"desiatimi"},
  {U"jedenásť", U"jedenástich", U"jedenástim", U"jedenástimi"},
  {U"dvanásť", U"dvanástich", U"dvanástim", U"dvanástimi"},
  {U"trinásť", U"trinástich", U"trinástim", U"trinástimi"},
  {U"štrnásť", U"štrnástich", U"štrnástim", U"štrnástimi"},
  {U"pätnásť", U"pätnástich", U"pätnástim", U"pätnástimi"},
  {U"šestnásť", U"šestnástich", U"šestnástim", U"šestnástimi"},
  {U"sedemnásť", U"sedemnástich", U"sedemnástim", U"sedemnástimi"},
  {U"osemnásť", U"osemnástich", U"osemnástim", U"osemnástimi"},
  {U"devätnásť", U"devätnástich", U"devätnástim", U"devätnástimi"}
}};

inline constexpr std::array<std::array<std::u32string_view, 4>, 10> kTens = {{
  {U"", U"", U"", U""}, {U"", U"", U"", U""},
  {U"dvadsať", U"dvadsiatich", U"dvadsiatim", U"dvadsiatimi"},
  {U"tridsať", U"tridsiatich", U"tridsiatim", U"tridsiatimi"},
  {U"štyridsať", U"štyridsiatich", U"štyridsiatim", U"štyridsiatimi"},
  {U"päťdesiat", U"päťdesiatich", U"päťdesiatim", U"päťdesiatimi"},
  {U"šesťdesiat", U"šesťdesiatich", U"šesťdesiatim", U"šesťdesiatimi"},
  {U"sedemdesiat", U"sedemdesiatich", U"sedemdesiatim", U"sedemdesiatimi"},
  {U"osemdesiat", U"osemdesiatich", U"osemdesiatim", U"osemdesiatimi"},
  {U"deväťdesiat", U"deväťdesiatich", U"deväťdesiatim", U"deväťdesiatimi"}
}};

// 1 to 9 inside a written compound: dvadsaťjeden, dvadsaťdva
inline constexpr std::array<std::u32string_view, 10> kCompoundOnes = {
  U"", U"jeden", U"dva", U"tri", U"štyri", U"päť", U"šesť", U"sedem", U"osem", U"deväť"
};

// The hundreds, which don't decline: do dvesto eur
inline constexpr std::array<std::u32string_view, 10> kHundreds = {
  U"", U"sto", U"dvesto", U"tristo", U"štyristo", U"päťsto", U"šesťsto", U"sedemsto", U"osemsto", U"deväťsto"
};

// tisíc as a noun, after a written scale: 5 tis. eur, 1,5 tis. (jedna celá päť tisíca)
inline const Noun kThousand = noun(U"tisíc tisíca tisícu tisíc tisícom tisíci tisíce tisícov tisícom tisíce tisícmi tisícoch", Gender::MASCULINE);
inline const Noun kMillion = noun(U"milión milióna miliónu milión miliónom milióne milióny miliónov miliónom milióny miliónmi miliónoch", Gender::MASCULINE);
inline const Noun kBillion = feminine(U"miliard", U"miliárd");
inline const Noun kTrillion = noun(U"bilión bilióna biliónu bilión biliónom bilióne bilióny biliónov biliónom bilióny biliónmi biliónoch", Gender::MASCULINE);

// Ordinals in the masculine nominative; the last letter gives the endings (ý, y after a long syllable, í, i)
inline constexpr std::array<std::u32string_view, 20> kOrdinalOnes = {
  U"nultý",      U"prvý",       U"druhý",      U"tretí",       U"štvrtý",     U"piaty",      U"šiesty",
  U"siedmy",     U"ôsmy",       U"deviaty",    U"desiaty",     U"jedenásty",  U"dvanásty",   U"trinásty",
  U"štrnásty",   U"pätnásty",   U"šestnásty",  U"sedemnásty",  U"osemnásty",  U"devätnásty"
};

inline constexpr std::array<std::u32string_view, 10> kOrdinalTens = {
  U"", U"", U"dvadsiaty", U"tridsiaty", U"štyridsiaty", U"päťdesiaty", U"šesťdesiaty", U"sedemdesiaty",
  U"osemdesiaty", U"deväťdesiaty"
};

inline constexpr std::array<std::u32string_view, 10> kOrdinalHundreds = {
  U"", U"stý", U"dvojstý", U"trojstý", U"štvorstý", U"päťstý", U"šesťstý", U"sedemstý", U"osemstý", U"deväťstý"
};

// Adjective endings by the last letter of the ordinal (ý, y, í, i): masculine, feminine, neuter, and plural, each in
// the order of Case
inline constexpr std::array<std::array<std::array<std::u32string_view, 6>, 4>, 4> kOrdinalEndings = {{
  {{{U"ý", U"ého", U"ému", U"ý", U"ým", U"om"},
    {U"á", U"ej", U"ej", U"ú", U"ou", U"ej"},
    {U"é", U"ého", U"ému", U"é", U"ým", U"om"},
    {U"é", U"ých", U"ým", U"é", U"ými", U"ých"}}},
  {{{U"y", U"eho", U"emu", U"y", U"ym", U"om"},
    {U"a", U"ej", U"ej", U"u", U"ou", U"ej"},
    {U"e", U"eho", U"emu", U"e", U"ym", U"om"},
    {U"e", U"ych", U"ym", U"e", U"ymi", U"ych"}}},
  {{{U"í", U"ieho", U"iemu", U"í", U"ím", U"om"},
    {U"ia", U"ej", U"ej", U"iu", U"ou", U"ej"},
    {U"ie", U"ieho", U"iemu", U"ie", U"ím", U"om"},
    {U"ie", U"ích", U"ím", U"ie", U"ími", U"ích"}}},
  {{{U"i", U"eho", U"emu", U"i", U"im", U"om"},
    {U"a", U"ej", U"ej", U"u", U"ou", U"ej"},
    {U"e", U"eho", U"emu", U"e", U"im", U"om"},
    {U"e", U"ich", U"im", U"e", U"imi", U"ich"}}}
}};

// The forms of 1 to 4 inside a compound word: jednoročný, dvojročný, trojčlenný, štvorhra
inline constexpr std::array<std::u32string_view, 5> kCombining = {U"", U"jedno", U"dvoj", U"troj", U"štvor"};

inline constexpr std::array<std::u32string_view, 10> kDigits = {
  U"nula", U"jeden", U"dva", U"tri", U"štyri", U"päť", U"šesť", U"sedem", U"osem", U"deväť"
};

// Denominators of fractions (jedna tretina, dve tretiny, päť tretín)
inline const std::vector<Noun> kDenominators = {
  Noun{}, Noun{},
  noun(U"polovica polovice polovici polovicu polovicou polovici polovice polovíc poloviciam polovice polovicami poloviciach", Gender::FEMININE),
  feminine(U"tretin", U"tretín"), feminine(U"štvrtin", U"štvrtín"), feminine(U"pätin", U"pätín"),
  feminine(U"šestin", U"šestín"), feminine(U"sedmin", U"sedmín"), feminine(U"osmin", U"osmín"),
  feminine(U"devätin", U"devätín"), feminine(U"desatin", U"desatín")
};

// Months in the order of Case: január, januára, januáru, január, januárom, januári
inline const std::array<std::array<std::u32string_view, 6>, 12> kMonths = {{
  {U"január", U"januára", U"januáru", U"január", U"januárom", U"januári"},
  {U"február", U"februára", U"februáru", U"február", U"februárom", U"februári"},
  {U"marec", U"marca", U"marcu", U"marec", U"marcom", U"marci"},
  {U"apríl", U"apríla", U"aprílu", U"apríl", U"aprílom", U"apríli"},
  {U"máj", U"mája", U"máju", U"máj", U"májom", U"máji"},
  {U"jún", U"júna", U"júnu", U"jún", U"júnom", U"júni"},
  {U"júl", U"júla", U"júlu", U"júl", U"júlom", U"júli"},
  {U"august", U"augusta", U"augustu", U"august", U"augustom", U"auguste"},
  {U"september", U"septembra", U"septembru", U"september", U"septembrom", U"septembri"},
  {U"október", U"októbra", U"októbru", U"október", U"októbrom", U"októbri"},
  {U"november", U"novembra", U"novembru", U"november", U"novembrom", U"novembri"},
  {U"december", U"decembra", U"decembru", U"december", U"decembrom", U"decembri"}
}};

// --- Nouns counted by numbers ---

inline const Noun kKoruna = feminine(U"korun", U"korún");
inline const Noun kHalier = noun(U"halier haliera halieru halier halierom halieri haliere halierov halierom haliere haliermi halieroch", Gender::MASCULINE);
inline const Noun kEuro = noun(U"euro eura euru euro eurom eure eurá eur eurám eurá eurami eurách", Gender::NEUTER);
inline const Noun kDollar = noun(U"dolár dolára doláru dolár dolárom dolári doláre dolárov dolárom doláre dolármi dolároch", Gender::MASCULINE);
inline const Noun kCent = noun(U"cent centu centu cent centom cente centy centov centom centy centmi centoch", Gender::MASCULINE);
inline const Noun kPound = feminine(U"libr", U"libier");
inline const Noun kFrank = noun(U"frank franku franku frank frankom franku franky frankov frankom franky frankami frankoch", Gender::MASCULINE);
inline const Noun kYen = noun(U"jen jenu jenu jen jenom jene jeny jenov jenom jeny jenmi jenoch", Gender::MASCULINE);
inline const Noun kForint = noun(U"forint forintu forintu forint forintom forinte forinty forintov forintom forinty forintmi forintoch", Gender::MASCULINE);
inline const Noun kPercent = noun(U"percento percenta percentu percento percentom percente percentá percent percentám percentá percentami percentách", Gender::NEUTER);
inline const Noun kHour = feminine(U"hodin", U"hodín");
inline const Noun kMinute = noun(U"minúta minúty minúte minútu minútou minúte minúty minút minútam minúty minútami minútach", Gender::FEMININE);
inline const Noun kSecond = feminine(U"sekund", U"sekúnd");
inline const Noun kDegree = noun(U"stupeň stupňa stupňu stupeň stupňom stupni stupne stupňov stupňom stupne stupňami stupňoch", Gender::MASCULINE);
inline const Noun kMeter = noun(U"meter metra metru meter metrom metri metre metrov metrom metre metrami metroch", Gender::MASCULINE);
inline const Noun kGram = noun(U"gram gramu gramu gram gramom grame gramy gramov gramom gramy gramami gramoch", Gender::MASCULINE);
inline const Noun kLiter = noun(U"liter litra litru liter litrom litri litre litrov litrom litre litrami litroch", Gender::MASCULINE);
inline const Noun kWatt = noun(U"watt wattu wattu watt wattom watte watty wattov wattom watty wattmi wattoch", Gender::MASCULINE);
inline const Noun kWattHour = feminine(U"watthodin", U"watthodín");
inline const Noun kVolt = noun(U"volt voltu voltu volt voltom volte volty voltov voltom volty voltmi voltoch", Gender::MASCULINE);
inline const Noun kBit = noun(U"bit bitu bitu bit bitom bite bity bitov bitom bity bitmi bitoch", Gender::MASCULINE);
inline const Noun kJoule = noun(U"joule joulu joulu joule joulom joule jouly joulov joulom jouly joulmi jouloch", Gender::MASCULINE);
inline const Noun kByte = noun(U"bajt bajtu bajtu bajt bajtom bajte bajty bajtov bajtom bajty bajtmi bajtoch", Gender::MASCULINE);

inline constexpr std::u32string_view kSquare = U"štvorcový štvorcového štvorcovému štvorcový štvorcovým štvorcovom štvorcové štvorcových štvorcovým štvorcové štvorcovými štvorcových";
inline constexpr std::u32string_view kCubic = U"kubický kubického kubickému kubický kubickým kubickom kubické kubických kubickým kubické kubickými kubických";

inline const std::unordered_map<std::u32string, Noun> kCurrencies = {
  {U"¢", kCent},
  {U"€", kEuro}, {U"EUR", kEuro}, {U"$", kDollar}, {U"USD", kDollar}, {U"Kč", kKoruna}, {U"CZK", kKoruna},
  {U"£", kPound}, {U"GBP", kPound}, {U"CHF", kFrank}, {U"¥", kYen}, {U"JPY", kYen}, {U"HUF", kForint}
};

// The hundredth of a currency: 249,50 € dvesto štyridsaťdeväť eur päťdesiat centov
inline const std::unordered_map<std::u32string, const Noun*> kHundredths = {
  {U"€", &kCent}, {U"EUR", &kCent}, {U"$", &kCent}, {U"USD", &kCent}, {U"Kč", &kHalier}, {U"CZK", &kHalier}
};

inline const std::unordered_map<std::u32string, Noun> kScales = {
  {U"tis.", kThousand}, {U"mil.", kMillion}, {U"mld.", kBillion}, {U"mld", kBillion}
};

inline const std::unordered_map<std::u32string, Noun> kUnits = {
  {U"mAh", feminine(U"miliampérhodin", U"miliampérhodín")},
  {U"x", noun(U"krát krát krát krát krát krát krát krát krát krát krát krát", Gender::MASCULINE)},
  {U"km", prefixed(U"kilo", kMeter)}, {U"m", kMeter}, {U"cm", prefixed(U"centi", kMeter)},
  {U"mm", prefixed(U"mili", kMeter)}, {U"m²", qualified(kMeter, kSquare)}, {U"m2", qualified(kMeter, kSquare)},
  {U"km²", qualified(prefixed(U"kilo", kMeter), kSquare, true)},
  {U"km2", qualified(prefixed(U"kilo", kMeter), kSquare, true)},
  {U"m³", qualified(kMeter, kCubic)}, {U"m3", qualified(kMeter, kCubic)},
  {U"ha", noun(U"hektár hektára hektáru hektár hektárom hektári hektáre hektárov hektárom hektáre hektármi hektároch", Gender::MASCULINE)},
  {U"kg", prefixed(U"kilo", kGram)}, {U"g", kGram}, {U"mg", prefixed(U"mili", kGram)},
  {U"µg", prefixed(U"mikro", kGram)}, {U"μg", prefixed(U"mikro", kGram)}, {U"t", feminine(U"ton", U"ton")},
  {U"l", kLiter}, {U"ml", prefixed(U"mili", kLiter)}, {U"W", kWatt}, {U"kW", prefixed(U"kilo", kWatt)},
  {U"MW", prefixed(U"mega", kWatt)}, {U"GW", prefixed(U"giga", kWatt)}, {U"kWh", prefixed(U"kilo", kWattHour)},
  {U"MWh", prefixed(U"mega", kWattHour)}, {U"GWh", prefixed(U"giga", kWattHour)}, {U"V", kVolt},
  {U"kV", prefixed(U"kilo", kVolt)}, {U"mV", prefixed(U"mili", kVolt)}, {U"nm", prefixed(U"nano", kMeter)},
  {U"Hz", noun(U"hertz hertzu hertzu hertz hertzom hertzi hertzy hertzov hertzom hertzy hertzmi hertzoch", Gender::MASCULINE)},
  {U"kHz", noun(U"kilohertz kilohertzu kilohertzu kilohertz kilohertzom kilohertzi kilohertzy kilohertzov kilohertzom kilohertzy kilohertzmi kilohertzoch", Gender::MASCULINE)},
  {U"MB", prefixed(U"mega", kByte)}, {U"GB", prefixed(U"giga", kByte)}, {U"TB", prefixed(U"tera", kByte)},
  {U"dB", noun(U"decibel decibelu decibelu decibel decibelom decibeli decibely decibelov decibelom decibely decibelmi decibeloch", Gender::MASCULINE)},
  {U"km/h", followed(prefixed(U"kilo", kMeter), U"za hodinu")}, {U"m/s", followed(kMeter, U"za sekundu")},
  {U"km.h-1", followed(prefixed(U"kilo", kMeter), U"za hodinu")},
  {U"m.s-1", followed(kMeter, U"za sekundu")},
  {U"kbit/s", followed(prefixed(U"kilo", kBit), U"za sekundu")}, {U"Mbit/s", followed(prefixed(U"mega", kBit), U"za sekundu")},
  {U"Gbit/s", followed(prefixed(U"giga", kBit), U"za sekundu")}, {U"Mb/s", followed(prefixed(U"mega", kBit), U"za sekundu")},
  {U"MB/s", followed(prefixed(U"mega", kByte), U"za sekundu")}, {U"GB/s", followed(prefixed(U"giga", kByte), U"za sekundu")},
  {U"GB/min", followed(prefixed(U"giga", kByte), U"za minútu")}, {U"l/min", followed(kLiter, U"za minútu")},
  {U"l/s", followed(kLiter, U"za sekundu")}, {U"J", kJoule}, {U"kJ", prefixed(U"kilo", kJoule)},
  {U"MJ", prefixed(U"mega", kJoule)}, {U"kJ/kg", followed(prefixed(U"kilo", kJoule), U"na kilogram")},
  {U"kg.dm-3", followed(prefixed(U"kilo", kGram), U"na decimeter kubický")},
  {U"kg/dm3", followed(prefixed(U"kilo", kGram), U"na decimeter kubický")},
  {U"kg/m3", followed(prefixed(U"kilo", kGram), U"na meter kubický")},
  {U"g/cm3", followed(kGram, U"na centimeter kubický")}, {U"s", kSecond},
  {U"°F", followed(kDegree, U"Fahrenheita")},
  {U"°C", followed(kDegree, U"Celzia")}, {U"° C", followed(kDegree, U"Celzia")}, {U"°", kDegree},
  {U"h", kHour}, {U"min", kMinute}, {U"min.", kMinute},
  {U"ks", noun(U"kus kusa kusu kus kusom kuse kusy kusov kusom kusy kusmi kusoch", Gender::MASCULINE)}
};

// Nouns an ordinal agrees with, in the singular: 3. kole, 4. rady, 21. storočí
inline const std::vector<Noun> kOrdinalNouns = {
  noun(U"minúta minúty minúte minútu minútou minúte - - - - - -", Gender::FEMININE),
  feminine(U"rad", U"-"), feminine(U"sezón", U"-"), feminine(U"etap", U"-"), feminine(U"vln", U"-"),
  feminine(U"tried", U"-"), feminine(U"tretin", U"-"), feminine(U"kapitol", U"-"), feminine(U"epizód", U"-"),
  feminine(U"lig", U"-"), feminine(U"vojn", U"-"), feminine(U"priečk", U"-"), feminine(U"republik", U"-"),
  feminine(U"dávk", U"-"), feminine(U"hodin", U"-"), feminine(U"stran", U"-"), feminine(U"cen", U"-"),
  feminine(U"fáz", U"-"), feminine(U"štvrtin", U"-"), feminine(U"armád", U"-"), feminine(U"brigád", U"-"),
  noun(U"časť časti časti časť časťou časti - - - - - -", Gender::FEMININE),
  noun(U"kategória kategórie kategórii kategóriu kategóriou kategórii - - - - - -", Gender::FEMININE),
  noun(U"pozícia pozície pozícii pozíciu pozíciou pozícii - - - - - -", Gender::FEMININE),
  noun(U"divízia divízie divízii divíziu divíziou divízii - - - - - -", Gender::FEMININE),
  noun(U"verzia verzie verzii verziu verziou verzii - - - - - -", Gender::FEMININE),
  noun(U"séria série sérii sériu sériou sérii - - - - - -", Gender::FEMININE),
  noun(U"generácia generácie generácii generáciu generáciou generácii - - - - - -", Gender::FEMININE),
  noun(U"polovica polovice polovici polovicu polovicou polovici - - - - - -", Gender::FEMININE),
  noun(U"ročník ročníka ročníku ročník ročníkom ročníku - - - - - -", Gender::MASCULINE),
  noun(U"deň dňa dňu deň dňom dni - - - - - -", Gender::MASCULINE),
  noun(U"týždeň týždňa týždňu týždeň týždňom týždni - - - - - -", Gender::MASCULINE),
  noun(U"rok roka roku rok rokom roku - - - - - -", Gender::MASCULINE),
  noun(U"zápas zápasu zápasu zápas zápasom zápase - - - - - -", Gender::MASCULINE),
  noun(U"stupeň stupňa stupňu stupeň stupňom stupni - - - - - -", Gender::MASCULINE),
  noun(U"diel dielu dielu diel dielom diele - - - - - -", Gender::MASCULINE),
  noun(U"polčas polčasu polčasu polčas polčasom polčase - - - - - -", Gender::MASCULINE),
  noun(U"set setu setu set setom sete - - - - - -", Gender::MASCULINE),
  noun(U"mesiac mesiaca mesiacu mesiac mesiacom mesiaci - - - - - -", Gender::MASCULINE),
  noun(U"článok článku článku článok článkom článku - - - - - -", Gender::MASCULINE),
  noun(U"odsek odseku odseku odsek odsekom odseku - - - - - -", Gender::MASCULINE),
  noun(U"bod bodu bodu bod bodom bode - - - - - -", Gender::MASCULINE),
  noun(U"závod závodu závodu závod závodom závode - - - - - -", Gender::MASCULINE),
  noun(U"turnaj turnaja turnaju turnaj turnajom turnaji - - - - - -", Gender::MASCULINE),
  noun(U"pokus pokusu pokusu pokus pokusom pokuse - - - - - -", Gender::MASCULINE),
  noun(U"štvrťrok štvrťroka štvrťroku štvrťrok štvrťrokom štvrťroku - - - - - -", Gender::MASCULINE),
  noun(U"polrok polroka polroku polrok polrokom polroku - - - - - -", Gender::MASCULINE),
  noun(U"kilometer kilometra kilometru kilometer kilometrom kilometri - - - - - -", Gender::MASCULINE),
  noun(U"kvartál kvartálu kvartálu kvartál kvartálom kvartáli - - - - - -", Gender::MASCULINE),
  noun(U"pluk pluku pluku pluk plukom pluku - - - - - -", Gender::MASCULINE),
  noun(U"kolo kola kolu kolo kolom kole - - - - - -", Gender::NEUTER),
  noun(U"predkolo predkola predkolu predkolo predkolom predkole - - - - - -", Gender::NEUTER),
  noun(U"miesto miesta miestu miesto miestom mieste - - - - - -", Gender::NEUTER),
  noun(U"poschodie poschodia poschodiu poschodie poschodím poschodí - - - - - -", Gender::NEUTER),
  noun(U"storočie storočia storočiu storočie storočím storočí - - - - - -", Gender::NEUTER),
  noun(U"tisícročie tisícročia tisícročiu tisícročie tisícročím tisícročí - - - - - -", Gender::NEUTER),
  noun(U"výročie výročia výročiu výročie výročím výročí - - - - - -", Gender::NEUTER),
  noun(U"obdobie obdobia obdobiu obdobie obdobím období - - - - - -", Gender::NEUTER),
  noun(U"vydanie vydania vydaniu vydanie vydaním vydaní - - - - - -", Gender::NEUTER),
  noun(U"zasadnutie zasadnutia zasadnutiu zasadnutie zasadnutím zasadnutí - - - - - -", Gender::NEUTER),
  noun(U"pokračovanie pokračovania pokračovaniu pokračovanie pokračovaním pokračovaní - - - - - -", Gender::NEUTER)
};

// The forms of "roky" after a decade: 80. roky osemdesiate roky, v 90. rokoch
inline const Noun kYears = noun(U"- - - - - - roky rokov rokom roky rokmi rokoch", Gender::MASCULINE);

// Nouns with no singular, which an ordinal agrees with in the plural: 54. narodeniny (päťdesiate štvrté narodeniny)
inline const std::vector<Noun> kPluralNouns = {
  noun(U"- - - - - - narodeniny narodenín narodeninám narodeniny narodeninami narodeninách", Gender::FEMININE),
  noun(U"- - - - - - majstrovstvá majstrovstiev majstrovstvám majstrovstvá majstrovstvami majstrovstvách", Gender::NEUTER),
  noun(U"- - - - - - hry hier hrám hry hrami hrách", Gender::FEMININE)
};

// Days of the week between two listed dates: od soboty 8. do stredy 12. júna
inline const std::unordered_set<std::u32string> kWeekdays = {
  U"pondelok", U"pondelka", U"utorok", U"utorka", U"streda", U"stredy", U"stredu", U"štvrtok", U"štvrtka",
  U"piatok", U"piatka", U"sobota", U"soboty", U"sobotu", U"nedeľa", U"nedele", U"nedeľu"
};

// Time zones after a clock time: 12.37.26 UT
// Nouns of a citation, as terms read them, whose number is a label: odsek jeden, článok tri
inline const std::unordered_set<std::u32string> kCitationNouns = {U"odsek", U"odseku", U"článok", U"článku", U"bod", U"bodu", U"paragraf", U"paragrafu"};

// With the first word terms read SEČ and SELČ with: 12.37.26 SEČ
inline const std::unordered_set<std::u32string> kTimeZones = {U"UT", U"UTC", U"SEČ", U"SELČ", U"stredoeurópskeho"};

// Starts of words of odds and ratios, which make 2,5:1 a ratio (dve celé päť ku jednej) rather than a score
inline const Keys kRatioWords = {U"kurz", U"šanc", U"pomer"};

// Starts of nouns whose gender the number before them agrees with (1 and 2), beyond what their endings say
inline const std::vector<std::pair<std::u32string_view, Gender>> kNounStems = {
  {U"kilometr", Gender::MASCULINE}, {U"kilogram", Gender::MASCULINE}, {U"tisíc", Gender::MASCULINE},
  {U"milión", Gender::MASCULINE},   {U"mesiac", Gender::MASCULINE},
  {U"korún", Gender::FEMININE},  {U"korun", Gender::FEMININE},  {U"hodín", Gender::FEMININE},
  {U"hodin", Gender::FEMININE},  {U"minút", Gender::FEMININE},  {U"sekúnd", Gender::FEMININE},
  {U"sekund", Gender::FEMININE}, {U"miliárd", Gender::FEMININE}, {U"miliard", Gender::FEMININE},
  {U"ton", Gender::FEMININE},    {U"žien", Gender::FEMININE},   {U"žen", Gender::FEMININE},
  {U"osôb", Gender::FEMININE},   {U"osob", Gender::FEMININE},   {U"strán", Gender::FEMININE},
  {U"stran", Gender::FEMININE},  {U"firm", Gender::FEMININE},   {U"krajin", Gender::FEMININE},
  {U"krajín", Gender::FEMININE}, {U"škôl", Gender::FEMININE},   {U"škol", Gender::FEMININE},
  {U"vec", Gender::FEMININE},    {U"noc", Gender::FEMININE},    {U"medail", Gender::FEMININE},
  {U"tretin", Gender::FEMININE}, {U"štvrtin", Gender::FEMININE}, {U"polovic", Gender::FEMININE},
  {U"sezón", Gender::FEMININE},  {U"etap", Gender::FEMININE},   {U"lig", Gender::FEMININE},
  {U"skupin", Gender::FEMININE}, {U"akci", Gender::FEMININE},   {U"cen", Gender::FEMININE},
  {U"výhr", Gender::FEMININE},   {U"prehr", Gender::FEMININE},  {U"porážk", Gender::FEMININE},
  {U"míľ", Gender::FEMININE},    {U"libr", Gender::FEMININE},   {U"obc", Gender::FEMININE},
  {U"perc", Gender::NEUTER},     {U"eur", Gender::NEUTER},      {U"miest", Gender::NEUTER},
  {U"kol", Gender::NEUTER},      {U"mest", Gender::NEUTER},     {U"áut", Gender::NEUTER},
  {U"aut", Gender::NEUTER},      {U"vozid", Gender::NEUTER},    {U"lietad", Gender::NEUTER},
  {U"slov", Gender::NEUTER},     {U"dieť", Gender::NEUTER},     {U"det", Gender::NEUTER},
  {U"storoč", Gender::NEUTER},   {U"výroč", Gender::NEUTER},    {U"vajc", Gender::NEUTER}
};

// Nouns numbers count most in news, written for this table: the noun after a number tells it its gender, its case,
// and whether it names living beings
inline const std::vector<Noun> kNouns = {
  noun(U"auto auta autu auto autom aute autá áut autám autá autami autách", Gender::NEUTER),
  noun(U"bod bodu bodu bod bodom bode body bodov bodom body bodmi bodoch", Gender::MASCULINE),
  noun(U"brankár brankára brankárovi brankára brankárom brankárovi brankári brankárov brankárom brankárov brankármi brankároch", Gender::MASCULINE, true),
  noun(U"brat brata bratovi brata bratom bratovi bratia bratov bratom bratov bratmi bratoch", Gender::MASCULINE, true),
  noun(U"budova budovy budove budovu budovou budove budovy budov budovám budovy budovami budovách", Gender::FEMININE),
  noun(U"byt bytu bytu byt bytom byte byty bytov bytom byty bytmi bytoch", Gender::MASCULINE),
  noun(U"cent centu centu cent centom cente centy centov centom centy centmi centoch", Gender::MASCULINE),
  noun(U"človek človeka človeku človeka človekom človeku ľudia ľudí ľuďom ľudí ľuďmi ľuďoch", Gender::MASCULINE, true),
  noun(U"člen člena členovi člena členom členovi členovia členov členom členov členmi členoch", Gender::MASCULINE, true),
  noun(U"deň dňa dňu deň dňom dni dni dní dňom dni dňami dňoch", Gender::MASCULINE),
  noun(U"dieťa dieťaťa dieťaťu dieťa dieťaťom dieťati deti detí deťom deti deťmi deťoch", Gender::NEUTER),
  noun(U"divák diváka divákovi diváka divákom divákovi diváci divákov divákom divákov divákmi divákoch", Gender::MASCULINE, true),
  noun(U"dolár dolára doláru dolár dolárom dolári doláre dolárov dolárom doláre dolármi dolároch", Gender::MASCULINE),
  noun(U"dom domu domu dom domom dome domy domov domom domy domami domoch", Gender::MASCULINE),
  noun(U"euro eura euru euro eurom eure eurá eur eurám eurá eurami eurách", Gender::NEUTER),
  noun(U"firma firmy firme firmu firmou firme firmy firiem firmám firmy firmami firmách", Gender::FEMININE),
  noun(U"gól gólu gólu gól gólom góle góly gólov gólom góly gólmi góloch", Gender::MASCULINE),
  noun(U"hasič hasiča hasičovi hasiča hasičom hasičovi hasiči hasičov hasičom hasičov hasičmi hasičoch", Gender::MASCULINE, true),
  noun(U"hlas hlasu hlasu hlas hlasom hlase hlasy hlasov hlasom hlasy hlasmi hlasoch", Gender::MASCULINE),
  noun(U"hodina hodiny hodine hodinu hodinou hodine hodiny hodín hodinám hodiny hodinami hodinách", Gender::FEMININE),
  noun(U"hráč hráča hráčovi hráča hráčom hráčovi hráči hráčov hráčom hráčov hráčmi hráčoch", Gender::MASCULINE, true),
  noun(U"chlapec chlapca chlapcovi chlapca chlapcom chlapcovi chlapci chlapcov chlapcom chlapcov chlapcami chlapcoch", Gender::MASCULINE, true),
  noun(U"kandidát kandidáta kandidátovi kandidáta kandidátom kandidátovi kandidáti kandidátov kandidátom kandidátov kandidátmi kandidátoch", Gender::MASCULINE, true),
  noun(U"kilogram kilogramu kilogramu kilogram kilogramom kilograme kilogramy kilogramov kilogramom kilogramy kilogramami kilogramoch", Gender::MASCULINE),
  noun(U"kilometer kilometra kilometru kilometer kilometrom kilometri kilometre kilometrov kilometrom kilometre kilometrami kilometroch", Gender::MASCULINE),
  noun(U"kolega kolegu kolegovi kolegu kolegom kolegovi kolegovia kolegov kolegom kolegov kolegami kolegoch", Gender::MASCULINE, true),
  noun(U"koruna koruny korune korunu korunou korune koruny korún korunám koruny korunami korunách", Gender::FEMININE),
  noun(U"krajina krajiny krajine krajinu krajinou krajine krajiny krajín krajinám krajiny krajinami krajinách", Gender::FEMININE),
  noun(U"kus kusa kusu kus kusom kuse kusy kusov kusom kusy kusmi kusoch", Gender::MASCULINE),
  noun(U"lekár lekára lekárovi lekára lekárom lekárovi lekári lekárov lekárom lekárov lekármi lekároch", Gender::MASCULINE, true),
  noun(U"liter litra litru liter litrom litri litre litrov litrom litre litrami litroch", Gender::MASCULINE),
  noun(U"mesiac mesiaca mesiacu mesiac mesiacom mesiaci mesiace mesiacov mesiacom mesiace mesiacmi mesiacoch", Gender::MASCULINE),
  noun(U"mesto mesta mestu mesto mestom meste mestá miest mestám mestá mestami mestách", Gender::NEUTER),
  noun(U"meter metra metru meter metrom metri metre metrov metrom metre metrami metroch", Gender::MASCULINE),
  noun(U"miesto miesta miestu miesto miestom mieste miesta miest miestam miesta miestami miestach", Gender::NEUTER),
  noun(U"miliarda miliardy miliarde miliardu miliardou miliarde miliardy miliárd miliardám miliardy miliardami miliardách", Gender::FEMININE),
  noun(U"milión milióna miliónu milión miliónom milióne milióny miliónov miliónom milióny miliónmi miliónoch", Gender::MASCULINE),
  noun(U"minúta minúty minúte minútu minútou minúte minúty minút minútam minúty minútami minútach", Gender::FEMININE),
  noun(U"mladík mladíka mladíkovi mladíka mladíkom mladíkovi mladíci mladíkov mladíkom mladíkov mladíkmi mladíkoch", Gender::MASCULINE, true),
  noun(U"muž muža mužovi muža mužom mužovi muži mužov mužom mužov mužmi mužoch", Gender::MASCULINE, true),
  noun(U"obec obce obci obec obcou obci obce obcí obciam obce obcami obciach", Gender::FEMININE),
  noun(U"obyvateľ obyvateľa obyvateľovi obyvateľa obyvateľom obyvateľovi obyvatelia obyvateľov obyvateľom obyvateľov obyvateľmi obyvateľoch", Gender::MASCULINE, true),
  noun(U"obeť obete obeti obeť obeťou obeti obete obetí obetiam obete obeťami obetiach", Gender::FEMININE),
  noun(U"osoba osoby osobe osobu osobou osobe osoby osôb osobám osoby osobami osobách", Gender::FEMININE),
  noun(U"otec otca otcovi otca otcom otcovi otcovia otcov otcom otcov otcami otcoch", Gender::MASCULINE, true),
  noun(U"pacient pacienta pacientovi pacienta pacientom pacientovi pacienti pacientov pacientom pacientov pacientmi pacientoch", Gender::MASCULINE, true),
  noun(U"percento percenta percentu percento percentom percente percentá percent percentám percentá percentami percentách", Gender::NEUTER),
  noun(U"policajt policajta policajtovi policajta policajtom policajtovi policajti policajtov policajtom policajtov policajtmi policajtoch", Gender::MASCULINE, true),
  noun(U"poslanec poslanca poslancovi poslanca poslancom poslancovi poslanci poslancov poslancom poslancov poslancami poslancoch", Gender::MASCULINE, true),
  noun(U"priateľ priateľa priateľovi priateľa priateľom priateľovi priatelia priateľov priateľom priateľov priateľmi priateľoch", Gender::MASCULINE, true),
  noun(U"prípad prípadu prípadu prípad prípadom prípade prípady prípadov prípadom prípady prípadmi prípadoch", Gender::MASCULINE),
  noun(U"rok roka roku rok rokom roku roky rokov rokom roky rokmi rokoch", Gender::MASCULINE),
  noun(U"sekunda sekundy sekunde sekundu sekundou sekunde sekundy sekúnd sekundám sekundy sekundami sekundách", Gender::FEMININE),
  noun(U"strana strany strane stranu stranou strane strany strán stranám strany stranami stranách", Gender::FEMININE),
  noun(U"stupeň stupňa stupňu stupeň stupňom stupni stupne stupňov stupňom stupne stupňami stupňoch", Gender::MASCULINE),
  noun(U"študent študenta študentovi študenta študentom študentovi študenti študentov študentom študentov študentmi študentoch", Gender::MASCULINE, true),
  noun(U"štát štátu štátu štát štátom štáte štáty štátov štátom štáty štátmi štátoch", Gender::MASCULINE),
  noun(U"tím tímu tímu tím tímom tíme tímy tímov tímom tímy tímami tímoch", Gender::MASCULINE),
  noun(U"tona tony tone tonu tonou tone tony ton tonám tony tonami tonách", Gender::FEMININE),
  noun(U"týždeň týždňa týždňu týždeň týždňom týždni týždne týždňov týždňom týždne týždňami týždňoch", Gender::MASCULINE),
  noun(U"učiteľ učiteľa učiteľovi učiteľa učiteľom učiteľovi učitelia učiteľov učiteľom učiteľov učiteľmi učiteľoch", Gender::MASCULINE, true),
  noun(U"úmrtie úmrtia úmrtiu úmrtie úmrtím úmrtí úmrtia úmrtí úmrtiam úmrtia úmrtiami úmrtiach", Gender::NEUTER),
  noun(U"vojak vojaka vojakovi vojaka vojakom vojakovi vojaci vojakov vojakom vojakov vojakmi vojakoch", Gender::MASCULINE, true),
  noun(U"vozidlo vozidla vozidlu vozidlo vozidlom vozidle vozidlá vozidiel vozidlám vozidlá vozidlami vozidlách", Gender::NEUTER),
  noun(U"zamestnanec zamestnanca zamestnancovi zamestnanca zamestnancom zamestnancovi zamestnanci zamestnancov zamestnancom zamestnancov zamestnancami zamestnancoch", Gender::MASCULINE, true),
  noun(U"zápas zápasu zápasu zápas zápasom zápase zápasy zápasov zápasom zápasy zápasmi zápasoch", Gender::MASCULINE),
  noun(U"žena ženy žene ženu ženou žene ženy žien ženám ženy ženami ženách", Gender::FEMININE),
  // nouns from sk.jsonl: begin
  noun(U"asistencia asistencie asistencii asistenciu asistenciou asistencii asistencie asistencií asistenciám asistencie asistenciami asistenciách", Gender::FEMININE),
  noun(U"bojovník bojovníka bojovníkovi bojovníka bojovníkom bojovníkovi bojovníci bojovníkov bojovníkom bojovníkov bojovníkmi bojovníkoch", Gender::MASCULINE, true),
  noun(U"domácnosť domácnosti domácnosti domácnosť domácnosťou domácnosti domácnosti domácností domácnostiam domácnosti domácnosťami domácnostiach", Gender::FEMININE),
  noun(U"energia energie energii energiu energiou energii energie energií energiám energie energiami energiách", Gender::FEMININE),
  noun(U"epizóda epizódy epizóde epizódu epizódou epizóde epizódy epizód epizódam epizódy epizódami epizódach", Gender::FEMININE),
  noun(U"exemplár exemplára exempláru exemplár exemplárom exemplári exempláre exemplárov exemplárom exempláre exemplármi exemplároch", Gender::MASCULINE),
  noun(U"kaliber kalibra kalibru kaliber kalibrom kalibri kalibre kalibrov kalibrom kalibre kalibrami kalibroch", Gender::MASCULINE),
  noun(U"katedra katedry katedre katedru katedrou katedre katedry katedier katedrám katedry katedrami katedrách", Gender::FEMININE),
  noun(U"kniha knihy knihe knihu knihou knihe knihy kníh knihám knihy knihami knihách", Gender::FEMININE),
  noun(U"lietadlo lietadla lietadlu lietadlo lietadlom lietadle lietadlá lietadiel lietadlám lietadlá lietadlami lietadlách", Gender::NEUTER),
  noun(U"loď lode lodi loď loďou lodi lode lodí lodiam lode loďami lodiach", Gender::FEMININE),
  noun(U"magnitúda magnitúdy magnitúde magnitúdu magnitúdou magnitúde magnitúdy magnitúd magnitúdam magnitúdy magnitúdami magnitúdach", Gender::FEMININE),
  noun(U"múzeum múzea múzeu múzeum múzeom múzeu múzeá múzeí múzeám múzeá múzeami múzeách", Gender::NEUTER),
  noun(U"podpora podpory podpore podporu podporou podpore podpory podpôr podporám podpory podporami podporách", Gender::FEMININE),
  noun(U"pomoc pomoci pomoci pomoc pomocou pomoci pomoci pomocí pomociam pomoci pomocami pomociach", Gender::FEMININE),
  noun(U"port portu portu port portom porte porty portov portom porty portmi portoch", Gender::MASCULINE),
  noun(U"predseda predsedu predsedovi predsedu predsedom predsedovi predsedovia predsedov predsedom predsedov predsedami predsedoch", Gender::MASCULINE, true),
  noun(U"pretek preteku preteku pretek pretekom preteku preteky pretekov pretekom preteky pretekmi pretekoch", Gender::MASCULINE),
  noun(U"profesor profesora profesorovi profesora profesorom profesorovi profesori profesorov profesorom profesorov profesormi profesoroch", Gender::MASCULINE, true),
  noun(U"režisér režiséra režisérovi režiséra režisérom režisérovi režiséri režisérov režisérom režisérov režisérmi režiséroch", Gender::MASCULINE, true),
  noun(U"sestra sestry sestre sestru sestrou sestre sestry sestier sestrám sestry sestrami sestrách", Gender::FEMININE),
  noun(U"sezóna sezóny sezóne sezónu sezónou sezóne sezóny sezón sezónam sezóny sezónami sezónach", Gender::FEMININE),
  noun(U"stroj stroja stroju stroj strojom stroji stroje strojov strojom stroje strojmi strojoch", Gender::MASCULINE),
  noun(U"syn syna synovi syna synom synovi synovia synov synom synov synmi synoch", Gender::MASCULINE, true),
  noun(U"súd súdu súdu súd súdom súde súdy súdov súdom súdy súdmi súdoch", Gender::MASCULINE),
  noun(U"test testu testu test testom teste testy testov testom testy testami testoch", Gender::MASCULINE),
  noun(U"trolejbus trolejbusu trolejbusu trolejbus trolejbusom trolejbuse trolejbusy trolejbusov trolejbusom trolejbusy trolejbusmi trolejbusoch", Gender::MASCULINE),
  noun(U"turista turistu turistovi turistu turistom turistovi turisti turistov turistom turistov turistami turistoch", Gender::MASCULINE, true),
  noun(U"typ typu typu typ typom type typy typov typom typy typmi typoch", Gender::MASCULINE),
  noun(U"vedúci vedúceho vedúcemu vedúceho vedúcim vedúcom vedúci vedúcich vedúcim vedúcich vedúcimi vedúcich", Gender::MASCULINE, true),
  noun(U"zákon zákona zákonu zákon zákonom zákone zákony zákonov zákonom zákony zákonmi zákonoch", Gender::MASCULINE),
  noun(U"územie územia územiu územie územím území územia území územiam územia územiami územiach", Gender::NEUTER),
  noun(U"časopis časopisu časopisu časopis časopisom časopise časopisy časopisov časopisom časopisy časopismi časopisoch", Gender::MASCULINE),
  noun(U"časť časti časti časť časťou časti časti častí častiam časti časťami častiach", Gender::FEMININE),
  noun(U"štart štartu štartu štart štartom štarte štarty štartov štartom štarty štartmi štartoch", Gender::MASCULINE),
  // nouns from sk.jsonl: end
};

// The nouns of kNouns by each of their forms: hráča -> hráč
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

// Words between a preposition and the number it governs: do takmer 2000, o zhruba 5
inline const std::unordered_set<std::u32string> kParticles = {
  U"takmer", U"zhruba", U"asi", U"približne", U"cirka", U"skoro", U"najmenej", U"najviac", U"nanajvýš",
  U"minimálne", U"maximálne", U"aspoň", U"celkom", U"celkovo", U"iba", U"len", U"ešte", U"už", U"mínus", U"plus",
  U"necelých", U"ďalších", U"viac", U"menej", U"než", U"ako", U"vyše"
};

// Endings of adjectives in an oblique case, which agree with the number after them: posledných 60 rokov, z celkových 500
inline constexpr std::array<std::u32string_view, 15> kAdjectiveEndings = {
  U"ých", U"ych", U"ích", U"ich", U"ými", U"ymi", U"ími", U"imi", U"ého", U"eho", U"ému", U"emu", U"ým", U"ym", U"ím"
};

// Endings of adjectives between a number and its noun: 1 bojová loď, 201 ligových zápasoch
inline constexpr std::array<std::u32string_view, 23> kNounAdjectiveEndings = {
  U"ý", U"á", U"é", U"í", U"ú", U"ou", U"ých", U"ych", U"ích", U"ich", U"ými", U"ymi", U"ími", U"imi", U"ého",
  U"eho", U"ému", U"emu", U"ým", U"ym", U"ím", U"ej", U"om"
};

// Words joining a number to an earlier one, which shares its case: medzi 13 a 9 °C, od 5 do 10
inline const std::unordered_set<std::u32string> kCoordinators = {U"a", U"až", U"alebo", U"či", U"i", U"aj", U"-", U"–"};

// Prepositions by the case they give a number. v, na, o, po and za take two (see the readings).
inline const std::unordered_map<std::u32string, Case> kPrepositionCases = {
  {U"do", Case::GENITIVE},       {U"od", Case::GENITIVE},       {U"odo", Case::GENITIVE},
  {U"z", Case::GENITIVE},        {U"zo", Case::GENITIVE},       {U"veku", Case::GENITIVE},       {U"u", Case::GENITIVE},
  {U"bez", Case::GENITIVE},      {U"počas", Case::GENITIVE},    {U"okolo", Case::GENITIVE},
  {U"podľa", Case::GENITIVE},    {U"okrem", Case::GENITIVE},    {U"vedľa", Case::GENITIVE},
  {U"vrátane", Case::GENITIVE},  {U"namiesto", Case::GENITIVE}, {U"ohľadom", Case::GENITIVE},
  {U"pomocou", Case::GENITIVE},  {U"spomedzi", Case::GENITIVE}, {U"mimo", Case::GENITIVE},
  {U"priebehu", Case::GENITIVE},
  {U"úrovni", Case::GENITIVE},
  {U"nad", Case::ACCUSATIVE},    {U"pod", Case::ACCUSATIVE},    {U"oproti", Case::DATIVE},
  {U"naproti", Case::DATIVE},
  // Verbs which govern the number after them: týka sa 39 prípadov
  {U"týka", Case::GENITIVE},     {U"týkajú", Case::GENITIVE},   {U"týkal", Case::GENITIVE},
  {U"týkala", Case::GENITIVE},
  {U"k", Case::DATIVE},          {U"ku", Case::DATIVE},         {U"vďaka", Case::DATIVE},
  {U"kvôli", Case::DATIVE},      {U"proti", Case::DATIVE},      {U"voči", Case::DATIVE},
  {U"napriek", Case::DATIVE},    {U"pre", Case::ACCUSATIVE},    {U"cez", Case::ACCUSATIVE},
  {U"za", Case::ACCUSATIVE},
  {U"s", Case::INSTRUMENTAL},    {U"so", Case::INSTRUMENTAL},   {U"pred", Case::INSTRUMENTAL},
  {U"medzi", Case::INSTRUMENTAL}, {U"pri", Case::LOCATIVE},     {U"po", Case::LOCATIVE},
  {U"v", Case::LOCATIVE},        {U"vo", Case::LOCATIVE},       {U"na", Case::LOCATIVE},
  {U"o", Case::LOCATIVE}
};

// Prepositions which take the accusative as well as the locative: v piatok, na dva roky, o tri body
inline const std::unordered_set<std::u32string> kAccusativePrepositions = {U"v", U"vo", U"na", U"o", U"za"};

// Words for a year before its number, which stays in the nominative: v roku 2014, z roku 1965
inline const std::unordered_set<std::u32string> kYearWords = {U"roku", U"rok", U"roka", U"rokom"};

// Nouns a number counts, which make a year-like number after a preposition a count: do 2000 eur
inline const std::unordered_set<std::u32string> kCountNouns = {
  U"korún", U"ľudí", U"obyvateľov", U"osôb", U"rokov", U"eur", U"hodín", U"minút", U"dní", U"žien", U"detí",
  U"miest", U"áut", U"vozidiel", U"ton", U"kusov", U"strán", U"firiem", U"slov", U"hlasov", U"percent", U"metrov",
  U"kilometrov", U"mužov", U"prípadov", U"bodov"
};

// Endings of nouns a number counts in an oblique plural, which make a year-like number a count: na 1500 kilometroch
inline constexpr std::array<std::u32string_view, 10> kCountEndings = {
  U"ov", U"och", U"ách", U"ach", U"iach", U"ám", U"am", U"iam", U"ami", U"mi"
};

// Singular forms of hodina after a number, which make it an hour (okolo 7 hodiny: siedmej hodiny), with their case
inline const std::unordered_map<std::u32string, Case> kHourNouns = {
  {U"hodiny", Case::GENITIVE}, {U"hodine", Case::LOCATIVE}, {U"hodinu", Case::ACCUSATIVE},
  {U"hodinou", Case::INSTRUMENTAL}
};

// Words after a number which are no noun it counts: 1 + 1 porcia (jeden plus jeden)
inline const std::unordered_set<std::u32string> kNotNouns = {U"plus", U"mínus", U"krát"};

// Words before a clock time written with a dot and no "hod.": o 14.30
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"o", U"v", U"vo", U"od", U"do", U"okolo", U"po", U"pred", U"medzi", U"zhruba", U"asi", U"približne", U"až",
  U"k", U"ku", U"na"
};

// Words after a clock time which name its hour: od 9.00 do 19.00 hodín
inline const std::unordered_set<std::u32string> kHourWords = {U"hodín", U"hodine", U"hodiny", U"hod", U"h"};

// Starts of words of sport, which make a pair of small numbers a score: vyhrali 3-1, prehrala 2:5
inline const Keys kSportWords = {
  U"zápas", U"výhr", U"vyhr", U"prehr", U"porazil", U"remíz", U"gól", U"skór", U"lig", U"futbal", U"hokej",
  U"sezón", U"tím", U"strel", U"polčas", U"tretin", U"setu", U"sety", U"setov", U"setbal", U"turnaj", U"finále",
  U"semifinále", U"play-off", U"extralig", U"víťaz", U"zvíťaz", U"predĺžen", U"penalt", U"nájazd"
};

// Regnal names in the order of Case, with their gender: Karol IV., Karola IV. (Karol Štvrtý, Karola Štvrtého)
inline const std::vector<std::pair<std::u32string_view, Gender>> kRegnalNames = {
  {U"karol karola karolovi karola karolom karolovi", Gender::MASCULINE},
  {U"ján jána jánovi jána jánom jánovi", Gender::MASCULINE},
  {U"pavol pavla pavlovi pavla pavlom pavlovi", Gender::MASCULINE},
  {U"václav václava václavovi václava václavom václavovi", Gender::MASCULINE},
  {U"juraj juraja jurajovi juraja jurajom jurajovi", Gender::MASCULINE},
  {U"ľudovít ľudovíta ľudovítovi ľudovíta ľudovítom ľudovítovi", Gender::MASCULINE},
  {U"henrich henricha henrichovi henricha henrichom henrichovi", Gender::MASCULINE},
  {U"rudolf rudolfa rudolfovi rudolfa rudolfom rudolfovi", Gender::MASCULINE},
  {U"ferdinand ferdinanda ferdinandovi ferdinanda ferdinandom ferdinandovi", Gender::MASCULINE},
  {U"jozef jozefa jozefovi jozefa jozefom jozefovi", Gender::MASCULINE},
  {U"leopold leopolda leopoldovi leopolda leopoldom leopoldovi", Gender::MASCULINE},
  {U"ladislav ladislava ladislavovi ladislava ladislavom ladislavovi", Gender::MASCULINE},
  {U"vladislav vladislava vladislavovi vladislava vladislavom vladislavovi", Gender::MASCULINE},
  {U"boleslav boleslava boleslavovi boleslava boleslavom boleslavovi", Gender::MASCULINE},
  {U"otakar otakara otakarovi otakara otakarom otakarovi", Gender::MASCULINE},
  {U"benedikt benedikta benediktovi benedikta benediktom benediktovi", Gender::MASCULINE},
  {U"pius pia piovi pia piom piovi", Gender::MASCULINE},
  {U"lev leva levovi leva levom levovi", Gender::MASCULINE},
  {U"eduard eduarda eduardovi eduarda eduardom eduardovi", Gender::MASCULINE},
  {U"richard richarda richardovi richarda richardom richardovi", Gender::MASCULINE},
  {U"jakub jakuba jakubovi jakuba jakubom jakubovi", Gender::MASCULINE},
  {U"viliam viliama viliamovi viliama viliamom viliamovi", Gender::MASCULINE},
  {U"fridrich fridricha fridrichovi fridricha fridrichom fridrichovi", Gender::MASCULINE},
  {U"filip filipa filipovi filipa filipom filipovi", Gender::MASCULINE},
  {U"mikuláš mikuláša mikulášovi mikuláša mikulášom mikulášovi", Gender::MASCULINE},
  {U"peter petra petrovi petra petrom petrovi", Gender::MASCULINE},
  {U"ondrej ondreja ondrejovi ondreja ondrejom ondrejovi", Gender::MASCULINE},
  {U"belo belu belovi belu belom belovi", Gender::MASCULINE},
  {U"štefan štefana štefanovi štefana štefanom štefanovi", Gender::MASCULINE},
  {U"žigmund žigmunda žigmundovi žigmunda žigmundom žigmundovi", Gender::MASCULINE},
  {U"matej mateja matejovi mateja matejom matejovi", Gender::MASCULINE},
  {U"gejza gejzu gejzovi gejzu gejzom gejzovi", Gender::MASCULINE},
  {U"alžbeta alžbety alžbete alžbetu alžbetou alžbete", Gender::FEMININE},
  {U"mária márie márii máriu máriou márii", Gender::FEMININE},
  {U"katarína kataríny kataríne katarínu katarínou kataríne", Gender::FEMININE}
};

// Forms of first names common today, after which one letter with a dot is an initial: Ján V., Petra X.
inline const std::unordered_set<std::u32string> kCommonNames = {
  U"ján", U"jána", U"jánovi", U"jánom", U"peter", U"petra", U"petrovi", U"petrom", U"pavol", U"pavla", U"pavlovi",
  U"pavlom", U"juraj", U"juraja", U"jurajovi", U"jurajom", U"jozef", U"jozefa", U"jozefovi", U"jozefom", U"jakub",
  U"jakuba", U"jakubovi", U"jakubom", U"filip", U"filipa", U"filipovi", U"filipom", U"štefan", U"štefana",
  U"štefanovi", U"štefanom", U"mária", U"márie", U"márii", U"máriu", U"máriou", U"katarína", U"kataríny",
  U"kataríne", U"katarínu", U"katarínou", U"mikuláš", U"mikuláša", U"mikulášovi", U"mikulášom"
};

// kapitola IV: a noun numbered by a Roman numeral after it, read as a cardinal
inline const std::unordered_set<std::u32string> kRomanBefore = {
  U"kapitola", U"kapitoly", U"diel", U"dielu", U"časť", U"časti", U"ročník", U"trieda", U"triedy", U"etapa", U"fáza",
  U"model", U"modelu", U"bratislava", U"bratislave", U"bratislavy", U"košice", U"košiciach"
};

// --- Notation: how numbers are written ---

// What an amount is counted by after a slash: 50 €/kg päťdesiat eur za kilogram
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"h", U"za hodinu"}, {U"hod.", U"za hodinu"}, {U"kg", U"za kilogram"}, {U"ks", U"za kus"}, {U"l", U"za liter"},
  {U"m²", U"za štvorcový meter"}, {U"m2", U"za štvorcový meter"}, {U"m³", U"za kubický meter"},
  {U"m3", U"za kubický meter"}, {U"os.", U"za osobu"},
  {U"s", U"za sekundu"}, {U"min", U"za minútu"}, {U"mes.", U"mesačne"},
  {U"rok", U"ročne"}, {U"deň", U"za deň"}, {U"km", U"za kilometer"}, {U"kWh", U"za kilowatthodinu"},
  {U"MWh", U"za megawatthodinu"}, {U"EUR", U"za euro"}, {U"€", U"za euro"}, {U"USD", U"za dolár"}
};

inline const Notation kNotation = {
  .group_separators = U"   .", .decimal_separators = U",.", .time_separators = U":.",
  .time_suffixes = {U"hod.", U"hod", U"h"}, .currencies = keys_of(kCurrencies), .scales = keys_of(kScales),
  .units = keys_of(kUnits), .fractions = true, .per = kPer,
  .code_cues = {U"číslo", U"čísla", U"čísle", U"číslom", U"číslu", U"id"},
  .duration_cues = {U"trv"},
  .minute_words = {U"minút", U"minúty", U"minútach", U"min"},
  .versions = {U"verzia", U"verzie", U"verziu", U"verzii"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2:1, -5, 2 + 2, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"bodka", .dot = U"bodka", .range = U" až ", .by = U"krát", .score = U" ", .minus = U"mínus",
  .plus = U"plus", .fraction = U" a ", .half = U" a pol", .rating = U"z",
  .between = {{U"medzi", U" a "}}
};

// 28.10.2024, 28. 10. 2024, 1. 5.: the year may be left out after a closing dot
inline const DateFormat kDateFormat = {
  .separators = U".", .boundaries = U".,", .year_required = false, .closing_separator = true, .spaced = true
};

// 0905 123 456 and 905 123 456 after a word of kPhoneWords
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{4, 4}, {3, 3}, {3, 3}}, .separators = U" ", .boundaries = U"", .closing = U""},
  {.groups = {{3, 3}, {3, 3}, {3, 3}}, .separators = U" ", .boundaries = U"", .closing = U""}
};

// Words before a phone number written with spaces, which else reads as a count: telefón 0905 123 456
inline const std::unordered_set<std::u32string> kPhoneWords = {
  U"telefón", U"telefónu", U"telefónne", U"telefónnom", U"číslo", U"čísle", U"čísla", U"linka", U"linky", U"linke",
  U"linku", U"infolinka", U"infolinky", U"infolinke", U"infolinku", U"mobil", U"mobilu", U"volajte", U"zavolajte",
  U"sms", U"whatsapp", U"kontakt"
};

// 2020 r.: a year with "roku" after it
inline const Keys kYearSuffixes = {U"r."};
inline const SuffixFormat kYearFormat = {.space = true, .sentence_dot = true};

// 1980s, '80s: osemdesiate roky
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

// The words before § that put it in the genitive: podľa § 5, v zmysle § 5, ustanovenia § 5 (paragrafu)
inline const std::unordered_set<std::u32string> kParagraphGenitive = {
  U"podľa", U"z",  U"zo", U"do", U"od", U"u",   U"v",     U"vo",      U"o",      U"na",    U"po",
  U"pri",   U"k",  U"ku", U"bez", U"okrem", U"vrátane", U"zmysle", U"ustanovenia"
};

// § in the case of the preposition before it: podľa § 5 (paragrafu), s § 5 (paragrafom)
inline const std::vector<Reading> kParagraph = {
  {U"paragrafu", ::verbalis::text::after_any(kParagraphGenitive)},
  {U"paragrafom", ::verbalis::text::after_any({U"s", U"so", U"pred", U"nad", U"pod", U"medzi"})},
  {U"paragraf"}
};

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
  {U"&", {U"a"}},             {U"+", {U"plus"}},            {U"=", {U"rovná sa"}},   {U"%", {U"percent"}},
  {U"°", {U"stupňov"}},       {U"@", {U"zavináč"}},         {U"§", kParagraph},     {U"×", {U"krát"}}, {U"÷", {U"delené"}},
  {U"€", {U"eur"}},           {U"$", {U"dolárov"}},         {U"£", {U"libier"}},     {U"²", {U"na druhú"}},
  {U"³", {U"na tretiu"}},     {U"π", {U"pí"}},              {U"±", {U"plus mínus"}}, {U"+/-", {U"plus mínus"}},
  {U"‰", {U"promile"}},       {U"½", {U"polovica"}},        {U"Kč", {U"korún"}},
  // Per unit after a word: osôb/km²
  {U"/km²", {U"na kilometer štvorcový"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"menšie ako", compares_name}, {U"menej ako", before_value}}},
  {U">", {{U"väčšie ako", compares_name}, {U"viac ako", before_value}}},
  {U"≤", {{U"menšie alebo rovné", compares_name}, {U"najviac", before_value}}},
  {U"≥", {{U"väčšie alebo rovné", compares_name}, {U"najmenej", before_value}}},
  {U"~", {{U"približne", before_value}}},
  {U"≈", {{U"približne", before_value}}},
  // Only between numbers: B*256, 15*$50
  {U"*", {{U"krát", between_numbers}}}
};

// The readings of an abbreviation which mostly ends a sentence, with its dot when a capitalized word follows: atď. Potom
inline std::vector<Reading> closing(std::u32string words) {
  return {{words + U".", before_name}, {words}};
}

// The word after it ends with one of given endings (lowercase): sv. Martina
inline Condition before_ending(std::vector<std::u32string> endings) {
  return [endings = std::move(endings)](const Context& context) {
    std::u32string next = ::verbalis::text::strings::to_lower(context.after());
    return std::ranges::any_of(endings, [&next](const auto& ending) { return next.ends_with(ending); });
  };
}

// The form of takzvaný agreeing with the words after it: tzv. migračných centier (takzvaných), tzv. sivú zónu
// (takzvanú), v tzv. Bielom dome (takzvanom); takzvane when they don't say
inline std::u32string so_called(const Context& context) {
  static const std::vector<std::pair<std::u32string_view, std::u32string_view>> adjectives = {
    {U"ých", U"ých"}, {U"ych", U"ých"}, {U"ích", U"ých"}, {U"ými", U"ými"}, {U"ymi", U"ými"}, {U"ími", U"ými"},
    {U"ého", U"ého"}, {U"eho", U"ého"}, {U"ému", U"ému"}, {U"emu", U"ému"}, {U"ým", U"ým"}, {U"ym", U"ým"},
    {U"ím", U"ým"}, {U"ej", U"ej"}, {U"ou", U"ou"}, {U"iu", U"ú"}, {U"ú", U"ú"}, {U"á", U"á"}, {U"é", U"é"},
    {U"ý", U"ý"}
  };
  std::u32string written = context.after(), next = ::verbalis::text::strings::to_lower(written);
  std::u32string before = context.before();
  // A text cut after tzv.: takzvaný, or takzvaných after a genitive plural (jedným zo symbolov tzv.), takzvaného after
  // a noun in the genitive or locative (porušenia, zavedení, príležitosti, začiatku tzv.), takzvaným after an
  // instrumental or stať sa (uznávaným tzv., stal sa tzv.)
  if (written.empty()) {
    bool plural = before == U"z" || before == U"zo" || before.ends_with(U"ov") || before.ends_with(U"ich") ||
                  before.ends_with(U"ých");
    bool genitive = before.ends_with(U"ia") || before.ends_with(U"í") || before.ends_with(U"ti") ||
                    before.ends_with(U"ku");
    bool instrumental = before.ends_with(U"ým") || before.starts_with(U"stal");
    return plural ? U"takzvaných" : genitive ? U"takzvaného" : instrumental ? U"takzvaným" : U"takzvaný";
  }
  if (next.size() < 3) {
    return U"takzvane";
  }
  // v tzv. sivom pásme: -om after a preposition of place is an adjective's locative, else a noun's instrumental
  if (next.ends_with(U"om")) {
    bool place = before == U"v" || before == U"vo" || before == U"na" || before == U"o" || before == U"po" ||
                 before == U"pri";
    return place ? U"takzvanom" : U"takzvaným";
  }
  for (const auto& [ending, form] : adjectives) {
    if (next.ends_with(ending)) {
      return U"takzvan" + std::u32string(form);
    }
  }
  if (::verbalis::text::unicode::isupper(written[0])) {
    return U"takzvaný"; // tzv. Solana Seeker
  }
  // A short word is no noun it agrees with: tzv. pre všetkých, tzv. male to female
  if (next.size() < 5 && !next.ends_with(U'í')) {
    return U"takzvane";
  }
  // A soft adjective says nothing of its gender: the noun after it does (tzv. cudzí kapitál)
  if (next.ends_with(U'í') && context.after(2).size() >= 3) {
    next = ::verbalis::text::strings::to_lower(context.after(2));
  }
  if (next.ends_with(U"ov")) {
    return U"takzvaných"; // tzv. migrantov
  }
  char32_t last = next.back();
  bool to = before == U"k" || before == U"ku";
  return last == U'a'                 ? U"takzvaná" :
         last == U'u'                 ? (to ? U"takzvanému" : U"takzvanú") :
         ::verbalis::text::strings::contains(std::u32string_view(U"oeyi"), last) ? U"takzvané" :
                                        U"takzvaný";
}

// The readings of tzv.: each form when so_called gives it, capitalized after a capital T
inline std::vector<Reading> so_called_readings(bool capital) {
  std::vector<Reading> readings;
  for (std::u32string_view ending :
       {U"ý", U"á", U"é", U"ého", U"ému", U"om", U"ým", U"ou", U"ú", U"ej", U"ých", U"ými"}) {
    std::u32string form = U"takzvan" + std::u32string(ending);
    readings.emplace_back((capital ? U"T" : U"t") + form.substr(1),
                          [form](const Context& context) { return so_called(context) == form; });
  }
  readings.emplace_back(capital ? U"Takzvane" : U"takzvane");
  return readings;
}

// After a number: zákon č. 25/2006 Z. z.
inline bool after_number(const Context& context) {
  std::u32string before = context.before();
  return !before.empty() && ::verbalis::text::unicode::isdigit(before.back());
}

// Saints whose names end with -a in the nominative (sv. Anna), unlike the genitive of the others (sv. Martina)
inline const std::unordered_set<std::u32string> kFemaleSaints = {
  U"anna", U"ľudmila", U"alžbeta", U"katarína", U"barbora", U"mária", U"margita", U"klára", U"terézia", U"agáta",
  U"helena", U"monika", U"veronika", U"magdaléna", U"zdislava"
};

inline const std::vector<Reading> kSaint = {
  {U"svätá", [](const Context& context) {
     return kFemaleSaints.contains(::verbalis::text::strings::to_lower(context.after()));
   }},
  {U"svätému", before_ending({U"ovi"})},
  {U"svätým", before_ending({U"om"})},
  {U"svätou", before_ending({U"ou"})},
  {U"svätej", before_ending({U"y", U"e", U"i"})},
  {U"svätého", before_ending({U"a"})},
  // A text cut after sv. (obraz sv.): the readers guess the genitive
  {U"svätého", [](const Context& context) { return context.after().empty(); }},
  {U"svätú", before_ending({U"u"})},
  {U"svätý"}
};

// A text cut after a paragraph's number (§ 2 ods., § 19 zák.): the readers read the genitive (odseku, zákona)
// A lettered item of a law: písm. a)
inline bool before_item(const Context& context) {
  std::u32string_view tail = context.tail();
  size_t letter = tail.find_first_not_of(U' ');
  return letter != std::u32string_view::npos && letter + 1 < tail.size() &&
         ::verbalis::text::unicode::islower(tail[letter]) && tail[letter + 1] == U')';
}

inline bool cut_after_paragraph(const Context& context) {
  std::u32string number = context.before();
  return context.after().empty() && !number.empty() && context.head().ends_with(U"§ " + number + U" ");
}

// ods. after a paragraph in the genitive: podľa § 86 ods. 2 (paragrafu osemdesiatšesť odseku dva)
inline bool after_genitive_paragraph(const Context& context) {
  std::u32string_view head = context.head();
  size_t mark = head.rfind(U'§');
  std::u32string_view number = mark == std::u32string_view::npos ? U"" : head.substr(mark + 1);
  if (!std::ranges::any_of(number, ::verbalis::text::unicode::isdigit) ||
      !std::ranges::all_of(number, [](char32_t c) { return c == U' ' || ::verbalis::text::unicode::isdigit(c); })) {
    return false;
  }
  std::u32string_view rest = head.substr(0, mark);
  rest = rest.substr(0, rest.find_last_not_of(U' ') + 1);
  rest = rest.substr(rest.find_last_of(U' ') + 1);
  return kParagraphGenitive.contains(::verbalis::text::strings::to_lower(rest));
}

// The form of storočie that stor. after an ordinal takes, from the word before the ordinal (past a coordinated one: v
// 8. a 9. stor.): v 6. stor. (storočí), zo 7. stor. and z konca 17. stor. (storočia), (17. stor. (storočie)
inline std::u32string century(const Context& context) {
  static const std::array<std::u32string_view, 6> forms = {U"storočie", U"storočia", U"storočiu",
                                                            U"storočie", U"storočím",  U"storočí"};
  std::u32string ordinal = context.before();
  if (ordinal.empty() || !std::ranges::all_of(ordinal, ::verbalis::text::unicode::isdigit)) {
    return U"";
  }
  size_t k = context.before(2) == U"a" || context.before(2) == U"až" ? 4 : 2;
  auto words = ::verbalis::text::last_words(context.head(), k);
  if (words.size() < k || words[words.size() + 1 - k].starts_with(U'(')) {
    return std::u32string(forms[0]);
  }
  std::u32string word = context.before(k);
  if (word == U"v" || word == U"vo" || word == U"na" || word == U"o" || word == U"po" || word == U"pri") {
    return std::u32string(forms[5]);
  }
  auto it = kPrepositionCases.find(word);
  return std::u32string(forms[static_cast<size_t>(it == kPrepositionCases.end() ? Case::GENITIVE : it->second)]);
}

// st. only after an ordinal (18. st.), as 4 st. is degrees
inline std::vector<Reading> century_readings(bool ordinal = false) {
  std::vector<Reading> readings;
  for (std::u32string_view form : {U"storočie", U"storočia", U"storočiu", U"storočím", U"storočí"}) {
    readings.emplace_back(std::u32string(form), [form, ordinal](const Context& context) {
      std::u32string_view head = context.head();
      head = head.substr(0, head.find_last_not_of(U' ') + 1);
      return century(context) == form && (!ordinal || head.ends_with(U'.'));
    });
  }
  return readings;
}

// s. after a number of pages, before ISBN or the next entry of a list: 404 s. ISBN (štyristoštyri strán), 4 s. *
inline std::u32string pages(const Context& context) {
  std::u32string number = context.before();
  std::u32string_view tail = context.tail();
  tail.remove_prefix(std::min(tail.find_first_not_of(U' '), tail.size()));
  if (number.empty() || number.size() > 6 || !std::ranges::all_of(number, ::verbalis::text::unicode::isdigit) ||
      !(tail.starts_with(U'*') || context.after() == U"ISBN")) {
    return U"";
  }
  uint64_t n = std::stoull(std::string(number.begin(), number.end()));
  return n == 1 ? U"strana" : n >= 2 && n <= 4 ? U"strany" : U"strán";
}

inline std::vector<Reading> page_readings() {
  std::vector<Reading> readings;
  for (std::u32string_view form : {U"strana", U"strany", U"strán"}) {
    readings.emplace_back(std::u32string(form), [form](const Context& context) { return pages(context) == form; });
  }
  return readings;
}

inline const Terms kTerms = {
  .abbreviations = {
    {U"#", {{U"číslo", before_number}}},
    {U"No.", {{U"číslo", before_number}}},
    // Before a number only: č. 5
    {U"č.", {{U"číslo", before_number}}},
    {U"Č.", {{U"Číslo", before_number}}},
    {U"str.", {{U"strana", before_number}}},
    {U"s.", [] {
       auto readings = page_readings();
       readings.emplace_back(U"strana", before_number);
       return readings;
     }()},
    {U"s", page_readings()},
    {U"ods.", {{U"odseku", cut_after_paragraph}, {U"odseku", after_genitive_paragraph}, {U"odsek", before_number}}},
    {U"zák.", {{U"zákona", cut_after_paragraph}}},
    {U"písm.", {{U"písmeno", before_name}, {U"písmeno", before_item}}},
    {U"r.", {{U"roku", before_number}}},
    // After an ordinal: 19. stor.
    {U"stor.", century_readings()},
    {U"st.", century_readings(true)},
    // Before a name: Ing. Novák, sv. Martina
    {U"Ing.", {{U"inžinier", before_name}, {U"inžinier"}}},
    {U"Mgr.", {{U"magister", before_name}}},
    {U"MUDr.", {{U"doktor", before_name}}},
    {U"JUDr.", {{U"doktor", before_name}}},
    {U"PhDr.", {{U"doktor", before_name}}},
    {U"RNDr.", {{U"doktor", before_name}}},
    {U"MVDr.", {{U"doktor", before_name}}},
    {U"PaedDr.", {{U"doktor", before_name}}},
    {U"Bc.", {{U"bakalár", before_name}}},
    {U"doc.", {{U"docent", before_name}}},
    {U"prof.", {{U"profesor", before_name}}},
    {U"Prof.", {{U"Profesor", before_name}}},
    {U"sv.", kSaint},
    {U"ul.", {U"ulica"}},
    {U"nám.", {U"námestie"}},
    {U"tel.", {U"telefón"}},
    // Anywhere
    {U"napr.", {U"napríklad"}},
    {U"Napr.", {U"Napríklad"}},
    {U"tj.", {U"to jest"}},
    {U"t. j.", {U"to jest"}},
    {U"tzn.", {U"to znamená"}},
    {U"tzv.", so_called_readings(false)},
    {U"Tzv.", so_called_readings(true)},
    {U"Z. z.", {{U"Zbierky zákonov", after_number}}},
    {U"Z.z.", {{U"Zbierky zákonov", after_number}}},
    {U"p. a.", {U"ročne"}},
    // za MWh: a unit without a number
    {U"MWh", {{U"megawatthodinu", ::verbalis::text::after_any({U"za", U"na"})}}},
    {U"kWh", {{U"kilowatthodinu", ::verbalis::text::after_any({U"za", U"na"})}}},
    // bol /h: a unit whose number was lost
    {U"/h", {U"za hodinu"}},
    {U"/s", {U"za sekundu"}},
    {U"atď.", closing(U"a tak ďalej")},
    {U"a pod.", closing(U"a podobne")},
    {U"resp.", {U"respektíve"}},
    {U"popr.", {U"poprípade"}},
    {U"príp.", {U"prípadne"}},
    {U"vrát.", {U"vrátane"}},
    {U"cca", {U"približne"}},
    {U"cca.", {U"približne"}},
    {U"Cca", {U"Približne"}},
    {U"Cca.", {U"Približne"}},
    {U"vs.", {U"versus"}},
    {U"SEČ", {U"stredoeurópskeho času"}},
    {U"SELČ", {U"stredoeurópskeho letného času"}},
    {U"pozn. red.", {U"poznámka redakcie"}},
    {U"pozn.", {U"poznámka"}},
    {U"pred n. l.", closing(U"pred naším letopočtom")},
    {U"pr. n. l.", closing(U"pred naším letopočtom")},
    {U"n. l.", closing(U"nášho letopočtu")},
    {U"pred Kr.", closing(U"pred Kristom")},
    {U"pr. Kr.", closing(U"pred Kristom")},
    {U"vyd.", {U"vydanie"}},
    {U"Vyd.", {U"Vydanie"}},
    {U"obj.", {U"objemových"}},
    {U"s. str.", {U"sensu stricto"}},
    {U"j. g. š.", closing(U"južnej geografickej šírky")},
    {U"s. g. š.", closing(U"severnej geografickej šírky")},
    {U"v. g. d.", closing(U"východnej geografickej dĺžky")},
    {U"z. g. d.", closing(U"západnej geografickej dĺžky")},
    {U"j.g.š.", closing(U"južnej geografickej šírky")},
    {U"s.g.š.", closing(U"severnej geografickej šírky")},
    {U"v.g.d.", closing(U"východnej geografickej dĺžky")},
    {U"z.g.d.", closing(U"západnej geografickej dĺžky")},
    {U"jzš.", closing(U"južnej zemepisnej šírky")},
    {U"szš.", closing(U"severnej zemepisnej šírky")},
    {U"vzd.", closing(U"východnej zemepisnej dĺžky")},
    {U"zzd.", closing(U"západnej zemepisnej dĺžky")},
    {U"po Kr.", closing(U"po Kristovi")},
    {U"a. s.", closing(U"akciová spoločnosť")},
    {U"s. r. o.", closing(U"spoločnosť s ručením obmedzeným")},
    {U"spol. s r. o.", closing(U"spoločnosť s ručením obmedzeným")},
  },
  .web = {.dot = U"bodka", .at = U"zavináč", .slash = U"lomka", .hyphen = U"pomlčka", .underscore = U"podčiarkovník", .backslash = U"spätná lomka", .colon = U"dvojbodka", .tilde = U"tilda",
          .digits = {U"nula", U"jeden", U"dva", U"tri", U"štyri", U"päť", U"šesť", U"sedem", U"osem", U"deväť"},
          .domains = {U"sk", U"cz"}},
  .closing = {U"atď.", U"a pod.", U"pred n. l.", U"pr. n. l.", U"n. l.", U"pred Kr.", U"pr. Kr.", U"po Kr.", U"a. s.",
              U"s. r. o.", U"spol. s r. o.", U"j. g. š.", U"s. g. š.", U"v. g. d.", U"z. g. d.", U"j.g.š.", U"s.g.š.",
              U"v.g.d.", U"z.g.d.", U"jzš.", U"szš.", U"vzd.", U"zzd."}
};

} // namespace verbalis::languages::sk
