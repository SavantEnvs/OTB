#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS the known-answer oracle built by mayhem/build.sh (build/bin/otb_oracle, normal
# flags): OTB's extended-filename, XML-metadata and geom-metadata parsers are run on fixed inputs and
# every printed value is compared with mayhem/test_expected.txt. A neutered/no-op program prints nothing
# and fails every line.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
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

ORACLE="$SRC/build/bin/otb_oracle"
[ -x "$ORACLE" ] || { echo "missing $ORACLE (mayhem/build.sh should have built it)" >&2; emit_ctrf otb-oracle 0 1; exit 1; }

actual=$("$ORACLE" 2>/dev/null) || true
passed=0; failed=0
while IFS= read -r want; do
  if printf '%s\n' "$actual" | grep -qxF -- "$want"; then
    passed=$((passed + 1))
  else
    echo "FAIL: expected line not produced: $want" >&2
    failed=$((failed + 1))
  fi
done < "$SRC/mayhem/test_expected.txt"
emit_ctrf otb-oracle "$passed" "$failed"
