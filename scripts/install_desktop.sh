#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GUI_BIN=""

if [[ -x "${ROOT_DIR}/target/release/tmper-gui" ]]; then
    GUI_BIN="${ROOT_DIR}/target/release/tmper-gui"
elif [[ -x "${ROOT_DIR}/gui/build/tmper-gui" ]]; then
    GUI_BIN="${ROOT_DIR}/gui/build/tmper-gui"
else
    echo "tmper-gui not found. Run ./scripts/build_gui.sh first." >&2
    exit 1
fi

APP_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
ICON_DIR="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/scalable/apps"

mkdir -p "${APP_DIR}" "${ICON_DIR}"

cp -f "${ROOT_DIR}/gui/resources/io.github.rhyszhang1.tmper.svg" \
    "${ICON_DIR}/io.github.rhyszhang1.tmper.svg"

sed "s|@TMPER_GUI_EXEC@|${GUI_BIN}|g" \
    "${ROOT_DIR}/gui/resources/io.github.rhyszhang1.tmper.desktop.in" \
    > "${APP_DIR}/io.github.rhyszhang1.tmper.desktop"

chmod 644 "${APP_DIR}/io.github.rhyszhang1.tmper.desktop" \
    "${ICON_DIR}/io.github.rhyszhang1.tmper.svg"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "${APP_DIR}" || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f -t "${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor" >/dev/null 2>&1 || true
fi
if command -v kbuildsycoca6 >/dev/null 2>&1; then
    kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
fi

echo "Installed KDE desktop entry: ${APP_DIR}/io.github.rhyszhang1.tmper.desktop"
echo "Installed icon: ${ICON_DIR}/io.github.rhyszhang1.tmper.svg"
