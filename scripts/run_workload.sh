#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${REPO_ROOT}/bin/scheduler"
QUANTUM="${QUANTUM:-3}"
EXTRA_ARGS=("$@")

if [[ ! -x "${BIN}" ]]; then
    make -C "${REPO_ROOT}" build
fi

# Deterministic 10-process reference workload (PID, AT, BT, PR)
# Includes explicit IDLE gap [4, 5], simultaneous arrivals at t=5,
# and low-priority P2 (PR=5) rescued from starvation by Aging (W=5).
printf '%s\n' \
    1  0 4 3 \
    2  5 3 5 \
    3  5 6 2 \
    4  7 2 1 \
    5  9 5 3 \
    6 11 4 2 \
    7 13 7 4 \
    8 16 2 1 \
    9 18 3 2 \
   10 20 4 3 \
    6 \
    "${QUANTUM}" \
    0 | "${BIN}" "${EXTRA_ARGS[@]}"
