#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_sk_test) {
  // A number agrees with a noun the table lists
  ASSERT_EQUALS(U"Prečítal dve knihy. Mám jedného syna. Má jednu sestru.",
                verbalize("sk", U"Prečítal 2 knihy. Mám 1 syna. Má 1 sestru."));
  ASSERT_EQUALS(
      U"Narodil sa v roku tisíc deväťsto osemdesiatdeväť, sedemnásteho novembra o ôsmej hodine tridsať minút.",
      verbalize("sk", U"Narodil sa v roku 1989, 17. novembra o 8.30 h.", only(&Options::numbers)));
  ASSERT_EQUALS(U"V dvanástej minúte, v štyridsiatom ôsmom kole, z jedenásteho storočia a v deväťdesiatych rokoch.",
                verbalize("sk", U"V 12. minúte, v 48. kole, z 11. storočia a v 90. rokoch.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Stojí dvesto štyridsaťdeväť eur päťdesiat centov, dve eurá, jedno euro, dvadsaťjeden eur, dve celé päť "
      U"percenta a tri miliardy eur.",
      verbalize("sk", U"Stojí 249,50 €, 2 €, 1 €, 21 €, 2,5 % a 3 mld. €.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"do dvetisíc eur, s dvadsiatimi piatimi bodmi, pred piatimi rokmi, v pätnástich krajinách, na päť rokov, "
      U"medzi trinástimi a deviatimi stupňami Celzia",
      verbalize("sk", U"do 2000 eur, s 25 bodmi, pred 5 rokmi, v 15 krajinách, na 5 rokov, medzi 13 a 9 °C",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"od desiateho do dvanásteho mája dvetisíc dvadsaťštyri, dvadsiateho ôsmeho októbra dvetisíc "
      U"dvadsaťštyri, k prvému januáru",
      verbalize("sk", U"od 10. do 12. mája 2024, 28. 10. 2024, k 1. 1.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Karol Štvrtý, druhá svetová vojna, desať až pätnásť kilometrov, prehrali dva päť",
                verbalize("sk", U"Karol IV., II. svetová vojna, 10-15 km, prehrali 2:5", only(&Options::numbers)));
  ASSERT_EQUALS(U"päťročný, trikrát, raz, dve tretiny, jedna hodina, dvadsaťjeden rokov, tritisíc päťsto ľudí",
                verbalize("sk", U"5-ročný, 3x, 1x, 2/3, 1 hodina, 21 rokov, 3500 ľudí", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"videl jedného hráča, dvaja hráči, traja ľudia, zomrelo dvoch ľudí, dve ženy, dve autá",
      verbalize("sk", U"videl 1 hráča, 2 hráči, 3 ľudia, zomrelo 2 ľudí, 2 ženy, 2 autá", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"od ôsmej do šestnástej hodiny, pred siedmou hodinou, o dvadsiatej prvej tridsať, je štrnásť "
      U"tridsať, za dve hodiny",
      verbalize("sk", U"od 8.00 do 16.00 h, pred 7:00, o 21.30, je 14.30, za 2 h", only(&Options::numbers)));
  ASSERT_EQUALS(U"napríklad auto, takzvaný vodík, v roku 2020, číslo 5 a tak ďalej, spoločnosť s ručením obmedzeným.",
                verbalize("sk", U"napr. auto, tzv. vodík, v r. 2020, č. 5 atď., s. r. o.", only(&Options::terms)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_sk_review_test) {
  ASSERT_EQUALS(U"V roku dvetisíc dvadsaťštyri. USA oznámili sankcie.",
                verbalize("sk", U"V roku 2024. USA oznámili sankcie."));
  ASSERT_EQUALS(U"pod štyridsaťpäťstupňovým uhlom", verbalize("sk", U"pod 45° uhlom"));
  ASSERT_EQUALS(U"Prišiel do Bratislavy. prvá kniha vyšla.",
                verbalize("sk", U"Prišiel do Bratislavy. 1. kniha vyšla."));
  ASSERT_EQUALS(U"o nultej hodine", verbalize("sk", U"o 0:00"));
  ASSERT_EQUALS(U"dvanásť hodín tridsaťsedem minút dvadsaťšesť sekúnd stredoeurópskeho času",
                verbalize("sk", U"12.37.26 SEČ"));
  ASSERT_EQUALS(U"paragraf päť odsek jeden písmeno a)", verbalize("sk", U"§ 5 ods. 1 písm. a)"));
  return true;
}

// One letter after model names the model: Tesla Model X; but kapitola V is a number
REGISTER_TEST(numbers_sk_roman_letters_test) {
  ASSERT_EQUALS(U"Tesla Model X, kapitola päť", verbalize("sk", U"Tesla Model X, kapitola V"));
  return true;
}

REGISTER_TEST(numbers_sk_trillion_test) {
  ASSERT_EQUALS(U"jeden bilión, dva bilióny, päť biliónov",
                verbalize("sk", U"1000000000000, 2000000000000, 5000000000000"));
  return true;
}

REGISTER_TEST(numbers_sk_animate_plural_test) {
  ASSERT_EQUALS(U"dvaja chlapci a traja brankári", verbalize("sk", U"2 chlapci a 3 brankári"));
  return true;
}

// A range of clock times is no model's code, and after "od" ends with "do"
REGISTER_TEST(numbers_sk_time_range_test) {
  ASSERT_EQUALS(U"Otvorené osem hodín až šestnásť tridsať, od siedmej do desiatej hodiny.",
                verbalize("sk", U"Otvorené 8:00-16:30, od 7:00-10:00."));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: dvadsiateho tretieho septembra, dve tretiny.", verbalize("sk", U"A: 23/09, 2/3."));
  // A range of two slashed dates reads both
  ASSERT_EQUALS(U"prvého júla až tridsiateho septembra", verbalize("sk", U"01/07 - 30/09"));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node dvadsať bodka jedenásť, verzia dva bodka štyri, v dva bodka štyri bodka jeden.",
                verbalize("sk", U"Node 20.11, verzia 2.4, v2.4.1."));

  // 677 900 123: a country's own phone number reads as one without a word before it; Code 302 118
  ASSERT_EQUALS(U"Moje číslo je deväťsto päť sto dvadsaťtri štyristo päťdesiatšesť.",
                verbalize("sk", U"Moje číslo je 905 123 456."));

  // 677 900 123 before a currency or a unit is an amount, not a phone number
  ASSERT_EQUALS(U"Stálo to deväťsto päť miliónov sto dvadsaťtri tisíc štyristo päťdesiatšesť eur.",
                verbalize("sk", U"Stálo to 905 123 456 €."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_sk_code_test) {
  ASSERT_EQUALS(U"Platba s číslom tritisíc tristo deväťdesiatjeden, osemtisíc osemsto dvadsať.",
                verbalize("sk", U"Platba s číslom 3391-8820."));
  ASSERT_EQUALS(U"CS, dvetisíc dvadsaťšesť, nula osem jeden tri", verbalize("sk", U"CS-2026-0813"));
  ASSERT_EQUALS(U"dvetisíc dvadsaťšesť, sto osemnásť, štyritisíc štyristo deväť", verbalize("sk", U"2026-118-4409"));
  ASSERT_EQUALS(U"číslo dvetisíc dvadsaťšesť, sedemdesiatsedem", verbalize("sk", U"č. 2026-77"));
  ASSERT_EQUALS(U"desať až pätnásť", verbalize("sk", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_sk_duration_test) {
  ASSERT_EQUALS(U"o jednej štyridsaťdva", verbalize("sk", U"o 1:42"));
  return true;
}

// A duration after a verb of duration is in the accusative
REGISTER_TEST(numbers_sk_duration_case_test) {
  ASSERT_EQUALS(U"Hovor trval jednu minútu štyridsaťdva sekúnd.", verbalize("sk", U"Hovor trval 1:42."));
  return true;
}

// A hashtag, a code after a case of číslo, and a duration before minútach
REGISTER_TEST(numbers_sk_reverb_pass_test) {
  ASSERT_EQUALS(
      U"Pod heslom hashtag pomoc platba s číslom tritisíc tristo deväťdesiatjeden, osemtisíc osemsto dvadsať.",
      verbalize("sk", U"Pod heslom #pomoc platba s číslom 3391-8820."));
  ASSERT_EQUALS(U"Po štyridsiatich ôsmich minútach dvanástich sekundách hry padol gól.",
                verbalize("sk", U"Po 48:12 minútach hry padol gól."));
  return true;
}

} // namespace verbalis::test
