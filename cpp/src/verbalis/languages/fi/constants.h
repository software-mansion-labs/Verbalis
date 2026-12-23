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

namespace verbalis::languages::fi {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

/**
 * A word as its cases are built: the nominative, the weak stem (the genitive, the inessive, the adessive...), the
 * strong stem (the illative and the essive), and the partitive, whose last vowel gives the vowel harmony.
 * kaksi: kahden, kahdessa, kahteen, kahtena, kahta
 */
struct Word {
  std::u32string_view nominative;
  std::u32string_view weak;
  std::u32string_view strong;
  std::u32string_view partitive;
};

// 0 to 10
inline constexpr std::array<Word, 11> kOnes = {{
  {U"nolla",     U"nolla",     U"nolla",     U"nollaa"},
  {U"yksi",      U"yhde",      U"yhte",      U"yhtä"},
  {U"kaksi",     U"kahde",     U"kahte",     U"kahta"},
  {U"kolme",     U"kolme",     U"kolme",     U"kolmea"},
  {U"neljä",     U"neljä",     U"neljä",     U"neljää"},
  {U"viisi",     U"viide",     U"viite",     U"viittä"},
  {U"kuusi",     U"kuude",     U"kuute",     U"kuutta"},
  {U"seitsemän", U"seitsemä",  U"seitsemä",  U"seitsemää"},
  {U"kahdeksan", U"kahdeksa",  U"kahdeksa",  U"kahdeksaa"},
  {U"yhdeksän",  U"yhdeksä",   U"yhdeksä",   U"yhdeksää"},
  {U"kymmenen",  U"kymmene",   U"kymmene",   U"kymmentä"},
}};

// The name of a channel or a series numbered 1: TV1:ssä, TV ykkösessä
inline constexpr Word kOne = {U"ykkönen", U"ykköse", U"ykköse", U"ykköstä"};

inline constexpr Word kHundred = {U"sata", U"sada", U"sata", U"sataa"};
inline constexpr Word kThousand = {U"tuhat", U"tuhanne", U"tuhante", U"tuhatta"};

// Scales above a thousand, said apart: kaksi miljoonaa viisisataatuhatta
inline constexpr std::array<std::pair<uint64_t, Word>, 5> kLargeScales = {{
  {1000000000000000000ULL, {U"triljoona", U"triljoona", U"triljoona", U"triljoonaa"}},
  {1000000000000000ULL,    {U"biljardi",  U"biljardi",  U"biljardi",  U"biljardia"}},
  {1000000000000ULL,       {U"biljoona",  U"biljoona",  U"biljoona",  U"biljoonaa"}},
  {1000000000ULL,          {U"miljardi",  U"miljardi",  U"miljardi",  U"miljardia"}},
  {1000000ULL,             {U"miljoona",  U"miljoona",  U"miljoona",  U"miljoonaa"}},
}};

// The ordinals of 0 to 10; 1 and 2 end a number (kahdeskymmenesensimmäinen) but are yhdes and kahdes inside one
inline constexpr std::array<Word, 11> kOrdinalOnes = {{
  {U"nollas",      U"nollanne",      U"nollante",      U"nollatta"},
  {U"ensimmäinen", U"ensimmäise",    U"ensimmäise",    U"ensimmäistä"},
  {U"toinen",      U"toise",         U"toise",         U"toista"},
  {U"kolmas",      U"kolmanne",      U"kolmante",      U"kolmatta"},
  {U"neljäs",      U"neljänne",      U"neljänte",      U"neljättä"},
  {U"viides",      U"viidenne",      U"viidente",      U"viidettä"},
  {U"kuudes",      U"kuudenne",      U"kuudente",      U"kuudetta"},
  {U"seitsemäs",   U"seitsemänne",   U"seitsemänte",   U"seitsemättä"},
  {U"kahdeksas",   U"kahdeksanne",   U"kahdeksante",   U"kahdeksatta"},
  {U"yhdeksäs",    U"yhdeksänne",    U"yhdeksänte",    U"yhdeksättä"},
  {U"kymmenes",    U"kymmenenne",    U"kymmenente",    U"kymmenettä"},
}};

inline constexpr Word kOneth = {U"yhdes", U"yhdenne", U"yhdente", U"yhdettä"};
inline constexpr Word kTwoth = {U"kahdes", U"kahdenne", U"kahdente", U"kahdetta"};
inline constexpr Word kHundredth = {U"sadas", U"sadanne", U"sadante", U"sadatta"};
inline constexpr Word kThousandth = {U"tuhannes", U"tuhannenne", U"tuhannente", U"tuhannetta"};
inline constexpr Word kMillionth = {U"miljoonas", U"miljoonanne", U"miljoonante", U"miljoonatta"};

// Months in the nominative; a date says them in the partitive: kuudes joulukuuta
inline const std::vector<std::u32string> kMonths = {
  U"tammikuu", U"helmikuu", U"maaliskuu", U"huhtikuu", U"toukokuu",  U"kesäkuu",
  U"heinäkuu", U"elokuu",   U"syyskuu",   U"lokakuu",  U"marraskuu", U"joulukuu"
};

// The part of a fraction: kolmasosa, kolmasosaa, kolmasosan
inline constexpr Word kPart = {U"osa", U"osa", U"osa", U"osaa"};
inline constexpr Word kPercent = {U"prosentti", U"prosenti", U"prosentti", U"prosenttia"};
inline constexpr Word kCent = {U"sentti", U"senti", U"sentti", U"senttiä"};
// A degree Celsius in a case: -30 °C:ssä, miinus kolmessakymmenessä celsiusasteessa
inline constexpr Word kCelsius = {U"celsiusaste", U"celsiusastee", U"celsiusastee", U"celsiusastetta"};

// Currencies, with the euro and the dollar read with their cents: viisi euroa viisikymmentä senttiä
inline const std::unordered_map<std::u32string, Word> kCurrencies = {
  {U"¢", kCent},
  {U"€",   {U"euro", U"euro", U"euro", U"euroa"}},             {U"EUR", {U"euro", U"euro", U"euro", U"euroa"}},
  {U"$",   {U"dollari", U"dollari", U"dollari", U"dollaria"}}, {U"USD", {U"dollari", U"dollari", U"dollari", U"dollaria"}},
  {U"£",   {U"punta", U"punna", U"punta", U"puntaa"}},         {U"GBP", {U"punta", U"punna", U"punta", U"puntaa"}},
  {U"¥",   {U"jeni", U"jeni", U"jeni", U"jeniä"}},             {U"JPY", {U"jeni", U"jeni", U"jeni", U"jeniä"}},
  {U"SEK", {U"kruunu", U"kruunu", U"kruunu", U"kruunua"}},     {U"snt", {U"sentti", U"senti", U"sentti", U"senttiä"}},
};

// Scales written short: 5 milj. euroa, 2 mrd. €
inline const std::unordered_map<std::u32string, Word> kScales = {
  {U"milj.", {U"miljoona", U"miljoona", U"miljoona", U"miljoonaa"}},
  {U"milj",  {U"miljoona", U"miljoona", U"miljoona", U"miljoonaa"}},
  {U"mrd.",  {U"miljardi", U"miljardi", U"miljardi", U"miljardia"}},
  {U"mrd",   {U"miljardi", U"miljardi", U"miljardi", U"miljardia"}},
  {U"mljd.", {U"miljardi", U"miljardi", U"miljardi", U"miljardia"}},
  {U"tuh.",  {U"tuhat", U"tuhanne", U"tuhante", U"tuhatta"}},
};

inline const std::unordered_map<std::u32string, Word> kUnits = {
  {U"mAh", {U"milliampeeritunti", U"milliampeeritunni", U"milliampeeritunti", U"milliampeerituntia"}},
  {U"x", {U"kerta", U"kerra", U"kerta", U"kertaa"}},
  {U"km",  {U"kilometri", U"kilometri", U"kilometri", U"kilometriä"}},
  {U"m",   {U"metri", U"metri", U"metri", U"metriä"}},
  {U"cm",  {U"senttimetri", U"senttimetri", U"senttimetri", U"senttimetriä"}},
  {U"mm",  {U"millimetri", U"millimetri", U"millimetri", U"millimetriä"}},
  {U"km²", {U"neliökilometri", U"neliökilometri", U"neliökilometri", U"neliökilometriä"}},
  {U"m²",  {U"neliömetri", U"neliömetri", U"neliömetri", U"neliömetriä"}},
  {U"m2",  {U"neliömetri", U"neliömetri", U"neliömetri", U"neliömetriä"}},
  {U"m³",  {U"kuutiometri", U"kuutiometri", U"kuutiometri", U"kuutiometriä"}},
  {U"ha",  {U"hehtaari", U"hehtaari", U"hehtaari", U"hehtaaria"}},
  {U"kg",  {U"kilogramma", U"kilogramma", U"kilogramma", U"kilogrammaa"}},
  {U"g",   {U"gramma", U"gramma", U"gramma", U"grammaa"}},
  {U"mg",  {U"milligramma", U"milligramma", U"milligramma", U"milligrammaa"}},
  {U"t",   {U"tonni", U"tonni", U"tonni", U"tonnia"}},
  {U"tn",  {U"tonni", U"tonni", U"tonni", U"tonnia"}},
  {U"l",   {U"litra", U"litra", U"litra", U"litraa"}},
  {U"dl",  {U"desilitra", U"desilitra", U"desilitra", U"desilitraa"}},
  {U"ml",  {U"millilitra", U"millilitra", U"millilitra", U"millilitraa"}},
  {U"TB",  {U"teratavu", U"teratavu", U"teratavu", U"teratavua"}},
  {U"GB",  {U"gigatavu", U"gigatavu", U"gigatavu", U"gigatavua"}},
  {U"MB",  {U"megatavu", U"megatavu", U"megatavu", U"megatavua"}},
  {U"Gt",  {U"gigatavu", U"gigatavu", U"gigatavu", U"gigatavua"}},
  {U"Mt",  {U"megatavu", U"megatavu", U"megatavu", U"megatavua"}},
  {U"kt",  {U"kilotavu", U"kilotavu", U"kilotavu", U"kilotavua"}},
  {U"Hz",  {U"hertsi", U"hertsi", U"hertsi", U"hertsiä"}},
  {U"W",   {U"watti", U"wati", U"watti", U"wattia"}},
  {U"kW",  {U"kilowatti", U"kilowati", U"kilowatti", U"kilowattia"}},
  {U"MW",  {U"megawatti", U"megawati", U"megawatti", U"megawattia"}},
  {U"GW",  {U"gigawatti", U"gigawati", U"gigawatti", U"gigawattia"}},
  {U"kWh", {U"kilowattitunti", U"kilowattitunni", U"kilowattitunti", U"kilowattituntia"}},
  {U"MWh", {U"megawattitunti", U"megawattitunni", U"megawattitunti", U"megawattituntia"}},
  {U"GWh", {U"gigawattitunti", U"gigawattitunni", U"gigawattitunti", U"gigawattituntia"}},
  {U"TWh", {U"terawattitunti", U"terawattitunni", U"terawattitunti", U"terawattituntia"}},
  {U"V",   {U"voltti", U"volti", U"voltti", U"volttia"}},
  {U"°C",  {U"aste", U"astee", U"astee", U"astetta"}},
  {U"° C", {U"aste", U"astee", U"astee", U"astetta"}},
  {U"℃",   {U"aste", U"astee", U"astee", U"astetta"}},
  {U"°F",  {U"fahrenheitaste", U"fahrenheitastee", U"fahrenheitastee", U"fahrenheitastetta"}},
  {U"°",   {U"aste", U"astee", U"astee", U"astetta"}},
  {U"°N",  {U"aste", U"astee", U"astee", U"astetta"}},
  {U"° N", {U"aste", U"astee", U"astee", U"astetta"}},
  {U"°S",  {U"aste", U"astee", U"astee", U"astetta"}},
  {U"° S", {U"aste", U"astee", U"astee", U"astetta"}},
  {U"°E",  {U"aste", U"astee", U"astee", U"astetta"}},
  {U"° E", {U"aste", U"astee", U"astee", U"astetta"}},
  {U"°W",  {U"aste", U"astee", U"astee", U"astetta"}},
  {U"° W", {U"aste", U"astee", U"astee", U"astetta"}},
  {U"h",   {U"tunti", U"tunni", U"tunti", U"tuntia"}},
  {U"min", {U"minuutti", U"minuuti", U"minuutti", U"minuuttia"}},
  {U"s",   {U"sekunti", U"sekunni", U"sekunti", U"sekuntia"}},
  {U"hv",  {U"hevosvoima", U"hevosvoima", U"hevosvoima", U"hevosvoimaa"}},
  {U"dB",  {U"desibeli", U"desibeli", U"desibeli", U"desibeliä"}},
  {U"px",  {U"pikseli", U"pikseli", U"pikseli", U"pikseliä"}},
  {U"§",   {U"pykälä", U"pykälä", U"pykälä", U"pykälää"}},
  {U"kpl", {U"kappale", U"kappalee", U"kappalee", U"kappaletta"}},
  {U"as.", {U"asukas", U"asukkaa", U"asukkaa", U"asukasta"}},
};

/**
 * Nouns often counted, whose case decides the case of the number before them where the ending alone can't (the -sta
 * of viidestä prosentista is also the partitive of viisi ihmistä). A word ending in one of their forms is taken as a
 * compound of it: neliömetrillä.
 */
inline const std::vector<Word> kNouns = {
  {U"prosentti", U"prosenti", U"prosentti", U"prosenttia"}, {U"euro", U"euro", U"euro", U"euroa"},
  {U"sentti", U"senti", U"sentti", U"senttiä"},             {U"dollari", U"dollari", U"dollari", U"dollaria"},
  {U"vuosi", U"vuode", U"vuote", U"vuotta"},                {U"kuukausi", U"kuukaude", U"kuukaute", U"kuukautta"},
  {U"vuorokausi", U"vuorokaude", U"vuorokaute", U"vuorokautta"}, {U"viikko", U"viiko", U"viikko", U"viikkoa"},
  {U"päivä", U"päivä", U"päivä", U"päivää"},                {U"tunti", U"tunni", U"tunti", U"tuntia"},
  {U"minuutti", U"minuuti", U"minuutti", U"minuuttia"},     {U"sekunti", U"sekunni", U"sekunti", U"sekuntia"},
  {U"kerta", U"kerra", U"kerta", U"kertaa"},                {U"henkilö", U"henkilö", U"henkilö", U"henkilöä"},
  {U"ihminen", U"ihmise", U"ihmise", U"ihmistä"},           {U"asukas", U"asukkaa", U"asukkaa", U"asukasta"},
  {U"lapsi", U"lapse", U"lapse", U"lasta"},                 {U"nainen", U"naise", U"naise", U"naista"},
  {U"mies", U"miehe", U"miehe", U"miestä"},                 {U"metri", U"metri", U"metri", U"metriä"},
  {U"kilo", U"kilo", U"kilo", U"kiloa"},                    {U"tonni", U"tonni", U"tonni", U"tonnia"},
  {U"litra", U"litra", U"litra", U"litraa"},                {U"aste", U"astee", U"astee", U"astetta"},
  {U"piste", U"pistee", U"pistee", U"pistettä"},            {U"maali", U"maali", U"maali", U"maalia"},
  {U"ottelu", U"ottelu", U"ottelu", U"ottelua"},            {U"ääni", U"ääne", U"ääne", U"ääntä"},
  {U"paikka", U"paika", U"paikka", U"paikkaa"},             {U"kunta", U"kunna", U"kunta", U"kuntaa"},
  {U"kaupunki", U"kaupungi", U"kaupunki", U"kaupunkia"},    {U"talo", U"talo", U"talo", U"taloa"},
  {U"luokka", U"luoka", U"luokka", U"luokkaa"},             {U"kierros", U"kierrokse", U"kierrokse", U"kierrosta"},
  {U"tapaus", U"tapaukse", U"tapaukse", U"tapausta"},       {U"jäsen", U"jäsene", U"jäsene", U"jäsentä"},
  {U"potilas", U"potilaa", U"potilaa", U"potilasta"},       {U"kappale", U"kappalee", U"kappalee", U"kappaletta"},
  {U"hehtaari", U"hehtaari", U"hehtaari", U"hehtaaria"},    {U"miljoona", U"miljoona", U"miljoona", U"miljoonaa"},
  {U"miljardi", U"miljardi", U"miljardi", U"miljardia"},    {U"sija", U"sija", U"sija", U"sijaa"},
  {U"työntekijä", U"työntekijä", U"työntekijä", U"työntekijää"}, {U"pelaaja", U"pelaaja", U"pelaaja", U"pelaajaa"},
  {U"opiskelija", U"opiskelija", U"opiskelija", U"opiskelijaa"}, {U"osallistuja", U"osallistuja", U"osallistuja", U"osallistujaa"},
};

// Words after a number which look inflected but are not what it counts: klo 12 mennessä, 3 vastaan, 5 jälkeen
inline const std::unordered_set<std::u32string> kNotCounted = {
  U"alkaen", U"asti", U"saakka", U"lähtien", U"mennessä", U"jälkeen", U"aikana", U"aikaan", U"välillä", U"kanssa",
  U"vuoksi", U"takia", U"lisäksi", U"ennen", U"sitten", U"mukaan", U"verran", U"vastaan", U"ilman", U"varten",
  U"kautta", U"luona", U"alla", U"yllä", U"päällä", U"sisällä", U"kesken", U"myöten", U"maissa", U"tienoilla",
  U"paikkeilla", U"kieppeillä", U"aikoihin", U"joukossa", U"joukosta", U"joukkoon", U"osalta", U"puolella",
  U"puolelta", U"puolesta", U"ohella", U"ympärillä", U"edellä", U"takana", U"jäljessä", U"kuluttua", U"kuluessa",
  U"päästä", U"yhteensä", U"kaikkiaan", U"ainoastaan", U"kokonaan", U"takaisin", U"enemmän", U"vähemmän",
  U"aiemmin", U"myöhemmin", U"aikaisemmin", U"yhdessä", U"ollessa", U"ollen", U"aamulla", U"illalla", U"yöllä",
  U"päivällä", U"aamupäivällä", U"iltapäivällä", U"jossa", U"josta", U"johon", U"jolla", U"jolta", U"jolle",
  U"jonka", U"joiden", U"joissa", U"joista", U"joihin", U"joilla", U"joille", U"missä", U"mistä", U"mihin",
  U"millä", U"miltä", U"mille", U"minkä", U"siinä", U"siitä", U"siihen", U"sillä", U"siltä", U"sille", U"tässä",
  U"tästä", U"tähän", U"tällä", U"tältä", U"tälle", U"tämän", U"niissä", U"niistä", U"niihin", U"niillä",
  U"niille", U"niiden", U"heidän", U"meidän", U"teidän", U"hänen", U"minun", U"sinun", U"kuin", U"niin",
  U"lukemin"
};

// Words before a number which make it a name or a label, said in the nominative: kello 12, sivulla 5, numero 3
inline const std::unordered_set<std::u32string> kLabels = {
  U"kello", U"klo", U"numero", U"numerossa", U"numeroon", U"numerosta", U"nro", U"sivu", U"sivulla", U"sivulta", U"sivun", U"luku", U"luvussa", U"kohta",
  U"kohdassa", U"pykälä", U"pykälän", U"pykälässä", U"artikla", U"artiklan", U"artiklassa", U"linja", U"linjan",
  U"linjalla", U"versio", U"versiossa", U"huone", U"huoneessa", U"tie", U"tiellä", U"valtatie", U"valtatiellä",
  U"kantatie", U"kantatiellä", U"sija", U"sijalla", U"sijalle", U"sijalta", U"ryhmä", U"ryhmässä", U"kanava",
  U"kanavalla", U"raita", U"vaalipiiri", U"lohko", U"lohkossa"
};

// Starts of words before a year, which make a four-digit number a year, said in the nominative: vuonna 2022 aikana
inline const Keys kYearCues = {
  U"vuo", U"kausi", U"kauden", U"kaudella", U"kaudesta", U"kauteen", U"keväällä", U"kesällä", U"syksyllä",
  U"talvella", U"keväänä", U"kesänä", U"syksynä", U"talvena", U"tammikuu", U"helmikuu", U"maaliskuu", U"huhtikuu",
  U"toukokuu", U"kesäkuu", U"heinäkuu", U"elokuu", U"syyskuu", U"lokakuu", U"marraskuu", U"joulukuu"
};

// A league's tier after a Roman numeral: III-divisioonan, kolmannen divisioonan
inline const Keys kTiers = {U"-divisioona", U"-divisioonan", U"-divisioonassa", U"-divisioonaan", U"-divisioonasta"};

// Parts of the names of military units, which an ordinal before them agrees with: 6. Jääkärirykmentistä
inline constexpr std::array<std::u32string_view, 7> kTroops = {U"rykment", U"pataljoon", U"prikaat", U"divisioon",
                                                               U"armeijakun", U"laivue", U"komppani"};

// Starts of words of sport and votes, which make a range of small numbers a score: voitti 3–1, äänin 7–4
inline const Keys kSportWords = {
  U"ottelu", U"voit", U"häv", U"tappio", U"maali", U"tasapel", U"tasoit", U"johto", U"johdo", U"erässä", U"erän",
  U"jatkoaj", U"liiga", U"peli", U"finaali", U"välierä", U"joukkue", U"äänin", U"lopputulos",
  U"lukemin", U"yhteismaalein", U"maalein", U"kaatui", U"turnau", U"kavens", U"karkas", U"puoliaja", U"vieraissa",
  U"kotikentä", U"veikkausliiga", U"nhl", U"khl", U"mestaruus", U"cup", U"osuma", U"rangaistuslauka", U"sarja",
  U"kotijoukkue", U"vierasjoukkue", U"tilanteessa", U"tilanne", U"murska", U"murjo", U"kukist", U"kaatoi", U"nujersi"
};

// Kustaa III (Kustaa kolmas), osa III (osa kolme), II maailmansota (toinen maailmansota)
inline const RomanCues kRomanCues = {
  .names = {
    U"kustaa", U"kaarle", U"juhana", U"eerik", U"erik", U"aleksanteri", U"nikolai", U"pietari", U"katariina",
    U"elisabet", U"elisabeth", U"kristian", U"fredrik", U"frederik", U"olavi", U"olav", U"ludvig", U"henrik",
    U"yrjö", U"edvard", U"vilhelm", U"wilhelm", U"frans", U"leopold", U"napoleon", U"paavali", U"johannes",
    U"benedictus", U"pius", U"leo", U"gregorius", U"sigismund", U"ivan", U"aleksei", U"kristiina", U"filip",
    U"ludvig", U"maria", U"ramses", U"harald", U"haakon", U"magnus", U"margareeta", U"margrethe", U"kaarlo",
    U"george", U"charles", U"richard", U"henry", U"edward", U"james", U"william", U"louis", U"ludvik", U"otto",
    U"rudolf", U"ferdinand", U"umberto", U"vittorio", U"juan", U"carlos", U"felipe", U"alfonso", U"mehmed",
    U"selim", U"abdullah", U"hussein", U"faisal", U"innocentius", U"urbanus", U"clemens", U"bonifatius", U"konstantin", U"kambyses",
    U"malcolm", U"albrekt", U"ahmed", U"demetrios", U"sixtus", U"isabel"
  },
  .before = {U"osa", U"osassa", U"osan", U"luku", U"luvussa", U"vaihe", U"kausi", U"liite", U"kirja", U"nide"},
  .after = {
    U"maailmansota", U"maailmansodan", U"maailmansodassa", U"maailmansotaa", U"maailmansodasta",
    U"maailmansotaan", U"vuosisata", U"vuosisadan", U"vuosisadalla"
  }
};

// The 80s, Rollin 40s, MNet 20's: an English decade, said in English after "the" or a name
inline const Keys kDecadeSuffixes = {U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true};
inline constexpr std::array<std::u32string_view, 8> kEnglishDecades = {
  U"twenties", U"thirties", U"forties", U"fifties", U"sixties", U"seventies", U"eighties", U"nineties"
};

// 6.12.1917, 6.12.: the day, the month, and maybe the year, with a dot closing the month
inline const DateFormat kDateFormat = {
  .separators = U".", .boundaries = U".,", .year_required = false, .short_year = false, .closing_separator = true
};

// 040 123 4567, 0295 416 194, 09-123 4567, 050-1234567: an area code with a leading zero, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{2, 4}, {3, 4}, {3, 4}}, .separators = U"- ", .leading_zero = true},
  {.groups = {{2, 3}, {6, 8}}, .separators = U"-", .leading_zero = true}
};

// A compass point after degrees, read after them: 4°W, neljä astetta läntistä pituutta; 70°49′S
inline const std::unordered_map<std::u32string, std::u32string> kCompass = {
  {U"N", U"pohjoista leveyttä"}, {U"S", U"eteläistä leveyttä"}, {U"E", U"itäistä pituutta"}, {U"W", U"läntistä pituutta"}
};

// What an amount is counted by after a slash: 80 km/h, viisi euroa kilolta
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"h", U"tunnissa"},      {U"t", U"tunnissa"},       {U"s", U"sekunnissa"},      {U"min", U"minuutissa"},
  {U"kk", U"kuukaudessa"},  {U"v", U"vuodessa"},       {U"vrk", U"vuorokaudessa"}, {U"kg", U"kilolta"},
  {U"l", U"litralta"},      {U"km", U"kilometriltä"},  {U"m²", U"neliömetriltä"},  {U"m2", U"neliömetriltä"},
  {U"kWh", U"kilowattitunnilta"}, {U"MWh", U"megawattitunnilta"}, {U"hlö", U"henkilöltä"}, {U"k", U"kuukaudessa"},
  {U"ha", U"hehtaarilta"},  {U"ha/v", U"hehtaarilta vuodessa"}
};

inline const Notation kNotation = {
  .group_separators = U". \u00a0\u202f", .decimal_separators = U",.", .time_separators = U":.",
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true, .short_seasons = true,
  .per = kPer,
  .code_cues = {U"numero", U"id"},
  .duration_cues = {U"kest"},
  .duration_phrases = {U"kesto on", U"kesto oli", U"kesti vain", U"kesti noin"},
  .minute_words = {U"minuuttia", U"min"},
  .versions = {U"versio", U"version", U"versiota"}
};

// Words between numbers: 2.0.1, 10.0.0.51, 1920x1080, 3–1, -5, 2 + 2, 3 1/2; ranges are read in their cases
inline const Joiners kJoiners = {
  .point = U"piste", .dot = U"piste", .range = U" ", .by = U"kertaa", .score = U"-", .minus = U"miinus",
  .plus = U"plus", .fraction = U" ja ", .half = U" ja puoli"
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"puoli"}, {{1, 4}, U"neljännes"}, {{3, 4}, U"kolme neljäsosaa"},
  // Names, not fractions: 24/7
  {{24, 7}, U"kaksikymmentäneljä seitsemän"}
};

using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Context;
using ::verbalis::text::Readings;

// A minus standing apart before degrees, not a dash between two numbers: - 31 astetta
inline bool before_degrees(const Context& context) {
  std::u32string_view head = context.head(), tail = context.tail();
  std::u32string previous = context.before();
  return (head.empty() || ::verbalis::text::unicode::isspace(head.back())) &&
         (previous.empty() || !::verbalis::text::unicode::isdigit(previous.back())) && tail.size() >= 2 &&
         tail[0] == U' ' && ::verbalis::text::unicode::isdigit(tail[1]) && context.after(2).starts_with(U"aste");
}

// A prime after minutes with a decimal, which CoordinatePattern leaves: 24°57,3', viisikymmentäseitsemän pilkku kolme
// minuuttia
inline bool after_decimal_minutes(const Context& context) {
  std::u32string previous = context.before();
  size_t degree = previous.find(U'°');
  return degree != std::u32string::npos && previous.find(U',', degree) != std::u32string::npos &&
         ::verbalis::text::unicode::isdigit(previous.back()) && !context.head().empty() &&
         ::verbalis::text::unicode::isdigit(context.head().back());
}

inline const Readings kSymbols = {
  {U"§§", {U"pykälät"}},
  {U"&", {U"ja"}},      {U"€", {U"euroa"}},      {U"$", {U"dollaria"}},  {U"£", {U"puntaa"}},   {U"+", {U"plus"}},
  {U"=", {U"on yhtä kuin"}}, {U"@", {U"ät"}},    {U"%", {U"prosenttia"}}, {U"°", {U"astetta"}}, {U"#", {{U"sharp", ::verbalis::text::after_note}, U"risuaita"}},
  {U"²", {U"toiseen"}}, {U"π", {U"pii"}},        {U"×", {U"kertaa"}}, {U"÷", {U"jaettuna luvulla"}},     {U"½", {U"puoli"}},   {U"§", {U"pykälä"}},
  {U"±", {U"plus miinus"}},
  {U"‰", {U"promillea"}},
  {U"+/-", {U"plus miinus"}},
  {U"≥", {U"suurempi tai yhtä suuri kuin"}},
  {U"≤", {U"pienempi tai yhtä suuri kuin"}},
  // Only before a number: p<0.05, ~€145
  {U"<", {{U"pienempi kuin", compares_name}, {U"alle", before_value}}},
  {U">", {{U"suurempi kuin", compares_name}, {U"yli", before_value}}},
  {U"~", {{U"noin", before_value}}},
  {U"≈", {{U"noin", before_value}}},
  // Only between numbers: B*256
  {U"*", {{U"kertaa", between_numbers}}},
  {U"-", {{U"miinus", before_degrees}}},
  {U"'", {{U"minuuttia", after_decimal_minutes}}},
  {U"′", {{U"minuuttia", after_decimal_minutes}}}
};

// After a number: 5 v. (vuotta); mm. (muun muassa) is not, but 5 mm. is
inline bool after_number(const Context& context) {
  std::u32string previous = context.before();
  return !previous.empty() && ::verbalis::text::unicode::isdigit(previous.back());
}

inline bool not_after_number(const Context& context) {
  return !after_number(context);
}

// Before a four-digit year or a day of a month: s. 1950, s. 28. elokuuta (syntynyt), k. 2006 (kuollut); but s. 45 (sivu)
inline bool before_year(const Context& context) {
  std::u32string next = context.after();
  bool digits = !next.empty() && std::ranges::all_of(next, ::verbalis::text::unicode::isdigit);
  return digits && ((next.size() == 4 && (next[0] == U'1' || next[0] == U'2')) ||
                    (next.size() <= 2 && context.after(2).ends_with(U"kuuta")));
}

// Before a phone number: p. 040 123 (puhelin), but p. 229 is a page
inline bool before_phone(const Context& context) {
  std::u32string next = context.after();
  return next.size() >= 2 && next[0] == U'0' && ::verbalis::text::unicode::isdigit(next[1]);
}

// Before a date: la 29.1.
inline bool before_date(const Context& context) {
  std::u32string next = context.after();
  return !next.empty() && ::verbalis::text::unicode::isdigit(next[0]) && next.find(U'.') != std::u32string::npos;
}

using ::verbalis::steps::Terms;

inline const Terms kTerms = {
  .abbreviations = {
    {U"vs.", {{U"versus", before_name}, {U"versus", before_number}}}, // but vs. kaupunginjohtaja: virkaa tekevä
    {U"#", {{U"numero", before_number}}},
    {U"No.", {{U"numero", before_number}}},
    // Before a number only: klo 8, n. 50, nro 5
    {U"klo", {{U"kello", before_number}}},
    {U"Klo", {{U"Kello", before_number}}},
    {U"n.", {{U"noin", before_number}}},
    {U"nro", {{U"numero", before_number}}},
    {U"nro.", {{U"numero", before_number}}},
    {U"Nro", {{U"numero", before_number}}},
    {U"n:o", {{U"numero", before_number}}},
    {U"nrot", {{U"numerot", before_number}}},
    {U"v.", {{U"vuonna", before_number}, {U"vuotta", after_number}}},
    {U"s.", {{U"syntynyt", before_year}, {U"sivu", before_number}}},
    {U"k.", {{U"kuollut", before_year}}},
    // An element after its mass number, in a case: 238 U:a (uraania)
    {U"U:a", {{U"uraania", after_number}}},
    {U"Pu:ta", {{U"plutoniumia", after_number}}},
    {U"C:tä", {{U"hiiltä", after_number}}},
    {U"puh.", {{U"puhelin", before_number}}},
    {U"p.", {{U"puhelin", before_phone}}},
    {U"P.", {{U"puhelin", before_phone}}},
    // A weekday before a date: la 29.1. (lauantaina); a range of weekdays: ma-pe (maanantaista perjantaihin)
    {U"ma", {{U"maanantaina", before_date}}},
    {U"ti", {{U"tiistaina", before_date}}},
    {U"ke", {{U"keskiviikkona", before_date}}},
    {U"to", {{U"torstaina", before_date}}},
    {U"pe", {{U"perjantaina", before_date}}},
    {U"la", {{U"lauantaina", before_date}}},
    {U"su", {{U"sunnuntaina", before_date}}},
    {U"ma-pe", {U"maanantaista perjantaihin"}},
    {U"ma-to", {U"maanantaista torstaihin"}},
    {U"ma-la", {U"maanantaista lauantaihin"}},
    {U"ma-su", {U"maanantaista sunnuntaihin"}},
    {U"ti-pe", {U"tiistaista perjantaihin"}},
    {U"pe-su", {U"perjantaista sunnuntaihin"}},
    {U"la-su", {U"lauantaista sunnuntaihin"}},
    // Before a name: prof. Virtanen, tri Lehtonen
    {U"prof.", {{U"professori", before_name}}},
    {U"Prof.", {{U"professori", before_name}}},
    {U"tri", {{U"tohtori", before_name}}},
    {U"dos.", {{U"dosentti", before_name}}},
    {U"Dr.", {{U"tohtori", before_name}}},
    // Anywhere
    {U"esim.", {U"esimerkiksi"}},
    {U"Esim.", {U"Esimerkiksi"}},
    {U"mm.", {{U"muun muassa", not_after_number}}},
    {U"Mm.", {U"Muun muassa"}},
    {U"ns.", {U"niin sanottu"}},
    {U"jne.", {U"ja niin edelleen"}},
    {U"ym.", {U"ynnä muuta"}},
    {U"yms.", {U"ynnä muuta sellaista"}},
    {U"tms.", {U"tai muuta sellaista"}},
    {U"ts.", {U"toisin sanoen"}},
    {U"vrt.", {U"vertaa"}},
    {U"ks.", {U"katso"}},
    {U"ko.", {U"kyseinen"}},
    {U"ent.", {U"entinen"}},
    {U"lk.", {U"luokka"}},
    {U"eKr.", {U"ennen Kristusta"}},
    {U"jKr.", {U"jälkeen Kristuksen"}},
    {U"eaa.", {U"ennen ajanlaskun alkua"}},
    {U"eaa", {U"ennen ajanlaskun alkua"}},
    {U"jaa.", {U"jälkeen ajanlaskun alun"}},
    {U"Oy", {U"osakeyhtiö"}},
    {U"Oy:n", {U"osakeyhtiön"}},
    {U"Oyj", {U"julkinen osakeyhtiö"}},
    {U"Oyj:n", {U"julkisen osakeyhtiön"}},
    {U"ry", {U"rekisteröity yhdistys"}},
    {U"ry:n", {U"rekisteröidyn yhdistyksen"}},
    {U"pj.", {U"puheenjohtaja"}},
    {U"huom.", {U"huomaa"}},
    {U"o.s.", {U"omaa sukua"}},
  },
  .web = {.dot = U"piste", .at = U"ät", .slash = U"kauttaviiva", .hyphen = U"viiva", .underscore = U"alaviiva", .backslash = U"kenoviiva", .colon = U"kaksoispiste", .tilde = U"tilde",
          .digits = {U"nolla", U"yksi", U"kaksi", U"kolme", U"neljä", U"viisi", U"kuusi", U"seitsemän", U"kahdeksan",
                     U"yhdeksän"},
          .www = U"www"},
  .closing = {U"jne.", U"ym.", U"yms.", U"tms.", U"eaa.", U"jaa."}
};

} // namespace verbalis::languages::fi
