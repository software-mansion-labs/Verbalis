#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_tr_test) {
  ASSERT_EQUALS(U"iki bin yirmi dört yılında bin beş yüz kişi, yüz bir çocuk ve bir milyon iki yüz bin lira",
                verbalize("tr", U"2024 yılında 1.500 kişi, 101 çocuk ve 1.200.000 TL", only(&Options::numbers)));
  // A suffix after an apostrophe, said after the number by vowel harmony and voicing
  ASSERT_EQUALS(
      U"iki bin yirmi üçte, beşe, ondan, biri, altıda, üçe, kırkı, bin dokuz yüz doksanlarda, ikiye",
      verbalize("tr", U"2023'te, 5'e, 10'dan, 1'i, 6'da, 3'e, 40'ı, 1990'larda, 2'ye", only(&Options::numbers)));
  ASSERT_EQUALS(U"dördü, dörtte, ikinin, dördün, iki bin yirmi üçteki, doksanlı, onluk, beşer, ikişer, altışar",
                verbalize("tr", U"4'ü, 4'te, 2'nin, 4'ün, 2023'teki, 90'lı, 10'luk, 5'er, 2'şer, 6'şar",
                          only(&Options::numbers)));
  // The writer's buffer letter redone for the words: kuruş takes no y
  ASSERT_EQUALS(U"on iki lira elli kuruşa, yüz lirası, beş kilometreye, yüzde kırkı, yüzde üç virgül beşe",
                verbalize("tr", U"12,50 TL'ye, 100 TL'si, 5 km'ye, %40'ı, %3,5'e", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"yirmi birinci, üçüncü, ikinci, dördüncü, altıncısı, on dokuzuncu yüzyıl, İkinci Abdülhamid",
      verbalize("tr", U"21'inci, 3'üncü, 2'nci, 4'üncü, 6'ncısı, 19. yüzyıl, II. Abdülhamid", only(&Options::numbers)));
  ASSERT_EQUALS(U"on beş Temmuz iki bin on altıda saat on dört otuzda, yüzde on yedi virgül otuz bir",
                verbalize("tr", U"15.07.2016'da saat 14.30'da, yüzde 17.31", only(&Options::numbers)));
  ASSERT_EQUALS(U"Dünya Kupası (yirmi bir Kasım ile on sekiz Aralık)",
                verbalize("tr", U"Dünya Kupası (21/11-18/12)", only(&Options::numbers)));
  ASSERT_EQUALS(U"Maç iki-bir bitti, bir-sıfırlık üstünlük",
                verbalize("tr", U"Maç 2-1 bitti, 1-0'lık üstünlük", only(&Options::numbers)));
  ASSERT_EQUALS(U"on ile on beş kişi, üçte iki, üç buçuk",
                verbalize("tr", U"10-15 kişi, 2/3, 3 1/2", only(&Options::numbers)));
  ASSERT_EQUALS(U"ve benzeri, vesaire, örneğin Doktor Ayşe, bakınız numara 5",
                verbalize("tr", U"vb., vs., örn. Dr. Ayşe, bkz. No. 5", only(&Options::terms)));
  // Readings only the blind dev readers check (no corpus sentence has them)
  ASSERT_EQUALS(U"sayfa yüz elli sekiz. Etiyopya, yüzde dört. Program, nüfusu altı bin altı yüz otuz birdir",
                verbalize("tr", U"p. 158. Etiyopya, yüzde 4. Program, nüfusu 6,631'dir"));
  ASSERT_EQUALS(U"toplamda iki-bir ile tur atladı, kaleci geçildi: bir-sıfır",
                verbalize("tr", U"toplamda 2-1 ile tur atladı, kaleci geçildi: 1-0", only(&Options::numbers)));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_tr_review_test) {
  ASSERT_EQUALS(U"yüz ile yüz elli avro.", verbalize("tr", U"€100-150."));
  ASSERT_EQUALS(U"iki bin yirmi altıdakiler", verbalize("tr", U"2026'dakiler"));
  return true;
}

// Letters that look like Roman numerals stay letters: Washington DC, Size XL; GTA VI is a number
REGISTER_TEST(numbers_tr_roman_letters_test) {
  ASSERT_EQUALS(U"Washington DC, Size XL, GTA altı", verbalize("tr", U"Washington DC, Size XL, GTA VI"));
  return true;
}

// A minus before a percent sign that precedes its number
REGISTER_TEST(numbers_tr_signed_percent_test) {
  ASSERT_EQUALS(U"eksi yüzde beş", verbalize("tr", U"-%5"));
  return true;
}

// The end of a range of dotted times is a time too
REGISTER_TEST(numbers_tr_time_range_test) {
  ASSERT_EQUALS(U"saat on üç ile on yedi otuz arası", verbalize("tr", U"saat 13.00-17.30 arası"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: yirmi üç Eylül, üçte iki.", verbalize("tr", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node yirmi nokta on bir, sürüm iki nokta dört, v iki nokta dört nokta bir.",
                verbalize("tr", U"Node 20.11, sürüm 2.4, v2.4.1."));
  ASSERT_EQUALS(U"Python üç virgül bire.", verbalize("tr", U"Python 3.1'e."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_tr_code_test) {
  ASSERT_EQUALS(U"CS, iki bin yirmi altı, sıfır sekiz bir üç", verbalize("tr", U"CS-2026-0813"));
  ASSERT_EQUALS(U"iki bin yirmi altı, yüz on sekiz, dört bin dört yüz dokuz", verbalize("tr", U"2026-118-4409"));
  ASSERT_EQUALS(U"numara iki bin yirmi altı, yetmiş yedi", verbalize("tr", U"No. 2026-77"));
  ASSERT_EQUALS(U"on ile on beş", verbalize("tr", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_tr_duration_test) {
  ASSERT_EQUALS(U"Görüşme bir dakika kırk iki saniye sürdü.", verbalize("tr", U"Görüşme 1:42 sürdü."));
  ASSERT_EQUALS(U"saat bir kırk iki", verbalize("tr", U"saat 1:42"));
  return true;
}

// A fraction's lone vowel is its possessive, and # before numaralı is dropped
REGISTER_TEST(numbers_tr_reverb_pass_test) {
  ASSERT_EQUALS(U"Katılımcıların yaklaşık üçte ikisi aynı fikirde.",
                verbalize("tr", U"Katılımcıların yaklaşık 2/3'ü aynı fikirde."));
  ASSERT_EQUALS(U"Sorun iki bin doksan üç numaralı kayıtta.", verbalize("tr", U"Sorun #2093 numaralı kayıtta."));
  return true;
}

} // namespace verbalis::test
