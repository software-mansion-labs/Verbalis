#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_da_test) {
  ASSERT_EQUALS(U"I nitten hundrede og femogfirs var der et tusind fem hundrede mennesker, toogtyve børn og en hund.",
                verbalize("da", U"I 1985 var der 1.500 mennesker, 22 børn og 1 hund.", only(&Options::numbers)));
  ASSERT_EQUALS(U"den syttende maj to tusind og fireogtyve, klokken fjorten tredive og syv nul fem",
                verbalize("da", U"den 17. maj 2024, klokken 14.30 og 7:05", only(&Options::numbers)));
  ASSERT_EQUALS(U"Det kostede to hundrede og niogfyrre kroner og halvtreds øre og to komma fem millioner kroner.",
                verbalize("da", U"Det kostede 249,50 kr. og 2,5 mio. kr..", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"tre komma fem procent, en million, to millioner, et hundrede og en og to tusind fire hundrede og halvtreds",
      verbalize("da", U"3,5 %, 1.000.000, 2.000.000, 101 og 2.450", only(&Options::numbers)));
  ASSERT_EQUALS(U"Han tog tredje pladsen, hun blev enogtyvende i den anden verdenskrig og Christian den Fjerde.",
                verbalize("da", U"Han tog 3. pladsen, hun blev 21. i den 2. verdenskrig og Christian IV.",
                          only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Det skete i to tusind og treogtyve. Han kom fredag den femte, et år og et kilo senere.",
      verbalize("da", U"Det skete i 2023. Han kom fredag den 5., 1 år og 1 kg senere.", only(&Options::numbers)));
  ASSERT_EQUALS(U"ti til femten kilometer, to tredjedele af medlemmerne, den syttende maj og nittenhalvfemserne",
                verbalize("da", U"10-15 km, 2/3 af medlemmerne, den 17/5 og 1990'erne", only(&Options::numbers)));
  ASSERT_EQUALS(U"Holdet vandt kampen to-et efter et-et ved pausen, og den femogfyrreårige scorede.",
                verbalize("da", U"Holdet vandt kampen 2-1 efter 1-1 ved pausen, og den 45-årige scorede.",
                          only(&Options::numbers)));
  ASSERT_EQUALS(U"blandt andet for eksempel cirka og så videre, klokken nummer 5, stykke 2",
                verbalize("da", U"bl.a. f.eks. ca. osv., kl. nr. 5, stk. 2", only(&Options::terms)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_da_review_test) {
  ASSERT_EQUALS(U"en krone og halvtreds øre og nul kroner.", verbalize("da", U"1,50 kr. og 0,00 kr."));
  ASSERT_EQUALS(U"\"Christian den Fjerde\" og \"CV\"", verbalize("da", U"\"Christian IV\" og \"CV\""));
  ASSERT_EQUALS(U"Det tog fem sekunder. Han gik.", verbalize("da", U"Det tog 5 sek. Han gik."));
  ASSERT_EQUALS(U"otteoghalvfjerds grader et minut et sekund", verbalize("da", U"78° 1′ 1″"));
  // A code with letters after ISBN is not an ISBN: it read past the digit table
  ASSERT_EQUALS(U"ISBN fire seks Halvlegy \"tabteu\"", verbalize("da", U"ISBN 4-6Halvlegy \"tabteu\""));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: treogtyvende september, to tredjedele.", verbalize("da", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node tyve punkt elleve, version to punkt fire, v to punkt fire punkt en.",
                verbalize("da", U"Node 20.11, version 2.4, v2.4.1."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_da_code_test) {
  ASSERT_EQUALS(U"CS, to tusind og seksogtyve, nul otte en tre", verbalize("da", U"CS-2026-0813"));
  ASSERT_EQUALS(U"to tusind og seksogtyve, et hundrede og atten, fire tusind fire hundrede og ni",
                verbalize("da", U"2026-118-4409"));
  ASSERT_EQUALS(U"nummer to tusind og seksogtyve, syvoghalvfjerds", verbalize("da", U"nr. 2026-77"));
  ASSERT_EQUALS(U"ti til femten", verbalize("da", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_da_duration_test) {
  ASSERT_EQUALS(U"Opkaldet varede et minut toogfyrre sekunder.", verbalize("da", U"Opkaldet varede 1:42."));
  ASSERT_EQUALS(U"Optagelsen er otteogfyrre minutter tolv sekunder.", verbalize("da", U"Optagelsen er 48:12 min."));
  ASSERT_EQUALS(U"klokken en toogfyrre", verbalize("da", U"kl. 1:42"));
  return true;
}

// Figures
REGISTER_TEST(numbers_da_abbreviation_test) {
  ASSERT_EQUALS(U"Se figur tre", verbalize("da", U"Se fig. 3"));
  return true;
}

} // namespace verbalis::test
