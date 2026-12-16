import type { Language, LanguageHandle } from "./language.ts";
import { language as ar } from "./ar/arabic.ts";
import { language as cs } from "./cs/czech.ts";
import { language as da } from "./da/danish.ts";
import { language as de } from "./de/german.ts";
import { language as el } from "./el/greek.ts";
import { language as en } from "./en/english.ts";
import { language as es } from "./es/spanish.ts";
import { language as fi } from "./fi/finnish.ts";
import { language as fr } from "./fr/french.ts";
import { language as hi } from "./hi/hindi.ts";
import { language as hu } from "./hu/hungarian.ts";
import { language as id } from "./id/indonesian.ts";
import { language as is } from "./is/icelandic.ts";
import { language as it } from "./it/italian.ts";
import { language as ja } from "./ja/japanese.ts";
import { language as ko } from "./ko/korean.ts";
import { language as nb } from "./nb/norwegian.ts";
import { language as nl } from "./nl/dutch.ts";
import { language as pl } from "./pl/polish.ts";
import { language as pt } from "./pt/portuguese.ts";
import { language as ro } from "./ro/romanian.ts";
import { language as sk } from "./sk/slovak.ts";
import { language as sv } from "./sv/swedish.ts";
import { language as tr } from "./tr/turkish.ts";
import { language as zh } from "./zh/mandarin.ts";

// Each language's folder defines its instance; add a language here.
const LANGUAGES: ReadonlyArray<readonly [string, () => LanguageHandle]> = [
  ["ar", ar],
  ["cs", cs],
  ["da", da],
  ["de", de],
  ["el", el],
  ["en", en],
  ["en-gb", en],
  ["en-us", en],
  ["es", es],
  ["fi", fi],
  ["fr", fr],
  ["hi", hi],
  ["hu", hu],
  ["id", id],
  ["is", is],
  ["it", it],
  ["ja", ja],
  ["ko", ko],
  ["nb", nb],
  ["nl", nl],
  ["pl", pl],
  ["pt", pt],
  ["ro", ro],
  ["sk", sk],
  ["sv", sv],
  ["tr", tr],
  ["zh", zh],
];

// The language of a code, or undefined if it isn't supported.
export function find(code: string): Language | undefined {
  return LANGUAGES.find(([key]) => key === code)?.[1]() as Language | undefined;
}

// The supported language codes.
export function codes(): string[] {
  return LANGUAGES.map(([code]) => code);
}
