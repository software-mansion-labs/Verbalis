#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_id_test) {
  ASSERT_EQUALS(
      U"Pada tujuh belas Agustus seribu sembilan ratus empat puluh lima, pukul delapan tiga puluh WIB, harganya "
      U"sepuluh ribu rupiah atau sepuluh ribu rupiah.",
      verbalize("id", U"Pada 17 Agustus 1945, pukul 08.30 WIB, harganya Rp 10.000 atau Rp10 ribu.",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"HUT ketujuh puluh delapan, abad kedua puluh satu, juara pertama dan Perang Dunia Kedua.",
                verbalize("id", U"HUT ke-78, abad ke-21, juara ke-1 dan Perang Dunia II.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Inflasi tiga koma dua lima persen, naik seribu lima ratus dari sebelas ribu menjadi satu juta orang.",
                verbalize("id", U"Inflasi 3,25 persen, naik 1.500 dari 11.000 menjadi 1.000.000 orang.",
                          only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Rabu (tujuh belas Agustus seribu sembilan ratus empat puluh lima) dan Sabtu (delapan belas November).",
      verbalize("id", U"Rabu (17/8/1945) dan Sabtu (18/11).", only(&Options::numbers)));
  // A pair of goals in a text of sport is a score, but not before a unit
  ASSERT_EQUALS(
      U"Persib menang dua satu di laga itu, suhu dua puluh empat sampai tiga puluh dua derajat Celsius, jarak "
      U"sepuluh sampai lima belas kilometer.",
      verbalize("id", U"Persib menang 2-1 di laga itu, suhu 24-32 °C, jarak 10-15 km.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"UU Nomor dua belas tahun dua ribu sebelas, dua pertiga warga, tiga setengah jam, lima juta dolar AS dan "
      U"sepuluh koma lima juta euro.",
      verbalize("id", U"UU Nomor 12/2011, 2/3 warga, 3 1/2 jam, US$ 5 juta dan €10,5 juta.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"dan lain-lain, dan sebagainya, yang, tersebut, Jalan Sudirman nomor lima, kecepatan delapan puluh "
      U"kilometer per jam.",
      verbalize("id", U"dll., dsb., yg, tsb., Jl. Sudirman No. 5, kecepatan 80 km/jam.", Options{}));
  ASSERT_EQUALS(
      U"tahun seribu sembilan ratus sembilan puluhan, Paus Yohanes Paulus Kedua, bab tiga, pukul sembilan belas "
      U"hingga dua puluh dua WIB.",
      verbalize("id", U"tahun 1990-an, Paus Yohanes Paulus II, bab III, pukul 19.00 hingga 22.00 WIB.",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"tiga puluh September sampai tujuh Oktober, sahabat-sahabat, sepuluh ribu rupiah",
                verbalize("id", U"30 September-7 Oktober, sahabat2, Rp10.000,-", Options{}));
  return true;
}

// The review of #13: each reading it found wrong, as now read
REGISTER_TEST(numbers_id_review_test) {
  ASSERT_EQUALS(U"delapan tiga puluh sampai dengan dua belas tiga puluh Waktu Indonesia Barat",
                verbalize("id", U"08.30 s.d. 12.30 WIB"));
  ASSERT_EQUALS(U"Grup H Piala Dunia", verbalize("id", U"Grup H Piala Dunia"));
  return true;
}

// A minus glued to a currency before the amount; a range after a currency reads the currency last
REGISTER_TEST(numbers_id_prefixed_money_test) {
  ASSERT_EQUALS(U"minus lima puluh ribu rupiah", verbalize("id", U"-Rp 50.000"));
  ASSERT_EQUALS(U"sepuluh ribu sampai dua puluh ribu rupiah", verbalize("id", U"Rp 10.000-20.000"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: dua puluh tiga September, dua pertiga.", verbalize("id", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node dua puluh titik sebelas, versi dua titik empat, v dua titik empat titik satu.",
                verbalize("id", U"Node 20.11, versi 2.4, v2.4.1."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_id_code_test) {
  ASSERT_EQUALS(U"CS, dua ribu dua puluh enam, nol delapan satu tiga", verbalize("id", U"CS-2026-0813"));
  ASSERT_EQUALS(U"dua ribu dua puluh enam, seratus delapan belas, empat ribu empat ratus sembilan",
                verbalize("id", U"2026-118-4409"));
  ASSERT_EQUALS(U"nomor dua ribu dua puluh enam, tujuh puluh tujuh", verbalize("id", U"nomor 2026-77"));
  ASSERT_EQUALS(U"sepuluh sampai lima belas", verbalize("id", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_id_duration_test) {
  ASSERT_EQUALS(U"Panggilan berlangsung satu menit empat puluh dua detik.",
                verbalize("id", U"Panggilan berlangsung 1:42."));
  ASSERT_EQUALS(U"pukul satu empat puluh dua", verbalize("id", U"pukul 1:42"));
  return true;
}

} // namespace verbalis::test
