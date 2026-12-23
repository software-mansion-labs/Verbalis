#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_nl_test) {
  // A year of two digits after an apostrophe, but not a quote
  ASSERT_EQUALS(U"In de jaren negentig, een hit uit vijfentachtig. Hij zei 'tien procent'.",
                verbalize("nl", U"In de jaren '90, een hit uit '85. Hij zei '10 procent'."));
  ASSERT_EQUALS(U"Op eenentwintig maart tweeduizend vierentwintig om veertien uur dertig kostte het vijf euro vijftig.",
                verbalize("nl", U"Op 21 maart 2024 om 14.30 uur kostte het € 5,50.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"In negentienhonderdvijfentachtig waren er duizend vijfhonderd mensen, tweeëntwintig kinderen en "
      U"één hond.",
      verbalize("nl", U"In 1985 waren er 1.500 mensen, 22 kinderen en 1 hond.", only(&Options::numbers)));
  ASSERT_EQUALS(U"drie komma vijf procent, één komma nul vijf meter, honderdeen en tweeduizend vierhonderdvijftig",
                verbalize("nl", U"3,5%, 1,05 m, 101 en 2.450", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Hij werd derde, zij eenentwintigste, het honderdste jubileum en Willem de Derde.",
      verbalize("nl", U"Hij werd 3e, zij 21ste, het 100ste jubileum en Willem III.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Bel nul twee nul een twee drie vier vijf zes zeven op eenentwintig maart tweeduizend vierentwintig.",
                verbalize("nl", U"Bel 020-1234567 op 21-03-2024.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"tien tot vijftien kilometer, twee derde van de leden, twee komma vijf miljoen euro en "
      U"negenennegentig cent",
      verbalize("nl", U"10-15 km, 2/3 van de leden, € 2,5 miljoen en € 0,99", only(&Options::numbers)));
  ASSERT_EQUALS(U"onder andere de heer Jansen, nummer 12, tot en met 31 december.",
                verbalize("nl", U"o.a. dhr. Jansen, nr. 12, t/m 31 dec.", only(&Options::terms)));
  ASSERT_EQUALS(U"de jaren tachtig, jaren zeventig en tien seconden",
                verbalize("nl", U"de 1980s, '70s en 10s", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"zeven graden negentien minuten Noord, zesentachtig graden vierendertig minuten tien seconden N, "
      U"achtenzeventig graden negen minuten dertig seconden",
      verbalize("nl", U"07°19' Noord, 86°34'10\"N, 78° 9′ 30″", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"B keer tweehonderdzesenvijftig, twee keer (drie plus vier), (*negentienhonderdvierenvijftig), "
      U"Albums * negentienhonderdvierennegentig",
      verbalize("nl", U"B*256, 2 * (3 + 4), (*1954), Albums * 1994", Options{}));
  ASSERT_EQUALS(U"het WK (eenentwintig november tot achttien december), een zesde tot een derde",
                verbalize("nl", U"het WK (21/11-18/12), 1/6-1/3", only(&Options::numbers)));
  ASSERT_EQUALS(U"de Mercedes S vijfhonderdtachtig e, de derde plaats",
                verbalize("nl", U"de Mercedes S 580e, de 3e plaats", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Lazio won met één-twee, de twee-nul, om veertien uur dertig, de zestiger jaren en twintig duizend.",
      verbalize("nl", U"Lazio won met 1-2, de 2-0, om 14.30u, de 60er jaren en 20k.", only(&Options::numbers)));
  // A number glued to a word takes its whole decimal; a verse or a list keeps its comma
  ASSERT_EQUALS(
      U"zes komma drie procent en één komma vijf L, maar Gv achttien,drieëndertig b zevenendertig en "
      U"zeshonderdtien,zeshonderdveertig C,zeshonderdtwintig NCP",
      verbalize("nl", U"6,3procent en 1,5L, maar Gv 18,33b-37 en 610,640C,620NCP", only(&Options::numbers)));
  // x.0 next to a name in capitals is a version
  ASSERT_EQUALS(U"de Polo GTI twee punt nul, de twee punt nul VTEC, een vier komma nul liter V acht",
                verbalize("nl", U"de Polo GTI 2.0, de 2.0 VTEC, een 4.0 liter V8", only(&Options::numbers)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_nl_review_test) {
  ASSERT_EQUALS(U"Wacht een tel.", verbalize("nl", U"Wacht een tel."));
  ASSERT_EQUALS(U"met twee tot drie personen", verbalize("nl", U"met 2-3 personen"));
  ASSERT_EQUALS(U"zestienduizend zeshonderdvijfennegentig exemplaren", verbalize("nl", U"16695 exemplaren"));
  ASSERT_EQUALS(U"Een kaartje kost vijf euro per persoon.", verbalize("nl", U"Een kaartje kost €5,- per persoon."));
  ASSERT_EQUALS(U"vijf min drie is twee", verbalize("nl", U"5 - 3 = 2"));
  return true;
}

// A date with slashes and a two-digit year, day first; dotted ones keep their four-digit year
REGISTER_TEST(numbers_nl_slash_date_test) {
  ASSERT_EQUALS(U"Op twaalf mei tweeduizend twintig begon het.", verbalize("nl", U"Op 12/05/20 begon het."));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: drieëntwintig september, twee derde.", verbalize("nl", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node twintig punt elf, versie twee punt vier, v twee punt vier punt één.",
                verbalize("nl", U"Node 20.11, versie 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_nl_symbol_test) {
  // A minus sign between numbers is a minus, never a range; the min it leaves isn't minutes, unless seconds follow
  ASSERT_EQUALS(U"zeven min drie en tien min twee, vijf minuten dertig seconden",
                verbalize("nl", U"7 − 3 en 10−2, 5 min 30 s"));
  // The minus of 7 − 3 isn't read as minutes
  ASSERT_EQUALS(U"zeven min drie is vier", verbalize("nl", U"7 − 3 = 4"));
  // min after a number written as such stays minutes
  ASSERT_EQUALS(U"vijf minuten dertig", verbalize("nl", U"5 min 30"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_nl_code_test) {
  ASSERT_EQUALS(U"tussen tien en vijftien euro", verbalize("nl", U"tussen 10-15 euro"));
  ASSERT_EQUALS(U"CS, tweeduizend zesentwintig, nul acht een drie", verbalize("nl", U"CS-2026-0813"));
  ASSERT_EQUALS(U"tweeduizend zesentwintig, honderdachttien, vierduizend vierhonderdnegen",
                verbalize("nl", U"2026-118-4409"));
  ASSERT_EQUALS(U"nummer tweeduizend zesentwintig, zevenenzeventig", verbalize("nl", U"nr. 2026-77"));
  ASSERT_EQUALS(U"tien tot vijftien", verbalize("nl", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_nl_duration_test) {
  ASSERT_EQUALS(U"Het nummer heeft een duur van drie minuten zevenenveertig seconden.",
                verbalize("nl", U"Het nummer heeft een duur van 3:47."));
  ASSERT_EQUALS(U"De vergadering duurde van twaalf uur veertig tot dertien uur dertig.",
                verbalize("nl", U"De vergadering duurde van 12:40 tot 13:30."));
  ASSERT_EQUALS(U"Het gesprek duurde één minuut tweeënveertig seconden.", verbalize("nl", U"Het gesprek duurde 1:42."));
  ASSERT_EQUALS(U"om één uur tweeënveertig", verbalize("nl", U"om 1:42"));
  return true;
}

// Figures
REGISTER_TEST(numbers_nl_abbreviation_test) {
  ASSERT_EQUALS(U"Zie figuur drie", verbalize("nl", U"Zie fig. 3"));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_nl_compass_test) {
  ASSERT_EQUALS(U"op vijfendertig graden noord en negen graden oost", verbalize("nl", U"op 35° N en 9° O"));
  return true;
}

} // namespace verbalis::test
