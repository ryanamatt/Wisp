#!/usr/bin/env bash
#
# tools/manpage.sh - generate docs/wisp.1 from docs/wisp.1.md using pandoc
#
# Usage:
#   tools/manpage.sh           Regenerate docs/wisp.1
#   tools/manpage.sh --check   Fail if docs/wisp.1 is out of date (for CI/hooks)

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="${ROOT}/docs/wisp.1.md"
OUT="${ROOT}/docs/wisp.1"

CHECK=0
case "${1:-}" in
    "")      ;;
    --check) CHECK=1 ;;
    *)
        echo "Usage: $0 [--check]" >&2
        exit 1
        ;;
esac

if ! command -v pandoc >/dev/null 2>&1; then
    echo "error: pandoc not found. Install it: sudo pacman -S pandoc-cli" >&2
    exit 1
fi

render() {
    pandoc --standalone --from markdown --to man "${SRC}"
}

if [[ "${CHECK}" -eq 1 ]]; then
    if [[ ! -f "${OUT}" ]] || ! diff -q <(render) "${OUT}" >/dev/null; then
        echo "error: ${OUT#"${ROOT}"/} is out of date. Run: just manpage" >&2
        exit 1
    fi
    echo "docs/wisp.1 is up to date"
    exit 0
fi

mkdir -p "$(dirname "${OUT}")"
render > "${OUT}"
echo "Wrote ${OUT#"${ROOT}"/}"
