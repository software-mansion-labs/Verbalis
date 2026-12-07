"""Picks a language's set into <data>/pool/<lang>.txt from Leipzig *-sentences.txt files: readable sentences (at most
--max-length characters, matching a kind of kinds.py) that no --exclude root has seen, in a fixed shuffled order.

- A new set: at least --min of each kind (or every one the sources have), rarest kinds first, then a random fill up
  to --size. Prints the count of each kind.
- --add N: appends N more sentences with no stratification, so the kinds come in their real share. Appending keeps
  every earlier batch aligned (blind.py batches the pool in order).

An excluded root is the corpus workspace or another set: its pool/<lang>*.txt and lang/<lang>/corpus.jsonl.
Builders never see the test set, so the test set excludes the dev set, and a dev top-up excludes the test set:

    V3=~/verbalis-data/corpus-v3 DEV=~/verbalis-data/xval TEST=~/verbalis-data/xval-test
    HOLDOUT=~/verbalis-data/holdout SRC="$DEV/downloads/nld_news_2023_100K/*-sentences.txt"
    python3 tools/xval/pick.py nl --data $DEV --exclude $V3 -- $SRC                                    # dev, 300
    python3 tools/xval/pick.py nl --data $TEST --exclude $V3 $DEV $HOLDOUT --salt xval-test -- $SRC    # test, 300
    python3 tools/xval/pick.py nl --data $DEV --exclude $V3 $HOLDOUT $TEST --add 700 -- $SRC          # dev, to 1000
"""
import hashlib
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import oc  # noqa: E402
from kinds import LANGUAGES, SHARED  # noqa: E402

parser = oc.parser(__doc__)
parser.add_argument("lang")
parser.add_argument("sources", type=Path, nargs="+", help="Leipzig *-sentences.txt files")
parser.add_argument("--exclude", type=Path, nargs="*", default=[], help="roots whose sentences the set leaves out")
parser.add_argument("--size", type=int, default=300)
parser.add_argument("--min", type=int, default=10)
parser.add_argument("--add", type=int, default=0, help="append this many natural sentences to the existing pool")
parser.add_argument("--max-length", type=int, default=400)
parser.add_argument("--salt", default="xval", help="the shuffle's seed; each set has its own (xval, xval-test)")
args = parser.parse_args()

seen = set()
for root in args.exclude:
    for f in (root / "pool").glob(f"{args.lang}*.txt"):
        seen.update(s for s in f.read_text(encoding="utf-8").splitlines() if s)
    if (corpus := root / "lang" / args.lang / "corpus.jsonl").exists():
        seen.update(r["input"] for r in oc.jsonl(corpus))
pool_path = args.data / "pool" / f"{args.lang}.txt"
pool = oc.pool(args.data, args.lang) if args.add else []
seen.update(pool)

kinds = {n: re.compile(p) for n, p in {**SHARED, **LANGUAGES.get(args.lang, {})}.items()}
lines = [line for source in args.sources for line in source.read_text(encoding="utf-8").splitlines()]
sentences = list(dict.fromkeys(line.split("\t", 1)[1].strip() for line in lines if "\t" in line))
matches = {s: {n for n, r in kinds.items() if r.search(s)} for s in sentences
           if len(s) <= args.max_length and s not in seen}
salt = f"{args.salt}-extend" if args.add else args.salt
readable = sorted((s for s, found in matches.items() if found),
                  key=lambda s: hashlib.sha1(f"{salt}:{args.lang}:{s}".encode()).hexdigest())

if args.add:
    fresh = readable[: args.add]
    print(f"{args.lang}: {len(pool)} + {len(fresh)} = {len(pool) + len(fresh)} sentences")
    pool += fresh
else:
    chosen = set()
    for kind in sorted(kinds, key=lambda k: sum(k in matches[s] for s in readable)):  # rarest kinds first
        have = sum(kind in matches[s] for s in chosen)
        for s in (s for s in readable if kind in matches[s] and s not in chosen):
            if have >= args.min:
                break
            pool.append(s)
            chosen.add(s)
            have += 1
    for s in readable:
        if len(pool) >= args.size:
            break
        if s not in chosen:
            pool.append(s)
            chosen.add(s)
    counts = {k: sum(k in matches[s] for s in pool) for k in kinds}
    print(json.dumps({"lang": args.lang, "size": len(pool), "kinds": counts}, ensure_ascii=False))
pool_path.parent.mkdir(parents=True, exist_ok=True)
pool_path.write_text("".join(s + "\n" for s in pool), encoding="utf-8")
