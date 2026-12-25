#!/usr/bin/env bash

# Flash the PY32L020 IAP Release firmware with J-Link.
#
# Run from the repository root:
#   ./code/StopWatch_BSCN_Base_IAP/flash_release.sh          Build Release and flash it.
#   ./code/StopWatch_BSCN_Base_IAP/flash_release.sh -f       Flash the existing Release ELF directly.
#
# Run from the code/StopWatch_BSCN_Base_IAP directory:
#   ./flash_release.sh
#   ./flash_release.sh -f
#   ./flash_release.sh --help

set -euo pipefail

IAP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
FIRMWARE="${IAP_DIR}/build/Release/PY32L020.elf"

JLINK_EXE="${JLINK_EXE:-/Applications/SEGGER/JLink/JLinkExe}"
JLINK_DEVICE="${JLINK_DEVICE:-PY32L020x5}"
JLINK_SPEED="${JLINK_SPEED:-1000}"
BUILD_FIRMWARE=1

usage()
{
    cat <<EOF
Usage: $(basename "$0") [OPTION]

Run from the repository root:
  ./code/StopWatch_BSCN_Base_IAP/flash_release.sh
  ./code/StopWatch_BSCN_Base_IAP/flash_release.sh -f

Run from the code/StopWatch_BSCN_Base_IAP directory:
  ./flash_release.sh
  ./flash_release.sh -f

Build and flash:
  $(basename "$0")
      Incrementally build build/Release/PY32L020.elf, then flash it.

Fast flash:
  $(basename "$0") -f
  $(basename "$0") --flash-only
      Flash the existing Release ELF without running CMake.

Options:
  -f, --flash-only  Skip the Release build.
  -h, --help        Show this help message.

Environment variables:
  JLINK_EXE         J-Link Commander path.
  JLINK_DEVICE      J-Link device name. Default: PY32L020x5
  JLINK_SPEED       SWD speed in kHz. Default: 1000

Example:
  JLINK_SPEED=4000 $(basename "$0") -f
EOF
}

case "${1:-}" in
    "")
        ;;
    -f|--flash-only)
        BUILD_FIRMWARE=0
        ;;
    -h|--help)
        usage
        exit 0
        ;;
    *)
        echo "Error: unsupported option: $1" >&2
        usage >&2
        exit 1
        ;;
esac

if [[ ! -x "${JLINK_EXE}" ]]; then
    echo "Error: J-Link Commander was not found: ${JLINK_EXE}" >&2
    exit 1
fi

cd "${IAP_DIR}"

if [[ "${BUILD_FIRMWARE}" -eq 1 ]]; then
    if ! command -v cmake >/dev/null 2>&1; then
        echo "Error: cmake was not found." >&2
        exit 1
    fi

    if [[ ! -f "${IAP_DIR}/build/Release/build.ninja" ]]; then
        echo "Configuring Release firmware..."
        cmake --preset Release
    fi

    echo "Building Release firmware..."
    cmake --build --preset Release
fi

if [[ ! -f "${FIRMWARE}" ]]; then
    echo "Error: Release firmware was not generated: ${FIRMWARE}" >&2
    exit 1
fi

echo "Flashing ${FIRMWARE}..."
"${JLINK_EXE}" \
    -device "${JLINK_DEVICE}" \
    -if SWD \
    -speed "${JLINK_SPEED}" \
    -autoconnect 1 <<EOF
r
h
loadfile "${FIRMWARE}"
r
g
exit
EOF

echo "Release IAP firmware flashed successfully."
