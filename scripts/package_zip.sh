#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_ZIP="${1:-${REPO_ROOT}/bin/process-scheduling-demo.zip}"

mkdir -p "$(dirname "${OUT_ZIP}")"
rm -f "${OUT_ZIP}"

cd "${REPO_ROOT}"

INCLUDE_PATHS=(
    "Makefile"
    "Dockerfile.kali"
    "README.md"
    "include"
    "src"
    "tests"
    "scripts"
)

if [[ -f "docs/report.md" ]]; then
    INCLUDE_PATHS+=("docs/report.md")
fi

zip -rq "${OUT_ZIP}" "${INCLUDE_PATHS[@]}"
echo "Packaged submission archive: ${OUT_ZIP}"
