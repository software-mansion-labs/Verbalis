#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_cs_test) {
  // A number agrees with a noun the table lists
  ASSERT_EQUALS(U"Mám dvě sestry a jednoho syna. Má jednu sestru.",
                verbalize("cs", U"Mám 2 sestry a 1 syna. Má 1 sestru."));
  ASSERT_EQUALS(U"Narodil se v roce devatenáct set osmdesát pět, prvního ledna ve čtrnáct třicet.",
                verbalize("cs", U"Narodil se v roce 1985, 1. ledna ve 14:30.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ve třinácté minutě, ve čtyřicátém osmém kole, z jedenáctého století a v devadesátých letech.",
                verbalize("cs", U"Ve 13. minutě, ve 48. kole, z 11. století a v 90. letech.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Stojí dvě stě čtyřicet devět korun padesát haléřů, dvě koruny, jedno euro, dvě celé pět procenta a "
      U"tři miliardy korun.",
      verbalize("cs", U"Stojí 249,50 Kč, 2 Kč, 1 €, 2,5 % a 3 mld. Kč.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"do dvou tisíc korun, s dvaceti pěti body, před pěti lety, v patnácti zemích, v pět hodin, mezi třinácti a "
      U"devíti stupni Celsia",
      verbalize("cs", U"do 2000 korun, s 25 body, před 5 lety, v 15 zemích, v 5 hodin, mezi 13 a 9 °C",
                only(&Options::numbers)));
  ASSERT_EQUALS(
      U"od desátého do dvanáctého května dva tisíce dvacet čtyři, dvacátého osmého října dva tisíce dvacet čtyři",
      verbalize("cs", U"od 10. do 12. května 2024, 28. 10. 2024", only(&Options::numbers)));
  ASSERT_EQUALS(U"Karel Čtvrtý, druhá světová válka, deset až patnáct kilometrů, prohráli dva pět",
                verbalize("cs", U"Karel IV., II. světová válka, 10-15 km, prohráli 2:5", only(&Options::numbers)));
  ASSERT_EQUALS(U"pětiletý, třikrát, dvě třetiny, jedna hodina, dvě eura, dvacet jedna let",
                verbalize("cs", U"5letý, 3x, 2/3, 1 hodina, 2 eura, 21 let", only(&Options::numbers)));
  ASSERT_EQUALS(U"jedna celá pět krát rychlejší", verbalize("cs", U"1.5x rychlejší"));
  ASSERT_EQUALS(U"viděl jednoho hráče, měl jednu asistenci, v jedné obci, dvě kopie a jedna bitevní loď, dvě střely",
                verbalize("cs", U"viděl 1 hráče, měl 1 asistenci, v 1 obci, 2 kopie a 1 bitevní loď, 2 střely",
                          only(&Options::numbers)));
  ASSERT_EQUALS(U"To představovalo jednu třetinu, z jedné třetiny, je jedna třetina.",
                verbalize("cs", U"To představovalo 1/3, z 1/3, je 1/3.", only(&Options::numbers)));
  ASSERT_EQUALS(U"například auto, takzvaný vodík, v roce 2020, číslo 5 a tak dále.",
                verbalize("cs", U"např. auto, tzv. vodík, v r. 2020, č. 5 atd.", only(&Options::terms)));
  ASSERT_EQUALS(
      U"dvanáct tisíc korun, sto čtyři tisíce dolarů, sto dvacet šest tisíc devět set dvacet čtyři dolarů "
      U"čtyřicet devět centů, patnáct celých pět miliardy dolarů, šedesát milionů liber",
      verbalize("cs", U"12'000 Kč, $104,000, $126,924.49, $15.5bn, £60 milionů", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"tlak deset na minus osmou, matku (zemřela ve věku šedesáti sedmi let) a otce (zemřel ve věku "
      U"sedmdesáti dvou let)",
      verbalize("cs", U"tlak 10 −8, matku (†67) a otce (†72)", only(&Options::numbers)));
  ASSERT_EQUALS(U"Strana šedesát šest, doktor Heppenheim, začátkem roku, pět procent ročně, pistole vzor padesát dva",
                verbalize("cs", U"Str. 66, dr. Heppenheim, zač. roku, 5 % p.a., pistole vz. 52"));
  ASSERT_EQUALS(U"sto amerických dolarů, třicet tisíc zlatých",
                verbalize("cs", U"100 USD, 30'000 zl.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"osm a půl a pět a půl roku, o jednu a půl koruny, od minus dvou a půl stupně Celsia, o půl libry, "
      U"jedna celá pět procenta",
      verbalize("cs", U"8,5 a 5,5 roku, o 1,5 koruny, od -2,5 °C, o £0,5, 1,5 procenta"));
  ASSERT_EQUALS(
      U"strany čtyři až pět, Strany padesát pět až padesát šest, strana sedm, tři sta metrů nad mořem, "
      U"sedm set šedesát torrů, pět sekund, (dvacet sekund)",
      verbalize("cs", U"s. 4-5, S.55-56, s. 7, 300 m n. m., 760 Torr, 5s, (20s)"));
  ASSERT_EQUALS(U"jeden milion liber, jeden milion tři sta třicet dva tisíce korun, tisíc korun",
                verbalize("cs", U"£1 000 000, 1 332 000 korun, 1000 korun", only(&Options::numbers)));
  ASSERT_EQUALS(U"Česká námořní expedice", verbalize("cs", U"Èeská námoøní expedice"));
  ASSERT_EQUALS(U"v ostravské části", verbalize("cs", U"v ostravské èásti"));
  ASSERT_EQUALS(U"Niccolò, hrad Alèdua, Hyères", verbalize("cs", U"Niccolò, hrad Alèdua, Hyères"));
  ASSERT_EQUALS(U"Bjørn Dæhlie a Søren Kierkegaard, Ørsted",
                verbalize("cs", U"Bjørn Dæhlie a Søren Kierkegaard, Ørsted"));
  ASSERT_EQUALS(U"velké čtyřce", verbalize("cs", U"velké ètyøce"));
  ASSERT_EQUALS(U"stíhačky Spojeným státům, společný hrob",
                verbalize("cs", U"stíhaèky Spojeným státùm, spoleèný hrob"));
  ASSERT_EQUALS(
      U"koncem patnáctého století, (deváté místo), ze dne sedmého září tisíc devět set padesát jedna, třicet sekund "
      U"před koncem, čtyři sta kilogramů na kilometr čtvereční, šedesát pět miliard amerických dolarů, kurz USD, v "
      U"devatenáctém století.",
      verbalize("cs",
                U"koncem 15.století, (9.místo), ze dne 7.9.1951, 30s před koncem, 400 kg/km², 65 miliard USD, "
                U"kurz USD, v 19. stol."));
  ASSERT_EQUALS(U"na www tečka osel tečka cz lomítko devět tisíc devět set dvacet jedna pomlčka stan tečka html a",
                verbalize("cs", U"na www.osel.cz/9921-stan.html a"));
  ASSERT_EQUALS(
      U"pod minus deseti stupni Celsia, pod sto padesát dolarů, místy až minus osm stupňů Celsia, v rozmezí sedmi až "
      U"tří stupňů Celsia, kolem plus jednoho až minus tří stupňů Celsia, od minus dvou a půl stupně Celsia na "
      U"Karlovarsku po dva a půl stupně Celsia, až po dvacet až třicet stupňů Celsia, po třiceti kusech, při sto "
      U"osmdesáti stupních Celsia",
      verbalize("cs",
                U"pod -10 °C, pod 150 dolarů, místy až –8°C, v rozmezí 7 až 3°C, kolem +1 až -3 °C, od -2,5 °C "
                U"na Karlovarsku po 2,5 °C, až po 20-30 °C, po 30 kusech, při 180 °C"));
  ASSERT_EQUALS(
      U"takzvaní bankéři, v takzvaném prime-timu, o takzvanou exspektanci, v roce tisíc tři sta čtyřicet "
      U"šest, v roce patnáct set třicet pět",
      verbalize("cs", U"tzv. bankéři, v tzv. prime-timu, o tzv. exspektanci, v roce 1346, v roce 1535"));
  ASSERT_EQUALS(
      U"Karmelitská dvacet osm lomeno sedm, MAS čtyřicet devět lomeno padesát šest, dráze nula šest lomítko "
      U"dvacet čtyři, zákona dvacet jedna lomeno devatenáct set sedmdesát jedna, silnice tři lomeno třicet "
      U"pět tisíc sto devatenáct",
      verbalize("cs", U"Karmelitská 28/7, MAS 49/56, dráze 06/24, zákona 21/1971, silnice III/35119"));
  ASSERT_EQUALS(U"přes dvanáct tisíc hvězd, sto třicet pět tisíc repozitářů, deset dolarů krát patnáct milionů, box",
                verbalize("cs", U"přes 12,'000 hvězd, 135'000 repozitářů, 10 dolarů x 15 milionů, box"));
  ASSERT_EQUALS(U"Alexandr První, za cara Alexandra Prvního, Josef Druhý, s carevnou Kateřinou Druhou.",
                verbalize("cs", U"Alexandr I., za cara Alexandra I., Josef II., s carevnou Kateřinou II."));
  ASSERT_EQUALS(U"První Úvod\nDruhý Metody\nV. Novák", verbalize("cs", U"I. Úvod\nII. Metody\nV. Novák"));
  ASSERT_EQUALS(U"podílely se zhruba jednou třetinou, dva a půl šálku",
                verbalize("cs", U"podílely se zhruba 1/3, 2 1/2 šálku"));
  ASSERT_EQUALS(U"ODS a TOP devět, návrh TOP devět", verbalize("cs", U"ODS a TOP09, návrh TOP 09"));
  ASSERT_EQUALS(
      U"autor dvaceti čtyř bodů, odpovídá třiceti stupňům, se schodkem dvou set osmdesáti miliard korun, "
      U"ve třiceti z padesáti států, na sedm set z celkových",
      verbalize("cs",
                U"autor 24 bodů, odpovídá 30°, se schodkem 280 miliard korun, ve 30 z 50 států, "
                U"na 700 z celkových"));
  ASSERT_EQUALS(
      U"v prvním desetiletí dvacátého prvního století. Moravy a Slezska. první vydání, asi dva a půl "
      U"kilometru, takzvaným apexlokátorem",
      verbalize("cs",
                U"v prvním desetiletí 21. století. Moravy a Slezska. 1. vyd., asi 2,5 km, "
                U"tzv. apexlokátorem"));
  ASSERT_EQUALS(U"v předchozí velké ceně Británie, Velká cena Itálie, Google aj ou, varieta alba",
                verbalize("cs", U"v předchozí VC Británie, VC Itálie, Google I/O, var. alba"));
  ASSERT_EQUALS(U"lepší než deset na minus druhou torru, prodalo čtyřicet milionů nahrávek",
                verbalize("cs", U"lepší než 10 −2 Torr, prodalo 40 milion nahrávek"));
  ASSERT_EQUALS(U"z dvanácti celých patnácti miliardy dolarů na jedenáct celých osmnáct miliardy dolarů",
                verbalize("cs", U"z 12,15$ miliard na 11,18$ miliard"));
  ASSERT_EQUALS(U"turnaj vyhrál se šest ze sedmi, vyhlášky D jedna lomeno dva",
                verbalize("cs", U"turnaj vyhrál se 6/7, vyhlášky D 1/2"));
  ASSERT_EQUALS(U"číslo čtyřicet pět tisíc osmdesát pět lomeno čtyři pomlčka jedna jedna nula devět",
                verbalize("cs", U"číslo 45085/4-1109"));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_cs_review_test) {
  ASSERT_EQUALS(U"V roce dva tisíce dvacet čtyři. USA oznámily sankce.",
                verbalize("cs", U"V roce 2024. USA oznámily sankce."));
  ASSERT_EQUALS(U"sedm a půl hodiny, jedna strana, dvě strany.", verbalize("cs", U"7 1/2 hodiny, 1 s., 2 s."));
  ASSERT_EQUALS(U"tisíc devět set s", verbalize("cs", U"1900s"));
  ASSERT_EQUALS(U"v prvním až třetím ročníku", verbalize("cs", U"v 1.–3. ročníku"));
  return true;
}

REGISTER_TEST(numbers_cs_trillion_test) {
  ASSERT_EQUALS(U"jeden bilion, dva biliony, pět bilionů",
                verbalize("cs", U"1000000000000, 2000000000000, 5000000000000"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: dvacátého třetího září, dvě třetiny.", verbalize("cs", U"A: 23/09, 2/3."));
  // A range of two slashed dates reads both
  ASSERT_EQUALS(U"třináctého května až sedmnáctého května, prvního července až třicátého září",
                verbalize("cs", U"13/05-17/05, 01/07 - 30/09"));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node dvacet tečka jedenáct, verze dva tečka čtyři, v dva tečka čtyři tečka jedna.",
                verbalize("cs", U"Node 20.11, verze 2.4, v2.4.1."));

  // 677 900 123: a country's own phone number reads as one without a word before it; Code 302 118
  ASSERT_EQUALS(
      U"Moje číslo je sedm set sedmdesát sedm sto dvacet tři čtyři sta padesát šest, ale tři sta čtyřicet pět milionů "
      U"šest set sedmdesát osm tisíc devět set jedna je počet.",
      verbalize("cs", U"Moje číslo je 777 123 456, ale 345 678 901 je počet."));

  // 677 900 123 before a currency or a unit is an amount, not a phone number
  ASSERT_EQUALS(U"Stálo to sedm set sedmdesát sedm milionů sto dvacet tři tisíce čtyři sta padesát šest korun.",
                verbalize("cs", U"Stálo to 777 123 456 Kč."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_cs_code_test) {
  ASSERT_EQUALS(U"Platba s číslem tři tisíce tři sta devadesát jedna, osm tisíc osm set dvacet.",
                verbalize("cs", U"Platba s číslem 3391-8820."));
  ASSERT_EQUALS(U"CS, dva tisíce dvacet šest, nula osm jedna tři", verbalize("cs", U"CS-2026-0813"));
  ASSERT_EQUALS(U"dva tisíce dvacet šest, sto osmnáct, čtyři tisíce čtyři sta devět",
                verbalize("cs", U"2026-118-4409"));
  ASSERT_EQUALS(U"číslo dva tisíce dvacet šest, sedmdesát sedm", verbalize("cs", U"č. 2026-77"));
  ASSERT_EQUALS(U"deset až patnáct", verbalize("cs", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_cs_duration_test) {
  ASSERT_EQUALS(U"Nahrávka má čtyřicet osm minut dvanáct sekund.", verbalize("cs", U"Nahrávka má 48:12 minut."));
  ASSERT_EQUALS(U"v jednu čtyřicet dva", verbalize("cs", U"v 1:42"));
  return true;
}

// A duration after a verb of duration is in the accusative
REGISTER_TEST(numbers_cs_duration_case_test) {
  ASSERT_EQUALS(U"Hovor trval jednu minutu čtyřicet dva sekund.", verbalize("cs", U"Hovor trval 1:42."));
  ASSERT_EQUALS(U"Hovor trval pět minut jednu sekundu.", verbalize("cs", U"Hovor trval 5:01."));
  return true;
}

// A hashtag, a code after a case of číslo, and a duration before minutách
REGISTER_TEST(numbers_cs_reverb_pass_test) {
  ASSERT_EQUALS(
      U"Pod heslem hashtag pomoc platba s číslem tři tisíce tři sta devadesát jedna, osm tisíc osm set dvacet.",
      verbalize("cs", U"Pod heslem #pomoc platba s číslem 3391-8820."));
  ASSERT_EQUALS(U"Po čtyřiceti osmi minutách dvanácti sekundách hry padl gól.",
                verbalize("cs", U"Po 48:12 minutách hry padl gól."));
  return true;
}

} // namespace verbalis::test
