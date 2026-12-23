#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_is_test) {
  ASSERT_EQUALS(
      U"Hann fæddist sautjánda júní nítján hundruð fjörutíu og fjögur og dó árið tvö þúsund tuttugu og "
      U"fjögur.",
      verbalize("is", U"Hann fæddist 17. júní 1944 og dó árið 2024.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Það kostaði eitt þúsund og fimm hundruð krónur og þrjá milljarða króna.",
                verbalize("is", U"Það kostaði 1.500 kr. og 3 ma. kr.", only(&Options::numbers)));
  // 1 to 4 agree with the noun after, in the case of the preposition before or of the noun's form
  ASSERT_EQUALS(U"klukkan fjórtán þrjátíu fóru tveir menn og þrjár konur í fjóra daga.",
                verbalize("is", U"kl. 14.30 fóru 2 menn og 3 konur í 4 daga."));
  ASSERT_EQUALS(
      U"í tuttugu löndum, frá tveimur árum, til þriggja ára, á fjögurra ára fresti, tuttugu og einn leik",
      verbalize("is", U"í 20 löndum, frá 2 árum, til 3 ára, á 4 ára fresti, 21 leik", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"fjögur hundruð og fimmtíu kílómetra, frá tveimur kílómetrum, sjötíu prósent, þrír komma fimm "
      U"milljarðar",
      verbalize("is", U"450 km, frá 2 km, 70 %, 3,5 milljarðar", only(&Options::numbers)));
  ASSERT_EQUALS(U"Kristján níundi, dóttir Hinriks þriðja, frá tólftu eða þrettándu öld, í öðru sæti, fyrsta deild",
                verbalize("is", U"Kristján IX, dóttir Hinriks 3., frá 12. eða 13. öld, í 2. sæti, 1. deild",
                          only(&Options::numbers)));
  ASSERT_EQUALS(U"Liðið vann tvö-eitt, átján hundruð og tíu til átján hundruð tuttugu og átta, hundrað og fimm",
                verbalize("is", U"Liðið vann 2-1, 1810-1828, 105", only(&Options::numbers)));
  ASSERT_EQUALS(U"hundrað þúsund, tíu þúsund eitt hundrað og áttatíu, í fjórum sinnum hundrað metra hlaupi",
                verbalize("is", U"100.000, 10.180, í 4x100 m hlaupi", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"í byrjun níunda áratugarins, í kringum tíunda áratuginn, milli nítján hundruð og fjörutíu og nítján "
      U"hundruð og fimmtíu, BÍ 'áttatíu og átta",
      verbalize("is", U"í byrjun 1980s, í kringum '90s, milli 1940 og '50, BÍ '88", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"þrjátíu og níu gráður tuttugu og níu mínútur fjörutíu og þrjár sekúndur norður, tólf sinnum þrjú, "
      U"Breiðskífur * nítján hundruð níutíu og fjögur",
      verbalize("is", U"39°29'43N, 12*3, Breiðskífur * 1994", Options{}));
  ASSERT_EQUALS(U"í mínus sextíu kílóa flokki, fjórtán metra hæð",
                verbalize("is", U"í -60kg flokki, 14m hæð", only(&Options::numbers)));
  ASSERT_EQUALS(U"fimm hundruð til fimm þúsund og fimm hundruð kílómetra, sími fimm fimm fimm einn tveir þrír fjórir",
                verbalize("is", U"500-5500 kílómetra, sími 555-1234", only(&Options::numbers)));
  ASSERT_EQUALS(U"með sjö komma þrjátíu og fjögur prósent, með fimm komma fimm prósentum atkvæða",
                verbalize("is", U"með 7,34%, með 5,5% atkvæða", only(&Options::numbers)));
  ASSERT_EQUALS(U"fjórir sex sex sex fjórir, ellefu komma fjórir fjórir fimm",
                verbalize("is", U"46664, 11,445", only(&Options::numbers)));
  ASSERT_EQUALS(U"minna en fjórðungur inn, um fjórðung af", verbalize("is", U"minna en ¼ inn, um 1/4 af", Options{}));
  ASSERT_EQUALS(U"Gore and Associates, The Adventures of Pete and Pete, Hugo og Luigi",
                verbalize("is", U"Gore & Associates, The Adventures of Pete & Pete, Hugo & Luigi", Options{}));
  ASSERT_EQUALS(U"heim þriðja til fjórða, úr fyrsta til sjöunda bekk, þann sautjánda til átjánda",
                verbalize("is", U"heim 3.-4., úr 1.-7. bekk, þann 17.–18.", Options{}));
  ASSERT_EQUALS(U"er fimm komma sex metrar að hæð, verður tveir sentímetrar á lengd",
                verbalize("is", U"er 5,6 m að hæð, verður 2 sm á lengd", Options{}));
  ASSERT_EQUALS(U"(enska gothic metal), eftir Laurence, e. Confessions",
                verbalize("is", U"(e. gothic metal), eftir Laurence, e. Confessions", Options{}));
  ASSERT_EQUALS(U"til dæmis og svo framvegis um það bil, meðal annars, það er, númer 5",
                verbalize("is", U"t.d. o.s.frv. u.þ.b., m.a., þ.e., nr. 5", only(&Options::terms)));
  ASSERT_EQUALS(U"kostaði fjórar milljónir evra, þrjá milljarða dollara, hljóp fjóra metra",
                verbalize("is", U"kostaði 4 €m, $3bn, hljóp 4 m", Options{}));
  ASSERT_EQUALS(U"á árunum nítján hundruð níutíu og eitt til tvö þúsund og sjö",
                verbalize("is", U"á árunum 1991 2007", Options{}));
  ASSERT_EQUALS(U"Guðrún (gift Jóni), Anna Jónsdóttir, gift Jóni, Jón Jónsson, giftur Önnu",
                verbalize("is", U"Guðrún (g. Jóni), Anna Jónsdóttir, g. Jóni, Jón Jónsson, g. Önnu", Options{}));
  ASSERT_EQUALS(U"á www punktur mbl punktur is", verbalize("is", U"á www.mbl.is", Options{}));
  ASSERT_EQUALS(
      U"kostar fjórar til sex milljónir evra, fjórar til sex krónur, gekk fjóra til tuttugu og fimm kílómetra",
      verbalize("is", U"kostar 4–6 €m, 4-6 kr., gekk 4-25 km", Options{}));
  ASSERT_EQUALS(U"eru fjórir til sex kílómetrar, árið sautján hundruð og sextíu og fjörutíu og tvö prósent",
                verbalize("is", U"eru 4 til 6 km, árið 1760 og 42%", Options{}));
  ASSERT_EQUALS(U"níu komma sex milljónir evra til tíu komma sex milljónir evra, fimm dollara til tíu dollara",
                verbalize("is", U"€9.6m - €10.6m, $5-$10", Options{}));
  ASSERT_EQUALS(U"Hitinn var mínus ein gráða frost, þolir niður að mínus sextán til mínus fjórum gráðum",
                verbalize("is", U"Hitinn var -1°C frost, þolir niður að -16 til -4°C", Options{}));
  ASSERT_EQUALS(U"ein gráða", verbalize("is", U"1 °C", Options{}));
  ASSERT_EQUALS(U"þrisvar sinnum tíu í tuttugasta veldi, fimm sinnum tíu í mínus þriðja veldi",
                verbalize("is", U"3 · 10^20, 5×10⁻³", Options{}));
  ASSERT_EQUALS(U"kostaði tvær komma fimm milljónir króna, einn millimetra",
                verbalize("is", U"kostaði 2,5 milljón krónur, 1 mm", Options{}));
  ASSERT_EQUALS(U"sjö og hálfur til fjórtán og hálfur", verbalize("is", U"7½ -14½", Options{}));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_is_review_test) {
  ASSERT_EQUALS(U"núll deilt með tvö og núll komma núll núll núll", verbalize("is", U"0/2 og 0,000"));
  ASSERT_EQUALS(U"fimm hundruð til eitt þúsund kílómetra", verbalize("is", U"500-1000 km"));
  ASSERT_EQUALS(U"Washington DC", verbalize("is", U"Washington DC"));
  ASSERT_EQUALS(U"Kafli tvö.", verbalize("is", U"Kafli 2."));
  ASSERT_EQUALS(U"Sæti tvö.", verbalize("is", U"Sæti 2."));
  ASSERT_EQUALS(U"fimm hundruð grömm sykur", verbalize("is", U"500 gr. sykur"));
  ASSERT_EQUALS(U"Þetta var í tvö þúsundasta sinn.", verbalize("is", U"Þetta var í 2000. sinn."));
  return true;
}

REGISTER_TEST(numbers_is_billjon_test) {
  ASSERT_EQUALS(U"ein billjón, tvær billjónir", verbalize("is", U"1000000000000, 2000000000000"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: tuttugasta og þriðja september, tveir þriðju.", verbalize("is", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node tuttugu punktur ellefu, útgáfa tvö punktur fjögur, v tvö punktur fjögur punktur eitt.",
                verbalize("is", U"Node 20.11, útgáfa 2.4, v2.4.1."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_is_code_test) {
  ASSERT_EQUALS(U"CS, tvö þúsund tuttugu og sex, núll átta einn þrír", verbalize("is", U"CS-2026-0813"));
  ASSERT_EQUALS(U"tvö þúsund tuttugu og sex, hundrað og átján, fjögur þúsund fjögur hundruð og níu",
                verbalize("is", U"2026-118-4409"));
  ASSERT_EQUALS(U"númer tvö þúsund tuttugu og sex, sjötíu og sjö", verbalize("is", U"nr. 2026-77"));
  ASSERT_EQUALS(U"tíu til fimmtán", verbalize("is", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_is_duration_test) {
  ASSERT_EQUALS(U"Símtalið stóð í eina mínútu fjörutíu og tvær sekúndur.", verbalize("is", U"Símtalið stóð í 1:42."));
  ASSERT_EQUALS(U"klukkan eitt fjörutíu og tvö", verbalize("is", U"kl. 1:42"));
  return true;
}

// A comparison after a word reads as an adverb
REGISTER_TEST(numbers_is_reverb_pass_test) {
  ASSERT_EQUALS(U"Tilboðið gildir um pantanir meira en tíu þúsund krónur ef x stærra en fimm.",
                verbalize("is", U"Tilboðið gildir um pantanir > 10.000 kr. ef x > 5."));
  return true;
}

} // namespace verbalis::test
