#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
VENV_DIR="$REPO_ROOT/.venv"

if [[ $# -lt 1 || $# -gt 3 ]]; then
  echo "Usage: $0 <serial-port> [firmware-archive.zip] [baud-rate]" >&2
  exit 2
fi

PORT="$1"
ARCHIVE="${2:-}"
BAUD_RATE="${3:-460800}"

if [[ -x "$VENV_DIR/bin/python" ]]; then
  PYTHON="$VENV_DIR/bin/python"
elif command -v python3 >/dev/null 2>&1; then
  PYTHON="$(command -v python3)"
else
  echo "Python 3 is required to flash Lilka firmware." >&2
  exit 1
fi

FLASH_TEMP_DIR="$(mktemp -d)"
trap 'rm -rf -- "$FLASH_TEMP_DIR"' EXIT

FLASH_DIR=""
if [[ -z "$ARCHIVE" &&
      -f "$SCRIPT_DIR/bootloader.bin" &&
      -f "$SCRIPT_DIR/partitions.bin" &&
      -f "$SCRIPT_DIR/boot_app0.bin" ]]; then
  shopt -s nullglob
  PACKAGE_FIRMWARES=("$SCRIPT_DIR"/lilka-zxspectrum-firmware-*.bin)
  shopt -u nullglob
  if [[ ${#PACKAGE_FIRMWARES[@]} -ne 1 ]]; then
    echo "Expected exactly one versioned Lilka firmware binary beside flash.sh." >&2
    exit 1
  fi
  FLASH_DIR="$SCRIPT_DIR"
  FLASH_FIRMWARE="${PACKAGE_FIRMWARES[0]}"
else
  if [[ -z "$ARCHIVE" ]]; then
    VERSION_INFO="$REPO_ROOT/firmware/src/version_info.h"
    if [[ ! -f "$VERSION_INFO" ]]; then
      echo "Provide a firmware archive path when running flash.sh outside the repository." >&2
      exit 1
    fi
    FIRMWARE_VERSION="$(sed -nE 's/^[[:space:]]*#define[[:space:]]+FIRMWARE_VERSION_STRING[[:space:]]+"([^"]+)".*/\1/p' "$VERSION_INFO")"
    if [[ -z "$FIRMWARE_VERSION" ]]; then
      echo "Could not read FIRMWARE_VERSION_STRING from $VERSION_INFO" >&2
      exit 1
    fi
    ARCHIVE="$REPO_ROOT/firmware/.pio/build/lilka/lilka-zxspectrum-firmware-${FIRMWARE_VERSION}.zip"
  fi

  if [[ ! -f "$ARCHIVE" ]]; then
    echo "Firmware archive not found: $ARCHIVE" >&2
    echo "Run bash ./lilka/build.sh or provide an archive path." >&2
    exit 1
  fi

  FLASH_DIR="$FLASH_TEMP_DIR/firmware"
  mkdir -p "$FLASH_DIR"
  VERSIONED_FIRMWARE_NAME="$("$PYTHON" - "$ARCHIVE" "$FLASH_DIR" <<'PY'
from pathlib import Path
import sys
import zipfile

archive_path = Path(sys.argv[1])
destination = Path(sys.argv[2])
required_files = (
    "bootloader.bin",
    "partitions.bin",
    "boot_app0.bin",
)

with zipfile.ZipFile(archive_path) as archive:
    members = set(archive.namelist())
    missing_files = [name for name in required_files if name not in members]
    firmware_files = [
        name for name in members
        if name.startswith("lilka-zxspectrum-firmware-") and name.endswith(".bin")
    ]
    if missing_files:
        raise SystemExit(
            "Firmware archive is missing required files: " + ", ".join(missing_files)
        )
    if len(firmware_files) != 1:
        raise SystemExit("Firmware archive must contain exactly one versioned Lilka firmware binary.")
    for name in (*required_files, firmware_files[0]):
        (destination / name).write_bytes(archive.read(name))
    print(firmware_files[0])
PY
  )"
  FLASH_FIRMWARE="$FLASH_DIR/$VERSIONED_FIRMWARE_NAME"
fi

if ! "$PYTHON" -c 'import esptool' >/dev/null 2>&1; then
  if [[ "$PYTHON" == "$VENV_DIR/bin/python" ]]; then
    echo "Installing esptool into the project environment..."
    "$PYTHON" -m pip install esptool
  else
    echo "Creating a temporary environment for esptool..."
    "$PYTHON" -m venv "$FLASH_TEMP_DIR/esptool-venv"
    PYTHON="$FLASH_TEMP_DIR/esptool-venv/bin/python"
    "$PYTHON" -m pip install esptool
  fi
fi

echo "Flashing Lilka firmware to $PORT (LittleFS is not erased or replaced)..."
"$PYTHON" -m esptool \
  --chip esp32s3 \
  --port "$PORT" \
  --baud "$BAUD_RATE" \
  write_flash \
  --flash_mode qio \
  --flash_freq 80m \
  --flash_size 16MB \
  0x0000 "$FLASH_DIR/bootloader.bin" \
  0x8000 "$FLASH_DIR/partitions.bin" \
  0xe000 "$FLASH_DIR/boot_app0.bin" \
  0x10000 "$FLASH_FIRMWARE"
