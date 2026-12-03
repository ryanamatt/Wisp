#!/usr/bin/env bash
#
# install.sh - build wisp and install it to standard locations

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
INSTALL_BIN_DIR="${HOME}/.local/bin"
CONFIG_DIR="${XDG_CONFIG_HOME:-${HOME}/.config}/wisp"
WISP_SHARE_DIR="/usr/share/wisp"
ICON_DIR="/usr/share/icons/hicolor/scalable/apps"
MAN_DIR="${HOME}/.local/share/man/man1"

info()  { printf '\033[1;34m==>\033[0m %s\n' "$1"; }
warn()  { printf '\033[1;33m==> warning:\033[0m %s\n' "$1"; }
error() { printf '\033[1;31m==> error:\033[0m %s\n' "$1" >&2; }

if [[ ! -f "${SCRIPT_DIR}/CMakeLists.txt" ]]; then
    error "CMakeLists.txt not found next to this script. Run install.sh from the repo root."
    exit 1
fi

if ! command -v cmake >/dev/null 2>&1; then
    error "cmake not found. Install it first: sudo pacman -S cmake base-devel"
    exit 1
fi

if ! command -v sudo >/dev/null 2>&1; then
    error "sudo not found, but it's needed to install into ${WISP_SHARE_DIR}."
    exit 1
fi

if ! command -v quickshell >/dev/null 2>&1; then
    warn "quickshell not found on PATH. wisp needs it at runtime to actually draw the bar."
    warn "Install it (e.g. from the AUR: yay -S quickshell-git) before running 'wisp run'."
fi

info "Configuring build in ${BUILD_DIR}"
rm -rf "${BUILD_DIR}/qml"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release

info "Building wisp"
cmake --build "${BUILD_DIR}" --parallel "$(nproc)"

BUILT_BIN="${BUILD_DIR}/wisp"
if [[ ! -x "${BUILT_BIN}" ]]; then
    error "Build finished but ${BUILT_BIN} wasn't produced. Check the build log above."
    exit 1
fi

info "Installing QML tree to ${WISP_SHARE_DIR}/qml (sudo)"
sudo rm -rf "${WISP_SHARE_DIR}/qml"
sudo cmake --install "${BUILD_DIR}"

info "Verifying installed QML plugins"
plugin_problems=0
while IFS= read -r -d '' so; do
    if ldd "${so}" 2>/dev/null | grep -q "not found"; then
        error "${so} has unresolved dependencies"
        plugin_problems=1
    fi
    if command -v readelf >/dev/null 2>&1 \
        && readelf -d "${so}" 2>/dev/null | grep -E 'RPATH|RUNPATH' | grep -qF "${BUILD_DIR}"; then
        error "${so} depends on the build directory (RPATH)"
        plugin_problems=1
    fi
done < <(find "${WISP_SHARE_DIR}/qml/Wisp" -name '*.so' -print0)

if [[ "${plugin_problems}" -ne 0 ]]; then
    error "Installed QML plugins are not self-contained."
    exit 1
fi

info "Installing wisp binary to ${INSTALL_BIN_DIR}"
mkdir -p "${INSTALL_BIN_DIR}"
install -m 755 "${BUILT_BIN}" "${INSTALL_BIN_DIR}/wisp"

if [[ -f "${SCRIPT_DIR}/docs/wisp.1" ]]; then
    info "Installing man page to ${MAN_DIR}"
    install -Dm 644 "${SCRIPT_DIR}/docs/wisp.1" "${MAN_DIR}/wisp.1"
else
    warn "docs/wisp.1 not found, skipping manpage install."
fi

if [[ -f "${SCRIPT_DIR}/assets/wisp.svg" ]]; then
    info "Installing icon to ${ICON_DIR} (sudo)"
    sudo mkdir -p "${ICON_DIR}"
    sudo install -m 644 "${SCRIPT_DIR}/assets/wisp.svg" "${ICON_DIR}/wisp.svg"

    if command -v gtk-update-icon-cache >/dev/null 2>&1; then
        sudo gtk-update-icon-cache -f -t /usr/share/icons/hicolor >/dev/null 2>&1 || true
    fi
else
    warn "assets/wisp.svg not found, skipping icon install."
fi

if [[ ! -f "${CONFIG_DIR}/config.json" ]]; then
    if [[ -f "${SCRIPT_DIR}/config/config.json" ]]; then
        info "Seeding default config at ${CONFIG_DIR}/config.json"
        mkdir -p "${CONFIG_DIR}"
        cp "${SCRIPT_DIR}/config/config.json" "${CONFIG_DIR}/config.json"
    fi
else
    info "Existing config found at ${CONFIG_DIR}/config.json, leaving it alone"
fi

if [[ ! -f "${CONFIG_DIR}/jokes.txt" ]]; then
    if [[ -f "${SCRIPT_DIR}/config/jokes.txt" ]]; then
        info "Seeding default jokes at ${CONFIG_DIR}/jokes.txt"
        mkdir -p "${CONFIG_DIR}"
        cp "${SCRIPT_DIR}/config/jokes.txt" "${CONFIG_DIR}/jokes.txt"
    fi
else
    info "Existing jokes file found at ${CONFIG_DIR}/jokes.txt, leaving it alone"
fi

case ":${PATH}:" in
    *":${INSTALL_BIN_DIR}:"*)
        ;;
    *)
        warn "${INSTALL_BIN_DIR} is not on your PATH."
        warn "Add this to your shell rc (e.g. ~/.bashrc, ~/.zshrc, or ~/.config/fish/config.fish):"
        warn "  export PATH=\"\$HOME/.local/bin:\$PATH\""
        ;;
esac

info "Done. Try: wisp --help"
