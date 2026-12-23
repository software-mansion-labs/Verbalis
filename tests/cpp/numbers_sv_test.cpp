#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_sv_test) {
  ASSERT_EQUALS(
      U"Den sjuttonde maj tvåtusentjugofyra klockan fjorton och trettio kostade det tvåhundrafyrtionio kronor och "
      U"femtio öre.",
      verbalize("sv", U"Den 17 maj 2024 klockan 14.30 kostade det 249,50 kr.", only(&Options::numbers)));
  ASSERT_EQUALS(U"År nittonhundraåttiofem fanns det ettusenfemhundra personer, tjugotvå barn och en krona.",
                verbalize("sv", U"År 1985 fanns det 1 500 personer, 22 barn och 1 kr.", only(&Options::numbers)));
  ASSERT_EQUALS(U"tre komma fem procent, ett komma noll fem meter, ett kilo, en kilometer och femtio öre",
                verbalize("sv", U"3,5 %, 1,05 m, 1 kg, 1 km och 0,50 kr", only(&Options::numbers)));
  ASSERT_EQUALS(U"Han blev tredje, hon tjugoförsta, Karl den tolfte, två tredjedelar och en åttondel.",
                verbalize("sv", U"Han blev 3:e, hon 21:a, Karl XII, 2/3 och 1/8.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ring noll åtta fem sju tre sex fem ett noll noll den sjuttonde maj tvåtusentjugofyra.",
                verbalize("sv", U"Ring 08-573 651 00 den 2024-05-17.", only(&Options::numbers)));
  ASSERT_EQUALS(U"tio till femton kilometer, två komma fem miljoner kronor, en miljon och fem miljoner kronor",
                verbalize("sv", U"10-15 km, 2,5 miljoner kronor, 1 miljon och 5 MSEK", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Sverige vann med två-ett, i trettioårsåldern, på nittonhundranittiotalet och trettiotusen till "
      U"fyrtiotusen.",
      verbalize("sv", U"Sverige vann med 2-1, i 30-årsåldern, på 1990-talet och 30 000-40 000.",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"den fjärde till sjätte september, klockan elva till femton, på tiden två minuter och tretton komma åttioett "
      U"sekunder, "
      U"tjugoettan och Teater tjugotres",
      verbalize("sv", U"den 4-6 september, kl 11.00-15.00, på tiden 2.13,81, 21:an och Teater 23:s"));
  ASSERT_EQUALS(
      U"en hund och ett barn (DN den tjugoåttonde mars), det blev två-noll mot Fagersanna, covid nitton, "
      U"tjugofem kronor och tjugosex öre och första januari till fjortonde augusti.",
      verbalize("sv",
                U"1 hund och 1 barn (DN 28/3), det blev 2-0 mot Fagersanna, covid -19, 25:26 kronor och "
                U"1 januari-14 augusti."));
  ASSERT_EQUALS(
      U"på en krona och två öre till en krona och fyra öre, en Cheva trettiosju, ledare den tredje september, "
      U"första Tessalonikerbrevet, en halv deciliter och tjugofyra sju.",
      verbalize("sv", U"på 1:02–1:04 kronor, en Cheva -37, ledare 3/9, 1 Tessalonikerbrevet, ½ dl och 24/7."));
  ASSERT_EQUALS(
      U"Ring elva sjuttiosju, LT den tolfte december, SC Freiburg två, en komma en miljarder dollar, närmare "
      U"(ett mot två), fyra och tjugoett efter täten, STOCKHOLM den tjugosjunde januari tvåtusentjugotre och på "
      U"den första februari.",
      verbalize("sv",
                U"Ring 1177, LT 12/12, SC Freiburg II, 1,1 miljarder dollar, närmare (1–2), 4.21 efter "
                U"täten, STOCKHOLM 20230127 och på 1/2."));
  ASSERT_EQUALS(U"sändningstid till sjutton och fem till arton",
                verbalize("sv", U"sändningstid till 17.05-18.00", only(&Options::numbers)));
  ASSERT_EQUALS(U"fram till klockan sex, mellan klockan tjugoett och sex",
                verbalize("sv", U"fram till klockan 06, mellan kl 21 och 06"));
  ASSERT_EQUALS(U"området (sju fem tre tre sju två bindestreck ett sju sex åtta noll noll)",
                verbalize("sv", U"området (753372-176800)", only(&Options::numbers)));
  ASSERT_EQUALS(U"av så kallad adblockeridentifiering, ett så kallat fondhotell, så kallade överloppshus",
                verbalize("sv", U"av s.k. adblockeridentifiering, ett s.k. fondhotell, s.k. överloppshus",
                          only(&Options::terms)));
  ASSERT_EQUALS(U"bland annat klockan 14, till exempel cirka 5, nummer 12 och så vidare.",
                verbalize("sv", U"bl.a. kl. 14, t.ex. ca 5, nr 12 osv.", only(&Options::terms)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_sv_review_test) {
  ASSERT_EQUALS(U"I januari minus femton grader", verbalize("sv", U"I januari -15 grader"));
  ASSERT_EQUALS(U"Han åt en fjärdedel.", verbalize("sv", U"Han åt 1/4."));
  ASSERT_EQUALS(U"Matchen börjar klockan nitton och trettio", verbalize("sv", U"Matchen börjar 19.30"));
  ASSERT_EQUALS(U"(tio till femton minuter)", verbalize("sv", U"(10-15 minuter)"));
  ASSERT_EQUALS(U"mål arton minuter och en sekund", verbalize("sv", U"mål 18.01"));
  ASSERT_EQUALS(U"Han ringde tio gånger", verbalize("sv", U"Han ringde 10 gånger"));
  ASSERT_EQUALS(U"Det kostar tjugofem kronor och nittionio kronor.", verbalize("sv", U"Det kostar 25:- och 99:-."));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: den tjugotredje september, två tredjedelar.", verbalize("sv", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node tjugo punkt elva, version två punkt fyra, v två punkt fyra punkt ett.",
                verbalize("sv", U"Node 20.11, version 2.4, v2.4.1."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_sv_code_test) {
  ASSERT_EQUALS(U"CS, tvåtusentjugosex, noll åtta ett tre", verbalize("sv", U"CS-2026-0813"));
  ASSERT_EQUALS(U"tvåtusentjugosex, etthundraarton, fyratusenfyrahundranio", verbalize("sv", U"2026-118-4409"));
  ASSERT_EQUALS(U"nummer tvåtusentjugosex, sjuttiosju", verbalize("sv", U"nr 2026-77"));
  ASSERT_EQUALS(U"tio till femton", verbalize("sv", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_sv_duration_test) {
  ASSERT_EQUALS(U"Filmens längd är en timme fyrtioåtta minuter tjugo sekunder.",
                verbalize("sv", U"Filmens längd är 1:48:20."));
  ASSERT_EQUALS(U"Samtalet varade en minut fyrtiotvå sekunder.", verbalize("sv", U"Samtalet varade 1:42."));
  ASSERT_EQUALS(U"klockan ett och fyrtiotvå", verbalize("sv", U"kl. 1:42"));
  return true;
}

// Figures
REGISTER_TEST(numbers_sv_abbreviation_test) {
  ASSERT_EQUALS(U"Se figur tre", verbalize("sv", U"Se fig. 3"));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_sv_compass_test) {
  ASSERT_EQUALS(U"vid trettiofem grader nord och nio grader väst", verbalize("sv", U"vid 35° N och 9° V"));
  return true;
}

} // namespace verbalis::test
