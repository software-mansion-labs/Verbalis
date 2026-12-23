#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/context.h>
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

namespace verbalis::languages::ro {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::text::Keys;

// A noun a number counts, with its gender: un leu, doi lei; o tonă, două tone; un kilogram, două kilograme
struct Noun {
  std::u32string one;
  std::u32string many;
  Gender gender;
};

// The numbers alone, as counted: unu, doi (două before a feminine or neuter plural)
inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"zero",        U"unu",          U"doi",         U"trei",          U"patru",
  U"cinci",       U"șase",         U"șapte",       U"opt",           U"nouă",
  U"zece",        U"unsprezece",   U"doisprezece", U"treisprezece",  U"paisprezece",
  U"cincisprezece", U"șaisprezece", U"șaptesprezece", U"optsprezece", U"nouăsprezece"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"", U"douăzeci", U"treizeci", U"patruzeci", U"cincizeci", U"șaizeci", U"șaptezeci", U"optzeci", U"nouăzeci"
};

// The scales a number is said in, largest first: o mie, două mii, un milion, douăzeci de milioane
inline const std::vector<std::pair<uint64_t, Noun>> kScaleNouns = {
  {1000000000000000000ULL, {U"trilion", U"trilioane", Gender::NEUTER}},
  {1000000000000000ULL, {U"biliard", U"biliarde", Gender::NEUTER}},
  {1000000000000ULL, {U"bilion", U"bilioane", Gender::NEUTER}},
  {1000000000ULL, {U"miliard", U"miliarde", Gender::NEUTER}},
  {1000000ULL, {U"milion", U"milioane", Gender::NEUTER}},
  {1000ULL, {U"mie", U"mii", Gender::FEMININE}}
};

inline const std::vector<std::u32string> kMonths = {
  U"ianuarie", U"februarie", U"martie",     U"aprilie",   U"mai",       U"iunie",
  U"iulie",    U"august",    U"septembrie", U"octombrie", U"noiembrie", U"decembrie"
};

inline const std::unordered_map<std::u32string, Noun> kCurrencies = {
  {U"¢", {U"cent", U"cenți", Gender::MASCULINE}},
  {U"lei", {U"leu", U"lei", Gender::MASCULINE}},        {U"leu", {U"leu", U"lei", Gender::MASCULINE}},
  {U"RON", {U"leu", U"lei", Gender::MASCULINE}},        {U"MDL", {U"leu", U"lei", Gender::MASCULINE}},
  {U"bani", {U"ban", U"bani", Gender::MASCULINE}},
  {U"€", {U"euro", U"euro", Gender::MASCULINE}},        {U"euro", {U"euro", U"euro", Gender::MASCULINE}},
  {U"EUR", {U"euro", U"euro", Gender::MASCULINE}},
  {U"$", {U"dolar", U"dolari", Gender::MASCULINE}},     {U"USD", {U"dolar", U"dolari", Gender::MASCULINE}},
  {U"dolari", {U"dolar", U"dolari", Gender::MASCULINE}}, {U"US$", {U"dolar", U"dolari", Gender::MASCULINE}},
  {U"£", {U"liră sterlină", U"lire sterline", Gender::FEMININE}},
  {U"GBP", {U"liră sterlină", U"lire sterline", Gender::FEMININE}},
  {U"CHF", {U"franc elvețian", U"franci elvețieni", Gender::MASCULINE}},
  {U"¥", {U"yen", U"yeni", Gender::MASCULINE}},          {U"JPY", {U"yen", U"yeni", Gender::MASCULINE}},
  {U"ruble", {U"rublă", U"ruble", Gender::FEMININE}},   {U"RUB", {U"rublă", U"ruble", Gender::FEMININE}},
  {U"HUF", {U"forint", U"forinți", Gender::MASCULINE}}, {U"UAH", {U"grivnă", U"grivne", Gender::FEMININE}}
};

// The hundredth of a currency, by its singular: doisprezece lei și cincizeci de bani
inline const std::unordered_map<std::u32string, Noun> kCents = {
  {U"leu", {U"ban", U"bani", Gender::MASCULINE}},
  {U"euro", {U"cent", U"cenți", Gender::MASCULINE}},
  {U"dolar", {U"cent", U"cenți", Gender::MASCULINE}}
};

inline const std::unordered_map<std::u32string, Noun> kScales = {
  {U"milion", {U"milion", U"milioane", Gender::NEUTER}},   {U"milioane", {U"milion", U"milioane", Gender::NEUTER}},
  {U"mil.", {U"milion", U"milioane", Gender::NEUTER}},     {U"mil", {U"milion", U"milioane", Gender::NEUTER}},
  {U"mln.", {U"milion", U"milioane", Gender::NEUTER}},     {U"mln", {U"milion", U"milioane", Gender::NEUTER}},
  {U"miliard", {U"miliard", U"miliarde", Gender::NEUTER}}, {U"miliarde", {U"miliard", U"miliarde", Gender::NEUTER}},
  {U"mld.", {U"miliard", U"miliarde", Gender::NEUTER}},    {U"mld", {U"miliard", U"miliarde", Gender::NEUTER}},
  {U"mii", {U"mie", U"mii", Gender::FEMININE}},            {U"k", {U"mie", U"mii", Gender::FEMININE}}
};

inline const std::unordered_map<std::u32string, Noun> kUnits = {
  {U"mAh", {U"miliamper-oră", U"miliamperi-oră", Gender::MASCULINE}},
  {U"x", {U"dată", U"ori", Gender::FEMININE}},
  {U"km", {U"kilometru", U"kilometri", Gender::MASCULINE}},
  {U"m", {U"metru", U"metri", Gender::MASCULINE}},
  {U"cm", {U"centimetru", U"centimetri", Gender::MASCULINE}},
  {U"mm", {U"milimetru", U"milimetri", Gender::MASCULINE}},
  {U"mp", {U"metru pătrat", U"metri pătrați", Gender::MASCULINE}},
  {U"m²", {U"metru pătrat", U"metri pătrați", Gender::MASCULINE}},
  {U"m2", {U"metru pătrat", U"metri pătrați", Gender::MASCULINE}},
  {U"km²", {U"kilometru pătrat", U"kilometri pătrați", Gender::MASCULINE}},
  {U"mc", {U"metru cub", U"metri cubi", Gender::MASCULINE}},
  {U"m³", {U"metru cub", U"metri cubi", Gender::MASCULINE}},
  {U"ha", {U"hectar", U"hectare", Gender::NEUTER}},
  {U"kg", {U"kilogram", U"kilograme", Gender::NEUTER}},
  {U"g", {U"gram", U"grame", Gender::NEUTER}},
  {U"gr", {U"gram", U"grame", Gender::NEUTER}},
  {U"mg", {U"miligram", U"miligrame", Gender::NEUTER}},
  {U"µg", {U"microgram", U"micrograme", Gender::NEUTER}},
  {U"μg", {U"microgram", U"micrograme", Gender::NEUTER}},
  {U"t", {U"tonă", U"tone", Gender::FEMININE}},
  {U"l", {U"litru", U"litri", Gender::MASCULINE}},
  {U"ml", {U"mililitru", U"mililitri", Gender::MASCULINE}},
  {U"h", {U"oră", U"ore", Gender::FEMININE}},
  {U"min", {U"minut", U"minute", Gender::NEUTER}},
  {U"s", {U"secundă", U"secunde", Gender::FEMININE}},
  {U"sec", {U"secundă", U"secunde", Gender::FEMININE}},
  {U"°C", {U"grad Celsius", U"grade Celsius", Gender::NEUTER}},
  {U"° C", {U"grad Celsius", U"grade Celsius", Gender::NEUTER}},
  {U"℃", {U"grad Celsius", U"grade Celsius", Gender::NEUTER}},
  {U"°F", {U"grad Fahrenheit", U"grade Fahrenheit", Gender::NEUTER}},
  {U"°", {U"grad", U"grade", Gender::NEUTER}},
  {U"km/h", {U"kilometru pe oră", U"kilometri pe oră", Gender::MASCULINE}},
  {U"m/s", {U"metru pe secundă", U"metri pe secundă", Gender::MASCULINE}},
  {U"W", {U"watt", U"wați", Gender::MASCULINE}},
  {U"kW", {U"kilowatt", U"kilowați", Gender::MASCULINE}},
  {U"KW", {U"kilowatt", U"kilowați", Gender::MASCULINE}},
  {U"MW", {U"megawatt", U"megawați", Gender::MASCULINE}},
  {U"GW", {U"gigawatt", U"gigawați", Gender::MASCULINE}},
  {U"kWh", {U"kilowatt-oră", U"kilowați-oră", Gender::MASCULINE}},
  {U"MWh", {U"megawatt-oră", U"megawați-oră", Gender::MASCULINE}},
  {U"GWh", {U"gigawatt-oră", U"gigawați-oră", Gender::MASCULINE}},
  {U"V", {U"volt", U"volți", Gender::MASCULINE}},
  {U"kV", {U"kilovolt", U"kilovolți", Gender::MASCULINE}},
  {U"Hz", {U"hertz", U"hertzi", Gender::MASCULINE}},
  {U"MHz", {U"megahertz", U"megahertzi", Gender::MASCULINE}},
  {U"GB", {U"gigabyte", U"gigabyți", Gender::MASCULINE}},
  {U"MB", {U"megabyte", U"megabyți", Gender::MASCULINE}},
  {U"TB", {U"terabyte", U"terabyți", Gender::MASCULINE}},
  {U"Mbps", {U"megabit pe secundă", U"megabiți pe secundă", Gender::MASCULINE}},
  {U"CP", {U"cal-putere", U"cai-putere", Gender::MASCULINE}},
  {U"dB", {U"decibel", U"decibeli", Gender::MASCULINE}},
  {U"kcal", {U"kilocalorie", U"kilocalorii", Gender::FEMININE}}
};

// The gender of nouns most often counted in the news, singular and plural, with the diacritics of DOOM3 (ș, ț) and
// the common forms without them; other nouns are guessed from their endings (see gender_of)
inline const std::unordered_map<std::u32string, Gender> kNouns = {
  // Masculine: un an, doi ani
  {U"an", Gender::MASCULINE},          {U"ani", Gender::MASCULINE},        {U"leu", Gender::MASCULINE},
  {U"lei", Gender::MASCULINE},         {U"ban", Gender::MASCULINE},        {U"bani", Gender::MASCULINE},
  {U"euro", Gender::MASCULINE},        {U"dolar", Gender::MASCULINE},      {U"dolari", Gender::MASCULINE},
  {U"cent", Gender::MASCULINE},        {U"cenți", Gender::MASCULINE},      {U"om", Gender::MASCULINE},
  {U"oameni", Gender::MASCULINE},      {U"copil", Gender::MASCULINE},      {U"copii", Gender::MASCULINE},
  {U"metru", Gender::MASCULINE},       {U"metri", Gender::MASCULINE},      {U"kilometru", Gender::MASCULINE},
  {U"kilometri", Gender::MASCULINE},   {U"litru", Gender::MASCULINE},      {U"litri", Gender::MASCULINE},
  {U"pacient", Gender::MASCULINE},     {U"pacienți", Gender::MASCULINE},   {U"elev", Gender::MASCULINE},
  {U"elevi", Gender::MASCULINE},       {U"student", Gender::MASCULINE},    {U"studenți", Gender::MASCULINE},
  {U"jucător", Gender::MASCULINE},     {U"jucători", Gender::MASCULINE},   {U"angajat", Gender::MASCULINE},
  {U"angajați", Gender::MASCULINE},    {U"cetățean", Gender::MASCULINE},   {U"cetățeni", Gender::MASCULINE},
  {U"român", Gender::MASCULINE},       {U"români", Gender::MASCULINE},     {U"polițist", Gender::MASCULINE},
  {U"polițiști", Gender::MASCULINE},   {U"pompier", Gender::MASCULINE},    {U"pompieri", Gender::MASCULINE},
  {U"medic", Gender::MASCULINE},       {U"medici", Gender::MASCULINE},     {U"membru", Gender::MASCULINE},
  {U"membri", Gender::MASCULINE},      {U"deputat", Gender::MASCULINE},    {U"deputați", Gender::MASCULINE},
  {U"senator", Gender::MASCULINE},     {U"senatori", Gender::MASCULINE},   {U"candidat", Gender::MASCULINE},
  {U"candidați", Gender::MASCULINE},   {U"turist", Gender::MASCULINE},     {U"turiști", Gender::MASCULINE},
  {U"militar", Gender::MASCULINE},     {U"militari", Gender::MASCULINE},   {U"soldat", Gender::MASCULINE},
  {U"soldați", Gender::MASCULINE},     {U"locuitor", Gender::MASCULINE},   {U"locuitori", Gender::MASCULINE},
  {U"participant", Gender::MASCULINE}, {U"participanți", Gender::MASCULINE}, {U"bărbat", Gender::MASCULINE},
  {U"bărbați", Gender::MASCULINE},     {U"băiat", Gender::MASCULINE},      {U"băieți", Gender::MASCULINE},
  {U"frate", Gender::MASCULINE},       {U"frați", Gender::MASCULINE},      {U"fiu", Gender::MASCULINE},
  {U"fii", Gender::MASCULINE},         {U"câine", Gender::MASCULINE},      {U"câini", Gender::MASCULINE},
  {U"pas", Gender::MASCULINE},         {U"pași", Gender::MASCULINE},       {U"ministru", Gender::MASCULINE},
  {U"miniștri", Gender::MASCULINE},    {U"primar", Gender::MASCULINE},     {U"primari", Gender::MASCULINE},
  {U"profesor", Gender::MASCULINE},    {U"profesori", Gender::MASCULINE},  {U"salariat", Gender::MASCULINE},
  {U"salariați", Gender::MASCULINE},   {U"vecin", Gender::MASCULINE},      {U"vecini", Gender::MASCULINE},
  {U"pensionar", Gender::MASCULINE},   {U"pensionari", Gender::MASCULINE}, {U"suspect", Gender::MASCULINE},
  {U"suspecți", Gender::MASCULINE},    {U"rănit", Gender::MASCULINE},      {U"răniți", Gender::MASCULINE},
  {U"mort", Gender::MASCULINE},        {U"morți", Gender::MASCULINE},      {U"kilowatt", Gender::MASCULINE},
  {U"kilowați", Gender::MASCULINE},    {U"megawați", Gender::MASCULINE},   {U"centimetri", Gender::MASCULINE},
  {U"milimetri", Gender::MASCULINE},   {U"milimetru", Gender::MASCULINE},   {U"cai", Gender::MASCULINE},        {U"arbori", Gender::MASCULINE},
  {U"copaci", Gender::MASCULINE},      {U"munți", Gender::MASCULINE},      {U"dinți", Gender::MASCULINE},
  {U"gigabyți", Gender::MASCULINE},    {U"megabiți", Gender::MASCULINE},   {U"pacienti", Gender::MASCULINE},
  {U"studenti", Gender::MASCULINE},    {U"angajati", Gender::MASCULINE},   {U"cetateni", Gender::MASCULINE},
  {U"barbati", Gender::MASCULINE},     {U"politisti", Gender::MASCULINE},
  // Feminine: o zi, două zile
  {U"zi", Gender::FEMININE},           {U"zile", Gender::FEMININE},        {U"oră", Gender::FEMININE},
  {U"ore", Gender::FEMININE},          {U"lună", Gender::FEMININE},        {U"luni", Gender::FEMININE},
  {U"săptămână", Gender::FEMININE},    {U"săptămâni", Gender::FEMININE},   {U"saptamana", Gender::FEMININE},
  {U"saptamani", Gender::FEMININE},    {U"persoană", Gender::FEMININE},    {U"persoane", Gender::FEMININE},
  {U"femeie", Gender::FEMININE},       {U"femei", Gender::FEMININE},       {U"țară", Gender::FEMININE},
  {U"țări", Gender::FEMININE},         {U"tari", Gender::FEMININE},        {U"tonă", Gender::FEMININE},
  {U"tone", Gender::FEMININE},         {U"secundă", Gender::FEMININE},     {U"secunde", Gender::FEMININE},
  {U"noapte", Gender::FEMININE},       {U"nopți", Gender::FEMININE},       {U"mașină", Gender::FEMININE},
  {U"mașini", Gender::FEMININE},       {U"masini", Gender::FEMININE},      {U"familie", Gender::FEMININE},
  {U"familii", Gender::FEMININE},      {U"mie", Gender::FEMININE},         {U"mii", Gender::FEMININE},
  {U"sută", Gender::FEMININE},         {U"sute", Gender::FEMININE},        {U"ori", Gender::FEMININE},
  {U"dată", Gender::FEMININE},         {U"lege", Gender::FEMININE},        {U"legi", Gender::FEMININE},
  {U"carte", Gender::FEMININE},        {U"cărți", Gender::FEMININE},       {U"parte", Gender::FEMININE},
  {U"părți", Gender::FEMININE},        {U"fată", Gender::FEMININE},        {U"fete", Gender::FEMININE},
  {U"școală", Gender::FEMININE},       {U"școli", Gender::FEMININE},       {U"pagină", Gender::FEMININE},
  {U"pagini", Gender::FEMININE},       {U"liră", Gender::FEMININE},        {U"lire", Gender::FEMININE},
  {U"rublă", Gender::FEMININE},        {U"medalie", Gender::FEMININE},     {U"medalii", Gender::FEMININE},
  {U"ediție", Gender::FEMININE},       {U"ediții", Gender::FEMININE},      {U"victorie", Gender::FEMININE},
  {U"victorii", Gender::FEMININE},     {U"companie", Gender::FEMININE},    {U"companii", Gender::FEMININE},
  {U"linie", Gender::FEMININE},        {U"linii", Gender::FEMININE},       {U"categorie", Gender::FEMININE},
  {U"categorii", Gender::FEMININE},    {U"camere", Gender::FEMININE},      {U"cameră", Gender::FEMININE},
  {U"sală", Gender::FEMININE},         {U"săli", Gender::FEMININE},        {U"unitate", Gender::FEMININE},
  {U"unități", Gender::FEMININE},      {U"localitate", Gender::FEMININE},  {U"localități", Gender::FEMININE},
  {U"vaccinare", Gender::FEMININE},    {U"doză", Gender::FEMININE},        {U"doze", Gender::FEMININE},
  {U"kilocalorii", Gender::FEMININE},  {U"treime", Gender::FEMININE},      {U"treimi", Gender::FEMININE},
  {U"bandă", Gender::FEMININE},        {U"benzi", Gender::FEMININE},       {U"bancă", Gender::FEMININE},
  {U"bănci", Gender::FEMININE},        {U"stradă", Gender::FEMININE},      {U"străzi", Gender::FEMININE},
  {U"fabrică", Gender::FEMININE},      {U"fabrici", Gender::FEMININE},     {U"mână", Gender::FEMININE},
  {U"mâini", Gender::FEMININE},        {U"imagine", Gender::FEMININE},     {U"imagini", Gender::FEMININE},
  {U"înfrângere", Gender::FEMININE},   {U"înfrângeri", Gender::FEMININE},  {U"alegeri", Gender::FEMININE},
  {U"cereri", Gender::FEMININE},       {U"plângeri", Gender::FEMININE},    {U"seară", Gender::FEMININE},
  {U"seri", Gender::FEMININE},         {U"dimineți", Gender::FEMININE},    {U"vacă", Gender::FEMININE},
  {U"vaci", Gender::FEMININE},         {U"oaie", Gender::FEMININE},        {U"oi", Gender::FEMININE},
  {U"floare", Gender::FEMININE},       {U"flori", Gender::FEMININE},       {U"soră", Gender::FEMININE},
  {U"surori", Gender::FEMININE},       {U"scrisoare", Gender::FEMININE},   {U"scrisori", Gender::FEMININE},
  {U"ou", Gender::NEUTER},             {U"ouă", Gender::NEUTER},
  // Neuter: un kilogram, două kilograme
  {U"milion", Gender::NEUTER},         {U"milioane", Gender::NEUTER},      {U"miliard", Gender::NEUTER},
  {U"miliarde", Gender::NEUTER},       {U"procent", Gender::NEUTER},       {U"procente", Gender::NEUTER},
  {U"kilogram", Gender::NEUTER},       {U"kilograme", Gender::NEUTER},     {U"gram", Gender::NEUTER},
  {U"grame", Gender::NEUTER},          {U"grad", Gender::NEUTER},          {U"grade", Gender::NEUTER},
  {U"minut", Gender::NEUTER},          {U"minute", Gender::NEUTER},        {U"hectar", Gender::NEUTER},
  {U"hectare", Gender::NEUTER},        {U"loc", Gender::NEUTER},           {U"locuri", Gender::NEUTER},
  {U"punct", Gender::NEUTER},          {U"puncte", Gender::NEUTER},        {U"caz", Gender::NEUTER},
  {U"cazuri", Gender::NEUTER},         {U"meci", Gender::NEUTER},          {U"meciuri", Gender::NEUTER},
  {U"gol", Gender::NEUTER},            {U"goluri", Gender::NEUTER},        {U"vot", Gender::NEUTER},
  {U"voturi", Gender::NEUTER},         {U"apartament", Gender::NEUTER},    {U"apartamente", Gender::NEUTER},
  {U"spital", Gender::NEUTER},         {U"spitale", Gender::NEUTER},       {U"sat", Gender::NEUTER},
  {U"sate", Gender::NEUTER},           {U"județ", Gender::NEUTER},         {U"județe", Gender::NEUTER},
  {U"oraș", Gender::NEUTER},           {U"orașe", Gender::NEUTER},         {U"etaj", Gender::NEUTER},
  {U"etaje", Gender::NEUTER},          {U"proiect", Gender::NEUTER},       {U"proiecte", Gender::NEUTER},
  {U"articol", Gender::NEUTER},        {U"articole", Gender::NEUTER},      {U"dosar", Gender::NEUTER},
  {U"dosare", Gender::NEUTER},         {U"accident", Gender::NEUTER},      {U"accidente", Gender::NEUTER},
  {U"focar", Gender::NEUTER},          {U"focare", Gender::NEUTER},        {U"test", Gender::NEUTER},
  {U"teste", Gender::NEUTER},          {U"autoturism", Gender::NEUTER},    {U"autoturisme", Gender::NEUTER},
  {U"vehicul", Gender::NEUTER},        {U"vehicule", Gender::NEUTER},      {U"avion", Gender::NEUTER},
  {U"avioane", Gender::NEUTER},        {U"tren", Gender::NEUTER},          {U"trenuri", Gender::NEUTER},
  {U"lucru", Gender::NEUTER},          {U"lucruri", Gender::NEUTER},       {U"secol", Gender::NEUTER},
  {U"secole", Gender::NEUTER},         {U"deceniu", Gender::NEUTER},       {U"decenii", Gender::NEUTER},
  {U"exemplar", Gender::NEUTER},       {U"exemplare", Gender::NEUTER},     {U"teren", Gender::NEUTER},
  {U"terenuri", Gender::NEUTER},       {U"mandat", Gender::NEUTER},        {U"mandate", Gender::NEUTER},
  {U"partid", Gender::NEUTER},         {U"partide", Gender::NEUTER}
};

// Words after a number which are not a noun it counts, though they end like one: 2 care, 1 până
inline const std::unordered_set<std::u32string> kStopWords = {
  U"care", U"este", U"aceste", U"toate", U"fiecare", U"despre", U"dintre", U"printre", U"între", U"trebuie", U"poate",
  U"unde", U"sale", U"ale", U"cele", U"acele", U"noastre", U"voastre", U"înainte", U"aproape", U"foarte", U"până",
  U"după", U"dacă", U"fără", U"pentru", U"mine", U"tine", U"sine", U"fie", U"face", U"spune", U"rămâne", U"devine",
  U"vine", U"merge", U"pare", U"apare", U"trece", U"ține", U"crește", U"scade", U"sunte", U"inainte", U"dupa",
  U"pana", U"daca", U"fara", U"intre", U"contra", U"asupra", U"nouă", U"două", U"mare", U"mari", U"noi"
};

// Words before a number which make it a clock hour, said in the feminine: ora două, orele douăzeci și două
inline const std::unordered_set<std::u32string> kHourWords = {U"ora", U"orele", U"orei"};

// Words before a clock time written with a dot: ora 14.30, la 09.00
inline const std::unordered_set<std::u32string> kTimeWords = {U"ora", U"orele", U"orei", U"la", U"între"};

// Nouns which a number after them names rather than counts, read as cardinals: locul doi, sectorul unu
inline const std::unordered_set<std::u32string> kNumberedNouns = {
  U"locul",    U"locului",  U"numărul",   U"numarul",     U"nr",        U"camera",    U"sectorul", U"sectorului",
  U"sector",   U"articolul", U"art",      U"alineatul",   U"punctul",   U"capitolul", U"pagina",   U"etapa",
  U"grupa",    U"clasa",    U"linia",     U"tramvaiul",   U"autobuzul", U"drumul",    U"dn",       U"dj",
  U"sala",     U"lotul",    U"blocul",    U"scara",       U"apartamentul", U"etajul", U"poziția",  U"pozitia",
  U"nivelul",  U"faza",     U"runda",     U"gradul",      U"legea",     U"anul",      U"anului",   U"km",
  U"kilometrul", U"kilometrului", U"liga", U"divizia",   U"seria",     U"episodul",  U"sezonul",  U"volumul",
  U"codul",    U"strada",   U"str",       U"bulevardul",  U"minutul",   U"minutului", U"ziua",     U"zilei",
  U"tipul",    U"zona",     U"cartea",      U"numerele",  U"numărului", U"sectoarele", U"anii"
};

// Words before a fraction read with "din": a numbered act (Legea nr. 55/2020, OUG 114/2018), a lottery (Loto 6/49)
inline const std::unordered_set<std::u32string> kActWords = {
  U"numărul", U"legea", U"legii", U"oug", U"og", U"hg", U"ordinul", U"ordonanța", U"hotărârea", U"decizia",
  U"decretul", U"decret", U"dosarul", U"nr", U"loto"
};

// The words before "de" and two days, which join them with și: în noaptea de 25/26 februarie
inline const std::unordered_set<std::u32string> kNightWords = {U"noaptea", U"nopții", U"noaptei"};

// The words before a decade written with an apostrophe: anii '90
inline const std::unordered_set<std::u32string> kDecadeWords = {U"anii", U"anilor"};

// Starts of words of sport, which make a range of goals a score: a câștigat cu 2-1
inline const Keys kSportWords = {
  U"meci", U"scor", U"gol", U"victori", U"învin", U"invin", U"înfrânger", U"infranger", U"egal", U"repriz",
  U"campionat", U"fotbal", U"handbal", U"baschet", U"tenis", U"câștig", U"castig", U"semifinal", U"finala",
  U"turneu", U"marcat", U"înscris", U"echipa", U"echipei", U"liga", U"ligii", U"superliga", U"uefa", U"set",
  U"confrunt", U"partida", U"partidei", U"duel", U"medali", U"sportiv"
};

// Plural nouns of time after a pair of numbers, which make it a span: 2-3 zile, 10-20 ani
inline const std::unordered_set<std::u32string> kTimeNouns = {
  U"secunde", U"minute", U"ore", U"zile", U"săptămâni", U"luni", U"ani", U"ori"
};

// Carol I (Carol întâi), Carol al II-lea; secolul XX (secolul douăzeci), Liga I (Liga întâi)
inline const RomanCues kRomanCues = {
  .names = {
    U"carol", U"mihai", U"ferdinand", U"alexandru", U"ștefan", U"vlad", U"petru", U"paul", U"benedict", U"pius",
    U"leon", U"grigore", U"francisc", U"ludovic", U"henric", U"wilhelm", U"frederic", U"napoleon", U"nicolae",
    U"ecaterina", U"elisabeta", U"filip", U"iosif", U"constantin", U"ioan", U"ludwig", U"carlos", U"juan",
    U"felipe", U"george", U"eduard", U"richard", U"iacob", U"ivan", U"mehmed", U"murad", U"selim",
    U"sigismund", U"rudolf", U"otto", U"gustav", U"leopold", U"albert", U"harald", U"olaf", U"charles", U"william",
    U"henry", U"edward", U"elizabeth", U"maximilian"
  },
  .before = {
    U"secolul", U"secolului", U"secolele", U"mileniul", U"mileniului", U"capitolul", U"titlul", U"liga", U"ligii",
    U"divizia", U"diviziei", U"clasa", U"clasei", U"faza", U"partea", U"volumul", U"anexa", U"categoria",
    U"nivelul", U"gradul", U"legislatura", U"dinastia", U"etapa", U"sectorul", U"armata", U"corpul", U"rocky",
    U"secțiunea", U"cartea", U"actul", U"tomul"
  },
  .after = {}
};

// Feminine names, whose regnal number is feminine: Elisabeta a II-a
inline const std::unordered_set<std::u32string> kFeminineNames = {U"ecaterina", U"elisabeta", U"elizabeth", U"maria"};

// The fractions which have their own words; other ones read by their denominators (o cincime, două zecimi)
inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"o jumătate"}, {{1, 4}, U"un sfert"}, {{3, 4}, U"trei sferturi"}
};

inline const std::unordered_map<uint64_t, Noun> kDenominators = {
  {3, {U"treime", U"treimi", Gender::FEMININE}},     {4, {U"pătrime", U"pătrimi", Gender::FEMININE}},
  {5, {U"cincime", U"cincimi", Gender::FEMININE}},   {6, {U"șesime", U"șesimi", Gender::FEMININE}},
  {7, {U"șeptime", U"șeptimi", Gender::FEMININE}},   {8, {U"optime", U"optimi", Gender::FEMININE}},
  {9, {U"noime", U"noimi", Gender::FEMININE}},       {10, {U"zecime", U"zecimi", Gender::FEMININE}},
  {100, {U"sutime", U"sutimi", Gender::FEMININE}},   {1000, {U"miime", U"miimi", Gender::FEMININE}}
};

// Ordinal endings after a number or a Roman numeral: al 2-lea, a 2-a, al XIX-lea, a III-a
inline const Keys kOrdinalSuffixes = {U"-lea", U"-a"};

// 14.04.2022, 14/04/2022, 14-04-2022: with its year
inline const DateFormat kDateFormat = {.separators = U"-/.", .boundaries = U".,/-", .short_year = false};

// 0721 123 456, 0721.123.456, 021 312 4567: an area code with a leading zero, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{4, 4}, {3, 3}, {3, 3}}, .separators = U" .-", .leading_zero = true},
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .separators = U" .-", .leading_zero = true},
  {.groups = {{3, 3}, {3, 3}, {2, 2}, {2, 2}}, .separators = U" .-", .leading_zero = true}
};

// What an amount is counted by after a slash: 12 lei/kg, doisprezece lei pe kilogram
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"h", U"pe oră"},          {U"oră", U"pe oră"},        {U"ora", U"pe oră"},       {U"zi", U"pe zi"},
  {U"lună", U"pe lună"},      {U"luna", U"pe lună"},      {U"an", U"pe an"},         {U"kg", U"pe kilogram"},
  {U"l", U"pe litru"},        {U"km", U"pe kilometru"},   {U"m", U"pe metru"},       {U"mp", U"pe metru pătrat"},
  {U"m²", U"pe metru pătrat"}, {U"m2", U"pe metru pătrat"}, {U"kWh", U"pe kilowatt-oră"}, {U"MWh", U"pe megawatt-oră"},
  {U"persoană", U"pe persoană"}, {U"buc", U"pe bucată"}, {U"t", U"pe tonă"},        {U"s", U"pe secundă"},
  {U"min", U"pe minut"}
};

inline const Notation kNotation = {
  .group_separators = U".   ", .decimal_separators = U",.", .time_separators = U":.",
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .per = kPer,
  .code_cues = {U"numărul", U"număr", U"id"},
  .duration_cues = {U"dur"},
  .duration_phrases = {U"durata de", U"durată de", U"durata este", U"durata fost", U"durat doar"},
  .minute_words = {U"minute", U"min"},
  .versions = {U"versiunea", U"versiune", U"versiunii"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"punct", .dot = U"punct", .range = U" – ", .by = U"pe", .score = U"-", .minus = U"minus",
  .plus = U"plus", .fraction = U" și ", .half = U" și jumătate", .rating = U"din",
  .between = {{U"între", U" și "}}
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Context;
using ::verbalis::text::Readings;

inline const Readings kSymbols = {
  // millones de US$: the dollar a number doesn't read
  {U"US$", {U"dolari"}},
  {U"§§", {U"paragrafele"}},
  {U"&", {U"și"}},      {U"€", {U"euro"}},       {U"$", {U"dolari"}},     {U"£", {U"lire sterline"}}, {U"+", {U"plus"}},
  {U"=", {U"egal"}},    {U"@", {U"at"}},         {U"%", {U"la sută"}},    {U"‰", {U"la mie"}},  {U"°", {U"grade"}},
  {U"#", {U"diez"}},    {U"²", {U"la pătrat"}},  {U"π", {U"pi"}},         {U"×", {U"ori"}}, {U"÷", {U"împărțit la"}},     {U"½", {U"o jumătate"}},
  {U"§", {U"paragraful"}},
  {U"≥", {U"mai mare sau egal cu"}},
  {U"≤", {U"mai mic sau egal cu"}},
  {U"±", {U"plus minus"}},
  {U"+/-", {U"plus minus"}},
  // Only before a number: p<0.05, ~145 lei
  {U"<", {{U"mai mic decât", compares_name}, {U"mai puțin de", before_value}}},
  {U">", {{U"mai mare decât", compares_name}, {U"mai mult de", before_value}}},
  {U"~", {{U"aproximativ", before_value}}},
  {U"≈", {{U"aproximativ", before_value}}},
  // Only between numbers: B*256
  {U"*", {{U"ori", between_numbers}}}
};

// Days of a month, the word before a month abbreviation in a date: 2 ian. 2003
inline const std::unordered_set<std::u32string> kDays = [] {
  std::unordered_set<std::u32string> days;
  for (char32_t day = 1; day <= 31; day++) {
    std::u32string tens(1, U'0' + day / 10), ones(1, U'0' + day % 10);
    days.insert(day < 10 ? ones : tens + ones);
  }
  return days;
}();

// A Roman numeral or an ordinal after it: sec. XX, sec. al XIX-lea
inline bool before_roman(const Context& context) {
  std::u32string next = context.after();
  return next == U"al" || (!next.empty() && next.find_first_not_of(U"IVXLC") == std::u32string::npos);
}

// The end of a text cut after an abbreviation, which can then only be read in full: Legea nr.
inline bool ends_text(const Context& context) {
  return context.after().empty();
}

using ::verbalis::steps::Terms;

inline const Terms kTerms = {
  .abbreviations = {
    {U"#", {{U"numărul", before_number}}},
    // A compass point after degrees: 35° N
    {U"N", {{U"nord", ::verbalis::text::after_degrees}}},
    {U"S", {{U"sud", ::verbalis::text::after_degrees}}},
    {U"E", {{U"est", ::verbalis::text::after_degrees}}},
    {U"V", {{U"vest", ::verbalis::text::after_degrees}}},
    {U"W", {{U"vest", ::verbalis::text::after_degrees}}},
    {U"fig.", {{U"figura", before_number}}},
    {U"Fig.", {{U"figura", before_number}}},
    {U"No.", {{U"numărul", before_number}}},
    {U"n°", {{U"numărul", before_number}}},
    {U"N°", {{U"Numărul", before_number}}},
    {U"nº", {{U"numărul", before_number}}},
    {U"Nº", {{U"Numărul", before_number}}},
    // Before a number only: nr. 5
    {U"nr.", {{U"numărul", before_number}, {U"numărul", ends_text}}},
    {U"Nr.", {{U"Numărul", before_number}, {U"Numărul", ends_text}}},
    {U"nr", {{U"numărul", before_number}}},
    {U"art.", {{U"articolul", before_number}, {U"articolul", ends_text}}},
    {U"Art.", {{U"Articolul", before_number}, {U"Articolul", ends_text}}},
    {U"alin.", {{U"alineatul", before_number}, {U"alineatul", ends_text}}},
    {U"lit.", {{U"litera", before_number}}},
    {U"pag.", {{U"pagina", before_number}}},
    {U"p.", {{U"pagina", before_number}}},
    {U"pct.", {{U"punctul", before_number}}},
    {U"cap.", {{U"capitolul", before_number}}},
    {U"tel.", {{U"telefon", before_number}}},
    {U"ap.", {{U"apartamentul", before_number}}},
    {U"bl.", {{U"blocul", before_number}}},
    {U"sc.", {{U"scara", before_number}}},
    {U"et.", {{U"etajul", before_number}}},
    {U"km", {{U"kilometri", after_any({U"de"})}, {U"kilometrul", before_number}}},
    {U"km.", {{U"kilometrul", before_number}}},
    // Before a Roman numeral: sec. XX
    {U"sec.", {{U"secolul", before_roman}, {U"secolul", ends_text}}},
    {U"Sec.", {{U"Secolul", before_roman}, {U"Secolul", ends_text}}},
    // Before a name: dl. Popescu, prof. Ionescu
    {U"dl.", {U"domnul"}},
    {U"Dl.", {U"Domnul"}},
    {U"dl", {{U"domnul", before_name}}},
    {U"Dl", {{U"Domnul", before_name}}},
    {U"d-l", {U"domnul"}},
    {U"D-l", {U"Domnul"}},
    {U"dlui", {U"domnului"}},
    {U"d-lui", {U"domnului"}},
    {U"dna", {U"doamna"}},
    {U"dna.", {U"doamna"}},
    {U"Dna", {U"Doamna"}},
    {U"Dna.", {U"Doamna"}},
    {U"d-na", {U"doamna"}},
    {U"D-na", {U"Doamna"}},
    {U"dnei", {U"doamnei"}},
    {U"d-nei", {U"doamnei"}},
    {U"prof.", {{U"profesorul", before_name}, {U"profesorul", ends_text}}},
    {U"Prof.", {{U"Profesorul", before_name}, {U"Profesorul", ends_text}}},
    {U"dr.", {{U"doctorul", before_name}, {U"doctorul", ends_text}}},
    {U"Dr.", {{U"Doctorul", before_name}, {U"Doctorul", ends_text}}},
    {U"conf.", {{U"conferențiarul", before_name}}},
    {U"gen.", {{U"generalul", before_name}}},
    {U"col.", {{U"colonelul", before_name}}},
    {U"pr.", {{U"preotul", before_name}}},
    {U"Sf.", {{U"Sfântul", before_name}}},
    {U"str.", {U"strada"}},
    {U"Str.", {U"Strada"}},
    {U"bd.", {U"bulevardul"}},
    {U"Bd.", {U"Bulevardul"}},
    {U"bdul", {U"bulevardul"}},
    {U"b-dul", {U"bulevardul"}},
    {U"B-dul", {U"Bulevardul"}},
    {U"jud.", {U"județul"}},
    {U"mun.", {U"municipiul"}},
    // After a day: 2 ian. 2003
    {U"ian.", {{U"ianuarie", after_any(kDays)}}},
    {U"feb.", {{U"februarie", after_any(kDays)}}},
    {U"febr.", {{U"februarie", after_any(kDays)}}},
    {U"mar.", {{U"martie", after_any(kDays)}}},
    {U"apr.", {{U"aprilie", after_any(kDays)}}},
    {U"iun.", {{U"iunie", after_any(kDays)}}},
    {U"iul.", {{U"iulie", after_any(kDays)}}},
    {U"aug.", {{U"august", after_any(kDays)}}},
    {U"sept.", {{U"septembrie", after_any(kDays)}}},
    {U"sep.", {{U"septembrie", after_any(kDays)}}},
    {U"oct.", {{U"octombrie", after_any(kDays)}}},
    {U"nov.", {{U"noiembrie", after_any(kDays)}}},
    {U"dec.", {{U"decembrie", after_any(kDays)}}},
    // Anywhere
    {U"etc.", {U"etcetera"}},
    {U"ș.a.m.d.", {U"și așa mai departe"}},
    {U"ş.a.m.d.", {U"și așa mai departe"}},
    {U"ș.a.", {U"și altele"}},
    {U"ş.a.", {U"și altele"}},
    {U"aprox.", {U"aproximativ"}},
    {U"cca.", {U"circa"}},
    {U"cca", {U"circa"}},
    {U"ca.", {{U"circa", before_number}}},
    {U"î.Hr.", {U"înainte de Hristos"}},
    {U"d.Hr.", {U"după Hristos"}},
    {U"î.e.n.", {U"înaintea erei noastre"}},
    {U"vs.", {U"versus"}},
    {U"pt", {U"pentru"}},
    {U"pt.", {U"pentru"}},
    {U"ex.", {U"exemplu"}},
    {U"max.", {U"maximum"}},
    {U"buc.", {U"bucăți"}},
    // A square unit without a number: lei/mp, de mp
    {U"mp", {{U"metri pătrați", after_any({U"de"})}}},
    {U"kg", {{U"kilograme", after_any({U"de"})}}},
    {U"ha", {{U"hectare", after_any({U"de"})}}},
    {U"km²", {U"kilometri pătrați"}},
    {U"m²", {U"metri pătrați"}},
  },
  .web = {.dot = U"punct", .at = U"at", .slash = U"slash", .hyphen = U"cratimă", .underscore = U"underscore", .backslash = U"backslash", .colon = U"două puncte", .tilde = U"tildă",
          .digits = {U"zero", U"unu", U"doi", U"trei", U"patru", U"cinci", U"șase", U"șapte", U"opt", U"nouă"}},
  .closing = {U"etc.", U"ș.a.", U"ş.a.", U"ș.a.m.d.", U"ş.a.m.d."}
};

} // namespace verbalis::languages::ro
