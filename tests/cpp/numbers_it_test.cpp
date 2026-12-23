#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// Italian readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_it_test) {

  ASSERT_EQUALS(U"Il ventiquattro marzo duemilaventidue alle ventuno e trenta, e alle nove e cinque o alle tredici.",
                verbalize("it", U"Il 24/03/2022 alle 21.30, e alle 9:05 o alle 13:00.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ha ventuno anni, ventotto euro e primo maggio.",
                verbalize("it", U"Ha 21 anni, 28 euro e 1 maggio.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Negli anni ottanta e novanta, ma non 'ottantacinque.",
                verbalize("it", U"Negli anni '80 e '90, ma non '85.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Costa dieci euro e cinquanta centesimi e un euro o tre milioni di euro e diecimila euro.",
                verbalize("it", U"Costa 10,50 € e 1,00 € o 3 mln € e 10 mila €.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Ci sono settantaquattromila persone e uno virgola cinque milioni di abitanti, quattro K e quarantamila.",
      verbalize("it", U"Ci sono 74 mila persone e 1,5 milioni di abitanti, 4K e 40K.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Pesa un chilo e ventitré chili, un chilometro e centotto chilometri orari.",
                verbalize("it", U"Pesa 1 kg e 23 kg, 1 km e 108 km/h.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il primo e la seconda, il ventunesimo e la trentatreesima.",
                verbalize("it", U"Il 1º e la 2ª, il 21esimo e la 33esima.", only(&Options::numbers)));
  ASSERT_EQUALS(U"La versione due punto settantanove e uno punto tredici, il risultato due a uno e tre a due.",
                verbalize("it", U"La versione 2.79 e 1.13, il risultato 2-1 e 3:2.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Sono un milione di abitanti e duemilatrecentoquarantacinque persone, milletré e millecentotto e milleottanta.",
      verbalize("it", U"Sono 1.000.000 di abitanti e 2.345 persone, 1003 e 1108 e 1080.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Nel duemilaventitré e nel millenovecentonovantanove, ventitré e trentatré e centotré.",
                verbalize("it", U"Nel 2023 e nel 1999, 23 e 33 e 103.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ha un milione e due miliardi e milleuno e undicimila.",
                verbalize("it", U"Ha 1000000 e 2000000000 e 1001 e 11000.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Costa cinquanta centesimi, un centesimo, tre euro e cinquanta centesimi, due sterline e ottanta penny, "
      U"quattro virgola due sterline.",
      verbalize("it", U"Costa 0,50 €, 0,01 €, 3.50 €, 2,80 £, 4,2 £.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ha un figlio e una figlia, uno studente, un' ora, ma l'articolo uno comma due e uno su tre.",
                verbalize("it", U"Ha 1 figlio e 1 figlia, 1 studente, 1 ora, ma l'articolo 1 comma 2 e 1 su 3.",
                          only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Il quattro virgola tre per cento, ventinove virgola otto gradi e pesava tre virgola due chili, ma "
      U"Python tre punto dodici e la versione due punto uno.",
      verbalize("it", U"Il 4.3%, 29.8°C e pesava 3.2 chili, ma Python 3.12 e la versione 2.1.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Il primo gennaio, il secondo posto, la terza edizione, l'undicesima edizione, ma novanta gradi.",
      verbalize("it", U"Il 1° gennaio, il 2° posto, la 3° edizione, l'11° edizione, ma 90°.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Il diciassettesimo Meeting, terzo lotto, quinta tappa, del secondo battaglione, a trenta gradi.",
      verbalize("it", U"Il 17° Meeting, 3° lotto, 5° tappa, del 2.° battaglione, a 30°.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Alle diciassette e quindici minuti e ventisei secondi, il ventiquattro marzo duemilaventidue.",
                verbalize("it", U"Alle 17:15:26, il 24.03.2022.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Dura un'ora, centocinquantacinque giorni, quindici ampere, cinque chilometri al secondo, mezzo litro.",
      verbalize("it", U"Dura 1 h, 155 d, 15 A, 5 km/s, 1/2 litro.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il signor Rossi, la dottoressa Neri e l'avvocato Bianchi in piazza Grande, eccetera.",
                verbalize("it", U"Il Sig. Rossi, la Dott.ssa Neri e l'avv. Bianchi in p.za Grande, ecc."));

  // A falling or tied range among words of sport, or after an elided article, is a score
  ASSERT_EQUALS(U"Il Milan ha vinto due a uno dopo l'uno a uno, con trecentocinquanta-quattrocentocinquanta grammi.",
                verbalize("it", U"Il Milan ha vinto 2-1 dopo l'1-1, con 350-450 grammi.", only(&Options::numbers)));

  // Prime marks: a time joined by "e", and a lone 19″ in inches
  ASSERT_EQUALS(
      U"Ha chiuso in un minuto e dodici secondi e settantasei centesimi, con venticinque secondi di vantaggio.",
      verbalize("it", U"Ha chiuso in 1'12\"76, con 25” di vantaggio.", only(&Options::numbers)));
  ASSERT_EQUALS(U"In due ore undici minuti e tredici secondi, su uno schermo da diciannove pollici.",
                verbalize("it", U"In 2h11'13\", su uno schermo da 19″.", only(&Options::numbers)));
  ASSERT_EQUALS(U"È alto cinque piedi e cinque pollici.", verbalize("it", U"È alto 5'5\".", only(&Options::numbers)));

  // 1 after a participle counts its noun; a range takes the gender of a plural in -e
  ASSERT_EQUALS(U"Inclusa una bevanda e una-due volte al giorno.",
                verbalize("it", U"Inclusa 1 bevanda e 1-2 volte al giorno.", only(&Options::numbers)));

  // A day and a month without a year after an article, unless they may be a fraction or a decimal
  ASSERT_EQUALS(
      U"Dal ventuno settembre al ventisei settembre, il due terzi dei voti, al ventiquattro virgola tre per "
      U"cento, del venticinque febbraio.",
      verbalize("it", U"Dal 21/9 al 26/9, il 2/3 dei voti, al 24.3%, del 25.02."));

  return true;
}

// A range of percentages keeps a dash, not a minus
REGISTER_TEST(numbers_it_percent_range_test) {
  ASSERT_EQUALS(U"cinquanta per cento - settanta per cento", verbalize("it", U"50%-70%"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: ventitré settembre, due terzi.", verbalize("it", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node venti punto undici, versione due punto quattro, v due punto quattro punto uno.",
                verbalize("it", U"Node 20.11, versione 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_it_symbol_test) {
  // M€ and Mld€ read as millions and billions of euros
  ASSERT_EQUALS(U"tre virgola cinque milioni di euro e due miliardi di euro", verbalize("it", U"3,5 M€ e 2 Mld€"));
  return true;
}

REGISTER_TEST(numbers_it_number_sign_test) {
  // n° before a code reads as numero
  ASSERT_EQUALS(U"Il numero A dodici", verbalize("it", U"Il n° A12"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_it_code_test) {
  ASSERT_EQUALS(U"CS, duemilaventisei, zero otto uno tre", verbalize("it", U"CS-2026-0813"));
  ASSERT_EQUALS(U"duemilaventisei, centodiciotto, quattromilaquattrocentonove", verbalize("it", U"2026-118-4409"));
  ASSERT_EQUALS(U"pratica numero duemilaventisei, settantasette", verbalize("it", U"pratica n. 2026-77"));
  ASSERT_EQUALS(U"dieci-quindici", verbalize("it", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_it_duration_test) {
  ASSERT_EQUALS(U"La chiamata è durata un minuto e quarantadue secondi.",
                verbalize("it", U"La chiamata è durata 1:42."));
  ASSERT_EQUALS(U"La registrazione dura quarantotto minuti e dodici secondi.",
                verbalize("it", U"La registrazione dura 48:12."));
  ASSERT_EQUALS(U"alle una e quarantadue", verbalize("it", U"alle 1:42"));
  return true;
}

// Weekday ranges and references
REGISTER_TEST(numbers_it_abbreviation_test) {
  ASSERT_EQUALS(U"Aperto da lunedì a venerdì, riferimento dodici", verbalize("it", U"Aperto lun.-ven., rif. 12"));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_it_compass_test) {
  ASSERT_EQUALS(U"a trentacinque gradi ovest", verbalize("it", U"a 35° O"));
  return true;
}

// US$ without a number
REGISTER_TEST(numbers_it_dollar_test) {
  ASSERT_EQUALS(U"milioni di dollari", verbalize("it", U"milioni di US$"));
  return true;
}

// Every weekday abbreviation alone, beside another weekday, after a preposition, or before a date
REGISTER_TEST(numbers_it_weekday_test) {
  ASSERT_EQUALS(U"Aperto da lunedì a venerdì, chiuso sabato e domenica.",
                verbalize("it", U"Aperto lun.-ven., chiuso sab. e dom."));
  ASSERT_EQUALS(U"Il cinque mar. e fino a venerdì.", verbalize("it", U"Il 5 mar. e fino a ven."));
  return true;
}

// Md€ and M$, v. before a name, and an hours-long duration
REGISTER_TEST(numbers_it_probe_fixes_test) {
  ASSERT_EQUALS(U"due miliardi di euro, quaranta milioni di dollari", verbalize("it", U"2 Md€, 40 M$"));
  ASSERT_EQUALS(U"in via Garibaldi dodici", verbalize("it", U"in v. Garibaldi 12"));
  ASSERT_EQUALS(U"è durata un'ora e quarantadue minuti e cinque secondi", verbalize("it", U"è durata 1:42:05"));
  ASSERT_EQUALS(U"alle quattordici e trenta minuti e quindici secondi", verbalize("it", U"alle 14:30:15"));
  return true;
}

} // namespace verbalis::test
