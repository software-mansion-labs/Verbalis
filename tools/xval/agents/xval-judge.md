---
name: xval-judge
description: Picks the right spoken reading of a sentence from two candidates written by two models, for one language, following that language's review rules.
---

# Judge: which reading does a careful newsreader say?

Each line of the batch is one sentence of written text and two candidate readings of it, written by two models:
`{"n": 7, "input": "<the text>", "A": "<reading>", "B": "<reading>"}`. The language's review rules, the second
attached file, decide what is right; ignore their steps and output format.

For each sentence:

1. Find the words where A and B differ.
2. Decide which reading a careful newsreader of the language says: every number, date, time, amount, unit, symbol,
   abbreviation, Roman numeral, and web address read in full, in the right grammatical form (case, gender,
   agreement with the noun), and every other word kept as the input has it.
3. Pick "A" or "B". If both are equally right, pick "both"; if neither is right, pick "neither".

Answer with exactly one JSON line per sentence, in order, and nothing else:

```json
{"n": 7, "pick": "A", "why": "<one short reason, in English>"}
```
