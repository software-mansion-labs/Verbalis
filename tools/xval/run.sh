#!/bin/bash
# The cross-validation of a set, one language at a time: DeepSeek, Luna, and Qwen read it blind side by side (four
# batches each at once), then the 2-of-3 vote, with Qwen judging three-way splits. Batches already answered are
# skipped; the judge's cache is cleared because the vote's inputs change.
#   tools/xval/run.sh <data root> nl nb sv ...
here="$(cd "$(dirname "$0")" && pwd)"
export VERBALIS_XVAL="$1"
shift
for l in "$@"; do
  for m in deepseek-v4.1-flash gpt-6-luna qwen3.8-flash; do
    python3 "$here/blind.py" "$l" --model "opencode/$m" --jobs 4 | tail -1 &
  done
  wait
  rm -rf "$VERBALIS_XVAL/build/judge/$l"
  python3 "$here/judge.py" "$l"
  python3 "$here/cost.py" | head -1
done
echo ALL DONE
