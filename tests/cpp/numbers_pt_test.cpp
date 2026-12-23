#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// Portuguese readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_pt_test) {
  // Review of #12: one degree below zero, a minus after a place name, but Covid -19
  ASSERT_EQUALS(U"Fez menos um grau em Moscou menos quinze graus Celsius, e a Covid - dezenove.",
                verbalize("pt", U"Fez -1º em Moscou -15°C, e a Covid -19."));
  ASSERT_EQUALS(U"Fechou o Ibovespa menos dois vírgula três por cento.", verbalize("pt", U"Fechou o Ibovespa -2,3%."));

  ASSERT_EQUALS(
      U"No dia vinte e quatro de março de dois mil e vinte e dois e sete de novembro de dois mil e dezoito, às catorze "
      U"horas e trinta e às vinte e uma horas.",
      verbalize("pt", U"No dia 24/03/2022 e 07-11-2018, às 14h30 e às 21h.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Ligue para zero oito zero zero, um dois três quatro cinco seis ou três quatro cinco seis, sete oito nove zero, "
      U"de "
      U"dois mil e vinte e um a dois mil e vinte e dois.",
      verbalize("pt", U"Ligue para 0800-123456 ou 3456-7890, de 2021-2022.", only(&Options::numbers)));
  ASSERT_EQUALS(U"São vinte e duas mil pessoas, dois mil reais e um vírgula cinco milhão de reais.",
                verbalize("pt", U"São 22 mil pessoas, 2 mil reais e R$ 1,5 milhão.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Tipo Android dezesseis ponto dois X, motor um vírgula seis L, um vírgula cinco vez, dois vírgula cinco M, "
      U"proc. "
      U"dez ponto cinco BECBR. Diz: \"onze ponto um.",
      verbalize("pt", U"Tipo Android 16.2X, motor 1.6L, 1.5x, 2.5M, proc. 10.5BECBR. Diz: \"11.1.",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"Subiu (dois vírgula cinco.", verbalize("pt", U"Subiu (2.5.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Custa vinte e nove reais e noventa centavos e um real e cinquenta centavos, trinta e sete mil quinhentos e "
      U"dezessete reais e cinquenta reais.",
      verbalize("pt", U"Custa R$ 29,90 e R$ 1,00 e R$ 0,50, R$ 37,517 e R$ 50 reais.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Tem vinte e um anos, vinte e uma casas e primeiro de maio, às duas da tarde.",
                verbalize("pt", U"Tem 21 anos, 21 casas e 1 de maio, às 2 da tarde.", only(&Options::numbers)));
  ASSERT_EQUALS(U"O primeiro e a segunda, artigo oitenta e o décimo primeiro lugar.",
                verbalize("pt", U"O 1º e a 2ª, artigo 80º e o 11º lugar.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Bach (mil seiscentos e oitenta e cinco a mil setecentos e cinquenta), de dois mil e vinte e dois a "
      U"dois mil e vinte e cinco",
      verbalize("pt", U"Bach (1685-1750), de 2022 - 2025", only(&Options::numbers)));
  ASSERT_EQUALS(U"O segundo lugar, na quinta edição, artigo vinte e quatro, a primeira vez e trinta graus.",
                verbalize("pt", U"O 2° lugar, na 5° edição, artigo 24.º, a 1.ª vez e 30°.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Entre dois mil e dezesseis e dois mil e vinte e dois e dez a quinze quilômetros, o placar quatro, três, três e "
      U"o "
      U"A trezentos e vinte duzentos.",
      verbalize("pt", U"Entre 2016-2022 e 10-15 km, o placar 4-3-3 e o A320-200.", only(&Options::numbers)));
  ASSERT_EQUALS(U"São três milhões de habitantes e um bilhão, quatro K e quinhentos mil seguidores.",
                verbalize("pt", U"São 3 mi de habitantes e 1 bi, 4K e 500k seguidores.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Subiu vinte e cinco por cento e três vírgula cinco por cento ao ano, um vírgula cinco quilômetro e dois "
      U"quilos e um grama.",
      verbalize("pt", U"Subiu 25% e 3,5% ao ano, 1,5 km e 2 kg e 1 g.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"São um milhão de pessoas, dois mil e trezentos e um milhão e duzentos mil, dois mil e um e mil quinhentos e "
      U"vinte.",
      verbalize("pt", U"São 1.000.000 de pessoas, 2.300 e 1.200.000, 2.001 e 1.520.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Às treze horas, nove horas e uma hora.",
                verbalize("pt", U"Às 13:00, 9h e 1h.", only(&Options::numbers)));
  ASSERT_EQUALS(U"três bilhões de dólares e dois vírgula cinco milhões de euros, uma libra e duas libras.",
                verbalize("pt", U"US$ 3 bilhões e € 2,5 milhões, £ 1 e £ 2.", only(&Options::numbers)));
  ASSERT_EQUALS(U"O evento de trinta de janeiro de dois mil e vinte e três.",
                verbalize("pt", U"O evento de 2023-01-30.", only(&Options::numbers)));

  ASSERT_EQUALS(U"Às catorze horas e trinta minutos e cinco segundos, à uma hora e cinco e às três horas da tarde.",
                verbalize("pt", U"Às 14:30:05, à 1h05 e às 15h da tarde.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Pelas vinte e uma horas e trinta, às vinte horas e trinta e um vírgula setenta e um.",
                verbalize("pt", U"Pelas 21.30h, às 20:30 hs e 1.71.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"No dia quinze de setembro, quinta-feira (primeiro de março), três de abril, quinze de março de dois mil e "
      U"vinte e quatro e trinta e um de dezembro de dois mil e vinte e cinco.",
      verbalize("pt", U"No dia 15/9, quinta-feira (1/3), 03/04, 2024.03.15 e 12/31/2025.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"três oitavos, cinco treze avos, um quarto do salário, meia xícara, uma e meia xícara e três barra seis, seis "
      U"barra dois.",
      verbalize("pt", U"3/8, 5/13, 1/4 do salário, 1/2 xícara, 1 1/2 xícara e 3/6, 6/2.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Ligue onze, três três três três, quatro quatro quatro quatro extensão doze, cinco cinco cinco, um "
      U"dois três quatro ou zero oito zero zero, sete seis cinco quatro três dois um; quinhentos a mil.",
      verbalize("pt", U"Ligue 11 3333-4444 ext. 12, 555-1234 ou 0800-7654321; 500-1000."));
  // A spaced code reads its first group digit by digit too, unlike the area code of a phone number
  ASSERT_EQUALS(
      U"A remessa dois zero, quatro quatro sete um, zero zero nove dois foi liberada; ligue para onze, nove "
      U"oito sete seis cinco, quatro três dois um.",
      verbalize("pt", U"A remessa 20 4471 0092 foi liberada; ligue para (11) 98765-4321."));
  ASSERT_EQUALS(
      U"Em dois mil e vinte havia cento e nove mil trezentos e noventa e nove nados vivos, duas irmãs e um "
      U"milhão oitocentos e onze mil seiscentos e cinco reais; ligue através do sete zero sete, dois quatro "
      U"seis, sete zero sete.",
      verbalize("pt", U"Em 2020 havia 109 399 nados vivos, 2 irmãs e R$ 1811605; ligue através do 707 246 707."));
  ASSERT_EQUALS(U"duzentos gramas em trinta minutos e quarenta e cinco segundos, trinta segundos e os anos noventa.",
                verbalize("pt", U"200 g em 30 min e 45 s, 30s e os anos 90s."));

  // Scores: a falling range among words of sport, and slashed pairs among words of sets
  ASSERT_EQUALS(U"O Braga venceu cinco a dois, com parciais de três a seis, seis a dois e sete a seis (oito a seis).",
                verbalize("pt", U"O Braga venceu 5-2, com parciais de 3/6, 6/2 e 7/6 (8/6).", only(&Options::numbers)));

  ASSERT_EQUALS(U"Aos seis minutos do segundo tempo, em oito de abril.",
                verbalize("pt", U"Aos 6′ do segundo tempo, em 08 de abril.", only(&Options::numbers)));

  // A year and a postal code take no gender; a decimal before a unit reads masculine and counts the plural
  ASSERT_EQUALS(
      U"De mil novecentos e quatro a mil novecentos e quarenta e nove, Linguateca dois mil e sete (Faculdade), "
      U"duzentos e cinquenta motoristas, um vírgula noventa e cinco metro e mil e duzentos-oitocentos e setenta e um "
      U"Lisboa.",
      verbalize("pt", U"De 1904 a 1949, Linguateca 2007 (Faculdade), 250 motoristas, 1,95 m e 1200-871 Lisboa.",
                only(&Options::numbers)));

  // A month as a word in a numeric date, which needs no year then, and letters touching a date with a full year
  ASSERT_EQUALS(
      U"Em vinte e três de agosto de dois mil e treze e Amora primeiro de setembro de dois mil e quinze a "
      U"(dezenove de agosto).",
      verbalize("pt", U"Em 23/Ago/2013 e Amora01/09/2015 a (19.ago)."));

  // Feet and inches by a word of height
  ASSERT_EQUALS(U"Ele mede cinco pés e uma polegada.", verbalize("pt", U"Ele mede 5'1\".", only(&Options::numbers)));

  // km between two amounts is the unit of the first; an ISBN at the end of the text
  ASSERT_EQUALS(U"Ele correu cinco quilômetros trezentos metros.", verbalize("pt", U"Ele correu 5 km 300 m."));
  ASSERT_EQUALS(U"ISBN zero, zero zero, sete um quatro oito sete quatro, sete", verbalize("pt", U"ISBN 0-00-714874-7"));
  // Ranges read "a" also across a digit, of decimals, and of amounts
  ASSERT_EQUALS(U"cinco a dez por cento, zero a cem, um vírgula cinco a dois vírgula cinco",
                verbalize("pt", U"5-10%, 0-100, 1,5-2,5"));
  // A year and its month
  ASSERT_EQUALS(U"maio de dois mil e vinte", verbalize("pt", U"2020-05"));

  return true;
}

// A minus glued to a currency before the amount
REGISTER_TEST(numbers_pt_signed_prefixed_money_test) {
  ASSERT_EQUALS(U"menos cinquenta reais", verbalize("pt", U"-R$ 50"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: vinte e três de setembro, dois terços.", verbalize("pt", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node vinte ponto onze, versão dois ponto quatro, v dois ponto quatro ponto um.",
                verbalize("pt", U"Node 20.11, versão 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_pt_symbol_test) {
  // A minus sign between numbers is a minus, never a range
  ASSERT_EQUALS(U"sete menos três igual a quatro, e dez menos dois", verbalize("pt", U"7 − 3 = 4, e 10−2"));
  // ÷ reads as division
  ASSERT_EQUALS(U"Divida quarenta e oito dividido por seis.", verbalize("pt", U"Divida 48 ÷ 6."));
  // A comparison sign after a name
  ASSERT_EQUALS(U"x maior que cinco", verbalize("pt", U"x > 5"));
  // ¢ reads as centavos; M€ as millions of euros
  ASSERT_EQUALS(U"cinquenta centavos, três vírgula cinco milhões de euros", verbalize("pt", U"50¢, 3,5 M€"));
  return true;
}

REGISTER_TEST(numbers_pt_number_sign_test) {
  // # before a number reads as número; nº before a code too
  ASSERT_EQUALS(
      U"A issue número quinze e o item número A doze. O número de referência é quatro mil quatrocentos e setenta e um.",
      verbalize("pt", U"A issue #15 e o item nº A12. O nº de ref. é 4471."));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_pt_code_test) {
  ASSERT_EQUALS(U"CLM, zero quatro, oito mil oitocentos e doze", verbalize("pt", U"CLM-04-8812"));
  ASSERT_EQUALS(U"MB, onze, quatro mil oitocentos e vinte", verbalize("pt", U"MB-11-4820"));
  ASSERT_EQUALS(U"dois mil e vinte e seis, cento e dezoito, quatro mil quatrocentos e nove",
                verbalize("pt", U"2026-118-4409"));
  ASSERT_EQUALS(U"número dois mil e vinte e seis, setenta e sete", verbalize("pt", U"nº 2026-77"));
  ASSERT_EQUALS(U"dez a quinze", verbalize("pt", U"10-15"));
  return true;
}

// Ranges of ordinals, and del ... al
REGISTER_TEST(numbers_pt_ordinal_range_test) {
  ASSERT_EQUALS(U"Os alunos do primeiro a terceiro ano entram.", verbalize("pt", U"Os alunos do 1.º-3.º ano entram."));
  ASSERT_EQUALS(U"da primeira a terceira série", verbalize("pt", U"da 1.ª-3.ª série"));
  return true;
}

// A range of whole hours written with h
REGISTER_TEST(numbers_pt_hour_range_test) {
  ASSERT_EQUALS(U"Digite o código quatro F oito h dois Q.", verbalize("pt", U"Digite o código 4F-8h-2Q."));
  ASSERT_EQUALS(U"Funcionamos das nove às dezessete horas, de segunda a sexta.",
                verbalize("pt", U"Funcionamos 9-17h, de segunda a sexta."));
  ASSERT_EQUALS(U"Aberto das nove às dezessete horas.", verbalize("pt", U"Aberto 9h-17h."));
  ASSERT_EQUALS(U"Ligue entre as nove e as dezessete horas para confirmar.",
                verbalize("pt", U"Ligue entre 9h-17h para confirmar."));
  ASSERT_EQUALS(U"Turno das treze à uma hora", verbalize("pt", U"Turno 13h-1h"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_pt_duration_test) {
  ASSERT_EQUALS(U"A ligação durou um minuto e quarenta e dois segundos.", verbalize("pt", U"A ligação durou 1:42."));
  ASSERT_EQUALS(U"A gravação tem quarenta e oito minutos e doze segundos de duração.",
                verbalize("pt", U"A gravação tem 48:12 de duração."));
  ASSERT_EQUALS(U"às uma hora e quarenta e dois", verbalize("pt", U"às 1:42"));
  return true;
}

// Street, title, unit, reference, and weekday abbreviations
REGISTER_TEST(numbers_pt_abbreviation_test) {
  ASSERT_EQUALS(
      U"O senhor e a senhora Clarke, aproximadamente vinte, o departamento de RH, o Professor Nguyen, Santo Amaro",
      verbalize("pt", U"O Sr. e a Sra. Clarke, aprox. 20, o depto. de RH, o Prof. Nguyen, Sto. Amaro"));
  ASSERT_EQUALS(
      U"isto é, o Monte Everest, no terceiro andar, o sargento Harris, o comandante Lewis, o volume dois, a figura "
      U"três, a referência.",
      verbalize("pt", U"i.e., o Mte. Everest, no 3º and., o Sgt. Harris, o Cmte. Lewis, o vol. 2, a fig. 3, a ref."));
  ASSERT_EQUALS(U"A carga máxima, duas colheres de chá e uma colher de sopa",
                verbalize("pt", U"A carga máx., 2 col. (chá) e 1 col. (sopa)"));
  ASSERT_EQUALS(U"Entregas de segunda a sexta, até sexta-feira.", verbalize("pt", U"Entregas seg.-sex., até sex."));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_pt_compass_test) {
  ASSERT_EQUALS(U"o meridiano trinta e cinco graus oeste, nove graus leste",
                verbalize("pt", U"o meridiano 35° O, 9° L"));
  return true;
}

// US$ without a number
REGISTER_TEST(numbers_pt_dollar_test) {
  ASSERT_EQUALS(U"milhões de dólares, quinze dólares", verbalize("pt", U"milhões de US$, US$ 15"));
  return true;
}

// Every weekday abbreviation alone, beside another weekday, after a preposition, or before a date
REGISTER_TEST(numbers_pt_weekday_test) {
  ASSERT_EQUALS(U"Entregas de segunda a sexta, fechado sábado e domingo.",
                verbalize("pt", U"Entregas seg.-sex., fechado sáb. e dom."));
  return true;
}

// Md€, a masculine number after número, R. and Prof. after a feminine article, Cel., and an hour range after "das"
REGISTER_TEST(numbers_pt_probe_fixes_test) {
  ASSERT_EQUALS(U"dois bilhões de euros", verbalize("pt", U"2 Md€"));
  ASSERT_EQUALS(U"O processo número dois mil e quarenta e um continua",
                verbalize("pt", U"O processo n.º 2041 continua"));
  ASSERT_EQUALS(U"na Rua Augusta, João R. Silva", verbalize("pt", U"na R. Augusta, João R. Silva"));
  ASSERT_EQUALS(U"A Professora Silva e o Professor Lima", verbalize("pt", U"A Prof. Silva e o Prof. Lima"));
  ASSERT_EQUALS(U"O coronel Andrade", verbalize("pt", U"O Cel. Andrade"));
  ASSERT_EQUALS(U"das nove às dezessete horas", verbalize("pt", U"das 9h-17h"));
  return true;
}

} // namespace verbalis::test
