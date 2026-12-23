#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// French readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_fr_test) {
  // Review of #12: années once, a game's number, a time glued to the next sentence, and 10:32h
  ASSERT_EQUALS(
      U"Les années quatre-vingt, Final Fantasy un, à dix heures trente-deuxCe qui, à dix heures trente-deux demain.",
      verbalize("fr", U"Les années 80's, Final Fantasy I, à 10:32Ce qui, à 10:32h demain."));

  ASSERT_EQUALS(
      U"Le premier janvier deux mille vingt à dix-huit heures trente, vingt et une personnes, trois euros cinquante.",
      verbalize("fr", U"Le 1er janvier 2020 à 18h30, 21 personnes, 3,50 €.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Au vingtième siècle, au zéro six douze trente-quatre cinquante-six soixante-dix-huit.",
                verbalize("fr", U"Au XXe siècle, au 06 12 34 56 78.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Elle a vingt et un ans et trente et une heures de travail.",
                verbalize("fr", U"Elle a 21 ans et 31 heures de travail.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Les années quatre-vingt et deux cent mille habitants, quatre-vingts pages.",
                verbalize("fr", U"Les années 80 et 200 000 habitants, 80 pages.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Le cinq novembre et le trois quarts du gâteau, puis un demi litre.",
                verbalize("fr", U"Le 05/11 et le 3/4 du gâteau, puis 1/2 litre.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Rendez-vous à dix-huit heures trente ou quatorze heures, pas un virgule treize mètres.",
                verbalize("fr", U"Rendez-vous à 18.30 ou 14h, pas 1.13 mètres.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il a gagné trois millions d'euros et dix mille abonnés, quatre mille vidéo.",
                verbalize("fr", U"Il a gagné 3 millions d'euros et 10k abonnés, 4K vidéo.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Une pièce de douze fois quatre = quarante-huit et un écran de mille neuf cent vingt par mille quatre-vingts.",
      verbalize("fr", U"Une pièce de 12 x 4 = 48 et un écran de 1920x1080.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il est arrivé deuxième, puis première et seconde, les troisièmes.",
                verbalize("fr", U"Il est arrivé 2e, puis 1re et 2nde, les 3èmes.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Il fait moins cinq degrés Celsius, vingt-cinq kilomètres par heure et un virgule cinq kilogramme de farine.",
      verbalize("fr", U"Il fait -5 °C, 25 km/h et 1,5 kg de farine.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"soixante-quinze centimes et quatre-vingt-dix-neuf centimes, une livre et deux virgule cinq livres, trois "
      U"millions d'euros.",
      verbalize("fr", U"0,75 € et 99 centimes, 1 £ et 2,5 £, 3M€.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Le quatorze juillet mille sept cent quatre-vingt-neuf et le premier mai deux mille vingt-quatre.",
                verbalize("fr", U"Le 14 juillet 1789 et le 1.5.2024.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il a cent un ans et soixante et onze euros, quatre-vingt-onze pommes, quatre-vingt-une voitures.",
                verbalize("fr", U"Il a 101 ans et 71 euros, 91 pommes, 81 voitures.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il était quatorze heures vingt ce mercredi.",
                verbalize("fr", U"Il était 14 h 20 ce mercredi.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Le millième et le millionième visiteur, un cinquième de la ville, moins quatre et un tiers.",
      verbalize("fr", U"Le 1 000e et le 1 000 000e visiteur, 1/5 de la ville, -4 1/3.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Les dix-sept, dix-huit juin, le deux mars deux mille trois, dans les années quatre-vingt.",
                verbalize("fr", U"Les 17/18 juin, le 02-03-2003, dans les 80s.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Il y a quatre cent quinze mille deux cent quatre-vingt-dix-sept habitants, sept cinq zéro zéro un Paris.",
      verbalize("fr", U"Il y a 415297 habitants, 75001 Paris.", only(&Options::numbers)));
  ASSERT_EQUALS(U"deux mille euros par mois, trois euros cinquante, un million de dollars.",
                verbalize("fr", U"2 000 €/mois, 3 € 50, 1 000 000 $.", only(&Options::numbers)));
  ASSERT_EQUALS(U"cinq euros, cinq euros cinq", verbalize("fr", U"5,00 €, 5,05 €", only(&Options::numbers)));
  ASSERT_EQUALS(U"un mètre soixante-cinq, un mètre quatre-vingts, trois kilomètres et demi.",
                verbalize("fr", U"1m65, 1,80 m, 3 1/2 km.", only(&Options::numbers)));
  ASSERT_EQUALS(U"En mille neuf cent quatre-vingt, page deux cent, mille neuf cent quatre-vingts habitants.",
                verbalize("fr", U"En 1980, page 200, 1980 habitants.", only(&Options::numbers)));
  ASSERT_EQUALS(U"La version trois point huit point dix, quarante et une maisons et une propriété.",
                verbalize("fr", U"La version 3.8.10, 41 maisons et 1 propriété.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Au vingtième siècle, monsieur et madame Durand, messieurs les députés.",
                verbalize("fr", U"Au XXe s., M. et Mme Durand, MM. les députés."));
  ASSERT_EQUALS(U"monsieur Dupont et madame Martin, le docteur Roux à saint-Étienne, et cetera.",
                verbalize("fr", U"M. Dupont et Mme Martin, le Dr Roux à St-Étienne, etc."));

  ASSERT_EQUALS(
      U"Elle consomme cent vingt-cinq kilowattheures par mètre carré par an à vingt et un euros par "
      U"mégawattheure.",
      verbalize("fr", U"Elle consomme 125 kWh/m2/an à 21 €/MWh.", only(&Options::numbers)));

  // Prime marks: minutes and seconds, but feet and inches by a word of height; a lone 20" is inches
  ASSERT_EQUALS(
      U"Il a terminé en douze minutes trente-six secondes et soixante-treize centièmes, avec trois minutes "
      U"seize secondes d'avance.",
      verbalize("fr", U"Il a terminé en 12’36’’73, avec 3'16\" d'avance.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Un film de trois minutes seize secondes et un écran plat vingt pouces, le mot \"dix\".",
                verbalize("fr", U"Un film de 3'16\" et un écran plat 20\", le mot \"10\".", only(&Options::numbers)));
  ASSERT_EQUALS(U"Il mesure six pieds un pouce.", verbalize("fr", U"Il mesure 6'1\".", only(&Options::numbers)));

  ASSERT_EQUALS(U"Le quatre juin.", verbalize("fr", U"Le 04 juin.", only(&Options::numbers)));

  // The noun after a second number sets the gender; a demonstrative is not a noun
  ASSERT_EQUALS(U"De une ou deux places, en Ligue un cette saison.",
                verbalize("fr", U"De 1 ou 2 places, en Ligue 1 cette saison.", only(&Options::numbers)));

  // A two-digit year with a leading zero, a slashed day and month after "le" (not before "des"), a padded day
  ASSERT_EQUALS(U"Le dix-huit août deux mille huit, le vingt-deux septembre, le un tiers des voix, du cinq mai.",
                verbalize("fr", U"Le 18/08/08, le 22/9, le 1/3 des voix, du 05 mai."));
  // A decimal with a unit, a currency or a percent sign is no date
  ASSERT_EQUALS(U"onze virgule zéro huit secondes, douze dollars cinq, dix virgule zéro cinq pour cent",
                verbalize("fr", U"11.08 s, $12.05, 10.05%"));
  // h:mm:ss: a duration, or minutes, seconds and hundredths in a race
  ASSERT_EQUALS(U"une heure trente minutes quarante-cinq secondes", verbalize("fr", U"1:30:45"));
  ASSERT_EQUALS(U"record: neuf minutes huit secondes cinquante-sept", verbalize("fr", U"record : 9:08:57"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"Du vingt novembre au vingt-sept novembre, le jeudi douze novembre, deux tiers.",
                verbalize("fr", U"Du 20/11 au 27/11, le jeudi 12/11, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node vingt point onze, version deux point quatre, v deux point quatre point un.",
                verbalize("fr", U"Node 20.11, version 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_fr_symbol_test) {
  // A minus sign between numbers is a minus, never a range
  ASSERT_EQUALS(U"sept moins trois égale quatre, et dix moins deux", verbalize("fr", U"7 − 3 = 4, et 10−2"));
  // ÷ reads as division
  ASSERT_EQUALS(U"Divisez quarante-huit divisé par six.", verbalize("fr", U"Divisez 48 ÷ 6."));
  // A comparison after a name says supérieur à
  ASSERT_EQUALS(U"P supérieur à dix secondes, plus de soixante pour cent", verbalize("fr", U"P > 10 secondes, > 60 %"));
  // Md€ is billions of euros; mAh, milliampere-hours
  ASSERT_EQUALS(
      U"trois virgule cinq milliards d'euros, un milliard d'euros, cinq mille milliampères-heures, cinquante cents",
      verbalize("fr", U"3,5 Md€, 1 Md€, 5 000 mAh, 50¢"));
  return true;
}

REGISTER_TEST(numbers_fr_number_sign_test) {
  // n° before a code or de reads as numéro
  ASSERT_EQUALS(U"L'article numéro A douze, le numéro de référence et le ticket numéro quatre",
                verbalize("fr", U"L'article n° A12, le n° de réf. et le ticket #4"));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_fr_code_test) {
  ASSERT_EQUALS(
      U"Code un Z, neuf neuf neuf, AA un, zéro un, deux trois quatre cinq, six sept huit quatre et envoi deux zéro, "
      U"quatre quatre sept un, zéro zéro neuf deux.",
      verbalize("fr", U"Code 1Z 999 AA1 01 2345 6784 et envoi 20 4471 0092."));
  ASSERT_EQUALS(U"Le numéro de facture est INV, deux mille vingt-six, cent quarante-quatre.",
                verbalize("fr", U"Le numéro de facture est INV-2026-144."));
  ASSERT_EQUALS(U"CS, deux mille vingt-six, zéro huit un trois", verbalize("fr", U"CS-2026-0813"));
  ASSERT_EQUALS(U"deux mille vingt-six, cent dix-huit, quatre mille quatre cent neuf",
                verbalize("fr", U"2026-118-4409"));
  ASSERT_EQUALS(U"Le dossier numéro deux mille vingt-six, soixante-dix-sept", verbalize("fr", U"Le dossier #2026-77"));
  ASSERT_EQUALS(U"La facture numéro deux mille vingt-six, zéro quatre un sept",
                verbalize("fr", U"La facture n° 2026-0417"));
  ASSERT_EQUALS(U"dix à quinze", verbalize("fr", U"10-15"));
  return true;
}

// A range of whole hours written with h
REGISTER_TEST(numbers_fr_hour_range_test) {
  ASSERT_EQUALS(U"Saisissez le code quatre F, huit H, deux Q.", verbalize("fr", U"Saisissez le code 4F-8H-2Q."));
  ASSERT_EQUALS(U"Ouvert de neuf heures à dix-sept heures, huit heures-midi.",
                verbalize("fr", U"Ouvert 9h-17h, 8h-midi."));
  ASSERT_EQUALS(U"Entre mille neuf cent quatre-vingt-dix et deux mille, la ville a doublé.",
                verbalize("fr", U"Entre 1990-2000, la ville a doublé."));
  ASSERT_EQUALS(U"Ouvert de neuf heures à dix-sept heures.", verbalize("fr", U"Ouvert 9h-17h."));
  ASSERT_EQUALS(U"Appelez entre neuf heures et dix-sept heures.", verbalize("fr", U"Appelez entre 9h-17h."));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_fr_duration_test) {
  ASSERT_EQUALS(U"L'appel a duré une minute quarante-deux.", verbalize("fr", U"L'appel a duré 1:42."));
  ASSERT_EQUALS(U"L'enregistrement dure quarante-huit minutes douze.",
                verbalize("fr", U"L'enregistrement dure 48:12."));
  ASSERT_EQUALS(U"Le temps de course était de deux heures trois minutes quarante-cinq secondes.",
                verbalize("fr", U"Le temps de course était de 2:03:45."));
  ASSERT_EQUALS(U"à une heure quarante-deux", verbalize("fr", U"à 1:42"));
  ASSERT_EQUALS(
      U"Le record personnel de Milcah Chemos, signé en deux mille neuf à Berlin: neuf minutes huit secondes "
      U"cinquante-sept.",
      verbalize("fr", U"Le record personnel de Milcah Chemos, signé en 2009 à Berlin : 9:08:57."));
  return true;
}

// Street, title, unit, reference, and weekday abbreviations
REGISTER_TEST(numbers_fr_abbreviation_test) {
  ASSERT_EQUALS(
      U"Mettez deux cuillères à café de sel, avenue Foch, au douze avenue des Chênes, boulevard Gambetta, au huit "
      U"impasse de l'Église",
      verbalize("fr", U"Mettez 2 c. à c. de sel, av. Foch, au 12 av. des Chênes, bd Gambetta, au 8 imp. de l'Église"));
  ASSERT_EQUALS(
      U"le mont Everest, au troisième étage, le sergent Harris, la référence, en cinquante avant Jésus-Christ.",
      verbalize("fr", U"le Mt Everest, au 3e ét., le sgt Harris, la réf., en 50 av. J.-C."));
  ASSERT_EQUALS(U"Arrivée prévue, départ prévu.", verbalize("fr", U"Arrivée prév., départ prév."));
  ASSERT_EQUALS(U"Livraison du lundi au vendredi, jusqu'à vendredi, la mer., de jeu.",
                verbalize("fr", U"Livraison lun.-ven., jusqu'à ven., la mer., de jeu."));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_fr_compass_test) {
  ASSERT_EQUALS(U"à dix-sept degrés sud et trente-cinq degrés ouest", verbalize("fr", U"à 17° S et 35° O"));
  return true;
}

// US$, with or without a number
REGISTER_TEST(numbers_fr_dollar_test) {
  ASSERT_EQUALS(U"millions de dollars, quinze dollars", verbalize("fr", U"millions de US$, US$ 15"));
  return true;
}

// Every weekday abbreviation alone, beside another weekday, after a preposition, or before a date
REGISTER_TEST(numbers_fr_weekday_test) {
  ASSERT_EQUALS(U"Fermé lundi, mercredi et vendredi.", verbalize("fr", U"Fermé lun., mer. et ven."));
  ASSERT_EQUALS(U"Ouvert du lundi au vendredi. Vue sur la mer. Le samedi on ferme.",
                verbalize("fr", U"Ouvert lun.-ven. Vue sur la mer. Le sam. on ferme."));
  ASSERT_EQUALS(U"Le six mar., vendredi soir.", verbalize("fr", U"Le 6 mar., ven. soir."));
  return true;
}

// bd. and Sgt. before a name, prév. after a masculine noun in -e, and an hour range after "de"
REGISTER_TEST(numbers_fr_probe_fixes_test) {
  ASSERT_EQUALS(U"au trois boulevard Haussmann", verbalize("fr", U"au 3 bd. Haussmann"));
  ASSERT_EQUALS(U"Le sergent Harris", verbalize("fr", U"Le Sgt. Harris"));
  ASSERT_EQUALS(U"Horaire prévu, arrivée prévue.", verbalize("fr", U"Horaire prév., arrivée prév."));
  ASSERT_EQUALS(U"de neuf heures à dix-sept heures", verbalize("fr", U"de 9h-17h"));
  ASSERT_EQUALS(U"Je code en C sharp, pas en hashtag sharp.", verbalize("fr", U"Je code en C#, pas en #sharp."));
  return true;
}

// A clock time after a time preposition, though minutes are named before it; seconds after hours
REGISTER_TEST(numbers_fr_clock_and_seconds_test) {
  ASSERT_EQUALS(U"toutes les dix à quinze minutes jusqu'à vingt-trois heures cinquante.",
                verbalize("fr", U"toutes les 10-15 minutes jusqu'à 23:50."));
  ASSERT_EQUALS(U"Dixième à une minute cinquante et une secondes au général.",
                verbalize("fr", U"Dixième à 1:51 au général."));
  ASSERT_EQUALS(U"de deux heures trois minutes quarante-cinq secondes, une heure quarante-deux minutes cinq secondes",
                verbalize("fr", U"de 2:03:45, 1:42:05"));
  ASSERT_EQUALS(U"en deux heures cinq minutes", verbalize("fr", U"en 2:05:00"));
  return true;
}

} // namespace verbalis::test
