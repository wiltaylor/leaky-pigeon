#!/usr/bin/env bash
# Linux x86-64. Keep all toolchains and Python packages in this checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
TOOLS="$PWD/.tools"
mkdir -p "$TOOLS"
for tool in curl unzip sha256sum cmake ninja make magick; do
  command -v "$tool" >/dev/null || { echo "Missing $tool" >&2; exit 1; }
done

download_checked() {
  local file="$1" url="$2" sum="$3"
  if ! echo "$sum  $file" | sha256sum --check --status 2>/dev/null; then
    curl --fail --location --retry 3 --output "$file.download" "$url"
    echo "$sum  $file.download" | sha256sum --check
    mv "$file.download" "$file"
  fi
}

if [[ ! -x "$TOOLS/sdk/bin/mkpsxiso" && -z "${SDK:-}" ]]; then
  download_checked "$TOOLS/PSn00bSDK.zip" \
    'https://github.com/Lameguy64/PSn00bSDK/releases/download/v0.24/PSn00bSDK-0.24-Linux.zip' \
    5ada7c9478d795b22bde96ee23d6869290c14a740bcde3d57c01c342a26ded35
  unzip -qo "$TOOLS/PSn00bSDK.zip" -d "$TOOLS/psn00b"
  ln -sfn psn00b/PSn00bSDK-0.24-Linux "$TOOLS/sdk"
fi

PY="$TOOLS/venv/bin/python"
if command -v uv >/dev/null; then
  if [[ ! -x "$PY" ]]; then uv venv --python 3.12 "$TOOLS/venv"; fi
  install_requirements() { uv pip install --python "$PY" -r "$1"; }
else
  if [[ ! -x "$PY" ]]; then python3 -m venv "$TOOLS/venv"; fi
  install_requirements() { "$PY" -m pip install -r "$1"; }
fi
install_requirements tools/requirements.txt
for flag in "$@"; do
  case "$flag" in
    --tests)
      install_requirements tests/requirements.txt
      if [[ ! -x "${CHROME:-/opt/google/chrome/chrome}" ]]; then
        PLAYWRIGHT_BROWSERS_PATH="$TOOLS/browsers" "$PY" -m playwright install chromium
      fi
      ;;
    --redux)
      mkdir -p "$TOOLS/redux"
      if [[ ! -x "$TOOLS/redux/squashfs-root/AppRun" ]]; then
        download_checked "$TOOLS/redux/redux.zip" \
          'https://distrib.app/storage/assets/29e/7e1/7a7/40c27d24394f80bda985bc6213452a90b7cb4e3cf855c2626cd797a/PCSX-Redux-1d1a6620-linux-x86_64.zip' \
          237fb0ecdc0cf49555e7fd450fd31b88851c1be2ff39e368038b37e5cb7d4f02
        (cd "$TOOLS/redux"
         unzip -qo redux.zip
         chmod +x PCSX-Redux-HEAD-x86_64.AppImage
         ./PCSX-Redux-HEAD-x86_64.AppImage --appimage-extract >/dev/null)
      fi
      ;;
    --emulator)
      if [[ ! -d "$TOOLS/emsdk/.git" ]]; then
        git clone https://github.com/emscripten-core/emsdk.git "$TOOLS/emsdk"
        git -C "$TOOLS/emsdk" checkout 8a318c8b9a41a21936328f0fdff3498d46b7b518
      fi
      "$TOOLS/emsdk/emsdk" install 7.0.5
      "$TOOLS/emsdk/emsdk" activate 7.0.5
      ;;
    *) echo 'Usage: tools/setup.sh [--tests] [--redux] [--emulator]' >&2; exit 2 ;;
  esac
done
