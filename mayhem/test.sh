#!/usr/bin/env bash
# mayhem/test.sh — run the known-answer self test of GWToolbox's INI and JSON settings parsers
# (built by mayhem/build.sh with normal flags). Upstream ships no tests that run off Windows.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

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

EXPECTED=16   # checks in mayhem/harnesses/selftest.cpp
runner="$SRC/mayhem/out/test/selftest"
if [ ! -x "$runner" ]; then
  echo "selftest runner missing: $runner (mayhem/build.sh should have built it)" >&2
  emit_ctrf selftest 0 "$EXPECTED"
  exit 1
fi

log=$("$runner" 2>&1); rc=$?
printf '%s\n' "$log"
passed=$(printf '%s\n' "$log" | grep -c '^PASS ' || true)
failed=$(printf '%s\n' "$log" | grep -c '^FAIL ' || true)
# Checks that never reported (the runner died or was neutered) count as failures.
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
[ "$rc" -ne 0 ] && [ "$failed" -eq 0 ] && failed=1
emit_ctrf selftest "$passed" "$failed"
