#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_nb_test) {
  ASSERT_EQUALS(
      U"Den syttende mai to tusen og tjuefire klokka fjorten tretti kostet det to hundre og førtini kroner "
      U"og femti øre.",
      verbalize("nb", U"Den 17. mai 2024 klokka 14.30 kostet det 249,50 kr.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"I nittenåttifem var det ett tusen fem hundre mennesker, tjueto barn og ett år. Det var to tusen og nitten.",
      verbalize("nb", U"I 1985 var det 1.500 mennesker, 22 barn og 1 år. Det var 2019.", only(&Options::numbers)));
  ASSERT_EQUALS(U"tre komma fem prosent, én komma null fem meter, hundre og en og to tusen fire hundre og femti",
                verbalize("nb", U"3,5 %, 1,05 m, 101 og 2 450", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Han ble tredje mann, hun tjueførste mann, det hundrede jubileet og Harald den femte.",
      verbalize("nb", U"Han ble 3. mann, hun 21. mann, det 100. jubileet og Harald V.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ring to to tre tre fire fire fem fem innen syttende mai to tusen og tjuefire.",
                verbalize("nb", U"Ring 22 33 44 55 innen 17.05.2024.", only(&Options::numbers)));
  ASSERT_EQUALS(U"ti til femten kilometer, to tredjedeler av medlemmene, to komma fem millioner kroner og femti øre",
                verbalize("nb", U"10-15 km, 2/3 av medlemmene, 2,5 mill. kroner og 0,50 kr", only(&Options::numbers)));
  ASSERT_EQUALS(U"blant annet for eksempel cirka 5, nummer 12, klokka 14 og så videre.",
                verbalize("nb", U"bl.a. f.eks. ca. 5, nr. 12, kl. 14 osv.", only(&Options::terms)));
  ASSERT_EQUALS(
      U"Lillestrøm vant to-en, på nittitallet, tjuefemåringen og i nitten tretti-tiden søndag tjuesjette "
      U"februar.",
      verbalize("nb", U"Lillestrøm vant 2-1, på 90-tallet, 25-åringen og i 19.30-tiden søndag 26.02.",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"Fra ti tusen kroner, klokka femten. Bussen går sju tjuefem.",
                verbalize("nb", U"Fra kr 10.000, klokka 15. Bussen går 07.25.", only(&Options::numbers)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_nb_review_test) {
  ASSERT_EQUALS(U"Washington DC", verbalize("nb", U"Washington DC"));
  ASSERT_EQUALS(U"Over tretten tusen tre hundre mennesker", verbalize("nb", U"Over 13300 mennesker"));
  ASSERT_EQUALS(U"Han var borte i to til tre uker.", verbalize("nb", U"Han var borte i 2-3 uker."));
  ASSERT_EQUALS(U"Hun var den tusende kunden i dag.", verbalize("nb", U"Hun var den 1000. kunden i dag."));
  ASSERT_EQUALS(U"ett minutt og ett pund", verbalize("nb", U"1 min og £1"));
  ASSERT_EQUALS(U"Det koster to hundre og førtini kroner.", verbalize("nb", U"Det koster kr 249,-."));
  ASSERT_EQUALS(U"gårdsnummer to skråstrek fem", verbalize("nb", U"gnr 2/5"));
  ASSERT_EQUALS(U"elleve komma null åtte sekunder, åtte timer, minus førti grader fahrenheit",
                verbalize("nb", U"11.08 s, 8h, -40°F"));
  // Primes: minutes and seconds when the seconds can't be inches; not after degrees
  ASSERT_EQUALS(U"fem minutter tretti sekunder, to timer elleve minutter tretten sekunder, seks'to\"",
                verbalize("nb", U"5'30\", 2h11'13\", 6'2\""));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: tjuetredje september, to tredjedeler.", verbalize("nb", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node tjue punkt elleve, versjon to punkt fire, v to punkt fire punkt en.",
                verbalize("nb", U"Node 20.11, versjon 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_nb_symbol_test) {
  // ÷ is a minus in Norway, as in Denmark
  ASSERT_EQUALS(U"førtiåtte minus seks", verbalize("nb", U"48 ÷ 6"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_nb_code_test) {
  ASSERT_EQUALS(U"CS, to tusen og tjueseks, null åtte en tre", verbalize("nb", U"CS-2026-0813"));
  ASSERT_EQUALS(U"to tusen og tjueseks, hundre og atten, fire tusen fire hundre og ni",
                verbalize("nb", U"2026-118-4409"));
  ASSERT_EQUALS(U"nummer to tusen og tjueseks, syttisju", verbalize("nb", U"nr. 2026-77"));
  ASSERT_EQUALS(U"ti til femten", verbalize("nb", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_nb_duration_test) {
  ASSERT_EQUALS(U"Samtalen varte ett minutt førtito sekunder.", verbalize("nb", U"Samtalen varte 1:42."));
  ASSERT_EQUALS(U"klokka ett førtito", verbalize("nb", U"kl. 1:42"));
  return true;
}

// Figures
REGISTER_TEST(numbers_nb_abbreviation_test) {
  ASSERT_EQUALS(U"Se figur tre", verbalize("nb", U"Se fig. 3"));
  return true;
}

} // namespace verbalis::test
