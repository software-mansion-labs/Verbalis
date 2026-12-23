#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// Spanish readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_es_test) {
  // Review of #12: DC is no numeral, 6s after a name is a letter, a range of grouped numbers
  ASSERT_EQUALS(
      U"Entre mil quinientos y dos mil quinientos euros, pero llame al uno dos tres cuatro cinco seis siete ocho.",
      verbalize("es", U"Entre 1500-2500 euros, pero llame al 1234-5678."));
  ASSERT_EQUALS(U"En Washington DC compré un iPhone seis ese, los sietes y los seis, para mil a dos mil personas.",
                verbalize("es", U"En Washington DC compré un iPhone 6s, los 7s y los 6s, para 1.000-2.000 personas."));

  ASSERT_EQUALS(U"La Ley dos de dos mil dieciocho entró en vigor el catorce de julio de dos mil veintitrés.",
                verbalize("es", U"La Ley 2/2018 entró en vigor el 14/07/2023.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Llame al seis cero cero uno dos tres cuatro cinco seis o al nueve uno dos tres cuatro cinco seis siete ocho.",
      verbalize("es", U"Llame al 600-123-456 o al 912-345-678.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Tiene veintiún años y treinta y una personas, una casa y veintiuna mesas.",
                verbalize("es", U"Tiene 21 años y 31 personas, 1 casa y 21 mesas.", only(&Options::numbers)));
  ASSERT_EQUALS(U"A las dieciocho y media o a las nueve y cuarto, pero uno punto trece metros.",
                verbalize("es", U"A las 18:30 o a las 9.15, pero 1.13 metros.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Cuesta cinco dólares con cincuenta o tres euros con noventa y nueve y una libra, son cinco mil dólares.",
      verbalize("es", U"Cuesta $5,50 o 3,99 € y 1 £, son $5.000 dólares.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ganó tres millones de euros y dos mil quinientos millones.",
                verbalize("es", U"Ganó 3 millones de euros y 2.500 millones.", only(&Options::numbers)));
  ASSERT_EQUALS(U"La CD del gremio y Resident Evil ocho.",
                verbalize("es", U"La CD del gremio y Resident Evil VIII.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Tiene diez mil seguidores y una tarjeta cuatro K.",
                verbalize("es", U"Tiene 10k seguidores y una tarjeta 4K.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Mide un kilómetro y veintiún kilómetros, uno coma cinco kilogramos de harina, una hectárea.",
                verbalize("es", U"Mide 1 km y 21 km, 1,5 kg de harina, 1 ha.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Llegó primero y segunda, el tercer puesto y el primer día, la quinta.",
                verbalize("es", U"Llegó 1º y 2ª, el 3er puesto y el 1er día, la 5ta.", only(&Options::numbers)));
  ASSERT_EQUALS(U"El tercer día.", verbalize("es", U"El 3.º día.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Quedó cuarto en la primera ronda, el primer día, y vigesimoprimero en la decimotercera.",
      verbalize("es", U"Quedó 4.º en la 1.ª ronda, el 1.er día, y 21.º en la 13.ª.", only(&Options::numbers)));
  // ° is an ordinal by its article or noun, else degrees
  ASSERT_EQUALS(
      U"El segundo lugar, la sexta fecha, primer piso, el trigésimo tercer Campeonato, a treinta grados y "
      U"dieciocho°cincuenta y dos'.",
      verbalize("es", U"El 2° lugar, la 6° fecha, 1° piso, el 33°Campeonato, a 30° y 18°52'.",
                only(&Options::numbers)));
  ASSERT_EQUALS(U"Abre de nueve de la mañana a diecinueve horas y cierra a las cinco y dos de la tarde.",
                verbalize("es", U"Abre de 9 a. m. a 19 h y cierra a las 5:02 p. m.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Costó cincuenta y cinco centavos y tres billones de dólares.",
                verbalize("es", U"Costó $0,55 y US$3 billones.", only(&Options::numbers)));
  ASSERT_EQUALS(U"En los ochenta y los noventa hubo cambios.",
                verbalize("es", U"En los 80s y los 90's hubo cambios.", only(&Options::numbers)));
  ASSERT_EQUALS(U"La versión tres punto ocho punto diez y el resultado dos a uno, el marcador tres a dos.",
                verbalize("es", U"La versión 3.8.10 y el resultado 2-1, el marcador 3:2.", only(&Options::numbers)));
  ASSERT_EQUALS(U"En el minuto noventa más seis y dos más dos.",
                verbalize("es", U"En el minuto 90+6 y 2 + 2.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Alcanzó mil novecientos ochenta coma seis millones de dólares.",
                verbalize("es", U"Alcanzó 1.980,6 millones de dólares.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Son las una y cinco y la una.", verbalize("es", U"Son las 1:05 y la 1.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Pagó mil doscientos treinta y cuatro euros con cincuenta y seis por dos libros.",
                verbalize("es", U"Pagó 1.234,56 € por 2 libros.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Son ochocientas sesenta mil personas y cinco mil dos coma uno tres dos.",
                verbalize("es", U"Son 860 000 personas y 5.002,132.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Cuesta diez dólares, diez centavos, un euro con cinco céntimos y un millón de pesos.",
                verbalize("es", U"Cuesta $10,00, $0,1, 1,05 € y $1.000.000 pesos.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Pagó veintiún córdobas, dos dólares estadounidenses y cincuenta quetzales, en el Q tres.",
                verbalize("es", U"Pagó 21 NIO, USD 2 y Q50, en el Q3.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Añade media taza, dos tercios de la harina, un dieciseisavo y cinco sextas partes.",
                verbalize("es", U"Añade 1/2 taza, 2/3 de la harina, 1/16 y 5/6 partes.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Recorrió medio kilómetro, un metro y medio, menos dos y un tercio y tres octavos de pulgada.",
                verbalize("es", U"Recorrió 1/2 km, 1 1/2 m, -2 1/3 y 3/8\".", only(&Options::numbers)));
  ASSERT_EQUALS(U"Juegan el quince de junio y del tres de mayo al siete de mayo, abierto veinticuatro siete.",
                verbalize("es", U"Juegan el 15/06 y del 3/5 al 7/5, abierto 24/7.", only(&Options::numbers)));
  ASSERT_EQUALS(U"un millonésimo, un dosmilésimo, uno sobre ciento uno y la tesis ciento diecisiete/dos mil cuatro.",
                verbalize("es", U"1/1.000.000, 1/2000, 1/101 y la tesis 117/2004.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Hizo nueve coma cinco segundos a ciento veinte kilómetros por hora y menos ocho grados centígrados.",
                verbalize("es", U"Hizo 9,5 s a 120 kph y -8° c.", only(&Options::numbers)));

  // A rising range is "a"; a falling or tied one only among words of sport, else it keeps its hyphen
  ASSERT_EQUALS(U"Argentina ganó dos a cero y empató uno a uno; vivió diez a diecisiete años.",
                verbalize("es", U"Argentina ganó 2-0 y empató 1-1; vivió 10-17 años.", only(&Options::numbers)));
  ASSERT_EQUALS(U"la temporada dos mil once a dos mil doce, el decreto ciento nueve-veintidós",
                verbalize("es", U"la temporada 2011-12, el decreto 109-22", only(&Options::numbers)));

  // A hyphen after a word joins it to the number; a minus needs no word before it, or a time zone: GMT -4
  ASSERT_EQUALS(U"Viajó por Portugal -dos mil quince a dos mil diecisiete-, con COVID -diecinueve y GMT menos cuatro.",
                verbalize("es", U"Viajó por Portugal -2015 a 2017-, con COVID -19 y GMT -4.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Fue el cinco de mayo, detenido durante más de diez minutos, gol (treinta y seis minutos PT).",
      verbalize("es", U"Fue el 05 de mayo, detenido durante más de 10', gol (36' PT).", only(&Options::numbers)));

  // The noun after a second number sets the gender; a year, a numbered item, or a bracket takes none
  ASSERT_EQUALS(
      U"Para cuatrocientas y quinientas entrevistas, doscientos dias; en mil novecientos setenta y uno publicó, Arte "
      U"número uno (ESEA).",
      verbalize("es", U"Para 400 y 500 entrevistas, 200 dias; en 1971 publicó, Arte número 1 (ESEA).",
                only(&Options::numbers)));

  // Feet and inches by a word of height
  ASSERT_EQUALS(U"Mide cinco pies y una pulgada.", verbalize("es", U"Mide 5'1\".", only(&Options::numbers)));

  // "ha" before an irregular participle is the verb, not hectares
  ASSERT_EQUALS(U"En dos mil veinte ha hecho historia.", verbalize("es", U"En 2020 ha hecho historia."));

  return true;
}

// A range of percentages is "a", as 5-10 %
REGISTER_TEST(numbers_es_percent_range_test) {
  ASSERT_EQUALS(U"cincuenta por ciento a setenta por ciento", verbalize("es", U"50%-70%"));
  return true;
}

// A range of clock times reads "a"
REGISTER_TEST(numbers_es_time_range_test) {
  ASSERT_EQUALS(U"Abierto de ocho a dieciséis y media.", verbalize("es", U"Abierto de 8:00-16:30."));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year
  ASSERT_EQUALS(U"A: veintitrés de septiembre, dos tercios.", verbalize("es", U"A: 23/09, 2/3."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node veinte punto once, versión dos punto cuatro, v dos punto cuatro punto uno.",
                verbalize("es", U"Node 20.11, versión 2.4, v2.4.1."));
  ASSERT_EQUALS(U"macOS quince punto uno y la v dos punto cuatro punto uno.",
                verbalize("es", U"macOS 15.1 y la v2.4.1."));

  // 677 900 123: a country's own phone number reads as one without a word before it; Code 302 118
  ASSERT_EQUALS(
      U"Su móvil es el seis siete siete nueve cero cero uno dos tres, el total novecientos millones y hay seiscientos "
      U"setenta y siete millones novecientas mil ciento veintitrés personas.",
      verbalize("es", U"Su móvil es el 677 900 123, el total 900 000 000 y hay 677 900 123 personas."));

  // 677 900 123 before a currency or a unit is an amount, not a phone number
  ASSERT_EQUALS(
      U"Costó seiscientos setenta y siete millones novecientos mil ciento veintitrés euros y mide seiscientos setenta "
      U"y siete millones novecientos mil ciento veintitrés kilómetros.",
      verbalize("es", U"Costó 677 900 123 € y mide 677 900 123 km."));

  return true;
}

REGISTER_TEST(numbers_es_symbol_test) {
  // A minus sign between numbers is a minus, never a range
  ASSERT_EQUALS(U"siete menos tres igual a cuatro, y diez menos dos", verbalize("es", U"7 − 3 = 4, y 10−2"));
  // ÷ reads as division
  ASSERT_EQUALS(U"Divide cuarenta y ocho entre seis.", verbalize("es", U"Divide 48 ÷ 6."));
  // A comparison sign after a name
  ASSERT_EQUALS(U"x mayor que cinco", verbalize("es", U"x > 5"));
  // ¢ stays the colón; M€ is millions of euros; US$ after de is dollars
  ASSERT_EQUALS(
      U"cincuenta colones, tres coma cinco millones de euros, un millón de euros, cuatro coma dos millones de dólares",
      verbalize("es", U"50¢, 3,5 M€, 1 M€, 4,2 millones de US$"));
  // + between keys reads más; ending a name, plus
  ASSERT_EQUALS(U"Pulsa Ctrl más C en Google plus.", verbalize("es", U"Pulsa Ctrl+C en Google+."));
  return true;
}

REGISTER_TEST(numbers_es_number_sign_test) {
  // # before a number reads as número
  ASSERT_EQUALS(U"La incidencia número quince", verbalize("es", U"La incidencia #15"));
  return true;
}

REGISTER_TEST(numbers_es_one_test) {
  // 1 before gratis is the pronoun uno
  ASSERT_EQUALS(U"Compra dos, llévate uno gratis.", verbalize("es", U"Compra 2, llévate 1 gratis."));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_es_code_test) {
  ASSERT_EQUALS(
      U"Código uno Z, nueve nueve nueve, AA uno, cero uno, dos tres cuatro cinco, seis siete ocho cuatro y envío dos "
      U"cero, cuatro cuatro siete uno, cero cero nueve dos.",
      verbalize("es", U"Código 1Z 999 AA1 01 2345 6784 y envío 20 4471 0092."));
  ASSERT_EQUALS(U"CS, dos mil veintiséis, cero ocho uno tres", verbalize("es", U"CS-2026-0813"));
  ASSERT_EQUALS(U"dos cero dos seis uno uno ocho cuatro cuatro cero nueve", verbalize("es", U"2026-118-4409"));
  ASSERT_EQUALS(U"El caso número dos mil veintiséis, setenta y siete", verbalize("es", U"El caso #2026-77"));
  ASSERT_EQUALS(U"diez a quince", verbalize("es", U"10-15"));
  return true;
}

// Ranges of ordinals, and del ... al
REGISTER_TEST(numbers_es_ordinal_range_test) {
  ASSERT_EQUALS(U"La exposición va del tres al diecisiete de noviembre.",
                verbalize("es", U"La exposición va del 3-17 de noviembre."));
  ASSERT_EQUALS(U"Los alumnos de primero a tercero de ESO entran.",
                verbalize("es", U"Los alumnos de 1.º-3.º de ESO entran."));
  ASSERT_EQUALS(U"la primera a tercera planta", verbalize("es", U"la 1.ª-3.ª planta"));
  return true;
}

// A range of whole hours written with h
REGISTER_TEST(numbers_es_hour_range_test) {
  ASSERT_EQUALS(U"Introduce el código cuatro F ocho h dos Q.", verbalize("es", U"Introduce el código 4F-8h-2Q."));
  ASSERT_EQUALS(U"Abierto de nueve a diecisiete horas.", verbalize("es", U"Abierto 9h-17h."));
  ASSERT_EQUALS(U"Llame entre las nueve y las diecisiete horas.", verbalize("es", U"Llame entre 9-17h."));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_es_duration_test) {
  ASSERT_EQUALS(U"La llamada duró un minuto cuarenta y dos segundos.", verbalize("es", U"La llamada duró 1:42."));
  ASSERT_EQUALS(U"La grabación dura cuarenta y ocho minutos doce segundos.",
                verbalize("es", U"La grabación dura 48:12."));
  ASSERT_EQUALS(U"a las una y cuarenta y dos", verbalize("es", U"a las 1:42"));
  ASSERT_EQUALS(U"ganó dos a uno", verbalize("es", U"ganó 2:1"));
  return true;
}

// Street, title, unit, reference, and weekday abbreviations
REGISTER_TEST(numbers_es_abbreviation_test) {
  ASSERT_EQUALS(
      U"Usa dos cucharaditas en la calle Mayor, departamento de recursos humanos, Santa Eulalia, el monte Everest",
      verbalize("es", U"Usa 2 cdtas. en la c/ Mayor, dpto. de RR. HH., Sta. Eulalia, el Mte. Everest"));
  ASSERT_EQUALS(
      U"es decir el sargento Harris, el comandante Lewis, el paseo de Gracia, el volumen dos, la figura tres, la "
      U"referencia.",
      verbalize("es", U"i. e. el Sgto. Harris, el Cmte. Lewis, el P.º de Gracia, el vol. 2, la fig. 3, la ref."));
  ASSERT_EQUALS(U"La carga máxima y el peso máximo.", verbalize("es", U"La carga máx. y el peso máx."));
  ASSERT_EQUALS(U"Reparto de lunes a viernes, hasta el viernes, recurrir al mar.",
                verbalize("es", U"Reparto lun.-vie., hasta el vie., recurrir al mar."));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_es_compass_test) {
  ASSERT_EQUALS(U"a treinta y cinco grados oeste y doce grados sur", verbalize("es", U"a 35° O y 12° S"));
  return true;
}

// US$ without a number
REGISTER_TEST(numbers_es_dollar_test) {
  ASSERT_EQUALS(U"millones de dólares, quince dólares", verbalize("es", U"millones de US$, US$ 15"));
  return true;
}

// Every weekday abbreviation alone, beside another weekday, after a preposition, or before a date
REGISTER_TEST(numbers_es_weekday_test) {
  ASSERT_EQUALS(U"Abierto de lunes a viernes, cerrado sábado y domingo.",
                verbalize("es", U"Abierto lun.-vie., cerrado sáb. y dom."));
  ASSERT_EQUALS(U"Abierto miércoles y jueves.", verbalize("es", U"Abierto mié. y jue."));
  ASSERT_EQUALS(U"Vive cerca del mar. Lun. a vie.", verbalize("es", U"Vive cerca del mar. Lun. a vie."));
  return true;
}

// ¢ by the country of the text, Md€, av. before "de", a feminine Prof., and an hour range after "de"
REGISTER_TEST(numbers_es_probe_fixes_test) {
  ASSERT_EQUALS(U"cincuenta centavos en Miami, un centavo en Estados Unidos.",
                verbalize("es", U"50¢ en Miami, 1¢ en EE. UU."));
  ASSERT_EQUALS(U"cincuenta colones en San José", verbalize("es", U"50¢ en San José"));
  ASSERT_EQUALS(U"cincuenta colones en Miami y en Costa Rica", verbalize("es", U"50¢ en Miami y en Costa Rica"));
  ASSERT_EQUALS(U"dos mil millones de euros, un millardo de euros", verbalize("es", U"2 Md€, 1 Md€"));
  ASSERT_EQUALS(U"la avenida de la Constitución", verbalize("es", U"la av. de la Constitución"));
  ASSERT_EQUALS(U"La profesora Silva y el profesor Gómez", verbalize("es", U"La Prof. Silva y el Prof. Gómez"));
  ASSERT_EQUALS(U"de nueve a diecisiete horas", verbalize("es", U"de 9h-17h"));
  return true;
}

} // namespace verbalis::test
