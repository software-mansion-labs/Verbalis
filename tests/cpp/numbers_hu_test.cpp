#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

REGISTER_TEST(numbers_hu_test) {
  // Up to 2000 one word, above it a hyphen between the groups; két before a noun it counts
  ASSERT_EQUALS(
      U"ezernyolcszáznegyvennyolcban ezerkilencszázkilencvenkilenc fő, kétezer-huszonnégyben tizenkétezer-ötszáz ember "
      U"és egymillió-kétszázezer forint",
      verbalize("hu", U"1848-ban 1999 fő, 2024-ben 12 500 ember és 1 200 000 forint"));
  ASSERT_EQUALS(U"két ember, kettő után, tizenkét fő, huszonkét órakor, kétezer-huszonkettő júniusában",
                verbalize("hu", U"2 ember, 2 után, 12 fő, 22 órakor, 2022 júniusában"));
  // A suffix after a hyphen, said on the last word with its stem: hármat, hetet, tizet, ezret
  ASSERT_EQUALS(U"egyet, hármat, ötöt, hetet, tizet, húszat, ezret, kettőt",
                verbalize("hu", U"1-et, 3-at, 5-öt, 7-et, 10-et, 20-at, 1000-et, 2-t"));
  // The instrumental assimilates after a consonant
  ASSERT_EQUALS(U"eggyel, hárommal, öttel, nyolccal, tízzel, hússzal, ezerrel, kettővel, nullával",
                verbalize("hu", U"1-gyel, 3-mal, 5-tel, 8-cal, 10-zel, 20-szal, 1000-rel, 2-vel, 0-val"));
  // A suffix the writer missed the harmony of takes the harmony of the words: 70-ra, hetvenre
  ASSERT_EQUALS(
      U"kétszer, háromszor, ötször, kettes, ötös, hatos, húszas, ezerkilencszázötvenhatos, ketten, "
      U"nyolcvankilenc-hetvenre",
      verbalize("hu", U"2-szer, 3-szor, 5-ször, 2-es, 5-ös, 6-os, 20-as, 1956-os, 2-en, 89-70-ra"));
  // Dates: the day an ordinal in the possessive, with its suffix
  ASSERT_EQUALS(
      U"kétezer-huszonnégy március tizenötödikén, május elsején, március tizenötödikei, július elsejétől, március "
      U"tizenötödikétől tizenhetedikéig",
      verbalize("hu", U"2024. március 15-én, május 1-jén, március 15-i, július 1-jétől, március 15–17-én"));
  ASSERT_EQUALS(
      U"kétezer-huszonnégy március tizenötödike, kétezer-huszonnégy március tizenötödike, kétezer-húsz május "
      U"tizenkettedike, Online kétezer-tizenkilenc április tizennegyedike",
      verbalize("hu", U"2024.03.15., 2024. 03. 15., 12.05.2020, Online2019.04.14."));
  // Times: a suffix drops perc and goes on the last word
  ASSERT_EQUALS(
      U"nyolc óra harminckor, tizennégy órától tizenhat óráig, tíz óra harminckor, szombaton tizenkilenc óra "
      U"harminckor, egy óra öt perc harminc másodperc, két perc kilenc egész két század másodperc",
      verbalize("hu", U"8:30-kor, 14:00-tól 16:00-ig, 10.30 órakor, szombaton 19.30-kor, 1:05:30, 2:09.02"));
  // Decimals in tenths and hundredths; ,5 as fél before a scale or a measure, but not after az
  ASSERT_EQUALS(
      U"három egész tizennégy század és nulla egész öt tized, két és fél óra, másfél kilométer, három és fél millió, "
      U"félmillió, az egy egész öt tized millió",
      verbalize("hu", U"3,14 és 0,5, 2,5 óra, 1,5 km, 3,5 millió, 0,5 millió, az 1,5 millió"));
  // A one-word number and unit fuse before -s (AkH. 12, 119. §)
  ASSERT_EQUALS(
      U"ötszázalékos, huszonöt százalékos, tíz százalékkal, százforintos, ötszáz forintot, ötkilogrammos, húsz "
      U"százalék",
      verbalize("hu", U"5%-os, 25%-os, 10%-kal, 100 Ft-os, 500 Ft-ot, 5 kg-os, 20%"));
  // Roman numerals: with a dot an ordinal, with a suffix or after a title a cardinal
  ASSERT_EQUALS(U"huszadik század, negyedik Béla, második világháború, hetes, Diablo négy, a huszadik.",
                verbalize("hu", U"XX. század, IV. Béla, II. világháború, VII-es, Diablo IV, a XX."));
  // A house number is a cardinal; a number with a dot ending the text after an article an ordinal
  ASSERT_EQUALS(U"Kossuth utca öt szám, a harmadik helyen, Ő lett a harmadik.",
                verbalize("hu", U"Kossuth utca 5. szám, a 3. helyen, Ő lett a 3."));
  // Ranges with a hyphen, és before között, -tól before -ig; scores; 3x4 as háromszor négy
  ASSERT_EQUALS(
      U"tíz-tizenöt perc, két-három nap, ezerkilencszázkilencven és kilencvenöt között, nyolctól tizenhat óráig, "
      U"kettő-egyre nyert, háromszor négy",
      verbalize("hu", U"10–15 perc, 2–3 nap, 1990–95 között, 8–16 óráig, 2-1-re nyert, 3x4"));
  ASSERT_EQUALS(
      U"két harmad, fél liter, két harmada, négy per kilences, kétezer-huszonhárom–kétezer-huszonnégyes idény, "
      U"negyvennyolc–negyvenkilences",
      verbalize("hu", U"2/3, 1/2 liter, 2/3-a, 4/9-es, 2023/2024-es idény, '48/49-es"));
  // Phone numbers by their groups, a leading zero as nulla
  ASSERT_EQUALS(
      U"nulla hat harminc százhuszonhárom negyvenöt hatvanhét, nulla kettő hatvanhét háromszázötvenkettő "
      U"ötszázötvenkettes, plusz harminchat hetven háromszázharmincnyolc negyvenöt harmincnégy",
      verbalize("hu", U"06 30 123 4567, 0267 352 552-es, +36 70/338-4534"));
  // Abbreviations, also capitalized at the start of a sentence
  ASSERT_EQUALS(
      U"körülbelül öt, és a többi, például a káefté, szeptember elsején, első számú melléklet, tizenkettedik oldal.",
      verbalize("hu", U"kb. 5, stb., pl. a Kft., Szept. 1-jén, 1. sz. melléklet, 12. o."));
  ASSERT_EQUALS(U"vévévé pont mtva pont hu per hirek, info kukac magyar kötőjel radio pont hu",
                verbalize("hu", U"https://www.mtva.hu/hirek, info@magyar-radio.hu"));
  // Invariant suffixes keep their vowel; the last element of a number decides its harmony
  ASSERT_EQUALS(U"hatért, háromért, haté, százé, száztízben, száztizet, kétszer három, hármon, öthöz",
                verbalize("hu", U"6-ért, 3-ért, 6-é, 100-é, 110-ben, 110-et, 2x3, 3-on, 5-höz"));
  // Never three of a letter: kilogrammal, wattal (AkH. 62)
  ASSERT_EQUALS(U"két kilogrammal, öt wattal", verbalize("hu", U"2 kg-mal, 5 W-tal"));
  // A grouped ordinal, a Roman range, and a middle initial
  ASSERT_EQUALS(U"ezredik hely, első–harmadik osztály, huszadik–huszonegyedik század, a cikket Nagy I. János írta",
                verbalize("hu", U"1 000. hely, I-III. osztály, XX–XXI. század, a cikket Nagy I. János írta"));
  // Ranges of amounts and of times
  ASSERT_EQUALS(
      U"tizenkét-tizenöt fő, ötven százalék–hetven százalék, tíz euró–húsz euró, nyolc órától tizenhat óra harmincig, "
      U"nyolc óra-tizenhat óra harminc perc",
      verbalize("hu", U"12-15 fő, 50%-70%, 10€-20€, 8:00–16:30-ig, 8.00-16.30"));
  // A second day after és, a day until, and minutes after an hour
  ASSERT_EQUALS(U"március tizenötödike és tizenhatodika, március elsejétől tizenötödikéig, két óra harminc perc",
                verbalize("hu", U"március 15. és 16., március 1-től 15-ig, 2h 30m"));
  ASSERT_EQUALS(
      U"nulla hat egy kétszázharmincnégy ötvenhat hetvennyolc, tíz nagyobb, mint öt, kisebb vagy egyenlő öt, száz "
      U"megabájt per másodperc, professzor Szabó",
      verbalize("hu", U"(06 1) 234-5678, 10 > 5, <= 5, 100 MB/s, prof. Szabó"));
  // Dotted clock times paired by és or a range, or before a written perc; a price stays a decimal
  ASSERT_EQUALS(
      U"tíz óra harminc perc és tizenegy óra harminc perc között, tizenkét óra negyvennyolc perc és tizennégy "
      U"óra öt perc között, tizenkét óra negyvenhárom perckor, egy egész huszonöt század és két egész ötven "
      U"század között",
      verbalize("hu", U"10.30-11.30 között, 12.48 és 14.05 óra között, 12.43 perckor, 1.25 és 2.50 között"));
  // A word counted by a number, per another; units keep their own readings
  ASSERT_EQUALS(
      U"harmincöt dollár per hónapra, hetvenöt mikrogramm per köbmétert, húsz kilométer per órától, egy és/vagy kettő",
      verbalize("hu", U"35 dollár/hónapra, 75 mikrogramm/köbmétert, 20 km/h-tól, 1 és/vagy 2"));
  // A unit name with a capital or a hyphen stays apart; the suffix in the harmony of the word said
  ASSERT_EQUALS(U"öt Celsius-fokos, száz megabit per másodperces, ötkilogrammos, tíz százalékkal",
                verbalize("hu", U"5 °C-os, 100 Mbps-os, 5 kg-os, 10%-kal"));
  // A spaced percent range; a spaced minus stays one
  ASSERT_EQUALS(U"ötven százalék–hetven százalék, a tíz százalék mínusz öt",
                verbalize("hu", U"50 % - 70 %, a 10 % -5"));
  // Seconds after hours and minutes, but s alone stays (it can mean és)
  ASSERT_EQUALS(U"egy óra öt perc tíz másodperc, tíz s alatt", verbalize("hu", U"1h 5m 10s, 10s alatt"));
  // A surname and an initial at the start of a text; a word and a king
  ASSERT_EQUALS(U"Kovács V. Péter nyerte", verbalize("hu", U"Kovács V. Péter nyerte"));
  ASSERT_EQUALS(U"Özvegye első Lajos", verbalize("hu", U"Özvegye I. Lajos"));
  // Celsius written C°, °С (Cyrillic), or C fok
  ASSERT_EQUALS(U"kilenc-tizenegy Celsius-fok, nyolcvanhárom Celsius-fokot, huszonegy Celsius-fok",
                verbalize("hu", U"9-11 C°, 83 °С-ot, 21 C fok"));
  // An invariant suffix keeps its one form after a unit of several words too
  ASSERT_EQUALS(U"száz svájci frankért, száz svájci franké, száz megabit per másodperces",
                verbalize("hu", U"100 CHF-ért, 100 CHF-é, 100 Mbps-os"));
  // Past 18 digits, digit by digit, also with a suffix, a decimal, a half, or a scale
  ASSERT_EQUALS(
      U"egy kettő három négy öt hat hét nyolc kilenc nulla egy kettő három négy öt hat hét nyolc kilenc nulla "
      U"ezer",
      verbalize("hu", U"12345678901234567890 ezer"));
  ASSERT_EQUALS(
      U"egy kettő három négy öt hat hét nyolc kilenc nulla egy kettő három négy öt hat hét nyolc kilenc nulla "
      U"egész öt tized kilométer",
      verbalize("hu", U"12345678901234567890,5 km"));
  // A month keeps the capital it was written with
  ASSERT_EQUALS(U"Május elsején zárva, március tizenötödike", verbalize("hu", U"Május 1-jén zárva, március 15."));
  // The last group of a grouped number before a full stop stays a count
  ASSERT_EQUALS(U"nyolcvanhatmillió-négyszázötvenkétezer-kétszázharminckettő.", verbalize("hu", U"86 452 232."));
  // A year with a dot before an inflected month, a comma, or a new sentence
  ASSERT_EQUALS(U"kétezer augusztusban, Budapest, ezerkilencszázhetven, ezernyolcszázhatvankettő. Előadatott",
                verbalize("hu", U"2000. augusztusban, Budapest, 1970., 1862. Előadatott"));
  // A as the article before a name, not amper
  ASSERT_EQUALS(U"egy A Mol", verbalize("hu", U"1 A Mol"));
  // ft, per m3, per fõ, kb before a number, gr. before a name
  ASSERT_EQUALS(
      U"három-öt gramm per köbméter, ezerötszáz forint fejenként, körülbelül másfél euróra, gróf Bethlen "
      U"Józsefet",
      verbalize("hu", U"3-5 g/m3, 1500 ft/fõ, kb 1,5 €-ra, gr. Bethlen Józsefet"));
  // A second day with -i after és
  ASSERT_EQUALS(U"ezerkilencszáztizenhárom október tizenkettedikei és tizennegyedikei száma",
                verbalize("hu", U"1913. okt. 12-i és 14-i száma"));
  // The whole number of a mixed fraction counts the noun
  ASSERT_EQUALS(U"egy plusz két és fél szobás", verbalize("hu", U"1+2 1/2 szobás"));
  // -el and -al for -vel and -val after a consonant; -s takes its link vowel after a unit too
  ASSERT_EQUALS(U"negyven-ötvennel, hárommal, hétkilométeres szakasz, ötös",
                verbalize("hu", U"40-50-el, 3-al, 7 km-s szakasz, 5-s"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: huszonhárom per kilenc, két harmad.", verbalize("hu", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node húsz pont tizenegy, verzió kettő pont négy, v kettő pont négy pont egy.",
                verbalize("hu", U"Node 20.11, verzió 2.4, v2.4.1."));

  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_hu_code_test) {
  ASSERT_EQUALS(U"CS, kétezer-huszonhat, nulla nyolc egy három", verbalize("hu", U"CS-2026-0813"));
  ASSERT_EQUALS(U"kétezer-huszonhat, száztizennyolc, négyezer-négyszázkilenc", verbalize("hu", U"2026-118-4409"));
  ASSERT_EQUALS(U"kettőskereszt kétezer-huszonhat, hetvenhét", verbalize("hu", U"#2026-77"));
  ASSERT_EQUALS(U"tíz-tizenöt", verbalize("hu", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_hu_duration_test) {
  ASSERT_EQUALS(U"A hívás egy perc negyvenkét másodperc ideig tartott.",
                verbalize("hu", U"A hívás 1:42 ideig tartott."));
  ASSERT_EQUALS(U"egy óra negyvenkettőkor", verbalize("hu", U"1:42-kor"));
  return true;
}

// The -ig of percig goes to the seconds
REGISTER_TEST(numbers_hu_reverb_pass_test) {
  ASSERT_EQUALS(U"A kísérlet huszonhat perc tizenegy másodpercig tartott.",
                verbalize("hu", U"A kísérlet 26:11 percig tartott."));
  return true;
}

} // namespace verbalis::test
