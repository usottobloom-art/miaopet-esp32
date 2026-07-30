#!/usr/bin/env bash

set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
output_app="${HOME}/Desktop/MiaoPet固件写入器.app"
esptool_path=""
firmware_path=""

while (($# > 0)); do
  case "$1" in
    --output)
      output_app="$2"
      shift 2
      ;;
    --esptool)
      esptool_path="$2"
      shift 2
      ;;
    --firmware)
      firmware_path="$2"
      shift 2
      ;;
    *)
      printf 'Unknown argument: %s\n' "$1" >&2
      exit 2
      ;;
  esac
done

if [[ -e "${output_app}" ]]; then
  printf 'Output already exists; choose a new path: %s\n' "${output_app}" >&2
  exit 1
fi

mkdir -p "${output_app}/Contents/MacOS" "${output_app}/Contents/Resources"
cp "${script_dir}/Info.plist" "${output_app}/Contents/Info.plist"
cp "${script_dir}/XiaoMiaoFlasher" \
  "${output_app}/Contents/MacOS/XiaoMiaoFlasher"
cp "${script_dir}/flash.command" \
  "${output_app}/Contents/Resources/flash.command"
chmod 755 "${output_app}/Contents/MacOS/XiaoMiaoFlasher" \
  "${output_app}/Contents/Resources/flash.command"

if [[ -n "${esptool_path}" ]]; then
  [[ -x "${esptool_path}" ]] || {
    printf 'esptool is not executable: %s\n' "${esptool_path}" >&2
    exit 1
  }
  cp "${esptool_path}" "${output_app}/Contents/Resources/esptool"
  chmod 755 "${output_app}/Contents/Resources/esptool"
fi

if [[ -n "${firmware_path}" ]]; then
  [[ -f "${firmware_path}" ]] || {
    printf 'Firmware does not exist: %s\n' "${firmware_path}" >&2
    exit 1
  }
  mkdir -p "${output_app}/Contents/Resources/firmware"
  cp "${firmware_path}" \
    "${output_app}/Contents/Resources/firmware/default-app.bin"
  shasum -a 256 \
    "${output_app}/Contents/Resources/firmware/default-app.bin" \
    > "${output_app}/Contents/Resources/firmware/default-app.sha256"
fi

printf 'Built %s\n' "${output_app}"
