#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_ro_test) {
  ASSERT_EQUALS(U"de cinci ori mai rapid, o dată", verbalize("ro", U"5x mai rapid, 1x"));
  ASSERT_EQUALS(
      U"Pe întâi iunie două mii douăzeci și patru, la ora paisprezece și treizeci, a costat doisprezece lei și "
      U"cincizeci de bani, iar un an are două luni libere și douăzeci și două de zile.",
      verbalize("ro", U"Pe 1 iunie 2024, la ora 14:30, a costat 12,50 lei, iar 1 an are 2 luni libere și 22 de zile.",
                only(&Options::numbers)));
  // The gender of the noun, and "de" from 20 on but not after 01-19
  ASSERT_EQUALS(
      U"Am doi ani, douăzeci și unu de ani, douăzeci și două de țări, o sută cinci lei, o mie douăsprezece locuri și "
      U"două mii patru sute cincizeci de oameni.",
      verbalize("ro", U"Am 2 ani, 21 de ani, 22 de țări, 105 lei, 1.012 locuri și 2.450 de oameni.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"al doilea, a doua, al douăzeci și unulea, a douăzeci și una, secolul al nouăsprezecelea, ediția a douăzeci și "
      U"cincea, Carol întâi, Liga întâi și locul trei.",
      verbalize("ro",
                U"al 2-lea, a 2-a, al 21-lea, a 21-a, secolul al XIX-lea, ediția a XXV-a, Carol I, Liga I și locul 3.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"doi virgulă cinci la sută, douăzeci la sută, cinci milioane de lei, douăzeci de euro, două kilograme, douăzeci "
      U"de kilometri, două tone, minus trei grade Celsius, anii nouăzeci.",
      verbalize("ro", U"2,5%, 20%, 5 mil. lei, €20, 2 kg, 20 km, 2 t, -3 °C, anii '90.", only(&Options::numbers)));
  ASSERT_EQUALS(U"domnul Popescu, numărul 5, strada Lipscani, aproximativ 10 oameni, etcetera.",
                verbalize("ro", U"dl. Popescu, nr. 5, str. Lipscani, aprox. 10 oameni, etc.", only(&Options::terms)));
  ASSERT_EQUALS(
      U"Legea numărul cincizeci și cinci din două mii douăzeci, două treimi din membri, zece – cincisprezece persoane, "
      U"a câștigat cu doi-unu, ora două, ora unu, două ore, cinci minute și treizeci de secunde.",
      verbalize("ro", U"Legea nr. 55/2020, 2/3 din membri, 10-15 persoane, a câștigat cu 2-1, ora 2, ora 1, 2:05:30.",
                Options{}));
  // Words left out by the text: 100 metri; a thousands comma; 112
  ASSERT_EQUALS(U"pe o sută de metri, două sute de mii de militari, a sunat la unu unu doi, pilonul doi de pensii",
                verbalize("ro", U"pe 100 metri, 200,000 de militari, a sunat la 112, pilonul 2 de pensii",
                          only(&Options::numbers)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_ro_review_test) {
  ASSERT_EQUALS(U"douăzeci virgulă cinci franci elvețieni", verbalize("ro", U"20,5 CHF"));
  ASSERT_EQUALS(U"două kilograme și douăzeci de kilograme", verbalize("ro", U"2,00 kg și 20,00 kg"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: douăzeci și trei septembrie, două treimi.", verbalize("ro", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node douăzeci punct unsprezece, versiunea doi punct patru, v doi punct patru punct unu.",
                verbalize("ro", U"Node 20.11, versiunea 2.4, v2.4.1."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_ro_code_test) {
  ASSERT_EQUALS(U"CS, două mii douăzeci și șase, zero opt unu trei", verbalize("ro", U"CS-2026-0813"));
  ASSERT_EQUALS(U"două mii douăzeci și șase, o sută optsprezece, patru mii patru sute nouă",
                verbalize("ro", U"2026-118-4409"));
  ASSERT_EQUALS(U"numărul două mii douăzeci și șase, șaptezeci și șapte", verbalize("ro", U"nr. 2026-77"));
  ASSERT_EQUALS(U"zece – cincisprezece", verbalize("ro", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_ro_duration_test) {
  ASSERT_EQUALS(U"Apelul a durat un minut patruzeci și două de secunde.", verbalize("ro", U"Apelul a durat 1:42."));
  ASSERT_EQUALS(U"la unu și patruzeci și două", verbalize("ro", U"la 1:42"));
  return true;
}

// Figures
REGISTER_TEST(numbers_ro_abbreviation_test) {
  ASSERT_EQUALS(U"Vezi figura trei", verbalize("ro", U"Vezi fig. 3"));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_ro_compass_test) {
  ASSERT_EQUALS(U"la treizeci și cinci de grade nord și nouă grade vest", verbalize("ro", U"la 35° N și 9° V"));
  return true;
}

// US$, with or without a number
REGISTER_TEST(numbers_ro_dollar_test) {
  ASSERT_EQUALS(U"milioane de dolari, cincisprezece dolari", verbalize("ro", U"milioane de US$, US$ 15"));
  return true;
}

// n° before a number, and one after another number in a score
REGISTER_TEST(numbers_ro_probe_fixes_test) {
  ASSERT_EQUALS(U"Dosarul numărul două mii patruzeci și unu", verbalize("ro", U"Dosarul n° 2041"));
  ASSERT_EQUALS(U"a câștigat cu doi-unu aseară", verbalize("ro", U"a câștigat cu 2:1 aseară"));
  return true;
}

} // namespace verbalis::test
