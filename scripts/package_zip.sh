#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_ZIP="${1:-${REPO_ROOT}/bin/CPEOPS - Endterm Project 1 Source.zip}"

cd "${REPO_ROOT}"

mkdir -p "$(dirname "${OUT_ZIP}")"
rm -f "${OUT_ZIP}"

INCLUDE_PATHS=(
    "Makefile"
    "README.md"
    "include"
    "src"
    "tests"
)

zip -rq "${OUT_ZIP}" "${INCLUDE_PATHS[@]}"
echo "Packaged submission archive: ${OUT_ZIP}"
