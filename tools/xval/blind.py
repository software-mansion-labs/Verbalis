"""A blind reading: a model writes the spoken reading of every sentence of the set from the text alone, never seeing
Verbalis's output (agents/normalize.md, with the language's rules). Writes build/<model>/<lang>.jsonl ({input,
outputs}); batches already answered are kept, so a rerun asks only for the rest.

    python3 tools/xval/blind.py nl --model opencode/gpt-6-luna [--jobs 4]
    python3 tools/xval/blind.py nl --claude haiku   # the same through the claude CLI: build/haiku/
"""
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oc  # noqa: E402

parser = oc.parser(__doc__)
parser.add_argument("lang")
parser.add_argument("--model", default=oc.DEEPSEEK)
parser.add_argument("--claude", default="", help="a Claude model, run through the claude CLI instead of opencode")
parser.add_argument("--jobs", type=int, default=2)
args = parser.parse_args()
root, lang = args.data, args.lang
model = f"claude {args.claude}" if args.claude else args.model
base = root / "build" / (args.claude or oc.name(model))
work = base / lang
work.mkdir(parents=True, exist_ok=True)
pool = oc.pool(root, lang)
rules = [oc.AGENTS / "normalize.md", oc.AGENTS / f"rules-{lang}.md"]


def ask(batch: Path) -> str:
    if not args.claude:
        return oc.ask(root, model, rules + [batch], {"lang": lang, "stage": "blind", "batch": batch.stem})
    task = (f"Read {rules[0]} (your task; skip its front matter), {rules[1]} (the rules of the language), and the "
            f"batch {batch}. Do the task for every sentence of the batch. Reply with the JSON lines of your answers and "
            "nothing else.")
    return subprocess.run(["claude", "-p", task, "--model", args.claude, "--allowedTools", "Read", "--add-dir", str(root),
                           "--add-dir", str(oc.AGENTS)],
                          cwd=root, capture_output=True, text=True, timeout=1800, stdin=subprocess.DEVNULL).stdout


def run(start: int) -> None:
    batch, out = work / f"b{start // oc.CHUNK + 1:03}.jsonl", work / f"b{start // oc.CHUNK + 1:03}.out.jsonl"
    items = pool[start:start + oc.CHUNK]
    if out.exists() and len(out.read_text().splitlines()) == len(items):
        return
    oc.write_jsonl(batch, ({"n": n, "input": s} for n, s in enumerate(items, 1)))
    found = oc.answers(lambda: ask(batch), len(items), "outputs")
    # A sentence never answered stays unread
    oc.write_jsonl(out, ({"n": n, "outputs": found.get(n)} for n in range(1, len(items) + 1)))
    print(f"{lang} {batch.stem}: {len(found)} of {len(items)}", flush=True)


with ThreadPoolExecutor(args.jobs) as executor:
    list(executor.map(run, range(0, len(pool), oc.CHUNK)))
rows = []
for start in range(0, len(pool), oc.CHUNK):
    out = work / f"b{start // oc.CHUNK + 1:03}.out.jsonl"
    if out.exists():
        rows += [{"input": s, "outputs": a["outputs"]} for s, a in zip(pool[start:start + oc.CHUNK], oc.jsonl(out))
                 if a["outputs"]]
oc.write_jsonl(base / f"{lang}.jsonl", rows)
print(f"{lang}: {len(rows)} of {len(pool)} sentences read blind by {model}")
