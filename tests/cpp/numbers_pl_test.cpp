#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// Polish readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_pl_test) {

  ASSERT_EQUALS(
      U"Urodził się w tysiąc dziewięćset osiemdziesiątym piątym roku, pierwszego stycznia o osiemnastej trzydzieści.",
      verbalize("pl", U"Urodził się w 1985 roku, 1 stycznia o 18:30.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Otwieram pięćdziesiątą piątą sesję, około dwudziestu-trzydziestu minut, z trzema kolegami.",
                verbalize("pl", U"Otwieram 55. sesję, około 20-30 minut, z 3 kolegami.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"To pięćset dwadzieścia cztery kilometry, jedenaście tysięcy trzysta czterdzieści dwa złote i "
      U"czterdziestopięciometrowe mieszkania z lat siedemdziesiątych.",
      verbalize("pl", U"To 524 km, 11 342 zł i 45-metrowe mieszkania z lat 70-tych.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Od kwoty trzystu tysięcy, nie powinno przekraczać pięciu gramów.",
                verbalize("pl", U"Od kwoty 300 tysięcy, nie powinno przekraczać 5 g.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Dnia piętnastego sierpnia dwa tysiące dwudziestego roku przyszło dwie osoby, a w dwa tysiące dwudziestym roku "
      U"było ich czterysta osiemdziesiąt.",
      verbalize("pl", U"Dnia 15.08.2020 r. przyszło 2 osoby, a w 2020 r. było ich 480.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Kosztuje dwanaście złotych dziewięćdziesiąt dziewięć groszy albo trzy miliony złotych, czyli dwadzieścia "
      U"procent więcej niż półtora roku temu.",
      verbalize("pl", U"Kosztuje 12,99 zł albo 3 mln zł, czyli 20% więcej niż 1,5 roku temu.",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"Z lat siedemdziesiątych i osiemdziesiątych, w punkcie trzecim i rozdziale sześćset czternaście.",
                verbalize("pl", U"Z lat 70. i 80., w punkcie 3 i rozdziale 614.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Potrzebowali stu czterdziestu gramów mąki, stu trzydziestu gramów cukru.",
                verbalize("pl", U"Potrzebowali 140 g mąki, 130 g cukru.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Zadzwoń pod numer sześćset sto dwadzieścia trzy czterysta pięćdziesiąt sześć albo o siódmej piętnaście, "
      U"numerem trzy przez trzydzieści osiem.",
      verbalize("pl", U"Zadzwoń pod numer 600 123 456 albo o 7.15, numerem 3x38.", only(&Options::numbers)));
  ASSERT_EQUALS(U"W latach dwa tysiące dziesięć do dwa tysiące dwanaście zginęło tysiąc osób, w tym dwie kobiety.",
                verbalize("pl", U"W latach 2010-2012 zginęło 1 000 osób, w tym 2 kobiety.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Profesor Nowak mieszka przy ulicy Długiej pięć mieszkanie cztery, o godzinie piętnastej jedzie "
      U"dziewięćdziesiąt kilometrów na godzinę.",
      verbalize("pl", U"Prof. Nowak mieszka przy ul. Długiej 5 m. 4, o godz. 15 jedzie 90 km/h."));
  ASSERT_EQUALS(
      U"Hołownia zmierzy się, jak się okazało, w dziesięciu metrach sześciennych, o pięć punktów "
      U"procentowych.",
      verbalize("pl", U"Ho³ownia zmierzy siê, jak siÄ™ okazaÅ‚o, w 10 m³, o 5 pkt proc."));

  ASSERT_EQUALS(U"Kandydat zdobył dwie trzecie głosów, około jednej piątej wyjechało, w jednej ósmej finału.",
                verbalize("pl", U"Kandydat zdobył 2/3 głosów, około 1/5 wyjechało, w 1/8 finału."));
  ASSERT_EQUALS(U"Czekał półtorej godziny, ma dwa i pół roku, ulica Marszałkowska dziesięć łamane przez dwanaście.",
                verbalize("pl", U"Czekał 1 1/2 godziny, ma 2 1/2 roku, ul. Marszałkowska 10/12."));

  ASSERT_EQUALS(U"W trzeciej rundzie, na trzecim piętrze, z pierwszego miejsca, w ramach drugiej fazy.",
                verbalize("pl", U"W 3. rundzie, na 3. piętrze, z 1. miejsca, w ramach 2. fazy."));

  ASSERT_EQUALS(
      U"Dzwoń na pięćset trzy dwieście dwadzieścia dwa sto jedenaście, zadzwoń pod sto dwanaście, telefon "
      U"pięćdziesiąt osiem trzysta czterdzieści pięćdziesiąt zero zero.",
      verbalize("pl", U"Dzwoń na 503 222 111, zadzwoń pod 112, tel. 58 340 50 00."));

  ASSERT_EQUALS(
      U"Zatrudniamy piętnastu pracowników, cena wzrosła z czterdziestu złotych do pięćdziesięciu złotych, "
      U"temperatura spadła do minus siedmiu stopni, po pierwszym maja, kosztuje dziewięćdziesiąt dziewięć groszy.",
      verbalize("pl",
                U"Zatrudniamy 15 pracowników, cena wzrosła z 40 zł do 50 zł, temperatura spadła do -7 "
                U"stopni, po 1 maja, kosztuje 0,99 zł."));

  // "na" takes the accusative: na sekundę, na dobę
  ASSERT_EQUALS(U"Łącze dziesięć megabajtów na sekundę, dwadzieścia cztery godziny na dobę, dwie tony na hektar.",
                verbalize("pl", U"Łącze 10 MB/s, 24h/dobę, 2 t/ha.", only(&Options::numbers)));

  // A pair like a clock time among words of sport is a score, unless a time word comes before it
  ASSERT_EQUALS(U"Siatkarki objęły prowadzenie dwadzieścia do szesnastu, mecz o dwudziestej szesnaście.",
                verbalize("pl", U"Siatkarki objęły prowadzenie 20:16, mecz o 20:16.", only(&Options::numbers)));

  // A number before a form of a noun no count takes is an ordinal; a label (nr 4) stays a cardinal
  ASSERT_EQUALS(
      U"W czwartej lidze, w trzydziestej piątej minucie, na szóstym kroku, moje dwudzieste drugie urodziny, "
      U"numer cztery turnieju.",
      verbalize("pl", U"W 4 lidze, w 35 minucie, na 6 kroku, moje 22 urodziny, nr 4 turnieju."));

  // The case of a cardinal past a particle, after a conjunction, and an adjective before a feminine noun
  ASSERT_EQUALS(
      U"Do nawet siedmiuset złotych, spośród pięciuset dziesięciu ocen i sześćdziesięciu ośmiu recenzji, "
      U"na dwie równe części.",
      verbalize("pl", U"Do nawet 700 zł, spośród 510 ocen i 68 recenzji, na 2 równe części."));

  // Years after "przed" and "w samym roku"; dot ordinals after an adverb and after "został"
  ASSERT_EQUALS(
      U"Przed tysiąc dziewięćset dziewięćdziesiątym dziewiątym rokiem, w samym roku dwa tysiące szesnastym, "
      U"dwudziestym pierwszym najbardziej zakorkowanym, został jedenastym kierowcą.",
      verbalize("pl", U"Przed 1999 r., w samym roku 2016, 21. najbardziej zakorkowanym, został 11. kierowcą."));

  // cz. 2 is a heading; ~ after "około" isn't read twice
  ASSERT_EQUALS(U"Kuchnia część druga, około stu osiemdziesięciu złotych.",
                verbalize("pl", U"Kuchnia cz. 2, około ~180 zł."));

  // Dates in more shapes: a day and a month in parentheses or zero-padded (not the version 1.10), a two-digit year,
  // slashes, a day glued to its month, and a day after its month
  ASSERT_EQUALS(U"Wtorek (drugiego stycznia), dzień dwudziestego dziewiątego czerwca i wersja jeden kropka dziesięć.",
                verbalize("pl", U"Wtorek (2.01), dzień 29.06 i wersja 1.10."));
  ASSERT_EQUALS(
      U"Ukazał się trzydziestego maja dwa tysiące dwudziestego trzeciego roku, ważna do trzydziestego "
      U"pierwszego lipca dwa tysiące osiemnastego.",
      verbalize("pl", U"Ukazał się 30.05.23 r., ważna do 31/07/2018."));
  ASSERT_EQUALS(U"Jutro (siedemnastego stycznia) i kwietnia czternastego, dwa tysiące siedemnastego.",
                verbalize("pl", U"Jutro (17stycznia) i kwietnia 14, 2017."));
  // A month glued to a year of two digits after an apostrophe
  ASSERT_EQUALS(U"Strajki z lipca tysiąc dziewięćset osiemdziesiątego i grudnia tysiąc dziewięćset siedemdziesiątego.",
                verbalize("pl", U"Strajki z Lipca'80 i Grudnia'70."));
  ASSERT_EQUALS(
      U"Muzyka lat osiemdziesiątych i dziewięćdziesiątych, w roku tysiąc dziewięćset osiemdziesiątym "
      U"dziewiątym, sto dwadzieścia osób na kilometr kwadratowy.",
      verbalize("pl", U"Muzyka lat '80 i '90, w roku '89, 120 osób/km²."));
  // Each year of a list before "r." is a year, but not a list of amounts
  ASSERT_EQUALS(
      U"Powstania z tysiąc osiemset trzydziestego pierwszego, tysiąc osiemset czterdziestego ósmego i tysiąc "
      U"osiemset sześćdziesiątego trzeciego roku, a tysiąc pięćset i dwa tysiące osób z dwa tysiące "
      U"dwudziestego roku.",
      verbalize("pl", U"Powstania z 1831, 1848 i 1863 r., a 1500 i 2000 osób z 2020 roku."));
  // A range of percents after "w" is a locative, its start too
  ASSERT_EQUALS(U"Rośnie w osiemdziesięciu do dziewięćdziesięciu pięciu procent przypadków.",
                verbalize("pl", U"Rośnie w 80-95% przypadków."));
  // A power, with a negative exponent too
  ASSERT_EQUALS(U"Błąd rzędu dziesięciu do minus szóstej, a wynik dwa do dziesiątej.",
                verbalize("pl", U"Błąd rzędu 10^-6, a wynik 2^10."));
  // The Roman numeral of a model is a cardinal
  ASSERT_EQUALS(U"Czołg Mark dwa i samolot Gulfstream cztery.",
                verbalize("pl", U"Czołg Mark II i samolot Gulfstream IV."));
  // An apostrophe groups thousands
  ASSERT_EQUALS(U"Kosztuje tysiąc sto złotych.", verbalize("pl", U"Kosztuje 1'100 zł."));

  ASSERT_EQUALS(U"jedenaście przecinek zero osiem sekundy, dwanaście dolarów pięć centów",
                verbalize("pl", U"11.08 s, $12.05"));
  return true;
}

REGISTER_TEST(numbers_pl_quoted_inches_test) {
  // Through normalize, which turns „ ” into ": inches within quotation marks, a size after an acronym, and a model
  // name whose mark closes a quotation
  ASSERT_EQUALS(U"Kupiłem \"telewizor pięćdziesiąt pięć cali\", TCL UHD sto dziesięć cali i Redmi siedem\" też.",
                verbalize("pl", U"Kupiłem „telewizor 55″”, TCL UHD 110‘’ i Redmi 7” też."));
  // Feet and inches by a word of height, unless a word of time makes it a time
  ASSERT_EQUALS(U"Mam pięć stóp pięć cali wzrostu, a ona dwie stopy jeden cal.",
                verbalize("pl", U"Mam 5'5\" wzrostu, a ona 2'1\".", only(&Options::numbers)));
  ASSERT_EQUALS(U"Mam wzrost osiem minut dwadzieścia dwie sekundy i czas.",
                verbalize("pl", U"Mam wzrost 8'22\" i czas.", only(&Options::numbers)));
  return true;
}

REGISTER_TEST(numbers_pl_clock_and_units_test) {
  // A dotted day and month after a word of time is a time, unless a year follows
  ASSERT_EQUALS(U"Jutro o siedemnastej zero pięć.", verbalize("pl", U"Jutro o 17.05."));
  ASSERT_EQUALS(U"o siedemnastego maja dwa tysiące dwudziestego", verbalize("pl", U"o 17.05 2020"));
  ASSERT_EQUALS(U"Wyjazd siedemnastego maja.", verbalize("pl", U"Wyjazd 17.05."));
  // A square kilometre after "na" and as km kw.; an hour after a slash; the age of a person
  ASSERT_EQUALS(U"sto osób na kilometr kwadratowy", verbalize("pl", U"100 osób na km2"));
  ASSERT_EQUALS(U"trzysta kilometrów kwadratowych.", verbalize("pl", U"300 km kw."));
  ASSERT_EQUALS(U"Płacą cztery złote na godzinę.", verbalize("pl", U"Płacą 4 zł/godz."));
  ASSERT_EQUALS(U"Ani (dwadzieścia trzy lata) i Jana (czterdzieści dziewięć lat)",
                verbalize("pl", U"Ani (23 l.) i Jana (49 l.)"));
  // Zero after minus stays nominative
  ASSERT_EQUALS(U"do minus zero stopni", verbalize("pl", U"do minus 0 stopni"));
  return true;
}

REGISTER_TEST(numbers_pl_numbered_nouns_test) {
  // A kilometre of a road before its number: a cardinal, and the metres of a chainage without leading zeros
  ASSERT_EQUALS(U"(w kilometrze dziewiętnaście)", verbalize("pl", U"(w km 19)"));
  ASSERT_EQUALS(U"do kilometra dziewięć", verbalize("pl", U"do km 9"));
  ASSERT_EQUALS(U"kilometr sto pięćdziesiąt pięć plus sto.", verbalize("pl", U"km 155+100."));
  ASSERT_EQUALS(
      U"w kilometrze czterysta siedem plus sto trzydzieści dwa do kilometra czterysta dziewięć plus trzynaście",
      verbalize("pl", U"w km 407+132 do km 409+013"));
  ASSERT_EQUALS(U"od kilometra zero plus zero zero zero", verbalize("pl", U"od km 0+000"));
  // Before "ligi", a number is an ordinal; a feminine numeral noun takes "dwie"; a noun of men, the genitive
  ASSERT_EQUALS(U"po minionej kolejce czwartej ligi", verbalize("pl", U"po minionej kolejce 4 ligi"));
  ASSERT_EQUALS(U"aż dwadzieścia dwie jedenastki", verbalize("pl", U"aż 22 jedenastki"));
  ASSERT_EQUALS(U"z poparciem pięćdziesięciu deputowanych", verbalize("pl", U"z poparciem 50 deputowanych"));
  // An article: an ordinal, accusative after "o"; a citation which goes on stays cardinal
  ASSERT_EQUALS(U"Chodzi o artykuł dwieście dziewięćdziesiąty szósty.", verbalize("pl", U"Chodzi o art. 296."));
  ASSERT_EQUALS(U"Na podstawie artykułu piątego.", verbalize("pl", U"Na podstawie art. 5."));
  ASSERT_EQUALS(U"z artykułu sześć, ustęp jeden", verbalize("pl", U"z art. 6, ust. 1"));
  // A dot ordinal with no noun after it agrees with the noun before it
  ASSERT_EQUALS(U"na miejscu osiemset osiemdziesiątym czwartym w rankingu",
                verbalize("pl", U"na miejscu 884. w rankingu"));
  // A fraction after an adverb of quantity
  ASSERT_EQUALS(U"Ponad jedna czwarta.", verbalize("pl", U"Ponad 1/4."));
  ASSERT_EQUALS(U"wzrósł o ponad jedną czwartą", verbalize("pl", U"wzrósł o ponad 1/4"));
  ASSERT_EQUALS(U"przynajmniej jedna trzecia.", verbalize("pl", U"przynajmniej 1/3."));
  // Genitive after kolejnych; nominative after "ma długość" and "na dystansie"
  ASSERT_EQUALS(U"kolejnych dziesięciu osób", verbalize("pl", U"kolejnych 10 osób"));
  ASSERT_EQUALS(U"Most ma długość sto dwadzieścia metrów.", verbalize("pl", U"Most ma długość 120 metrów."));
  ASSERT_EQUALS(U"na dystansie dziesięć kilometrów", verbalize("pl", U"na dystansie 10 kilometrów"));
  // A parallel names its degree
  ASSERT_EQUALS(U"od równoleżnika czterdziestego stopnia", verbalize("pl", U"od równoleżnika 40°"));
  // A year closing its sentence: a season after a common noun, part of the name after a capitalized one
  ASSERT_EQUALS(U"na jesień dwa tysiące dwudziestego pierwszego!", verbalize("pl", U"na jesień 2021!"));
  ASSERT_EQUALS(U"w klubie Energy dwa tysiące.", verbalize("pl", U"w klubie Energy 2000."));
  ASSERT_EQUALS(U"modne w karnawale dwa tysiące dwadzieścia cztery?", verbalize("pl", U"modne w karnawale 2024?"));
  ASSERT_EQUALS(U"z historii dwa tysiące dwadzieścia cztery?", verbalize("pl", U"z historii 2024?"));
  // Review of #12: a plus that isn't a death, a season across centuries, a year after a spaced apostrophe
  ASSERT_EQUALS(U"zysk ( plus dwa tysiące), sezon tysiąc dziewięćset dziewięćdziesiąt dziewięć do dwa tysiące",
                verbalize("pl", U"zysk (+2000), sezon 1999/00"));
  ASSERT_EQUALS(U"Wydarzenia grudnia tysiąc dziewięćset siedemdziesiątego", verbalize("pl", U"Wydarzenia Grudnia '70"));
  ASSERT_EQUALS(U"jedna godzina trzydzieści minut czterdzieści pięć sekund", verbalize("pl", U"1:30:45"));
  // A grouped number is no year
  ASSERT_EQUALS(U"tysiąc do dwóch tysięcy, do dwóch tysięcy osób", verbalize("pl", U"1.000-2.000, do 2.000 osób"));
  return true;
}

// A fraction of one digit over one digit is a fraction on its own; 7/10 may be a score, and stays two numbers
REGISTER_TEST(numbers_pl_small_fraction_test) {
  ASSERT_EQUALS(U"trzy czwarte, jedna czwarta, dwie trzecie, jedna druga.", verbalize("pl", U"3/4, 1/4, 2/3, 1/2."));
  ASSERT_EQUALS(U"siedem dziesięć", verbalize("pl", U"7/10"));
  return true;
}

// 1 before a masculine noun of a living being in -a, or a feminine accusative in -ę
REGISTER_TEST(numbers_pl_one_object_test) {
  ASSERT_EQUALS(U"Mam jednego kota i jedną siostrę.", verbalize("pl", U"Mam 1 kota i 1 siostrę."));
  ASSERT_EQUALS(U"Mam jedną książkę i jedną kawę.", verbalize("pl", U"Mam 1 książkę i 1 kawę."));
  ASSERT_EQUALS(U"Numer jeden proszę.", verbalize("pl", U"Numer 1 proszę."));
  return true;
}

// A noun of men makes only its own number genitive
REGISTER_TEST(numbers_pl_virile_list_test) {
  ASSERT_EQUALS(U"dwóch chłopców i trzy dziewczynki", verbalize("pl", U"2 chłopców i 3 dziewczynki"));
  return true;
}

REGISTER_TEST(numbers_pl_trillion_test) {
  ASSERT_EQUALS(U"bilion, dwa biliony, pięć bilionów", verbalize("pl", U"1000000000000, 2000000000000, 5000000000000"));
  return true;
}

// Midnight is the zeroth hour, and a range of clock times reads "od ... do"
REGISTER_TEST(numbers_pl_time_range_test) {
  ASSERT_EQUALS(U"o zerowej, zerowa trzydzieści", verbalize("pl", U"o 0:00, 00:30"));
  ASSERT_EQUALS(U"Otwarte od ósmej do szesnastej trzydzieści, od ósmej do szesnastej trzydzieści.",
                verbalize("pl", U"Otwarte 8:00-16:30, od 8:00–16:30."));
  ASSERT_EQUALS(U"między ósmą a szesnastą", verbalize("pl", U"między 8:00-16:00"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: dwudziestego trzeciego września, dwie trzecie.", verbalize("pl", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node dwadzieścia kropka jedenaście, wersja dwa kropka cztery, v dwa kropka cztery kropka jeden.",
                verbalize("pl", U"Node 20.11, wersja 2.4, v2.4.1."));

  // 677 900 123: a country's own phone number reads as one without a word before it; Code 302 118
  ASSERT_EQUALS(
      U"Mój numer to sześćset sto dwadzieścia trzy czterysta pięćdziesiąt sześć, ale mamy sześćset milionów sto "
      U"dwadzieścia trzy tysiące czterysta pięćdziesiąt sześć osób.",
      verbalize("pl", U"Mój numer to 600 123 456, ale mamy 600 123 456 osób."));

  // 677 900 123 before a currency or a unit is an amount, not a phone number
  ASSERT_EQUALS(U"To kosztowało sześćset milionów sto dwadzieścia trzy tysiące czterysta pięćdziesiąt sześć złotych.",
                verbalize("pl", U"To kosztowało 600 123 456 zł."));

  return true;
}

REGISTER_TEST(numbers_pl_symbol_test) {
  // ¢ reads as cents, declined
  ASSERT_EQUALS(U"pięćdziesiąt centów i jeden cent", verbalize("pl", U"50¢ i 1¢"));
  return true;
}

REGISTER_TEST(numbers_pl_virile_test) {
  // A noun of men after an adjective makes the count virile
  ASSERT_EQUALS(U"przez dziesięciu uzbrojonych bandytów i dziesięciu agentów",
                verbalize("pl", U"przez 10 uzbrojonych bandytów i 10 agentów"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_pl_code_test) {
  ASSERT_EQUALS(U"CS, dwa tysiące dwadzieścia sześć, zero osiem jeden trzy", verbalize("pl", U"CS-2026-0813"));
  ASSERT_EQUALS(U"dwa tysiące dwadzieścia sześć, sto osiemnaście, cztery tysiące czterysta dziewięć",
                verbalize("pl", U"2026-118-4409"));
  ASSERT_EQUALS(U"numer dwa tysiące dwadzieścia sześć, siedemdziesiąt siedem", verbalize("pl", U"nr 2026-77"));
  ASSERT_EQUALS(U"dziesięć do piętnastu", verbalize("pl", U"10-15"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_pl_duration_test) {
  ASSERT_EQUALS(U"Rozmowa trwała jedną minutę czterdzieści dwie sekundy.", verbalize("pl", U"Rozmowa trwała 1:42."));
  ASSERT_EQUALS(U"o pierwszej czterdzieści dwa", verbalize("pl", U"o 1:42"));
  return true;
}

// A duration after a verb of duration is in the accusative
REGISTER_TEST(numbers_pl_duration_case_test) {
  ASSERT_EQUALS(U"Mecz trwał jedną minutę czterdzieści dwie sekundy.", verbalize("pl", U"Mecz trwał 1:42."));
  ASSERT_EQUALS(U"Rozmowa trwała jedną godzinę czterdzieści dwie minuty pięć sekund.",
                verbalize("pl", U"Rozmowa trwała 1:42:05."));
  ASSERT_EQUALS(U"czas jedna minuta czterdzieści dwie sekundy", verbalize("pl", U"czas 1:42 minuty"));
  return true;
}

// A comparison after a word reads without an adjective, and a duration before minutach is locative
REGISTER_TEST(numbers_pl_reverb_pass_test) {
  ASSERT_EQUALS(
      U"Osoby z wynikiem co najmniej osiemnaście punktów, przy tętnie mniej niż pięćdziesiąt, gdy x większe niż pięć.",
      verbalize("pl", U"Osoby z wynikiem ≥ 18 punktów, przy tętnie < 50, gdy x > 5."));
  ASSERT_EQUALS(U"Po czterdziestu ośmiu minutach i dwunastu sekundach gry sędzia podyktował karnego.",
                verbalize("pl", U"Po 48:12 minutach gry sędzia podyktował karnego."));
  return true;
}

// A season named by its year reads the year as a cardinal
REGISTER_TEST(numbers_pl_season_year_test) {
  ASSERT_EQUALS(U"Massa nie będzie dostępny co najmniej do końca sezonu dwa tysiące dziewięć.",
                verbalize("pl", U"Massa nie będzie dostępny co najmniej do końca sezonu 2009."));
  ASSERT_EQUALS(U"przed sezonem dwa tysiące dziewięć", verbalize("pl", U"przed sezonem 2009"));
  return true;
}

} // namespace verbalis::test
