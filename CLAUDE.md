# Verbalis

Verbalis rewrites text the way it is read aloud: numbers, dates, times, money, units, symbols, abbreviations, and web
addresses become words, in ar, cs, da, de, el, en, es, fi, fr, hi, hu, id, is, it, ja, ko, nb, nl, pl, pt, ro, sk, sv,
tr, and zh. It's the front end a TTS model needs, as a small
add-on library. The C++ core is the reference implementation; Python wraps it, and TypeScript is a pure port. All
three expose the same API: `Verbalizer(language, options)` with `process(text)` and `process_with_changes(text)`.

## Layout

- `cpp/`: the C++ core. `include/verbalis/verbalizer.h` is the public API. Under `src/verbalis/`:
  - `verbalizer.cpp`: the fixed pipeline, normalize → trim → terms → symbols with a condition → numbers → guillemets
    → symbols (a conditional reading, such as `<` before a number, must see the digits before numbers turns them into
    words; normalize leaves « » for the guillemets step, so numbers can tell 33» from an inch mark).
  - `text/`: the document and its edits, the context around a match, scanning, Unicode, and UTF-8.
  - `steps/`: normalize, trim, terms, and symbols.
  - `numbers/`: the number engine: matches, formats, patterns, and the scanners and helpers they share.
  - `languages/`: `language.h` (`Language`, and `PatternLanguage` with its default readings), `grammar.h` (joiners,
    noun forms, case, gender), the registry, and one folder per language: `<xx>/constants.h` (tables) and `<xx>/<name>.cpp` (the class).
- `tests/cpp/`: C++ tests, through the public API (`verbalize.h`), and the parity runner.
  `tests/parity/outputs/`: the parity outputs, one JSONL file per language, written by `regen.py` and not committed.
- `tests/lang/`: the test data. `<lang>/corpus.jsonl` is the target (below); `<lang>/gold.jsonl` holds the NeMo and
  WeTextProcessing cases; `accepted.jsonl` holds readings the user accepted beyond the corpus's; `score.py` scores
  them. The scripts and agents that built the corpus are at tag `corpus-v1`.
- `knowledge/`: the maintainers' local notes on what was decided and why, untracked, so a clone doesn't have it. If
  you have it, read `knowledge/provenance.md` before changing the core.
- `python/`: the Python package. `src/bindings.cpp` binds the public C++ API with nanobind (module
  `verbalis._verbalis`; its stub `verbalis/_verbalis.pyi` is committed and checked by `test_stub.py`); `verbalis/` is the package; `CMakeLists.txt` builds it
  from `cpp/`. `pyproject.toml` (repository root, scikit-build-core) also sets what the sdist ships: the C++ sources,
  the bindings, and licences, never `tests/`.
- `tests/python/`: pytest: the API (`test_verbalizer.py`), the corpus and gold ratchet (`test_lang.py`), the
  committed stub (`test_stub.py`), and the version (`test_version.py`). `tools/unicode-table.py` writes the TypeScript Unicode table from the C++ one.
- `ts/`: the TypeScript package, a pure port of the C++ (`src/` mirrors `cpp/src/verbalis/`). If you
  have `knowledge/`, read `knowledge/ts-port.md` before porting or changing it.
- `ts/test/`: vitest: the API (`verbalizer.test.ts`) and the parity contract (`parity.test.ts`).
- `tools/xval/`: the blind cross-validation of a language (pick sets, three blind readers, vote, score), with its
  agent prompts; its data stays outside the repo, one root per set (`--data` or `VERBALIS_XVAL`). See its `README.md`.

## Commands

```bash
cmake -S cpp -B cpp/build -DVERBALIS_BUILD_TESTS=ON && cmake --build cpp/build -j
ctest --test-dir cpp/build --output-on-failure             # unit tests
cpp/build/tests/verbalis_parity tests/parity/outputs        # parity summary per language and category
uv venv && uv pip install ".[test]" && .venv/bin/pytest     # Python package: build, API tests, and the ratchet
(cd ts && npm ci && npm run lint && npx vitest run)        # TypeScript: format and types, API and parity tests
.venv/bin/python tests/parity/regen.py                      # write the parity outputs, and print what a change alters
.venv/bin/python tests/lang/score.py [--corpus pl]        # accuracy against the corpus and the gold set, as a ratchet
VERBALIS_XVAL=<data root> .venv/bin/python tools/xval/score.py nl  # accuracy against the blind readers' vote
HERMES=<hermes-engine destroot> tools/hermes/run.sh       # parity on Hermes (React Native), after a rule change; run.sh says where to get Hermes
npx readme-aura build -f <fonts>                          # README.md and .github/assets/ from readme.source.md (Inter.ttf, InterBold.ttf)
```

A refactor must keep every parity output identical.

## Parity

- One set of sentences feeds every test: the corpus, plus the gold cases. `regen.py` writes what the C++ says for each
  input to `tests/parity/outputs/`, which isn't committed (CI writes it for every pull request); every implementation
  must reproduce it, and `tests/parity/api.jsonl` (options, and the changes of `process_with_changes`), exactly.
- A change to the C++ that changes any output is a behaviour change: the CI parity job lists the outputs it alters
  (or run `regen.py`), and the commit says which outputs changed and why. `regen.py` also rewrites `api.jsonl`, which is
  committed.
- Offsets in `process_with_changes` count Unicode code points in C++ and Python, and UTF-16 code units in TypeScript
  (converted in `ts/src/core.ts`, so they index JavaScript strings); `api.jsonl` records code points.
- Correctness: `tests/lang/<lang>/corpus.jsonl` is the target: the blind three-reader reference that `tools/xval`
  builds, the expected reading of every real sentence. Where the readers disagreed, it also holds the readings the judge
  accepted (rows marked `graded`); `tests/lang/corpus.sha256` pins it. The gold set adds NeMo's and WeTextProcessing's
  cases. A behaviour change must fail no case that `tests/lang/failures.json` doesn't list; remove newly passing ones
  with `score.py --write`. `score.py --corpus <lang>` lists the sentences Verbalis still misreads.

## Code style

- C++ follows `.clang-format` and `.clang-tidy`: CamelCase types, snake_case
  functions, `kCamelCase` constants, language behaviour in `languages/<xx>/constants.h` tables first and overridden
  readings second, UTF-32 inside and UTF-8 at the API. Format with `clang-format -i`; tables are excluded in
  `.clang-format-ignore`.
- A reading returns `std::optional`; `std::nullopt` leaves the match as written. A reading that builds on another
  calls a private helper, not the other reading, so each kind's acceptance checks run once. What the words around a
  match say (a case, a gender, a year rather than a count) is the language's `Cues`, from `cues_of(match)`. Helpers
  more than one language needs go in `numbers/scanning.h`.
- To add a language: add `cpp/src/verbalis/languages/<xx>/` (copy the closest language) and list its `.cpp` in
  `cpp/CMakeLists.txt`, declare its `language()` and add it to `kLanguages` in `languages/registry.cpp`, add `tests/cpp/numbers_<xx>_test.cpp`, and record its failing cases with `score.py --write`.

## ⚑ Gotchas

- `keys_at` returns views into its `Keys`: pass a lasting table, never a braced list, in a range-for (C++20 destroys
  the temporary before the loop body). To catch such bugs, build with `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"`
  and run `ctest`, which covers every parity input.

- Parity outputs are what the C++ says, right or wrong; parity means matching the reference, not being correct.
- `knowledge/code_style.md` (local) describes Phonemis. Its naming, formatting, and comment rules apply; its architecture and
  layout sections don't (the layout is in this file).
