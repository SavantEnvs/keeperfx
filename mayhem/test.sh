#!/usr/bin/env bash
#
# mayhem/test.sh — runs upstream's save-codec test suites (tests/save, built by mayhem/build.sh with
# upstream's normal flags): kfx_save_tests (round trips, damaged-file refusal, migrations, the real
# struct Game) and kfx_save_tests_records (high scores, continue/progress files), and checks a
# known-answer round trip: a written sample save must digest identically to its source state.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"
out="$SRC/mayhem/out"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

for b in kfx_save_tests kfx_save_tests_records rnc_load; do
  [ -x "$out/$b" ] || { echo "missing $out/$b — run mayhem/build.sh" >&2; emit_ctrf kfx-save-tests 0 1; exit 1; }
done

passed=0; failed=0
# "<N> checks, <F> failed" — each check is an asserted value.
run_suite() {
  local log n f
  log="$("$out/$1" 2>&1)"; local rc=$?
  echo "$log" | tail -3
  n="$(echo "$log" | sed -n 's/^\([0-9][0-9]*\) checks, \([0-9][0-9]*\) failed.*/\1/p' | tail -1)"
  f="$(echo "$log" | sed -n 's/^\([0-9][0-9]*\) checks, \([0-9][0-9]*\) failed.*/\2/p' | tail -1)"
  if [ -z "$n" ] || [ "$n" -eq 0 ]; then echo "$1: no check summary (rc=$rc)"; failed=$((failed + 1)); return; fi
  passed=$((passed + n - f)); failed=$((failed + f))
  [ "$rc" -eq 0 ] || { [ "$f" -gt 0 ] || failed=$((failed + 1)); }
}
run_suite kfx_save_tests
run_suite kfx_save_tests_records

# Known answer: a sample save written by this build reads back with every value intact (digest of the
# file must equal the digest of the in-memory state it was built from — checked inside --digest), and
# the arms file round-trips every Thing union member.
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
if "$out/kfx_save_tests" --write-arms "$tmp/arms.bin" && "$out/kfx_save_tests" --check-arms "$tmp/arms.bin" | grep -q "things read back identically"; then
  passed=$((passed + 1)); else echo "FAIL: thing arms round trip"; failed=$((failed + 1)); fi
if "$out/kfx_save_tests" --write-sample "$tmp/s.sav" && [ -s "$tmp/s.sav" ] && "$out/kfx_save_tests" --digest "$tmp/s.sav" > "$tmp/d1" \
   && [ -s "$tmp/d1" ] && "$out/kfx_save_tests" --digest "$tmp/s.sav" | cmp -s - "$tmp/d1"; then
  passed=$((passed + 1)); else echo "FAIL: sample save digest"; failed=$((failed + 1)); fi

# Known answer: each RNC file in mayhem/rnc-unpack/kat (packed by mayhem/rnc-unpack/gen_seeds.py, with valid
# CRCs) unpacks through LbFileLoadAtMax to exactly the bytes in its .out file; a corrupted copy is rejected.
for k in "$SRC"/mayhem/rnc-unpack/kat/*.rnc; do
  if "$out/rnc_load" "$k" > "$tmp/u" && [ -s "$tmp/u" ] && cmp -s "$tmp/u" "${k%.rnc}.out"; then
    passed=$((passed + 1)); else echo "FAIL: rnc unpack $(basename "$k")"; failed=$((failed + 1)); fi
done
cp "$SRC/mayhem/rnc-unpack/kat/runs.rnc" "$tmp/bad.rnc" && printf '\xff' | dd of="$tmp/bad.rnc" bs=1 seek=40 conv=notrunc 2>/dev/null
if ! "$out/rnc_load" "$tmp/bad.rnc" > /dev/null 2>&1; then passed=$((passed + 1)); else echo "FAIL: corrupted rnc accepted"; failed=$((failed + 1)); fi

emit_ctrf kfx-save-tests "$passed" "$failed"
