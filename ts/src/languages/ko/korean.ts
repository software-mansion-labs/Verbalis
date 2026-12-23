import { Document } from "../../text/document.ts";
import { cjk, romanValue, type Reading } from "../../numbers/scanning.ts";
import { size, startsWith, str, type Text } from "../../text/strings.ts";
import { Language, type LanguageHandle } from "../language.ts";
import {
  ABOUT,
  AMOUNTS,
  AND,
  APPROXIMATELY,
  BELOW_ZERO,
  BIRTH_YEAR,
  CHARACTERS,
  CODE_ZERO,
  COMPANY,
  COMPANY_SHORT,
  COMPARISONS,
  COUNTRIES,
  CURRENCIES,
  DATE_DAYS,
  DAY,
  DEGREES,
  DIGITS,
  DIGIT_UNITS,
  DIGIT_WORDS,
  DIVIDED,
  FIRST,
  FRACTION,
  FRACTION_CHARACTERS,
  GAMES,
  GROUP_UNITS,
  HASHTAG,
  HOUR,
  HOURS,
  LARGE_SCALES,
  MACHINES,
  CODE_CUES,
  MACHINE_WORDS,
  MINUTE,
  MONTH,
  MONTHS,
  NAMED_DAYS,
  NAME_PARTICLES,
  NATIVE,
  NATIVE_COUNTERS,
  NATIVE_COUNTING,
  NATIVE_LIMITS,
  NATIVE_PAIRS,
  NATIVE_TENS,
  NEGATIVE,
  NEWS_AGENCY,
  NEWS_AGENCY_CREDIT,
  NEWS_AGENCY_NAME,
  NUMBER,
  NUMBERED_NOUNS,
  OF,
  ORDINAL,
  ORDINAL_SHORT,
  PARTICLES,
  PER,
  PERCENT_WORD,
  PIECE,
  PLUS,
  POINT,
  POWER,
  PREFIX,
  PROGRESSIVE,
  QUARTER,
  RANGE_FROM,
  REGNAL,
  REGNAL_NAMES,
  RELATIONS,
  RESOLUTIONS,
  ROMANS,
  SCORE,
  SECOND,
  SERVICE_NUMBERS,
  SINO_COUNTERS,
  SMALL_SCALES,
  SUBTRACTED,
  SYMBOLS,
  TERMS,
  THAN,
  TIMES,
  TOPIC,
  TOPIC_OPEN,
  TWENTY,
  UNITS,
  type Unit,
  WITH,
  WITH_OPEN,
  YEAR,
} from "./constants.ts";

const { at, before, isLetter, isOneOf, substitute } = cjk;

// A small value: a month, a day, a count; values past uint64_t stay at its maximum, as in the C++ core
type Value = bigint;
const MAX_VALUE: Value = (1n << 64n) - 1n;

// ASCII only, unlike the shared one: with normalize off, full-width digits stay as written
function isDigit(c: string): boolean {
  return c >= "0" && c <= "9" && c.length === 1;
}

function isHangul(c: string): boolean {
  const p = c === "" ? 0 : c.codePointAt(0)!;
  return (p >= 0xac00 && p <= 0xd7a3) || (p >= 0x3131 && p <= 0x318e);
}

function isWord(c: string): boolean {
  return isDigit(c) || isLetter(c) || isHangul(c);
}

function digitsAt(s: Text, i: number): number {
  let j = i;
  while (j < s.length && isDigit(s[j])) {
    j++;
  }
  return j - i;
}

// Whether i starts a group of thousands after a comma: the 234 of "1,234"
function inThousands(s: Text, i: number): boolean {
  return before(s, i) === "," && isDigit(before(s, i, 2)) && digitsAt(s, i) === 3;
}

// A number can start at i: no letter, digit, point, or thousands comma is written right before it ("1,3루" is a list).
function freeBefore(s: Text, i: number): boolean {
  const c = before(s, i);
  return !isDigit(c) && !isLetter(c) && c !== "." && !inThousands(s, i);
}

// Length of the longest word of a table at i, or 0.
function wordAt(s: Text, i: number, table: readonly string[]): number {
  let length = 0;
  for (const w of table) {
    if (size(w) > length && startsWith(s, i, w)) {
      length = size(w);
    }
  }
  return length;
}

// Length of a number at i, with groups of thousands and decimals ("1,234.5"), or 0.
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
    // Groups of thousands with spaces: "1 000 000"
    while (j === i + n || s[j - 4] === " ") {
      if (at(s, j) !== " " || digitsAt(s, j + 1) !== 3) {
        break;
      }
      j += 4;
    }
  }
  if (at(s, j) === "." && digitsAt(s, j + 1) > 0) {
    j += 1 + digitsAt(s, j + 1);
  }
  return j - i;
}

// The value of the digits of a number: "1,234" -> 1234
function valueOf(digits: string): Value {
  let value = 0n;
  for (const c of digits) {
    if (isDigit(c)) {
      value = value * 10n + BigInt(c);
    }
  }
  return value > MAX_VALUE ? MAX_VALUE : value;
}

// The digits of a number alone, without leading zeros: "0,012" -> "12", "0" -> ""
function digitsOf(number: string): string {
  let digits = "";
  for (const c of number) {
    if (isDigit(c) && !(digits === "" && c === "0")) {
      digits += c;
    }
  }
  return digits;
}

// The sum of two runs of digits: "9" + "11" -> "20"
function add(a: string, b: string): string {
  let sum = "";
  let carry = 0;
  for (let k = 0; k < a.length || k < b.length || carry > 0; k++) {
    const d =
      carry + (k < a.length ? Number(a[a.length - 1 - k]) : 0) + (k < b.length ? Number(b[b.length - 1 - k]) : 0);
    sum = String(d % 10) + sum;
    carry = Math.floor(d / 10);
  }
  return digitsOf(sum);
}

function join(a: string, b: string): string {
  return a === "" ? b : b === "" ? a : `${a} ${b}`;
}

// Whether words end in a final consonant, which picks a particle: "칠과", "사와"
function closed(words: string): boolean {
  const c = words === "" ? 0 : words.charCodeAt(words.length - 1);
  return c >= 0xac00 && c <= 0xd7a3 && (c - 0xac00) % 28 !== 0;
}

// Words with the topic particle: "십은", "오는"
function topic(words: string): string {
  return words + (closed(words) ? TOPIC : TOPIC_OPEN);
}

// The particle "and" after words: "칠과", "사와"
function withParticle(words: string): string {
  return closed(words) ? WITH : WITH_OPEN;
}

// ----- Words of numbers -----

// Digits one by one: Sino-Korean, or 공 for 0 in a code (K9)
function eachDigit(digits: string, code: boolean): string {
  let words = "";
  for (const c of digits) {
    if (isDigit(c)) {
      words += c === "0" && code ? CODE_ZERO : DIGITS[Number(c)];
    }
  }
  return words;
}

// A whole number in Sino-Korean, by groups of four digits with a space after each (K2.2, K2.3): 1234567 ->
// "백이십삼만 사천오백육십칠"; a 1 before 십, 백, 천, and 만 is silent. Past the groups of 경, digit by digit. A value
// is read as its digits.
function sinoValue(number: string | Value): string {
  const digits = digitsOf(typeof number === "bigint" ? number.toString() : number);
  if (digits === "") {
    return DIGITS[0];
  }
  const groups = Math.ceil(digits.length / 4);
  if (groups > GROUP_UNITS.length) {
    return eachDigit(digits, true);
  }
  let words = "";
  for (let k = groups - 1; k >= 0; k--) {
    const end = digits.length - 4 * k;
    const group = digits.slice(Math.max(0, end - 4), end);
    let part = "";
    for (let p = group.length - 1; p >= 0; p--) {
      const d = Number(group[group.length - 1 - p]);
      if (d > 0) {
        part += (d === 1 && p > 0 ? "" : DIGITS[d]) + DIGIT_UNITS[p];
      }
    }
    if (part === "") {
      continue;
    }
    words = join(words, (part === DIGITS[1] && k === 1 ? "" : part) + GROUP_UNITS[k]);
  }
  return words;
}

// A number such as "-1,234.5" in Sino-Korean ("마이너스 천이백삼십사 점 오"); longer than 20 digits, digit by digit.
function sino(number: string): string {
  let sign = "";
  if (number.startsWith("-")) {
    sign = `${NEGATIVE} `;
    number = number.slice(1);
  }
  const point = number.indexOf(".");
  const integer = point === -1 ? number : number.slice(0, point);
  const digits = [...integer].filter(isDigit).length;
  let words = digits > 20 ? eachDigit(integer, true) : sinoValue(integer);
  if (point !== -1) {
    words += ` ${POINT} ${eachDigit(number.slice(point + 1), false)}`;
  }
  return sign + words;
}

// A native number from 1 to 99 (K3.1): standalone ("스물하나") or before a counter ("스물한", "스무")
function native(n: Value, counting: boolean): string {
  if (counting && n === 20n) {
    return TWENTY;
  }
  return NATIVE_TENS[Number(n / 10n)] + (counting ? NATIVE_COUNTING : NATIVE)[Number(n % 10n)];
}

// ----- Quantities: a number with its scale words -----

interface Quantity {
  length: number;
  words: string; // In Sino-Korean
  whole: boolean; // No decimals
  value: Value; // If whole
}

// A number at i with the scale words written after it (K2.4): "83만8천", "1억2천만", "1.5억", "3천억".
function quantityAt(s: Text, i: number): Quantity | undefined {
  const n = numberAt(s, i);
  if (n === 0) {
    return undefined;
  }
  const first = str(s, i, i + n);
  if (first.includes(".")) {
    // A decimal keeps its scale glued: "1.5억" -> "일 점 오억"
    let j = i + n;
    let scale = "";
    if (isOneOf(at(s, j), SMALL_SCALES)) {
      scale += s[j++];
    }
    if (isOneOf(at(s, j), LARGE_SCALES)) {
      scale += s[j++];
    }
    return { length: j - i, words: sino(first) + scale, whole: false, value: 0n };
  }
  let total = ""; // Its digits
  let j = i;
  for (;;) {
    const m = numberAt(s, j);
    // Past 20 digits a chunk is read digit by digit
    if (m === 0 || m > 20 || str(s, j, j + m).includes(".")) {
      break;
    }
    let chunk = digitsOf(str(s, j, j + m));
    let k = j + m;
    const small = isOneOf(at(s, k), SMALL_SCALES) ? SMALL_SCALES.indexOf(s[k]) : -1;
    if (small !== -1) {
      chunk += "0".repeat(chunk === "" ? 0 : small + 1);
      k++;
    }
    let large = false;
    // Not the 경 of 경기: "3경기" -> "세 경기"
    const big = isOneOf(at(s, k), LARGE_SCALES) && !startsWith(s, k, GAMES) ? LARGE_SCALES.indexOf(s[k]) : -1;
    if (big !== -1) {
      chunk += "0".repeat(chunk === "" ? 0 : 4 * (big + 1));
      k++;
      large = true;
    }
    const sum = add(total, chunk);
    // Past the groups of 경, the scale stays as written: "10000경" -> "만경"
    if (sum.length > 4 * GROUP_UNITS.length) {
      break;
    }
    total = sum;
    j = k;
    if (!large) {
      break;
    }
  }
  if (j === i) {
    return { length: n, words: sino(first), whole: false, value: 0n };
  }
  return { length: j - i, words: sinoValue(total), whole: true, value: valueOf(total) };
}

// ----- Counters -----

// The word before i, back to a space: "루이 14세" -> "루이"
function wordBefore(s: Text, i: number): string {
  const end = before(s, i) === " " ? i - 1 : i;
  let start = end;
  while (start > 0 && s[start - 1] !== " ") {
    start--;
  }
  return str(s, start, end);
}

// A counter at i that a particle, an ending, or no Hangul follows: its length and whether it takes native numbers
interface Counter {
  length: number;
  native: boolean;
}

function counterAt(s: Text, i: number): Counter {
  const a = wordAt(s, i, NATIVE_COUNTERS);
  const b = wordAt(s, i, SINO_COUNTERS);
  const n = Math.max(a, b);
  if (n === 0) {
    return { length: 0, native: false };
  }
  // 개 counts before a noun too: "5개광역시" -> "다섯 개광역시"
  const piece = n === 1 && a === 1 && startsWith(s, i, PIECE);
  if (isHangul(at(s, i + n)) && wordAt(s, i + n, PARTICLES) === 0 && !piece) {
    return { length: 0, native: false };
  }
  return { length: n, native: a >= b };
}

// The words of a quantity before a counter (K3, K4): "3명" -> "세 명", "6월" -> "유월", "2번째" -> "두 번째"
function counted(
  q: Quantity,
  c: string,
  nativeCounter: boolean,
  s: Text,
  start: number,
  end: number,
  prefixed: boolean,
): string {
  const small = q.whole && q.value >= 1n && q.value <= 99n && !prefixed;
  if (c === MONTH && q.whole && q.value >= 1n && q.value <= 12n) {
    return MONTHS[Number(q.value)];
  }
  if (c === ORDINAL_SHORT && small) {
    return (q.value === 1n ? FIRST : native(q.value, false)) + c;
  }
  if (c === ORDINAL && small) {
    return `${q.value === 1n ? FIRST : native(q.value, true)} ${c}`;
  }
  if (c === REGNAL && REGNAL_NAMES.some((name) => wordBefore(s, start) === name)) {
    return q.words + c;
  }
  let useNative = nativeCounter && small;
  // "20대" counts ages, "5대 대통령" a rank; "3대가", "2대 이상", "20 대만", "자동차 3대" count cars
  const more = at(s, end) === " " && wordAt(s, end + 1, AMOUNTS) > 0;
  const age = q.value % 10n === 0n && at(s, start + q.length) !== " ";
  const machine = MACHINE_WORDS.includes(wordBefore(s, start));
  if (c === MACHINES && !machine && (age || !(isHangul(at(s, end)) || more))) {
    useNative = false;
  }
  // 개 before a noun as before a limited counter: "5개광역시" -> "다섯 개광역시", "65개소" -> "육십오 개소"
  const piece = c === PIECE && isHangul(at(s, end)) && wordAt(s, end, PARTICLES) === 0;
  const limit = NATIVE_LIMITS.get(piece ? COUNTRIES : c);
  if (limit !== undefined && q.value > BigInt(limit)) {
    useNative = false;
  }
  if (c === HOUR && q.value > 12n) {
    useNative = false;
  }
  if (c === NUMBER) {
    const k = at(s, end) === " " ? end + 1 : end;
    // A number's name: before a numbered noun, a mark, or 이, 으로, 을 ("1번으로", "6번)"); else a count
    const particle = str(s, end, end + wordAt(s, end, PARTICLES));
    const name =
      wordAt(s, k, NUMBERED_NOUNS) > 0 ||
      (!isHangul(at(s, end)) && at(s, end) !== " ") ||
      NAME_PARTICLES.includes(particle);
    useNative = useNative && !name;
  }
  return `${useNative ? native(q.value, true) : q.words} ${c}`;
}

// ----- Passes -----

const SIGNS: readonly [string, string][] = [
  ["×", TIMES],
  ["÷", DIVIDED],
];

// A unit at i that no letter or digit continues
function unitAt(s: Text, i: number): Unit | undefined {
  let found: Unit | undefined;
  for (const unit of UNITS) {
    if ((found === undefined || size(unit.symbol) > size(found.symbol)) && startsWith(s, i, unit.symbol)) {
      const next = at(s, i + size(unit.symbol));
      if (!isLetter(next) && !isDigit(next)) {
        found = unit;
      }
    }
  }
  return found;
}

function isTemperature(unit: Unit): boolean {
  return unit.word === DEGREES;
}

// An equation of numbers: "5 - 3 = 2" -> "오 빼기 삼은 이", "5% - 3% = 2%" -> "오 퍼센트 빼기 삼 퍼센트는 이 퍼센트".
// Read first, so the - between percentages isn't a range.
function readEquation(s: Text, i: number): Reading | undefined {
  if (!freeBefore(s, i) || before(s, i) === "-") {
    return undefined;
  }
  const space = (k: number): number => k + (at(s, k) === " " ? 1 : 0);
  const term = (k: number): [string, number] | undefined => {
    const q = quantityAt(s, k);
    if (q === undefined) {
      return undefined;
    }
    const end = k + q.length;
    return at(s, end) === "%" ? [`${q.words} ${PERCENT_WORD}`, end + 1] : [q.words, end];
  };
  const first = term(i);
  if (first === undefined) {
    return undefined;
  }
  let [words, k] = first;
  let operations = 0;
  for (;;) {
    const j = space(k);
    const c = at(s, j);
    const operation =
      c === "+" ? PLUS : c === "-" || c === "−" ? SUBTRACTED : c === "×" ? TIMES : c === "÷" ? DIVIDED : undefined;
    if (operation === undefined) {
      break;
    }
    const next = term(space(j + 1));
    if (next === undefined) {
      break;
    }
    words += ` ${operation} ${next[0]}`;
    k = next[1];
    operations++;
  }
  let j = space(k);
  if (operations === 0 || at(s, j) !== "=") {
    return undefined;
  }
  const right = term(space(j + 1));
  if (right === undefined || (isWord(at(s, right[1])) && wordAt(s, right[1], PARTICLES) === 0)) {
    // "2+2=4라는": a particle may follow
    return undefined;
  }
  j = right[1];
  return { length: j - i, words: `${topic(words)} ${right[0]}` };
}

// Signs between words, company forms, Roman numeral characters, and numbers read digit by digit after a word.
function readSign(s: Text, i: number): Reading | undefined {
  const c = at(s, i);
  if (c === "㈜") {
    return { length: 1, words: COMPANY };
  }
  if (startsWith(s, i, COMPANY_SHORT)) {
    return { length: size(COMPANY_SHORT), words: COMPANY };
  }
  const p = c === "" ? 0 : c.codePointAt(0)!;
  if (p >= 0x2160 && p <= 0x216b && !isDigit(at(s, i + 1)) && !isLetter(at(s, i + 1))) {
    return { length: 1, words: sinoValue(BigInt(p - 0x2160 + 1)) };
  }
  // A hashtag; but not after a word, "C#"
  if (c === "#" && !isWord(before(s, i)) && (isHangul(at(s, i + 1)) || isLetter(at(s, i + 1)))) {
    return { length: 1, words: HASHTAG };
  }
  if (startsWith(s, i, " & ")) {
    return { length: 3, words: ` ${AND} ` };
  }
  // But "S&P", one letter on each side, as written
  if (
    c === "&" &&
    !(isLetter(before(s, i)) && isLetter(at(s, i + 1)) && !isLetter(before(s, i, 2)) && !isLetter(at(s, i + 2)))
  ) {
    return { length: 1, words: isLetter(before(s, i)) ? ` ${AND} ` : AND };
  }
  // The news agency: "뉴스1" -> "뉴스원", but "뉴스일" in a photo credit ("2021.10.1/뉴스1")
  if (startsWith(s, i, NEWS_AGENCY) && !isDigit(at(s, i + size(NEWS_AGENCY)))) {
    return { length: size(NEWS_AGENCY), words: before(s, i) === "/" ? NEWS_AGENCY_CREDIT : NEWS_AGENCY_NAME };
  }
  const r = wordAt(s, i, ROMANS);
  if (r > 0 && !isLetter(before(s, i)) && !isLetter(at(s, i + r)) && !isDigit(at(s, i + r))) {
    return { length: r, words: sinoValue(romanValue(str(s, i, i + r))!) };
  }
  const n = numberAt(s, i);
  if (n > 0 && freeBefore(s, i) && before(s, i) !== "-") {
    // Scientific notation: "1.5e-3" -> "일 점 오 곱하기 십의 마이너스 삼 승"
    let k = i + n + 1;
    const minus = at(s, k) === "-";
    k += isOneOf(at(s, k), "-+") ? 1 : 0;
    const e = digitsAt(s, k);
    if (isOneOf(at(s, i + n), "eE") && digitsAt(s, i) <= 3 && e > 0 && e <= 3 && !isWord(at(s, k + e))) {
      return {
        length: k + e - i,
        words: `${sino(str(s, i, i + n))} ${TIMES} ${DIGIT_UNITS[1]}${OF} ${minus ? `${NEGATIVE} ` : ""}${sino(str(s, k, k + e))} ${POWER}`,
      };
    }
    // A relation between numbers: "1=1" -> "일은 일", "10 > 5" -> "십은 오보다 크다"
    k = i + n + (at(s, i + n) === " " ? 1 : 0);
    for (const [sign, word] of RELATIONS) {
      if (!startsWith(s, k, sign)) {
        continue;
      }
      const l = k + size(sign) + (at(s, k + size(sign)) === " " ? 1 : 0);
      const m = numberAt(s, l);
      if (m === 0 || isWord(at(s, l + m))) {
        break;
      }
      const left = `${topic(sino(str(s, i, i + n)))} `;
      if (word === "") {
        return { length: l - i, words: left };
      }
      const right = sino(str(s, l, l + m));
      const than = sign === "≠" ? withParticle(right) : THAN;
      return { length: l + m - i, words: `${left}${right}${than} ${word}` };
    }
  }
  for (const [sign, word] of COMPARISONS) {
    // Not an angle bracket: "<2020년 국방백서>"; one space may follow: "< 5"; a particle may follow, on the word:
    // "≥ 18인" -> "십팔 이상인"
    const k = i + size(sign) + (at(s, i + size(sign)) === " " ? 1 : 0);
    const q = startsWith(s, i, sign) && isDigit(at(s, k)) && !isWord(before(s, i)) ? quantityAt(s, k) : undefined;
    if (q !== undefined && (!isHangul(at(s, k + q.length)) || wordAt(s, k + q.length, NAME_PARTICLES) > 0)) {
      return { length: k + q.length - i, words: `${q.words} ${word}` };
    }
  }
  // About a number: "~50", "≈ 3.14" -> "약 오십", "약 삼 점 일사"; but a range: "10 ~50"
  const about = i + 1 + (at(s, i + 1) === " " ? 1 : 0);
  if (
    isDigit(at(s, about)) &&
    (c === "≈" ||
      (c === "~" &&
        about === i + 1 &&
        (before(s, i) === "" || isOneOf(before(s, i), " (")) &&
        !isWord(before(s, i, 2)) &&
        !isOneOf(before(s, i, 2), "%)")))
  ) {
    return { length: about - i, words: `${APPROXIMATELY} ` };
  }
  for (const [character, numerator, denominator] of FRACTION_CHARACTERS) {
    if (c === character) {
      return {
        length: 1,
        words: `${isDigit(before(s, i)) ? " " : ""}${sinoValue(BigInt(denominator))}${FRACTION} ${sinoValue(BigInt(numerator))}`,
      };
    }
  }
  // "D-1" -> "D 마이너스 일"
  if (c === "D" && at(s, i + 1) === "-" && isDigit(at(s, i + 2)) && !isLetter(before(s, i))) {
    return { length: 2, words: `D ${NEGATIVE} ` };
  }
  // + between words, glued or spaced: "출루율+장타율", "60% + 네티즌"
  const wordEnd = (k: number): boolean => isWord(before(s, k)) || isOneOf(before(s, k), "%)");
  if (c === "+" && wordEnd(i) && (isWord(at(s, i + 1)) || at(s, i + 1) === "(")) {
    return { length: 1, words: ` ${PLUS} ` };
  }
  if (startsWith(s, i, " + ") && wordEnd(i) && isWord(at(s, i + 3))) {
    return { length: 3, words: ` ${PLUS} ` };
  }
  for (const [sign, word] of SIGNS) {
    if (c === sign && isDigit(before(s, i)) && isDigit(at(s, i + 1))) {
      return { length: 1, words: ` ${word} ` };
    }
    if (c === " " && at(s, i + 1) === sign && at(s, i + 2) === " " && isDigit(before(s, i)) && isDigit(at(s, i + 3))) {
      return { length: 3, words: ` ${word} ` };
    }
  }
  // A dimension or a product: "1920x1080", "105x55cm"; not a hexadecimal number, "0x1F"
  if (c === "x" && isDigit(before(s, i)) && isDigit(at(s, i + 1))) {
    let a = i;
    while (a > 0 && isDigit(at(s, a - 1))) {
      a--;
    }
    const b = i + 1 + digitsAt(s, i + 1);
    if (!isLetter(before(s, a)) && str(s, a, i) !== "0" && (!isLetter(at(s, b)) || unitAt(s, b) !== undefined)) {
      return { length: 1, words: ` ${TIMES} ` };
    }
  }
  if ((startsWith(s, i, "vs") || startsWith(s, i, "VS")) && !isLetter(before(s, i)) && !isLetter(at(s, i + 2))) {
    return { length: at(s, i + 2) === "." ? 3 : 2, words: SCORE };
  }
  const w = wordAt(s, i, DIGIT_WORDS);
  if (w > 0 && !isHangul(before(s, i)) && !isLetter(before(s, i))) {
    const space = at(s, i + w) === " " ? 1 : 0; // "코로나 19"
    const n = digitsAt(s, i + w + space);
    const e = i + w + space + n;
    if (n > 0 && !isDigit(at(s, e)) && at(s, e) !== ".") {
      return { length: e - i, words: str(s, i, i + w + space) + eachDigit(str(s, i + w + space, e), false) };
    }
  }
  return undefined;
}

// A month and a day that exist (2월 30일 doesn't; 29 passes, the year is unknown here)
const DAYS = [31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
function isDate(month: Value, day: Value): boolean {
  return month >= 1n && month <= 12n && day >= 1n && day <= BigInt(DAYS[Number(month) - 1]);
}

// "2024.10.9.", "2024. 10. 9.", "2024-10-09", "2024/10/9" (K5.3); "'24년" (K5.5); "6·25", "3·1절" digit by digit.
function readDate(s: Text, i: number): Reading | undefined {
  if (at(s, i) === "'" && !isDigit(before(s, i)) && digitsAt(s, i + 1) === 2 && startsWith(s, i + 3, YEAR)) {
    return { length: 3 + size(YEAR), words: `${sino(str(s, i + 1, i + 3))} ${YEAR}` };
  }
  const afterSentence = before(s, i) === "." && isHangul(before(s, i, 2));
  if (!isDigit(at(s, i)) || !(freeBefore(s, i) || afterSentence) || isOneOf(before(s, i), "-/")) {
    return undefined;
  }
  const a = digitsAt(s, i);
  // A day named by its date, not a list ("60·70·80대"): "6·25", "9·19", and "4.19" digit by digit
  if (a <= 2 && isOneOf(at(s, i + a), "·・.") && !isOneOf(before(s, i), "·・")) {
    const b = digitsAt(s, i + a + 1);
    const e = i + a + 1 + b;
    const next = at(s, e);
    const month = valueOf(str(s, i, i + a));
    const day = valueOf(str(s, i + a + 1, e));
    const dot = at(s, i + a) === ".";
    const named = NAMED_DAYS.some(([m, d]) => month === BigInt(m) && day === BigInt(d));
    const date = DATE_DAYS.some(([m, d]) => month === BigInt(m) && day === BigInt(d));
    // After a dot, only a named day before a word: "4.19와", "5.18 민주묘지"; never "4.3배", "4.3%"
    const wordAfter = isHangul(next)
      ? counterAt(s, e).length === 0
      : next === " " && isHangul(at(s, e + 1)) && counterAt(s, e + 1).length === 0;
    if (
      b >= 1 &&
      b <= 2 &&
      !isDigit(next) &&
      !isLetter(next) &&
      !isOneOf(next, "·・") &&
      isDate(month, day) &&
      counterAt(s, e).length === 0 &&
      (!dot || ((named || date) && wordAfter))
    ) {
      if (date) {
        return { length: e - i, words: `${MONTHS[Number(month)]} ${sinoValue(day)} ${DAY}` };
      }
      // From October as two numbers: "12·12" -> "십이·십이"
      if (month >= 10n && !named) {
        return { length: e - i, words: sino(str(s, i, i + a)) + s[i + a] + sino(str(s, i + a + 1, e)) };
      }
      return { length: e - i, words: eachDigit(str(s, i, i + a), false) + eachDigit(str(s, i + a + 1, e), false) };
    }
  }
  if (a !== 4) {
    return undefined;
  }
  const separator = at(s, i + 4);
  if (!isOneOf(separator, ".-/")) {
    return undefined;
  }
  const gap = separator === "." && at(s, i + 5) === " " ? 1 : 0;
  const j = i + 5 + gap;
  const m = digitsAt(s, j);
  if (m === 0 || m > 2 || at(s, j + m) !== separator) {
    return undefined;
  }
  const k = j + m + 1 + (gap && at(s, j + m + 1) === " " ? 1 : 0);
  const d = digitsAt(s, k);
  const month = valueOf(str(s, j, j + m));
  const day = valueOf(str(s, k, k + d));
  if (
    d === 0 ||
    d > 2 ||
    !isDate(month, day) ||
    isDigit(at(s, k + d)) ||
    (at(s, k + d) === "." && isDigit(at(s, k + d + 1)))
  ) {
    return undefined;
  }
  const end = k + d + (separator === "." && at(s, k + d) === "." ? 1 : 0);
  return {
    length: end - i,
    words: `${sino(str(s, i, i + 4))} ${YEAR} ${MONTHS[Number(month)]} ${sino(str(s, k, k + d))} ${DAY}`,
  };
}

interface Clock {
  length: number;
  words: string;
}

// The hour of a clock (K6.1): native from 1 to 12, else Sino-Korean
function hourWords(hour: Value): string {
  return `${hour >= 1n && hour <= 12n ? native(hour, true) : sinoValue(hour)} ${HOUR}`;
}

// "14:30", "9:05:10" (K6.2); "2:01.35", a race time (minutes, seconds, and their fraction)
function clockAt(s: Text, i: number): Clock | undefined {
  const h = digitsAt(s, i);
  if (h === 0 || h > 2 || at(s, i + h) !== ":" || digitsAt(s, i + h + 1) !== 2) {
    return undefined;
  }
  const hour = valueOf(str(s, i, i + h));
  const minute = valueOf(str(s, i + h + 1, i + h + 3));
  let j = i + h + 3;
  // The fraction after a point or a comma: "2:09,02"; but not a list, "14:30,15:00"
  let f = isOneOf(at(s, j), ".,") ? digitsAt(s, j + 1) : 0;
  if (at(s, j) === "," && (f > 3 || at(s, j + 1 + f) === ":")) {
    f = 0;
  }
  if (f > 0) {
    if (minute > 59n) {
      return undefined;
    }
    return {
      length: j + 1 + f - i,
      words: `${sinoValue(hour)} ${MINUTE} ${sino(`${str(s, i + h + 1, i + h + 3)}.${str(s, j + 1, j + 1 + f)}`)} ${SECOND}`,
    };
  }
  if (hour > 24n || minute > 59n || isDigit(at(s, j))) {
    return undefined;
  }
  let words = hourWords(hour);
  // Zeros are read only at midnight with seconds: "00:00:00" -> "영 시 영 분 영 초", but "00:00" -> "영 시"
  const midnight = hour === 0n && at(s, j) === ":" && digitsAt(s, j + 1) === 2;
  if (minute > 0n || midnight) {
    words += ` ${sinoValue(minute)} ${MINUTE}`;
  }
  if (at(s, j) === ":" && digitsAt(s, j + 1) === 2) {
    const second = valueOf(str(s, j + 1, j + 3));
    if (second > 59n) {
      return undefined;
    }
    words += second > 0n || midnight ? ` ${sinoValue(second)} ${SECOND}` : "";
    j += 3;
  }
  return { length: j - i, words };
}

// A time or a range of times: "09:30~18:00" -> "아홉 시 삼십 분에서 십팔 시"; a pair that is no time is a score:
// "2:1" -> "이 대 일" (K8.2)
function readTime(s: Text, i: number): Reading | undefined {
  if (!isDigit(at(s, i)) || !freeBefore(s, i) || before(s, i) === ":") {
    return undefined;
  }
  const clock = clockAt(s, i);
  if (clock === undefined) {
    const a = digitsAt(s, i);
    const b = at(s, i + a) === ":" ? digitsAt(s, i + a + 1) : 0;
    const next = at(s, i + a + 1 + b);
    // "48:12분": minutes and seconds before the word for minutes, not a score
    if (a > 0 && a <= 2 && b === 2 && next === MINUTE && valueOf(str(s, i + a + 1, i + a + 3)) <= 59n) {
      const second = valueOf(str(s, i + a + 1, i + a + 3));
      return {
        length: a + 4,
        words: `${sino(str(s, i, i + a))} ${MINUTE}` + (second > 0n ? ` ${sinoValue(second)} ${SECOND}` : ""),
      };
    }
    if (a > 0 && a <= 2 && b > 0 && b <= 2 && !isDigit(next) && next !== ":" && next !== ".") {
      return {
        length: a + 1 + b,
        words: `${sino(str(s, i, i + a))} ${SCORE} ${sino(str(s, i + a + 1, i + a + 1 + b))}`,
      };
    }
    return undefined;
  }
  const j = i + clock.length;
  const k = at(s, j) === " " ? j + 1 : j;
  if (isOneOf(at(s, k), "~-")) {
    const l = at(s, k + 1) === " " ? k + 2 : k + 1;
    const end = clockAt(s, l);
    if (end !== undefined) {
      return { length: l + end.length - i, words: `${clock.words + RANGE_FROM} ${end.words}` };
    }
  }
  return { length: clock.length, words: clock.words };
}

// Phone numbers, account numbers, and numbers with a leading zero, digit by digit with 공 (K9)
function readCode(s: Text, i: number): Reading | undefined {
  // The groups of digits at j, joined by hyphens: [end, count, digits, words]
  const groupsAt = (j: number): [number, number, number, string] => {
    let count = 0;
    let digits = 0;
    let words = "";
    for (let n = digitsAt(s, j); n > 0; n = at(s, j) === "-" ? digitsAt(s, j + 1) : 0) {
      if (count > 0) {
        j++;
      }
      words = join(words, eachDigit(str(s, j, j + n), true));
      j += n;
      digits += n;
      count++;
    }
    return [j, count, digits, words];
  };
  // Groups apart with spaces, the last of four digits: "010 1234 5678"; the end, or 0
  const spacedAt = (j: number, low: number, high: number): number => {
    const a = digitsAt(s, j);
    const b = digitsAt(s, j + a + 1);
    const c = digitsAt(s, j + a + b + 2);
    const groups =
      a >= low &&
      a <= high &&
      at(s, j + a) === " " &&
      b >= 3 &&
      b <= 4 &&
      at(s, j + a + 1 + b) === " " &&
      c === 4 &&
      !isWord(at(s, j + a + b + c + 2)) &&
      at(s, j + a + b + c + 2) !== ".";
    return groups ? j + a + b + c + 2 : 0;
  };
  const spacedWords = (j: number, end: number): string =>
    [...str(s, j, end)].map((c) => (c === " " ? " " : eachDigit(c, true))).join("");
  // "+82-10-1234-5678", "+82 10 1234 5678"
  const country = digitsAt(s, i + 1);
  const spacedEnd = at(s, i) === "+" && at(s, i + 1 + country) === " " ? spacedAt(i + 2 + country, 1, 2) : 0;
  if (spacedEnd > 0 && country >= 1 && country <= 3 && !isDigit(before(s, i))) {
    return { length: spacedEnd - i, words: `${PLUS} ${spacedWords(i + 1, spacedEnd)}` };
  }
  if (
    at(s, i) === "+" &&
    !isDigit(before(s, i)) &&
    digitsAt(s, i + 1) >= 1 &&
    digitsAt(s, i + 1) <= 3 &&
    isOneOf(at(s, i + 1 + digitsAt(s, i + 1)), "- ")
  ) {
    const c = digitsAt(s, i + 1);
    const [end, count, digits, words] = groupsAt(i + 2 + c);
    if (count >= 2 && digits >= 7) {
      return { length: end - i, words: `${PLUS} ${eachDigit(str(s, i + 1, i + 1 + c), true)} ${words}` };
    }
  }
  // "(02)123-4567"
  if (at(s, i) === "(" && at(s, i + 1) === "0") {
    const a = digitsAt(s, i + 1);
    if (a >= 2 && a <= 3 && at(s, i + 1 + a) === ")") {
      const [end, count, digits, words] = groupsAt(i + 2 + a);
      if (count === 2 && digits >= 7 && digits <= 8) {
        return { length: end - i, words: `${eachDigit(str(s, i + 1, i + 1 + a), true)} ${words}` };
      }
    }
  }
  // After v, only a version: "v1.2.3" -> "v일 점 이 점 삼"
  const afterV = isOneOf(before(s, i), "vV") && !isLetter(before(s, i, 2));
  if (!isDigit(at(s, i)) || !(freeBefore(s, i) || afterV) || isOneOf(before(s, i), "-/:")) {
    return undefined;
  }
  const phoneEnd = at(s, i) === "0" && !afterV ? spacedAt(i, 2, 3) : 0;
  if (phoneEnd > 0) {
    return { length: phoneEnd - i, words: spacedWords(i, phoneEnd) };
  }
  const [end, count, digits, words] = groupsAt(i);
  const first = digitsAt(s, i);
  // A version, three or more groups with dots, a number each: "1.19.1" -> "일 점 십구 점 일"
  let j = i + first;
  if (at(s, j) === "." && digitsAt(s, j + 1) > 0) {
    let version = sino(str(s, i, i + first));
    let groups = 1;
    while (at(s, j) === "." && digitsAt(s, j + 1) > 0) {
      version += ` ${POINT} ${sino(str(s, j + 1, j + 1 + digitsAt(s, j + 1)))}`;
      j += 1 + digitsAt(s, j + 1);
      groups++;
    }
    if (groups >= 3 && !isLetter(at(s, j))) {
      return { length: j - i, words: version };
    }
  }
  if (afterV) {
    return undefined;
  }
  const phone = at(s, i) === "0" && first >= 2 && first <= 4 && count === 3 && digits >= 9 && digits <= 11;
  const service = count === 2 && first === 4 && digits === 8 && at(s, i) === "1" && isOneOf(at(s, i + 1), "568");
  const account = (count >= 3 && digits >= 10) || (count === 2 && digits >= 9);
  const decimal = at(s, end) === "." && isDigit(at(s, end + 1));
  // A particle may follow: "2026-118-4409로"
  if (
    (phone || service || account) &&
    !decimal &&
    !isLetter(at(s, end)) &&
    (!isHangul(at(s, end)) || wordAt(s, end, PARTICLES) > 0)
  ) {
    return { length: end - i, words };
  }
  // A long run of digits, without commas, is a code: "104721486", "HS코드 6307909000"
  if (
    count === 1 &&
    first >= 7 &&
    !isOneOf(at(s, end), ".,") &&
    counterAt(s, end).length === 0 &&
    !isLetter(at(s, end)) &&
    !isOneOf(before(s, i), "$€£¥₩") &&
    /[1-9]/.test(str(s, i + 1, i + first)) // But a round number as a number: "100000000" -> "일억"
  ) {
    return { length: first, words: eachDigit(str(s, i, i + first), true) };
  }
  // Service numbers: "112에", "119"
  if (
    first === 3 &&
    count === 1 &&
    !isOneOf(at(s, end), ".,") &&
    !isLetter(at(s, end)) &&
    counterAt(s, end).length === 0 &&
    SERVICE_NUMBERS.includes(Number(valueOf(str(s, i, i + 3))))
  ) {
    return { length: 3, words: eachDigit(str(s, i, i + 3), false) };
  }
  // A leading zero, not before a counter: "06236", "007"; but "07월"
  if (
    first >= 2 &&
    at(s, i) === "0" &&
    count === 1 &&
    !isOneOf(at(s, i + first), ".,") &&
    !(before(s, i) === " " && isDigit(before(s, i, 2))) && // Not a group of "1 000 000"
    counterAt(s, i + first).length === 0 &&
    !isLetter(at(s, i + first))
  ) {
    return { length: first, words: eachDigit(str(s, i, i + first), true) };
  }
  return undefined;
}

const SCALES: readonly [string, number][] = [
  [" trillion", 12],
  [" billion", 9],
  [" million", 6],
  ["T", 12],
  ["B", 9],
  ["M", 6],
];

// Billions and millions after an amount: "$59.7B" -> 597억, "$3.5 billion" -> 35억
function scaledAmount(s: Text, j: number, number: string): [number, string] | undefined {
  let zeros = 0;
  let length = 0;
  for (const [word, power] of SCALES) {
    if (startsWith(s, j, word) && !isLetter(at(s, j + word.length))) {
      zeros = power;
      length = word.length;
      break;
    }
  }
  if (zeros === 0) {
    return undefined;
  }
  const point = number.indexOf(".");
  const decimals = point === -1 ? 0 : number.length - point - 1;
  const digits = digitsOf(number);
  // Past the groups of 경, the scale stays as written: "$1000000000T"
  if (decimals > zeros || number.length > 20 || digits.length + zeros - decimals > 4 * GROUP_UNITS.length) {
    return undefined;
  }
  return [length, sinoValue(digits + "0".repeat(digits === "" ? 0 : zeros - decimals))];
}

// "$100" -> "백 달러", "€5-10" -> "오에서 십 유로", "₩5000" -> "오천 원" (K8.4), "-$50" -> "마이너스 오십 달러"
function readMoney(s: Text, i: number): Reading | undefined {
  const p = at(s, i) === "-" ? i + 1 : i;
  for (const { symbol, name } of CURRENCIES) {
    if (!startsWith(s, p, symbol) || isLetter(before(s, i)) || isDigit(before(s, i))) {
      continue;
    }
    const j = p + size(symbol) + (at(s, p + size(symbol)) === " " ? 1 : 0);
    const q = quantityAt(s, j);
    if (q === undefined) {
      return undefined;
    }
    let words = q.words;
    let end = j + q.length;
    const scaled = scaledAmount(s, end, str(s, j, j + q.length));
    if (scaled !== undefined) {
      words = scaled[1];
      end += scaled[0];
    } else if (isOneOf(at(s, end), "-~")) {
      // The symbol may come again: "$10-$20"
      const h = end + 1 + (startsWith(s, end + 1, symbol) ? size(symbol) : 0);
      const high = quantityAt(s, h);
      if (high !== undefined) {
        words += `${RANGE_FROM} ${high.words}`;
        end = h + high.length;
      }
    }
    const space = at(s, end) === " " ? 1 : 0;
    if (startsWith(s, end + space, name)) {
      end += space + size(name);
    }
    return { length: end - i, words: `${p > i ? `${NEGATIVE} ` : ""}${words} ${name}` };
  }
  return undefined;
}

// A duration in h, m, and s, in this order: "2h 30m" -> "두 시간 삼십 분", "1h 5m 10s"; m alone is a metre
function durationAt(s: Text, i: number): Reading | undefined {
  let words = "";
  let end = i;
  let next = 0; // The first of h, m, s allowed
  let first = 3;
  let parts = 0;
  for (let j = i; ; j = end + 1) {
    const n = digitsAt(s, j);
    const c = at(s, j + n);
    const u = n > 0 && n <= 3 && c !== "" ? "hms".indexOf(c) : -1;
    if (u === -1 || u < next || isWord(at(s, j + n + 1))) {
      break;
    }
    const v = valueOf(str(s, j, j + n));
    words = join(
      words,
      u === 0
        ? `${v >= 1n && v <= 99n ? native(v, true) : sinoValue(v)} ${HOURS}`
        : `${sinoValue(v)} ${u === 1 ? MINUTE : SECOND}`,
    );
    first = Math.min(first, u);
    next = u + 1;
    parts++;
    end = j + n + 1;
    if (at(s, end) !== " ") {
      break;
    }
  }
  if (parts < 2 || (first > 0 && next < 3)) {
    return undefined;
  }
  return { length: end - i, words };
}

// "25kg" -> "이십오 킬로그램", "3~5%" -> "삼에서 오 퍼센트", "100km/h" -> "시속 백 킬로미터", "-5℃" -> "영하 오 도"
function readMeasure(s: Text, i: number): Reading | undefined {
  // A unit with 당 and no number: "ℓ당", "㎡당", "kWh당" -> "리터당", "제곱미터당", "킬로와트시당"
  const perUnit = isDigit(before(s, i)) || isLetter(before(s, i)) ? undefined : unitAt(s, i);
  if (perUnit !== undefined && perUnit.per === "" && at(s, i + size(perUnit.symbol)) === PER) {
    return { length: size(perUnit.symbol), words: perUnit.word };
  }
  const negative = at(s, i) === "-" && freeBefore(s, i) && isDigit(at(s, i + 1));
  const positive = at(s, i) === "+" && freeBefore(s, i) && isDigit(at(s, i + 1));
  const start = negative || positive ? i + 1 : i;
  if (!isDigit(at(s, start)) || (start === i && !freeBefore(s, i)) || isOneOf(before(s, i), "-+")) {
    return undefined;
  }
  // The denominator of "1/2kg", read below with its numerator
  if (start === i && before(s, i) === "/" && isDigit(before(s, i, 2))) {
    return undefined;
  }
  const duration = start === i ? durationAt(s, i) : undefined;
  if (duration !== undefined) {
    return duration;
  }
  // A fraction before a unit: "1/2kg" -> "이분의 일 킬로그램"
  const x = digitsAt(s, start);
  const y = digitsAt(s, start + x + 1);
  if (x <= 3 && at(s, start + x) === "/" && y > 0 && y <= 3 && valueOf(str(s, start + x + 1, start + x + 1 + y)) > 0n) {
    const unit = unitAt(s, start + x + 1 + y);
    if (unit !== undefined && unit.per === "" && unit.symbol !== "K") {
      return {
        length: start + x + 1 + y + size(unit.symbol) - i,
        words: `${sino(str(s, start + x + 1, start + x + 1 + y))}${FRACTION} ${sino(str(s, start, start + x))} ${unit.word}`,
      };
    }
  }
  const a = quantityAt(s, start)!;
  const j = start + a.length;
  let b: Quantity | undefined;
  if (isOneOf(at(s, j), "~-") && isDigit(at(s, j + 1))) {
    b = quantityAt(s, j + 1);
  }
  const unitAfter = (k: number): [Unit | undefined, number] => {
    // Kelvin only apart from its number: "273 K", but "4K"
    const unit = unitAt(s, k);
    if (unit !== undefined && unit.symbol !== "K") {
      return [unit, k + size(unit.symbol)];
    }
    // After a space, a unit of one letter only before the end or a mark: "(76 m)"
    const spaced = at(s, k) === " " ? unitAt(s, k + 1) : undefined;
    if (
      spaced !== undefined &&
      (!(size(spaced.symbol) === 1 && isLetter(spaced.symbol)) ||
        k + 2 === s.length ||
        isOneOf(at(s, k + 2), ").,;!?") ||
        isHangul(at(s, k + 2)))
    ) {
      return [spaced, k + 1 + size(spaced.symbol)];
    }
    return [undefined, k];
  };
  let words = "";
  let unit: Unit | undefined;
  let end = j;
  if (b !== undefined) {
    [unit, end] = unitAfter(j + 1 + b.length);
    if (unit !== undefined) {
      words = `${a.words + RANGE_FROM} ${b.words}`;
    }
  }
  if (unit === undefined) {
    [unit, end] = unitAfter(j);
    words = a.words;
    // "10%~20%", "50% - 70%", "-5%~-2%"; a spaced hyphen after a negative number is a dash
    const k =
      startsWith(s, end, " ~ ") || (startsWith(s, end, " - ") && !negative)
        ? end + 3
        : isOneOf(at(s, end), "~-")
          ? end + 1
          : 0;
    const minus = k > 0 && at(s, k) === "-" && at(s, k - 1) !== "-" ? 1 : 0;
    if (unit !== undefined && k > 0 && isDigit(at(s, k + minus))) {
      const c = quantityAt(s, k + minus)!;
      const [next, nextEnd] = unitAfter(k + minus + c.length);
      if (next === unit) {
        const below = minus ? `${isTemperature(unit) ? BELOW_ZERO : NEGATIVE} ` : "";
        words += ` ${unit.word}${RANGE_FROM} ${below}${c.words}`;
        end = nextEnd;
      }
    }
  }
  if (unit === undefined) {
    return undefined;
  }
  const sign = negative ? `${isTemperature(unit) ? BELOW_ZERO : NEGATIVE} ` : positive ? `${PLUS} ` : "";
  let per = unit.per === "" || str(s, 0, i).endsWith(`${unit.per} `) ? "" : `${unit.per} `;
  // A rate, read with 당 before the number: "100 MB/s" -> "초당 백 메가바이트", "10 €/m²" -> "제곱미터당 십 유로"
  const by = at(s, end) === "/" ? unitAt(s, end + 1) : undefined;
  if (unit.per === "" && at(s, end) === "/") {
    const letter = at(s, end + 1);
    const word =
      by !== undefined && by.per === ""
        ? by.word
        : isOneOf(letter, "sh") && !isWord(at(s, end + 2))
          ? letter === "s"
            ? SECOND
            : HOURS
          : "";
    if (word !== "") {
      per = `${word}${PER} `;
      end += 1 + (by !== undefined ? size(by.symbol) : 1);
    }
  }
  // A video resolution: "1080p" -> "천팔십 피"
  const word =
    unit.symbol === "p" && b === undefined && a.whole && a.value <= 4320n && RESOLUTIONS.includes(Number(a.value))
      ? PROGRESSIVE
      : unit.word;
  return { length: end - i, words: `${per}${sign}${words} ${word}` };
}

// "1/2" -> "이분의 일" (K7.3); "3/4분기" -> "삼사 분기"; "4⅔이닝", normalized to "4 2/3", -> "사와 삼분의 이"
function readFraction(s: Text, i: number): Reading | undefined {
  const w = digitsAt(s, i);
  if (w > 0 && w <= 3 && freeBefore(s, i) && at(s, i + w) === " ") {
    const k = i + w + 1;
    const x = at(s, k);
    const y = at(s, k + 2);
    if (
      isDigit(x) &&
      at(s, k + 1) === "/" &&
      isOneOf(y, "234") &&
      x! < y! &&
      x! > "0" &&
      !isDigit(at(s, k + 3)) &&
      !isOneOf(at(s, k + 3), "/.")
    ) {
      const whole = sino(str(s, i, i + w));
      return {
        length: k + 3 - i,
        words: `${whole}${withParticle(whole)} ${sino(y!)}${FRACTION} ${sino(x!)}`,
      };
    }
  }
  const a = digitsAt(s, i);
  if (a === 0 || a > 3 || !freeBefore(s, i) || before(s, i) === "/" || at(s, i + a) !== "/") {
    return undefined;
  }
  const b = digitsAt(s, i + a + 1);
  const end = i + a + 1 + b;
  // Not over zero: "1/0" isn't a fraction
  if (
    b === 0 ||
    b > 3 ||
    isOneOf(at(s, end), "/.") ||
    isLetter(at(s, end)) ||
    isDigit(at(s, end)) ||
    /^0+$/.test(str(s, i + a + 1, end))
  ) {
    return undefined;
  }
  const numerator = sino(str(s, i, i + a));
  const denominator = sino(str(s, i + a + 1, end));
  if (startsWith(s, end, QUARTER)) {
    return { length: end - i, words: `${numerator}${denominator} ` };
  }
  return { length: end - i, words: `${denominator}${FRACTION} ${numerator}` };
}

// Ranges and scores (K8.1, K8.2, K3.5): "3~5일" -> "삼에서 오 일", "2~3개" -> "두세 개", "10~20명" -> "열에서 스무 명",
// "9~10월" -> "구월에서 시월", "3-1로" -> "삼 대 일로", "3대1" -> "삼 대 일"
function readRange(s: Text, i: number): Reading | undefined {
  // A range from below zero: "-5~4도" -> "영하 오에서 사 도"
  const negative = at(s, i) === "-" && isDigit(at(s, i + 1)) && freeBefore(s, i) && !isHangul(before(s, i));
  const start = negative ? i + 1 : i;
  if (!isDigit(at(s, start)) || !freeBefore(s, i) || before(s, i) === "-") {
    return undefined;
  }
  const a = quantityAt(s, start)!;
  const j = start + a.length;
  if (!negative && startsWith(s, j, SCORE) && digitsAt(s, j + 1) > 0 && digitsAt(s, i) <= 3 && a.whole) {
    const b = digitsAt(s, j + 1);
    if (b <= 3 && !isDigit(at(s, j + 1 + b))) {
      return { length: j + 1 + b - i, words: `${a.words} ${SCORE} ${sino(str(s, j + 1, j + 1 + b))}` };
    }
  }
  const k = j + (at(s, j) === " " && at(s, j + 1) === "~" ? 1 : 0);
  const sign = at(s, k);
  if (!isOneOf(sign, "~-")) {
    return undefined;
  }
  let l = k + 1 + (sign === "~" && at(s, k + 1) === " " ? 1 : 0);
  // Below zero on both sides: "-10~-5도" -> "영하 십에서 영하 오 도"
  const minus = negative && sign === "~" && at(s, l) === "-";
  l += minus ? 1 : 0;
  if (!isDigit(at(s, l))) {
    return undefined;
  }
  const b = quantityAt(s, l)!;
  const end = l + b.length;
  if (isOneOf(at(s, end), "-~") && isDigit(at(s, end + 1))) {
    return undefined;
  }
  let space = at(s, end) === " " ? 1 : 0;
  const counter = counterAt(s, end + space);
  if (counter.length === 0) {
    space = 0;
  }
  const c = str(s, end + space, end + space + counter.length);
  const stop = end + space + counter.length;
  if (negative) {
    if (sign !== "~" || counter.length === 0) {
      return undefined;
    }
    const below = `${c === DEGREES ? BELOW_ZERO : NEGATIVE} `;
    return { length: stop - i, words: `${below}${a.words}${RANGE_FROM} ${minus ? below : ""}${b.words} ${c}` };
  }
  // After a number word, a code digit by digit: "번호 2026-77" -> "번호 이공이육 칠칠"
  const codeA = digitsAt(s, start);
  const codeB = digitsAt(s, l);
  if (
    sign === "-" &&
    counter.length === 0 &&
    codeA >= 3 &&
    a.length === codeA &&
    b.length === codeB &&
    !isDigit(at(s, end)) &&
    CODE_CUES.includes(wordBefore(s, i))
  ) {
    return {
      length: end - i,
      words: `${eachDigit(str(s, start, start + codeA), true)} ${eachDigit(str(s, l, l + codeB), true)}`,
    };
  }
  // Seasons and periods: "2015-16시즌", "1950-1953"
  if (
    sign === "-" &&
    counter.length === 0 &&
    a.whole &&
    b.whole &&
    a.length === 4 &&
    a.value >= 1000n &&
    !isDigit(at(s, end)) &&
    at(s, end) !== "." &&
    ((b.length === 2 && b.value > a.value % 100n) || (b.length === 4 && b.value > a.value && b.value - a.value < 100n))
  ) {
    return { length: end - i, words: `${a.words}${RANGE_FROM} ${b.words}` };
  }
  // From three digits: a local phone number, "6012-6373"; a lot and its sub-number, "173-7" -> "백칠십삼의 칠"; a range
  // to a scaled number, "100-2만"
  const da = digitsAt(s, start);
  const db = digitsAt(s, l);
  if (
    sign === "-" &&
    counter.length === 0 &&
    da >= 3 &&
    a.whole &&
    b.whole &&
    !isDigit(at(s, end)) &&
    at(s, end) !== "."
  ) {
    if (b.length > db) {
      return { length: end - i, words: `${a.words}${RANGE_FROM} ${b.words}` };
    }
    if (da <= 4 && db === 4) {
      return {
        length: end - i,
        words: `${eachDigit(str(s, start, start + da), true)} ${eachDigit(str(s, l, l + db), true)}`,
      };
    }
    return { length: end - i, words: `${a.words}${OF} ${b.words}` };
  }
  if (sign === "-" && counter.length === 0) {
    const score =
      a.whole &&
      b.whole &&
      digitsAt(s, i) <= 2 &&
      digitsAt(s, l) <= 2 &&
      a.length <= 2 &&
      b.length <= 2 &&
      !isDigit(at(s, end)) &&
      at(s, end) !== ".";
    if (!score) {
      return undefined;
    }
    return { length: end - i, words: `${a.words} ${SCORE} ${b.words}` };
  }
  const small = a.whole && b.whole && a.value >= 1n && a.value <= 99n && b.value >= 1n && b.value <= 99n;
  if (c === MONTH && a.whole && b.whole && a.value >= 1n && a.value <= 12n && b.value >= 1n && b.value <= 12n) {
    return { length: stop - i, words: `${MONTHS[Number(a.value)] + RANGE_FROM} ${MONTHS[Number(b.value)]}` };
  }
  if (c === HOUR && small && a.value <= 12n && b.value <= 12n) {
    if (b.value === a.value + 1n && a.value < BigInt(NATIVE_PAIRS.length)) {
      return { length: stop - i, words: `${NATIVE_PAIRS[Number(a.value)]} ${HOUR}` }; // "3~4시" -> "서너 시"
    }
    return { length: stop - i, words: `${native(a.value, true) + RANGE_FROM} ${hourWords(b.value)}` }; // K8.1
  }
  const useNative =
    counter.native &&
    small &&
    c !== HOUR &&
    !(c === MACHINES && b.value % 10n === 0n) &&
    c !== ORDINAL &&
    c !== ORDINAL_SHORT;
  if (useNative) {
    if (b.value === a.value + 1n && a.value < BigInt(NATIVE_PAIRS.length)) {
      return { length: stop - i, words: `${NATIVE_PAIRS[Number(a.value)]} ${c}` };
    }
    return { length: stop - i, words: `${native(a.value, true) + RANGE_FROM} ${native(b.value, true)} ${c}` };
  }
  const tail = counter.length > 0 ? ` ${c}` : "";
  return { length: stop - i, words: `${a.words + RANGE_FROM} ${b.words}${tail}` };
}

// Any other number, with the counter after it (K2-K4): "3명" -> "세 명", "2024년" -> "이천이십사 년", "제3차" ->
// "제삼 차", "G20" -> "G이십", "-5" -> "마이너스 오", ".5" -> "영 점 오"
function readNumber(s: Text, i: number): Reading | undefined {
  // "-.5" -> "마이너스 영 점 오"
  const dot = at(s, i) === "-" && at(s, i + 1) === "." && !isWord(before(s, i)) ? i + 1 : i;
  if (at(s, dot) === "." && isDigit(at(s, dot + 1)) && freeBefore(s, i) && !isHangul(before(s, i))) {
    const n = digitsAt(s, dot + 1);
    return {
      length: dot + 1 + n - i,
      words: `${dot > i ? `${NEGATIVE} ` : ""}${sino(`0${str(s, dot, dot + 1 + n)}`)}`,
    };
  }
  const signBefore =
    isOneOf(at(s, i), "-+") &&
    isDigit(at(s, i + 1)) &&
    !isDigit(before(s, i)) &&
    !isLetter(before(s, i)) &&
    !isHangul(before(s, i));
  const negative = signBefore && at(s, i) === "-";
  const start = signBefore ? i + 1 : i;
  if (
    !isDigit(at(s, start)) ||
    isDigit(before(s, start)) ||
    (before(s, start) === "." && isDigit(before(s, start, 2))) ||
    inThousands(s, start)
  ) {
    return undefined;
  }
  const q = quantityAt(s, start)!;
  const j = start + q.length;
  // Codes: after a Latin letter ("G20", "F-35") or before one ("5G"), the number alone
  const code =
    isLetter(before(s, start)) || (before(s, start) === "-" && isLetter(before(s, start, 2))) || isLetter(at(s, j));
  let sign = signBefore ? `${negative ? NEGATIVE : PLUS} ` : "";
  if (code) {
    return { length: j - i, words: sign + q.words };
  }
  const prefixed = before(s, start) === PREFIX && !isHangul(before(s, start, 2));
  if (startsWith(s, j, FRACTION)) {
    return { length: j - i, words: sign + q.words };
  }
  // A birth year in two digits, digit by digit: "88년생" -> "팔팔 년생", "01년생" -> "공일 년생"
  if (q.length === 2 && q.whole && startsWith(s, j, BIRTH_YEAR)) {
    return { length: j - i, words: `${sign}${eachDigit(str(s, start, start + 2), true)} ` };
  }
  const about = startsWith(s, j, ABOUT);
  const k = j + (about ? size(ABOUT) : 0);
  const space = at(s, k) === " " ? 1 : 0;
  const counter = counterAt(s, k + space);
  if (counter.length === 0) {
    return { length: j - i, words: sign + q.words };
  }
  const c = str(s, k + space, k + space + counter.length);
  const end = k + space + counter.length;
  if (negative && c === DEGREES) {
    sign = `${BELOW_ZERO} `;
  }
  if (about) {
    return { length: end - i, words: `${sign + q.words + ABOUT} ${c}` }; // "30여 명" -> "삼십여 명"
  }
  // A range after the counter: "11월~12월" -> "십일월에서 십이월", "9시-18시" -> "아홉 시에서 십팔 시"
  if (
    (at(s, end) === "~" || (at(s, end) === "-" && startsWith(s, end + 1 + digitsAt(s, end + 1), c))) &&
    isDigit(at(s, end + 1))
  ) {
    return {
      length: end + 1 - i,
      words: `${sign}${counted(q, c, counter.native, s, start, end, prefixed)}${RANGE_FROM} `,
    };
  }
  // A number right after the counter starts a word of its own: "1월1일", "8시5분"
  const gap = isDigit(at(s, end)) ? " " : "";
  return { length: end - i, words: sign + counted(q, c, counter.native, s, start, end, prefixed) + gap };
}

// A ~ left between words, glued or spaced on both sides (K8.1): "서울~부산" -> "서울에서 부산", "1층 ~ 지상" -> "일
// 층에서 지상"
function readTilde(s: Text, i: number): Reading | undefined {
  const a = at(s, i) === " " ? 1 : 0;
  if (at(s, i + a) !== "~") {
    return undefined;
  }
  const b = at(s, i + a + 1) === " " ? 1 : 0;
  const left = before(s, i);
  const right = at(s, i + a + 1 + b);
  if (a !== b || !(isWord(left) || isOneOf(left, ")%")) || !(isWord(right) || isOneOf(right, "(+-"))) {
    return undefined;
  }
  return { length: a + 1 + b, words: `${RANGE_FROM} ` };
}

/**
 * Spells out numbers in Korean as a news anchor reads them: Sino-Korean numbers by groups of four digits (2024 ->
 * 이천이십사, 1234567 -> 백이십삼만 사천오백육십칠), native numbers before native counters (3명 -> 세 명), dates,
 * times, money, units, ranges and scores, and phone numbers digit by digit. In order, it reads signs, dates, times,
 * codes, money, units, fractions, ranges, and plain numbers.
 */
class Korean extends Language {
  constructor() {
    super({ characters: CHARACTERS, terms: TERMS, symbols: SYMBOLS });
  }

  readNumbers(document: Document): void {
    // Each pass rewrites a draft in turn: later passes see the words of earlier ones
    const draft = new Document(document.text());
    for (const read of [
      readEquation,
      readSign,
      readDate,
      readTime,
      readCode,
      readMoney,
      readMeasure,
      readFraction,
      readRange,
      readNumber,
      readTilde,
    ]) {
      substitute(draft, read);
    }
    for (const { span, text } of draft.changes()) {
      document.replace(span, text);
    }
  }
}

let instance: Korean | undefined;

export function language(): LanguageHandle {
  return (instance ??= new Korean());
}
