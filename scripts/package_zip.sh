#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_ZIP="${1:-${REPO_ROOT}/bin/process-scheduling-demo.zip}"

mkdir -p "$(dirname "${OUT_ZIP}")"
rm -f "${OUT_ZIP}"

cd "${REPO_ROOT}"

INCLUDE_PATHS=(
    "Makefile"
    "README.md"
    "include"
    "src"
    "tests"
    "scripts/run_workload.sh"
    "scripts/package_zip.sh"
)

if [[ -d "docs" ]]; then
    INCLUDE_PATHS+=("docs")
fi

zip -rq "${OUT_ZIP}" "${INCLUDE_PATHS[@]}"
echo "Packaged submission archive: ${OUT_ZIP}"
