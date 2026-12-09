#include "test.h"
#include "verbalize.h"

#include <verbalis/numbers/scanning.h>

namespace verbalis::test {

// Phone numbers: international ones (+48 ...) in every language, and each language's own formats.
// Formats written with spaces are counts unless a word says they are phone numbers (Kup 600 123 456 jabłek).
REGISTER_TEST(numbers_phone_test) {
  ASSERT_EQUALS(
      U"Call five five five, one two three, four five six seven, five five five, one two three, four five six seven or "
      U"five five five, one two three, four five six seven.",
      verbalize("en-us", U"Call (555) 123-4567, 555.123.4567 or 555 123 4567.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Call plus one five five five, one two three, four five six seven or plus forty-four zero, two zero, seven nine "
      U"four six, zero nine five eight.",
      verbalize("en-us", U"Call +1 555 123 4567 or +44 (0)20 7946 0958.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Call zero two zero seven, nine four six, zero zero one eight now.",
                verbalize("en-gb", U"Call 0207 946 0018 now.", only(&Options::numbers)));

  ASSERT_EQUALS(
      U"Zadzwoń na plus czterdzieści osiem sześćset sto dwadzieścia trzy czterysta pięćdziesiąt sześć lub dwadzieścia "
      U"dwa sto dwadzieścia trzy czterdzieści pięć sześćdziesiąt siedem.",
      verbalize("pl", U"Zadzwoń na +48 600 123 456 lub 22 123 45 67.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Infolinia: dwadzieścia dwa sto dwadzieścia trzy czterdzieści pięć sześćdziesiąt siedem, telefony sześćdziesiąt "
      U"osiem trzysta dwadzieścia cztery dwadzieścia dwa pięćdziesiąt pięć lub osiemset jeden trzysta dwadzieścia "
      U"siedem czterysta sześćdziesiąt dwa.",
      verbalize("pl", U"Infolinia: 22 123 45 67, telefony 68-324-22-55 lub 801-327-462.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Kup sześćset milionów sto dwadzieścia trzy tysiące czterysta pięćdziesiąt sześć jabłek.",
                verbalize("pl", U"Kup 600 123 456 jabłek.", only(&Options::numbers)));

  ASSERT_EQUALS(U"Appelez le plus trente-trois six douze trente-quatre cinquante-six soixante-dix-huit.",
                verbalize("fr", U"Appelez le +33 6 12 34 56 78.", only(&Options::numbers)));

  ASSERT_EQUALS(
      U"Llame al seis cero cero uno dos tres cuatro cinco seis o al más treinta y cuatro nueve uno dos tres cuatro "
      U"cinco seis siete ocho.",
      verbalize("es", U"Llame al 600 123 456 o al +34 912 345 678.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Son seiscientos millones ciento veintitrés mil cuatrocientos cincuenta y seis euros.",
                verbalize("es", U"Son 600 123 456 euros.", only(&Options::numbers)));

  ASSERT_EQUALS(
      U"Chiama il tre tre tre uno due tre quattro cinque sei sette o il zero sei uno due tre quattro cinque sei sette "
      U"otto.",
      verbalize("it", U"Chiama il 333 1234567 o il 06 1234 5678.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Chiama il più trentanove tre tre tre uno due tre quattro cinque sei sette.",
                verbalize("it", U"Chiama il +39 333 123 4567.", only(&Options::numbers)));

  ASSERT_EQUALS(
      U"Ligue para onze, nove oito sete seis cinco, quatro três dois um ou mais cinquenta e cinco um um, nove oito "
      U"sete seis cinco, quatro três dois um.",
      verbalize("pt", U"Ligue para (11) 98765-4321 ou +55 11 98765-4321.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Ligue para dois um três, quatro cinco seis, sete oito nove.",
                verbalize("pt", U"Ligue para 213 456 789.", only(&Options::numbers)));

  ASSERT_EQUALS(U"Telefon: plus neunundvierzig drei null eins zwei drei vier fünf sechs sieben.",
                verbalize("de", U"Telefon: +49 30 1234567.", only(&Options::numbers)));

  return true;
}

// parse_value reads ASCII digits only: anything else is no value, not garbage
REGISTER_TEST(parse_value_test) {
  ASSERT_EQUALS(uint64_t{188}, numbers::parse_value(U"188").value_or(0));
  ASSERT_EQUALS(false, numbers::parse_value(U"18,8").has_value());
  ASSERT_EQUALS(false, numbers::parse_value(U"\u0661\u0662").has_value());
  ASSERT_EQUALS(false, numbers::parse_value(U"").has_value());
  return true;
}

// A leading zero and groups after spaces, or a plus and groups, make a phone number in every language, read as the
// language reads one; never the rest of a number grouped by spaces
REGISTER_TEST(spaced_phone_test) {
  ASSERT_EQUALS(U"Volejte nula osm set sto dvacet tři čtyři sta padesát šest, ne miliarda.",
                verbalize("cs", U"Volejte 0800 123 456, ne 1 000 000 000."));
  ASSERT_EQUALS(U"Dzwoń zero osiem zero zero sto dwadzieścia trzy czterysta pięćdziesiąt sześć.",
                verbalize("pl", U"Dzwoń 0800 123 456."));
  ASSERT_EQUALS(U"nul acht nul nul een twee drie vier vijf zes", verbalize("nl", U"0800 123 456"));
  ASSERT_EQUALS(U"ゼロ八ゼロゼロの一二三の四五六", verbalize("ja", U"0800 123 456"));
  ASSERT_EQUALS(U"プラス四八の一二三の四五六の七八九", verbalize("ja", U"+48 123 456 789"));
  ASSERT_EQUALS(U"零八零零 一二三 四五六", verbalize("zh", U"0800 123 456"));
  ASSERT_EQUALS(U"加四八 一二三 四五六 七八九", verbalize("zh", U"+48 123 456 789"));
  ASSERT_EQUALS(U"plus neljä kahdeksan yksi kaksi kolme neljä viisi kuusi seitsemän kahdeksan yhdeksän",
                verbalize("fi", U"+48 123 456 789"));
  return true;
}

} // namespace verbalis::test
