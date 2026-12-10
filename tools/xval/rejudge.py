"""Rejudges the corpus readings a fix would break (the user's decision, 2026-12-03): DeepSeek and Luna read each
sentence blind (agents/normalize.md), never seeing Verbalis or the corpus. Writes one verdict per sentence to
<conflicts>.decided.jsonl and prints the counts:

- keep: a blind reading matches the corpus reading. The corpus stays, so the fix must not break it.
- replace: no blind reading matches the corpus reading, but one matches the fix's. The corpus takes the fix's reading.
- dispute: neither matches. The sentence leaves the score (its corpus row gets "disputed": [corpus, new]).

The input is a JSONL file of {"input", "corpus", "new"}: the corpus reading and the reading with the fix. Blind
readings depend only on the input, so one run over every row any fix breaks serves every fix.

    python3 tools/xval/rejudge.py nl conflicts.jsonl
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oc  # noqa: E402

parser = oc.parser(__doc__)
parser.add_argument("lang")
parser.add_argument("conflicts", type=Path)
args = parser.parse_args()
root, lang, path = args.data, args.lang, args.conflicts.resolve()
rows = oc.jsonl(path)
work = root / "build" / "rejudge" / lang
work.mkdir(parents=True, exist_ok=True)
blind = {}
for model in (oc.DEEPSEEK, oc.LUNA):
    for start in range(0, len(rows), oc.CHUNK):
        chunk = rows[start:start + oc.CHUNK]
        batch = work / f"{path.stem}-{oc.name(model)}-{start // oc.CHUNK + 1:03}.jsonl"
        oc.write_jsonl(batch, ({"n": n, "input": r["input"]} for n, r in enumerate(chunk, 1)))
        files = [oc.AGENTS / "normalize.md", oc.AGENTS / f"rules-{lang}.md", batch]
        found = oc.answers(lambda: oc.ask(root, model, files, {"lang": lang, "stage": "rejudge", "batch": batch.stem}),
                           len(chunk), "outputs")
        for n, r in enumerate(chunk, 1):
            blind.setdefault(r["input"], []).extend(found.get(n) or [])
decided, counts = [], {"keep": 0, "replace": 0, "dispute": 0}
for r in rows:
    seen = {oc.normalized(x) for x in blind.get(r["input"], [])}
    verdict = "keep" if oc.normalized(r["corpus"]) in seen else "replace" if oc.normalized(r["new"]) in seen else "dispute"
    counts[verdict] += 1
    decided.append({**r, "verdict": verdict, "blind": blind.get(r["input"], [])})
oc.write_jsonl(path.with_suffix(".decided.jsonl"), decided)
print(f"{lang}: {len(rows)} conflicts; " + ", ".join(f"{v} {k}" for k, v in counts.items()))
