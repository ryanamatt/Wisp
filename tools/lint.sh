#!/usr/bin/env bash
#
# tools/lint.sh - run clang-tidy over src/ (or a single file)
#
# Usage:
#   tools/lint.sh [--check] [file.cpp]
#
#   (no args)    lint every .cpp under src/, report warnings
#   file.cpp     lint only that file
#   --check      treat any warning as an error and exit 1 (for CI/hooks)
#   -h, --help   show this help
#
# Needs build/compile_commands.json, so run `just build` first.
#
# Environment:
#   BUILD_DIR    build directory (default: build)

set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."

BUILD_DIR="${BUILD_DIR:-build}"
CHECK=0
FILE=""

usage() { sed -n '3,16p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; }

while [[ $# -gt 0 ]]; do
    case "$1" in
        --check)   CHECK=1 ;;
        -h|--help) usage; exit 0 ;;
        -*)        echo "Unknown option: $1" >&2; usage >&2; exit 1 ;;
        *)
            if [[ -n "${FILE}" ]]; then
                echo "Only one file may be given" >&2
                exit 1
            fi
            FILE="$1"
            ;;
    esac
    shift
done

if ! command -v clang-tidy >/dev/null 2>&1; then
    echo "clang-tidy not found. Install it: sudo pacman -S clang" >&2
    exit 1
fi

if [[ ! -f "${BUILD_DIR}/compile_commands.json" ]]; then
    echo "${BUILD_DIR}/compile_commands.json not found. Run: just build" >&2
    exit 1
fi

if [[ -n "${FILE}" ]]; then
    if [[ "${FILE}" != *.cpp ]]; then
        echo "Not a .cpp file: ${FILE}" >&2
        exit 1
    fi
    if [[ ! -f "${FILE}" ]]; then
        echo "File not found: ${FILE}" >&2
        exit 1
    fi
    files=("${FILE}")
else
    if [[ ! -d src ]]; then
        echo "Error: 'src' directory not found." >&2
        exit 1
    fi
    mapfile -d '' files < <(find src -type f -name '*.cpp' -print0 | sort -z)
    if [[ ${#files[@]} -eq 0 ]]; then
        echo "No .cpp files found under src/" >&2
        exit 1
    fi
fi

# GCC-built compile databases can carry flags clang does not know
# (e.g. Qt on Arch adds -mno-direct-extern-access). Lint against a
# filtered copy so the real build directory is left untouched.
tidy_db="$(mktemp -d)"
trap 'rm -rf "${tidy_db}"' EXIT
sed 's/ -mno-direct-extern-access//g' \
    "${BUILD_DIR}/compile_commands.json" > "${tidy_db}/compile_commands.json"

args=(--header-filter='^(src)/.*' --exclude-header-filter='third_party/.*' -p "${tidy_db}" --quiet)
if [[ "${CHECK}" -eq 1 ]]; then
    # clang-tidy exits 0 on plain warnings; this makes them fail the run.
    args+=(--warnings-as-errors='*')
fi

echo "Running clang-tidy on ${#files[@]} file(s)..."
clang-tidy "${args[@]}" "${files[@]}"
echo "Lint complete."

