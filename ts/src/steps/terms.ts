import { Context, PUNCTUATION } from "../text/context.ts";
import type { Document, Span } from "../text/document.ts";
import { beforeName, read, type Reading, type Readings } from "../text/readings.ts";
import { isClearAfter, isClearBefore, isSentenceEnd, join, keysAt, type Keys } from "../text/scan.ts";
import { contains, size, startsWith, str, toLower, type Text } from "../text/strings.ts";
import { isAlnum, isAlpha, isDigit, isLatin, isLower, isSpace, isUpper, isWord } from "../text/unicode.ts";

// The words between the parts of a web address.
interface WebWords {
  readonly dot: string; // example dot com
  readonly at: string; // jan at example dot com
  readonly slash: string; // example dot com slash news
  readonly hyphen?: string; // my hyphen site dot com; the hyphen stays as written if empty
  readonly underscore?: string; // jan underscore nowak at example dot com; stays as written if empty
  // C colon backslash Users: paths (/home/desktop, C:\Users) and file names (report.pdf) stay as written if empty
  readonly backslash?: string;
  readonly colon?: string;
  readonly tilde?: string; // ~/.config: tilde slash dot config; a path from the home folder stays as written if empty
  // Also read a relative path of lowercase words (home/desktop, upgrade / update), not only one to a file name
  readonly wordPaths?: boolean;
  readonly digits?: readonly string[]; // The names of the digits 0-9, read one by one: covid one nine dot gov
  readonly cut?: boolean; // Read an address cut at its first dot, as sentence splitters leave it: https://www. -> w w w dot
  readonly cutBare?: boolean; // With cut, leave that dot as written, a full stop: https://mlb. -> mlb.
  readonly www?: string; // The first label www: w w w if unset
  readonly labels?: ReadonlyMap<string, string>; // Labels read otherwise than as written: pl -> pe el
  readonly numbers?: boolean; // Keep each run of digits whole, for the numbers step to read: hkc22 -> hkc 22
  readonly loneNumbers?: boolean; // With numbers, keep whole only a run of up to 4 digits no letter touches: festa-25, but 12df and 33479 digit by digit
  readonly domains?: ReadonlySet<string>; // More top-level domains that make a bare host an address: sme.sk
  readonly scheme?: boolean; // Read the scheme, with colon and slash: https colon slash slash example dot com
}

// The terms of a language: written forms which are not said as written.
export interface Terms {
  // nr -> numer before a number; St. -> Saint before a name, Street otherwise
  readonly abbreviations: Readings;
  readonly web: WebWords;
  // Abbreviations whose dot may also close a sentence before a capital: etc. The, 1st St. About
  readonly closing?: ReadonlySet<string>;
  // The units the numbers step reads, and its per-units: an abbreviation among them stays as written after a number or
  // a slash (1 m², 10 €/m², 12 kr./stk.), for the numbers step to read with its number
  readonly units?: Keys;
  readonly per?: Readonly<Record<string, string>>;
  // Abbreviations which end a capitalized compound of at least 4 more letters: Hauptstr. -> Hauptstraße
  readonly suffixes?: readonly (readonly [string, string])[];
}

// Adds the ranges of weekdays, by their abbreviations with or without dots (Mon.-Fri., Mon. - Fri., Mon-Fri -> from
// Monday to Friday), and lets the dot of a weekday or a range close a sentence: until Fri. He left. days pairs each
// abbreviation, without its dot, with the name it takes in a range.
export function addWeekdays(
  abbreviations: Record<string, readonly Reading[]>,
  closing: Set<string>,
  days: readonly (readonly [string, string])[],
  from: string,
  to: string,
): void {
  for (const [first, start] of days) {
    closing.add(`${first}.`);
    for (const [last, end] of days) {
      if (first !== last) {
        const words = from + start + to + end;
        for (const key of [`${first}.-${last}.`, `${first}. - ${last}.`, `${first}-${last}`]) {
          abbreviations[key] = [words];
          closing.add(key);
        }
      }
    }
  }
}

// A term found in a text, with its words
interface Term {
  span: Span;
  words: string;
}

// prettier-ignore
const DOMAINS = new Set([
  "com", "org", "net", "edu", "gov", "io", "pl", "de", "fr", "es",
  "it", "pt", "uk", "eu", "at", "ch", "info", "tv", "co", "br",
  "me", "mx", "us", "ru", "nl", "dk", "no", "jp", "is", "cz", "sk", "ro",
  "sh", "ly", "ai", "dev",
]);

// India's only under its second-level domains: rbi.org.in, but not the Polish m.in.
const INDIAN_DOMAINS = new Set(["gov", "nic", "org", "co", "ac", "edu", "net"]);

// Whether the labels of a host end with a top-level domain, which makes a bare host an address: example.com, gov.in
function isDomain(labels: readonly string[], web: WebWords): boolean {
  const n = labels.length;
  // 1.Se llenará: a sentence after a dot, not a domain
  const raw = labels[n - 1];
  if (raw.length > 1 && isUpper(raw[0]) && isLower(raw[1])) {
    return false;
  }
  const last = toLower(raw);
  return (
    n >= 2 &&
    (DOMAINS.has(last) ||
      (web.domains?.has(last) ?? false) ||
      (n >= 3 && last === "in" && INDIAN_DOMAINS.has(toLower(labels[n - 2]))))
  );
}

// prettier-ignore
const EXTENSIONS = new Set([
  "pdf", "jpg", "jpeg", "png", "gif", "csv", "txt", "doc", "docx", "xls", "xlsx", "ppt", "pptx",
  "zip", "mp3", "mp4", "html", "htm", "php", "js", "py", "exe", "json", "xml",
  "conf", "sh", "log", "yaml", "yml", "md",
]);

// Whether a part of a path is a file name, by its extension: report.pdf
function isFile(part: string): boolean {
  const dot = part.lastIndexOf(".");
  return dot > 0 && EXTENSIONS.has(toLower(part.slice(dot + 1)));
}

// A character of a part of a path: Users, report.pdf, my_file-2
function isPath(c: string | undefined): boolean {
  return isLatin(c) || isDigit(c) || c === "." || c === "-" || c === "_";
}

// A character of the user name of an email: jan.kowalski+news
function isUser(c: string | undefined): boolean {
  return isWord(c) || contains(".-+%", c);
}

// A character of a host label: my-site
function isLabel(c: string | undefined): boolean {
  return isWord(c) || c === "-";
}

// A part of an address with its dots (and hyphens, if the language reads them) read: jan.kowalski -> jan dot kowalski
const SCHEMES: ReadonlySet<string> = new Set(["http", "https", "ftp", "sftp", "file", "ws", "wss"]);

// Whether the run of digits at i is kept whole for the numbers step (see WebWords.numbers and loneNumbers)
function isWholeRun(chars: string[], i: number, web: WebWords): boolean {
  if (web.numbers !== true || web.loneNumbers !== true) {
    return web.numbers === true;
  }
  let begin = i;
  let end = i;
  while (begin > 0 && isDigit(chars[begin - 1])) {
    begin--;
  }
  while (end < chars.length && isDigit(chars[end])) {
    end++;
  }
  return end - begin <= 4 && !(begin > 0 && isAlpha(chars[begin - 1])) && !(end < chars.length && isAlpha(chars[end]));
}

// A part of an address with its separators read, and its digits apart, to be read one by one: a1 -> a 1
function dotted(part: string, web: WebWords): string {
  const chars = [...part];
  let words = "";
  for (let i = 0; i < chars.length; i++) {
    const c = chars[i];
    const word = c === "." ? web.dot : c === "-" ? (web.hyphen ?? "") : c === "_" ? (web.underscore ?? "") : "";
    if (word !== "") {
      words += ` ${word} `;
    } else if (isDigit(c)) {
      const whole = isWholeRun(chars, i, web);
      const run = whole && i > 0 && isDigit(chars[i - 1]);
      const apart = !run && words !== "" && !words.endsWith(" ");
      const next =
        i + 1 < chars.length &&
        chars[i + 1] !== "." &&
        chars[i + 1] !== "-" &&
        chars[i + 1] !== "_" &&
        !(whole && isDigit(chars[i + 1]));
      const digit = web.digits?.length === 10 && !whole ? web.digits[Number(c)] : c;
      words += (apart ? " " : "") + digit + (next ? " " : "");
    } else {
      words += c;
    }
  }
  return words;
}

/**
 * Handles non-numeric and non-symbolic terms: web addresses (www.example.com/news, jan@example.com) and
 * abbreviations (nr 5, e.g.).
 */
export class TermReader {
  readonly #terms: Terms;
  readonly #keys: Keys; // Of the abbreviations

  constructor(terms: Terms) {
    this.#terms = terms;
    this.#keys = Object.keys(terms.abbreviations);
  }

  apply(document: Document): void {
    const text = document.text();

    for (let position = 0; position < text.length;) {
      // Terms start at word boundaries, but not after a dot: e.g. is not g.; a URL also right after a word, from
      // which a space parts it, read if complete (Councilhttps://www2.example.com) or else as written
      let term: Term | undefined;
      const scheme = startsWith(text, position, "http://") || startsWith(text, position, "https://");
      if (scheme && position > 0 && isAlnum(text[position - 1])) {
        term = this.#readAddress(text, position);
        if (!term) {
          let end = position;
          while (end < text.length && !isSpace(text[end])) {
            end++;
          }
          term = { span: { begin: position, end }, words: str(text, position, end) };
        }
        term = { ...term, words: ` ${term.words}` };
      } else if (isClearBefore(text, position, ".")) {
        term =
          this.#readUuid(text, position) ??
          this.#readAddress(text, position) ??
          this.#readPath(text, position) ??
          this.#readHandle(text, position) ??
          this.#readAbbreviation(text, position) ??
          this.#readSuffix(text, position);
      }

      if (!term) {
        position++;
        continue;
      }
      document.replace(term.span, term.words);
      position = term.span.end;
    }
  }

  // 3f2504e0-4f89-11d3-9a0c-0305e82c3301: a UUID, character by character with the names of the digits
  #readUuid(text: Text, position: number): Term | undefined {
    const digits = this.#terms.web.digits;
    if (digits?.length !== 10) {
      return undefined;
    }
    const hex = (c: string | undefined) => c !== undefined && /^[0-9a-fA-F]$/.test(c);
    let end = position;
    for (const length of [8, 4, 4, 4, 12]) {
      if (end > position && (end >= text.length || text[end++] !== "-")) {
        return undefined;
      }
      for (let i = 0; i < length; ++i, ++end) {
        if (end >= text.length || !hex(text[end])) {
          return undefined;
        }
      }
    }
    if (end < text.length && isWord(text[end])) {
      return undefined;
    }

    const words: string[] = [];
    for (const c of text.slice(position, end)) {
      if (c !== "-") {
        words.push(isDigit(c) ? digits[Number(c)] : c.toLowerCase());
      }
    }
    return { span: { begin: position, end }, words: join(words) };
  }

  // https://www.example.com/news, jan.kowalski@example.pl: its parts joined with the words of the separators
  #readAddress(text: Text, position: number): Term | undefined {
    const web = this.#terms.web;

    // 1. An optional scheme, which is not read: https://
    let host = position;
    while (host < text.length && isLatin(text[host])) {
      host++;
    }
    // A known scheme only: in Councilhttps://, the word before isn't part of it
    const name = toLower(str(text, position, host));
    const scheme = startsWith(text, host, "://") && SCHEMES.has(name);
    const schemeWords = scheme && web.scheme ? `${name} ${web.colon} ${web.slash} ${web.slash} ` : "";
    host = scheme ? host + 3 : position;

    // 2. The user of an email: jan.kowalski@
    let user = "";
    if (!scheme) {
      let at = host;
      while (at < text.length && isUser(text[at])) {
        at++;
      }
      if (at > host && at < text.length && text[at] === "@") {
        user = str(text, host, at);
        host = at + 1;
      }
    }

    // 3. The host: labels joined by dots
    const labels: string[] = [];
    let end = host;
    for (;;) {
      let labelEnd = end;
      while (labelEnd < text.length && isLabel(text[labelEnd])) {
        labelEnd++;
      }
      if (labelEnd === end) {
        break;
      }
      labels.push(str(text, end, labelEnd));
      end = labelEnd;
      if (end + 1 >= text.length || text[end] !== "." || !isLabel(text[end + 1])) {
        break;
      }
      end++;
    }

    const www = labels.length > 0 && toLower(labels[0]) === "www";
    const domain = labels.length > 0 && isDomain(labels, web);
    // An address cut at its first dot, which ends the text: https://www. -> w w w dot.
    if (
      web.cut &&
      labels.length === 1 &&
      (scheme || www) &&
      user === "" &&
      end + 1 === text.length &&
      text[end] === "."
    ) {
      return {
        span: { begin: position, end },
        words: schemeWords + (www ? (web.www ?? "w w w") : dotted(labels[0], web)) + (web.cutBare ? "" : ` ${web.dot}`),
      };
    }
    // A bare host needs a known top-level domain: example.com, but not file.txt or e.g
    if (labels.length < 2 || !(scheme || www || domain || user !== "")) {
      return undefined;
    }

    // 4. An optional path, without the punctuation closing it: (see example.com/news).
    let pathEnd = end;
    if (end < text.length && text[end] === "/") {
      while (pathEnd < text.length && !isSpace(text[pathEnd])) {
        pathEnd++;
      }
      while (pathEnd > end + 1 && contains(PUNCTUATION, text[pathEnd - 1])) {
        pathEnd--;
      }
    }

    // 5. The words: jan at example dot com, w w w dot example dot com slash news
    let words = schemeWords + (user === "" ? "" : `${dotted(user, web)} ${web.at} `);
    labels.forEach((label, i) => {
      const said = web.labels?.get(toLower(label));
      words += (i > 0 ? ` ${web.dot} ` : "") + (i === 0 && www ? (web.www ?? "w w w") : (said ?? dotted(label, web)));
    });
    let path = text.slice(end, pathEnd);
    while (path.length > 0) {
      const slash = path.indexOf("/", 1);
      const segment = str(path, 1, slash === -1 ? path.length : slash);
      words += ` ${web.slash}` + (segment === "" ? "" : ` ${dotted(segment, web)}`);
      path = slash === -1 ? [] : path.slice(slash);
    }
    return { span: { begin: position, end: pathEnd }, words };
  }

  // @wezyr1986: a handle with digits, which read one by one
  #readHandle(text: Text, position: number): Term | undefined {
    const web = this.#terms.web;
    if (text[position] !== "@" || !web.digits?.length || (position > 0 && isWord(text[position - 1]))) {
      return undefined;
    }
    let end = position + 1;
    while (end < text.length && isWord(text[end])) {
      end++;
    }
    const handle = text.slice(position + 1, end);
    if (
      !handle.some((c) => isAlpha(c)) ||
      !handle.some((c) => isDigit(c)) ||
      (end + 1 < text.length && (text[end] === "@" || text[end] === ".") && isWord(text[end + 1]))
    ) {
      return undefined;
    }
    return { span: { begin: position, end }, words: `${web.at} ${dotted(handle.join(""), web)}` };
  }

  // /home/desktop, C:\Users\HP, home/desktop, report.pdf: a path or a file name, with its separators read
  #readPath(text: Text, position: number): Term | undefined {
    const web = this.#terms.web;
    if (!web.backslash) {
      return undefined;
    }

    // upgrade / update: two lowercase words with a spaced slash between them, with WebWords.wordPaths
    const wordEnd = (i: number): number => {
      while (i < text.length && text[i] >= "a" && text[i] <= "z") {
        i++;
      }
      return i;
    };
    const first = wordEnd(position);
    if (
      web.wordPaths &&
      first - position >= 3 &&
      str(text, first, first + 3) === " / " &&
      (position === 0 || isSpace(text[position - 1]))
    ) {
      const second = wordEnd(first + 3);
      if (second - first - 3 >= 3 && isClearAfter(text, second)) {
        return {
          span: { begin: position, end: second },
          words: `${str(text, position, first)} ${web.slash} ${str(text, first + 3, second)}`,
        };
      }
    }

    // 1. The token, from its start, without the punctuation closing it: (see /etc/apache).
    if (position > 0 && !isSpace(text[position - 1]) && !contains("(\"'“‘[«»", text[position - 1])) {
      return undefined;
    }
    let end = position;
    while (end < text.length && !isSpace(text[end])) {
      end++;
    }
    while (end > position && (contains(PUNCTUATION, text[end - 1]) || text[end - 1] === "।")) {
      end--;
    }
    let token = str(text, position, end);

    // 2. An optional drive, then the parts between the separators: C:\Users\HP
    const words: string[] = [];
    let separator = "/";
    if (token.startsWith("file://")) {
      words.push("file", web.colon ?? "", web.slash, web.slash); // file:///photos
      token = token.slice(7);
    } else if (token.length > 3 && isLatin(token[0]) && token[1] === ":" && token[2] === "\\") {
      words.push(token[0], web.colon ?? "");
      token = token.slice(2);
      separator = "\\";
    } else if (token.startsWith("~/") && web.tilde) {
      words.push(web.tilde); // ~/.config: from the home folder
      token = token.slice(1);
    }
    const parts = token.split(separator);

    // 3. A path from the root (/etc/apache) or a drive; a relative path to a file name (docs/notes.txt) or, with
    // WebWords.wordPaths, of lowercase words (home/desktop, but not PCB/PCM or km/h); or a file name
    const rooted = parts[0] === "" || words.length > 0;
    const valid = parts.every((part) => [...part].every(isPath));
    const named = (part: string) => part.length >= 3 && [...part].every((c) => c >= "a" && c <= "z");
    // A part that starts with a letter: Users, but not the 6 of /6/10
    const folder = (part: string) => part !== "" && isLatin(part[0]);
    const namedParts = parts.filter(folder).length;
    const toFile = isFile(parts[parts.length - 1]) && parts.slice(0, -1).every(folder);
    const relative = parts.length >= 2 && (toFile || (!!web.wordPaths && parts.every(named)));
    const path = rooted ? namedParts >= 2 : relative;
    const file = parts.length === 1 && isFile(parts[0]) && isLatin(parts[0][0]);
    if (!valid || !(path || file)) {
      return undefined;
    }

    // 4. The words: फॉरवर्ड स्लैश etc फॉरवर्ड स्लैश apache, report डॉट pdf
    const slash = separator === "/" ? web.slash : web.backslash;
    parts.forEach((part, i) => {
      if (i > 0) {
        words.push(slash);
      }
      words.push(dotted(part, web));
    });
    return { span: { begin: position, end }, words: join(words) };
  }

  // The longest abbreviation at a position with a reading in its context
  #readAbbreviation(text: Text, position: number): Term | undefined {
    for (const key of keysAt(text, position, this.#keys)) {
      // An abbreviation ending with a letter ends a word, or touches a number: nr5
      const end = position + size(key);
      if (isWord(key.at(-1)) && !isClearAfter(text, end) && !isDigit(text[end])) {
        continue;
      }

      const readings = this.#terms.abbreviations[key];
      const context = new Context(text, { begin: position, end });
      let words = read(readings, context);
      if (words === undefined) {
        continue;
      }

      // A dot which also ends the text stays with it, and so does the dot of a closing abbreviation before a
      // capital (1st St. About, etc. The), but not the dot of a title (St. Louis). A word right after gets a space:
      // nr5 -> numer 5
      const chosen = readings.find((r) => typeof r === "string" || r.when(context));
      // 10 €/m², 12 kr./stk., 1 m²: a per-unit after a slash, or a unit after a number, is the numbers step's, unless a
      // reading for this context claims it (408 W Alexander Avenue, 3 St. Gallen)
      let before = position;
      while (before > 0 && text[before - 1] === " ") {
        before--;
      }
      const slash = before > 0 && text[before - 1] === "/" && this.#terms.per !== undefined && key in this.#terms.per;
      const counted = before > 0 && isDigit(text[before - 1]) && (this.#terms.units?.includes(key) ?? false);
      if (typeof chosen === "string" && (slash || counted)) {
        continue;
      }
      const title = chosen !== undefined && typeof chosen !== "string" && chosen.when === beforeName;
      const closing = (this.#terms.closing?.has(key) ?? false) && !title;
      if (key.endsWith(".") && (isSentenceEnd(text, end) || (closing && isSentenceEnd(text, end, true)))) {
        words += ".";
      }
      if (end < text.length && isWord(text[end])) {
        words += " ";
      }
      return { span: { begin: position, end }, words };
    }
    return undefined;
  }

  // Hauptstr.: a capitalized word ending with one of the suffixes
  #readSuffix(text: Text, position: number): Term | undefined {
    if (!this.#terms.suffixes?.length || !isUpper(text[position])) {
      return undefined;
    }
    let end = position;
    while (end < text.length && isAlpha(text[end])) {
      end++;
    }
    const word = str(text, position, end + (end < text.length ? 1 : 0));
    for (const [suffix, reading] of this.#terms.suffixes) {
      if (word.endsWith(suffix) && size(word) >= suffix.length + 4) {
        let words = word.slice(0, word.length - suffix.length) + reading;
        if (suffix.endsWith(".") && isSentenceEnd(text, position + size(word))) {
          words += ".";
        }
        return { span: { begin: position, end: position + size(word) }, words };
      }
    }
    return undefined;
  }
}
