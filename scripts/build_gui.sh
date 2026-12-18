#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/gui/build"

cmake -S "${ROOT_DIR}/gui" -B "${BUILD_DIR}" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" --parallel

# Place a copy alongside target/release/tmper and target/debug/tmper when present
# so `tmper gui` resolves it automatically without extra PATH setup.
for dir in "${ROOT_DIR}/target/release" "${ROOT_DIR}/target/debug"; do
    if [[ -d "${dir}" ]]; then
        cp -f "${BUILD_DIR}/tmper-gui" "${dir}/tmper-gui"
    fi
done

echo "Built KDE GUI binary: ${BUILD_DIR}/tmper-gui"
