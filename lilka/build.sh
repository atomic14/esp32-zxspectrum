#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
VENV_DIR="$REPO_ROOT/.venv"

if [[ ! -f /etc/os-release ]]; then
  echo "Cannot identify the operating system; this script requires Debian or Ubuntu." >&2
  exit 1
fi

# shellcheck disable=SC1091
source /etc/os-release
case "${ID:-}" in
  debian|ubuntu) ;;
  *)
    echo "This script supports Debian and Ubuntu (detected: ${ID:-unknown})." >&2
    exit 1
    ;;
esac

required_packages=(
  build-essential
  ca-certificates
  curl
  git
  python3
  python3-pip
  python3-venv
)
missing_packages=()

for package in "${required_packages[@]}"; do
  if ! dpkg-query -W -f='${Status}' "$package" 2>/dev/null | grep -q 'install ok installed'; then
    missing_packages+=("$package")
  fi
done

if (( ${#missing_packages[@]} > 0 )); then
  if (( EUID == 0 )); then
    SUDO=()
  elif command -v sudo >/dev/null 2>&1; then
    SUDO=(sudo)
  else
    echo "Missing Debian/Ubuntu packages: ${missing_packages[*]}. Install them as root or install sudo." >&2
    exit 1
  fi

  "${SUDO[@]}" apt-get update
  "${SUDO[@]}" apt-get install -y --no-install-recommends "${missing_packages[@]}"
fi

if [[ ! -x "$VENV_DIR/bin/python" ]]; then
  echo "Creating Python virtual environment at $VENV_DIR"
  python3 -m venv "$VENV_DIR"
fi

# Activate the project environment so PlatformIO and its dependencies stay
# isolated from the system Python.
# shellcheck disable=SC1091
source "$VENV_DIR/bin/activate"

python -m pip install --upgrade pip platformio

echo "Building Lilka firmware..."
pio run --project-dir "$REPO_ROOT/firmware" -e lilka

BUILD_DIR="$REPO_ROOT/firmware/.pio/build/lilka"
PIO_CORE_DIR="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}"
BOOT_APP0="$PIO_CORE_DIR/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"

if [[ ! -f "$BOOT_APP0" ]]; then
  echo "Could not find boot_app0.bin at $BOOT_APP0" >&2
  exit 1
fi

FIRMWARE_VERSION="$(sed -nE 's/^[[:space:]]*#define[[:space:]]+FIRMWARE_VERSION_STRING[[:space:]]+"([^"]+)".*/\1/p' "$REPO_ROOT/firmware/src/version_info.h")"
if [[ -z "$FIRMWARE_VERSION" ]]; then
  echo "Could not read FIRMWARE_VERSION_STRING from firmware/src/version_info.h" >&2
  exit 1
fi

ARCHIVE="$BUILD_DIR/lilka-zxspectrum-firmware-${FIRMWARE_VERSION}.zip"
VERSIONED_FIRMWARE_NAME="lilka-zxspectrum-firmware-${FIRMWARE_VERSION}.bin"
VERSIONED_FIRMWARE_PATH="$BUILD_DIR/$VERSIONED_FIRMWARE_NAME"
mv "$BUILD_DIR/firmware.bin" "$VERSIONED_FIRMWARE_PATH"
echo "Packaging firmware and flash files into $ARCHIVE..."
python - "$ARCHIVE" \
  "$VERSIONED_FIRMWARE_PATH" \
  "$VERSIONED_FIRMWARE_NAME" \
  "$BUILD_DIR/bootloader.bin" \
  "$BUILD_DIR/partitions.bin" \
  "$BOOT_APP0" \
  "$SCRIPT_DIR/flash.sh" <<'PY'
from pathlib import Path
import sys
import zipfile

archive_path = Path(sys.argv[1])
firmware_path = Path(sys.argv[2])
versioned_firmware_name = sys.argv[3]
files = [Path(path) for path in sys.argv[4:]]
required_paths = [firmware_path, *files]
missing_files = [str(path) for path in required_paths if not path.is_file()]
if missing_files:
    raise SystemExit("Required firmware files are missing: " + ", ".join(missing_files))

with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
    archive.write(firmware_path, arcname=versioned_firmware_name)
    for path in files:
        archive.write(path, arcname=path.name)
    archive.writestr(
        "flash-layout.txt",
        "Flash the binaries at these offsets:\n"
        "0x0000  bootloader.bin\n"
        "0x8000  partitions.bin\n"
        "0xe000  boot_app0.bin\n"
        "0x10000 " + versioned_firmware_name + "\n",
    )
PY

echo "Build complete:"
echo "  Firmware: $VERSIONED_FIRMWARE_PATH"
echo "  Flash package: $ARCHIVE"
