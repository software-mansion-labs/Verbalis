#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// German readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_de_test) {

  ASSERT_EQUALS(U"Am ersten Januar zweitausendzwanzig um achtzehn Uhr dreißig kostete es zwölf Euro neunundneunzig.",
                verbalize("de", U"Am 1. Januar 2020 um 18:30 Uhr kostete es 12,99 €.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Er wird in zweiter und dritter Lesung beraten.",
                verbalize("de", U"Er wird in 2. und 3. Lesung beraten.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Nur eine Person kam, eintausendneunhundertfünfundvierzig Einwohner, im Jahr neunzehnhundertfünfundvierzig.",
      verbalize("de", U"Nur 1 Person kam, 1945 Einwohner, im Jahr 1945.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Die neunziger Jahre und die Neunziger, achtprozentige Lösung, Vier-Zimmer-Wohnung und dreißigjährige.",
      verbalize("de", U"Die 90er Jahre und die 90er, 8%ige Lösung, 4-Zimmer-Wohnung und 30-jährige.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Ruf null drei null eins zwei drei vier fünf sechs sieben an, am zwölften März ist es so weit, drei Viertel und "
      U"fünf Siebtel der Stimmen.",
      verbalize("de", U"Ruf 030 1234567 an, am 12. 3. ist es so weit, 3/4 und 5/7 der Stimmen.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"ein bis zwei Werktage, mit einer Stimme, Seite eins und fünf Kilogramm Mehl für einen Euro, zwei Komma fünf "
      U"Millionen Euro.",
      verbalize("de", U"1 bis 2 Werktage, mit 1 Stimme, Seite 1 und 5 kg Mehl für 1 €, 2,5 Mio. Euro.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Es ist eintausendneunhundertzwanzig mal eintausendachtzig und zehn bis fünfzehn Kilometer entfernt, zwanzig "
      U"Prozent mehr.",
      verbalize("de", U"Es ist 1920 mal 1080 und 10-15 km entfernt, 20 % mehr.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Es fiel um minus ein Drittel und minus zwei ein Drittel Grad.",
                verbalize("de", U"Es fiel um -1/3 und -2 1/3 Grad.", only(&Options::numbers)));
  // Review of #12: a feminine genitive name, one degree, a negative four-digit number, English spellings of names
  ASSERT_EQUALS(
      U"Die Krönung Elisabeths der Zweiten bei ein Grad dreißig Minuten, auf minus eintausendeinhundertsiebzig.",
      verbalize("de", U"Die Krönung Elisabeths II. bei 1° 30′, auf -1170."));
  ASSERT_EQUALS(U"Victoria die Zweite und Henry der Achte.", verbalize("de", U"Victoria II. und Henry VIII."));
  ASSERT_EQUALS(U"Die Epoche Königin Victorias der Ersten.", verbalize("de", U"Die Epoche Königin Victorias I."));
  ASSERT_EQUALS(
      U"Er zahlte achtzehntausendachthundertachtzig Euro für eine Billiarde zweihundert Billionen, PLZ vier null "
      U"vier sieben vier.",
      verbalize("de", U"Er zahlte 18880 € für 1200000000000000, PLZ 40474.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Es kostet zwei Dollar, zwei Euro zwanzig und zwei Komma zwei eins Millionen Euro.",
                verbalize("de", U"Es kostet $2,000, 2,200 € und €2,21 millionen.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Um zwei Uhr zwei Minuten dreiundzwanzig Sekunden lief er zwei Stunden acht Minuten neunundzwanzig "
      U"Sekunden.",
      verbalize("de", U"Um 02:02:23 Uhr lief er 2:08:29.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ruf null vier eins eins eins zwei drei vier eins zwei drei vier an.",
                verbalize("de", U"Ruf (0411) 1234-1234 an.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Es wog neunzig Millionen Gramm, ein einhalb Fuß lang, bei zweiundvierzigtausend pro Quadratmeter.",
                verbalize("de", U"Es wog 90 Millionen g, 1 1/2 ft lang, bei 42000/m².", only(&Options::numbers)));
  ASSERT_EQUALS(U"Mister Bean und Professor Doktor Klein, zum Beispiel am zweiten Januar zweitausenddrei.",
                verbalize("de", U"Mr. Bean und Prof. Dr. Klein, z.B. am 2. Jan. 2003."));
  ASSERT_EQUALS(
      U"Er kam am dritten, traf am dritten Mai zum zwanzigsten Mal und siegte am dritten.",
      verbalize("de", U"Er kam am 3., traf am 3ten Mai zum 20sten Mal und siegte am 3.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Er wurde zwei. Er kam von neunzehnhundertdreiundachtzig.",
                verbalize("de", U"Er wurde 2. Er kam von 1983.", only(&Options::numbers)));
  ASSERT_EQUALS(U"am zweiten März zweitausenddrei", verbalize("de", U"am 2. mär. 2003"));
  ASSERT_EQUALS(U"Es kostet einen Euro neunundsiebzig, er lief einen Kilometer, aber ein Euro ist viel.",
                verbalize("de", U"Es kostet 1,79 €, er lief 1 km, aber 1 Euro ist viel.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"In der Saison zweitausenddreiundzwanzig vierundzwanzig kostet er zwölf Euro fünfzig pro Quadratmeter.",
      verbalize("de", U"In der Saison 2023/24 kostet er 12,50 €/m².", only(&Options::numbers)));
  ASSERT_EQUALS(U"Er trank einen halben Liter, nach einer halben Stunde, mit einem Achtel der Leute.",
                verbalize("de", U"Er trank 1/2 l, nach 1/2 Stunde, mit 1/8 der Leute.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ruf null acht neun neun acht sieben sechs an, Leistung eintausendvierhundert Megawatt.",
                verbalize("de", U"Ruf (089) 98 76 an, Leistung 1.400 MW.", only(&Options::numbers)));

  // A unit or currency per unit; not alternatives (400GB/800GB) nor 24/7
  ASSERT_EQUALS(
      U"Gold kostet drei Dollar pro Unze, Sand fünf Kilogramm pro Quadratmeter, und vierhundert "
      U"Gigabyte/achthundert Gigabyte laufen vierundzwanzig/sieben.",
      verbalize("de", U"Gold kostet 3 $/oz, Sand 5 kg/m², und 400GB/800GB laufen 24/7.", only(&Options::numbers)));

  // A pair like a clock time among words of sport is a score, unless a time word comes before it
  ASSERT_EQUALS(
      U"Die Füchse siegten mit siebenunddreißig zu neunundzwanzig (zwanzig zu dreizehn), Anpfiff um fünfzehn Uhr "
      U"einundzwanzig.",
      verbalize("de", U"Die Füchse siegten mit 37:29 (20:13), Anpfiff um 15:21.", only(&Options::numbers)));

  // A spaced date after "am" and a weekday, with a space before its year, or in parentheses
  ASSERT_EQUALS(U"Am Freitag, siebten Juni zweitausendneunzehn und (sechzehnten Dezember).",
                verbalize("de", U"Am Freitag, 7. 6. 2019 und (16. 12.)."));

  // A version or a section number is no date, but a short date after a date cue is
  ASSERT_EQUALS(U"Version drei Punkt acht Punkt zehn und Paragraph vier Punkt eins Punkt zwölf.",
                verbalize("de", U"Version 3.8.10 und Paragraph 4.1.12."));
  ASSERT_EQUALS(U"Termin am Freitag, siebten Juni zweitausendneunzehn.",
                verbalize("de", U"Termin am Freitag, 7.6.19."));

  // Feet and inches by a word of height
  ASSERT_EQUALS(U"Er ist sechs Fuß zwei Zoll groß.", verbalize("de", U"Er ist 6'2\" groß.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Um zehn Uhr, zehn Uhr und zwölf Uhr dreißig.", verbalize("de", U"Um 10:00h, 10.00h und 12h30."));

  // A minus sign apart from its number
  ASSERT_EQUALS(U"die niedrigste betrug minus vierzig Grad Celsius", verbalize("de", U"die niedrigste betrug − 40 °C"));

  // A range of ordinals
  ASSERT_EQUALS(U"am ersten bis dritten Mai", verbalize("de", U"am 1.–3. Mai"));
  ASSERT_EQUALS(U"erster bis dritter.", verbalize("de", U"1.–3."));
  // A season's short year reads short, but the full year into the next century
  ASSERT_EQUALS(U"zweitausendfünf bis sechs, neunzehnhundertneunundneunzig bis zweitausend",
                verbalize("de", U"2005-06, 1999-00"));
  return true;
}

// A date with slashes and a two-digit year, day first
REGISTER_TEST(numbers_de_slash_date_test) {
  ASSERT_EQUALS(U"Am zwölften Mai zweitausendzwanzig begann es.", verbalize("de", U"Am 12/05/20 begann es."));
  return true;
}

// A year or an amount before an abbreviation ends a sentence; 1. FC Köln is an ordinal
REGISTER_TEST(numbers_de_abbreviation_ordinal_test) {
  ASSERT_EQUALS(U"zweitausendvierundzwanzig. USA", verbalize("de", U"2024. USA"));
  ASSERT_EQUALS(U"fünfhundert. EU", verbalize("de", U"500. EU"));
  ASSERT_EQUALS(U"erster FC Köln", verbalize("de", U"1. FC Köln"));
  return true;
}

// An opening bracket starts a phrase, as the text does: (11. Minute)
REGISTER_TEST(numbers_de_bracket_ordinal_test) {
  ASSERT_EQUALS(U"Tor (elfte Minute), (erster Platz)", verbalize("de", U"Tor (11. Minute), (1. Platz)"));
  ASSERT_EQUALS(U"[erster Platz]", verbalize("de", U"[1. Platz]"));
  return true;
}

// A hyphen or a dash between percentages is a range; a minus after a space or a comma stays a sign
REGISTER_TEST(numbers_de_percent_range_test) {
  ASSERT_EQUALS(U"Zwischen zehn und fünfzehn Kilometer und zwischen neunzehnhundertneunzig und zweitausend.",
                verbalize("de", U"Zwischen 10-15 km und zwischen 1990-2000."));
  ASSERT_EQUALS(U"fünfzig Prozent bis siebzig Prozent", verbalize("de", U"50%-70%"));
  ASSERT_EQUALS(U"fünfzig Prozent bis siebzig Prozent", verbalize("de", U"50 % – 70 %"));
  ASSERT_EQUALS(U"fünf Prozent minus drei Prozent", verbalize("de", U"5% -3%"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: dreiundzwanzigster September, zwei Drittel.", verbalize("de", U"A: 23/09, 2/3."));
  ASSERT_EQUALS(U"DLAK dreiundzwanzig/zwölf am vierzehnten März.", verbalize("de", U"DLAK 23/12 am 14/03."));
  // A range of two slashed dates reads both
  ASSERT_EQUALS(U"dreizehnter Mai bis siebzehnter Mai", verbalize("de", U"13/05-17/05"));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node zwanzig Punkt elf, Version zwei Punkt vier, v zwei Punkt vier Punkt eins.",
                verbalize("de", U"Node 20.11, Version 2.4, v2.4.1."));

  // 677 900 123: a country's own phone number reads as one without a word before it; Code 302 118
  ASSERT_EQUALS(U"Geben Sie den Code drei null zwei eins eins acht ein.",
                verbalize("de", U"Geben Sie den Code 302 118 ein."));

  return true;
}

REGISTER_TEST(numbers_de_symbol_test) {
  // A minus sign between numbers is a minus, never a range
  ASSERT_EQUALS(U"sieben minus drei gleich vier, und zehn minus zwei", verbalize("de", U"7 − 3 = 4, und 10−2"));
  // ÷ reads as division
  ASSERT_EQUALS(U"Rechne achtundvierzig geteilt durch sechs.", verbalize("de", U"Rechne 48 ÷ 6."));
  // A comparison after a name says größer als; before a value after a word, mehr als
  ASSERT_EQUALS(U"Werte größer als fünfzig, x kleiner als fünf, auch mehr als einhundert Kilometer pro Stunde",
                verbalize("de", U"Werte > 50, x<5, auch >100 km/h"));
  // ¢ reads as Cent
  ASSERT_EQUALS(U"fünfzig Cent", verbalize("de", U"50¢"));
  return true;
}

REGISTER_TEST(numbers_de_number_sign_test) {
  // # before a number reads as Nummer, before a word as Hashtag
  ASSERT_EQUALS(U"Bug Nummer zweitausenddreiundneunzig und Hashtag Berlin", verbalize("de", U"Bug #2093 und #Berlin"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_de_code_test) {
  ASSERT_EQUALS(
      U"Der Code eins Z, neun neun neun, AA eins, null eins, zwei drei vier fünf, sechs sieben acht vier und die "
      U"Sendung zwei null, vier vier sieben eins, null null neun zwei.",
      verbalize("de", U"Der Code 1Z 999 AA1 01 2345 6784 und die Sendung 20 4471 0092."));
  ASSERT_EQUALS(U"CS, zweitausendsechsundzwanzig, null acht eins drei", verbalize("de", U"CS-2026-0813"));
  ASSERT_EQUALS(U"HP, V zwei, einhundertvierzehn", verbalize("de", U"HP-V2-114"));
  ASSERT_EQUALS(U"zweitausendsechsundzwanzig, einhundertachtzehn, viertausendvierhundertneun",
                verbalize("de", U"2026-118-4409"));
  ASSERT_EQUALS(U"Fall Nummer zweitausendsechsundzwanzig, siebenundsiebzig", verbalize("de", U"Fall Nr. 2026-77"));
  ASSERT_EQUALS(U"Rechnung Nummer zweitausendsechsundzwanzig, null vier eins sieben",
                verbalize("de", U"Rechnung Nr. 2026-0417"));
  ASSERT_EQUALS(U"zehn bis fünfzehn", verbalize("de", U"10-15"));
  return true;
}

// A dotted time before bis and a time with Uhr
REGISTER_TEST(numbers_de_dotted_time_range_test) {
  ASSERT_EQUALS(U"Ihr Lieferzeitfenster ist neun Uhr dreißig bis elf Uhr dreißig.",
                verbalize("de", U"Ihr Lieferzeitfenster ist 9.30 bis 11.30 Uhr."));
  ASSERT_EQUALS(U"Der Kurs stieg von neun Komma drei null bis elf Komma drei null",
                verbalize("de", U"Der Kurs stieg von 9.30 bis 11.30"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_de_duration_test) {
  ASSERT_EQUALS(U"Die Dauer der Aufnahme beträgt zwölf Minuten vierzig Sekunden.",
                verbalize("de", U"Die Dauer der Aufnahme beträgt 12:40."));
  ASSERT_EQUALS(U"Das Gespräch dauerte eine Minute zweiundvierzig Sekunden.",
                verbalize("de", U"Das Gespräch dauerte 1:42."));
  ASSERT_EQUALS(U"Die Aufnahme ist achtundvierzig Minuten zwölf Sekunden lang.",
                verbalize("de", U"Die Aufnahme ist 48:12 Minuten lang."));
  ASSERT_EQUALS(U"achtundvierzig Minuten zwölf Sekunden.", verbalize("de", U"48:12 Min."));
  ASSERT_EQUALS(U"achtundvierzig Minuten zwölf Sekunden später", verbalize("de", U"48:12 Min. später"));
  ASSERT_EQUALS(U"um ein Uhr zweiundvierzig", verbalize("de", U"um 1:42 Uhr"));
  ASSERT_EQUALS(U"Das Spiel endete zwei zu eins.", verbalize("de", U"Das Spiel endete 2:1."));
  return true;
}

// Street, title, and weekday abbreviations: Hauptstr., Hr., Fr. (Frau before a name, Freitag after bis), Mo.-Fr.
REGISTER_TEST(numbers_de_abbreviation_test) {
  ASSERT_EQUALS(U"Gate Nummer B sieben, die Hauptstraße und der Schlossplatz fünf, Berliner Straße drei",
                verbalize("de", U"Gate Nr. B7, die Hauptstr. und der Schlosspl. 5, Berliner Str. 3"));
  ASSERT_EQUALS(U"Frau Lopez ist bis Freitag im Urlaub, Herr und Frau Clarke auch.",
                verbalize("de", U"Fr. Lopez ist bis Fr. im Urlaub, Hr. und Fr. Clarke auch."));
  ASSERT_EQUALS(U"Voraussichtliche Ankunft, Kapitän Lewis, der Mount Everest",
                verbalize("de", U"Vorauss. Ankunft, Kpt. Lewis, der Mt. Everest"));
  ASSERT_EQUALS(U"Geöffnet Montag bis Freitag und Montag bis Freitag, das Expl.",
                verbalize("de", U"Geöffnet Mo.-Fr. und Mo-Fr, das Expl."));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_de_compass_test) {
  ASSERT_EQUALS(U"bei fünfunddreißig Grad Nord und neun Grad West", verbalize("de", U"bei 35° N und 9° W"));
  return true;
}

// Every weekday abbreviation alone, beside another weekday, after a preposition, or before a date
REGISTER_TEST(numbers_de_weekday_test) {
  ASSERT_EQUALS(U"Montag bis Freitag offen, Samstag und Sonntag zu.",
                verbalize("de", U"Mo.-Fr. offen, Sa. und So. zu."));
  ASSERT_EQUALS(U"Er kam So. Es war so.", verbalize("de", U"Er kam So. Es war so."));
  return true;
}

// Fig. before a number, and an amount before mehr as a measure in the accusative
REGISTER_TEST(numbers_de_reverb_pass_test) {
  ASSERT_EQUALS(U"Ich programmiere in C Sharp und F Sharp.", verbalize("de", U"Ich programmiere in C# und F#."));
  ASSERT_EQUALS(U"Die Herleitung steht in Figur vier des Anhangs.",
                verbalize("de", U"Die Herleitung steht in Fig. 4 des Anhangs."));
  ASSERT_EQUALS(U"Sie kostete in den USA einen Cent mehr als heute.",
                verbalize("de", U"Sie kostete in den USA 1¢ mehr als heute."));
  return true;
}

// The end of a ratio before the noun of a compound stays lowercase
REGISTER_TEST(numbers_de_ratio_compound_test) {
  ASSERT_EQUALS(U"Eine drei zu eins-Mischung aus Sand und Zement.",
                verbalize("de", U"Eine 3:1-Mischung aus Sand und Zement."));
  ASSERT_EQUALS(U"eine Vier-Zimmer-Wohnung", verbalize("de", U"eine 4-Zimmer-Wohnung"));
  return true;
}

} // namespace verbalis::test
