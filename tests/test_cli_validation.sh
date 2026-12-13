#!/usr/bin/env bash
set -euo pipefail

BIN="./bin/scheduler"

# Feed invalid inputs (non-numeric, negative, zero burst, duplicate PID, invalid quantum)
# followed by valid inputs for all 10 processes, run All (option 6) with default quantum, then exit.
OUTPUT=$(printf '%s\n' \
    "abc" "-1" "1" "xyz" "-5" "0" "0" "-2" "4" "-1" "3" \
    "1" "2" "5" "3" "5" \
    "3" "5" "6" "2" \
    "4" "7" "2" "1" \
    "5" "9" "5" "3" \
    "6" "11" "4" "2" \
    "7" "13" "7" "4" \
    "8" "16" "2" "1" \
    "9" "18" "3" "2" \
    "10" "20" "4" "3" \
    "99" "6" "0" "abc" "" \
    "0" | "${BIN}")

echo "${OUTPUT}" | grep -q "Invalid input: please enter a valid integer."
echo "${OUTPUT}" | grep -q "Invalid input: value must be >= 1."
echo "${OUTPUT}" | grep -q "Invalid input: PID P1 was already entered."
echo "${OUTPUT}" | grep -q "Algorithmic Comparison Summary"
echo "${OUTPUT}" | grep -q "Priority Scheduling with Aging (Aging Threshold = 5"
echo "${OUTPUT}" | grep -q "IDLE"

echo "ALL CLI INPUT VALIDATION & INTEGRATION TESTS PASSED."
