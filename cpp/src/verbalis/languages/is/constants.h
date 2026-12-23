#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/scan.h>
#include <verbalis/text/strings.h>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::is {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::text::Keys;

// The numbers below 20 as said on their own, in the neuter: eitt, tvö, þrjú, fjögur
inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"núll", U"eitt",   U"tvö",   U"þrjú",     U"fjögur",   U"fimm",     U"sex",    U"sjö",     U"átta",  U"níu",
  U"tíu",  U"ellefu", U"tólf",  U"þrettán",  U"fjórtán",  U"fimmtán",  U"sextán", U"sautján", U"átján", U"nítján"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"tuttugu", U"þrjátíu", U"fjörutíu", U"fimmtíu", U"sextíu", U"sjötíu", U"áttatíu", U"níutíu"
};

// 1 to 4 by case (as Case: nominative, genitive, dative, accusative) and gender (masculine, feminine, neuter)
inline constexpr std::array<std::array<std::array<std::u32string_view, 3>, 4>, 4> kInflected = {{
  {{{U"einn", U"ein", U"eitt"}, {U"eins", U"einnar", U"eins"}, {U"einum", U"einni", U"einu"}, {U"einn", U"eina", U"eitt"}}},
  {{{U"tveir", U"tvær", U"tvö"}, {U"tveggja", U"tveggja", U"tveggja"}, {U"tveimur", U"tveimur", U"tveimur"}, {U"tvo", U"tvær", U"tvö"}}},
  {{{U"þrír", U"þrjár", U"þrjú"}, {U"þriggja", U"þriggja", U"þriggja"}, {U"þremur", U"þremur", U"þremur"}, {U"þrjá", U"þrjár", U"þrjú"}}},
  {{{U"fjórir", U"fjórar", U"fjögur"}, {U"fjögurra", U"fjögurra", U"fjögurra"}, {U"fjórum", U"fjórum", U"fjórum"}, {U"fjóra", U"fjórar", U"fjögur"}}},
}};

// hálfur by case and gender, as kInflected: tveir og hálfur, tvo og hálfan
inline constexpr std::array<std::array<std::u32string_view, 3>, 4> kHalf = {{
  {U"hálfur", U"hálf", U"hálft"}, {U"hálfs", U"hálfrar", U"hálfs"}, {U"hálfum", U"hálfri", U"hálfu"},
  {U"hálfan", U"hálfa", U"hálft"},
}};

// The stems of the ordinals below 20 and of the tens, which take the weak endings: fyrst-i, þriðj-a, tuttugast-a.
// 2 is annar, strong (kAnnar).
inline constexpr std::array<std::u32string_view, 20> kOrdinalStems = {
  U"núllt",   U"fyrst",    U"",         U"þriðj",    U"fjórð",    U"fimmt",   U"sjött",    U"sjöund",  U"áttund",  U"níund",
  U"tíund",   U"elleft",   U"tólft",    U"þrettánd", U"fjórtánd", U"fimmtánd", U"sextánd", U"sautjánd", U"átjánd", U"nítjánd"
};

inline constexpr std::array<std::u32string_view, 10> kOrdinalTens = {
  U"", U"", U"tuttugast", U"þrítugast", U"fertugast", U"fimmtugast", U"sextugast", U"sjötugast", U"áttugast", U"nítugast"
};

// annar by case and gender, as kInflected
inline constexpr std::array<std::array<std::u32string_view, 3>, 4> kAnnar = {{
  {U"annar", U"önnur", U"annað"}, {U"annars", U"annarrar", U"annars"}, {U"öðrum", U"annarri", U"öðru"},
  {U"annan", U"aðra", U"annað"},
}};

inline const std::vector<std::u32string> kMonths = {
  U"janúar", U"febrúar", U"mars",      U"apríl",   U"maí",      U"júní",
  U"júlí",   U"ágúst",   U"september", U"október", U"nóvember", U"desember"
};

// A noun a number counts: its gender, and its forms in the singular, then the plural, each by Case (nominative,
// genitive, dative, accusative). A number agrees with it: tveir dagar, tvær krónur, tvö ár.
struct Noun {
  Gender gender;
  std::array<std::u32string_view, 8> forms;
};

using enum Gender;

inline constexpr Noun kMetre = {MASCULINE, {U"metri", U"metra", U"metra", U"metra", U"metrar", U"metra", U"metrum", U"metra"}};
inline constexpr Noun kKilometre = {MASCULINE, {U"kílómetri", U"kílómetra", U"kílómetra", U"kílómetra", U"kílómetrar", U"kílómetra", U"kílómetrum", U"kílómetra"}};
inline constexpr Noun kCentimetre = {MASCULINE, {U"sentímetri", U"sentímetra", U"sentímetra", U"sentímetra", U"sentímetrar", U"sentímetra", U"sentímetrum", U"sentímetra"}};
inline constexpr Noun kMillimetre = {MASCULINE, {U"millimetri", U"millimetra", U"millimetra", U"millimetra", U"millimetrar", U"millimetra", U"millimetrum", U"millimetra"}};
inline constexpr Noun kSquareMetre = {MASCULINE, {U"fermetri", U"fermetra", U"fermetra", U"fermetra", U"fermetrar", U"fermetra", U"fermetrum", U"fermetra"}};
inline constexpr Noun kSquareKilometre = {MASCULINE, {U"ferkílómetri", U"ferkílómetra", U"ferkílómetra", U"ferkílómetra", U"ferkílómetrar", U"ferkílómetra", U"ferkílómetrum", U"ferkílómetra"}};
inline constexpr Noun kHectare = {MASCULINE, {U"hektari", U"hektara", U"hektara", U"hektara", U"hektarar", U"hektara", U"hekturum", U"hektara"}};
inline constexpr Noun kLitre = {MASCULINE, {U"lítri", U"lítra", U"lítra", U"lítra", U"lítrar", U"lítra", U"lítrum", U"lítra"}};
inline constexpr Noun kMillilitre = {MASCULINE, {U"millilítri", U"millilítra", U"millilítra", U"millilítra", U"millilítrar", U"millilítra", U"millilítrum", U"millilítra"}};
inline constexpr Noun kKilo = {NEUTER, {U"kíló", U"kílós", U"kílói", U"kíló", U"kíló", U"kílóa", U"kílóum", U"kíló"}};
inline constexpr Noun kGram = {NEUTER, {U"gramm", U"gramms", U"grammi", U"gramm", U"grömm", U"gramma", U"grömmum", U"grömm"}};
inline constexpr Noun kTonne = {NEUTER, {U"tonn", U"tonns", U"tonni", U"tonn", U"tonn", U"tonna", U"tonnum", U"tonn"}};
inline constexpr Noun kDegree = {FEMININE, {U"gráða", U"gráðu", U"gráðu", U"gráðu", U"gráður", U"gráða", U"gráðum", U"gráður"}};
inline constexpr Noun kHour = {FEMININE, {U"klukkustund", U"klukkustundar", U"klukkustund", U"klukkustund", U"klukkustundir", U"klukkustunda", U"klukkustundum", U"klukkustundir"}};
inline constexpr Noun kMinute = {FEMININE, {U"mínúta", U"mínútu", U"mínútu", U"mínútu", U"mínútur", U"mínútna", U"mínútum", U"mínútur"}};
inline constexpr Noun kSecondNoun = {FEMININE, {U"sekúnda", U"sekúndu", U"sekúndu", U"sekúndu", U"sekúndur", U"sekúndna", U"sekúndum", U"sekúndur"}};
inline constexpr Noun kWatt = {NEUTER, {U"vatt", U"vatts", U"vatti", U"vatt", U"vött", U"vatta", U"vöttum", U"vött"}};
inline constexpr Noun kMillibar = {NEUTER, {U"millibar", U"millibars", U"millibari", U"millibar", U"millibör", U"millibara", U"millibörum", U"millibör"}};
inline constexpr Noun kKilowatt = {NEUTER, {U"kílóvatt", U"kílóvatts", U"kílóvatti", U"kílóvatt", U"kílóvött", U"kílóvatta", U"kílóvöttum", U"kílóvött"}};
inline constexpr Noun kMegawatt = {NEUTER, {U"megavatt", U"megavatts", U"megavatti", U"megavatt", U"megavött", U"megavatta", U"megavöttum", U"megavött"}};
inline constexpr Noun kMilligram = {NEUTER, {U"milligramm", U"milligramms", U"milligrammi", U"milligramm", U"milligrömm", U"milligramma", U"milligrömmum", U"milligrömm"}};
inline constexpr Noun kKilowattHour = {FEMININE, {U"kílóvattstund", U"kílóvattstundar", U"kílóvattstund", U"kílóvattstund", U"kílóvattstundir", U"kílóvattstunda", U"kílóvattstundum", U"kílóvattstundir"}};
inline constexpr Noun kTeaspoon = {FEMININE, {U"teskeið", U"teskeiðar", U"teskeið", U"teskeið", U"teskeiðar", U"teskeiða", U"teskeiðum", U"teskeiðar"}};
inline constexpr Noun kTerawattHour = {FEMININE, {U"teravattstund", U"teravattstundar", U"teravattstund", U"teravattstund", U"teravattstundir", U"teravattstunda", U"teravattstundum", U"teravattstundir"}};
inline constexpr Noun kMillivolt = {NEUTER, {U"millivolt", U"millivolts", U"millivolti", U"millivolt", U"millivolt", U"millivolta", U"millivoltum", U"millivolt"}};
inline constexpr Noun kMicrosiemensPerCm = {NEUTER, {U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra", U"míkrósíemens á sentímetra"}};
inline constexpr Noun kNewtonMetre = {MASCULINE, {U"njútonmetri", U"njútonmetra", U"njútonmetra", U"njútonmetra", U"njútonmetrar", U"njútonmetra", U"njútonmetrum", U"njútonmetra"}};
inline constexpr Noun kGigawattHour = {FEMININE, {U"gígavattstund", U"gígavattstundar", U"gígavattstund", U"gígavattstund", U"gígavattstundir", U"gígavattstunda", U"gígavattstundum", U"gígavattstundir"}};
inline constexpr Noun kAtmosphere = {FEMININE, {U"loftþyngd", U"loftþyngdar", U"loftþyngd", U"loftþyngd", U"loftþyngdir", U"loftþyngda", U"loftþyngdum", U"loftþyngdir"}};
inline constexpr Noun kYard = {NEUTER, {U"yard", U"yards", U"yardi", U"yard", U"yard", U"yarda", U"yördum", U"yard"}};
inline constexpr Noun kKelvin = {NEUTER, {U"kelvin", U"kelvins", U"kelvini", U"kelvin", U"kelvin", U"kelvina", U"kelvinum", U"kelvin"}};
inline constexpr Noun kGigabitPerSecond = {NEUTER, {U"gígabit á sekúndu", U"gígabits á sekúndu", U"gígabiti á sekúndu", U"gígabit á sekúndu", U"gígabit á sekúndu", U"gígabita á sekúndu", U"gígabitum á sekúndu", U"gígabit á sekúndu"}};
inline constexpr Noun kPage = {FEMININE, {U"síða", U"síðu", U"síðu", U"síðu", U"síður", U"síðna", U"síðum", U"síður"}};
inline constexpr Noun kQuarter = {MASCULINE, {U"fjórðungur", U"fjórðungs", U"fjórðungi", U"fjórðung", U"fjórðungar", U"fjórðunga", U"fjórðungum", U"fjórðunga"}};
inline constexpr Noun kPercent = {NEUTER, {U"prósent", U"prósents", U"prósenti", U"prósent", U"prósent", U"prósenta", U"prósentum", U"prósent"}};
inline constexpr Noun kKrona = {FEMININE, {U"króna", U"krónu", U"krónu", U"krónu", U"krónur", U"króna", U"krónum", U"krónur"}};
inline constexpr Noun kEuro = {FEMININE, {U"evra", U"evru", U"evru", U"evru", U"evrur", U"evra", U"evrum", U"evrur"}};
inline constexpr Noun kDollar = {MASCULINE, {U"dollari", U"dollars", U"dollara", U"dollara", U"dollarar", U"dollara", U"dollurum", U"dollara"}};
inline constexpr Noun kUsDollar = {MASCULINE, {U"bandaríkjadalur", U"bandaríkjadals", U"bandaríkjadal", U"bandaríkjadal", U"bandaríkjadalir", U"bandaríkjadala", U"bandaríkjadölum", U"bandaríkjadali"}};
inline constexpr Noun kPound = {NEUTER, {U"pund", U"punds", U"pundi", U"pund", U"pund", U"punda", U"pundum", U"pund"}};
inline constexpr Noun kThousand = {NEUTER, {U"þúsund", U"þúsunds", U"þúsundi", U"þúsund", U"þúsund", U"þúsunda", U"þúsundum", U"þúsund"}};
inline constexpr Noun kMillion = {FEMININE, {U"milljón", U"milljónar", U"milljón", U"milljón", U"milljónir", U"milljóna", U"milljónum", U"milljónir"}};
inline constexpr Noun kBillion = {FEMININE, {U"billjón", U"billjónar", U"billjón", U"billjón", U"billjónir", U"billjóna", U"billjónum", U"billjónir"}};
inline constexpr Noun kMilliard = {MASCULINE, {U"milljarður", U"milljarðs", U"milljarði", U"milljarð", U"milljarðar", U"milljarða", U"milljörðum", U"milljarða"}};

// Nouns which often follow a number, besides the units, currencies and scales: their gender and case decide the
// number's form (tveimur dögum, þrjár vikur)
inline const std::vector<Noun> kNouns = {
  // nouns from is.jsonl: begin
  {MASCULINE, {U"biti", U"bita", U"bita", U"bita", U"bitar", U"bita", U"bitum", U"bita"}},
  {MASCULINE, {U"bær", U"bæjar", U"bæ", U"bæ", U"bæir", U"bæja", U"bæjum", U"bæi"}},
  {MASCULINE, {U"bíll", U"bíls", U"bíl", U"bíl", U"bílar", U"bíla", U"bílum", U"bíla"}},
  {MASCULINE, {U"dagur", U"dags", U"degi", U"dag", U"dagar", U"daga", U"dögum", U"daga"}},
  {MASCULINE, {U"dalur", U"dals", U"dal", U"dal", U"dalir", U"dala", U"dölum", U"dali"}},
  {MASCULINE, {U"einstaklingur", U"einstaklings", U"einstaklingi", U"einstakling", U"einstaklingar", U"einstaklinga", U"einstaklingum", U"einstaklinga"}},
  {MASCULINE, {U"eyrir", U"eyris", U"eyri", U"eyri", U"aurar", U"aura", U"aurum", U"aura"}},
  {MASCULINE, {U"farþegi", U"farþega", U"farþega", U"farþega", U"farþegar", U"farþega", U"farþegum", U"farþega"}},
  {MASCULINE, {U"fiskur", U"fisks", U"fiski", U"fisk", U"fiskar", U"fiska", U"fiskum", U"fiska"}},
  {MASCULINE, {U"fugl", U"fugls", U"fugli", U"fugl", U"fuglar", U"fugla", U"fuglum", U"fugla"}},
  {MASCULINE, {U"fulltrúi", U"fulltrúa", U"fulltrúa", U"fulltrúa", U"fulltrúar", U"fulltrúa", U"fulltrúum", U"fulltrúa"}},
  {MASCULINE, {U"félagsmaður", U"félagsmanns", U"félagsmanni", U"félagsmann", U"félagsmenn", U"félagsmanna", U"félagsmönnum", U"félagsmenn"}},
  {MASCULINE, {U"gestur", U"gests", U"gesti", U"gest", U"gestir", U"gesta", U"gestum", U"gesti"}},
  {MASCULINE, {U"hermaður", U"hermanns", U"hermanni", U"hermann", U"hermenn", U"hermanna", U"hermönnum", U"hermenn"}},
  {MASCULINE, {U"hluti", U"hluta", U"hluta", U"hluta", U"hlutar", U"hluta", U"hlutum", U"hluta"}},
  {MASCULINE, {U"hlutur", U"hlutar", U"hlut", U"hlut", U"hlutir", U"hluta", U"hlutum", U"hluti"}},
  {MASCULINE, {U"hreppur", U"hrepps", U"hrepp", U"hrepp", U"hreppar", U"hreppa", U"hreppum", U"hreppa"}},
  {MASCULINE, {U"háskólakennari", U"háskólakennara", U"háskólakennara", U"háskólakennara", U"háskólakennarar", U"háskólakennara", U"háskólakennurum", U"háskólakennara"}},
  {MASCULINE, {U"karl", U"karls", U"karli", U"karl", U"karlar", U"karla", U"körlum", U"karla"}},
  {MASCULINE, {U"kennari", U"kennara", U"kennara", U"kennara", U"kennarar", U"kennara", U"kennurum", U"kennara"}},
  {MASCULINE, {U"keppandi", U"keppanda", U"keppanda", U"keppanda", U"keppendur", U"keppenda", U"keppendum", U"keppendur"}},
  {MASCULINE, {U"klukkutími", U"klukkutíma", U"klukkutíma", U"klukkutíma", U"klukkutímar", U"klukkutíma", U"klukkutímum", U"klukkutíma"}},
  {MASCULINE, {U"landsleikur", U"landsleiks", U"landsleik", U"landsleik", U"landsleikir", U"landsleikja", U"landsleikjum", U"landsleiki"}},
  {MASCULINE, {U"lax", U"lax", U"laxi", U"lax", U"laxar", U"laxa", U"löxum", U"laxa"}},
  {MASCULINE, {U"leikmaður", U"leikmanns", U"leikmanni", U"leikmann", U"leikmenn", U"leikmanna", U"leikmönnum", U"leikmenn"}},
  {MASCULINE, {U"leikur", U"leiks", U"leik", U"leik", U"leikir", U"leikja", U"leikjum", U"leiki"}},
  {MASCULINE, {U"listi", U"lista", U"lista", U"lista", U"listar", U"lista", U"listum", U"lista"}},
  {MASCULINE, {U"lögreglumaður", U"lögreglumanns", U"lögreglumanni", U"lögreglumann", U"lögreglumenn", U"lögreglumanna", U"lögreglumönnum", U"lögreglumenn"}},
  {MASCULINE, {U"maður", U"manns", U"manni", U"mann", U"menn", U"manna", U"mönnum", U"menn"}},
  {MASCULINE, {U"meðlimur", U"meðlims", U"meðlim", U"meðlim", U"meðlimir", U"meðlima", U"meðlimum", U"meðlimi"}},
  {MASCULINE, {U"miðill", U"miðils", U"miðli", U"miðil", U"miðlar", U"miðla", U"miðlum", U"miðla"}},
  {MASCULINE, {U"mánuður", U"mánaðar", U"mánuði", U"mánuð", U"mánuðir", U"mánaða", U"mánuðum", U"mánuði"}},
  {MASCULINE, {U"nemandi", U"nemanda", U"nemanda", U"nemanda", U"nemendur", U"nemenda", U"nemendum", U"nemendur"}},
  {MASCULINE, {U"punktur", U"punkts", U"punkti", U"punkt", U"punktar", U"punkta", U"punktum", U"punkta"}},
  {MASCULINE, {U"ríkisdalur", U"ríkisdals", U"ríkisdal", U"ríkisdal", U"ríkisdalir", U"ríkisdala", U"ríkisdölum", U"ríkisdali"}},
  {MASCULINE, {U"rúmmetri", U"rúmmetra", U"rúmmetra", U"rúmmetra", U"rúmmetrar", U"rúmmetra", U"rúmmetrum", U"rúmmetra"}},
  {MASCULINE, {U"samningur", U"samnings", U"samningi", U"samning", U"samningar", U"samninga", U"samningum", U"samninga"}},
  {MASCULINE, {U"sentimetri", U"sentimetra", U"sentimetra", U"sentimetra", U"sentimetrar", U"sentimetra", U"sentimetrum", U"sentimetra"}},
  {MASCULINE, {U"sigur", U"sigurs", U"sigri", U"sigur", U"sigrar", U"sigra", U"sigrum", U"sigra"}},
  {MASCULINE, {U"skildingur", U"skildings", U"skildingi", U"skilding", U"skildingar", U"skildinga", U"skildingum", U"skildinga"}},
  {MASCULINE, {U"snúningur", U"snúnings", U"snúningi", U"snúning", U"snúningar", U"snúninga", U"snúningum", U"snúninga"}},
  {MASCULINE, {U"starfsmaður", U"starfsmanns", U"starfsmanni", U"starfsmann", U"starfsmenn", U"starfsmanna", U"starfsmönnum", U"starfsmenn"}},
  {MASCULINE, {U"staður", U"staðar", U"stað", U"stað", U"staðir", U"staða", U"stöðum", U"staði"}},
  {MASCULINE, {U"tími", U"tíma", U"tíma", U"tíma", U"tímar", U"tíma", U"tímum", U"tíma"}},
  {MASCULINE, {U"vetur", U"vetrar", U"vetri", U"vetur", U"vetur", U"vetra", U"vetrum", U"vetur"}},
  {MASCULINE, {U"vinningur", U"vinnings", U"vinningi", U"vinning", U"vinningar", U"vinninga", U"vinningum", U"vinninga"}},
  {MASCULINE, {U"áhorfandi", U"áhorfanda", U"áhorfanda", U"áhorfanda", U"áhorfendur", U"áhorfenda", U"áhorfendum", U"áhorfendur"}},
  {MASCULINE, {U"íbúi", U"íbúa", U"íbúa", U"íbúa", U"íbúar", U"íbúa", U"íbúum", U"íbúa"}},
  {MASCULINE, {U"íslendingur", U"íslendings", U"íslendingi", U"íslending", U"íslendingar", U"íslendinga", U"íslendingum", U"íslendinga"}},
  {MASCULINE, {U"ökumaður", U"ökumanns", U"ökumanni", U"ökumann", U"ökumenn", U"ökumanna", U"ökumönnum", U"ökumenn"}},
  {MASCULINE, {U"þingmaður", U"þingmanns", U"þingmanni", U"þingmann", U"þingmenn", U"þingmanna", U"þingmönnum", U"þingmenn"}},
  {MASCULINE, {U"þáttur", U"þáttar", U"þætti", U"þátt", U"þættir", U"þátta", U"þáttum", U"þætti"}},
  {FEMININE, {U"blaðsíða", U"blaðsíðu", U"blaðsíðu", U"blaðsíðu", U"blaðsíður", U"blaðsíðna", U"blaðsíðum", U"blaðsíður"}},
  {FEMININE, {U"bygging", U"byggingar", U"byggingu", U"byggingu", U"byggingar", U"bygginga", U"byggingum", U"byggingar"}},
  {FEMININE, {U"bók", U"bókar", U"bók", U"bók", U"bækur", U"bóka", U"bókum", U"bækur"}},
  {FEMININE, {U"eining", U"einingar", U"einingu", U"einingu", U"einingar", U"eininga", U"einingum", U"einingar"}},
  {FEMININE, {U"evrópukeppni", U"evrópukeppni", U"evrópukeppni", U"evrópukeppni", U"evrópukeppnir", U"evrópukeppna", U"evrópukeppnum", U"evrópukeppnir"}},
  {FEMININE, {U"ey", U"eyjar", U"ey", U"ey", U"eyjar", U"eyja", U"eyjum", U"eyjar"}},
  {FEMININE, {U"ferð", U"ferðar", U"ferð", U"ferð", U"ferðir", U"ferða", U"ferðum", U"ferðir"}},
  {FEMININE, {U"flaug", U"flaugar", U"flaug", U"flaug", U"flaugar", U"flauga", U"flaugum", U"flaugar"}},
  {FEMININE, {U"flugvél", U"flugvélar", U"flugvél", U"flugvél", U"flugvélar", U"flugvéla", U"flugvélum", U"flugvélar"}},
  {FEMININE, {U"grein", U"greinar", U"grein", U"grein", U"greinar", U"greina", U"greinum", U"greinar"}},
  {FEMININE, {U"gröf", U"grafar", U"gröf", U"gröf", U"grafir", U"grafa", U"gröfum", U"grafir"}},
  {FEMININE, {U"hæð", U"hæðar", U"hæð", U"hæð", U"hæðir", U"hæða", U"hæðum", U"hæðir"}},
  {FEMININE, {U"jörð", U"jarðar", U"jörðu", U"jörð", U"jarðir", U"jarða", U"jörðum", U"jarðir"}},
  {FEMININE, {U"klukka", U"klukku", U"klukku", U"klukku", U"klukkur", U"klukkna", U"klukkum", U"klukkur"}},
  {FEMININE, {U"kona", U"konu", U"konu", U"konu", U"konur", U"kvenna", U"konum", U"konur"}},
  {FEMININE, {U"kosning", U"kosningar", U"kosningu", U"kosningu", U"kosningar", U"kosninga", U"kosningum", U"kosningar"}},
  {FEMININE, {U"kvikmynd", U"kvikmyndar", U"kvikmynd", U"kvikmynd", U"kvikmyndir", U"kvikmynda", U"kvikmyndum", U"kvikmyndir"}},
  {FEMININE, {U"lína", U"línu", U"línu", U"línu", U"línur", U"lína", U"línum", U"línur"}},
  {FEMININE, {U"mynd", U"myndar", U"mynd", U"mynd", U"myndir", U"mynda", U"myndum", U"myndir"}},
  {FEMININE, {U"míla", U"mílu", U"mílu", U"mílu", U"mílur", U"mílna", U"mílum", U"mílur"}},
  {FEMININE, {U"plata", U"plötu", U"plötu", U"plötu", U"plötur", U"platna", U"plötum", U"plötur"}},
  {FEMININE, {U"prósenta", U"prósentu", U"prósentu", U"prósentu", U"prósentur", U"prósentna", U"prósentum", U"prósentur"}},
  {FEMININE, {U"sjómíla", U"sjómílu", U"sjómílu", U"sjómílu", U"sjómílur", U"sjómílna", U"sjómílum", U"sjómílur"}},
  {FEMININE, {U"stoðsending", U"stoðsendingar", U"stoðsendingu", U"stoðsendingu", U"stoðsendingar", U"stoðsendinga", U"stoðsendingum", U"stoðsendingar"}},
  {FEMININE, {U"stúlka", U"stúlku", U"stúlku", U"stúlku", U"stúlkur", U"stúlkna", U"stúlkum", U"stúlkur"}},
  {FEMININE, {U"sveitarstjórnarkosning", U"sveitarstjórnarkosningar", U"sveitarstjórnarkosningu", U"sveitarstjórnarkosningu", U"sveitarstjórnarkosningar", U"sveitarstjórnarkosninga", U"sveitarstjórnarkosningum", U"sveitarstjórnarkosningar"}},
  {FEMININE, {U"sýsla", U"sýslu", U"sýslu", U"sýslu", U"sýslur", U"sýslna", U"sýslum", U"sýslur"}},
  {FEMININE, {U"tegund", U"tegundar", U"tegund", U"tegund", U"tegundir", U"tegunda", U"tegundum", U"tegundir"}},
  {FEMININE, {U"tomma", U"tommu", U"tommu", U"tommu", U"tommur", U"tomma", U"tommum", U"tommur"}},
  {FEMININE, {U"umsókn", U"umsóknar", U"umsókn", U"umsókn", U"umsóknir", U"umsókna", U"umsóknum", U"umsóknir"}},
  {FEMININE, {U"verslun", U"verslunar", U"verslun", U"verslun", U"verslanir", U"verslana", U"verslunum", U"verslanir"}},
  {FEMININE, {U"vika", U"viku", U"viku", U"viku", U"vikur", U"vikna", U"vikum", U"vikur"}},
  {FEMININE, {U"vél", U"vélar", U"vél", U"vél", U"vélar", U"véla", U"vélum", U"vélar"}},
  {FEMININE, {U"íbúð", U"íbúðar", U"íbúð", U"íbúð", U"íbúðir", U"íbúða", U"íbúðum", U"íbúðir"}},
  {FEMININE, {U"öld", U"aldar", U"öld", U"öld", U"aldir", U"alda", U"öldum", U"aldir"}},
  {NEUTER, {U"atkvæði", U"atkvæðis", U"atkvæði", U"atkvæði", U"atkvæði", U"atkvæða", U"atkvæðum", U"atkvæði"}},
  {NEUTER, {U"atriði", U"atriðis", U"atriði", U"atriði", U"atriði", U"atriða", U"atriðum", U"atriði"}},
  {NEUTER, {U"barn", U"barns", U"barni", U"barn", U"börn", U"barna", U"börnum", U"börn"}},
  {NEUTER, {U"bindi", U"bindis", U"bindi", U"bindi", U"bindi", U"binda", U"bindum", U"bindi"}},
  {NEUTER, {U"blað", U"blaðs", U"blaði", U"blað", U"blöð", U"blaða", U"blöðum", U"blöð"}},
  {NEUTER, {U"dýr", U"dýrs", U"dýri", U"dýr", U"dýr", U"dýra", U"dýrum", U"dýr"}},
  {NEUTER, {U"egg", U"eggs", U"eggi", U"egg", U"egg", U"eggja", U"eggjum", U"egg"}},
  {NEUTER, {U"eintak", U"eintaks", U"eintaki", U"eintak", U"eintök", U"eintaka", U"eintökum", U"eintök"}},
  {NEUTER, {U"fet", U"fets", U"feti", U"fet", U"fet", U"feta", U"fetum", U"fet"}},
  {NEUTER, {U"frákast", U"frákasts", U"frákasti", U"frákast", U"fráköst", U"frákasta", U"fráköstum", U"fráköst"}},
  {NEUTER, {U"fræ", U"fræs", U"fræi", U"fræ", U"fræ", U"fræja", U"fræjum", U"fræ"}},
  {NEUTER, {U"fyrirtæki", U"fyrirtækis", U"fyrirtæki", U"fyrirtæki", U"fyrirtæki", U"fyrirtækja", U"fyrirtækjum", U"fyrirtæki"}},
  {NEUTER, {U"herbergi", U"herbergis", U"herbergi", U"herbergi", U"herbergi", U"herbergja", U"herbergjum", U"herbergi"}},
  {NEUTER, {U"hestafl", U"hestafls", U"hestafli", U"hestafl", U"hestöfl", U"hestafla", U"hestöflum", U"hestöfl"}},
  {NEUTER, {U"hundrað", U"hundraðs", U"hundraði", U"hundrað", U"hundruð", U"hundraða", U"hundruðum", U"hundruð"}},
  {NEUTER, {U"hérað", U"héraðs", U"héraði", U"hérað", U"héruð", U"héraða", U"héruðum", U"héruð"}},
  {NEUTER, {U"högg", U"höggs", U"höggi", U"högg", U"högg", U"högga", U"höggum", U"högg"}},
  {NEUTER, {U"hús", U"húss", U"húsi", U"hús", U"hús", U"húsa", U"húsum", U"hús"}},
  {NEUTER, {U"jafntefli", U"jafnteflis", U"jafntefli", U"jafntefli", U"jafntefli", U"jafntefla", U"jafnteflum", U"jafntefli"}},
  {NEUTER, {U"lag", U"lags", U"lagi", U"lag", U"lög", U"laga", U"lögum", U"lög"}},
  {NEUTER, {U"land", U"lands", U"landi", U"land", U"lönd", U"landa", U"löndum", U"lönd"}},
  {NEUTER, {U"lið", U"liðs", U"liði", U"lið", U"lið", U"liða", U"liðum", U"lið"}},
  {NEUTER, {U"mark", U"marks", U"marki", U"mark", U"mörk", U"marka", U"mörkum", U"mörk"}},
  {NEUTER, {U"morð", U"morðs", U"morði", U"morð", U"morð", U"morða", U"morðum", U"morð"}},
  {NEUTER, {U"mál", U"máls", U"máli", U"mál", U"mál", U"mála", U"málum", U"mál"}},
  {NEUTER, {U"orð", U"orðs", U"orði", U"orð", U"orð", U"orða", U"orðum", U"orð"}},
  {NEUTER, {U"par", U"pars", U"pari", U"par", U"pör", U"para", U"pörum", U"pör"}},
  {NEUTER, {U"prósentustig", U"prósentustigs", U"prósentustigi", U"prósentustig", U"prósentustig", U"prósentustiga", U"prósentustigum", U"prósentustig"}},
  {NEUTER, {U"ríki", U"ríkis", U"ríki", U"ríki", U"ríki", U"ríkja", U"ríkjum", U"ríki"}},
  {NEUTER, {U"skip", U"skips", U"skipi", U"skip", U"skip", U"skipa", U"skipum", U"skip"}},
  {NEUTER, {U"skipti", U"skiptis", U"skipti", U"skipti", U"skipti", U"skipta", U"skiptum", U"skipti"}},
  {NEUTER, {U"skot", U"skots", U"skoti", U"skot", U"skot", U"skota", U"skotum", U"skot"}},
  {NEUTER, {U"sport", U"sports", U"sporti", U"sport", U"sport", U"sporta", U"sportum", U"sport"}},
  {NEUTER, {U"starf", U"starfs", U"starfi", U"starf", U"störf", U"starfa", U"störfum", U"störf"}},
  {NEUTER, {U"stig", U"stigs", U"stigi", U"stig", U"stig", U"stiga", U"stigum", U"stig"}},
  {NEUTER, {U"stykki", U"stykkis", U"stykki", U"stykki", U"stykki", U"stykkja", U"stykkjum", U"stykki"}},
  {NEUTER, {U"sveitarfélag", U"sveitarfélags", U"sveitarfélagi", U"sveitarfélag", U"sveitarfélög", U"sveitarfélaga", U"sveitarfélögum", U"sveitarfélög"}},
  {NEUTER, {U"svæði", U"svæðis", U"svæði", U"svæði", U"svæði", U"svæða", U"svæðum", U"svæði"}},
  {NEUTER, {U"sæti", U"sætis", U"sæti", U"sæti", U"sæti", U"sæta", U"sætum", U"sæti"}},
  {NEUTER, {U"tal", U"tals", U"tali", U"tal", U"töl", U"tala", U"tölum", U"töl"}},
  {NEUTER, {U"tap", U"taps", U"tapi", U"tap", U"töp", U"tapa", U"töpum", U"töp"}},
  {NEUTER, {U"tungumál", U"tungumáls", U"tungumáli", U"tungumál", U"tungumál", U"tungumála", U"tungumálum", U"tungumál"}},
  {NEUTER, {U"tákn", U"tákns", U"tákni", U"tákn", U"tákn", U"tákna", U"táknum", U"tákn"}},
  {NEUTER, {U"umdæmi", U"umdæmis", U"umdæmi", U"umdæmi", U"umdæmi", U"umdæma", U"umdæmum", U"umdæmi"}},
  {NEUTER, {U"verk", U"verks", U"verki", U"verk", U"verk", U"verka", U"verkum", U"verk"}},
  {NEUTER, {U"ár", U"árs", U"ári", U"ár", U"ár", U"ára", U"árum", U"ár"}},
  {NEUTER, {U"þingsæti", U"þingsætis", U"þingsæti", U"þingsæti", U"þingsæti", U"þingsæta", U"þingsætum", U"þingsæti"}},
  {NEUTER, {U"þorp", U"þorps", U"þorpi", U"þorp", U"þorp", U"þorpa", U"þorpum", U"þorp"}},
  {NEUTER, {U"þrep", U"þreps", U"þrepi", U"þrep", U"þrep", U"þrepa", U"þrepum", U"þrep"}},
  // nouns from is.jsonl: end
  {MASCULINE, {U"áratugur", U"áratugar", U"áratug", U"áratug", U"áratugir", U"áratuga", U"áratugum", U"áratugi"}},
  {MASCULINE, {U"kafli", U"kafla", U"kafla", U"kafla", U"kaflar", U"kafla", U"köflum", U"kafla"}},
  {MASCULINE, {U"flokkur", U"flokks", U"flokki", U"flokk", U"flokkar", U"flokka", U"flokkum", U"flokka"}},
  {MASCULINE, {U"bekkur", U"bekkjar", U"bekk", U"bekk", U"bekkir", U"bekkja", U"bekkjum", U"bekki"}},
  {MASCULINE, {U"riðill", U"riðils", U"riðli", U"riðil", U"riðlar", U"riðla", U"riðlum", U"riðla"}},
  {MASCULINE, {U"titill", U"titils", U"titli", U"titil", U"titlar", U"titla", U"titlum", U"titla"}},
  {MASCULINE, {U"sonur", U"sonar", U"syni", U"son", U"synir", U"sona", U"sonum", U"syni"}},
  {FEMININE, {U"dóttir", U"dóttur", U"dóttur", U"dóttur", U"dætur", U"dætra", U"dætrum", U"dætur"}},
  {FEMININE, {U"deild", U"deildar", U"deild", U"deild", U"deildir", U"deilda", U"deildum", U"deildir"}},
  {FEMININE, {U"þjóð", U"þjóðar", U"þjóð", U"þjóð", U"þjóðir", U"þjóða", U"þjóðum", U"þjóðir"}},
  {FEMININE, {U"borg", U"borgar", U"borg", U"borg", U"borgir", U"borga", U"borgum", U"borgir"}},
  {FEMININE, {U"umferð", U"umferðar", U"umferð", U"umferð", U"umferðir", U"umferða", U"umferðum", U"umferðir"}},
  {FEMININE, {U"útgáfa", U"útgáfu", U"útgáfu", U"útgáfu", U"útgáfur", U"útgáfna", U"útgáfum", U"útgáfur"}},
  {FEMININE, {U"eyja", U"eyju", U"eyju", U"eyju", U"eyjar", U"eyja", U"eyjum", U"eyjar"}},
  {FEMININE, {U"þáttaröð", U"þáttaraðar", U"þáttaröð", U"þáttaröð", U"þáttaraðir", U"þáttaraða", U"þáttaröðum", U"þáttaraðir"}},
  {FEMININE, {U"sería", U"seríu", U"seríu", U"seríu", U"seríur", U"sería", U"seríum", U"seríur"}},
  {NEUTER, {U"félag", U"félags", U"félagi", U"félag", U"félög", U"félaga", U"félögum", U"félög"}},
  {NEUTER, {U"tímabil", U"tímabils", U"tímabili", U"tímabil", U"tímabil", U"tímabila", U"tímabilum", U"tímabil"}},
  {NEUTER, {U"fylki", U"fylkis", U"fylki", U"fylki", U"fylki", U"fylkja", U"fylkjum", U"fylki"}},
  {FEMININE, {U"breiðskífa", U"breiðskífu", U"breiðskífu", U"breiðskífu", U"breiðskífur", U"breiðskífna", U"breiðskífum", U"breiðskífur"}},
  {FEMININE, {U"stjórn", U"stjórnar", U"stjórn", U"stjórn", U"stjórnir", U"stjórna", U"stjórnum", U"stjórnir"}},
  {FEMININE, {U"tilraun", U"tilraunar", U"tilraun", U"tilraun", U"tilraunir", U"tilrauna", U"tilraunum", U"tilraunir"}},
  {FEMININE, {U"sending", U"sendingar", U"sendingu", U"sendingu", U"sendingar", U"sendinga", U"sendingum", U"sendingar"}},
  {MASCULINE, {U"skipverji", U"skipverja", U"skipverja", U"skipverja", U"skipverjar", U"skipverja", U"skipverjum", U"skipverja"}},
  {MASCULINE, {U"sjóliði", U"sjóliða", U"sjóliða", U"sjóliða", U"sjóliðar", U"sjóliða", U"sjóliðum", U"sjóliða"}},
  {MASCULINE, {U"leikari", U"leikara", U"leikara", U"leikara", U"leikarar", U"leikara", U"leikurum", U"leikara"}},
  {MASCULINE, {U"skóli", U"skóla", U"skóla", U"skóla", U"skólar", U"skóla", U"skólum", U"skóla"}},
  {MASCULINE, {U"bátur", U"báts", U"bát", U"bát", U"bátar", U"báta", U"bátum", U"báta"}},
  {MASCULINE, {U"háhyrningur", U"háhyrnings", U"háhyrningi", U"háhyrning", U"háhyrningar", U"háhyrninga", U"háhyrningum", U"háhyrninga"}},
  {MASCULINE, {U"þátttakandi", U"þátttakanda", U"þátttakanda", U"þátttakanda", U"þátttakendur", U"þátttakenda", U"þátttakendum", U"þátttakendur"}},
  {FEMININE, {U"planta", U"plöntu", U"plöntu", U"plöntu", U"plöntur", U"plantna", U"plöntum", U"plöntur"}},
  {MASCULINE, {U"hiti", U"hita", U"hita", U"hita", U"hitar", U"hita", U"hitum", U"hita"}},
  {NEUTER, {U"líkneski", U"líkneskis", U"líkneski", U"líkneski", U"líkneski", U"líkneskja", U"líkneskjum", U"líkneski"}},
  kMetre, kKilometre, kCentimetre, kMillimetre, kSquareMetre, kSquareKilometre, kHectare, kLitre, kKilo, kGram, kTonne,
  kDegree, kHour, kMinute, kSecondNoun, kPercent, kKrona, kEuro, kDollar, kPound, kThousand, kMillion, kMilliard, kMilligram, kKilowattHour, kTeaspoon, kPage
};

// Currencies by symbol, code, or abbreviation
// Subjects, after which á is the verb eiga: Ég á 1 hest
inline const std::unordered_set<std::u32string> kSubjectPronouns = {U"ég", U"þú", U"hann", U"hún", U"það", U"við", U"þið", U"þeir", U"þær", U"þau"};

inline const std::unordered_map<std::u32string, Noun> kCurrencies = {
  {U"¢", {NEUTER, {U"sent", U"sents", U"senti", U"sent", U"sent", U"senta", U"sentum", U"sent"}}},
  {U"kr.", kKrona}, {U"kr", kKrona}, {U"ISK", kKrona}, {U"€", kEuro}, {U"EUR", kEuro},
  {U"$", kDollar},  {U"US$", kUsDollar}, {U"USD", kDollar}, {U"£", kPound}, {U"GBP", kPound}
};

// Scales, abbreviated (3 millj., 2,5 ma. kr., 500 þús. kr.) or in full, in any form ($30 milljónir)
inline const std::unordered_map<std::u32string, Noun> kScales = [] {
  std::unordered_map<std::u32string, Noun> scales = {
    {U"millj.", kMillion}, {U"ma.", kMilliard}, {U"þús.", kThousand}, {U"þús", kThousand}, {U"M", kMillion},
    // Only after a currency: €4m, 4m €
    {U"m", kMillion}, {U"bn", kMilliard}
  };
  for (const Noun& noun : {kMillion, kMilliard}) {
    for (auto form : noun.forms) {
      scales.emplace(form, noun);
    }
  }
  return scales;
}();

// °C is said "gráður", without "á Celsíus", as the blind readers say it
inline const std::unordered_map<std::u32string, Noun> kUnits = {
  {U"mAh", {FEMININE, {U"milliamperstund", U"milliamperstundar", U"milliamperstund", U"milliamperstund", U"milliamperstundir", U"milliamperstunda", U"milliamperstundum", U"milliamperstundir"}}},
  {U"x", {NEUTER, {U"sinni", U"sinni", U"sinni", U"sinni", U"sinnum", U"sinnum", U"sinnum", U"sinnum"}}},
  {U"km", kKilometre}, {U"m", kMetre}, {U"cm", kCentimetre}, {U"sm", kCentimetre}, {U"mm", kMillimetre},
  {U"m²", kSquareMetre}, {U"m2", kSquareMetre}, {U"fm", kSquareMetre}, {U"km²", kSquareKilometre}, {U"km2", kSquareKilometre},
  {U"ha", kHectare}, {U"l", kLitre}, {U"ml", kMillilitre}, {U"kg", kKilo}, {U"g", kGram}, {U"t", kTonne},
  {U"s", kSecondNoun}, {U"h", kHour}, {U"min", kMinute},
  {U"°C", kDegree}, {U"° C", kDegree}, {U"°", kDegree}, {U"klst.", kHour}, {U"klst", kHour}, {U"mín.", kMinute},
  {U"sek.", kSecondNoun}, {U"mg", kMilligram}, {U"gr", kGram}, {U"gr.", kGram}, {U"°c", kDegree}, {U"° c", kDegree},
  {U"kWh", kKilowattHour}, {U"GWst", kGigawattHour}, {U"atm", kAtmosphere}, {U"atm.", kAtmosphere}, {U"yd", kYard},
  {U"K", kKelvin}, {U"Gbit/s", kGigabitPerSecond}, {U"tsk", kTeaspoon}, {U"s.", kPage}, {U"W", kWatt}, {U"kW", kKilowatt}, {U"MW", kMegawatt},
  {U"kw", kKilowatt}, {U"mín", kMinute}, {U"mb", kMillibar}, {U"℃", kDegree}, {U"TWh", kTerawattHour},
  {U"TWst", kTerawattHour}, {U"mV", kMillivolt}, {U"µS/cm", kMicrosiemensPerCm}, {U"μS/cm", kMicrosiemensPerCm},
  {U"Nm", kNewtonMetre}
};

// Prepositions (and articles) before a number, with the case they give it
inline const std::unordered_map<std::u32string, Case> kPrepositions = {
  {U"frá", Case::DATIVE},    {U"af", Case::DATIVE},      {U"úr", Case::DATIVE},       {U"hjá", Case::DATIVE},
  {U"ásamt", Case::DATIVE},  {U"gegn", Case::DATIVE},    {U"samkvæmt", Case::DATIVE}, {U"nálægt", Case::DATIVE},
  {U"þeim", Case::DATIVE},   {U"til", Case::GENITIVE},   {U"án", Case::GENITIVE},     {U"meðal", Case::GENITIVE},
  {U"vegna", Case::GENITIVE}, {U"auk", Case::GENITIVE},  {U"milli", Case::GENITIVE},  {U"innan", Case::GENITIVE},
  {U"þess", Case::GENITIVE}, {U"um", Case::ACCUSATIVE},  {U"gegnum", Case::ACCUSATIVE}, {U"kringum", Case::ACCUSATIVE},
  {U"umfram", Case::ACCUSATIVE}, {U"þann", Case::ACCUSATIVE},
  // Adjectives and pronouns which give the case of a feminine noun after: á miðri 19. öld, nær alla 20. öld
  {U"miðri", Case::DATIVE}, {U"ofanverðri", Case::DATIVE}, {U"öndverðri", Case::DATIVE}, {U"allri", Case::DATIVE},
  {U"alla", Case::ACCUSATIVE}, {U"miðja", Case::ACCUSATIVE}, {U"allrar", Case::GENITIVE}, {U"miðrar", Case::GENITIVE},
  // Dative or accusative: the noun after decides (see kEitherCase), else this case
  {U"í", Case::DATIVE},      {U"á", Case::DATIVE},       {U"með", Case::DATIVE},      {U"við", Case::DATIVE},
  {U"eftir", Case::ACCUSATIVE}, {U"fyrir", Case::ACCUSATIVE}, {U"undir", Case::ACCUSATIVE}, {U"yfir", Case::ACCUSATIVE}
};
inline const std::unordered_set<std::u32string> kEitherCase = {
  U"í", U"á", U"með", U"við", U"eftir", U"fyrir", U"undir", U"yfir"
};

// Starts of adjectives of measure, which take a measure in the genitive: tveggja sentímetra langt, tíu metra há
inline const Keys kMeasureWords = {
  U"lang", U"löng", U"há", U"breið", U"breit", U"djúp", U"þykk", U"víð", U"gaml", U"gömul", U"sver", U"mjó"
};

// Forms of vera and verða, after which a measure is nominative: Laukurinn er 2 sm, tveir sentímetrar
inline const std::unordered_set<std::u32string> kCopulas = {
  U"er", U"eru", U"var", U"voru", U"verður", U"verða", U"varð", U"urðu", U"sé", U"séu", U"væri", U"væru"
};

// What may close a measure after er, which is then nominative: er 2 sm, er 3 m (10 fet), er 1.600 m² og
inline const std::unordered_set<std::u32string> kClosing = {U"", U",", U".", U";", U")", U"(", U"og", U"en", U"eða"};

// What a measure after er gives with að or á, which also leaves it nominative: er 105,6 m að hæð, verður 15-40 sm á hæð
inline const std::unordered_set<std::u32string> kDimensions = {
  U"hæð", U"stærð", U"lengd", U"breidd", U"dýpt", U"þyngd", U"þvermál", U"flatarmál", U"ummál"
};

// Endings of the definite article, longest first: öldinni, aldarinnar, áratugnum, sætinu
inline const std::vector<std::u32string> kArticles = {
  U"innar", U"inni", U"inum", U"inna", U"ins", U"inn", U"ina", U"inu", U"num", U"ið", U"in"
};

// Words between two numbers which share the noun after the second: 5 til 10 daga, 12. eða 13. öld
inline const std::unordered_set<std::u32string> kLinks = {U"til", U"og", U"eða"};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"hálfur"}, {{1, 3}, U"einn þriðji"}, {{2, 3}, U"tveir þriðju"}, {{1, 4}, U"einn fjórði"},
  {{3, 4}, U"þrír fjórðu"}
};

// Words before a clock time written with a dot: klukkan 14.30
inline const std::unordered_set<std::u32string> kTimeWords = {
  U"klukkan", U"kl", U"um", U"frá", U"til", U"milli", U"og"
};

// Starts of words of sport, which make a range of goals a score: vann 3-0, 2-2 jafntefli
inline const Keys kSportWords = {
  U"leik", U"sigr", U"sigur", U"vann", U"unnu", U"tap", U"jafntefl", U"mark", U"mörk", U"úrslit", U"deild",
  U"keppni", U"bikar", U"knattspyrn", U"fótbolt", U"handbolt", U"körfubolt", U"skora", U"umferð", U"hálfleik",
  U"staðan", U"viðureign", U"meistar", U"riðil", U"riðl", U"leiktíð", U"mótherj", U"heimalið", U"útivell", U"lokatöl"
};

// Kristján IX (Kristján níundi), kafli III (þrjú)
inline const RomanCues kRomanCues = {
  .names = {
    U"kristján", U"friðrik", U"hinrik", U"karl", U"lúðvík", U"georg", U"játvarður", U"vilhjálmur", U"jóhannes",
    U"píus", U"benedikt", U"gústaf", U"ólafur", U"hákon", U"eiríkur", U"magnús", U"pétur", U"filippus", U"leó",
    U"gregoríus", U"páll", U"loðvík", U"napóleón", U"ptólemajos", U"júlíus", U"júlíusi", U"ottó", U"ottos",
    U"klemens", U"maximilian", U"louis", U"leópold", U"alfons", U"ríkharður", U"ríkharði", U"róberts",
    U"símon", U"stefán", U"khosraú", U"ranavalona", U"alfons", U"anakletusi", U"hróðgeiri", U"baldvins", U"hinriks", U"karls", U"friðriks", U"kristjáns", U"filippusar", U"jakob", U"alexander", U"nikulás", U"elísabet", U"margrét", U"kristín", U"viktoría",
    U"maría", U"kleópatra", U"jakobs", U"sjapurs", U"pippín", U"otto", U"jan", U"engelbert", U"vilhjálmi", U"alexanders", U"jóhannesar",
    U"játvarðs", U"játvarði", U"játvarð", U"eiríks", U"ólafs", U"georgs", U"vilhjálms", U"lúðvíks", U"gústafs", U"páls",
    U"péturs", U"benedikts", U"kristjáni", U"friðriki", U"karli", U"hinriki"
  },
  .before = {U"mynd", U"myndar", U"bækur", U"kafli", U"kafla", U"hluti", U"hluta", U"bindi", U"þáttur", U"viðauki", U"grein",
              U"sæti", U"bls", U"síða", U"blaðsíða"},
  .after = {}
};
inline const std::unordered_set<std::u32string> kFeminineNames = {
  U"elísabet", U"margrét", U"kristín", U"viktoría", U"katrín", U"anna", U"jóhanna", U"ingibjörg", U"ranavalona", U"maría",
  U"kleópatra", U"guðrún", U"sigríður", U"sigrún", U"þórunn", U"steinunn", U"ragnheiður", U"hildur", U"valgerður"
};
// Names whose s belongs to the nominative, not a genitive: Louis II, Alfons 12., Ptólemajos III
inline const std::unordered_set<std::u32string> kNominativeNames = {
  U"louis", U"alfons", U"ptólemajos", U"ptolemajos", U"anakletus"
};

// Ordinal endings written after the digits: 5ta, 9da
inline const Keys kOrdinalSuffixes = {U"ta", U"da"};

// Compass letters after a coordinate: 39°29'43N, 31°16'30V
inline const std::unordered_map<std::u32string, std::u32string> kCompass = {
  {U"N", U"norður"}, {U"S", U"suður"}, {U"A", U"austur"}, {U"V", U"vestur"}, {U"E", U"austur"}, {U"W", U"vestur"}
};

// 1980s, '80s, 90's: a decade
inline const Keys kDecadeSuffixes = {U"s"};
inline const ::verbalis::numbers::SuffixFormat kDecadeFormat = {.apostrophes = true, .boundaries = U".,-"};

// áratugurinn by Case, as kInflected: níunda áratugarins
inline constexpr std::array<std::u32string_view, 4> kDecade = {
  U"áratugurinn", U"áratugarins", U"áratugnum", U"áratuginn"
};

// 21-03-2024, 21/3/2024, 21.03.2024: with its year
inline const DateFormat kDateFormat = {.separators = U"-/.", .boundaries = U".,/-", .short_year = false};

// 555 1234, 555-1234: seven digits in two groups
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{3, 3}, {4, 4}}, .separators = U"- "}
};

// What an amount is counted by after a slash: 90 km/klst., níutíu kílómetrar á klukkustund
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"klst.", U"á klukkustund"}, {U"klst", U"á klukkustund"}, {U"h", U"á klukkustund"}, {U"s", U"á sekúndu"},
  {U"kg", U"á kíló"}, {U"ári", U"á ári"}, {U"m²", U"á fermetra"}, {U"m2", U"á fermetra"}, {U"m³", U"á rúmmetra"},
  {U"m3", U"á rúmmetra"}
};

inline const Notation kNotation = {
  .group_separators = U".   ", .decimal_separators = U",.", .time_separators = U":.", .time_suffixes = {},
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .per = kPer, .whole_seconds = false,
  .code_cues = {U"númer", U"id"},
  .duration_cues = {U"stóð", U"lengd"},
  .duration_phrases = {U"stóð í", U"stóð yfir", U"lengd er", U"lengd var", U"lengdin er", U"lengdin var"},
  .minute_words = {U"mínútur", U"mín"},
  .versions = {U"útgáfa", U"útgáfu", U"útgáfan", U"útgáfuna"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"punktur", .dot = U"punktur", .range = U" til ", .by = U"sinnum", .score = U"-", .minus = U"mínus",
  .plus = U"plús", .fraction = U" og ", .half = U" og hálfur", .rating = U"af"
};

using ::verbalis::text::after_any;
using ::verbalis::text::between_numbers;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::after_digit;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::Readings;

// (e. gothic metal): the language a word is given in, which the blind readers say "enska"
inline bool after_parenthesis(const ::verbalis::text::Context& context) {
  return context.head().ends_with(U'(');
}

// & inside an English name, which the blind readers say "and": Wells Fargo & Co., Gore & Associates, The Adventures of
// Pete & Pete; but Hugo & Luigi, Póstur & sími: og
inline bool english_name(const ::verbalis::text::Context& context) {
  static const std::unordered_set<std::u32string> after = {U"co", U"company", U"associates", U"sons", U"inc", U"ltd",
                                                           U"me"};
  static const std::unordered_set<std::u32string> before = {U"of", U"the"};
  return after.contains(::verbalis::text::strings::to_lower(context.after())) || before.contains(context.before(2));
}

// A comparison of a symbol, read with a neuter adjective: x > 5 (x stærra en fimm); after a word, whose gender the
// adjective would need, the sign reads as an adverb: pantanir > 10.000 kr. (pantanir meira en tíu þúsund krónur)
inline bool compares_symbol(const ::verbalis::text::Context& context) {
  std::u32string word = context.before();
  return compares_name(context) &&
         !(word.size() >= 3 && std::ranges::all_of(word, ::verbalis::text::unicode::islower));
}

inline const Readings kSymbols = {
  {U"§§", {U"greinar"}},
  {U"&", {{U"and", english_name}, U"og"}},       {U"€", {U"evrur"}},     {U"$", {U"dollarar"}},  {U"£", {U"pund"}},     {U"+", {U"plús"}},
  {U"=", {U"jafnt og"}}, {U"@", {U"hjá"}},       {U"%", {U"prósent"}},   {U"°", {U"gráður"}},   {U"#", {{U"sharp", ::verbalis::text::after_note}, U"myllumerki"}},
  {U"²", {U"í öðru veldi"}}, {U"π", {U"pí"}},    {U"×", {U"sinnum"}}, {U"÷", {U"deilt með"}},    {U"½", {U"hálfur"}},   {U"§", {U"grein"}},
  {U"≥", {U"stærra en eða jafnt og"}},
  {U"≤", {U"minna en eða jafnt og"}},
  {U"±", {U"plús mínus"}},
  {U"+/-", {U"plús mínus"}},
  {U"*", {{U"sinnum", between_numbers}}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"minna en", before_value}}},
  {U">", {{U"stærra en", compares_symbol}, {U"meira en", before_value}}},
  {U"~", {{U"um það bil", before_value}}},
  {U"≈", {{U"um það bil", before_value}}}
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

// Not right after a number: (sem ma. ...), but 3 ma. kr.
inline bool not_after_number(const ::verbalis::text::Context& context) {
  std::u32string word = context.before();
  return word.empty() || word.back() < U'0' || word.back() > U'9';
}

// Before a range of numbers: bls. 237-275, blaðsíður
inline bool before_range(const ::verbalis::text::Context& context) {
  using namespace ::verbalis::text;
  std::u32string_view tail = context.tail();
  size_t end = skip_space(tail, digits_end(tail, skip_space(tail, 0)));
  return before_number(context) && end < tail.size() && (tail[end] == U'-' || tail[end] == U'–') &&
         is_digit_after(tail, skip_space(tail, end + 1));
}

// The name before, or before the parenthesis, or before where it is from: Smári Egilsson, f.; Hrafn Ágúst (f.;
// Birgitta frá Svíþjóð (f.
inline std::u32string name_before(const ::verbalis::text::Context& context) {
  size_t k = context.before().empty() && context.head().ends_with(U'(') ? 2 : 1;
  return context.before(context.before(k + 1) == U"frá" ? k + 2 : k);
}

// After a woman's name: Jóhanna Sigurðardóttir (f., Heilög Birgitta (f.
inline bool after_woman(const ::verbalis::text::Context& context) {
  std::u32string name = name_before(context);
  return name.ends_with(U"dóttir") ||
         (after_parenthesis(context) && (name.ends_with(U'a') || kFeminineNames.contains(name)));
}

// After a man's name, or any word but a woman's name before a parenthesis: Hrafn Ágúst (f.
inline bool after_man(const ::verbalis::text::Context& context) {
  return name_before(context).ends_with(U"son") || after_parenthesis(context);
}

// The word after is one of these: sl. sumar
inline ::verbalis::text::Condition before_any(std::unordered_set<std::u32string> words) {
  return [words](const ::verbalis::text::Context& context) {
    return words.contains(::verbalis::text::strings::to_lower(context.after()));
  };
}

using ::verbalis::steps::Terms;

inline const Terms kTerms = {
  .abbreviations = {
    {U"vs.", {U"gegn"}},
    {U"#", {{U"númer", before_number}}},
    {U"No.", {{U"númer", before_number}}},
    // Before a number only: nr. 5, bls. 110
    {U"nr.", {{U"númer", before_number}}},
    {U"Nr.", {{U"númer", before_number}}},
    {U"bls.", {{U"blaðsíður", before_range}, {U"blaðsíða", before_number}}},
    {U"bls", {{U"blaðsíður", before_range}, {U"blaðsíða", before_number}}},
    {U"Bls", {{U"Blaðsíður", before_range}, {U"Blaðsíða", before_number}}},
    {U"e.", {{U"enska", after_parenthesis}}},
    {U"kl.", {{U"klukkan", before_number}}},
    {U"kl", {{U"klukkan", before_number}}},
    {U"kl:", {{U"klukkan", before_number}}},
    {U"Kl.", {{U"klukkan", before_number}}},
    // After a day or before a year: 2. jan. 2003, des. 1946
    {U"jan.", {{U"janúar", after_any(kDays)}, {U"janúar", before_number}}},
    {U"febr.", {{U"febrúar", after_any(kDays)}, {U"febrúar", before_number}}},
    {U"feb.", {{U"febrúar", after_any(kDays)}, {U"febrúar", before_number}}},
    {U"mar.", {{U"mars", after_any(kDays)}, {U"mars", before_number}}},
    {U"apr.", {{U"apríl", after_any(kDays)}, {U"apríl", before_number}}},
    {U"jún.", {{U"júní", after_any(kDays)}, {U"júní", before_number}}},
    {U"júl.", {{U"júlí", after_any(kDays)}, {U"júlí", before_number}}},
    {U"ág.", {{U"ágúst", after_any(kDays)}, {U"ágúst", before_number}}},
    {U"ágú.", {{U"ágúst", after_any(kDays)}, {U"ágúst", before_number}}},
    {U"sept.", {{U"september", after_any(kDays)}, {U"september", before_number}}},
    {U"okt.", {{U"október", after_any(kDays)}, {U"október", before_number}}},
    {U"nóv.", {{U"nóvember", after_any(kDays)}, {U"nóvember", before_number}}},
    {U"des.", {{U"desember", after_any(kDays)}, {U"desember", before_number}}},
    {U"des", {{U"desember", after_any(kDays)}}},
    // Short genitives after a number: 3ja ára, 4ra liða
    {U"2ja", {U"tveggja"}},
    {U"3ja", {U"þriggja"}},
    {U"4ra", {U"fjögurra"}},
    // ma. is a scale after a number (3 ma. kr.), meðal annars elsewhere
    {U"ma.", {{U"meðal annars", not_after_number}}},
    {U"gr.", {{U"gr.", after_digit}, {U"grein"}}}, // 500 gr. sykur: grams, for the numbers step
    {U"St.", {{U"Sankti", before_name}}},
    {U"m.kr.", {U"milljónir króna"}},
    {U"mkv.", {U"mælikvarða"}},
    {U"ísl.", {U"íslenska"}},
    {U"þ. e.", {U"það er"}},
    // Born, after a man's or a woman's name: Smári Egilsson, f. 1960; Jóhanna Sigurðardóttir (f.
    {U"f.", {{U"fædd", after_woman}, {U"fæddur", after_man}}},
    // Married, likewise: (g. Önnu)
    {U"g.", {{U"gift", after_woman}, {U"giftur", after_man}}},
    {U"Dr.", {{U"doktor", before_name}}},
    {U"dr.", {{U"doktor", before_name}}},
    {U"dr. jur.", {U"doktor juris"}},
    // Last: sl. föstudag, sl. sumar, sl. viku
    {U"sl.", {{U"síðastliðið", before_any({U"sumar", U"ár", U"haust", U"vor", U"kjörtímabil"})},
              {U"síðastliðna", before_any({U"viku", U"helgi", U"nótt", U"öld"})}, U"síðastliðinn"}},
    {U"Inc.", {U"Incorporated"}},
    // 2,5 milljón krónur: an amount of millions counts crowns in the genitive, tvær komma fimm milljónir króna
    {U"milljón krónur", {U"milljón króna"}},
    {U"gráður C", {U"gráður á Celsíus"}},
    {U"gráðum C", {U"gráðum á Celsíus"}},
    {U"gráðu C", {U"gráðu á Celsíus"}},
    {U"gráða C", {U"gráða á Celsíus"}},
    // Anywhere
    {U"t.d.", {U"til dæmis"}},
    {U"o.s.frv.", {U"og svo framvegis"}},
    {U"þ.e.a.s.", {U"það er að segja"}},
    {U"þ.e.", {U"það er"}},
    {U"m.a.", {U"meðal annars"}},
    {U"u.þ.b.", {U"um það bil"}},
    {U"o.fl.", {U"og fleira"}},
    {U"ofl.", {U"og fleira"}},
    {U"hf.", {U"hlutafélag"}},
    {U"ehf.", {U"einkahlutafélag"}},
    {U"Rvík", {U"Reykjavík"}},
    {U"o.þ.h.", {U"og þess háttar"}},
    {U"þ.á m.", {U"þar á meðal"}},
    {U"þ.á.m.", {U"þar á meðal"}},
    {U"þ.m.t.", {U"þar með talið"}},
    {U"a.m.k.", {U"að minnsta kosti"}},
    {U"m.a.s.", {U"meira að segja"}},
    {U"e.t.v.", {U"ef til vill"}},
    {U"s.s.", {U"svo sem"}},
    {U"sbr.", {U"samanber"}},
    {U"skv.", {U"samkvæmt"}},
    {U"f.Kr.", {U"fyrir Krist"}},
    {U"e.Kr.", {U"eftir Krist"}},
    {U"ca.", {U"um það bil"}},
    {U"f. Kr.", {U"fyrir Krist"}},
    {U"e. Kr.", {U"eftir Krist"}},
    // (útg.): the editor, after a name; útg. 1978: the edition
    {U"útg.", {{U"útgefandi", after_parenthesis}, U"útgáfa"}},
    // í 13. tbl.: in the dative after í
    {U"tbl.", {{U"tölublaði", [](const ::verbalis::text::Context& context) { return context.before(2) == U"í"; }},
               U"tölublað"}},
    {U"kvk", {U"kvenna"}},
    {U"Sr.", {{U"Séra", before_name}}},
  },
  .web = {.dot = U"punktur", .at = U"hjá", .slash = U"skástrik", .hyphen = U"bandstrik", .underscore = U"undirstrik", .backslash = U"öfugt skástrik", .colon = U"tvípunktur", .tilde = U"tilda",
          .digits = {U"núll", U"eitt", U"tvö", U"þrjú", U"fjögur", U"fimm", U"sex", U"sjö", U"átta", U"níu"},
          .www = U"www"},
  .closing = {U"o.s.frv.", U"o.fl.", U"ofl.", U"o.þ.h.", U"f.Kr.", U"e.Kr.", U"f. Kr.", U"e. Kr.", U"hf.", U"ehf."}
};

} // namespace verbalis::languages::is
