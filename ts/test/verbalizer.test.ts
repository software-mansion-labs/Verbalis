// What is specific to the TypeScript API. The shared cases (outputs, options, changes) are in tests/parity/api.jsonl.
import { describe, expect, test } from "vitest";

import { Verbalizer as Core } from "../src/core.ts";
import { Verbalizer } from "../src/index.ts";
import { language as polish } from "../src/languages/pl/polish.ts";
import { parseValue } from "../src/numbers/scanning.ts";

describe("Verbalizer", () => {
  test("changes count UTF-16 code units", () => {
    // The emoji before "5" is two UTF-16 units, so the offsets index the string itself
    const text = "🍎 5 apples & pears";
    const result = new Verbalizer("en-us").processWithChanges(text);

    expect(result.changes.map((c) => text.slice(c.start, c.end))).toEqual(["5", " & "]);
  });

  test("core with one language", () => {
    expect(new Core(polish()).process("Mam 2 koty.")).toBe("Mam dwa koty.");
  });

  test("languages", () => {
    for (const code of [
      "ar",
      "cs",
      "da",
      "de",
      "el",
      "en-us",
      "en-gb",
      "es",
      "fi",
      "fr",
      "hi",
      "hu",
      "id",
      "is",
      "it",
      "ja",
      "ko",
      "nb",
      "nl",
      "pl",
      "pt",
      "ro",
      "sk",
      "sv",
      "tr",
      "zh",
    ]) {
      expect(Verbalizer.languages()).toContain(code);
    }
    expect(() => new Verbalizer("xx")).toThrow(new RangeError("Unsupported language: xx"));
  });

  test("parseValue reads ASCII digits only", () => {
    expect(parseValue("188")).toBe(188n);
    expect(parseValue("18,8")).toBeUndefined();
    expect(parseValue("\u0661\u0662")).toBeUndefined();
    expect(parseValue("")).toBeUndefined();
  });

  test("a number glued to a word takes its whole decimal", () => {
    expect(new Verbalizer("nl").process("6,3procent en 610,640C,620NCP")).toBe(
      "zes komma drie procent en zeshonderdtien,zeshonderdveertig C,zeshonderdtwintig NCP",
    );
  });
});
