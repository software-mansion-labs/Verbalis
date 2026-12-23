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

namespace verbalis::languages::id {

using ::verbalis::numbers::DateFormat;
using ::verbalis::numbers::keys_of;
using ::verbalis::numbers::Notation;
using ::verbalis::numbers::PhoneFormat;
using ::verbalis::numbers::RomanCues;
using ::verbalis::numbers::SuffixFormat;
using ::verbalis::text::Keys;

inline constexpr std::array<std::u32string_view, 10> kOnes = {
  U"nol", U"satu", U"dua", U"tiga", U"empat", U"lima", U"enam", U"tujuh", U"delapan", U"sembilan"
};

// Scales from juta up, said with "satu" (satu juta, satu miliar): only seratus and seribu take "se-"
inline constexpr std::array<std::pair<uint64_t, std::u32string_view>, 5> kLargeScales = {{
  {1000000000000000000ULL, U"kuintiliun"}, {1000000000000000ULL, U"kuadriliun"}, {1000000000000ULL, U"triliun"},
  {1000000000ULL, U"miliar"}, {1000000ULL, U"juta"}
}};

// Capitalized, as Indonesian writes them
inline const std::vector<std::u32string> kMonths = {
  U"Januari", U"Februari", U"Maret",     U"April",   U"Mei",      U"Juni",
  U"Juli",    U"Agustus",  U"September", U"Oktober", U"November", U"Desember"
};

// Days of the week, which make a bare day and month in parentheses a date: Sabtu (18/11)
inline const std::unordered_set<std::u32string> kWeekdays = {
  U"senin", U"selasa", U"rabu", U"kamis", U"jumat", U"jum'at", U"sabtu", U"minggu", U"ahad"
};

// Currencies, said after the amount: Rp 10.000, sepuluh ribu rupiah
inline const std::unordered_map<std::u32string, std::u32string> kCurrencies = {
  {U"¢", U"sen"},
  {U"Rp", U"rupiah"},        {U"Rp.", U"rupiah"},      {U"IDR", U"rupiah"},     {U"$", U"dolar"},
  {U"US$", U"dolar AS"}, {U"AS$", U"dolar AS"},     {U"USD", U"dolar AS"},    {U"S$", U"dolar Singapura"}, {U"SGD", U"dolar Singapura"},
  {U"A$", U"dolar Australia"}, {U"AUD", U"dolar Australia"}, {U"HKD", U"dolar Hong Kong"}, {U"€", U"euro"},
  {U"EUR", U"euro"},         {U"£", U"pound sterling"}, {U"GBP", U"pound sterling"}, {U"¥", U"yen"},
  {U"JPY", U"yen"},          {U"RM", U"ringgit"},      {U"MYR", U"ringgit"},    {U"CNY", U"yuan"},
  {U"SAR", U"riyal"}
};

// Currencies written as letters which also precede an amount: Rp10 ribu, RM 50
inline const Keys kCurrencyWords = {U"Rp", U"RM"};

inline const std::unordered_map<std::u32string, std::u32string> kScales = {
  {U"ribu", U"ribu"},       {U"Ribu", U"ribu"},       {U"rb", U"ribu"},       {U"juta", U"juta"},
  {U"Juta", U"juta"},       {U"jt", U"juta"},         {U"miliar", U"miliar"}, {U"Miliar", U"miliar"},
  {U"milyar", U"miliar"},   {U"Milyar", U"miliar"},   {U"triliun", U"triliun"}, {U"Triliun", U"triliun"}
};

// Indonesian nouns have no plural after a number: lima kilometer
inline const std::unordered_map<std::u32string, std::u32string> kUnits = {
  {U"km", U"kilometer"},        {U"Km", U"kilometer"},       {U"m", U"meter"},           {U"cm", U"sentimeter"},
  {U"mm", U"milimeter"},        {U"km²", U"kilometer persegi"}, {U"km2", U"kilometer persegi"},
  {U"m²", U"meter persegi"},    {U"m2", U"meter persegi"},   {U"m³", U"meter kubik"},    {U"m3", U"meter kubik"},
  {U"ha", U"hektare"},          {U"kg", U"kilogram"},        {U"Kg", U"kilogram"},       {U"Gr", U"gram"},        {U"g", U"gram"},            {U"gr", U"gram"},
  {U"mg", U"miligram"},         {U"l", U"liter"},            {U"L", U"liter"},           {U"ml", U"mililiter"},
  {U"°C", U"derajat Celsius"},  {U"° C", U"derajat Celsius"}, {U"℃", U"derajat Celsius"}, {U"°", U"derajat"},
  {U"s", U"detik"}, {U"h", U"jam"}, {U"min", U"menit"},
  {U"°F", U"derajat Fahrenheit"}, {U"° F", U"derajat Fahrenheit"}, {U"℉", U"derajat Fahrenheit"},
  {U"km/jam", U"kilometer per jam"}, {U"km/h", U"kilometer per jam"}, {U"mph", U"mil per jam"},
  {U"W", U"watt"},              {U"kW", U"kilowatt"},        {U"MW", U"megawatt"},       {U"GW", U"gigawatt"},
  {U"kWh", U"kilowatt jam"},    {U"MWh", U"megawatt jam"},   {U"GWh", U"gigawatt jam"},  {U"V", U"volt"},
  {U"kV", U"kilovolt"},         {U"Hz", U"hertz"},           {U"MHz", U"megahertz"},     {U"GHz", U"gigahertz"},
  {U"KB", U"kilobita"},         {U"MB", U"megabita"},        {U"GB", U"gigabita"},       {U"TB", U"terabita"},
  {U"Mbps", U"megabit per detik"}, {U"Gbps", U"gigabit per detik"}, {U"mAh", U"miliampere jam"},
  {U"dB", U"desibel"},          {U"MP", U"megapiksel"},      {U"x", U"kali"}
};

inline const std::map<std::pair<uint64_t, uint64_t>, std::u32string> kFractions = {
  {{1, 2}, U"setengah"}, {{1, 4}, U"seperempat"}, {{3, 4}, U"tiga perempat"},
  // Names, not fractions: 9/11, 24/7
  {{9, 11}, U"sembilan sebelas"}, {{24, 7}, U"dua puluh empat tujuh"}, {{50, 50}, U"lima puluh lima puluh"}
};

// The compass after a coordinate: 7° 1′8″ LS (Lintang Selatan), 7°38'10.2"S
inline const std::unordered_map<std::u32string, std::u32string> kCompass = {
  {U"LU", U"Lintang Utara"}, {U"LS", U"Lintang Selatan"}, {U"BT", U"Bujur Timur"}, {U"BB", U"Bujur Barat"},
  {U"N", U"Lintang Utara"},  {U"S", U"Lintang Selatan"},  {U"E", U"Bujur Timur"},  {U"W", U"Bujur Barat"}
};

// Words before a clock time written with a dot: pukul 08.30
inline const std::unordered_set<std::u32string> kTimeWords = {U"pukul", U"jam", U"pkl", U"pkl."};

// Time zones after a clock time: 19.00 WIB, and the first word of their reading (19.00 Waktu Indonesia Barat)
inline const std::unordered_set<std::u32string> kTimeZones = {U"wib", U"wita", U"wit", U"waktu"};

// Words before a hyphen set apart from them and glued to a number, which is no minus: covid -19, ke -32
inline const std::unordered_set<std::u32string> kSpacedHyphenWords = {U"covid", U"ke"};

// Words which join the two clock times of a span: pukul 19.00 hingga 22.00, 08.00 s.d. 12.00 (sampai dengan)
inline const std::unordered_set<std::u32string> kRangeWords = {U"sampai", U"hingga", U"dengan", U"dan"};

// Starts of words of sport, which make a range of goals a score: menang 2-1, skor 1-1; no "gol" or "tim", which
// start "golongan" and "timur"
inline const Keys kSportWords = {
  U"skor", U"menang", U"kemenangan", U"kalah", U"kekalahan", U"imbang", U"laga", U"pertandingan", U"bertanding",
  U"gim", U"unggul", U"keunggulan", U"mengalahkan", U"menaklukkan", U"takluk", U"menekuk", U"membungkam",
  U"kedudukan", U"klasemen", U"sepak", U"liga", U"turnamen", U"final", U"semifinal", U"babak", U"timnas",
  U"mencetak", U"penalti", U"kiper", U"striker", U"juara"
};

// Nouns after a pair of numbers which make it a span, even in a text of sport: 2-3 hari, 50-60 persen
inline const std::unordered_set<std::u32string> kSpanNouns = {
  U"detik", U"menit", U"jam", U"hari", U"minggu", U"pekan", U"bulan", U"tahun", U"kali", U"persen"
};

// Paus Yohanes Paulus II (Paus Yohanes Paulus Kedua), Perang Dunia II, bab III (bab tiga), abad XXI
inline const RomanCues kRomanCues = {
  .names = {
    U"elizabeth", U"elisabeth", U"charles", U"george", U"william", U"henry", U"louis", U"napoleon", U"edward",
    U"richard", U"james", U"philip", U"felipe", U"juan", U"carlos", U"alfonso", U"willem", U"leopold", U"albert",
    U"frederick", U"frederik", U"peter", U"nicholas", U"alexander", U"ivan", U"mehmed", U"mehmet", U"murad",
    U"selim", U"abdullah", U"hassan", U"ramses", U"paulus", U"yohanes", U"benediktus", U"pius", U"leo",
    U"gregorius", U"klemens", U"fransiskus", U"buwono", U"hamengkubuwono", U"hamengkubuwana", U"pakubuwono",
    U"pakubuwana", U"mangkunegara", U"alam", U"dunia"
  },
  .before = {U"bab", U"jilid", U"tahap", U"golongan", U"kelas", U"komisi", U"kodam", U"seri", U"sesi", U"angkatan",
             U"gelombang", U"zona", U"tingkat", U"eselon", U"kuartal", U"triwulan", U"semester", U"pelita",
             U"divisi", U"grup", U"tipe", U"level", U"sektor", U"rayon", U"wilayah", U"abad"},
  .after = {}
};

// 1st, 5th, 30th: an ordinal written in English (pertama, kelima, ketiga puluh)
inline const Keys kOrdinalSuffixes = {U"st", U"nd", U"rd", U"th"};

// 1990-an, 30-an, 1990an, and in English 1840s, '80s, 70's: tens, said with -an (tiga puluhan)
inline const Keys kDecadeSuffixes = {U"-an", U"an", U"s"};
inline const SuffixFormat kDecadeFormat = {.apostrophes = true};

// 17-08-1945, 17/8/1945, 17.08.1945: with its year
inline const DateFormat kDateFormat = {.separators = U"-/.", .boundaries = U".,/-", .short_year = false};

// 0812-3456-7890, 0812 3456 7890, 021-1234567, (021) 1234567: an area code with a leading zero, then the number
inline const std::vector<PhoneFormat> kPhoneFormats = {
  {.groups = {{3, 4}, {3, 4}, {3, 5}}, .separators = U"- ", .leading_zero = true},
  {.groups = {{3, 4}, {6, 8}}, .separators = U"- ", .leading_zero = true},
  {.groups = {{3, 4}, {6, 8}}, .separators = U" ", .parenthesized = true, .leading_zero = true}
};

// What an amount is counted by after a slash: 80 km/jam, delapan puluh kilometer per jam
inline const std::unordered_map<std::u32string, std::u32string> kPer = {
  {U"jam", U"per jam"},     {U"h", U"per jam"},       {U"detik", U"per detik"}, {U"menit", U"per menit"},
  {U"hari", U"per hari"},   {U"bulan", U"per bulan"}, {U"tahun", U"per tahun"}, {U"kg", U"per kilogram"},
  {U"l", U"per liter"},     {U"liter", U"per liter"}, {U"km", U"per kilometer"}, {U"m", U"per meter"},
  {U"m2", U"per meter persegi"}, {U"m²", U"per meter persegi"}, {U"orang", U"per orang"}, {U"ton", U"per ton"},
  {U"gram", U"per gram"},   {U"kWh", U"per kilowatt jam"}
};

inline const Notation kNotation = {
  .group_separators = U".   ", .decimal_separators = U",.", .time_separators = U":.",
  .currencies = keys_of(kCurrencies), .scales = keys_of(kScales), .units = keys_of(kUnits), .fractions = true,
  .per = kPer, .whole_seconds = false,
  .code_cues = {U"nomor", U"id"},
  .duration_cues = {U"berlangsung", U"durasi", U"selama"},
  .minute_words = {U"menit"},
  .versions = {U"versi"}
};

// Words between numbers: 3.8.10, 10.0.0.51, 10-15, 1920x1080, 2-1, -5, 2 + 2, 3 1/4, 3 1/2, 4,5/5
inline const Joiners kJoiners = {
  .point = U"titik", .dot = U"titik", .range = U" sampai ", .by = U"kali", .score = U" ", .minus = U"minus",
  .plus = U"plus", .fraction = U" ", .half = U" setengah", .rating = U"dari"
};

using ::verbalis::text::after_any;
using ::verbalis::text::before_name;
using ::verbalis::text::before_number;
using ::verbalis::text::before_value;
using ::verbalis::text::between_numbers;
using ::verbalis::text::Readings;

// 7°27' - 7°50', 80%-90%, 30.000 °C - 50.000 °C, 15 April – 3 Mei: a dash after a measure or a date, before a
// number, is a span
inline bool after_measure(const ::verbalis::text::Context& context) {
  namespace unicode = ::verbalis::text::unicode;
  std::u32string_view head = context.head(), tail = context.tail();
  size_t last = head.find_last_not_of(U' '), next = tail.find_first_not_of(U' ');
  if (last == std::u32string_view::npos || last == 0 || next == std::u32string_view::npos ||
      !unicode::isdigit(tail[next])) {
    return false;
  }
  if (std::u32string_view(U"'\"′″%").find(head[last]) != std::u32string_view::npos) {
    return unicode::isdigit(head[last - 1]);
  }
  size_t start = head.find_last_of(U' ', last);
  std::u32string word(head.substr(start + 1, last - start));
  std::u32string number = context.before(2);
  return (kUnits.contains(word) || std::ranges::find(kMonths, word) != kMonths.end()) && !number.empty() &&
         std::ranges::all_of(number, [](char32_t c) { return unicode::isdigit(c) || c == U'.' || c == U','; });
}

inline const Readings kSymbols = {
  {U"§§", {U"pasal"}},
  {U"&", {U"dan"}},      {U"€", {U"euro"}},      {U"$", {U"dolar"}},     {U"£", {U"pound sterling"}},
  {U"+", {U"plus"}},     {U"=", {U"sama dengan"}}, {U"@", {U"et"}},      {U"%", {U"persen"}},
  {U"°", {U"derajat"}},  {U"#", {{U"sharp", ::verbalis::text::after_note}, U"tagar"}},     {U"²", {U"kuadrat"}},   {U"π", {U"pi"}},
  {U"×", {U"kali"}}, {U"÷", {U"dibagi"}},     {U"½", {U"setengah"}},  {U"§", {U"pasal"}},
  {U"≥", {U"lebih dari atau sama dengan"}},
  {U"≤", {U"kurang dari atau sama dengan"}},
  {U"±", {U"kurang lebih"}},
  {U"+/-", {U"kurang lebih"}},
  // Rp10.000,-: no cents
  {U",-", {U""}},
  // Only before a number: p<0.05, ~Rp145
  {U"<", {{U"kurang dari", before_value}}},
  {U">", {{U"lebih dari", before_value}}},
  {U"~", {{U"sekitar", before_value}}},
  {U"≈", {{U"sekitar", before_value}}},
  {U"-", {{U"sampai", after_measure}}},
  {U"–", {{U"sampai", after_measure}}},
  // Only between numbers: B*256
  {U"*", {{U"kali", between_numbers}}}
};

using ::verbalis::steps::Terms;

// Nouns a letter labels, after which H is that letter: Grup H, Blok H, Vitamin H
inline const std::unordered_set<std::u32string> kLabelWords = {U"grup", U"blok", U"vitamin", U"kelompok", U"huruf", U"kelas", U"tipe", U"gedung", U"ruang", U"zona", U"sektor", U"pasal", U"ayat", U"lantai", U"seri", U"pintu", U"jalur"};

// H Anang, H. Sulaiman, H SN Prana: a word of two letters or more after, which is a name, not an initial (H. W. Koch),
// nor after a noun the letter labels (Grup H Piala Dunia)
inline bool before_full_name(const ::verbalis::text::Context& context) {
  std::u32string word = context.after();
  return word.size() > 1 && ::verbalis::text::unicode::isupper(word[0]) && ::verbalis::text::unicode::isalpha(word[1]) &&
         !kLabelWords.contains(context.before());
}

inline const Terms kTerms = {
  .abbreviations = {
    // Before a number only: No. 5, KM 57
    {U"#", {{U"nomor", before_number}}},
    {U"No.", {{U"nomor", before_number}}},
    {U"no.", {{U"nomor", before_number}}},
    {U"No", {{U"nomor", before_number}}},
    {U"hlm.", {{U"halaman", before_number}}},
    {U"Hlm.", {{U"halaman", before_number}}},
    {U"hal.", {{U"halaman", before_number}}},
    {U"Hal.", {{U"Halaman", before_number}}},
    {U"p.", {{U"halaman", before_number}}},
    {U"KM", {{U"kilometer", before_number}}},
    {U"Km", {{U"kilometer", before_number}}},
    {U"pkl.", {{U"pukul", before_number}}},
    {U"pkl", {{U"pukul", before_number}}},
    {U"Pkl.", {{U"pukul", before_number}}},
    // After per: Rp6.800 per Kg
    {U"kg", {{U"kilogram", after_any({U"per"})}}},
    {U"Kg", {{U"kilogram", after_any({U"per"})}}},
    // Before a name: Jl. Sudirman, dr. Terawan
    {U"Jl.", {U"Jalan"}},
    {U"Jln.", {U"Jalan"}},
    {U"Jl", {{U"Jalan", before_name}}},
    {U"Gg.", {{U"Gang", before_name}}},
    {U"dr.", {{U"dokter", before_name}}},
    {U"drg.", {{U"dokter gigi", before_name}}},
    {U"Dr.", {{U"doktor", before_name}}},
    {U"Prof.", {{U"profesor", before_name}}},
    {U"Ir.", {{U"insinyur", before_name}}},
    {U"Hj.", {{U"Hajah", before_name}}},
    {U"H.", {{U"Haji", before_full_name}}},
    {U"H", {{U"Haji", before_full_name}}},
    {U"K.H.", {{U"Kiai Haji", before_name}}},
    {U"Bpk.", {{U"Bapak", before_name}}},
    {U"Sdr.", {{U"Saudara", before_name}}},
    {U"Kab.", {{U"Kabupaten", before_name}}},
    {U"Kec.", {{U"Kecamatan", before_name}}},
    {U"Kel.", {{U"Kelurahan", before_name}}},
    {U"Prov.", {{U"Provinsi", before_name}}},
    // Anywhere
    {U"dll.", {U"dan lain-lain"}},
    {U"dll", {U"dan lain-lain"}},
    {U"dsb.", {U"dan sebagainya"}},
    {U"dsb", {U"dan sebagainya"}},
    {U"dst.", {U"dan seterusnya"}},
    {U"dkk.", {U"dan kawan-kawan"}},
    {U"dkk", {U"dan kawan-kawan"}},
    {U"tsb.", {U"tersebut"}},
    {U"tsb", {U"tersebut"}},
    {U"yg", {U"yang"}},
    {U"dgn", {U"dengan"}},
    {U"utk", {U"untuk"}},
    {U"tdk", {U"tidak"}},
    {U"a.n.", {U"atas nama"}},
    {U"a.l.", {U"antara lain"}},
    {U"s.d.", {U"sampai dengan"}},
    {U"s/d", {U"sampai dengan"}},
    {U"tgl.", {U"tanggal"}},
    {U"vs", {U"versus"}},
    {U"vs.", {U"versus"}},
    // Time zones, said in full
    {U"WIB", {U"Waktu Indonesia Barat"}},
    {U"Wib", {U"Waktu Indonesia Barat"}},
    {U"wib", {U"Waktu Indonesia Barat"}},
    {U"WITA", {U"Waktu Indonesia Tengah"}},
    {U"Wita", {U"Waktu Indonesia Tengah"}},
    {U"wita", {U"Waktu Indonesia Tengah"}},
    {U"WIT", {U"Waktu Indonesia Timur"}},
  },
  .web = {.dot = U"titik", .at = U"et", .slash = U"garis miring", .hyphen = U"strip", .underscore = U"garis bawah", .backslash = U"garis miring terbalik", .colon = U"titik dua", .tilde = U"tilde",
          .digits = {U"nol", U"satu", U"dua", U"tiga", U"empat", U"lima", U"enam", U"tujuh", U"delapan", U"sembilan"},
          .www = U"we-we-we"},
  .closing = {U"dll.", U"dsb.", U"dst.", U"dkk.", U"tsb."}
};

} // namespace verbalis::languages::id
