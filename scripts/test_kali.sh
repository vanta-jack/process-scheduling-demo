#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="process-scheduling-demo-kali:latest"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

echo "[kali] Building minimal Kali Linux test image (${IMAGE_NAME})..."
docker build -f "${REPO_ROOT}/Dockerfile.kali" -t "${IMAGE_NAME}" "${REPO_ROOT}"

echo "[kali] Running clean build, tests, and zip packaging inside kalilinux/kali-rolling..."
docker run --rm \
    -v "${REPO_ROOT}:/workspace" \
    -w /workspace \
    "${IMAGE_NAME}" \
    bash -c '
        set -euo pipefail
        cat /etc/os-release | head -n 2
        gcc --version | head -n 1
        make clean
        make all
        make test
        make zip
        ls -lh bin/scheduler bin/test_scheduler "bin/CPEOPS - Endterm Project 1 Source.zip"
    '
