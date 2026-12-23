#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_fi_test) {
  ASSERT_EQUALS(
      U"Vuonna tuhatyhdeksänsataaseitsemäntoista Suomi itsenäistyi kuudes joulukuuta "
      U"tuhatyhdeksänsataaseitsemäntoista.",
      verbalize("fi", U"Vuonna 1917 Suomi itsenäistyi 6.12.1917.", only(&Options::numbers)));
  // A number agrees with the noun it counts, which takes the partitive after one above 1
  ASSERT_EQUALS(
      U"kolmessa talossa, yhdessä talossa, viisi prosenttia, yksi prosentti ja noin seitsemällesadalle "
      U"oppilaalle",
      verbalize("fi", U"3 talossa, 1 talossa, 5 prosenttia, 1 % ja noin 700 oppilaalle", only(&Options::numbers)));
  ASSERT_EQUALS(U"viidestä prosentista kolmeen prosenttiin viidessäkymmenessäneljässä eri maassa",
                verbalize("fi", U"5 prosentista 3 prosenttiin 54 eri maassa", only(&Options::numbers)));
  // A case ending written after a colon
  ASSERT_EQUALS(
      U"kahdenkymmenenyhden pilkku neljän prosentin kasvulla, kolmessa, viiteen, yli neljääkymmentä, "
      U"kahdentuhannenkahdenkymmenenkahden, sadalla ja viisi prosenttiyksikköä",
      verbalize("fi", U"21,4 %:n kasvulla, 3:ssa, 5:een, yli 40:ää, 2022:n, 100:lla ja 5 %-yksikköä",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"viisi euroa viisikymmentä senttiä, kaksi pilkku viisi miljoonaa euroa ja yhdeksänkymmentäyhdeksän "
      U"senttiä",
      verbalize("fi", U"5,50 €, 2,5 milj. € ja 0,99 €", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Kello kahdeksan kolmekymmentä alkaa ja kello kahteenkymmeneenkolmeen saakka, aika yksi minuutti "
      U"viisikymmentäyksi pilkku seitsemänkymmentäkuusi sekuntia.",
      verbalize("fi", U"Klo 8.30 alkaa ja kello 23.00:een saakka, aika 1.51,76.", Options{}));
  // Ranges from and to (normalization writes their dashes as hyphens); scores, which drop or tie, or come with words
  // of sport
  ASSERT_EQUALS(
      U"viidestä kymmeneen prosenttia, viidestä kymmeneen kilometriä, kello yhdeksästä kahteenkymmeneen, "
      U"vuosina kaksituhattaviisitoista kaksituhattakuusitoista",
      verbalize("fi", U"5-10 prosenttia, 5-10 km, kello 9-20, vuosina 2015-2016", only(&Options::numbers)));
  ASSERT_EQUALS(U"Voitti ottelun kolme-yksi ja tasoitti yhteen-yhteen, äänin seitsemän-neljä.",
                verbalize("fi", U"Voitti ottelun 3-1 ja tasoitti 1-1:een, äänin 7-4.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Kustaa kolmas, Kustaa kolmannen aikana, toisen maailmansodan jälkeen",
                verbalize("fi", U"Kustaa III, Kustaa III:n aikana, II maailmansodan jälkeen", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"tuhatyhdeksänsataayhdeksänkymmentäluvulla, yhdeksänkymmentäluvulla, viisivuotias, kolmetoista "
      U"yhdeksäntoistavuotiaat",
      verbalize("fi", U"1990-luvulla, 90-luvulla, 5-vuotias, 13-19-vuotiaat", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"kolmannelle sijalle, kahdeskymmenesneljäs, viidenneksikymmenenneksi, "
      U"kahdennellakymmenennelläensimmäisellä vuosisadalla",
      verbalize("fi", U"3. sijalle, 24:s, 50:nneksi, 21. vuosisadalla", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"kaksi kolmasosaa, puoli, kolme ja puoli, kahdeksankymmentä kilometriä tunnissa, miinus viisi "
      U"astetta ja yksi kilometri",
      verbalize("fi", U"2/3, 1/2, 3 1/2, 80 km/h, -5 astetta ja 1 km", only(&Options::numbers)));
  ASSERT_EQUALS(U"kahden kolmasosan enemmistöllä, kaksi kolmasosaa saaren väestöstä",
                verbalize("fi", U"2/3 enemmistöllä, 2/3 saaren väestöstä", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Esimerkiksi noin 50 henkeä, muun muassa Helsinki, syntynyt 1950, katso sivu 45, 5 mm. ja niin "
      U"edelleen.",
      verbalize("fi", U"Esim. n. 50 henkeä, mm. Helsinki, s. 1950, ks. s. 45, 5 mm. jne.", only(&Options::terms)));
  ASSERT_EQUALS(U"viisi tonnia hehtaarilta vuodessa", verbalize("fi", U"5 tn/ha/v"));
  ASSERT_EQUALS(U"neljä astetta läntistä pituutta, viisikymmentäkaksi astetta pohjoista leveyttä",
                verbalize("fi", U"4°W, 52° N"));
  ASSERT_EQUALS(
      U"seitsemänkymmentä astetta neljäkymmentäyhdeksän minuuttia eteläistä leveyttä, kaksikymmentäneljä "
      U"astetta viisikymmentäseitsemän pilkku kolme minuuttia",
      verbalize("fi", U"70°49′S, 24°57,3'"));
  ASSERT_EQUALS(U"kaksisataakolmekymmentäkahdeksan uraania ja neljätoista hiiltä",
                verbalize("fi", U"238 U:a ja 14 C:tä"));
  ASSERT_EQUALS(U"rauta(kolme)oksidi, Legio kymmenen", verbalize("fi", U"rauta(III)oksidi, Legio X"));
  ASSERT_EQUALS(U"oli miinus kolmekymmentäyksi astetta, kahdestakymmenestä kolmeenkymmeneenyhteen astetta",
                verbalize("fi", U"oli - 31 astetta, 20 - 31 astetta"));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_fi_review_test) {
  ASSERT_EQUALS(U"Bussi ajaa neljätoista kolmekymmentä", verbalize("fi", U"Bussi ajaa 14:30"));
  ASSERT_EQUALS(
      U"kolmastoista heinäkuuta tuhatyhdeksänsataakolmekymmentäviisi – toinen toukokuuta kaksituhattayhdeksän",
      verbalize("fi", U"13. heinäkuuta 1935 – 2. toukokuuta 2009"));
  ASSERT_EQUALS(U"viidestä kymmeneen prosenttiyksikköä", verbalize("fi", U"5-10 %-yksikköä"));
  return true;
}

// Malcolm X is the activist's letter; Malcolm II a king
REGISTER_TEST(numbers_fi_roman_letters_test) {
  ASSERT_EQUALS(U"Malcolm X ja Malcolm toinen", verbalize("fi", U"Malcolm X ja Malcolm II"));
  return true;
}

// Five digits as the whole text are a count; before a town, a postal code
REGISTER_TEST(numbers_fi_five_digits_test) {
  ASSERT_EQUALS(U"kuusitoistatuhattakuusisataayhdeksänkymmentäviisi", verbalize("fi", U"16695"));
  ASSERT_EQUALS(U"kolme kolme yksi nolla nolla Tampere", verbalize("fi", U"33100 Tampere"));
  return true;
}

// A range of percentages keeps a dash
REGISTER_TEST(numbers_fi_percent_range_test) {
  ASSERT_EQUALS(U"viisikymmentä prosenttia - seitsemänkymmentä prosenttia", verbalize("fi", U"50%-70%"));
  return true;
}

// A range of clock times, both in their cases
REGISTER_TEST(numbers_fi_time_range_test) {
  ASSERT_EQUALS(
      U"Avoinna kahdeksasta kuuteentoista kolmeenkymmeneen, kello kahdeksasta kolmestakymmenestä kolmeentoista.",
      verbalize("fi", U"Avoinna 8:00-16:30, kello 8.30–13."));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: kahdeskymmeneskolmas syyskuuta, kaksi kolmasosaa.", verbalize("fi", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node kaksikymmentä piste yksitoista, versio kaksi piste neljä, v kaksi piste neljä piste yksi.",
                verbalize("fi", U"Node 20.11, versio 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_fi_symbol_test) {
  // ÷ reads as division, with the number after it named so that it needn't decline
  ASSERT_EQUALS(U"neljäkymmentäkahdeksan jaettuna luvulla kuusi", verbalize("fi", U"48 ÷ 6"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_fi_code_test) {
  ASSERT_EQUALS(U"CS, kaksituhattakaksikymmentäkuusi, nolla kahdeksan yksi kolme", verbalize("fi", U"CS-2026-0813"));
  ASSERT_EQUALS(U"kaksituhattakaksikymmentäkuusi, satakahdeksantoista, neljätuhattaneljäsataayhdeksän",
                verbalize("fi", U"2026-118-4409"));
  ASSERT_EQUALS(U"numero kaksituhattakaksikymmentäkuusi seitsemänkymmentäseitsemän", verbalize("fi", U"nro 2026-77"));
  ASSERT_EQUALS(U"kymmenestä viiteentoista", verbalize("fi", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_fi_duration_test) {
  ASSERT_EQUALS(U"kello yksi neljäkymmentäkaksi", verbalize("fi", U"klo 1:42"));
  return true;
}

// A duration after a verb of duration is in the accusative
REGISTER_TEST(numbers_fi_duration_case_test) {
  ASSERT_EQUALS(U"Puhelu kesti yhden minuutin neljäkymmentäkaksi sekuntia.", verbalize("fi", U"Puhelu kesti 1:42."));
  ASSERT_EQUALS(U"Kesto yksi minuutti neljäkymmentäkaksi sekuntia.", verbalize("fi", U"Kesto 1:42."));
  return true;
}

} // namespace verbalis::test
