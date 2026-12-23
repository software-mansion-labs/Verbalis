#pragma once

#include <verbalis/languages/grammar.h>
#include <verbalis/numbers/formats.h>
#include <verbalis/steps/terms.h>
#include <verbalis/text/context.h>
#include <verbalis/text/readings.h>
#include <verbalis/text/unicode.h>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace verbalis::languages::el {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::text::Keys;

// The forms of a noun a number counts, in the nominative, accusative, and genitive: ένας τόνος, τρεις τόνους, τριών
// τόνων
struct Noun {
  Gender gender;
  std::array<std::u32string_view, 3> one;
  std::array<std::u32string_view, 3> many;
};

// A noun that doesn't decline: ευρώ, μεγαβάτ
constexpr Noun fixed(Gender gender, std::u32string_view word) {
  return {gender, {word, word, word}, {word, word, word}};
}

// ------------------------
// ----- Number words -----
// ------------------------

// 0-19 in the neuter nominative; 1, 3, 4, 13, and 14 decline (see cardinal in greek.cpp)
inline constexpr std::array<std::u32string_view, 20> kOnes = {
  U"μηδέν",    U"ένα",       U"δύο",      U"τρία",     U"τέσσερα",  U"πέντε",    U"έξι",       U"επτά",
  U"οκτώ",     U"εννέα",     U"δέκα",     U"έντεκα",   U"δώδεκα",   U"δεκατρία", U"δεκατέσσερα", U"δεκαπέντε",
  U"δεκαέξι",  U"δεκαεπτά",  U"δεκαοκτώ", U"δεκαεννέα"
};

inline constexpr std::array<std::u32string_view, 10> kTens = {
  U"", U"δέκα", U"είκοσι", U"τριάντα", U"σαράντα", U"πενήντα", U"εξήντα", U"εβδομήντα", U"ογδόντα", U"ενενήντα"
};

// 200-900, without their endings: διακόσι-οι/-ες/-α; the genitive moves the accent: διακοσίων
inline constexpr std::array<std::u32string_view, 10> kHundreds = {
  U"", U"", U"διακόσι", U"τριακόσι", U"τετρακόσι", U"πεντακόσι", U"εξακόσι", U"επτακόσι", U"οκτακόσι", U"εννιακόσι"
};
inline constexpr std::array<std::u32string_view, 10> kHundredsGenitive = {
  U"", U"", U"διακοσί", U"τριακοσί", U"τετρακοσί", U"πεντακοσί", U"εξακοσί", U"επτακοσί", U"οκτακοσί", U"εννιακοσί"
};

// The scales above a thousand, largest first: neuter nouns, counted in the neuter
inline const std::vector<std::pair<uint64_t, Noun>> kScaleNouns = {
  {1000000000000ULL,
   {Gender::NEUTER,
    {U"τρισεκατομμύριο", U"τρισεκατομμύριο", U"τρισεκατομμυρίου"},
    {U"τρισεκατομμύρια", U"τρισεκατομμύρια", U"τρισεκατομμυρίων"}}},
  {1000000000ULL,
   {Gender::NEUTER,
    {U"δισεκατομμύριο", U"δισεκατομμύριο", U"δισεκατομμυρίου"},
    {U"δισεκατομμύρια", U"δισεκατομμύρια", U"δισεκατομμυρίων"}}},
  {1000000ULL,
   {Gender::NEUTER,
    {U"εκατομμύριο", U"εκατομμύριο", U"εκατομμυρίου"},
    {U"εκατομμύρια", U"εκατομμύρια", U"εκατομμυρίων"}}}
};

// The thousands from 2000 on: a feminine noun, counted in the feminine (τρεις χιλιάδες)
inline constexpr Noun kThousands = {Gender::FEMININE, {U"χιλιάδα", U"χιλιάδα", U"χιλιάδας"},
                                    {U"χιλιάδες", U"χιλιάδες", U"χιλιάδων"}};

// Ordinal stems, which take the endings of kOrdinalEndings: πρώτ-ος; the stems in -οστ take them stressed (εικοστ-ός)
inline constexpr std::array<std::u32string_view, 13> kOrdinalOnes = {
  U"", U"πρώτ", U"δεύτερ", U"τρίτ", U"τέταρτ", U"πέμπτ", U"έκτ", U"έβδομ", U"όγδο", U"ένατ", U"δέκατ", U"ενδέκατ",
  U"δωδέκατ"
};
inline constexpr std::array<std::u32string_view, 10> kOrdinalTens = {
  U"", U"δέκατ", U"εικοστ", U"τριακοστ", U"τεσσαρακοστ", U"πεντηκοστ", U"εξηκοστ", U"εβδομηκοστ", U"ογδοηκοστ",
  U"ενενηκοστ"
};
// 1000-9000: χιλιοστός, δισχιλιοστός, τρισχιλιοστός
inline constexpr std::array<std::u32string_view, 10> kOrdinalThousands = {
  U"", U"χιλιοστ", U"δισχιλιοστ", U"τρισχιλιοστ", U"τετρακισχιλιοστ", U"πεντακισχιλιοστ", U"εξακισχιλιοστ",
  U"επτακισχιλιοστ", U"οκτακισχιλιοστ", U"εννεακισχιλιοστ"
};
inline constexpr std::array<std::u32string_view, 10> kOrdinalHundreds = {
  U"", U"εκατοστ", U"διακοσιοστ", U"τριακοσιοστ", U"τετρακοσιοστ", U"πεντακοσιοστ", U"εξακοσιοστ", U"επτακοσιοστ",
  U"οκτακοσιοστ", U"εννιακοσιοστ"
};

// The endings of an ordinal as written after its digits (1ος, 1η, 1ου), unstressed and stressed: πρώτου, εικοστού
inline const std::unordered_map<std::u32string, std::pair<std::u32string_view, std::u32string_view>> kOrdinalEndings = {
  {U"ος", {U"ος", U"ός"}},   {U"ός", {U"ος", U"ός"}},   {U"ο", {U"ο", U"ό"}},     {U"ό", {U"ο", U"ό"}},
  {U"ον", {U"ο", U"ό"}},     {U"ην", {U"η", U"ή"}},     {U"ου", {U"ου", U"ού"}},   {U"ού", {U"ου", U"ού"}},  {U"οι", {U"οι", U"οί"}},
  {U"οί", {U"οι", U"οί"}},   {U"ους", {U"ους", U"ούς"}}, {U"ούς", {U"ους", U"ούς"}}, {U"ων", {U"ων", U"ών"}},
  {U"ών", {U"ων", U"ών"}},   {U"η", {U"η", U"ή"}},     {U"ή", {U"η", U"ή"}},     {U"ης", {U"ης", U"ής"}},
  {U"ής", {U"ης", U"ής"}},   {U"ες", {U"ες", U"ές"}},   {U"ές", {U"ες", U"ές"}},  {U"α", {U"α", U"ά"}},
  {U"ά", {U"α", U"ά"}},      {U"ᵒˢ", {U"ος", U"ός"}},   {U"ᵒ", {U"ο", U"ό"}},     {U"ᵃ", {U"α", U"ά"}}
};
inline const Keys kOrdinalSuffixes = keys_of(kOrdinalEndings);

// The first parts of words made with a number (45χρονος: σαρανταπεντάχρονος), stressed before the rest of the word:
// the ones, then the tens alone (τριαντάχρονος) and before a one (τριαντα-πεντάχρονος)
inline constexpr std::array<std::u32string_view, 20> kCombiningOnes = {
  U"",          U"ενά",        U"δυά",       U"τριά",      U"τετρά",     U"πεντά",     U"εξά",
  U"επτά",      U"οκτά",       U"εννιά",     U"δεκά",      U"εντεκά",    U"δωδεκά",    U"δεκατριά",
  U"δεκατετρά", U"δεκαπεντά",  U"δεκαεξά",   U"δεκαεπτά",  U"δεκαοκτά",  U"δεκαεννιά"
};
inline constexpr std::array<std::u32string_view, 10> kCombiningTens = {
  U"", U"δεκά", U"εικοσά", U"τριαντά", U"σαραντά", U"πενηντά", U"εξηντά", U"εβδομηντά", U"ογδοντά", U"ενενηντά"
};
inline constexpr std::array<std::u32string_view, 10> kCombiningTensBefore = {
  U"", U"δεκα", U"εικοσι", U"τριαντα", U"σαραντα", U"πενηντα", U"εξηντα", U"εβδομηντα", U"ογδοντα", U"ενενηντα"
};

// The hundreds before -άρι: 100άρι κατοστάρι, 500άρι πεντακοσάρι
inline constexpr std::array<std::u32string_view, 10> kHundredsBeforeAri = {
  U"", U"κατοστ", U"διακοσ", U"τριακοσ", U"τετρακοσ", U"πεντακοσ", U"εξακοσ", U"επτακοσ", U"οκτακοσ", U"εννιακοσ"
};

// The first parts of the learned compounds, unstressed: διήμερο, τριετία, πενθήμερο, δεκαπλάσιο
inline constexpr std::array<std::u32string_view, 13> kLearnedOnes = {
  U"", U"μον", U"δι", U"τρι", U"τετρα", U"πεντα", U"εξα", U"επτα", U"οκτα", U"εννεα", U"δεκα", U"ενδεκα", U"δωδεκα"
};

// The words a number glued to them makes: 45χρονος, 3ήμερο, 24ωρο; whether they take the stressed first parts
// (σαρανταπεντάχρονος) or the learned ones (τριήμερο)
inline const std::vector<std::pair<std::u32string, bool>> kCompoundStems = {
  {U"χρον", true}, {U"ωρ", true},   {U"άρ", true},    {U"ετ", false},    {U"ήμερ", false}, {U"μην", true},
  {U"πλάσι", false}, {U"μελ", false}, {U"κύλινδρ", false}, {U"όροφ", false}, {U"θέσι", false}, {U"ψήφι", false}
};

// ------------------
// ----- Months -----
// ------------------

// The days of each month, February with the 29th of a leap year
inline constexpr std::array<uint64_t, 12> kDays = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// The months in the genitive, as dates read them
inline const std::vector<std::u32string> kMonths = {
  U"Ιανουαρίου", U"Φεβρουαρίου", U"Μαρτίου",     U"Απριλίου",  U"Μαΐου",      U"Ιουνίου",
  U"Ιουλίου",    U"Αυγούστου",   U"Σεπτεμβρίου", U"Οκτωβρίου", U"Νοεμβρίου", U"Δεκεμβρίου"
};

// The words of the months as written after a day, lowercase: 15 Μαρτίου, 3 Μαΐου, 5 Ιαν.
inline const std::unordered_set<std::u32string> kMonthWords = {
  U"ιανουαρίου", U"φεβρουαρίου", U"μαρτίου",     U"απριλίου",  U"μαΐου",     U"μαίου",     U"ιουνίου",
  U"ιουλίου",    U"αυγούστου",   U"σεπτεμβρίου", U"οκτωβρίου", U"νοεμβρίου", U"δεκεμβρίου", U"μαρτ",
  U"ιαν",        U"φεβ",         U"φεβρ",        U"μαρ",       U"απρ",       U"ιουν",      U"ιουλ",
  U"αυγ",        U"σεπ",         U"σεπτ",        U"οκτ",       U"νοε",       U"νοεμ",      U"δεκ"
};

// --------------------------
// ----- Counted things -----
// --------------------------

inline const std::unordered_map<std::u32string, Noun> kCurrencies = {
  {U"¢", fixed(Gender::NEUTER, U"σεντ")},
  {U"€", fixed(Gender::NEUTER, U"ευρώ")},
  {U"ευρώ", fixed(Gender::NEUTER, U"ευρώ")},
  {U"$", {Gender::NEUTER, {U"δολάριο", U"δολάριο", U"δολαρίου"}, {U"δολάρια", U"δολάρια", U"δολαρίων"}}},
  {U"δολ.", {Gender::NEUTER, {U"δολάριο", U"δολάριο", U"δολαρίου"}, {U"δολάρια", U"δολάρια", U"δολαρίων"}}},
  {U"£", {Gender::FEMININE, {U"λίρα", U"λίρα", U"λίρας"}, {U"λίρες", U"λίρες", U"λιρών"}}},
  {U"¥", fixed(Gender::NEUTER, U"γιεν")},
  {U"δρχ.", {Gender::FEMININE, {U"δραχμή", U"δραχμή", U"δραχμής"}, {U"δραχμές", U"δραχμές", U"δραχμών"}}},
  {U"δρχ", {Gender::FEMININE, {U"δραχμή", U"δραχμή", U"δραχμής"}, {U"δραχμές", U"δραχμές", U"δραχμών"}}}
};

// The hundredth of a currency, by its singular: τέσσερα ευρώ και εβδομήντα εννέα λεπτά
inline const std::unordered_map<std::u32string_view, Noun> kCents = {
  {U"ευρώ", {Gender::NEUTER, {U"λεπτό", U"λεπτό", U"λεπτού"}, {U"λεπτά", U"λεπτά", U"λεπτών"}}},
  {U"δολάριο", fixed(Gender::NEUTER, U"σεντ")}
};

inline const std::unordered_map<std::u32string, Noun> kScales = {
  {U"εκατ.", kScaleNouns[2].second},
  {U"εκατ", kScaleNouns[2].second},
  {U"εκ.", kScaleNouns[2].second},
  {U"εκ", kScaleNouns[2].second},
  {U"δισ.", kScaleNouns[1].second},
  {U"δισεκ.", kScaleNouns[1].second},
  {U"δισ", kScaleNouns[1].second},
  {U"τρισ.", kScaleNouns[0].second},
  {U"τρισ", kScaleNouns[0].second},
  {U"δις", kScaleNouns[1].second},
  {U"χιλ.", kThousands},
  {U"χιλ", kThousands},
  {U"εκατομμύρια", kScaleNouns[2].second},
  {U"εκατομμύριο", kScaleNouns[2].second},
  {U"δισεκατομμύρια", kScaleNouns[1].second},
  {U"δισεκατομμύριο", kScaleNouns[1].second}
};

inline const Noun kKilometre = {Gender::NEUTER, {U"χιλιόμετρο", U"χιλιόμετρο", U"χιλιομέτρου"},
                                {U"χιλιόμετρα", U"χιλιόμετρα", U"χιλιομέτρων"}};
inline const Noun kMetre = {Gender::NEUTER, {U"μέτρο", U"μέτρο", U"μέτρου"}, {U"μέτρα", U"μέτρα", U"μέτρων"}};
inline const Noun kCentimetre = {Gender::NEUTER, {U"εκατοστό", U"εκατοστό", U"εκατοστού"},
                                 {U"εκατοστά", U"εκατοστά", U"εκατοστών"}};
inline const Noun kMillimetre = {Gender::NEUTER, {U"χιλιοστό", U"χιλιοστό", U"χιλιοστού"},
                                 {U"χιλιοστά", U"χιλιοστά", U"χιλιοστών"}};
inline const Noun kKilo = {Gender::NEUTER, {U"κιλό", U"κιλό", U"κιλού"}, {U"κιλά", U"κιλά", U"κιλών"}};
inline const Noun kGram = {Gender::NEUTER, {U"γραμμάριο", U"γραμμάριο", U"γραμμαρίου"},
                           {U"γραμμάρια", U"γραμμάρια", U"γραμμαρίων"}};
inline const Noun kTonne = {Gender::MASCULINE, {U"τόνος", U"τόνο", U"τόνου"}, {U"τόνοι", U"τόνους", U"τόνων"}};
inline const Noun kLitre = {Gender::NEUTER, {U"λίτρο", U"λίτρο", U"λίτρου"}, {U"λίτρα", U"λίτρα", U"λίτρων"}};
inline const Noun kSquareMetre = {Gender::NEUTER,
                                  {U"τετραγωνικό μέτρο", U"τετραγωνικό μέτρο", U"τετραγωνικού μέτρου"},
                                  {U"τετραγωνικά μέτρα", U"τετραγωνικά μέτρα", U"τετραγωνικών μέτρων"}};
inline const Noun kSquareKilometre = {
  Gender::NEUTER,
  {U"τετραγωνικό χιλιόμετρο", U"τετραγωνικό χιλιόμετρο", U"τετραγωνικού χιλιομέτρου"},
  {U"τετραγωνικά χιλιόμετρα", U"τετραγωνικά χιλιόμετρα", U"τετραγωνικών χιλιομέτρων"}};
inline const Noun kCubicMetre = {Gender::NEUTER, {U"κυβικό μέτρο", U"κυβικό μέτρο", U"κυβικού μέτρου"},
                                 {U"κυβικά μέτρα", U"κυβικά μέτρα", U"κυβικών μέτρων"}};
inline const Noun kSpeed = {Gender::NEUTER,
                            {U"χιλιόμετρο την ώρα", U"χιλιόμετρο την ώρα", U"χιλιομέτρου την ώρα"},
                            {U"χιλιόμετρα την ώρα", U"χιλιόμετρα την ώρα", U"χιλιομέτρων την ώρα"}};
inline const Noun kCelsius = {Gender::MASCULINE, {U"βαθμός Κελσίου", U"βαθμό Κελσίου", U"βαθμού Κελσίου"},
                              {U"βαθμοί Κελσίου", U"βαθμούς Κελσίου", U"βαθμών Κελσίου"}};
inline const Noun kDegree = {Gender::MASCULINE, {U"βαθμός", U"βαθμό", U"βαθμού"}, {U"βαθμοί", U"βαθμούς", U"βαθμών"}};
inline const Noun kAngle = {Gender::FEMININE, {U"μοίρα", U"μοίρα", U"μοίρας"}, {U"μοίρες", U"μοίρες", U"μοιρών"}};
inline const Noun kHour = {Gender::FEMININE, {U"ώρα", U"ώρα", U"ώρας"}, {U"ώρες", U"ώρες", U"ωρών"}};
inline const Noun kMinute = {Gender::NEUTER, {U"λεπτό", U"λεπτό", U"λεπτού"}, {U"λεπτά", U"λεπτά", U"λεπτών"}};
inline const Noun kSecond = {Gender::NEUTER, {U"δευτερόλεπτο", U"δευτερόλεπτο", U"δευτερολέπτου"},
                             {U"δευτερόλεπτα", U"δευτερόλεπτα", U"δευτερολέπτων"}};
inline const Noun kHorsepower = {Gender::MASCULINE, {U"ίππος", U"ίππο", U"ίππου"}, {U"ίπποι", U"ίππους", U"ίππων"}};
inline const Noun kKilowattHour = {Gender::FEMININE, {U"κιλοβατώρα", U"κιλοβατώρα", U"κιλοβατώρας"},
                                   {U"κιλοβατώρες", U"κιλοβατώρες", U"κιλοβατωρών"}};
inline const Noun kMegawattHour = {Gender::FEMININE, {U"μεγαβατώρα", U"μεγαβατώρα", U"μεγαβατώρας"},
                                   {U"μεγαβατώρες", U"μεγαβατώρες", U"μεγαβατωρών"}};
inline const Noun kGigawattHour = {Gender::FEMININE, {U"γιγαβατώρα", U"γιγαβατώρα", U"γιγαβατώρας"},
                                   {U"γιγαβατώρες", U"γιγαβατώρες", U"γιγαβατωρών"}};
inline const Noun kHectare = {Gender::NEUTER, {U"εκτάριο", U"εκτάριο", U"εκταρίου"},
                              {U"εκτάρια", U"εκτάρια", U"εκταρίων"}};
inline const Noun kStremma = {Gender::NEUTER, {U"στρέμμα", U"στρέμμα", U"στρέμματος"},
                              {U"στρέμματα", U"στρέμματα", U"στρεμμάτων"}};

inline const std::unordered_map<std::u32string, Noun> kUnits = {
  {U"mAh", {Gender::NEUTER, {U"μιλιαμπερώριο", U"μιλιαμπερώριο", U"μιλιαμπερωρίου"}, {U"μιλιαμπερώρια", U"μιλιαμπερώρια", U"μιλιαμπερωρίων"}}},
  {U"km", kKilometre},        {U"χλμ.", kKilometre},       {U"χλμ", kKilometre},        {U"χιλμ.", kKilometre},
  {U"Km", kKilometre},        {U"Χμ", kKilometre},         {U"μ", kMetre},        {U"m", kMetre},              {U"μ.", kMetre},             {U"cm", kCentimetre},
  {U"mm", kMillimetre},       {U"kg", kKilo},              {U"κιλ.", kKilo},            {U"Kg", kKilo},
  {U"g", kGram},              {U"γρ.", kGram},             {U"γρ", kGram},              {U"gr", kGram},
  {U"t", kTonne},             {U"τόν.", kTonne},           {U"l", kLitre},              {U"λτ.", kLitre},
  {U"lt", kLitre},            {U"m²", kSquareMetre},       {U"m2", kSquareMetre},       {U"τ.μ.", kSquareMetre},
  {U"τ.μ", kSquareMetre},     {U"τμ", kSquareMetre},       {U"km²", kSquareKilometre},  {U"τ.χλμ.", kSquareKilometre},
  {U"τ.χλμ", kSquareKilometre}, {U"m³", kCubicMetre},      {U"κ.μ.", kCubicMetre},      {U"ha", kHectare},
  {U"στρ.", kStremma},        {U"km/h", kSpeed},           {U"χλμ./ώρα", kSpeed},       {U"χλμ/ώρα", kSpeed},
  {U"χλμ/h", kSpeed},         {U"°C", kCelsius},           {U"° C", kCelsius},          {U"℃", kCelsius},           {U"C", kCelsius},
  {U"°", kDegree},            {U"h", kHour},               {U"min", kMinute},           {U"s", kSecond},
  {U"sec", kSecond},          {U"δλ.", kSecond},           {U"Nm", {Gender::NEUTER, {U"νιουτονόμετρο", U"νιουτονόμετρο", U"νιουτονομέτρου"}, {U"νιουτονόμετρα", U"νιουτονόμετρα", U"νιουτονομέτρων"}}},
             {U"τ. χιλ.", kSquareKilometre}, {U"τ.χιλ.", kSquareKilometre},
  {U"hp", kHorsepower},        {U"HP", kHorsepower},        {U"PS", kHorsepower},
  {U"kWh", kKilowattHour},    {U"MWh", kMegawattHour},     {U"GWh", kGigawattHour},
  {U"ml", {Gender::NEUTER, {U"χιλιοστόλιτρο", U"χιλιοστόλιτρο", U"χιλιοστολίτρου"},
           {U"χιλιοστόλιτρα", U"χιλιοστόλιτρα", U"χιλιοστολίτρων"}}},
  {U"mg", {Gender::NEUTER, {U"χιλιοστόγραμμο", U"χιλιοστόγραμμο", U"χιλιοστογράμμου"},
           {U"χιλιοστόγραμμα", U"χιλιοστόγραμμα", U"χιλιοστογράμμων"}}},
  {U"°F", fixed(Gender::MASCULINE, U"βαθμοί Φαρενάιτ")},
  {U"W", fixed(Gender::NEUTER, U"βατ")},        {U"kW", fixed(Gender::NEUTER, U"κιλοβάτ")},
  {U"MW", fixed(Gender::NEUTER, U"μεγαβάτ")},   {U"GW", fixed(Gender::NEUTER, U"γιγαβάτ")},
  {U"V", fixed(Gender::NEUTER, U"βολτ")},       {U"kV", fixed(Gender::NEUTER, U"κιλοβόλτ")},
  {U"Hz", fixed(Gender::NEUTER, U"χερτζ")},     {U"MHz", fixed(Gender::NEUTER, U"μεγαχέρτζ")},
  {U"GHz", fixed(Gender::NEUTER, U"γιγαχέρτζ")}, {U"GB", fixed(Gender::NEUTER, U"γκιγκαμπάιτ")},
  {U"MB", fixed(Gender::NEUTER, U"μεγκαμπάιτ")}, {U"TB", fixed(Gender::NEUTER, U"τεραμπάιτ")},
  {U"KB", fixed(Gender::NEUTER, U"κιλομπάιτ")},  {U"Mbps", fixed(Gender::NEUTER, U"μεγκαμπίτ ανά δευτερόλεπτο")},
  {U"Gbps", fixed(Gender::NEUTER, U"γκιγκαμπίτ ανά δευτερόλεπτο")},
  {U"dB", fixed(Gender::NEUTER, U"ντεσιμπέλ")}, {U"R", fixed(Gender::NEUTER, U"Ρίχτερ")},
  {U"Ρ", fixed(Gender::NEUTER, U"Ρίχτερ")},    {U"K", fixed(Gender::NEUTER, U"Κέλβιν")}
};

// What an amount is counted by after a slash: 5,87€/τ., πέντε ευρώ και ογδόντα επτά λεπτά ανά τόνο
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"h", U"την ώρα"},          {U"ώρα", U"την ώρα"},          {U"kg", U"ανά κιλό"},     {U"κιλό", U"το κιλό"},
  {U"τ.", U"ανά τόνο"},        {U"τόνο", U"ανά τόνο"},        {U"t", U"ανά τόνο"},      {U"l", U"ανά λίτρο"},
  {U"λίτρο", U"το λίτρο"},      {U"km", U"ανά χιλιόμετρο"},    {U"m²", U"ανά τετραγωνικό μέτρο"},
  {U"τ.μ.", U"ανά τετραγωνικό μέτρο"}, {U"τμ", U"ανά τετραγωνικό μέτρο"}, {U"MWh", U"ανά μεγαβατώρα"},
  {U"kWh", U"ανά κιλοβατώρα"}, {U"μετοχή", U"ανά μετοχή"},    {U"άτομο", U"ανά άτομο"}, {U"μήνα", U"τον μήνα"},
  {U"έτος", U"ανά έτος"},      {U"ημέρα", U"την ημέρα"},      {U"s", U"ανά δευτερόλεπτο"},
  {U"βράδυ", U"το βράδυ"},      {U"διανυκτέρευση", U"ανά διανυκτέρευση"}
};

// The gender of words that follow numbers, where their endings don't tell it (see gender_of)
inline const std::unordered_map<std::u32string, Gender> kNouns = {
  // Masculine nouns ending in -ες, -είς, -α, -η
  {U"άνδρες", Gender::MASCULINE},    {U"άντρες", Gender::MASCULINE},   {U"άνδρα", Gender::MASCULINE},
  {U"άντρα", Gender::MASCULINE},     {U"μήνες", Gender::MASCULINE},    {U"μήνα", Gender::MASCULINE},
  {U"αγώνες", Gender::MASCULINE},    {U"αγώνα", Gender::MASCULINE},    {U"αιώνες", Gender::MASCULINE},
  {U"αιώνα", Gender::MASCULINE},     {U"πρόσφυγες", Gender::MASCULINE}, {U"τραυματίες", Gender::MASCULINE},
  {U"ήρωες", Gender::MASCULINE},     {U"ασθενείς", Gender::MASCULINE}, {U"γονείς", Gender::MASCULINE},
  {U"συγγραφείς", Gender::MASCULINE}, {U"νικητές", Gender::MASCULINE}, {U"παππούδες", Gender::MASCULINE},
  {U"γείτονες", Gender::MASCULINE},  {U"χειμώνες", Gender::MASCULINE}, {U"σεισμούς", Gender::MASCULINE},
  {U"πόντους", Gender::MASCULINE},   {U"γύρους", Gender::MASCULINE},   {U"συμμετέχοντες", Gender::MASCULINE},
  {U"ερωτηθέντες", Gender::MASCULINE}, {U"επιζώντες", Gender::MASCULINE}, {U"διαγωνιζόμενους", Gender::MASCULINE},
  // Masculine nouns in the accusative singular, which end like neuters (-ο) or not like a noun (-έ): έναν φίλο
  {U"φίλο", Gender::MASCULINE},      {U"καφέ", Gender::MASCULINE},     {U"τόνο", Gender::MASCULINE},
  {U"χρόνο", Gender::MASCULINE},     {U"λόγο", Gender::MASCULINE},     {U"δρόμο", Gender::MASCULINE},
  {U"άνθρωπο", Gender::MASCULINE},   {U"γιο", Gender::MASCULINE},      {U"αδελφό", Gender::MASCULINE},
  {U"αδερφό", Gender::MASCULINE},    {U"σκύλο", Gender::MASCULINE},    {U"στόχο", Gender::MASCULINE},
  {U"ρόλο", Gender::MASCULINE},      {U"τίτλο", Gender::MASCULINE},    {U"κύκλο", Gender::MASCULINE},
  {U"πόντο", Gender::MASCULINE},     {U"βαθμό", Gender::MASCULINE},    {U"μισθό", Gender::MASCULINE},
  {U"θάνατο", Gender::MASCULINE},    {U"νεκρό", Gender::MASCULINE},    {U"καναπέ", Gender::MASCULINE},
  // Feminine nouns ending in -ος, -οι
  {U"ψήφος", Gender::FEMININE},      {U"ψήφοι", Gender::FEMININE},     {U"ψήφους", Gender::FEMININE},
  {U"κατηγορίας", Gender::FEMININE}, {U"ασίστ", Gender::FEMININE},      {U"ασσίστ", Gender::FEMININE},
  {U"ψήφων", Gender::FEMININE},      {U"οδός", Gender::FEMININE},      {U"οδοί", Gender::FEMININE},
  {U"μέθοδος", Gender::FEMININE},    {U"μέθοδοι", Gender::FEMININE},   {U"περίοδος", Gender::FEMININE},
  {U"περίοδοι", Gender::FEMININE},   {U"είσοδος", Gender::FEMININE},   {U"έξοδος", Gender::FEMININE},
  {U"νήσος", Gender::FEMININE},      {U"νήσοι", Gender::FEMININE},     {U"διάλεκτος", Gender::FEMININE},
  {U"νύχτες", Gender::FEMININE},     {U"χωρών", Gender::FEMININE},     {U"ημερών", Gender::FEMININE},
  {U"ωρών", Gender::FEMININE},       {U"εβδομάδων", Gender::FEMININE}, {U"χιλιάδων", Gender::FEMININE},
  {U"θέσεων", Gender::FEMININE},     {U"μονάδων", Gender::FEMININE},   {U"γυναικών", Gender::FEMININE},
  {U"οικογενειών", Gender::FEMININE}, {U"ομάδων", Gender::FEMININE},   {U"περιπτώσεων", Gender::FEMININE},
  {U"δόσεων", Gender::FEMININE},     {U"πόλεων", Gender::FEMININE},    {U"επιχειρήσεων", Gender::FEMININE},
  {U"κατοικιών", Gender::FEMININE},  {U"σελίδων", Gender::FEMININE},   {U"φορών", Gender::FEMININE},
  {U"μοιρών", Gender::FEMININE},     {U"λιρών", Gender::FEMININE},     {U"δραχμών", Gender::FEMININE},
  {U"κιλοβατωρών", Gender::FEMININE},    {U"νικών", Gender::FEMININE},
  {U"ήττες", Gender::FEMININE},      {U"εθνική", Gender::FEMININE},    {U"εθνικής", Gender::FEMININE},
  // Neuter nouns ending in -ος, -ες, -η
  {U"έτος", Gender::NEUTER},         {U"μέρος", Gender::NEUTER},       {U"μέγεθος", Gender::NEUTER},
  {U"βάρος", Gender::NEUTER},        {U"ύψος", Gender::NEUTER},        {U"μήκος", Gender::NEUTER},
  {U"πλάτος", Gender::NEUTER},       {U"κόστος", Gender::NEUTER},      {U"έτη", Gender::NEUTER},
  {U"μέλη", Gender::NEUTER},         {U"κράτη", Gender::NEUTER},       {U"λάθη", Gender::NEUTER},
  {U"είδη", Gender::NEUTER},         {U"πάθη", Gender::NEUTER},        {U"ευρώ", Gender::NEUTER},
  {U"γκολ", Gender::NEUTER},         {U"ματς", Gender::NEUTER},        {U"σετ", Gender::NEUTER},
  {U"πόδια", Gender::NEUTER},        {U"εκατομμύρια", Gender::NEUTER}, {U"εκατομμύριο", Gender::NEUTER},
  {U"δισεκατομμύρια", Gender::NEUTER}, {U"δισεκατομμύριο", Gender::NEUTER}, {U"τοις", Gender::NEUTER},
  {U"εκατομμυρίων", Gender::NEUTER}, {U"δισεκατομμυρίων", Gender::NEUTER}, {U"ετών", Gender::NEUTER},
  {U"χρόνων", Gender::NEUTER},       {U"ατόμων", Gender::NEUTER},      {U"παιδιών", Gender::NEUTER},
  {U"μελών", Gender::NEUTER},        {U"στρεμμάτων", Gender::NEUTER},  {U"μέτρων", Gender::NEUTER},
  {U"κρουσμάτων", Gender::NEUTER},   {U"λεπτών", Gender::NEUTER},      {U"έτους", Gender::NEUTER},
  // Masculine nouns in the genitive plural
  {U"ανθρώπων", Gender::MASCULINE},  {U"ανδρών", Gender::MASCULINE},   {U"μηνών", Gender::MASCULINE},
  {U"αγώνων", Gender::MASCULINE},    {U"βαθμών", Gender::MASCULINE},   {U"τόνων", Gender::MASCULINE},
  {U"κατοίκων", Gender::MASCULINE},  {U"πολιτών", Gender::MASCULINE},  {U"εργαζομένων", Gender::MASCULINE},
  {U"μαθητών", Gender::MASCULINE},   {U"φοιτητών", Gender::MASCULINE}, {U"βουλευτών", Gender::MASCULINE},
  {U"ασθενών", Gender::MASCULINE},   {U"επιβατών", Gender::MASCULINE}, {U"νεκρών", Gender::MASCULINE},
  {U"αιώνων", Gender::MASCULINE},    {U"ίππων", Gender::MASCULINE},    {U"πόντων", Gender::MASCULINE},
  {U"γύρων", Gender::MASCULINE},     {U"σεισμών", Gender::MASCULINE},  {U"ορόφων", Gender::MASCULINE},
  {U"δήμων", Gender::MASCULINE},     {U"μεταναστών", Gender::MASCULINE}, {U"προσφύγων", Gender::MASCULINE},
  {U"τραυματιών", Gender::MASCULINE}, {U"παικτών", Gender::MASCULINE}, {U"θανάτων", Gender::MASCULINE}
};

// Words after a number that are not what it counts: articles, prepositions, pronouns, conjunctions, verbs
inline const std::unordered_set<std::u32string> kStopWords = {
  U"ο",      U"η",      U"το",     U"οι",     U"τα",     U"του",    U"της",    U"των",    U"τον",    U"την",
  U"τη",     U"τους",   U"τις",    U"στο",    U"στη",    U"στην",   U"στον",   U"στα",    U"στις",   U"στους",
  U"στου",   U"στης",   U"και",    U"ή",      U"με",     U"σε",     U"για",    U"από",    U"ως",     U"έως",
  U"μέχρι",  U"κατά",   U"μετά",   U"πριν",   U"προς",   U"παρά",   U"χωρίς",  U"ανά",    U"που",    U"ότι",
  U"όταν",   U"ενώ",    U"αλλά",   U"όμως",   U"μας",    U"σας",    U"μου",    U"σου",    U"είναι",  U"ήταν",
  U"έχει",   U"έχουν",  U"είχε",   U"είχαν",  U"θα",     U"να",     U"δεν",    U"μη",     U"μην",    U"όπως",
  U"εκ",     U"εις",    U"επί",    U"υπό",    U"περί",   U"αντί",   U"μέσα",   U"πάνω",   U"κάτω",   U"περίπου",
  U"ακόμα",  U"ακόμη",  U"μόνο",   U"μόλις",  U"πια",    U"πλέον",  U"τότε",   U"εδώ",    U"εκεί",   U"πως",
  U"αυτά",   U"αυτές",  U"αυτοί",  U"αυτούς", U"όλα",    U"όλες",   U"όλοι",   U"όλους",  U"κ",      U"κα",
  U"ενός",   U"μιας",   U"μίας",   U"ένα",    U"μία",    U"μια",    U"έναν",   U"ένας",   U"όσο",    U"όσα",
  U"όσες",   U"όσοι",   U"ίδια",   U"ίδιες",  U"ίδιοι",  U"μεταξύ", U"έναντι", U"σύμφωνα", U"λόγω",  U"μέσω",
  U"εντός",  U"εκτός",  U"πλην",   U"συν",    U"μείον",  U"επίσης", U"σχεδόν", U"ήδη",    U"αν",     U"εάν"
};

// Words before a number that put it in the genitive: των τριών χωρών, αξίας τριακοσίων ευρώ
inline const std::unordered_set<std::u32string> kGenitiveWords = {
  U"των",       U"του",      U"της",       U"αξίας",     U"ύψους",     U"ηλικίας",   U"κόστους",   U"ποσού",
  U"βάρους",    U"μήκους",   U"πλάτους",   U"εμβαδού",   U"διάρκειας", U"συνόλου",   U"ισχύος",
  U"χωρητικότητας", U"δυναμικότητας", U"προϋπολογισμού", U"έκτασης", U"απόστασης", U"βάθους",  U"τζίρου",
  U"περισσότερων", U"λιγότερων", U"κεφαλαίου", U"τιμής",  U"εντός",  U"ποινής",    U"προστίμου", U"δανείου",   U"στρεμμάτων"
};

// Prepositions that put a number in the genitive, even past its sign: μεταξύ +2°C, έναντι 350.000 ευρώ
inline const std::unordered_set<std::u32string> kGenitivePrepositions = {U"μεταξύ", U"έναντι"};

// Words before a number that put it in the accusative: σε τρεις τόνους, για έναν μήνα
inline const std::unordered_set<std::u32string> kAccusativeWords = {
  U"τον",    U"τους",   U"την",    U"τη",     U"τις",    U"στον",   U"στους",  U"στην",   U"στη",    U"στις",
  U"σε",     U"για",    U"με",     U"από",    U"κατά",   U"μέχρι",  U"έως",    U"ως",     U"προς",   U"παρά",
  U"μετά",   U"χωρίς",  U"ανά",    U"στο",    U"στα",    U"το",     U"τα",     U"έφτασε", U"φτάνει", U"ξεπερνά",
  U"ξεπέρασε", U"έχει", U"είχε",   U"έχουν",  U"είχαν"
};

// Articles before a number, with the gender they give it when no noun follows: τα τρία, τις τέσσερις
inline const std::unordered_map<std::u32string, Gender> kArticles = {
  {U"ο", Gender::MASCULINE},  {U"τον", Gender::MASCULINE}, {U"στον", Gender::MASCULINE},
  {U"τους", Gender::MASCULINE}, {U"στους", Gender::MASCULINE}, {U"η", Gender::FEMININE},
  {U"την", Gender::FEMININE}, {U"τη", Gender::FEMININE},   {U"της", Gender::FEMININE},
  {U"στην", Gender::FEMININE}, {U"στη", Gender::FEMININE}, {U"τις", Gender::FEMININE},
  {U"στις", Gender::FEMININE}, {U"το", Gender::NEUTER},    {U"στο", Gender::NEUTER},
  {U"τα", Gender::NEUTER},    {U"στα", Gender::NEUTER},    {U"του", Gender::NEUTER}
};

// Words before a number that make it a clock hour, read in the feminine: στις τρεις, ώρα μία
inline const std::unordered_set<std::u32string> kHourWords = {
  U"στις", U"τις", U"ώρα", U"ώρες", U"ωρών", U"ώρας", U"μέχρι", U"έως", U"ως", U"από", U"και", U"μεταξύ"
};

// Words that make a dotted number a clock time: στις 10.00
inline const std::unordered_set<std::u32string> kTimeWords = {U"στις", U"τις", U"ώρα", U"ώρες", U"ώρας"};

// Words before a number that names something, which is read in the neuter: άρθρο τέσσερα, σελίδα είκοσι ένα
inline const std::unordered_set<std::u32string> kNumberedNouns = {
  U"άρθρο",    U"άρθρου",   U"σελίδα",   U"σελ",      U"αριθμός",  U"αριθμό",   U"αριθμού",  U"αρ",
  U"κεφάλαιο", U"κεφ",      U"παράγραφος", U"παράγραφο", U"παρ",    U"γραμμή",   U"γραμμής",  U"λεωφορείο",
  U"πλατφόρμα", U"θέση",    U"θέσης",    U"νούμερο",  U"νο",       U"κανάλι",   U"πύλη",     U"αίθουσα",
  U"τηλέφωνο", U"τηλ",      U"οδός",     U"οδού",     U"λεωφόρος", U"λεωφόρου", U"κωδικός",  U"κωδικό",
  U"έκδοση",   U"σειρά",    U"ομάδα",    U"όμιλος",   U"ομίλου",   U"τάξη",     U"τμήμα",    U"επεισόδιο",
  U"φάση",     U"κατηγορία", U"νόμος",   U"νόμου",    U"νόμο",     U"απόφαση",  U"αποφάσεως", U"πίνακας",
  U"σχήμα",    U"εικόνα",   U"σημείο",   U"διάδρομος", U"δωμάτιο", U"πτέρυγα",  U"κουτί",    U"έτος",
  U"ετών"
};

// Words before a slash and a year that make it a law or a decision: ν. 4412/2016, νόμου τέσσερις χιλιάδες ... του
inline const std::unordered_set<std::u32string> kLawWords = {
  U"ν",     U"νόμος",   U"νόμου",   U"νόμο",   U"νόμων",  U"απόφαση", U"απόφασης", U"αποφάσεως", U"κυα",
  U"πδ",    U"π.δ",     U"εγκύκλιο", U"εγκύκλιος", U"φεκ",     U"ν.δ",      U"διάταγμα",  U"αριθμ",
  U"υα",    U"αρ",      U"πράξη",  U"πράξης", U"οδηγία",  U"οδηγίας",  U"κανονισμός", U"κανονισμού"
};

// Words before a pair of numbers that make it a score: με 2-1, το 3-0, ισόπαλη 0-0
inline const std::unordered_set<std::u32string> kScoreWords = {
  U"σκορ", U"νίκη", U"ήττα", U"στο", U"με", U"το", U"ισόπαλη", U"ισοπαλία", U"τελικό"
};

// The school a grade belongs to, which makes its numeral a feminine τάξη: η Γ΄ Λυκείου, Τρίτη Δημοτικού
inline const std::unordered_set<std::u32string> kSchools = {U"λυκείου", U"γυμνασίου", U"δημοτικού", U"νηπιαγωγείου"};

// Common nouns a numeral after them numbers, read as an ordinal agreeing with them, never as a ruler's name:
// Κτίριο Β΄, Παγκόσμιος Πόλεμος II, όροφος II
inline const std::unordered_set<std::u32string> kNumberedThings = {
  U"πόλεμος", U"πολέμου", U"πόλεμο", U"κτίριο", U"κτιρίου", U"όροφος", U"ορόφου", U"όροφο", U"τόμος", U"τόμου",
  U"τόμο", U"κεφάλαιο", U"κεφαλαίου", U"μέρος", U"μέρους", U"βιβλίο", U"βιβλίου", U"πράξη", U"πράξης", U"σκηνή",
  U"σκηνής", U"πρόγραμμα", U"προγράμματος", U"σχέδιο", U"σχεδίου", U"γύρος", U"γύρου", U"γύρο", U"στάδιο",
  U"σταδίου", U"επεισόδιο", U"επεισοδίου", U"στροφή", U"στροφής", U"κατηγορίας", U"τομέας", U"τομέα", U"διάταγμα", U"διατάγματος", U"παράρτημα", U"παραρτήματος", U"άρθρο", U"άρθρου",
  U"τεύχος", U"τεύχους", U"συνέδριο", U"συνεδρίου", U"πακέτο", U"πακέτου", U"μνημόνιο", U"μνημονίου", U"σύνταγμα",
  U"συντάγματος", U"πύργος", U"πύργου", U"πύργο", U"θάλαμος", U"θαλάμου", U"θάλαμο", U"κανονισμός", U"κανονισμού",
  U"πίνακας", U"πίνακα", U"διάδρομος", U"διαδρόμου", U"διάδρομο", U"νόμος", U"νόμου", U"νόμο", U"σταθμός",
  U"σταθμού", U"σταθμό", U"στόλος", U"στόλου", U"στόλο", U"λόχος", U"λόχου", U"λόχο", U"τάγμα", U"τάγματος",
  U"σώμα", U"σώματος", U"κύκλος", U"κύκλου", U"κύκλο", U"μέτωπο", U"μετώπου", U"κεφάλι", U"εξάμηνο", U"εξαμήνου"
};

// Nouns that number groups, after which a letter or numeral stays one: Όμιλος Β΄, ΠΑΟΚ Β΄
inline const std::unordered_set<std::u32string> kGroupWords = {
  U"όμιλος", U"ομίλου", U"όμιλο", U"ομάδα", U"ομάδας", U"εθνική", U"εθνικής", U"κατηγορία", U"κατηγορίας",
  U"τάξη", U"τάξης", U"τάξεως", U"φάση", U"φάσης", U"ζώνη", U"ζώνης", U"σειρά", U"σειράς", U"μέρος", U"μέρους",
  U"πτέρυγα", U"τομέας", U"τομέα", U"τμήμα", U"τμήματος", U"βαθμίδα", U"βαθμίδας", U"κλάση", U"έκδοση", U"τύπος",
  U"τύπου", U"λυκείου", U"γυμνασίου", U"δημοτικού"
};

// Nouns a Roman numeral after them numbers, with their gender: Άρθρο XXIX, κατηγορία III
inline const std::unordered_map<std::u32string, Gender> kRomanNumbered = {
  {U"άρθρο", Gender::NEUTER},       {U"κεφάλαιο", Gender::NEUTER}, {U"μέρος", Gender::NEUTER},
  {U"κατηγορία", Gender::FEMININE}, {U"τόμος", Gender::MASCULINE}, {U"παράρτημα", Gender::NEUTER}
};

// The article of a regnal ordinal, by gender and case: Κάρολος ο Τρίτος, του Καρόλου του Τρίτου
inline constexpr std::array<std::array<std::u32string_view, 3>, 3> kRegnalArticles = {
  {{U"ο", U"τον", U"του"}, {U"η", U"την", U"της"}, {U"το", U"το", U"του"}}
};

// Half, and one and a half, by gender and case: μισός, μισή, μισό; ενάμισης, μιάμιση, ενάμισι
inline constexpr std::array<std::array<std::u32string_view, 3>, 3> kHalves = {
  {{U"μισός", U"μισό", U"μισού"}, {U"μισή", U"μισή", U"μισής"}, {U"μισό", U"μισό", U"μισού"}}
};
inline constexpr std::array<std::array<std::u32string_view, 3>, 3> kOneAndHalf = {
  {{U"ενάμισης", U"ενάμιση", U"ενάμιση"}, {U"μιάμιση", U"μιάμιση", U"μιάμισης"}, {U"ενάμισι", U"ενάμισι", U"ενάμισι"}}
};

// Words before a padded number that make it an end of a range, read without its zero: από 07 έως 17
inline const std::unordered_set<std::u32string> kRangeWords = {U"από", U"έως", U"μέχρι"};

// Words before a number with an s that make it a decade: τα 70s, the 80s
inline const std::unordered_set<std::u32string> kDecadeWords = {U"τα", U"στα", U"των", U"the", U"και"};

// Words before a four-digit number that make it a year rather than a count: το 2024, από 1821
inline const std::unordered_set<std::u32string> kYearWords = {
  U"το", U"του", U"στο", U"από", U"μέχρι", U"έως", U"ως"
};

// Words between a number and the word that gives it its case: των περίπου τριών
inline const std::unordered_set<std::u32string> kModifierWords = {U"περίπου", U"σχεδόν", U"τουλάχιστον"};

// Words of a length, which make εκ. centimetres: μήκος 30 εκ., διαστάσεις 52×31 εκ.
inline const Keys kLengthWords = {U"μήκ", U"ύψ", U"πλάτ", U"φάρδ", U"βάθ", U"διάστασ", U"διαστάσ", U"ανάστημ", U"περίμετρ"};

// Nouns whose measure after them is in the genitive: σε θερμοκρασία 100 °C, εκατό βαθμών
inline const std::unordered_set<std::u32string> kMeasureNouns = {U"θερμοκρασία"};

// Starts of words of temperature, which make a glued C Celsius and a ° a degree, not an angle: θερμοκρασίες 35C
inline const Keys kTemperatureWords = {U"θερμ", U"βαθμ", U"κρύο", U"ζέστ", U"καύσων"};

// A sign before a number, as written or already read: έως +12 °C, μεταξύ +2°C
inline const std::unordered_set<std::u32string> kSignWords = {U"+", U"-", U"μείον", U"συν"};

// Starts of words of shots, which make a fraction the shots made of those taken: 7/24 εύστοχα σουτ
inline const Keys kShotWords = {U"πόντ", U"σουτ", U"δίποντ", U"τρίποντ", U"βολ", U"εύστοχ", U"αήττητ"};

// Starts of words of sport, which make a range of goals a score: νίκη με 2-1
inline const Keys kSportWords = {
  U"νίκ",     U"ήττ",     U"ισοπαλ",  U"σκορ",    U"γκολ",    U"αγών",    U"αγωνι",   U"ματς",    U"πρωτάθλ",
  U"ποδοσφ",  U"μπάσκετ", U"βόλεϊ",   U"τένις",   U"ομάδ",    U"νίκησ",   U"επικράτ", U"ηττήθ",   U"ημιτέλ",
  U"τελικ",   U"ημίχρον", U"πέναλτ",  U"κύπελλ",  U"λιγκ",    U"φιλικ",   U"σετ",     U"ροζ",     U"κερδ",
  U"ολυμπιακ", U"παναθην", U"πλέι",   U"γκέιμ",   U"νικ",     U"ισόπαλ",  U"έχασ",    U"κέρδισ",  U"ηττ"
};

// Weekdays, after which a day and a month are a date: την Πέμπτη (2/12)
inline const std::unordered_set<std::u32string> kWeekdays = {
  U"δευτέρα", U"τρίτη", U"τετάρτη", U"πέμπτη", U"παρασκευή", U"σάββατο", U"κυριακή",
  U"δευτέρας", U"τρίτης", U"τετάρτης", U"πέμπτης", U"παρασκευής", U"σαββάτου", U"κυριακής"
};

// Names of queens and empresses, which make a regnal numeral feminine: Ελισάβετ Β΄, η Δευτέρα
inline const std::unordered_set<std::u32string> kFeminineNames = {
  U"ελισάβετ", U"αικατερίνη", U"αικατερίνης", U"μαρία", U"μαρίας", U"ειρήνη", U"ειρήνης", U"βικτωρία", U"βικτωρίας",
  U"θεοδώρα",  U"θεοδώρας",   U"άννα",        U"άννας"
};

// Names of rulers and popes, and the title πάπας, whose numeral is their regnal number: Κάρολος Γ΄, του Λουδοβίκου
// ΙΔ΄, πάπας Πίος ΙΒ΄
inline const std::unordered_set<std::u32string> kRegnalNames = {
  U"κάρολος",    U"καρόλου",     U"κάρολο",      U"κωνσταντίνος", U"κωνσταντίνου", U"κωνσταντίνο", U"γεώργιος",
  U"γεωργίου",   U"γεώργιο",     U"παύλος",      U"παύλου",       U"παύλο",        U"λουδοβίκος",  U"λουδοβίκου",
  U"λουδοβίκο",  U"ερρίκος",     U"ερρίκου",     U"ερρίκο",       U"φίλιππος",     U"φιλίππου",    U"φίλιππο",
  U"βενέδικτος", U"βενεδίκτου",  U"βενέδικτο",   U"λέων",         U"λέοντος",      U"λέοντα",      U"όθων",
  U"όθωνα",      U"αλέξανδρος",  U"αλεξάνδρου",  U"αλέξανδρο",    U"ναπολέων",     U"ναπολέοντα",  U"ιουστινιανός",
  U"ιουστινιανού", U"ιουστινιανό", U"μιχαήλ",    U"βασίλειος",    U"βασιλείου",    U"βασίλειο",    U"ιωάννης",
  U"ιωάννη",     U"πίος",        U"πίου",        U"πίο",          U"νικόλαος",     U"νικολάου",    U"νικόλαο",
  U"γουλιέλμος", U"γουλιέλμου",  U"γουλιέλμο",   U"εδουάρδος",    U"εδουάρδου",    U"εδουάρδο",    U"φρειδερίκος",
  U"φρειδερίκου", U"φρειδερίκο", U"ριχάρδος",    U"ριχάρδου",     U"ριχάρδο",      U"γρηγόριος",   U"γρηγορίου",
  U"γρηγόριο",   U"ιννοκέντιος", U"ιννοκεντίου", U"κλήμης",       U"κλήμεντος",    U"ουρβανός",    U"ουρβανού",
  U"αλφόνσος",   U"αλφόνσου",    U"πέτρος",      U"πέτρου",       U"πέτρο",        U"ιάκωβος",     U"ιακώβου",
  U"ιάκωβο",     U"ρωμανός",     U"ρωμανού",     U"θεοδόσιος",    U"θεοδοσίου",    U"θεοδόσιο",    U"ηράκλειος",
  U"ανδρόνικος", U"ανδρονίκου",  U"ανδρόνικο",   U"μανουήλ",      U"ισαάκιος",     U"ισαακίου",
  U"φαρνάβαζος", U"πτολεμαίος",  U"πτολεμαίου",  U"πτολεμαίο",    U"αντίοχος",     U"αντιόχου",    U"αντίοχο",
  U"σέλευκος",   U"σελεύκου",    U"σέλευκο",     U"δαρείος",      U"δαρείου",      U"δαρείο",      U"ξέρξης",
  U"ξέρξη",      U"αρταξέρξης",  U"αρταξέρξη",   U"ραμσής",       U"ραμσή",        U"φερδινάνδος", U"φερδινάνδου",
  U"κάρλος",     U"ρούντολφ",    U"ιβάν",        U"μωάμεθ",       U"μεχμέτ",       U"σουλεϊμάν",   U"φραγκίσκος",
  U"φραγκίσκου", U"ουμβέρτος",   U"βίκτωρ",      U"γουσταύος",    U"όσκαρ",        U"χάκων",       U"όλαφ",
  U"ελισάβετ",   U"αικατερίνη",  U"αικατερίνης", U"μαρία",        U"βικτωρία",     U"θεοδώρα",     U"ειρήνη",
  U"άννα",       U"πάπα",        U"πάπας",       U"κόμνηνος",     U"ιουλιανός",    U"ουάλεντινιανός", U"ουαλεντινιανός",
  U"γιουστινιανός", U"κωνστάντιος", U"μαυρίκιος", U"ηρακλής",     U"ευμένης",      U"αμύντας",     U"περδίκκας",
  U"αρχέλαος",   U"αμενχοτέπ",   U"τούθμωσις",   U"σέτι",         U"ροβέρτος",     U"ροβέρτου",    U"ιωσήφ"
};

// Greek numerals written with a keraia (Β΄, ΙΕ΄): the letters and their values
inline const std::unordered_map<char32_t, uint64_t> kGreekNumerals = {
  {U'Α', 1},  {U'Β', 2},  {U'Γ', 3},  {U'Δ', 4},  {U'Ε', 5},  {U'Ϛ', 6},  {U'Ζ', 7},  {U'Η', 8},  {U'Θ', 9},
  {U'Ι', 10}, {U'Κ', 20}, {U'Λ', 30}, {U'Μ', 40}, {U'Ν', 50}, {U'Ξ', 60}, {U'Ο', 70}, {U'Π', 80}, {U'Ρ', 100}
};

// The marks of a Greek numeral: the keraia, the tonos and the apostrophes written in its place
inline constexpr std::u32string_view kKeraias = U"΄ʹ'’´";
// The apostrophes among them, which also mark an elided vowel: μ' αρέσει, θ' ανέβω
inline constexpr std::u32string_view kApostrophes = U"'’";
// The apostrophes before a short year or a decade: '80, ’90s, ᾽90s
inline constexpr std::u32string_view kDecadeMarks = U"'’‘᾽";

// Words before a lowercase letter with an apostrophe that make it an item of a list: περίπτωση β'
inline const std::unordered_set<std::u32string> kListWords = {
  U"περίπτωση", U"περίπτωσης", U"περιπτώσεις", U"υποπερίπτωση", U"παράγραφος", U"παραγράφου", U"εδάφιο", U"εδαφίου",
  U"στοιχείο",  U"στοιχείου"
};

// The names of the letters, which number the items of a list: παρ. β΄, περίπτωση βήτα
inline const std::unordered_map<char32_t, std::u32string_view> kLetterNames = {
  {U'α', U"άλφα"},  {U'β', U"βήτα"},  {U'γ', U"γάμα"},   {U'δ', U"δέλτα"}, {U'ε', U"έψιλον"}, {U'ζ', U"ζήτα"},
  {U'η', U"ήτα"},   {U'θ', U"θήτα"},  {U'ι', U"γιώτα"},  {U'κ', U"κάπα"},  {U'λ', U"λάμδα"},  {U'μ', U"μι"}
};

// --------------------
// ----- Formats -----
// --------------------

// 19/12/2024, 19.12.2024, 19-12-2024, 29/05/24: the day first, and a two-digit year in full
inline const DateFormat kDateFormat = {.separators = U"/.-", .boundaries = U".,/-", .full_years = true};

// 210 3456789, 231 046 7490, 2810 123456, 23230 41079, 2310 123 456, 800 11 12345: an area code, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{3, 3}, {3, 3}, {4, 4}}, .separators = U" -"},
  {.groups = {{3, 3}, {7, 7}}, .separators = U" -"},
  {.groups = {{4, 4}, {6, 6}}, .separators = U" -"},
  {.groups = {{5, 5}, {5, 5}}, .separators = U" -"},
  {.groups = {{4, 4}, {3, 3}, {3, 3}}, .separators = U" -"},
  {.groups = {{3, 3}, {2, 2}, {5, 5}}, .separators = U" -"}
};

inline const Notation kNotation = {
  .group_separators = U". ", .decimal_separators = U",.", .time_separators = U":.",
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .short_seasons = true, .per = kPer, .dimension_signs = U"x×Χχ",
  .code_cues = {U"αριθμός", U"νούμερο", U"χάσταγκ", U"id"},
  .duration_cues = {U"διήρκ", U"διαρκ", U"διάρκ"},
  .duration_phrases = {U"διάρκεια είναι", U"διάρκεια ήταν", U"διήρκεσε μόνο"},
  .minute_words = {U"λεπτά"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"τελεία", .dot = U"τελεία", .range = U" έως ", .by = U"επί", .score = U" ", .minus = U"μείον",
  .plus = U"συν", .fraction = U" και ", .rating = U"στα"
};

// -----------------------------------
// ----- Symbols and abbreviations -----
// -----------------------------------

using ::verbalis::text::after_digit;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::compares_name;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Context;
using ::verbalis::text::Readings;

// 5,7lt/100km, 7,4 kWh/100: a slash between a number's unit and another number
inline bool between_unit_and_number(const Context& context) {
  namespace unicode = ::verbalis::text::unicode;
  std::u32string_view head = context.head(), tail = context.tail();
  size_t letters = head.size();
  while (letters > 0 && unicode::isalpha(head[letters - 1])) {
    letters--;
  }
  size_t number = letters > 0 && head[letters - 1] == U' ' ? letters - 1 : letters;
  return !tail.empty() && unicode::isdigit(tail[0]) && letters < head.size() && number > 0 &&
         unicode::isdigit(head[number - 1]);
}

inline const Readings kSymbols = {
  {U"&", {U"και"}},      {U"€", {U"ευρώ"}},          {U"$", {U"δολάρια"}},     {U"£", {U"λίρες"}},
  {U"+", {U"συν"}},      {U"=", {U"ίσον"}},          {U"@", {U"παπάκι"}},      {U"%", {U"τοις εκατό"}},
  {U"‰", {U"τοις χιλίοις"}}, {U"°", {U"βαθμοί"}},    {U"±", {U"συν πλην"}},    {U"+/-", {U"συν πλην"}},
  {U"§", {U"παράγραφος"}}, {U"§§", {U"παράγραφοι"}}, {U"№", {U"νούμερο"}},     {U"½", {U"μισό"}},
  {U"×", {U"επί"}},      {U"²", {U"στο τετράγωνο"}},
  {U"≥", {U"μεγαλύτερο ή ίσο από"}},
  {U"≤", {U"μικρότερο ή ίσο από"}},
  {U"#", {{U"χάσταγκ", [](const Context& context) { return !context.after().empty(); }}}},
  // Only before a number: p<0.05, ~145 ευρώ
  {U"<", {{U"μικρότερο από", compares_name}, {U"μικρότερο από", between_numbers}, {U"λιγότερο από", before_value}}},
  {U">", {{U"μεγαλύτερο από", compares_name}, {U"μεγαλύτερο από", between_numbers}, {U"περισσότερο από", before_value}}},
  {U"<=", {{U"μικρότερο ή ίσο από", between_numbers}, {U"μικρότερο ή ίσο από", before_value}}},
  {U">=", {{U"μεγαλύτερο ή ίσο από", between_numbers}, {U"μεγαλύτερο ή ίσο από", before_value}}},
  {U"≠", {{U"διάφορο από", between_numbers}}},
  {U"÷", {{U"διά", between_numbers}}},
  {U"~", {{U"περίπου", before_value}}},
  {U"≈", {{U"περίπου", before_value}}},
  {U"/", {{U"ανά", between_unit_and_number}}},
  // Only between numbers: 3*4
  {U"*", {{U"επί", between_numbers}}}
};

// Articles before a title, which give it its case: ο κύριος, τον κύριο, του κυρίου
inline const std::unordered_set<std::u32string> kGenitiveArticles = {U"του", U"των", U"στου"};
inline const std::unordered_set<std::u32string> kAccusativeArticles = {
  U"τον", U"στον", U"με", U"από", U"για", U"σε", U"προς", U"κατά", U"τους", U"στους", U"το", U"στο"
};
inline const std::unordered_set<std::u32string> kFeminineArticles = {U"η", U"την", U"τη", U"στην", U"στη", U"της"};

inline bool after_genitive(const Context& context) {
  return kGenitiveArticles.contains(context.before()) || context.before() == U"τού";
}
inline bool after_accusative(const Context& context) {
  return kAccusativeArticles.contains(context.before());
}
inline bool after_feminine(const Context& context) {
  return kFeminineArticles.contains(context.before());
}
inline bool after_feminine_genitive(const Context& context) {
  return context.before() == U"της";
}

// την υπάλληλο κ. Δέσποινα: a woman's name ends in -α, -η, or -ω, after no masculine article
inline bool before_feminine_name(const Context& context) {
  std::u32string next = context.after(), previous = context.before();
  return before_name(context) && previous != U"ο" && previous != U"τον" && previous != U"του" &&
         (next.ends_with(U'α') || next.ends_with(U'η') || next.ends_with(U'ω') || next.ends_with(U'ά') ||
          next.ends_with(U'ή') || next.ends_with(U'ώ'));
}

// 19ος αι.: after an ordinal in the nominative
inline bool after_nominative_ordinal(const Context& context) {
  return context.before().ends_with(U"ος");
}

// περ. β΄: a lowercase letter with a keraia after it, an item of a list
inline bool before_list_letter(const Context& context) {
  std::u32string_view tail = context.tail();
  size_t i = tail.starts_with(U' ') ? 1 : 0, letters = i;
  while (i < tail.size() && i - letters < 2 && ::verbalis::text::unicode::islower(tail[i])) {
    i++;
  }
  return i > letters && i < tail.size() && kKeraias.find(tail[i]) != std::u32string_view::npos;
}

// υπ' αριθμ. 1234: after υπ', αριθμόν
inline bool after_ypo(const Context& context) {
  return context.before().starts_with(U"υπ");
}

// σελ. 45-48: before a range of pages
inline bool before_page_range(const Context& context) {
  namespace unicode = ::verbalis::text::unicode;
  std::u32string_view tail = context.tail();
  size_t i = tail.starts_with(U' ') ? 1 : 0, digits = i;
  while (i < tail.size() && unicode::isdigit(tail[i])) {
    i++;
  }
  return i > digits && i + 1 < tail.size() && (tail[i] == U'-' || tail[i] == U'–') && unicode::isdigit(tail[i + 1]);
}

// 1 κ.σ., ένα κ.σ.: one spoonful, κουτάλι; μία κ.σ.: κουταλιά
inline bool after_one(const Context& context) {
  return context.before() == U"1" || context.before() == U"ένα";
}
inline bool after_feminine_one(const Context& context) {
  return context.before() == U"μία" || context.before() == U"μια";
}

// BriQ Properties Α.Ε.: after the name of a company, not after an article (της Α.Ε. Λάρισας, a club)
inline bool after_company_name(const Context& context) {
  auto words = ::verbalis::text::last_words(context.head(), 1); // before() is lowercase: the capital is in the head
  return !words.empty() && ::verbalis::text::unicode::isupper(words.back().front());
}

// The end of a text cut after an abbreviation, which can then only be read in full: του ν.
inline bool ends_text(const Context& context) {
  return context.after().empty();
}

using ::verbalis::steps::Terms;

inline const Terms kTerms = {
  .abbreviations = {
    // Titles before a name, in the case of the article before them
    {U"κ.", {{U"κυρίας", after_feminine_genitive}, {U"κυρία", after_feminine}, {U"κυρίου", after_genitive},
             {U"κύριο", after_accusative}, {U"κυρία", before_feminine_name},
             {U"κύριος", before_name}}},
    {U"κκ.", {{U"κυρίων", after_genitive}, {U"κυρίους", after_accusative}, {U"κύριοι", before_name}}},
    {U"κα", {{U"κυρία", before_name}}},
    {U"κα.", {{U"κυρία", before_name}}},
    {U"Κα", {{U"Κυρία", before_name}}},
    {U"κας", {{U"κυρίας", before_name}}},
    {U"κας.", {{U"κυρίας", before_name}}},
    {U"Δρ", {{U"δόκτορα", after_accusative}, {U"δόκτωρ", nullptr}}},
    {U"Δρ.", {{U"δόκτορα", after_accusative}, {U"δόκτωρ", nullptr}}},
    {U"καθ.", {{U"καθηγητής", before_name}}},
    {U"Αγ.", {{U"Αγίου", after_genitive}, {U"Αγίας", after_feminine_genitive}, {U"Αγία", after_feminine},
              {U"Άγιο", after_accusative}, {U"Αγίου", before_name}}},
    {U"Άγ.", {{U"Αγίου", after_genitive}, {U"Αγίας", after_feminine_genitive}, {U"Αγία", after_feminine},
              {U"Άγιο", after_accusative}, {U"Άγιος", before_name}}},
    // Before a number
    {U"αρ.", {{U"αριθμό", after_accusative}, {U"αριθμός", before_number}, {U"αριθμός", ends_text}}},
    {U"αριθμ.", {{U"αριθμόν", after_ypo}, {U"αριθμό", after_accusative}, {U"αριθμός", before_number}}},
    {U"Αρ.", {{U"Αριθμός", before_number}}},
    {U"αριθ.", {{U"αριθμός", before_number}}},
    {U"τηλ.", {U"τηλέφωνο"}},
    {U"Τηλ.", {U"Τηλέφωνο"}},
    {U"τηλ", {U"τηλέφωνο"}},
    {U"Τηλ", {U"Τηλέφωνο"}},
    {U"σελ.", {{U"σελίδες", before_page_range}, {U"σελίδα", nullptr}}},
    {U"Σελ.", {{U"Σελίδες", before_page_range}, {U"Σελίδα", nullptr}}},
    {U"τομ.", {{U"τόμος", before_number}}},
    {U"Τομ.", {{U"Τόμος", before_number}}},
    {U"σ.", {{U"σελίδα", before_number}}},
    {U"κεφ.", {{U"κεφάλαιο", before_number}, {U"κεφάλαιο", ends_text}}},
    {U"παρ.", {{U"παράγραφος", before_number}}},
    {U"ν.", {{U"νόμου", after_genitive}, {U"νόμο", after_accusative}, {U"νόμου", after_digit},
             {U"νόμος", before_number}}},
    {U"Ν.", {{U"Νόμου", after_genitive}, {U"Νόμο", after_accusative}, {U"Νόμου", after_digit},
             {U"Νόμος", before_number}}},
    {U"Νο", {{U"νούμερο", before_number}}},
    {U"No", {{U"νούμερο", before_number}}},
    {U"#", {{U"νούμερο", before_number}}},
    {U"No.", {{U"νούμερο", before_number}}},
    {U"Νο.", {{U"νούμερο", before_number}}},
    {U"no", {{U"νούμερο", before_number}}},
    // 19ος αι.: αιώνας; τον 5ο αι., του 15ου αι.: αιώνα
    {U"αι.", {{U"αιώνας", after_nominative_ordinal}, {U"αιώνα", nullptr}}},
    // Anywhere
    {U"π.χ.", {U"παραδείγματος χάριν"}},
    {U"Π.χ.", {U"Παραδείγματος χάριν"}},
    {U"κ.λπ.", {U"και λοιπά"}},
    {U"κ.λ.π.", {U"και λοιπά"}},
    {U"κτλ.", {U"και τα λοιπά"}},
    {U"κτλ", {U"και τα λοιπά"}},
    {U"κλπ.", {U"και λοιπά"}},
    {U"κλπ", {U"και λοιπά"}},
    {U"κ.ά.", {U"και άλλα"}},
    {U"κ.α.", {U"και άλλα"}},
    {U"κ.ο.κ.", {U"και ούτω καθεξής"}},
    {U"κ.ε.", {U"και εξής"}},
    {U"δηλ.", {U"δηλαδή"}},
    {U"βλ.", {U"βλέπε"}},
    {U"Βλ.", {U"Βλέπε"}},
    {U"περ.", {{U"περίπτωση", before_list_letter}, {U"περίπου", nullptr}}},
    {U"οδ.", {U"οδός"}},
    {U"λεωφ.", {U"λεωφόρος"}},
    {U"Λεωφ.", {U"Λεωφόρος"}},
    {U"μ.ο.", {{U"μέσο όρο", after_accusative}, {U"μέσος όρος", nullptr}}},
    {U"μ.ο", {{U"μέσο όρο", after_accusative}, {U"μέσος όρος", nullptr}}},
    {U"μ.ό.", {{U"μέσο όρο", after_accusative}, {U"μέσος όρος", nullptr}}},
    {U"μ.ό", {{U"μέσο όρο", after_accusative}, {U"μέσος όρος", nullptr}}},
    {U"κ.σ.", {{U"κουτάλι της σούπας", after_one}, {U"κουταλιά της σούπας", after_feminine_one},
               {U"κουταλιές της σούπας", nullptr}}},
    {U"Τ.Κ.", {U"ταχυδρομικός κώδικας"}},
    {U"τ.κ.", {U"ταχυδρομικός κώδικας"}},
    {U"Α.Ε.", {{U"Ανώνυμη Εταιρεία", after_company_name}}},
    {U"Ε.Π.Ε.", {U"Εταιρεία Περιορισμένης Ευθύνης"}},
    {U"Ο.Ε.", {{U"Ομόρρυθμη Εταιρεία", after_company_name}}},
    {U"Δ/νση", {U"Διεύθυνση"}},
    {U"δ/νση", {U"διεύθυνση"}},
    {U"Δ/ντής", {U"Διευθυντής"}},
    {U"π.Χ.", {U"προ Χριστού"}},
    {U"μ.Χ.", {U"μετά Χριστόν"}},
    {U"π.μ.", {U"προ μεσημβρίας"}},
    {U"μ.μ.", {U"μετά μεσημβρίας"}},
    {U"πμ", {{U"προ μεσημβρίας", after_digit}}},
    {U"μμ", {{U"μετά μεσημβρίας", after_digit}}},
  },
  .web = {.dot = U"τελεία", .at = U"παπάκι", .slash = U"κάθετος", .hyphen = U"παύλα", .underscore = U"κάτω παύλα", .backslash = U"ανάποδη κάθετος", .colon = U"άνω και κάτω τελεία", .tilde = U"περισπωμένη",
          .digits = {U"μηδέν", U"ένα", U"δύο", U"τρία", U"τέσσερα", U"πέντε", U"έξι", U"επτά", U"οκτώ", U"εννέα"},
          .www = U"www", .domains = {U"gr", U"cy"}},
  .closing = {U"κ.λπ.", U"κλπ.", U"κτλ.", U"κ.ά.", U"κ.ο.κ.", U"κ.ε.", U"π.Χ.", U"μ.Χ.", U"π.μ.", U"μ.μ."}
};

} // namespace verbalis::languages::el
