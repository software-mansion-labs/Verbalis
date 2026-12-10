import { isDegreesAfter, isModelCode } from "../../numbers/scanning.ts";
import { Kind, match, numeral } from "../../numbers/match.ts";
import { Context } from "../../text/context.ts";
import { Document } from "../../text/document.ts";
import { contains, startsWith, str, type Text } from "../../text/strings.ts";
import { isLatin } from "../../text/unicode.ts";
import { Language, type LanguageHandle } from "../language.ts";
import { phoneEnd } from "../../numbers/patterns.ts";
import {
  ADDRESS_CUES,
  ADDRESS_JOINT,
  AREA,
  CUBE,
  LENGTHS,
  SQUARE,
  AFTERNOON,
  AND,
  KANJI_DIGITS,
  KANJI_NUMERALS,
  NUMBER,
  PAGE,
  ONE,
  ORDINALS,
  ENGLISH_ORDINALS,
  ENGLISH_TENS,
  ENGLISH_TENTH,
  ENGLISH_NUMBERS,
  PERCENT_WORD,
  PLUS,
  POSTAL_CODE,
  ROMANS,
  ROMAN_UNITS,
  TIMES,
  VERSUS,
  WON,
  CELSIUS,
  CHARACTERS,
  CUE_LINKS,
  CURRENCIES,
  DAY,
  DECADE,
  DECIMAL_WORDS,
  DIGIT_CUES,
  ISBN_CUES,
  DIGIT_UNITS,
  CODE_ZERO,
  COMPANIES,
  COUNT_CUES,
  DIGITS,
  FRACTION,
  GREEK_CAPITAL,
  GREEK_NAMES,
  GREEK_SMALL,
  GROUP_UNITS,
  HEMISPHERES,
  HOUR,
  LIST_WORDS,
  MAGNITUDE,
  MAX_DECIMALS,
  MIDNIGHT,
  MINUTE,
  MONTH,
  MORNING,
  NEGATIVE,
  OPERATORS,
  PER,
  type Operator,
  POINT,
  RANGE_ENDS,
  RANGE_STARTS,
  RANGE_TO,
  SCALES,
  SCORE,
  SCORE_RESULTS,
  SHORT_FORMS,
  SECOND,
  SYMBOLS,
  TERMS,
  type Unit,
  UNITS,
  WEEKDAYS,
  YEAR,
} from "./constants.ts";

function isDigit(c: string | undefined): boolean {
  return c !== undefined && ((c >= "0" && c <= "9") || (c >= "０" && c <= "９"));
}

function isLetter(c: string | undefined): boolean {
  return c !== undefined && ((c >= "a" && c <= "z") || (c >= "A" && c <= "Z"));
}

function digitValue(c: string): number {
  return c <= "9" ? c.codePointAt(0)! - 0x30 : c.codePointAt(0)! - 0xff10;
}

// The character at i, or "" past the end.
function at(s: Text, i: number): string {
  return i >= 0 && i < s.length ? s[i] : "";
}

function before(s: Text, i: number): string {
  return i > 0 ? s[i - 1] : "";
}

// Whether a cue ends at i.
function endsAt(s: Text, i: number, word: string): boolean {
  return i >= word.length && startsWith(s, i - word.length, word);
}

// A number can start at i: no letter, digit, point, or comma after a digit is written right before it.
function freeBefore(s: Text, i: number): boolean {
  const c = before(s, i);
  return !isDigit(c) && !isLetter(c) && c !== "." && !(c === "," && isDigit(before(s, i - 1)));
}

// A minus sign: a dash not after a word, also after a space ("L -29", "APQ -120"), and not one a later dash closes:
// "-5℃", but "-1980年代-", "「ERO -2012 version-」"
function minusAt(s: Text, i: number): boolean {
  if (
    at(s, i) !== "-" ||
    isDigit(before(s, i)) ||
    isLetter(before(s, i)) ||
    (before(s, i) === " " && isLetter(before(s, i - 1)) && !isDegreesAfter(s, i + 1)) // Oslo -7°C
  ) {
    return false;
  }
  for (let j = i + 1; j < s.length && j < i + 30 && !contains("、。", s[j]); j++) {
    if (s[j] === "-" && s[j - 1] !== " " && (j + 1 === s.length || contains(' )」』"”、。', s[j + 1]))) {
      return false;
    }
  }
  return true;
}

// Length of the digit run starting at i.
function digitsAt(s: Text, i: number): number {
  let j = i;
  while (j < s.length && isDigit(s[j])) {
    j++;
  }
  return j - i;
}

// Length of a number starting at i, with groups of thousands and decimals ("1,234.5"), or 0.
function numberAt(s: Text, i: number): number {
  const n = digitsAt(s, i);
  if (n === 0) {
    return 0;
  }
  let j = i + n;
  if (n <= 3) {
    while (at(s, j) === "," && digitsAt(s, j + 1) === 3) {
      j += 4;
    }
  }
  if (at(s, j) === ".") {
    const fraction = digitsAt(s, j + 1);
    if (fraction > 0) {
      j += 1 + fraction;
    }
  }
  return j - i;
}

// The length of a number grouped by spaces at a position ("1 000 000"), or 0 if none starts there.
function spacedAt(s: Text, i: number): number {
  const n = digitsAt(s, i);
  let j = i + n;
  while (n > 0 && n <= 3 && at(s, j) === " " && digitsAt(s, j + 1) === 3) {
    j += 4;
  }
  return j > i + n ? j - i : 0;
}

// The value of a run of digits, as a uint64_t of the C++ core.
function valueOf(digits: string): bigint {
  let value = 0n;
  for (const c of digits) {
    if (isDigit(c)) {
      value = BigInt.asUintN(64, value * 10n + BigInt(digitValue(c)));
    }
  }
  return value;
}

// Length of the longest word of a table starting at i, or 0.
function longestAt(s: Text, i: number, table: readonly string[]): number {
  let length = 0;
  for (const word of table) {
    if (word.length > length && startsWith(s, i, word)) {
      length = word.length;
    }
  }
  return length;
}

// Reads the digits of a number without its sign and decimal part, e.g. "1024" -> "千二十四", by groups of four
// digits. A zero is silent, and a 1 before 十, 百, and 千 too (十, 百, 千), but a group of exactly 1000 before 万 and
// above keeps it: 一千万. Digits and words hold only characters below U+10000, so string indexing counts characters.
function integerToWords(digits: string): string | undefined {
  let first = 0;
  while (first + 1 < digits.length && digitValue(digits[first]) === 0) {
    first++;
  }
  digits = digits.slice(first);
  if (digits.length > 4 * GROUP_UNITS.length) {
    return undefined;
  }

  let words = "";
  const groups = Math.floor((digits.length + 3) / 4);
  for (let g = 0; g < groups; g++) {
    const end = digits.length - 4 * (groups - 1 - g);
    const group = g === 0 ? digits.slice(0, end) : digits.slice(end - 4, end);
    const value = valueOf(group);
    if (value === 0n) {
      continue;
    }
    for (let k = 0; k < group.length; k++) {
      const digit = digitValue(group[k]);
      const power = group.length - 1 - k;
      if (digit === 0) {
        continue;
      }
      if (digit > 1 || power === 0 || (power === 3 && value === 1000n && g + 1 < groups)) {
        words += DIGITS[digit];
      }
      words += DIGIT_UNITS[power];
    }
    words += GROUP_UNITS[groups - 1 - g];
  }
  return words === "" ? DIGITS[0] : words;
}

// Reads a number such as "-1,012.5" ("マイナス千十二点五"); undefined if its integer part is too long.
function toCardinal(number: string): string | undefined {
  let sign = "";
  if (number.startsWith("-")) {
    sign = NEGATIVE;
    number = number.slice(1);
  }

  const point = number.indexOf(".");
  const integer = (point === -1 ? number : number.slice(0, point)).replaceAll(/[, ]/g, "");
  // Too long to name (over 20 digits): digit by digit, so every caller gets words
  let words = integerToWords(integer) ?? [...integer].map((c) => DIGITS[digitValue(c)]).join("");

  words = sign + words;
  if (point !== -1 && point + 1 < number.length) {
    words += POINT;
    for (const c of number.slice(point + 1, point + 1 + MAX_DECIMALS)) {
      words += DIGITS[digitValue(c)];
    }
  }
  return words;
}

// A digit of a code: "0" -> "ゼロ"
function codeDigit(c: string): string {
  return digitValue(c) === 0 ? CODE_ZERO : DIGITS[digitValue(c)];
}

// Reads a number digit by digit, such as a code ("007" -> "〇〇七"), keeping its hyphens.
function toDigits(number: string): string {
  let words = "";
  for (const c of number) {
    if (c === ".") {
      words += POINT;
    } else if (c === "-") {
      words += c;
    } else if (isDigit(c)) {
      words += KANJI_DIGITS[digitValue(c)];
    }
  }
  return words;
}

// A match at a position: its length, and the words in its place (undefined to keep it as written).
interface Reading {
  length: number;
  words: string | undefined;
}

// One pass: replaces every reading left to right, like re.sub(). `read` returns the reading at a position, if any.
function substitute(draft: Document, read: (s: Text, i: number) => Reading | undefined): void {
  const text = draft.text();
  for (let i = 0; i < text.length;) {
    const reading = read(text, i);
    if (reading === undefined) {
      i++;
      continue;
    }
    if (reading.words !== undefined) {
      draft.replace({ begin: i, end: i + reading.length }, reading.words);
    }
    i += reading.length;
  }
  draft.commit();
}

// ----- Signs and written forms -----

// A Roman numeral in the letters I, V, and X between non-letters: "III" -> [3, "3"], or [0, ""]
function romanAt(s: Text, i: number): [number, string] {
  let n = 0;
  while (contains("IVX", at(s, i + n))) {
    n++;
  }
  if (n === 0 || isLetter(before(s, i)) || isLetter(at(s, i + n))) {
    return [0, ""];
  }
  for (let tens = 0; tens <= 3; tens++) {
    for (let units = 0; units < ROMAN_UNITS.length; units++) {
      if (tens + units > 0 && str(s, i, i + n) === "X".repeat(tens) + ROMAN_UNITS[units]) {
        return [n, (tens > 0 ? String(tens) : "") + String(units)];
      }
    }
  }
  return [0, ""];
}

// Signs between words (&, vs, +, a spaced ×), a percentage of 数, No. before a number, a Roman numeral character,
// and a year in kanji digits.
function readSign(s: Text, i: number): Reading | undefined {
  const c = at(s, i);
  if (startsWith(s, i, " & ")) {
    return { length: 3, words: " " + AND + " " };
  }
  // Else not between Latin letters: "虫&糞", "馬場& ジャンボ", but "Q&A"
  if (c === "&" && !(isLetter(before(s, i)) && isLetter(at(s, i + 1)))) {
    return { length: 1, words: AND };
  }
  if (startsWith(s, i, " + ") || startsWith(s, i, " × ")) {
    return { length: 3, words: " " + (at(s, i + 1) === "+" ? PLUS : TIMES) + " " };
  }
  // An x between numbers and between Japanese words: "198 x 122 x 8.3mm", "(高さx幅x厚さ)"
  if (
    (startsWith(s, i, " x ") && isDigit(before(s, i)) && isDigit(at(s, i + 3))) ||
    (c === "x" && before(s, i) > "\u3000" && at(s, i + 1) > "\u3000")
  ) {
    return c === "x" ? { length: 1, words: TIMES } : { length: 3, words: " " + TIMES + " " };
  }
  // A catalogue name of a star, digit by digit: "J1120+0641" -> "J一一二〇プラス〇六四一", "SGR 1935+2154"
  const name = before(s, i) === " " ? before(s, i - 1) : before(s, i);
  if (
    name >= "A" &&
    name <= "Z" &&
    digitsAt(s, i) === 4 &&
    contains("+-", at(s, i + 4)) &&
    digitsAt(s, i + 5) === 4 &&
    !isDigit(at(s, i + 9))
  ) {
    return {
      length: 9,
      words: toDigits(str(s, i, i + 4)) + (at(s, i + 4) === "+" ? PLUS : NEGATIVE) + toDigits(str(s, i + 5, i + 9)),
    };
  }
  // A plus between Japanese words or between numbers: "おつまみ+ライス", "TOTAL662+120", but "Fruit+Bistro"
  if (
    c === "+" &&
    ((before(s, i) > "\u3000" && at(s, i + 1) > "\u3000") || (isDigit(before(s, i)) && isDigit(at(s, i + 1))))
  ) {
    return { length: 1, words: PLUS };
  }
  // vs. with its dot: "A vs. B" -> "A 対 B"
  if ((startsWith(s, i, "vs") || startsWith(s, i, "VS")) && !isLetter(before(s, i)) && !isLetter(at(s, i + 2))) {
    return { length: at(s, i + 2) === "." ? 3 : 2, words: VERSUS };
  }
  for (const { symbol: form, word: company } of COMPANIES) {
    if (startsWith(s, i, form)) {
      return { length: form.length, words: company };
    }
  }
  // A page, "p43", "p. 52", "P.17", "pp.183-184", but not a code such as "P2"
  if (contains("pP", c) && !isLetter(before(s, i))) {
    let j = i + (c === "p" && at(s, i + 1) === "p" ? 2 : 1);
    const dot = at(s, j) === ".";
    j += dot ? (at(s, j + 1) === " " ? 2 : 1) : 0;
    const n = digitsAt(s, j);
    if ((dot || c === "p") && n > 0 && n <= 5 && !isLetter(at(s, j + n))) {
      const first = toCardinal(str(s, j, j + n))!;
      const dash = startsWith(s, j + n, " - ") ? 3 : contains("-–", at(s, j + n)) ? 1 : 0;
      const m = dash > 0 ? digitsAt(s, j + n + dash) : 0;
      if (m > 0 && m <= 5) {
        return {
          length: j + n + dash + m - i,
          words: first + PAGE + RANGE_TO + toCardinal(str(s, j + n + dash, j + n + dash + m))! + PAGE,
        };
      }
      return { length: j + n - i, words: PAGE + first };
    }
  }
  // A Roman numeral after a model number, before a number in a citation, or alone: "Xperia 1 II", "III, 42", "I. 7. 3"
  const [n, digits] = romanAt(s, i);
  if (n > 0) {
    const model =
      n >= 2 &&
      before(s, i) === " " &&
      (isDigit(before(s, i - 1)) || (isLetter(before(s, i - 1)) && isDigit(before(s, i - 2))));
    const cited = contains(",.", at(s, i + n)) && at(s, i + n + 1) === " " && isDigit(at(s, i + n + 2));
    // Not right after katakana, with an I or a V: "ブラックオプス III", "鉄(III)", "II.49", "Part II"; but
    // "ストリートファイターII", "XX社"
    const alone = n >= 2 && !(before(s, i) >= "ァ" && before(s, i) <= "ー") && /[IV]/.test(str(s, i, i + n));
    // A Latin name in brackets keeps it: "(Intef II)", "( 350 Mark III Desmo )"
    let k = i;
    while (k > 0 && (isLetter(s[k - 1]) || isDigit(s[k - 1]) || contains(" .'-", s[k - 1]))) {
      k--;
    }
    const named = before(s, k) === "(" && s.slice(k, i).some(isLetter);
    // Right after katakana, in English: "マークIII" -> "マークスリー", "エボIV" -> "エボフォー"
    const value = Number(digits);
    if (n >= 2 && before(s, i) >= "ァ" && before(s, i) <= "ー" && value < ENGLISH_NUMBERS.length) {
      return { length: n, words: ENGLISH_NUMBERS[value] };
    }
    if ((model || cited || alone) && !named) {
      return { length: n, words: toCardinal(digits) };
    }
  }
  // A small number before ウェイ, and a one-two finish, in English: "2ウェイ" -> "ツーウェイ", "1-2フィニッシュ" ->
  // "ワンツーフィニッシュ"
  if (isDigit(c) && !isDigit(before(s, i)) && !isDigit(at(s, i + 1))) {
    if (startsWith(s, i + 1, "ウェイ") && c > "0") {
      return { length: 1, words: ENGLISH_NUMBERS[digitValue(c)] };
    }
    if (at(s, i + 1) === "-" && isDigit(at(s, i + 2)) && startsWith(s, i + 3, "フィニッシュ")) {
      return { length: 3, words: ENGLISH_NUMBERS[digitValue(c)] + ENGLISH_NUMBERS[digitValue(at(s, i + 2))] };
    }
  }
  // Not before a digit, a letter, katakana, or a hyphen, which make it part of a name
  const greek = Math.max(GREEK_SMALL.indexOf(c), GREEK_CAPITAL.indexOf(c));
  if (c !== "" && greek >= 0) {
    const next = at(s, i + 1);
    if (!isDigit(next) && !isLetter(next) && !(next >= "ァ" && next <= "ー") && next !== "-") {
      return { length: 1, words: GREEK_NAMES[greek] };
    }
  }
  // A magnitude: "M7.2" -> "マグニチュード七点二", "M7・0", but "M1搭載"
  if (
    c === "M" &&
    !isLetter(before(s, i)) &&
    digitsAt(s, i + 1) === 1 &&
    contains(".・", at(s, i + 2)) &&
    digitsAt(s, i + 3) === 1 &&
    !isLetter(at(s, i + 4)) &&
    !contains(".0123456789", at(s, i + 4))
  ) {
    return { length: 4, words: MAGNITUDE + toCardinal(s[i + 1] + "." + s[i + 3])! };
  }
  // A circled number, not before a digit: "①" -> "一", "⑮" -> "十五"; but "①４６１３人"
  if (c >= "①" && c <= "⑳" && !isDigit(at(s, i + 1))) {
    return { length: 1, words: toCardinal(String(c.codePointAt(0)! - 0x2460 + 1)) };
  }
  if (c === "%" && before(s, i) === "数") {
    return { length: 1, words: PERCENT_WORD };
  }
  // "No.1", "NO1"
  if ((startsWith(s, i, "No") || startsWith(s, i, "NO")) && !isLetter(before(s, i))) {
    const j = at(s, i + 2) === "." ? i + 3 : i + 2;
    const n = digitsAt(s, j);
    if (n > 0 && n <= 16 && !isLetter(at(s, j + n)) && numberAt(s, j) === n) {
      const digits = str(s, j, j + n);
      return { length: j + n - i, words: NUMBER + (valueOf(digits) === 1n ? ONE : toCardinal(digits)!) };
    }
  }
  for (const { symbol: form, word } of SHORT_FORMS) {
    const next = at(s, i + form.length);
    if (
      startsWith(s, i, form) &&
      !isLetter(before(s, i)) &&
      !isDigit(before(s, i)) &&
      !isLetter(next) &&
      !isDigit(next)
    ) {
      return { length: form.length, words: word };
    }
  }
  const k = c === "" ? -1 : ROMANS.indexOf(c);
  const next = at(s, i + 1);
  if (k !== -1 && !isDigit(next) && !isLetter(next) && !(next >= "ァ" && next <= "ヺ")) {
    return { length: 1, words: toCardinal(String(k + 1))! };
  }
  // A year in kanji digits: "一九八九年" -> "千九百八十九年"
  if (
    contains(KANJI_DIGITS, c) &&
    at(s, i + 4) === "年" &&
    !contains(KANJI_DIGITS, before(s, i)) &&
    !contains("十百千", before(s, i))
  ) {
    let digits = "";
    for (let k = i; k < i + 4 && contains(KANJI_DIGITS, at(s, k)); k++) {
      digits += String(KANJI_DIGITS.indexOf(at(s, k)));
    }
    if (digits.length === 4) {
      return { length: 4, words: toCardinal(digits) };
    }
  }
  return undefined;
}

// ----- Joints between numbers -----

// The counter of a date written once after a range, said after both numbers: "27~28日" -> "二十七日から二十八日",
// "1~3月", "2014~18年", "4~6時"; not a count of days, years, or hours: "5~10日間", "5~10年", "2~3時間"
function rangeCounter(s: Text, first: string, end: number): string {
  const c = at(s, end);
  if (contains("間後前程", at(s, end + 1)) || !(contains("日月時", c) || (c === "年" && isYear(first)))) {
    return "";
  }
  return c;
}

// The signs between two numbers in the forms the later passes read: a wave dash is から ("10~15" -> "10から15"), a
// spaced dash a hyphen ("２―１", which normalizes to "2 - 1", -> "2-1"), and a ・ a decimal point unless it lists
// numbers ("3・1％" -> "3.1％", but "21・22日", "8・15").
function readJoint(s: Text, i: number): Reading | undefined {
  // Between days of the week: "火~土", "月曜 - 金曜"
  const day = i >= 2 && startsWith(s, i - 2, "曜日") ? i - 2 : before(s, i) === "曜" ? i - 1 : i;
  if (
    contains(WEEKDAYS, before(s, day)) &&
    !isDigit(before(s, day - 1)) &&
    !contains(KANJI_NUMERALS, before(s, day - 1))
  ) {
    const sign = contains("~〜", at(s, i)) ? 1 : day < i && startsWith(s, i, " - ") ? 3 : 0;
    if (sign > 0 && contains(WEEKDAYS, at(s, i + sign))) {
      return { length: sign, words: RANGE_TO };
    }
  }
  // "10日~15日", "午前9時~午後5時", "15:00~翌4:00", "昨夜~今朝", "500円~)"
  if (
    contains("~〜", at(s, i)) &&
    !contains("~〜", at(s, i + 1)) &&
    (isDigit(before(s, i)) || contains(RANGE_ENDS, before(s, i)))
  ) {
    // Before a word, not a day of the week: "21,592円~と", "11月24日~となって", "下旬~来年"
    const next = at(s, i + 1);
    const word = (next >= "ぁ" && next <= "ゖ") || (next >= "\u4e00" && next <= "\u9fff" && !contains(WEEKDAYS, next));
    if (
      word ||
      longestAt(s, i + 1, RANGE_STARTS) > 0 ||
      isDigit(next) ||
      (before(s, i) === ")" && contains(KANJI_NUMERALS, at(s, i + 1)))
    ) {
      let a = 0;
      while (isDigit(before(s, i - a))) {
        a++;
      }
      const numbers = a > 0 && isDigit(at(s, i + 1));
      const first = str(s, i - a, i);
      // A year of two digits after a full one takes its century: "2014~18年" -> "2014年から2018年"
      if (numbers && isYear(first) && numberAt(s, i + 1) === 2 && at(s, i + 3) === "年") {
        let year = (valueOf(first) / 100n) * 100n + valueOf(str(s, i + 1, i + 3));
        year += year < valueOf(first) ? 100n : 0n;
        return { length: 3, words: YEAR + RANGE_TO + toCardinal(String(year))! };
      }
      return {
        length: 1,
        words: (numbers ? rangeCounter(s, first, i + 1 + numberAt(s, i + 1)) : "") + RANGE_TO,
      };
    }
  }
  // Between numbers in kanji: "七~十センチ", "十五~十七日"
  if (contains("~〜", at(s, i)) && contains(KANJI_NUMERALS, before(s, i)) && contains(KANJI_NUMERALS, at(s, i + 1))) {
    return { length: 1, words: RANGE_TO };
  }
  // "0・数%" -> "零点数パーセント"
  if (isDigit(before(s, i)) && at(s, i) === "・" && at(s, i + 1) === "数") {
    return { length: 1, words: POINT };
  }
  // A dash after a date, before a number: "9月14日 - 18日", "1845年 -1879年"
  if (contains("年月日", before(s, i)) && (isDigit(before(s, i - 1)) || contains(KANJI_NUMERALS, before(s, i - 1)))) {
    let j = at(s, i) === " " ? i + 1 : i;
    if (at(s, j) === "-") {
      j += at(s, j + 1) === " " ? 2 : 1;
      if (isDigit(at(s, j))) {
        return { length: j - i, words: RANGE_TO };
      }
    }
  }
  if (!isDigit(before(s, i))) {
    return undefined;
  }
  if (startsWith(s, i, " - ") && isDigit(at(s, i + 3))) {
    return { length: 3, words: "-" };
  }
  let a = 0;
  while (isDigit(before(s, i - a))) {
    a++;
  }
  const b = digitsAt(s, i + 1);
  if (
    at(s, i) !== "・" ||
    b === 0 ||
    (at(s, i + 1 + b) === "・" && isDigit(at(s, i + 2 + b))) ||
    before(s, i - a) === "・"
  ) {
    return undefined;
  }
  const next = at(s, i + 1 + b);
  const first = valueOf(str(s, i - a, i));
  const second = valueOf(str(s, i + 1, i + 1 + b));
  // A date ("3・11", "3・8国際婦人デー"), a list before a word ("1・2階"), or decades ("40・50")
  const month = a <= 2 && first >= 1n && first <= 12n && !contains(DECIMAL_WORDS, next);
  const date = month && b === 2 && second >= 10n && second <= 31n;
  const listed = month && b === 1 && next >= "一" && next <= "鿿";
  const decades = first > 0n && first % 10n === 0n && b === a && second === first + 10n;
  if (date || listed || decades || contains(LIST_WORDS, next)) {
    return undefined;
  }
  return { length: 1, words: "." };
}

// ----- Dates -----

// A Latin word and a space are written right before i: "iPhone 8/8"
function afterName(s: Text, i: number): boolean {
  return before(s, i) === " " && isLetter(before(s, i - 1));
}

function isYear(digits: string, from = 1000n): boolean {
  const value = valueOf(digits);
  return digits.length === 4 && value >= from && value <= 2099n;
}

function isMonthDay(month: bigint, day: bigint): boolean {
  return month >= 1n && month <= 12n && day >= 1n && day <= 31n;
}

function dateWords(year: string, month: string, day: string): string {
  let words = "";
  if (year !== "") {
    words += toCardinal(year)! + YEAR;
  }
  if (month !== "") {
    words += toCardinal(month)! + MONTH;
  }
  if (day !== "") {
    words += toCardinal(day)! + DAY;
  }
  return words;
}

// A year of two digits after an apostrophe, before 2030: "'80" -> "千九百八十", "'10" -> "二千十"; not "'80s"
function shortYearAt(s: Text, i: number): string | undefined {
  if (
    !contains("'’", at(s, i)) ||
    isDigit(before(s, i)) ||
    digitsAt(s, i + 1) !== 2 ||
    isLetter(at(s, i + 3)) ||
    contains("'’", at(s, i + 3))
  ) {
    return undefined;
  }
  const digits = str(s, i + 1, i + 3);
  return toCardinal((valueOf(digits) < 30n ? "20" : "19") + digits);
}

// "2008-08-08", "2024/5/17", "08/2008", "08.08", "5/17": digit groups with one separator. A year after an
// apostrophe: "'80" -> "千九百八十年", "'10-'11" -> "二千十年から二千十一年"
function readDate(s: Text, i: number): Reading | undefined {
  // A decade after an apostrophe, by its two digits: "'80年代" -> "八十年代", "'70s" -> "七十年代"
  if (contains("'’", at(s, i)) && !isDigit(before(s, i)) && digitsAt(s, i + 1) === 2 && at(s, i + 2) === "0") {
    if (startsWith(s, i + 3, DECADE)) {
      return { length: 3, words: toCardinal(str(s, i + 1, i + 3)) };
    }
    if (at(s, i + 3) === "s" && !isLetter(at(s, i + 4))) {
      return { length: 4, words: toCardinal(str(s, i + 1, i + 3))! + DECADE };
    }
  }
  const year = shortYearAt(s, i);
  if (year !== undefined) {
    let j = i + 3;
    let words = year;
    const end = contains("-~〜", at(s, j)) ? shortYearAt(s, j + 1) : undefined;
    if (end !== undefined) {
      words += YEAR + RANGE_TO + end;
      j += 4;
    }
    return { length: j - i, words: words + (at(s, j) === "年" ? "" : YEAR) };
  }
  // Also after a colon not after a digit: "締切：2/28", but not "10:30/"
  if (
    !isDigit(at(s, i)) ||
    !freeBefore(s, i) ||
    contains("-/", before(s, i)) ||
    (before(s, i) === ":" && isDigit(before(s, i - 1)))
  ) {
    return undefined;
  }
  const groups = [str(s, i, i + digitsAt(s, i))];
  let j = i + groups[0].length;
  const separator = at(s, j);
  if (!contains("-/.", separator)) {
    return undefined;
  }
  while (groups.length < 4 && at(s, j) === separator && digitsAt(s, j + 1) > 0) {
    groups.push(str(s, j + 1, j + 1 + digitsAt(s, j + 1)));
    j += 1 + groups.at(-1)!.length;
  }
  if (groups.length < 2 || groups.length > 3 || (at(s, j) === "." && isDigit(at(s, j + 1)))) {
    return undefined;
  }

  const dotted = separator === ".";
  // 10.05%, $12.05, 11.08秒, 2020.12km, 11.08 s: a decimal amount, which money, percentages and units read
  if (
    dotted &&
    (isLatin(at(s, j)) ||
      contains("%％秒分時円", at(s, j)) ||
      contains("$€£¥￥", before(s, i)) ||
      (at(s, j) === " " && unitAt(s, j + 1) !== undefined))
  ) {
    return undefined;
  }
  const words = (year: string, month: string, day: string): Reading => ({
    length: j - i,
    words: dateWords(year, month, day),
  });
  if (groups.length === 3) {
    const [a, b, c] = groups;
    if (isYear(a) && b.length <= 2 && c.length <= 2 && isMonthDay(valueOf(b), valueOf(c))) {
      return words(a, b, c);
    }
    // A year of two digits, before 2030: "24/1/1", "24-1-1" -> "二千二十四年一月一日"; not "24.1.1"
    if (a.length === 2 && !dotted && b.length <= 2 && c.length <= 2 && isMonthDay(valueOf(b), valueOf(c))) {
      return words((valueOf(a) < 30n ? "20" : "19") + a, b, c);
    }
    // A year last, after the month and the day, or the day and the month: "12/12/2013", "25/12/2013"; with dots, the
    // day first: "12.05.2020" -> "二千二十年五月十二日"
    if (isYear(c) && a.length <= 2 && b.length <= 2) {
      if (!dotted && isMonthDay(valueOf(a), valueOf(b))) {
        return words(c, a, b);
      }
      if (isMonthDay(valueOf(b), valueOf(a))) {
        return words(c, b, a);
      }
    }
    return undefined;
  }

  const [a, b] = groups;
  const first = valueOf(a);
  const second = valueOf(b);
  if (
    isYear(a, 1900n) &&
    (b.length === 2 || (b.length === 1 && !dotted)) &&
    isMonthDay(second, 1n) &&
    (dotted || second !== (first + 1n) % 100n) &&
    !contains("万億%", at(s, j))
  ) {
    return words(a, b, "");
  }
  if (a.length === 2 && b.length === 2 && (a[0] === "0" || b[0] === "0") && isMonthDay(first, second)) {
    return words("", a, b);
  }
  // "5/17", "12/4", "5/17(水)"; not a fraction such as "1/3", "2/3", "1/24", nor versions after a name ("iPhone 8/8")
  const weekday = at(s, j) === "(" && contains(WEEKDAYS, at(s, j + 1)) && at(s, j + 2) === ")";
  const fraction = first < second && (first === 1n || second <= 4n);
  if (
    separator === "/" &&
    a.length <= 2 &&
    b.length <= 2 &&
    isMonthDay(first, second) &&
    (weekday || !fraction) &&
    !afterName(s, i)
  ) {
    // A range to a second date: "11/16-11/22" -> "十一月十六日から十一月二十二日"
    const m = digitsAt(s, j + 1);
    const d = at(s, j + 1 + m) === "/" ? digitsAt(s, j + 2 + m) : 0;
    if (
      at(s, j) === "-" &&
      m <= 2 &&
      d > 0 &&
      d <= 2 &&
      at(s, j + 2 + m + d) !== "/" &&
      isMonthDay(valueOf(str(s, j + 1, j + 1 + m)), valueOf(str(s, j + 2 + m, j + 2 + m + d)))
    ) {
      return {
        length: j + 2 + m + d - i,
        words:
          dateWords("", a, b) + RANGE_TO + dateWords("", str(s, j + 1, j + 1 + m), str(s, j + 2 + m, j + 2 + m + d)),
      };
    }
    return words("", a, b);
  }
  return undefined;
}

// ----- Times and ratios -----

interface Clock {
  length: number;
  hours: string;
  minutes: string;
  minutesAt: number; // Where the minutes start in the text
  seconds: string;
}

// "13:10", "13: 10", "13:10:36", "13:10h"; with an h, "12h30" and "10.00h"
function clockAt(s: Text, i: number): Clock | undefined {
  const h = digitsAt(s, i);
  const separator = at(s, i + h);
  if (h > 0 && digitsAt(s, i + h + 1) === 2 && (separator === "h" || (separator === "." && at(s, i + h + 3) === "h"))) {
    const j = i + h + (separator === "h" ? 3 : 4);
    if (isLetter(at(s, j)) || isDigit(at(s, j))) {
      return undefined;
    }
    return {
      length: j - i,
      hours: str(s, i, i + h),
      minutes: str(s, i + h + 1, i + h + 3),
      minutesAt: i + h + 1,
      seconds: "",
    };
  }
  if (h === 0 || separator !== ":") {
    return undefined;
  }
  let j = i + h + 1;
  if (at(s, j) === " ") {
    j++;
  }
  const m = digitsAt(s, j);
  if (m === 0) {
    return undefined;
  }
  const clock: Clock = { length: 0, hours: str(s, i, i + h), minutes: str(s, j, j + m), minutesAt: j, seconds: "" };
  j += m;
  if (at(s, j) === ":" && digitsAt(s, j + 1) === 2) {
    clock.seconds = str(s, j + 1, j + 3);
    j += 3;
  }
  if (at(s, j) === ":" && isDigit(at(s, j + 1))) {
    return undefined;
  }
  if (at(s, j) === "h" && !isLetter(at(s, j + 1))) {
    j++;
  }
  clock.length = j - i;
  return clock;
}

// A time, not a ratio such as "1:50,000"
function isTime(s: Text, clock: Clock): boolean {
  return (
    numberAt(s, clock.minutesAt) === clock.minutes.length &&
    clock.hours.length <= 2 &&
    valueOf(clock.hours) <= 30n &&
    clock.minutes.length === 2 &&
    valueOf(clock.minutes) <= 59n &&
    (clock.seconds === "" || valueOf(clock.seconds) <= 59n)
  );
}

function timeWords(clock: Clock): string {
  let words = (valueOf(clock.hours) === 0n ? MIDNIGHT : toCardinal(clock.hours)!) + HOUR;
  if (valueOf(clock.minutes) > 0n || clock.seconds !== "") {
    words += toCardinal(clock.minutes)! + MINUTE;
  }
  if (clock.seconds !== "") {
    words += toCardinal(clock.seconds)! + SECOND;
  }
  return words;
}

// "am", "a.m.", "pm", "p.m.", in any case. Returns its length and whether it is after noon.
function meridiemAt(s: Text, i: number): [number, boolean] | undefined {
  for (const [word, pm] of [
    ["a.m.", false],
    ["p.m.", true],
    ["am", false],
    ["pm", true],
  ] as const) {
    let found = i + word.length <= s.length;
    for (let k = 0; found && k < word.length; k++) {
      found = (s[i + k].codePointAt(0)! | 0x20) === word.charCodeAt(k);
    }
    if (found && !isLetter(at(s, i + word.length))) {
      return [word.length, pm];
    }
  }
  return undefined;
}

// "5'30\"" -> "五分三十秒": minutes and seconds written with primes; seconds from 12 on, as they are no inches
function readPrimes(s: Text, i: number): Reading | undefined {
  const m = digitsAt(s, i);
  const mark = before(s, i) === " " ? i - 1 : i;
  if (
    m === 0 ||
    m > 3 ||
    !contains("'′", at(s, i + m)) ||
    digitsAt(s, i + m + 1) !== 2 ||
    !contains('"″', at(s, i + m + 3)) ||
    isDigit(at(s, i + m + 4)) ||
    contains("°'′", before(s, mark))
  ) {
    return undefined;
  }
  const seconds = str(s, i + m + 1, i + m + 3);
  if (valueOf(seconds) < 12n || valueOf(seconds) > 59n) {
    return undefined;
  }
  return { length: m + 4, words: toCardinal(str(s, i, i + m))! + MINUTE + toCardinal(seconds)! + SECOND };
}

// "13:10:36" -> "十三時十分三十六秒", "1:02pm" -> "午後一時二分", "8:45-9:00" -> "八時四十五分から九時"; a pair of
// numbers that is no time is a ratio or a score: "2:0" -> "二対零".
function readTime(s: Text, i: number): Reading | undefined {
  // Also after a letter, and after a colon not after a digit: "L.O.14:30", "LO22:00", "営業時間：7:00"
  const lettered = isLetter(before(s, i)) || (before(s, i) === "." && isLetter(before(s, i - 1)));
  if (!isDigit(at(s, i)) || !(freeBefore(s, i) || lettered) || (before(s, i) === ":" && isDigit(before(s, i - 1)))) {
    return undefined;
  }
  const primes = readPrimes(s, i);
  if (primes !== undefined) {
    return primes;
  }
  const clock = clockAt(s, i);
  if (clock === undefined) {
    return undefined;
  }
  let j = i + clock.length;
  if (!isTime(s, clock)) {
    if (
      clock.seconds !== "" ||
      clock.hours.length > 3 ||
      clock.minutes.length > 3 ||
      at(s, i + clock.hours.length) !== ":"
    ) {
      return undefined;
    }
    j = clock.minutesAt + numberAt(s, clock.minutesAt); // "1:300,000"
    const second = toCardinal(str(s, clock.minutesAt, j));
    return second === undefined ? undefined : { length: j - i, words: toCardinal(clock.hours)! + SCORE + second };
  }

  let words = timeWords(clock);
  const space = at(s, j) === " " ? 1 : 0;
  const meridiem = meridiemAt(s, j + space);
  if (meridiem !== undefined) {
    words = (meridiem[1] ? (valueOf(clock.hours) <= 12n ? AFTERNOON : "") : MORNING) + words;
    j += space + meridiem[0];
  } else if (at(s, j) === "-" && isDigit(at(s, j + 1))) {
    const end = clockAt(s, j + 1);
    if (end !== undefined && isTime(s, end)) {
      words += RANGE_TO + timeWords(end);
      j += 1 + end.length;
    }
  }
  return { length: j - i, words };
}

// ----- Codes: telephone numbers, addresses, numbers with a leading zero -----

// "03-1234-5678", "0120-123-456", "090-1234-5678": two or three groups, the first with a leading 0, of 10 or 11
// digits in all.
function phoneAt(s: Text, i: number): number {
  let j = i;
  let groups = 0;
  let digits = 0;
  for (let n = digitsAt(s, j); n >= 2 && groups < 3; n = digitsAt(s, j + 1)) {
    if (groups > 0) {
      j++;
    }
    j += n;
    digits += n;
    groups++;
    if (at(s, j) !== "-") {
      break;
    }
  }
  if (
    groups < 2 ||
    digitValue(at(s, i)) !== 0 ||
    digits < 10 ||
    digits > 11 ||
    at(s, j) === "-" ||
    (at(s, j) === "." && isDigit(at(s, j + 1)))
  ) {
    return 0;
  }
  return j - i;
}

// Digit by digit, の for each hyphen or bracket: "03-1234" -> "ゼロ三の一二三四"; a postal code with 〇 for 0
function codeWords(code: string, postal = false): string {
  let words = "";
  for (const c of code) {
    if (isDigit(c)) {
      words += postal ? KANJI_DIGITS[digitValue(c)] : codeDigit(c);
    } else if (words !== "" && !words.endsWith(ADDRESS_JOINT)) {
      words += ADDRESS_JOINT;
    }
  }
  return words;
}

// A cue of a table ends at i, maybe followed by a link: "電話は"
function cueBefore(s: Text, i: number, cues: readonly string[]): boolean {
  const cueAt = (end: number): boolean => cues.some((cue) => endsAt(s, end, cue));
  return cueAt(i) || CUE_LINKS.some((link) => endsAt(s, i, link) && cueAt(i - link.length));
}

function readCode(s: Text, i: number): Reading | undefined {
  // "〒103-0001", in kanji digits as a postal code is read
  if (at(s, i) === "〒") {
    const k = at(s, i + 1) === " " ? i + 2 : i + 1;
    if (digitsAt(s, k) === 3 && at(s, k + 3) === "-" && digitsAt(s, k + 4) === 4) {
      let words = POSTAL_CODE;
      for (let d = k; d < k + 8; d++) {
        words += d === k + 3 ? ADDRESS_JOINT : KANJI_DIGITS[digitValue(s[d])];
      }
      return { length: k + 8 - i, words };
    }
  }
  if (isDigit(at(s, i)) && cueBefore(s, i, ISBN_CUES)) {
    let j = i;
    while (isDigit(at(s, j)) || (at(s, j) === "-" && isDigit(at(s, j + 1)))) {
      j++;
    }
    return { length: j - i, words: toDigits(str(s, i, j)) };
  }
  // A leading zero after a letter or 秒, digit by digit: "MP02" -> "MP零二", "DSCF0022", "10秒04" -> "十秒零四"
  const n0 = digitsAt(s, i);
  if (
    n0 >= 2 &&
    digitValue(at(s, i)) === 0 &&
    (isLetter(before(s, i)) || before(s, i) === "秒") &&
    !isLetter(at(s, i + n0)) &&
    !cueBefore(s, i, DIGIT_CUES)
  ) {
    let words = "";
    for (let k = i; k < i + n0; k++) {
      words += DIGITS[digitValue(s[k])];
    }
    return { length: n0, words };
  }
  // "+48 123 456 789", "0800 123 456": a phone number in spaced groups, digit by digit
  const end = phoneEnd(s, i, str(s, 0, i).endsWith(PLUS));
  if (end > i) {
    return { length: end - i, words: codeWords(str(s, i, end)) };
  }
  const cued = cueBefore(s, i, DIGIT_CUES) && !cueBefore(s, i, COUNT_CUES); // Also right after the cue: "TEL84-5938"
  // "v1.2.3": a version after a v standing alone, read below
  const versioned = contains("vV", before(s, i)) && freeBefore(s, i - 1) && at(s, i + digitsAt(s, i)) === ".";
  if (
    !isDigit(at(s, i)) ||
    !(freeBefore(s, i) || versioned || cued) ||
    contains("-/", before(s, i)) ||
    (before(s, i) === ":" && isDigit(before(s, i - 1)))
  ) {
    return undefined;
  }
  const n = digitsAt(s, i);
  const next = at(s, i + n);
  const phone = phoneAt(s, i);
  if (phone > 0) {
    return { length: phone, words: codeWords(str(s, i, i + phone)) };
  }
  // "0197(34)2498": an area code, a local code in brackets, and the number
  const m = digitsAt(s, i + n + 1);
  if (
    digitValue(at(s, i)) === 0 &&
    n >= 2 &&
    n <= 5 &&
    next === "(" &&
    m >= 1 &&
    m <= 4 &&
    at(s, i + n + 1 + m) === ")" &&
    digitsAt(s, i + n + 2 + m) === 4
  ) {
    return { length: n + m + 6, words: codeWords(str(s, i, i + n + m + 6)) };
  }
  // After a word such as 電話
  if (n >= 2 && cued) {
    let j = i + n;
    while (at(s, j) === "-" && digitsAt(s, j + 1) > 0) {
      j += 1 + digitsAt(s, j + 1);
    }
    return { length: j - i, words: codeWords(str(s, i, j), cueBefore(s, i, [POSTAL_CODE])) };
  }
  // An address, a section, or a version, a number for each group (digit by digit after a leading zero): "8.2.4",
  // "1.12.13.0" -> "一点十二点十三点零"
  if (next === "." && digitsAt(s, i + n + 1) > 0) {
    const group = (k: number): string => {
      const digits = str(s, k, k + digitsAt(s, k));
      return digits.length > 1 && digitValue(digits[0]) === 0
        ? toDigits(digits)
        : (toCardinal(digits) ?? toDigits(digits));
    };
    let j = i + n;
    let groups = 1;
    let words = group(i);
    // but groups of three are thousands, as no number has two decimal points: "2.000.000" -> "二百万"
    let thousands = n <= 3;
    let digits = str(s, i, i + n);
    while (at(s, j) === "." && digitsAt(s, j + 1) > 0) {
      words += POINT + group(j + 1);
      thousands = thousands && digitsAt(s, j + 1) === 3;
      digits += str(s, j + 1, j + 1 + digitsAt(s, j + 1));
      j += 1 + digitsAt(s, j + 1);
      groups++;
    }
    if (groups >= 3 && thousands) {
      return { length: j - i, words: toCardinal(digits) ?? words };
    }
    return groups >= 3 ? { length: j - i, words } : undefined;
  }
  // A year of two digits with a leading zero: "06年" -> "二千六年"
  if (n === 2 && digitValue(at(s, i)) === 0 && next === "年") {
    return { length: n, words: toCardinal("20" + str(s, i, i + n)) };
  }
  if (n >= 2 && digitValue(at(s, i)) === 0) {
    // A time of four digits: "0302時" -> "三時二分"
    const clock: Clock = {
      length: n,
      hours: str(s, i, i + 2),
      minutes: str(s, i + 2, i + 4),
      minutesAt: i + 2,
      seconds: "",
    };
    if (n === 4 && next === "時" && isTime(s, clock)) {
      return { length: n + 1, words: timeWords(clock) };
    }
    // Before a counter or after 第, a number: "07月03日" -> "七月三日", "第02帖" -> "第二帖"; a group after 万 or
    // above, silent if all zeros: "1万0000円" -> "一万円"
    if (contains("月日時分秒帖話巻号", next) || before(s, i) === "第") {
      return { length: n, words: toCardinal(str(s, i, i + n)) };
    }
    if (n === 4 && contains("万億兆", before(s, i))) {
      return { length: n, words: valueOf(str(s, i, i + n)) === 0n ? "" : toCardinal(str(s, i, i + n))! };
    }
  }
  // A leading zero: "007"; not the seconds of an angle: "54'00"
  const grouped = contains(" ,'′", before(s, i)) && (isDigit(before(s, i - 1)) || before(s, i - 1) === ",");
  if (n >= 2 && digitValue(at(s, i)) === 0 && !grouped && !(next === "," && digitsAt(s, i + n + 1) === 3)) {
    return { length: n, words: toDigits(str(s, i, i + n)) };
  }
  return undefined;
}

// ----- Money, units, and percentages -----

// "$1.5万" -> "一点五万ドル", "¥100" -> "百円"
function readMoney(s: Text, i: number): Reading | undefined {
  // "-$5" -> "マイナス五ドル"
  if (minusAt(s, i)) {
    const money = readMoney(s, i + 1);
    return money?.words !== undefined ? { length: money.length + 1, words: NEGATIVE + money.words } : undefined;
  }
  for (const { symbol, name } of CURRENCIES) {
    if (!startsWith(s, i, symbol) || (isLetter(symbol[0]) && isLetter(before(s, i)))) {
      continue;
    }
    let j = i + symbol.length;
    if (at(s, j) === " ") {
      j++;
    }
    const n = numberAt(s, j);
    const number = n > 0 ? toCardinal(str(s, j, j + n)) : undefined;
    if (number === undefined) {
      return undefined;
    }
    // A range of amounts: "€5-10" -> "五から十ユーロ"
    const k = at(s, j + n) === "-" ? numberAt(s, j + n + 1) : 0;
    if (k > 0 && !isLetter(at(s, j + n + 1 + k)) && longestAt(s, j + n + 1 + k, SCALES) === 0) {
      const high = toCardinal(str(s, j + n + 1, j + n + 1 + k));
      if (high !== undefined) {
        return { length: j + n + 1 + k - i, words: number + RANGE_TO + high + name };
      }
    }
    // Millions and billions: "$59.7B" -> "五百九十七億ドル", "$3.56B" -> "三十五億六千万ドル"
    const zeros = at(s, j + n) === "B" ? 9 : at(s, j + n) === "M" ? 6 : 0;
    if (zeros > 0 && !isLetter(at(s, j + n + 1))) {
      const written = str(s, j, j + n);
      const point = written.indexOf(".");
      const decimals = point === -1 ? 0 : n - point - 1;
      const amount =
        decimals <= zeros
          ? toCardinal([...written].filter((c) => isDigit(c)).join("") + "0".repeat(zeros - decimals))
          : undefined;
      if (amount !== undefined) {
        return { length: j + n + 1 - i, words: amount + name };
      }
    }
    let end = j + n + longestAt(s, j + n, SCALES);
    let words = number + str(s, j + n, end);
    // A second amount after the scale, and the currency written after it: "$9億6,000万ドル" -> "九億六千万ドル"
    const m = end > j + n ? numberAt(s, end) : 0;
    const scale = m > 0 ? longestAt(s, end + m, SCALES) : 0;
    const second = scale > 0 ? toCardinal(str(s, end, end + m)) : undefined;
    if (second !== undefined) {
      words += second + str(s, end + m, end + m + scale);
      end += m + scale;
    }
    return { length: end - i, words: words + (startsWith(s, end, name) ? "" : name) };
  }
  return undefined;
}

// The unit starting at i, if a letter or digit doesn't continue it. A W before 杯 is a world cup: "W杯".
function unitAt(s: Text, i: number): Unit | undefined {
  let found: Unit | undefined;
  for (const unit of UNITS) {
    if ((found === undefined || unit.symbol.length > found.symbol.length) && startsWith(s, i, unit.symbol)) {
      const next = at(s, i + unit.symbol.length);
      // A unit before a price per unit is one: "1g11円"
      const price = isDigit(next) && at(s, i + unit.symbol.length + digitsAt(s, i + unit.symbol.length)) === "円";
      // A degree also before a letter or its minutes: "360°VR", "33°42'"
      const degree = unit.symbol === "°";
      // Metres before centimetres: "1m97cm"
      const height = unit.symbol === "m" && startsWith(s, i + 1 + digitsAt(s, i + 1), "cm");
      if (
        (!isLetter(next) || degree) &&
        (!isDigit(next) || price || degree || height) &&
        !(unit.symbol === "W" && next === "杯")
      ) {
        found = unit;
      }
    }
  }
  return found;
}

// "25kg" -> "二十五キログラム", "5-6mm" -> "五から六ミリメートル", "4.4×4.1 cm" -> "四点四かける四点一センチメートル",
// "-5%" -> "マイナス五パーセント"
function readMeasure(s: Text, i: number): Reading | undefined {
  const negative = minusAt(s, i);
  const start = negative ? i + 1 : i;
  // After a letter, only a percentage, watts, or degrees: "GDP10%", "PD18W", "N43°"
  const afterLetter = !negative && isLetter(before(s, i));
  if (!isDigit(at(s, start)) || (!negative && !afterLetter && !freeBefore(s, i))) {
    return undefined;
  }

  // The numbers of the quantity: one, a range of two, or a product
  const numbers = [str(s, start, start + numberAt(s, start))];
  let j = start + numbers[0].length;
  let joint = "";
  for (const sign of ["-", RANGE_TO, "×", "x"]) {
    if (startsWith(s, j, sign) && numberAt(s, j + sign.length) > 0 && !negative) {
      joint = sign;
      while (
        startsWith(s, j, joint) &&
        numberAt(s, j + joint.length) > 0 &&
        (sign === "×" || sign === "x" || numbers.length < 2)
      ) {
        numbers.push(str(s, j + joint.length, j + joint.length + numberAt(s, j + joint.length)));
        j += joint.length + numbers.at(-1)!.length;
      }
      break;
    }
  }

  const unitAfter = (end: number): [Unit | undefined, number] => {
    const unit = unitAt(s, end);
    if (unit !== undefined) {
      return [unit, end + unit.symbol.length];
    }
    if (at(s, end) === " ") {
      // A unit of one letter is a word after a space, unless a bracket or a mark closes it or the text ends: "230 W
      // Cermak Road", but "(76 m)", "11.08 s"
      const spaced = unitAt(s, end + 1);
      if (
        spaced !== undefined &&
        (!(spaced.symbol.length === 1 && isLetter(spaced.symbol)) ||
          end + 2 === s.length ||
          contains(")）.,;!?。、", at(s, end + 2)))
      ) {
        return [spaced, end + 1 + spaced.symbol.length];
      }
      // Fahrenheit, a bare F: "95 F" -> "華氏九十五度"
      if (at(s, end + 1) === "F" && !isLetter(at(s, end + 2)) && !isDigit(at(s, end + 2))) {
        return [UNITS.find((u) => u.symbol === "°F"), end + 2];
      }
    }
    return [undefined, end];
  };
  // A scale word before the unit: "8.2万km"
  let scale = numbers.length === 1 ? longestAt(s, j, SCALES) : 0;
  if (scale > 0 && unitAt(s, j + scale) === undefined) {
    scale = 0;
  }
  // An area, 平方 before a length: "10平方km" -> "十平方キロメートル"
  const squared = scale === 0 && startsWith(s, j, SQUARE) ? unitAt(s, j + SQUARE.length) : undefined;
  const square = squared !== undefined && LENGTHS.includes(squared.symbol);
  let [unit, end] = unitAfter(j + (square ? SQUARE.length : scale));
  if (unit === undefined && numbers.length > 1) {
    // Only the first number has a unit: "5-6" before nothing is a range for a later pass
    numbers.length = 1;
    [unit, end] = unitAfter(start + numbers[0].length);
  }
  // An s glued to a whole number is no seconds: a decade ("1980s", which readNumber reads) or a model ("6sプラス")
  const model =
    unit !== undefined && unit.symbol === "s" && end === j + 1 && [...numbers[numbers.length - 1]].every(isDigit);
  if (
    unit === undefined ||
    model ||
    (afterLetter && unit.symbol !== "%" && unit.symbol !== "W" && unit.symbol !== "°")
  ) {
    return undefined;
  }

  // Not after the same word: "時速100km/h" -> "時速百キロメートル". Celsius after Fahrenheit: "68°F (20°C)"
  let bracket = i;
  while (contains(" (", before(s, bracket))) {
    bracket--;
  }
  const celsius =
    (unit.symbol === "°C" || unit.symbol === "℃") && (endsAt(s, bracket, "°F") || endsAt(s, bracket, "℉"));
  let words = (endsAt(s, i, unit.per) ? "" : unit.per) + (celsius ? CELSIUS : "") + (negative ? NEGATIVE : ""); // "-40°F" -> "華氏マイナス四十度"
  for (let k = 0; k < numbers.length; k++) {
    const number = toCardinal(numbers[k]);
    if (number === undefined) {
      return undefined;
    }
    if (k > 0) {
      words += joint === "×" || joint === "x" ? "かける" : RANGE_TO;
    }
    words += number;
  }
  // A W priced in yen is the Korean won: "5000W(約542円)"
  const won = unit.symbol === "W" && (startsWith(s, end, "(約") || startsWith(s, end, "=約"));
  let power = "";
  if (LENGTHS.includes(unit.symbol)) {
    if (
      at(s, end) === " " &&
      contains("23", at(s, end + 1)) &&
      !isDigit(at(s, end + 2)) &&
      !contains(".,", at(s, end + 2))
    ) {
      power = at(s, end + 1) === "2" ? SQUARE : CUBE;
      end += 2;
    } else if (square || str(s, i - Math.min(i, 4), i).includes(AREA)) {
      power = SQUARE;
    }
  }
  words += str(s, j, j + scale) + (won ? WON : power + unit.word);
  const cm = unit.symbol === "m" ? digitsAt(s, end) : 0;
  const centimetres = cm > 0 ? unitAt(s, end + cm) : undefined;
  if (centimetres !== undefined && centimetres.symbol === "cm") {
    words += toCardinal(str(s, end, end + cm))! + centimetres.word;
    end += cm + 2;
  }
  const per = at(s, end) === "/" ? unitAt(s, end + 1) : undefined;
  if (per !== undefined && per.per === "" && !contains("%°€", per.symbol[0])) {
    words += PER + per.word;
    end += 1 + per.symbol.length;
  }
  // Minutes and seconds of an angle: "33°42'" -> "三十三度四十二分", "135°22'50\"", "21°54'00"
  const m = unit.symbol === "°" ? digitsAt(s, end) : 0;
  if (m > 0 && m <= 2 && contains("'′", at(s, end + m))) {
    words += toCardinal(str(s, end, end + m))! + MINUTE;
    end += m + 1;
    const n = digitsAt(s, end);
    if (n > 0 && n <= 2) {
      words += toCardinal(str(s, end, end + n))! + SECOND;
      end += n + (contains('"″', at(s, end + n)) ? 1 : 0);
    }
  }
  // A hemisphere after an angle: "12°34'56\"S" -> "南緯十二度三十四分五十六秒"
  for (const { symbol: letter, word: hemisphere } of HEMISPHERES) {
    if (
      unit.symbol === "°" &&
      startsWith(s, end, letter) &&
      !isLetter(at(s, end + 1)) &&
      !contains("緯経", before(s, i))
    ) {
      words = hemisphere + words;
      end++;
    }
  }

  // "10%-20%" -> "十パーセントから二十パーセント"; a spaced dash only between percentages: "50 % - 70 %"
  for (const sign of ["-", RANGE_TO, " - "]) {
    const joins = numbers.length === 1 && startsWith(s, end, sign) && (sign !== " - " || unit.symbol === "%");
    const n = joins ? numberAt(s, end + sign.length) : 0;
    const [next, nextEnd] = unitAfter(end + sign.length + n);
    const after = nextEnd + (at(s, nextEnd) === " " ? 1 : 0); // Not "5% - 3% = 2%"
    const equation = sign === " - " && (at(s, after) === "=" || startsWith(s, after, "イコール"));
    const number = n > 0 ? toCardinal(str(s, end + sign.length, end + sign.length + n)) : undefined;
    if (number !== undefined && next === unit && !equation) {
      words += RANGE_TO + unit.per + number + unit.word;
      end = nextEnd;
    }
  }
  return { length: end - i, words };
}

// ----- Expressions, fractions, ranges -----

// "1+2=3" -> "一プラス二イコール三"; a minus counts only in an equation.
function readMath(s: Text, i: number): Reading | undefined {
  const start = minusAt(s, i) ? i + 1 : i;
  if (!isDigit(at(s, start)) || !freeBefore(s, i)) {
    return undefined;
  }
  let j = start + numberAt(s, start);
  let words = toCardinal(str(s, i, j));
  // Each operation: its symbol, its end, and the words up to it
  const operations: { symbol: string; end: number; words: string }[] = [];
  while (words !== undefined) {
    let k = at(s, j) === " " ? j + 1 : j;
    let op: Operator | undefined;
    for (const o of OPERATORS) {
      if (startsWith(s, k, o.symbol) && o.symbol.length > (op?.symbol.length ?? 0)) {
        op = o;
      }
    }
    // 0x1F: a hexadecimal prefix, not a product
    if (op === undefined || (op.symbol === "x" && k === start + 1 && at(s, start) === "0")) {
      break;
    }
    k += op.symbol.length;
    if (at(s, k) === " ") {
      k++;
    }
    // A negative operand: "1 - 2 = -1" -> "...イコールマイナス一"
    const sign = at(s, k) === "-" && isDigit(at(s, k + 1)) ? 1 : 0;
    const n = numberAt(s, k + sign);
    const operand = toCardinal(str(s, k, k + sign + n));
    if (n === 0 || operand === undefined) {
      break;
    }
    j = k + sign + n;
    words += op.word + operand;
    operations.push({ symbol: op.symbol, end: j, words });
  }
  // Without an equals sign, a minus is a dash: keep the operations before the first one
  if (!operations.some((o) => o.symbol === "=")) {
    const minus = operations.findIndex((o) => o.symbol === "-");
    if (minus !== -1) {
      operations.length = minus;
    }
  }
  const last = operations.at(-1);
  return last === undefined ? undefined : { length: last.end - i, words: last.words };
}

// "1/3" -> "三分の一", "-1/3" -> "マイナス三分の一", "2009/10" -> "二千九から十"; versions after a name stay
// numbers: "Windows 8/8.1" -> "Windows 八/八点一"
function readFraction(s: Text, i: number): Reading | undefined {
  const negative = minusAt(s, i);
  const start = negative ? i + 1 : i;
  if (!isDigit(at(s, start)) || !freeBefore(s, i) || before(s, i) === "/" || afterName(s, i)) {
    return undefined;
  }
  const a = numberAt(s, start); // Also a decimal: "9.5/10" -> "十分の九点五"
  let j = start + a;
  const spaced = at(s, j) === " " ? 1 : 0;
  if (at(s, j + spaced) !== "/" || (spaced && at(s, j + 2) !== " ")) {
    return undefined;
  }
  j += spaced ? 3 : 1;
  const b = digitsAt(s, j);
  // Not a code such as a tyre size: "145/80R12"
  if (b === 0 || (at(s, j + b) === "/" && isDigit(at(s, j + b + 1))) || isLetter(at(s, j + b))) {
    return undefined;
  }
  const numerator = str(s, start, start + a);
  const denominator = str(s, j, j + b);
  const top = toCardinal(numerator);
  const bottom = toCardinal(denominator);
  if (top === undefined || bottom === undefined) {
    return { length: j + b - i, words: undefined };
  }
  const first = valueOf(numerator);
  const second = valueOf(denominator);
  if (
    !negative &&
    !spaced &&
    isYear(numerator, 1500n) &&
    ((b === 2 && second === (first + 1n) % 100n) || (b === 4 && second === first + 1n))
  ) {
    const end = b === 2 && second === 0n ? toCardinal(String(first + 1n))! : bottom; // "1999/00": 二千
    return { length: j + b - i, words: top + RANGE_TO + end };
  }
  return { length: j + b - i, words: (negative ? NEGATIVE : "") + bottom + FRACTION + top };
}

// An address, a number for each group, also after a space: "3丁目1-1", "足立区千住3-92", "浜松町2 -4-1" ->
// "浜松町二の四の一"; not a score: "3-1で"
function readAddress(s: Text, i: number): Reading | undefined {
  let address = false;
  for (let k = i; k > 0 && i - k < 6 && !contains(" 、。,()「」", s[k - 1]); k--) {
    address = address || ADDRESS_CUES.some((cue) => endsAt(s, k, cue));
  }
  const n = digitsAt(s, i);
  if (!address || n > 3) {
    return undefined;
  }
  let words = toCardinal(str(s, i, i + n))!;
  let j = i + n;
  for (
    let k = at(s, j) === " " ? j + 1 : j;
    at(s, k) === "-" && digitsAt(s, k + 1) > 0 && digitsAt(s, k + 1) <= 3;
    k = at(s, j) === " " ? j + 1 : j
  ) {
    words += ADDRESS_JOINT + toCardinal(str(s, k + 1, k + 1 + digitsAt(s, k + 1)))!;
    j = k + 1 + digitsAt(s, k + 1);
  }
  if (j === i + n || isDigit(at(s, j)) || at(s, j) === "." || longestAt(s, j, SCORE_RESULTS) > 0) {
    return undefined;
  }
  return { length: j - i, words };
}

// "3-5" -> "三から五", "2-1" -> "二対一", "17-25で" -> "十七対二十五で"
function readRange(s: Text, i: number): Reading | undefined {
  if (!isDigit(at(s, i)) || !freeBefore(s, i) || before(s, i) === "-") {
    return undefined;
  }
  const address = readAddress(s, i);
  if (address) {
    return address;
  }
  // "1 000-2 000": two numbers grouped by spaces
  const spaced = spacedAt(s, i) > 0 && at(s, i + spacedAt(s, i)) === "-" && spacedAt(s, i + spacedAt(s, i) + 1) > 0;
  const a = spaced ? spacedAt(s, i) : numberAt(s, i);
  const j = i + a;
  if (!contains("-－―—ー", at(s, j))) {
    return undefined;
  }
  const b = spaced ? spacedAt(s, j + 1) : numberAt(s, j + 1);
  const end = j + 1 + b;
  if (b === 0 || (at(s, end) === "-" && isDigit(at(s, end + 1)))) {
    return undefined;
  }
  const from = str(s, i, j);
  const to = str(s, j + 1, end);
  const first = valueOf(from.split(".")[0]);
  const second = valueOf(to.split(".")[0]);
  const range = match({
    kind: Kind.RANGE,
    numbers: [
      numeral({ span: { begin: 0, end: 0 }, integer: from }),
      numeral({ span: { begin: 0, end: 0 }, integer: to }),
    ],
  });
  range.context = new Context(s, { begin: j, end: j + 1 });
  if (isModelCode(range)) {
    return undefined; // "Boeing 737-800"
  }
  const low = toCardinal(from);
  const high = toCardinal(to);
  if (low === undefined || high === undefined) {
    return undefined;
  }
  if (isYear(from) && b === 2 && (second > first % 100n || second === (first + 1n) % 100n)) {
    // "1999-00": into the next century
    const last = second === 0n && first % 100n === 99n ? toCardinal(String(first + 1n))! : high;
    return { length: end - i, words: low + rangeCounter(s, from, end) + RANGE_TO + last }; // "2023-24"
  }
  // Not "である" nor "です": "114 - 119である"
  const score = longestAt(s, end, SCORE_RESULTS) > 0 && !startsWith(s, end, "であ") && !startsWith(s, end, "です");
  // A score, also before a team: "2-1", "0-0", "17-25で", "8-2FC"
  const whole = !from.includes(".") && !to.includes(".");
  if (whole && a <= 3 && b <= 3 && ((second <= first && a <= 2 && b <= 2) || score)) {
    return { length: end - i, words: low + SCORE + high };
  }
  if (second < first || isLetter(at(s, end))) {
    return undefined;
  }
  return { length: end - i, words: low + rangeCounter(s, from, end) + RANGE_TO + high };
}

// Any other number: "-12.5" -> "マイナス十二点五"
function readNumber(s: Text, i: number): Reading | undefined {
  // A decimal without its leading zero: ".5" -> "零点五"; not after a number an earlier pass read: "二.49"
  if (
    at(s, i) === "." &&
    isDigit(at(s, i + 1)) &&
    freeBefore(s, i) &&
    !contains("〇零一二两兩三四五六七八九十百千万萬亿億兆", before(s, i))
  ) {
    const n = digitsAt(s, i + 1);
    return { length: 1 + n, words: toCardinal(`0${str(s, i, i + 1 + n)}`) };
  }
  if (at(s, i) === "-" && contains("万億兆", before(s, i)) && isDigit(at(s, i + 1))) {
    return { length: 1, words: RANGE_TO }; // "3万-5万"
  }
  const sign = minusAt(s, i);
  const start = sign ? i + 1 : i;
  const n = numberAt(s, start);
  if (n === 0) {
    return undefined;
  }
  // A whole number with a zero decimal before a scale: "10.0万" -> "十万"
  const point = str(s, start, start + n).indexOf(".");
  if (point >= 0 && contains("万億兆", at(s, start + n)) && valueOf(str(s, start + point + 1, start + n)) === 0n) {
    return { length: start + n - i, words: toCardinal(str(s, i, start + point)) };
  }
  // A thousand written beside 万 or above keeps its one, as in 一千万: "1000万" -> "一千万", "6万1000円" -> "六万一千円"
  if (
    !sign &&
    (str(s, start, start + n) === "1000" || str(s, start, start + n) === "1,000") &&
    (contains("万億兆", at(s, start + n)) || contains("万億兆", before(s, i)))
  ) {
    return { length: n, words: DIGITS[1] + DIGIT_UNITS[3] };
  }
  // A decade, not a model name: "1980s" -> "千九百八十年代", "60's", "'70s"; but "T490s", "TOKYO2020s"
  const decade = at(s, start + n) === "s" ? 1 : startsWith(s, start + n, "'s") ? 2 : 0;
  if (
    decade > 0 &&
    !sign &&
    !isLetter(before(s, i)) &&
    !isLetter(at(s, start + n + decade)) &&
    digitsAt(s, start) === n &&
    n >= 2 &&
    digitValue(at(s, start + n - 1)) === 0
  ) {
    return { length: n + decade, words: toCardinal(str(s, start, start + n))! + DECADE };
  }
  if (longestAt(s, start + n, ORDINALS) > 0 && !isLetter(at(s, start + n + 2))) {
    const value = Number(valueOf(str(s, start, start + n)));
    if (sign || n > 2 || digitValue(at(s, start)) === 0) {
      return { length: start + n - i, words: undefined };
    }
    const ones = value % (value < 20 ? 20 : 10);
    const tens = value < 20 ? "" : ENGLISH_TENS[Math.floor(value / 10)];
    return { length: start + n + 2 - i, words: tens + (ones === 0 ? ENGLISH_TENTH : ENGLISH_ORDINALS[ones]) }; // "2nd" -> "セカンド"
  }
  return { length: start + n - i, words: toCardinal(str(s, i, start + n)) };
}

// --------------------
// ----- Language -----
// --------------------

/**
 * Spells out Arabic numbers in Japanese kanji numerals as they are said, in the 万, 億, 兆 system: 2024 -> 二千二十四,
 * 1000000 -> 百万, 3.5 -> 三点五. Counters and the words of dates and times stay as written after them (3人 -> 三人,
 * 5月17日 -> 五月十七日). In order, it reads the signs between numbers, dates, times and ratios, codes (telephone
 * numbers, addresses, leading zeros) digit by digit, money, units and percentages, expressions, fractions, ranges and
 * scores, and plain numbers. Full-width digits count as digits.
 */
class Japanese extends Language {
  constructor() {
    super({ characters: CHARACTERS, terms: TERMS, symbols: SYMBOLS });
  }

  readNumbers(document: Document): void {
    // Each pass rewrites a draft in turn: later passes see the words of earlier ones
    const draft = new Document(document.text());
    for (const read of [
      readSign,
      readJoint,
      readDate,
      readTime,
      readCode,
      readMoney,
      readMeasure,
      readMath,
      readFraction,
      readRange,
      readNumber,
    ]) {
      substitute(draft, read);
    }

    // The changes of the draft are the edits of the document
    for (const { span, text } of draft.changes()) {
      document.replace(span, text);
    }
  }
}

let instance: Japanese | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Japanese());
}
