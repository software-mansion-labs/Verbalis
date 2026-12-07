# Blind cross-validation

These scripts measure how often Verbalis reads a sentence the way careful newsreaders would, on sentences that no
corpus and no rule was built from. Three models of different families (DeepSeek, GPT-6 Luna, and Qwen) each write the
spoken reading of every sentence from the text alone. They never see Verbalis's output, so their readings can't drift
toward it. A 2-of-3 vote turns their readings into the reference, and `score.py` compares Verbalis with it.

## Data roots

The data stays outside the repo, as the corpus downloads do. Each set has its own data root, which holds
`pool/<lang>.txt` (the sentences) and `build/` (the readings, the votes, and `build/cost.jsonl`). Pass the root as
`--data`, or set `VERBALIS_XVAL`:

```bash
export VERBALIS_XVAL=~/verbalis-data/xval   # the dev set; ~/verbalis-data/xval-test is the test set
```

## Measure a language

1. Add the language's kinds to `kinds.py` and its rules to `agents/rules-<lang>.md`.
2. Pick the sets from Leipzig `*-sentences.txt` files (`pick.py --help` shows each command): a dev set of 300
   sentences stratified by kind, a test set of 300 that excludes the dev set, and then 700 natural sentences that top
   the dev set up to 1,000.
3. Read each set blind, and vote: `tools/xval/run.sh <data root> <lang>`. This runs `blind.py` for the three readers
   and then `judge.py`. Where DeepSeek and Luna disagree, Qwen's own reading settles the vote, and Qwen judges a
   three-way split.
4. Score: `.venv/bin/python tools/xval/score.py <lang> --show`. A reading passes if it matches a reference reading
   when case, whitespace, punctuation, and diacritic marks are ignored. A web address cut at its first dot also passes
   as written, which is the corpus convention.

`cost.py` sums what a set has cost so far.

## Rules

- Builders never see the test set: rules come from the dev set only.
- Add a rule only for a pattern that Verbalis misreads in at least 3 dev sentences.
- When the blind readers consistently use a correct form that the corpus doesn't, switch Verbalis and rewrite the
  corpus rows by script (the user's decision, 2026-12-03). When a fix breaks other corpus rows, `rejudge.py` has
  DeepSeek and Luna read those rows blind: the corpus reading stays if either reader matches it, the fix's reading
  replaces it if only that one matches, and the row is disputed if neither matches.

## Cost

For each of the nine languages measured in 2026-12 (nl, nb, sv, da, is, cs, tr, ar, ja):

- Dev set, 1,000 sentences: $0.55 to $1.40, $0.82 on average, including rejudges.
- Test set, 300 sentences: $0.17 to $0.36.
