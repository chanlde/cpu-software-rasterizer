#!/usr/bin/env bash

set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_root"

if command -v brew >/dev/null 2>&1; then
    cmake_prefix_path="${CMAKE_PREFIX_PATH:-$(brew --prefix)}"
else
    cmake_prefix_path="${CMAKE_PREFIX_PATH:-}"
fi

configure_args=(--preset release)
if [[ -n "$cmake_prefix_path" ]]; then
    configure_args+=("-DCMAKE_PREFIX_PATH=$cmake_prefix_path")
fi

cmake "${configure_args[@]}"
cmake --build --preset release --parallel

if [[ "${1:-}" != "--build-only" ]]; then
    exec "$project_root/build-release/cg_app"
fi
