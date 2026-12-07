"""Scores Verbalis against the reference readings (build/reference/<lang>.jsonl): in total, per way the reference was
reached, per kind of kinds.py, and against each blind reader alone. Disputed sentences are left out. A reading passes
if it equals a reference reading after oc.normalized (case, whitespace, punctuation, and diacritic marks don't count).
A web address cut at its first dot ("https://t.") also passes as written: that is the corpus convention. Prints one
JSON line.

    .venv/bin/python tools/xval/score.py nl [--show]
"""
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oc  # noqa: E402
from kinds import LANGUAGES, SHARED  # noqa: E402
from verbalis import Verbalizer  # noqa: E402

parser = oc.parser(__doc__)
parser.add_argument("lang")
parser.add_argument("--show", action="store_true", help="print each miss to stderr")
args = parser.parse_args()
lang = args.lang
kinds = {n: re.compile(p) for n, p in {**SHARED, **LANGUAGES.get(lang, {})}.items()}
reference = oc.jsonl(args.data / "build/reference" / f"{lang}.jsonl")
readers = {oc.name(m): read for m in oc.READERS if (read := oc.readings(args.data, m, lang))}
v = Verbalizer(lang)
total, per_kind, per_how, alone, disputed = [0, 0], {}, {}, {m: [0, 0] for m in readers}, 0
for row in reference:
    if row["how"] == "disputed":
        disputed += 1
        continue
    output = oc.normalized(v.process(row["input"]))
    cut = re.search(r"(https?://|www\.)[\w-]*\.(\s|$)", row["input"])
    hit = output in {oc.normalized(o) for o in row["outputs"]} or bool(cut and output == oc.normalized(row["input"]))
    total[0] += 1
    total[1] += hit
    per_how.setdefault(row["how"], [0, 0])
    per_how[row["how"]][0] += 1
    per_how[row["how"]][1] += hit
    for m, read in readers.items():
        if read.get(row["input"]):
            alone[m][0] += 1
            alone[m][1] += output in {oc.normalized(o) for o in read[row["input"]]}
    for name, pattern in kinds.items():
        if pattern.search(row["input"]):
            per_kind.setdefault(name, [0, 0])
            per_kind[name][0] += 1
            per_kind[name][1] += hit
    if not hit and args.show:
        print(f"[{row['how']}] {row['input']}\n   verbalis:  {v.process(row['input'])}\n"
              f"   reference: {' | '.join(row['outputs'])}", file=sys.stderr)
print(json.dumps({"lang": lang, "total": total, "disputed": disputed, "how": per_how, "alone": alone, "kinds": per_kind},
                 ensure_ascii=False))
