"""Scores Verbalis against the corpus (the target) and the gold set (NeMo and WeTextProcessing cases), as a ratchet.

    .venv/bin/python tests/lang/score.py              # accuracy per language, and changes since failures.json
    .venv/bin/python tests/lang/score.py --classes    # also per class
    .venv/bin/python tests/lang/score.py --show de    # every failing case of a language
    .venv/bin/python tests/lang/score.py --write      # record the current failing cases in failures.json
    .venv/bin/python tests/lang/score.py --corpus pl  # every corpus sentence of a language Verbalis misreads

A case passes when the output equals one of its acceptable readings, after normalization: case, whitespace, and
punctuation are ignored ("twenty-one" = "twenty one"). "exact" counts equality as written. A case with an
"out_of_scope" reason (markup, malformed input, gold that contradicts itself) is left out of the score and counted
apart; tests/lang/<lang>/notes.md lists them. Exits 1 if a case fails that failures.json doesn't list: a behaviour
change may fix cases, but must not break them.

The corpus (tests/lang/<lang>/corpus.jsonl) holds real sentences with the blind three-reader reference readings: the
target Verbalis must reach, plus the readings the judge accepted where the readers disagreed (rows marked "graded").
tests/lang/corpus.sha256 pins it. Its failing sentences join the ratchet. tests/lang/accepted.jsonl adds, per sentence, a reading the user accepted where it differs from the
corpus (one line per decision); a sentence passes when it matches either. "approved" are outputs a reviewer passed;
"written" are readings a reviewer or judge wrote, which Verbalis may not reach yet; "cross-checked" readings DeepSeek
also wrote, blind.
"""

import argparse
import hashlib
import json
import sys
import unicodedata
from collections import defaultdict
from pathlib import Path

from verbalis import Verbalizer

ROOT = Path(__file__).parent
FAILURES = ROOT / "failures.json"
ACCEPTED = ROOT / "accepted.jsonl"

parser = argparse.ArgumentParser()
parser.add_argument("--classes", action="store_true")
parser.add_argument("--show", metavar="LANG")
parser.add_argument("--write", action="store_true")
parser.add_argument("--corpus", metavar="LANG")
args = parser.parse_args()


def normalized(text: str) -> str:
    text = unicodedata.normalize("NFKC", text).casefold()
    return "".join(c for c in text if not c.isspace() and not unicodedata.category(c).startswith("P"))


def key(case: dict) -> str:
    return f"{case['source']}/{case['class']}/{case['input']}"


failing, totals, failures, excluded = defaultdict(list), {}, defaultdict(list), defaultdict(int)
for path in sorted(ROOT.glob("*/gold.jsonl")):
    cases = [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line]
    lang = cases[0]["lang"]
    verbalizer = Verbalizer(lang)
    by_class = defaultdict(lambda: [0, 0, 0])  # cases, exact, normalized
    for case in cases:
        if "out_of_scope" in case:
            excluded[lang] += 1
            continue
        output = verbalizer.process(case["input"])
        exact = output in case["outputs"]
        ok = exact or normalized(output) in {normalized(o) for o in case["outputs"]}
        for name in (case["class"], "all"):
            counts = by_class[name]
            counts[0] += 1
            counts[1] += exact
            counts[2] += ok
        if not ok:
            failing[lang].append(key(case))
            failures[lang].append((case, output))
    totals[lang] = by_class

def share(counts):
    return f"{100 * counts[2] / counts[0]:.1f}% of {counts[0]}" if counts[0] else "-"


print(f"{'gold':10}{'cases':>7}{'exact':>9}{'normalized':>12}   {'excluded':>8}")
for lang, by_class in totals.items():
    n, exact, ok = by_class["all"]
    print(f"{lang:10}{n:>7}{100 * exact / n:>8.1f}%{100 * ok / n:>11.1f}%   {excluded[lang] or '-':>8}")
    if args.classes:
        for name, (n, exact, ok) in sorted(by_class.items()):
            if name != "all":
                print(f"  {name:24}{n:>5}{100 * exact / n:>8.1f}%{100 * ok / n:>11.1f}%")
all_n = sum(t["all"][0] for t in totals.values())
all_ok = sum(t["all"][2] for t in totals.values())
print(f"{'total':10}{all_n:>7}{'':>9}{100 * all_ok / all_n:>11.1f}%")

if args.show:
    for case, output in failures[args.show]:
        print(f"[{case['source']}/{case['class']}] {case['input']}\n   got:      {output}\n   expected: "
              + " | ".join(case["outputs"]))

# The corpus: real sentences with the blind three-reader readings, the target. Its failing sentences join the ratchet
# under "corpus/<lang>", by a hash of the input.
corpus_failing = {}
accepted = defaultdict(set)  # (lang, input) -> readings the user accepted beyond the corpus's
for line in ACCEPTED.read_text(encoding="utf-8").splitlines() if ACCEPTED.exists() else []:
    if line:
        entry = json.loads(line)
        accepted[(entry["lang"], entry["input"])].add(normalized(entry["output"]))


def score_corpus(name: str, corpora: dict, show: str | None) -> None:
    print(f"\n{name:10}{'sentences':>10}{'match':>9}   {'approved':>18}   {'written':>18}   {'by a person':>12}"
          f"{'cross-checked':>15}{'disputed':>10}")
    for lang, rows in corpora.items():
        verbalizer = Verbalizer(lang)
        counts = defaultdict(lambda: [0, 0, 0])  # sentences, exact, normalized
        failing_inputs = []
        disputed = sum("disputed" in row for row in rows)
        for row in rows:
            if "disputed" in row:  # DeepSeek reads it otherwise: no expected reading to score against
                continue
            counts["cross"][0] += row.get("deepseek") == "agrees"
            output = verbalizer.process(row["input"])
            ok = normalized(output) in {normalized(o) for o in row["outputs"]} | accepted[(lang, row["input"])]
            for group in ("all", row["how"], row["by"]):
                counts[group][0] += 1
                counts[group][2] += ok
            if not ok:
                failing_inputs.append(hashlib.sha1(row["input"].encode()).hexdigest()[:12])
            if not ok and show == lang:
                print(f"[{row['by']} {row['how']}] {row['input']}\n   got:      {output}\n   expected: "
                      + " | ".join(row["outputs"]))
        n, _, ok = counts["all"]
        corpus_failing[f"{name}/{lang}"] = failing_inputs
        print(f"{lang:10}{n:>10}{100 * ok / n:>8.1f}%   {share(counts['approved']):>18}   {share(counts['written']):>18}"
              f"   {counts['human'][0] or '-':>12}{counts['cross'][0]:>15}{disputed:>10}")


def rows_of(path: Path) -> list:
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line]


corpus = {rows[0]["lang"]: rows for rows in map(rows_of, sorted(ROOT.glob("*/corpus.jsonl"))) if rows}
score_corpus("corpus", corpus, args.corpus)

# The ratchet: every failing case must be one failures.json already lists
failing.update(corpus_failing)
recorded = json.loads(FAILURES.read_text(encoding="utf-8")) if FAILURES.exists() else {}
broken = {lang: sorted(set(keys) - set(recorded.get(lang, []))) for lang, keys in failing.items()}
fixed = {lang: sorted(set(keys) - set(failing.get(lang, []))) for lang, keys in recorded.items()}
for lang in sorted(set(broken) | set(fixed)):
    for k in fixed.get(lang, []):
        print(f"newly passing [{lang}] {k}")
    for k in broken.get(lang, []):
        print(f"NO LONGER PASSING [{lang}] {k}")
if args.write:
    FAILURES.write_text(json.dumps({lang: sorted(keys) for lang, keys in sorted(failing.items())}, ensure_ascii=False,
                                   indent=1) + "\n", encoding="utf-8")
    print(f"recorded {sum(len(k) for k in failing.values())} failing cases in {FAILURES.name}")
sys.exit(1 if any(broken.values()) and not args.write else 0)
