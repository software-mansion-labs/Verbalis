"""Opencode calls with cost logging, and what every script here shares: the data root, the readers, the batches, and
how two readings compare.

A data root holds one set, a dev set or a test set: pool/<lang>.txt (the sentences) and build/ (the blind readings,
the votes, and build/cost.jsonl). Every script takes it as --data, or from the VERBALIS_XVAL environment variable.
"""
import argparse
import json
import os
import re
import subprocess
import time
import unicodedata
from pathlib import Path
from typing import Callable

AGENTS = Path(__file__).resolve().parent / "agents"
OPENCODE = str(Path.home() / ".opencode/bin/opencode")
# The blind readers: DeepSeek and Luna always, Qwen as the third vote and the judge of three-way splits
DEEPSEEK, LUNA, QWEN = "opencode/deepseek-v4.1-flash", "opencode/gpt-6-luna", "opencode/qwen3.8-flash"
READERS = (DEEPSEEK, LUNA, QWEN)
PROMPT = ("The first attached file is your task, the second the rules of the language, the third the batch. Do the task "
          "for every sentence of the batch, but use no tools: print the JSON lines of your answers and nothing else.")
CHUNK = 20


def parser(doc: str) -> argparse.ArgumentParser:
    """An argument parser with --data, the set's data root."""
    p = argparse.ArgumentParser(description=doc, formatter_class=argparse.RawDescriptionHelpFormatter)
    env = os.environ.get("VERBALIS_XVAL")
    p.add_argument("--data", type=Path, default=Path(env) if env else None, required=not env,
                   help="the set's data root (default: $VERBALIS_XVAL)")
    return p


def name(model: str) -> str:
    """The folder of a model's readings under build/: opencode/gpt-6-luna -> gpt-6-luna."""
    return model.split("/")[-1]


def normalized(text: str, marks: bool = False) -> str:
    """A reading as compared: NFKC, casefolded, without whitespace, punctuation, and, unless marks, combining marks
    (optional diacritics such as Arabic harakat: "ألفًا" = "ألفا")."""
    text = unicodedata.normalize("NFKC", text).casefold()
    return "".join(c for c in text if not c.isspace() and not unicodedata.category(c).startswith("P")
                   and (marks or unicodedata.category(c) != "Mn"))


def jsonl(path: Path) -> list[dict]:
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line]


def write_jsonl(path: Path, rows) -> None:
    path.write_text("".join(json.dumps(r, ensure_ascii=False) + "\n" for r in rows), encoding="utf-8")


def pool(root: Path, lang: str) -> list[str]:
    return [s for s in (root / "pool" / f"{lang}.txt").read_text(encoding="utf-8").splitlines() if s]


def readings(root: Path, model: str, lang: str) -> dict[str, list[str]]:
    """A blind reader's readings of a set, by input; empty if it hasn't read the set."""
    path = root / "build" / name(model) / f"{lang}.jsonl"
    return {r["input"]: r["outputs"] for r in jsonl(path)} if path.exists() else {}


def ask(root: Path, model: str, files: list[Path], tag: dict, prompt: str = PROMPT) -> str:
    """Runs the model on the attached files with --format json, returns the text it wrote, and appends the call's cost
    and tokens to build/cost.jsonl."""
    args = [OPENCODE, "run", "--standalone", "--format", "json", "-m", model]
    for f in files:
        args += ["-f", str(f)]
    started = time.time()
    try:
        said = subprocess.run(args + ["--", prompt], cwd=root, capture_output=True, text=True, timeout=1800,
                              stdin=subprocess.DEVNULL).stdout
    except subprocess.TimeoutExpired:
        said = ""
    texts, cost, tokens = [], 0.0, {"input": 0, "output": 0, "reasoning": 0, "cache_read": 0, "cache_write": 0}
    for line in said.splitlines():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        part = event.get("part", {})
        if event.get("type") == "text":
            texts.append(part.get("text", ""))
        elif event.get("type") == "step_finish":
            cost += part.get("cost", 0) or 0
            t = part.get("tokens", {})
            for k in ("input", "output", "reasoning"):
                tokens[k] += t.get(k, 0) or 0
            tokens["cache_read"] += t.get("cache", {}).get("read", 0) or 0
            tokens["cache_write"] += t.get("cache", {}).get("write", 0) or 0
    with (root / "build" / "cost.jsonl").open("a") as log:
        log.write(json.dumps({"time": round(started), "model": model, **tag, "cost": round(cost, 6), **tokens}) + "\n")
    return "\n".join(texts)


def answers(call: Callable[[], str], size: int, key: str) -> dict[int, object]:
    """The answers to a batch of size lines, {"n": 7, key: ...}, by n: up to three calls, until every line has one. A
    line written as broken JSON is lost; the rest of the batch still counts."""
    found = {}
    for _ in range(3):
        for line in call().splitlines():
            if re.match(r'^\{"n": ?\d+', line.strip()):
                try:
                    row = json.loads(line.strip())
                except json.JSONDecodeError:
                    continue
                if key in row:
                    found[row["n"]] = row[key]
        if len(found) == size:
            break
    return found
