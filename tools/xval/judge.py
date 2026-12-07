"""The reference readings, by a 2-of-3 vote of the blind readers: where DeepSeek and Luna agree, their reading
(agreed); where they differ, the one Qwen's own blind reading matches (voted); a three-way split goes to Qwen as the
judge (agents/xval-judge.md), which sees DeepSeek's and Luna's readings as A and B in a fixed random order and picks
one (judged), "both" (judged), or "neither" (disputed). A sentence a reader never answered is disputed. Writes
build/reference/<lang>.jsonl ({input, outputs, how}).

    python3 tools/xval/judge.py nl
"""
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oc  # noqa: E402

parser = oc.parser(__doc__)
parser.add_argument("lang")
args = parser.parse_args()
root, lang = args.data, args.lang
deepseek, luna, qwen = (oc.readings(root, m, lang) for m in oc.READERS)
pool = oc.pool(root, lang)


# The vote keeps combining marks, as it did when the existing references were built: dropping them would change the
# splits (ar, tr) and so the judge's batches
def same(a: list[str], b: list[str]) -> bool:
    return bool({oc.normalized(x, marks=True) for x in a} & {oc.normalized(x, marks=True) for x in b})


rng = random.Random(f"xval-judge/{lang}")
rows, items = {}, []
for s in pool:
    d, l, q = deepseek.get(s), luna.get(s), qwen.get(s)
    if not d or not l:
        rows[s] = {"input": s, "outputs": d or l or [], "how": "disputed"}
    elif same(d, l):
        rows[s] = {"input": s, "outputs": list(dict.fromkeys(d + l)), "how": "agreed"}
    elif q and (match := [x for x in (d, l) if same(x, q)]):
        rows[s] = {"input": s, "outputs": list(dict.fromkeys(match[0] + q)), "how": "voted"}
    else:
        swap = rng.random() < 0.5
        items.append({"input": s, "A": (l if swap else d)[0], "B": (d if swap else l)[0]})

work = root / "build" / "judge" / lang
work.mkdir(parents=True, exist_ok=True)
for start in range(0, len(items), oc.CHUNK):
    chunk, batch = items[start:start + oc.CHUNK], work / f"j{start // oc.CHUNK + 1:03}.jsonl"
    out = batch.with_name(batch.stem + ".out.jsonl")
    if not (out.exists() and len(out.read_text().splitlines()) == len(chunk)):
        oc.write_jsonl(batch, ({"n": n, **i} for n, i in enumerate(chunk, 1)))
        files = [oc.AGENTS / "xval-judge.md", oc.AGENTS / f"rules-{lang}.md", batch]
        picks = oc.answers(lambda: oc.ask(root, oc.QWEN, files, {"lang": lang, "stage": "judge", "batch": batch.stem}),
                           len(chunk), "pick")
        oc.write_jsonl(out, ({"n": n, "pick": picks.get(n)} for n in range(1, len(chunk) + 1)))
    for i, answer in zip(chunk, oc.jsonl(out)):
        pick = answer["pick"]
        outputs = {"A": [i["A"]], "B": [i["B"]], "both": [i["A"], i["B"]]}.get(pick, [i["A"], i["B"]])
        rows[i["input"]] = {"input": i["input"], "outputs": outputs,
                            "how": "judged" if pick in ("A", "B", "both") else "disputed"}

(root / "build" / "reference").mkdir(exist_ok=True)
oc.write_jsonl(root / "build" / "reference" / f"{lang}.jsonl", (rows[s] for s in pool))
hows = [r["how"] for r in rows.values()]
print(f"{lang}: {hows.count('agreed')} agreed, {hows.count('voted')} voted with Qwen's reading, "
      f"{hows.count('judged')} judged by Qwen, {hows.count('disputed')} disputed")
