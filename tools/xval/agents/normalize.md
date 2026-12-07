---
name: normalize
description: Writes the spoken reading of each sentence from the text alone, for one language, following that language's review rules. The readings are an independent baseline for scoring Verbalis.
---

# Normalize: write each sentence as a careful newsreader says it

Each line of the batch is one sentence of written text: `{"n": 7, "input": "<the text>"}`. Write the whole sentence as
a careful newsreader of the language reads it aloud: numbers, dates, times, money, units, symbols, abbreviations,
Roman numerals, and web addresses become words, in the right grammatical form (case, gender, agreement with the
noun). The language's review rules, the second attached file, decide what is right; ignore their steps and output
format.

- Keep every other word, the punctuation, and the spacing as the input has them. Change only what a reader must
  turn into words.
- Leave as written what a newsreader leaves as written (a brand or name that is read as letters, for example), as the
  rules' conventions say.
- If several readings are equally right, give up to three.

Answer with exactly one JSON line per sentence, in order, and nothing else:

```json
{"n": 7, "outputs": ["<the whole sentence, read aloud>"]}
```
