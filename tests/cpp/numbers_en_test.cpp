#include "test.h"
#include "verbalize.h"

namespace verbalis::test {

// English readings follow the Echo verbalizer; ISO dates are read by Verbalis only.
REGISTER_TEST(numbers_en_test) {

  // Race times, plural units before an adverb, and four-digit seasons
  ASSERT_EQUALS(
      U"won in one minute three point nine one seconds, sixty million dollars annually, twenty kilometers "
      U"northwest, a three million dollar settlement, the twenty twenty-four to twenty-five budget",
      verbalize("en-us",
                U"won in 1:03.91, $60 million annually, 20 km northwest, a $3 million settlement, the 2024-25 "
                U"budget"));
  ASSERT_EQUALS(U"The meeting is at ten thirty, about twenty to twenty-five minutes.",
                verbalize("en-us", U"The meeting is at 10:30, about 20-25 minutes.", only(&Options::numbers)));
  ASSERT_EQUALS(U"He was born on March third, nineteen ninety, and paid one point five million dollars.",
                verbalize("en-us", U"He was born on March 3, 1990, and paid $1.5 million.", only(&Options::numbers)));
  ASSERT_EQUALS(U"About one thousand nine hundred ninety-nine people, a five dollar bill and SCP six oh six's.",
                verbalize("en-us", U"About 1999 people, a $5 bill and SCP-606's.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"It costs four dollars and ninety-nine cents or ninety-nine cents, maybe fifteen euros or fifty dollars.",
      verbalize("en-us", U"It costs $4.99 or 99 cents, maybe €15 or 50$.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"The twenty-first century began in two thousand one; the nineteen nineties and eighties were fun.",
      verbalize("en-us", U"The 21st century began in 2001; the 1990s and '80s were fun.", only(&Options::numbers)));
  ASSERT_EQUALS(U"A seventy-five millimeter gun fired three rounds at seven p.m., ten to fifteen kilometers away.",
                verbalize("en-us", U"A 75mm gun fired 3 rounds at 7pm, 10-15 km away.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Version three point eight point ten runs on ten dot zero dot zero dot fifty-one with nineteen twenty by ten "
      U"eighty screens.",
      verbalize("en-us", U"Version 3.8.10 runs on 10.0.0.51 with 1920x1080 screens.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Call one five five five, one two three, four five six seven or five five five, one two three four now.",
      verbalize("en-us", U"Call 1-555-123-4567 or 555-1234 now.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"Temperatures of minus five degrees Celsius, twenty percent humidity and one half of the three/seven votes.",
      verbalize("en-us", U"Temperatures of -5 °C, 20% humidity and 1/2 of the 3/7 votes.", only(&Options::numbers)));
  // Review of #12: 911 is the emergency number only around a call; NE is Nebraska before a ZIP code
  ASSERT_EQUALS(U"Called nine one one about nine hundred eleven people in Omaha, Nebraska six eight one zero two.",
                verbalize("en-us", U"Called 911 about 911 people in Omaha, NE 68102."));
  ASSERT_EQUALS(U"The score was two to one and five minus three equals two.",
                verbalize("en-us", U"The score was 2:1 and 5 - 3 equals 2.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Dustin May (six to six) works twenty-four-seven; they won twenty-four to seven.",
                verbalize("en-us", U"Dustin May (6-6) works 24-7; they won 24-7.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"MP three, COVID nineteen, F sixteens and H two sixty-four are codes; a twenty-one-year-old won.",
      verbalize("en-us", U"MP3, COVID-19, F-16s and H.264 are codes; a 21-year-old won.", only(&Options::numbers)));
  ASSERT_EQUALS(U"It's one thirteen not one thirteen, and two plus two.",
                verbalize("en-us", U"It's 1.13 not 1:13, and 2 + 2.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"On the twenty-seventh of March twenty twenty-six and the twenty-seventh of March twenty twenty-six we met.",
      verbalize("en-us", U"On 2026-03-27 and 27.03.2026 we met.", only(&Options::numbers)));
  ASSERT_EQUALS(U"We counted one million people and point five of them.",
                verbalize("en-us", U"We counted 1,000,000 people and .5 of them.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"It costs one cent, twenty dollars per month, fifty cents per hour and twenty dollars and fifty cents.",
      verbalize("en-us", U"It costs $.01, $20/mo, $0.5/hr and $20.5.", only(&Options::numbers)));
  ASSERT_EQUALS(
      U"It is thirty billion yen, seven point four five million pounds and seventy-six point three trillion US "
      U"dollars.",
      verbalize("en-us", U"It is ¥30b, £7.45m and US$76.3 trillion.", only(&Options::numbers)));
  ASSERT_EQUALS(U"Open two p.m. to five p.m., two percent to ten percent, fifty dollars to one hundred dollars.",
                verbalize("en-us", U"Open 2pm-5pm, 2%-10%, $50-$100.", only(&Options::numbers)));
  ASSERT_EQUALS(U"five percent minus three percent equals two percent", verbalize("en-us", U"5% - 3% = 2%"));
  ASSERT_EQUALS(U"five percent minus three percent minus one percent equals one percent",
                verbalize("en-us", U"5% - 3% - 1% = 1%"));
  ASSERT_EQUALS(U"So one minus two equals five, two times eight is sixteen, and apt five b is three meters tall.",
                verbalize("en-us", U"So 1-2=5, 2*8 is 16, and apt 5b is 3 m tall."));
  ASSERT_EQUALS(
      U"On the twenty-fifth of july twenty twelve, January fifteenth, the third of July twenty sixteen and in the "
      U"second quarter of twenty-two.",
      verbalize("en-us", U"On 25 july 2012, jan. 15, 2016/07/03 and in 2Q22."));
  ASSERT_EQUALS(U"The one thousandth fan, one quarter, nineteen sixties to eighties and three forty AD.",
                verbalize("en-us", U"The 1,000th fan, 1/4th, 1960s-80s and 340 AD."));
  ASSERT_EQUALS(
      U"For ten to thirty seconds, five minus three equals two, and ten thousand one hundred eleven residents.",
      verbalize("en-us", U"For 10 - 30 seconds, 5 - 3 = 2, and 10111 residents."));
  ASSERT_EQUALS(U"The four K screen and five hundred thousand fans, three billion dollars.",
                verbalize("en-us", U"The 4K screen and 500k fans, 3 bn dollars.", only(&Options::numbers)));

  // A range rising across a digit before a plural noun, or of days; bowling figures keep "-"
  ASSERT_EQUALS(U"Children aged one to fifty-nine months, July fifth to twelfth, but he took three-fifty-three.",
                verbalize("en", U"Children aged 1-59 months, July 5-12, but he took 3-53.", only(&Options::numbers)));

  // Prime marks: feet and inches, unless a quotation closes
  ASSERT_EQUALS(
      U"He is five feet nine inches tall, the room is twenty-six feet eight inches by seventeen feet five "
      U"inches, fly over four hundred feet, not 'Hera Pheri three'.",
      verbalize("en-us", U"He is 5'9\" tall, the room is 26'8 x 17'5, fly over 400', not 'Hera Pheri 3'.",
                only(&Options::numbers)));

  ASSERT_EQUALS(
      U"The garage is nineteen feet seven inches by nineteen feet seven inches, an approximately sixty percent share.",
      verbalize("en", U"The garage is 19’07” x 19’07”, a ~60% share."));
  ASSERT_EQUALS(U"The time was one minute twenty-three point four five seconds.",
                verbalize("en", U"The time was 1'23\"45."));
  ASSERT_EQUALS(U"\"I'm five feet five inches\", she said.",
                verbalize("en-us", U"\"I'm 5'5\"\", she said.", only(&Options::numbers)));

  // A dotted date with a two-digit year, but not a version
  ASSERT_EQUALS(U"On (the seventeenth of February twenty sixteen), items four point two point sixteen.",
                verbalize("en-us", U"On (17.02.16), items 4.2.16."));

  // A slashed date's two-digit year below 30 is in the 2000s, one from 30 on reads as written
  ASSERT_EQUALS(U"On May fifth twenty nineteen, not December thirty-first ninety-eight.",
                verbalize("en-us", U"On 5/5/19, not 12/31/98."));
  // A time with an h: a clock time, never a score
  ASSERT_EQUALS(U"At ten o'clock, ten o'clock and twelve thirty.", verbalize("en-us", U"At 10:00h, 10.00h and 12h30."));
  // Unit letters: seconds after a decimal only (the 80s is a decade), hours, Fahrenheit; a label and a model stay
  ASSERT_EQUALS(
      U"eleven point zero eight seconds, eight hours, the eighties, minus forty degrees Fahrenheit, b: "
      U"thirty-five h: forty-four, Lexus UX two fifty h",
      verbalize("en-us", U"11.08 s, 8h, the 80s, -40°F, b: 35 h: 44, Lexus UX 250h"));
  ASSERT_EQUALS(U"five minutes thirty seconds, six feet two inches", verbalize("en-us", U"5'30\", 6'2\""));

  // A minus apart from its number, before a currency sign, after one, in an equation, and after a variable
  ASSERT_EQUALS(U"minus ten degrees Celsius", verbalize("en-us", U"- 10 °C"));
  ASSERT_EQUALS(U"Paid minus five euros, not minus five euros; five minus eight equals minus three.",
                verbalize("en-us", U"Paid -€5, not €-5; 5-8=-3."));
  ASSERT_EQUALS(U"x minus one, but A one and F sixteen.", verbalize("en-us", U"x-1, but A-1 and F-16."));

  // A model's code after a name is no range, but two years are
  ASSERT_EQUALS(
      U"A Boeing seven hundred thirty-seven-eight hundred, in the Champions League twenty twenty to twenty "
      U"twenty-one.",
      verbalize("en-us", U"A Boeing 737-800, in the Champions League 2020-2021."));
  // A range of numbers grouped by spaces
  ASSERT_EQUALS(U"one thousand to two thousand", verbalize("en-us", U"1 000-2 000"));
  // A year and its month, but not a code nor a range of years
  ASSERT_EQUALS(
      U"May twenty twenty, thirty-three ten-zero seven and two thousand three to two thousand "
      U"four",
      verbalize("en-us", U"2020-05, 3310-07 and 2003-04"));
  // A short later year with a leading zero or into the next century, and a season after a slash
  ASSERT_EQUALS(
      U"two thousand five to two thousand six, nineteen ninety-nine to two thousand and twenty nineteen to "
      U"twenty twenty",
      verbalize("en-us", U"2005-06, 1999-00 and 2019/20"));
  // A range of amounts, not a phone number
  ASSERT_EQUALS(U"five hundred to one thousand kilometers, five five five, one two three four",
                verbalize("en-us", U"500-1000 km, 555-1234"));

  ASSERT_EQUALS(U"It stretches nine hundred eleven kilometers across the desert.",
                verbalize("en-us", U"It stretches 911 km across the desert."));

  return true;
}

// As the whole text, MIX, CD, and MD are words or letters; IV and MMXXIV are numbers
REGISTER_TEST(numbers_en_roman_letters_test) {
  ASSERT_EQUALS(U"MIX", verbalize("en-us", U"MIX"));
  ASSERT_EQUALS(U"CD", verbalize("en-us", U"CD"));
  ASSERT_EQUALS(U"four", verbalize("en-us", U"IV"));
  ASSERT_EQUALS(U"two thousand twenty-four", verbalize("en-us", U"MMXXIV"));
  return true;
}

// Where a comma is no decimal mark, 1,5 is two numbers; no number has two decimal points, so 2.000.000 is grouped
REGISTER_TEST(numbers_en_other_notation_test) {
  ASSERT_EQUALS(U"one,five", verbalize("en-us", U"1,5"));
  ASSERT_EQUALS(U"two million", verbalize("en-us", U"2.000.000"));
  ASSERT_EQUALS(U"three point eight point ten", verbalize("en-us", U"3.8.10"));
  ASSERT_EQUALS(U"v one point two point three, av one point two three", verbalize("en-us", U"v1.2.3, av1.2.3"));
  return true;
}

// A scientific exponent keeps its minus, but a code and a range of ordinals don't take one
REGISTER_TEST(numbers_en_exponent_test) {
  ASSERT_EQUALS(U"one point five e minus three, model E five, ten e eleven e",
                verbalize("en-us", U"1.5e-3, model E-5, 10e-11e"));
  return true;
}

// A clearly 24-hour time reads with a.m. or p.m.; one up to 12:59 stays as written
REGISTER_TEST(numbers_en_clock_test) {
  ASSERT_EQUALS(U"It leaves at two p.m. and arrives at two thirty p.m.",
                verbalize("en", U"It leaves at 14:00 and arrives at 14:30."));
  ASSERT_EQUALS(U"Open five p.m. to six p.m., at noon, at midnight, at twelve thirty a.m.",
                verbalize("en", U"Open 17:00-18:00, at 12:00, at 00:00, at 00:30"));
  ASSERT_EQUALS(U"at seven o'clock, at nine o'clock, at two thirty, at ten p.m., at twelve o'clock noon",
                verbalize("en", U"at 7:00, at 09:00, at 2:30, at 10:00 p.m., at 12:00 noon"));
  ASSERT_EQUALS(U"at two thirty-eight thirty-three p.m. today", verbalize("en", U"at 14:38:33 today"));
  return true;
}

// An m after hours is minutes, but alone it stays meters
REGISTER_TEST(numbers_en_duration_test) {
  ASSERT_EQUALS(U"one hour five minutes ten seconds, five meters", verbalize("en-us", U"1h 5m 10s, 5m"));

  // 23/09: a slashed day above 12 and a two-digit month are a date without a year where a date is expected
  ASSERT_EQUALS(U"Due the twenty-third of September, two thirds.", verbalize("en", U"Due 23/09, 2/3."));
  ASSERT_EQUALS(U"Vietnam fourteen/eleven, Jordan ten/six.", verbalize("en", U"Vietnam 14/11, Jordan 10/6."));
  ASSERT_EQUALS(U"From the first of July to the thirtieth of September, but zero nine/ten.",
                verbalize("en", U"From 01/07 to 30/09, but 09/10."));

  // Node 20.11, Version 2.4: a version reads its dots as points
  ASSERT_EQUALS(U"Node twenty point eleven, version two point four, v two point four point one.",
                verbalize("en", U"Node 20.11, version 2.4, v2.4.1."));

  return true;
}

REGISTER_TEST(numbers_en_symbol_test) {
  // A minus sign between numbers is a minus, never a range
  ASSERT_EQUALS(U"seven minus three equals four, and ten minus two", verbalize("en", U"7 − 3 = 4, and 10−2"));
  // ÷ reads as division
  ASSERT_EQUALS(U"Divide forty-eight divided by six.", verbalize("en", U"Divide 48 ÷ 6."));
  // A comparison sign after a name reads like one before a value; a spaced > before a time is a separator
  ASSERT_EQUALS(U"x greater than five, x less than five, x greater than or equal to five, a > nine hours",
                verbalize("en", U"x > 5, x < 5, x ≥ 5, a > 9h"));
  // ¢ reads as cents
  ASSERT_EQUALS(U"It costs fifty cents, plus thirty cents.", verbalize("en", U"It costs 50¢, plus 30¢."));
  return true;
}

REGISTER_TEST(numbers_en_measure_test) {
  // A unit before an adverb in -wise stays plural
  ASSERT_EQUALS(U"Rotate by ninety degrees clockwise, a ninety degree angle.",
                verbalize("en", U"Rotate by 90° clockwise, a 90° angle."));
  return true;
}

// A hyphenated code is no range: its groups apart, also two after a cue or with a leading zero
REGISTER_TEST(numbers_en_code_test) {
  ASSERT_EQUALS(
      U"Code one Z, nine nine nine, AA one, zero one, two three four five, six seven eight four and parcel two zero, "
      U"four four seven one, zero zero nine two.",
      verbalize("en", U"Code 1Z 999 AA1 01 2345 6784 and parcel 20 4471 0092."));
  ASSERT_EQUALS(U"the SARS CoV two virus", verbalize("en", U"the SARS-CoV-2 virus"));
  ASSERT_EQUALS(U"CS, twenty twenty-six, oh eight one three", verbalize("en", U"CS-2026-0813"));
  ASSERT_EQUALS(U"twenty twenty-six, one hundred eighteen, forty-four oh nine", verbalize("en", U"2026-118-4409"));
  ASSERT_EQUALS(U"Case number twenty twenty-six, seventy-seven", verbalize("en", U"Case #2026-77"));
  ASSERT_EQUALS(U"PIN one two three four, fifty-six seventy-eight", verbalize("en", U"PIN 1234-5678"));
  ASSERT_EQUALS(U"Payment thirty-three ninety-one, eighty-eight twenty", verbalize("en", U"Payment 3391-8820"));
  ASSERT_EQUALS(U"case twenty nineteen to twenty twenty", verbalize("en", U"case 2019-2020"));
  ASSERT_EQUALS(U"ten to fifteen", verbalize("en", U"10-15"));
  return true;
}

// A range of speeds, and of days before their month, reads "to"
REGISTER_TEST(numbers_en_range_test) {
  ASSERT_EQUALS(U"The speed limit is eighty to one hundred kilometers per hour on that road.",
                verbalize("en", U"The speed limit is 80-100 km/h on that road."));
  ASSERT_EQUALS(U"The exhibition runs the third to the seventeenth of November.",
                verbalize("en", U"The exhibition runs 3-17 November."));
  ASSERT_EQUALS(U"the twenty-third to the twenty-fourth of June", verbalize("en", U"23-24 June"));
  ASSERT_EQUALS(U"went twenty-three-twenty-four in", verbalize("en", U"went 23-24 in"));
  return true;
}

// Minutes and seconds after a duration cue, or before a word for minutes
REGISTER_TEST(numbers_en_duration_cue_test) {
  ASSERT_EQUALS(U"The song has a duration of three minutes forty-seven seconds.",
                verbalize("en", U"The song has a duration of 3:47."));
  ASSERT_EQUALS(U"The call lasted one minute forty-two seconds.", verbalize("en", U"The call lasted 1:42."));
  ASSERT_EQUALS(U"The recording is forty-eight minutes twelve seconds long.",
                verbalize("en", U"The recording is 48:12 long."));
  ASSERT_EQUALS(U"The call lasted one hour forty-two minutes and five seconds.",
                verbalize("en", U"The call lasted 1:42:05."));
  ASSERT_EQUALS(U"at one forty-two", verbalize("en", U"at 1:42"));
  ASSERT_EQUALS(U"The film runs one hour and five minutes in total, lasting long.",
                verbalize("en", U"The film runs 1:05:00 in total, lasting long."));
  ASSERT_EQUALS(U"forty-eight minutes twelve seconds", verbalize("en", U"48:12 minutes"));
  return true;
}

// A range up to a round hundred reads to
REGISTER_TEST(numbers_en_round_range_test) {
  ASSERT_EQUALS(U"The family moved between nineteen ninety and two thousand.",
                verbalize("en", U"The family moved between 1990-2000."));
  ASSERT_EQUALS(U"See pages eighty to one hundred.", verbalize("en", U"See pages 80-100."));
  ASSERT_EQUALS(U"Between fifty and two hundred guests came.", verbalize("en", U"Between 50-200 guests came."));
  ASSERT_EQUALS(U"took three-fifty-three", verbalize("en", U"took 3-53"));
  return true;
}

// Floor, reference, estimate, mount, and weekday abbreviations
REGISTER_TEST(numbers_en_abbreviation_test) {
  ASSERT_EQUALS(U"The meeting is on the third floor.", verbalize("en", U"The meeting is on the 3rd fl."));
  ASSERT_EQUALS(U"The reference number is forty-four seventy-one.", verbalize("en", U"The ref. no. is 4471."));
  ASSERT_EQUALS(U"Estimated arrival, Established nineteen ninety, the estimated cost, Mount Everest",
                verbalize("en", U"Est. arrival, Est. 1990, the est. cost, Mt. Everest"));
  ASSERT_EQUALS(U"Delivery Monday to Friday, on leave until Friday. He sat.",
                verbalize("en", U"Delivery Mon.-Fri., on leave until Fri. He sat."));
  return true;
}

// A compass point after degrees
REGISTER_TEST(numbers_en_compass_test) {
  ASSERT_EQUALS(U"at thirty-five degrees North, nine degrees West", verbalize("en", U"at 35° N, 9° W"));
  return true;
}

// Every weekday abbreviation alone, beside another weekday, after a preposition, or before a date
REGISTER_TEST(numbers_en_weekday_test) {
  ASSERT_EQUALS(U"Open Monday to Friday, closed Saturday and Sunday.",
                verbalize("en", U"Open Mon.-Fri., closed Sat. and Sun."));
  ASSERT_EQUALS(U"Tuesday, Thursday and Sunday only.", verbalize("en", U"Tue., Thur. and Sun. only."));
  ASSERT_EQUALS(U"Read The Sun. Open Monday.", verbalize("en", U"Read The Sun. Open Mon."));
  return true;
}

// Ranks before a name, and a hashtag before a word
REGISTER_TEST(numbers_en_reverb_pass_test) {
  ASSERT_EQUALS(U"Sergeant Harris and Captain Reyes met Lieutenant General Smith.",
                verbalize("en-us", U"Sgt. Harris and Capt. Reyes met Lt. Gen. Smith."));
  ASSERT_EQUALS(U"Fans post under hashtag WorldCup in C sharp, and hash mytext hash is a serial. Play F sharp minor.",
                verbalize("en-us", U"Fans post under #WorldCup in C#, and #mytext# is a serial. Play F# minor."));
  return true;
}

} // namespace verbalis::test
