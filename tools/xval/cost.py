"""Sums build/cost.jsonl: the spend on the set so far, in total, per model, and per language.

    python3 tools/xval/cost.py
"""
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oc  # noqa: E402

rows = oc.jsonl(oc.parser(__doc__).parse_args().data / "build" / "cost.jsonl")
by_model, by_lang = defaultdict(float), defaultdict(float)
for r in rows:
    by_model[oc.name(r["model"])] += r["cost"]
    by_lang[r["lang"]] += r["cost"]
print(f"total ${sum(r['cost'] for r in rows):.3f} over {len(rows)} calls")
print("  " + ", ".join(f"{m} ${c:.3f}" for m, c in sorted(by_model.items())))
print("  " + ", ".join(f"{lang} ${c:.3f}" for lang, c in by_lang.items()))
