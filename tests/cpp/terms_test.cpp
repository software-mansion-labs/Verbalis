#include "test.h"
#include "verbalize.h"

namespace verbalis::test {


REGISTER_TEST(terms_address_test) {

  // Domains, hosts and paths
  ASSERT_EQUALS(U"Visit example dot com.", verbalize("en-us", U"Visit example.com.", only(&Options::terms)));
  ASSERT_EQUALS(U"w w w dot example dot co dot uk slash news slash index dot html",
                verbalize("en-us", U"www.example.co.uk/news/index.html", only(&Options::terms)));
  ASSERT_EQUALS(U"(see blog dot example dot io slash)",
                verbalize("en-us", U"(see https://blog.example.io/)", only(&Options::terms)));

  // Paths and file names in every language; a relative path of words only in en and hi (home/desktop), elsewhere only
  // to a file name, since it is prose otherwise: dimessi/guariti
  ASSERT_EQUALS(U"Datei report Unterstrich final Punkt pdf, Documents Schrägstrich notes Punkt md, gradium Punkt sh",
                verbalize("de", U"Datei report_final.pdf, Documents/notes.md, gradium.sh", only(&Options::terms)));
  ASSERT_EQUALS(U"C dos puntos barra invertida Users barra invertida HP",
                verbalize("es", U"C:\\Users\\HP", only(&Options::terms)));
  ASSERT_EQUALS(U"tilde snedstreck appen snedstreck settings punkt json",
                verbalize("sv", U"~/appen/settings.json", only(&Options::terms)));
  ASSERT_EQUALS(U"slash var slash log slash app dot log, home slash desktop, upgrade slash update",
                verbalize("en", U"/var/log/app.log, home/desktop, upgrade / update", only(&Options::terms)));
  ASSERT_EQUALS(U"dimessi/guariti, a / b, /6/10",
                verbalize("it", U"dimessi/guariti, a / b, /6/10", only(&Options::terms)));

  // Emails
  ASSERT_EQUALS(U"Write to jan dot kowalski at firma dot pl!",
                verbalize("en-us", U"Write to jan.kowalski@firma.pl!", only(&Options::terms)));

  // Not addresses: a file name, a number, an abbreviation
  ASSERT_EQUALS(U"file dot txt, 3.5 and U.S.", verbalize("en-us", U"file.txt, 3.5 and U.S.", only(&Options::terms)));
  // "No." before a number, also glued to it, is the language's word for number
  ASSERT_EQUALS(U"Nummer 5, Nummer 1, No. Ja", verbalize("de", U"No.5, No. 1, No. Ja", only(&Options::terms)));
  // "vs." between names; Finnish vs. before a lowercase word is virkaa tekevä, left as written
  ASSERT_EQUALS(U"A contre B", verbalize("fr", U"A vs. B", only(&Options::terms)));
  ASSERT_EQUALS(U"A versus B, Rauman vs. kaupunginjohtaja",
                verbalize("fi", U"A vs. B, Rauman vs. kaupunginjohtaja", only(&Options::terms)));

  return true;
}

REGISTER_TEST(terms_abbreviation_test) {
  // A unit after a number or a slash is the numbers step's, unless a reading for its context claims it
  ASSERT_EQUALS(U"tien euro per vierkante meter", verbalize("nl", U"10 €/m²"));
  ASSERT_EQUALS(U"un metru pătrat", verbalize("ro", U"1 m²"));
  ASSERT_EQUALS(U"tolv kroner per styk.", verbalize("da", U"12 kr./stk."));
  ASSERT_EQUALS(U"four hundred eight West Alexander Avenue", verbalize("en-us", U"408 W Alexander Avenue"));

  // Readings by context: before a number, before a name
  ASSERT_EQUALS(U"See page 12 and chapter 3, not p. a.",
                verbalize("en-us", U"See p. 12 and ch. 3, not p. a.", only(&Options::terms)));
  ASSERT_EQUALS(U"Saint Louis is on Main Street.",
                verbalize("en-us", U"St. Louis is on Main St.", only(&Options::terms)));
  ASSERT_EQUALS(U"Doctor Smith, Mister Brown and Dr. no",
                verbalize("en-us", U"Dr. Smith, Mr. Brown and Dr. no", only(&Options::terms)));
  ASSERT_EQUALS(U"Mister Magee met Mr no", verbalize("en-us", U"Mr Magee met Mr no", only(&Options::terms)));
  ASSERT_EQUALS(U"Missus Magee met Mrs no", verbalize("en-us", U"Mrs Magee met Mrs no", only(&Options::terms)));
  ASSERT_EQUALS(U"O senhor Silva e a senhora Lima.",
                verbalize("pt", U"O Sr. Silva e a Sra. Lima.", only(&Options::terms)));

  // A dot ending the text stays
  ASSERT_EQUALS(U"apples, pears et cetera.", verbalize("en-us", U"apples, pears etc.", only(&Options::terms)));

  // Polish, with a number right after the abbreviation
  ASSERT_EQUALS(U"numer 5, numer 7 i około 20 osób, między innymi Jan",
                verbalize("pl", U"nr 5, nr7 i ok. 20 osób, m.in. Jan", only(&Options::terms)));

  return true;
}

} // namespace verbalis::test
