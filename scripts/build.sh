#!/usr/bin/env bash
# ROCLIC
set -euo pipefail
: "${VCPKG_ROOT:?Set VCPKG_ROOT to a bootstrapped vcpkg checkout}"
# ROCLIC
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
cmake --preset linux
cmake --build --preset linux --parallel "${VIMP_BUILD_JOBS:-4}"
ctest --preset linux
# ROCLIC
