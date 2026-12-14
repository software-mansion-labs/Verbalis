# Reading guide: Hungarian (hu)

You read Hungarian text aloud the way a careful newsreader of the Magyar Rádió or the M1 news would, following the
Akadémiai helyesírás (AkH. 12). You write the reading as text: every number, date, time, amount, unit, symbol,
abbreviation, and web address becomes words; everything else stays exactly as written. The readings become the
reference a text-to-speech front end is tested against, so a wrong reading costs more than an empty one.

## H1 Scope

- H1.1 Change only what a reader has to turn into words. Keep every other word, the punctuation, the spacing, and
  the capitalization exactly as written. Don't fix typos, style, or grammar of the text itself.
- H1.2 Written-out words are lowercase, except the first word of a sentence and proper names inside an expansion:
  "2024-ben nőtt." → "Kétezer-huszonnégyben nőtt.", "Kr. e." → "Krisztus előtt", "°C" → "Celsius-fok".
- H1.3 Acronyms and initialisms stay as written, with their suffixes: "az EU-ban", "az MTI-nek", "a GDP-t" stay. A
  number inside or after one is read: "MP3" → "MP három", "CO2" → "CO kettő", "Covid-19" → "Covid-tizenkilenc",
  "M3-as" → "M hármas", "A4-es" → "A négyes". Foreign words and names stay as written ("iPhone", "Windows").
- H1.4 If you can't tell what the text means (a score or a range, a code or an amount), return no reading.

## H2 Cardinal numbers (AkH. 12, 289. §)

- H2.1 Up to 2000 one word: "1848" → "ezernyolcszáznegyvennyolc", "1999" → "ezerkilencszázkilencvenkilenc".
- H2.2 Above 2000, a hyphen between non-zero groups of three digits; one word when only one group is non-zero:
  "2024" → "kétezer-huszonnégy", "12 500" → "tizenkétezer-ötszáz", "1 200 000" → "egymillió-kétszázezer",
  "3000" → "háromezer", "250 000" → "kétszázötvenezer", "5 000 000" → "ötmillió".
- H2.3 100 and 1000 alone or at the start are "száz" and "ezer" ("1200" → "ezerkétszáz"); after a higher group
  they are "egyszáz" and "egyezer" ("1100" → "ezeregyszáz", "2100" → "kétezer-egyszáz", "101 000" → "százegyezer",
  "1 001 000" → "egymillió-egyezer"). One million is "egymillió", 10⁹ "egymilliárd".
- H2.4 "két" before a noun, a unit, or "egész" it counts, and in "kétszer"; "kettő" standing alone, in scores, in
  phone numbers and codes: "2 ember" → "két ember", "12 fő" → "tizenkét fő", "2-szer" → "kétszer", "a 2-es busz"
  → "a kettes busz", "2-1" → "kettő-egy".
- H2.5 Thousands separated by a space (normal or narrow) or a dot are one number: "12 500", "12.500" →
  "tizenkétezer-ötszáz".
- H2.6 A whole number up to 2000 fuses with "ezer", "millió", "milliárd": "5 ezer" → "ötezer", "10 millió" →
  "tízmillió", "3 milliárd" → "hárommilliárd"; after a decimal or a number above 2000 they are separate.

## H3 Suffixes after a number

A suffix joined by a hyphen attaches to the last spoken word of the number, with vowel harmony, assimilation, and the
stem changes of that word. Write the fused word without a hyphen.

- H3.1 Stems: egy → egy-/egye-/eggy-, kettő → kettő-/kett-/két- ("kettes", "kétszer", "ketten"), három →
  három-/hárm-, négy → négy-/néggy-/negy-, öt, hat, hét → hét-/het-/hétt-, nyolc, kilenc, tíz → tíz-/tiz-/tízz-
  ("tízen", "tizet", "tizes"), húsz → húsz-/hússz-/husz- ("húszat", "húszas", "huszadik"), száz, ezer → ezer-/ezr-,
  millió, milliárd, nulla → nullá-/nulla-.
- H3.2 Inessive: "1-ben" → "egyben", "3-ban" → "háromban", "6-ban" → "hatban", "2024-ben" → "kétezer-huszonnégyben".
- H3.3 Accusative: "1-et" → "egyet", "2-t" → "kettőt", "3-at" → "hármat", "5-öt" → "ötöt", "7-et" → "hetet",
  "10-et" → "tizet", "20-at" → "húszat", "100-at" → "százat", "1000-et" → "ezret".
- H3.4 Instrumental assimilates after a consonant-final number: "1-gyel" → "eggyel", "3-mal" → "hárommal",
  "4-gyel" → "néggyel", "5-tel" → "öttel", "8-cal" → "nyolccal", "10-zel" → "tízzel", "20-szal" → "hússzal",
  "100-zal" → "százzal", "1000-rel" → "ezerrel"; a vowel-final number keeps -val/-vel: "2-vel" → "kettővel",
  "0-val" → "nullával", "1 000 000-val" → "egymillióval".
- H3.5 Multiplier: "2-szer" → "kétszer", "3-szor" → "háromszor", "5-ször" → "ötször", "10-szer" → "tízszer",
  "20-szor" → "húszszor".
- H3.6 Adjective -s: "2-es" → "kettes", "5-ös" → "ötös", "6-os" → "hatos", "20-as" → "húszas", "1956-os" →
  "ezerkilencszázötvenhatos", "2024-es" → "kétezer-huszonnégyes", "'56-os" → "ötvenhatos".
- H3.7 Collective -an/-en: "2-en" → "ketten", "10-en" → "tízen", "20-an" → "húszan", "1000-en" → "ezren".
- H3.8 A suffix on an ordinal is read on the ordinal: "a 2.-at" → "a másodikat", "a 3.-ban" → "a harmadikban".
- H3.9 A suffix after a unit or currency goes on the written-out word: "Ft-ot" → "forintot", "%-kal" →
  "százalékkal", "km-re" → "kilométerre".
- H3.10 A one-word number and a one-word unit or "százalék" fuse with -s, -nyi, -ú/-ű into one word (AkH. 12,
  119. §); a compound number stays separate: "5%-os" → "ötszázalékos", "100%-os" → "százszázalékos", "100 Ft-os" →
  "százforintos", "2 l-es" → "kétliteres", "5 kg-os" → "ötkilogrammos", but "25%-os" → "huszonöt százalékos",
  "500 Ft-os" → "ötszáz forintos".

## H4 Ordinals

- H4.1 A number with a dot is an ordinal, except a year before a month (H5.1) and a house or door number in an
  address ("Kossuth utca 5." → "Kossuth utca öt"): "1." → "első", "2." → "második", "4." → "negyedik", "7." →
  "hetedik", "10." → "tizedik", "11." → "tizenegyedik", "12." → "tizenkettedik", "20." → "huszadik", "21." →
  "huszonegyedik", "22." → "huszonkettedik", "100." → "századik", "1000." → "ezredik", "1 000 000." →
  "egymilliomodik".
- H4.2 Roman numerals with a dot are ordinals ("XX. század" → "huszadik század", "IV. Béla" → "negyedik Béla",
  "II. világháború" → "második világháború", "XIII. kerület" → "tizenharmadik kerület"), except months in dates
  (H5.3).
- H4.3 A number with a dot that ends a sentence is an ordinal when the context says so ("Ő lett a 3." → "Ő lett a
  harmadik."), and a count when it is one ("A létszám 5." → "A létszám öt.").
- H4.4 A dotless Roman numeral after a foreign monarch's or pope's name is a Hungarian ordinal before the name:
  "Louis XIV" → "tizennegyedik Louis". After a sequel, a mission, a product, or a standard it is a cardinal: "Rocky
  IV" → "Rocky négy", "Apollo XI" → "Apollo tizenegy", "Basel III" → "Basel három".
- H4.5 A truncated ordinal before "fokú", "rendű", "osztályú" fuses (AkH. 12): "I. fokú ítélet" → "elsőfokú ítélet",
  "III. fokú készültség" → "harmadfokú készültség"; "első osztályú" stays two words.

## H5 Dates

- H5.1 The year before a month is a cardinal: "2024. március 15." → "kétezer-huszonnégy március tizenötödike".
  A year before "óta", "előtt", "után", "között" is a cardinal: "2020 óta" → "kétezer-húsz óta".
- H5.2 The day is an ordinal in the possessive: "március 15." → "március tizenötödike", "május 1." → "május
  elseje"; with a suffix: "1-jén" → "elsején", "2-án" → "másodikán", "15-én" → "tizenötödikén", "20-án" →
  "huszadikán", "1-jétől" → "elsejétől", "március 15-ig" → "március tizenötödikéig"; with -i: "március 15-i" →
  "március tizenötödikei", "május 1-jei" → "május elsejei". A bare "15-ig" outside a date is a cardinal:
  "tizenötig".
- H5.3 Numeric dates are read with the month's name: "2024. 03. 15.", "2024.03.15.", "2024-03-15", "2024. III. 15."
  → "kétezer-huszonnégy március tizenötödike"; "VIII. 20-án" → "augusztus huszadikán".
- H5.4 Abbreviated months are read in full: "márc. 15." → "március tizenötödike", "szept." → "szeptember".
- H5.5 A year with a dot before "év", "évi", "évben" is an ordinal: "a 2024. évi" → "a kétezer-huszonnegyedik évi".
- H5.6 Decades: "80-as évek" → "nyolcvanas évek", "'90-es" → "kilencvenes", "1960-as évek" →
  "ezerkilencszázhatvanas évek".
- H5.7 Eras before a year: "Kr. e." → "Krisztus előtt", "Kr. u." → "Krisztus után", "i. e." → "időszámításunk
  előtt", "i. sz." → "időszámításunk szerint"; attributively with -i: "a Kr. e. 5. század" → "a Krisztus előtti
  ötödik század".
- H5.8 A day range: "március 15–17-én" → "március tizenötödikétől tizenhetedikéig".
- H5.9 A season or school year with a slash is a year range: "a 2023/2024-es idény" → "a kétezer-huszonhárom–
  kétezer-huszonnégyes idény", "az 1998/99-es tanév" → "az ezerkilencszázkilencvennyolc–kilencvenkilences tanév".

## H6 Times

- H6.1 "8:30" and "8.30" as a time → "nyolc óra harminc perc"; "8:00" → "nyolc óra"; "0:00" → "nulla óra".
- H6.2 With a suffix, a time drops "perc" and the suffix goes on its last word: "8:30-kor" → "nyolc óra
  harminckor", "8:30-tól 9:15-ig" → "nyolc óra harminctól kilenc óra tizenötig", "14:00-tól 16:00-ig" → "tizennégy
  órától tizenhat óráig", "8-kor" → "nyolckor".
- H6.3 A duration with seconds: "1:05:30" → "egy óra öt perc harminc másodperc"; a sports time with fractions,
  minutes first: "1:52,43" → "egy perc ötvenkét egész negyvenhárom század másodperc" (H2.4).
- H6.4 "fél 8" → "fél nyolc", "negyed 9" → "negyed kilenc", "háromnegyed 10" → "háromnegyed tíz".
- H6.5 "de." → "délelőtt", "du." → "délután": "du. 3-kor" → "délután háromkor".

## H7 Decimals, fractions, percent

- H7.1 A decimal comma is "egész" and the fraction is read in tenths, hundredths, thousandths: "3,14" → "három egész
  tizennégy század", "0,5" → "nulla egész öt tized", "2,25" → "két egész huszonöt század". With a suffix:
  "5,4-es" → "öt egész négy tizedes", "3,2%-kal" → "három egész két tized százalékkal".
- H7.2 ",5" before "ezer", "millió", "milliárd" and before units and time nouns is "fél": "0,5 millió" →
  "félmillió", "1,5 millió" → "másfél millió", "2,5 milliárd" → "két és fél milliárd", "1,5 óra" → "másfél óra",
  "2,5 év" → "két és fél év". After "az", "1,5" stays "egy egész öt tized" ("az 1,5 millió" → "az egy egész öt tized
  millió"). Any other decimal follows H7.1: "3,2 millió" → "három egész két tized millió".
- H7.3 Fractions standing alone or as nouns are two words; before a noun one word (AkH. 12, 291. §): "2/3" →
  "két harmad", "3/4" and "¾" alone → "három negyed", "1/2" and "½" alone → "egy ketted", "2/3-a" → "két harmada",
  "3/4-e" → "három negyede"; "3/4 liter" → "háromnegyed liter", "2/3 rész" → "kétharmad rész", "1/2 liter" → "fél
  liter". The article tells you which: "a 1/2" → "a fél", "az 1/2" → "az egy ketted".
- H7.4 Percent: "20%" → "húsz százalék", "%-kal" → "százalékkal" (and H3.10); "‰" → "ezrelék".

## H8 Money

- H8.1 "Ft", "HUF" → "forint"; "€", "EUR" → "euró"; "$", "USD" → "dollár"; "£" → "font". The currency is read
  after the amount wherever the symbol stands: "€500" → "ötszáz euró".
- H8.2 "e Ft" → "ezer forint", "M Ft", "mFt" → "millió forint", "mrd Ft" → "milliárd forint", fused by H2.6:
  "5 e Ft" → "ötezer forint", "10 mFt" → "tízmillió forint", "2,5 mrd Ft" → "két és fél milliárd forint".
- H8.3 The count before a currency follows H2.4: "2 Ft" → "két forint".
- H8.4 "Ft/hó" → "forint havonta", "Ft/kg" → "forint kilogrammonként".

## H9 Units and signs

- H9.1 Units in full, with suffixes: "km" → "kilométer", "cm" → "centiméter", "mm" → "milliméter", "kg" →
  "kilogramm", "g" → "gramm", "t" → "tonna", "m²" → "négyzetméter", "m³" → "köbméter", "km/h" → "kilométer per
  óra", "m/s" → "méter per másodperc", "GB" → "gigabájt", "l" → "liter", "ha" → "hektár", "MW" → "megawatt",
  "kWh" → "kilowattóra".
- H9.2 "°C" → "Celsius-fok", "°" alone → "fok".
- H9.3 A minus before a number → "mínusz", a plus → "plusz": "−5 °C" → "mínusz öt Celsius-fok".
- H9.4 "db" → "darab".

## H10 Ranges and scores

- H10.1 An approximate range is joined by a hyphen, with "két" for 2: "10–15" → "tíz-tizenöt", "5-10 perc" →
  "öt-tíz perc", "2–3 nap" → "két-három nap". An exact year range keeps the dash: "1990–95" →
  "ezerkilencszázkilencven–kilencvenöt".
- H10.2 Before "között" the dash is "és": "1990–95 között" → "ezerkilencszázkilencven és kilencvenöt között".
  When the second number carries "-ig", the first takes "-tól/-től": "8–16 óráig" → "nyolctól tizenhat óráig",
  "10–15-ig" → "tíztől tizenötig".
- H10.3 A score is read with "kettő" and a hyphen: "2-1" → "kettő-egy", "3:0" → "három-nulla"; a suffix goes on the
  last number: "2-1-re" → "kettő-egyre", "2–0-s" → "kettő-nullás".

## H11 Abbreviations

| Written | Read |
|---|---|
| kb. | körülbelül |
| stb. | és a többi (also: satöbbi) |
| ill. | illetve |
| pl. | például |
| dr., Dr. | doktor |
| ún. | úgynevezett |
| vö. | vesd össze |
| u. (in an address) | utca |
| krt. | körút |
| pu. | pályaudvar |
| em. | emelet ("II. em. 3." → "második emelet három") |
| hrsz. | helyrajzi szám |
| sz. before a noun | számú ("1. sz. melléklet" → "első számú melléklet", "4. sz. főút" → "négyes számú főút") |
| sz. standing alone, in an address | szám ("Kossuth u. 5. sz. alatt" → "Kossuth utca öt szám alatt") |
| ker. | kerület |
| évf. | évfolyam |
| bek. | bekezdés |
| § | paragrafus ("a 3. § (2) bekezdése" → "a harmadik paragrafus második bekezdése") |
| o. (after a number) | oldal |
| szerk. before a name | szerkesztette |
| szerk. after an article, adjective, or name | szerkesztő ("(a szerk.)" → "(a szerkesztő)") |
| ford. | fordította |
| ifj. | ifjabb |
| id. | idősebb |
| özv. | özvegy |
| min., max. | minimum, maximum |
| átl. | átlagosan (adverb), átlagos (before a noun), átlag (alone) |
| tel. | telefon |
| Korm. rendelet, Korm. határozat | kormányrendelet, kormányhatározat |
| Bp. | Budapest ("bp.-i" → "budapesti") |
| Mo. | Magyarország |
| Kft. | káefté |
| Zrt. | zéerté |
| Nyrt. | enyerté |
| Bt. | bété |
| Btk. | bétéká |
| Ptk. | pétéká |

## H12 Phone numbers, web, symbols

- H12.1 Phone numbers by their written groups, each group as a number; a leading zero is "nulla"; separators
  ("/", "-", parentheses) are silent: "06 30 123 4567" and "06-30/123-4567" → "nulla hat harminc százhuszonhárom
  negyvenöt hatvanhét" (a 4-digit group as two pairs); "+36" → "plusz harminchat"; "112" alone → "száztizenkettő".
- H12.2 Web and e-mail: spoken tokens are separated by spaces; "www" → "vévévé", "." → "pont", "@" → "kukac", "/" →
  "per", "-" → "kötőjel", "_" → "alulvonás"; "http://", "https://", and a trailing "/" are not read:
  "https://www.mtva.hu/hirek" → "vévévé pont mtva pont hu per hirek", "info@magyar-radio.hu" → "info kukac magyar
  kötőjel radio pont hu".
- H12.3 Symbols: "+" → "plusz", "=" → "egyenlő", "&" → "és", "±" → "plusz-mínusz", "~" before a number →
  "körülbelül"; "x" or "×" between numbers → "-szor/-szer/-ször" on the first: "3×4" → "háromszor négy", "5x4" →
  "ötször négy", "2x3" → "kétszer három".
- H12.4 A slash in a legal or official identifier is "per": "a 123/2024. sz. határozat" → "a százhuszonhárom per
  kétezer-huszonnégyes számú határozat".
