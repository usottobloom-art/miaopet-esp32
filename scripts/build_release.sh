#!/usr/bin/env bash

set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
version="${1:-v0.1.0}"
version_number="${version#v}"
release_dir="${RELEASE_DIR:-${repo_root}/release/${version}}"
build_dir="${repo_root}/firmware/.pio/build/xiaomiao"
pio_bin="${PIO_BIN:-$(command -v pio || true)}"
esptool_bin="${ESPTOOL_BIN:-$(command -v esptool || true)}"
platformio_core_dir="${PLATFORMIO_CORE_DIR:-${HOME}/.platformio}"
boot_app0="${platformio_core_dir}/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"

if [[ -z "${pio_bin}" || ! -x "${pio_bin}" ]]; then
  printf '找不到 PlatformIO。请设置 PIO_BIN=/path/to/pio\n' >&2
  exit 1
fi

if [[ -z "${esptool_bin}" || ! -x "${esptool_bin}" ]]; then
  printf '找不到 esptool 可执行文件。请设置 ESPTOOL_BIN=/path/to/esptool\n' >&2
  exit 1
fi

if [[ ! -f "${boot_app0}" ]]; then
  printf '找不到 boot_app0.bin：%s\n' "${boot_app0}" >&2
  exit 1
fi

staging_dir="$(mktemp -d /tmp/miaopet-release.XXXXXX)"
trap 'rm -rf "${staging_dir}"' EXIT

printf '==> 运行桌面规则测试\n'
"${repo_root}/scripts/run_native_tests.sh"

printf '==> 编译 ESP32 固件\n'
"${pio_bin}" run -d "${repo_root}/firmware" -e xiaomiao

for required_file in bootloader.bin partitions.bin firmware.bin; do
  if [[ ! -f "${build_dir}/${required_file}" ]]; then
    printf '编译结果缺少 %s\n' "${required_file}" >&2
    exit 1
  fi
done

app_name="MiaoPet-ESP32-${version}-app.bin"
factory_name="MiaoPet-ESP32-${version}-factory.bin"
pack_name="MiaoPet-ESP32-${version}-macOS-arm64.zip"
app_path="${staging_dir}/${app_name}"
factory_path="${staging_dir}/${factory_name}"

cp "${build_dir}/firmware.bin" "${app_path}"

printf '==> 合并 4 MB 完整镜像\n'
"${esptool_bin}" --chip esp32 merge-bin \
  --output "${factory_path}" \
  --format raw \
  --flash-mode dio \
  --flash-size 4MB \
  --pad-to-size 4MB \
  0x1000 "${build_dir}/bootloader.bin" \
  0x8000 "${build_dir}/partitions.bin" \
  0xE000 "${boot_app0}" \
  0x10000 "${build_dir}/firmware.bin"

factory_size="$(stat -f '%z' "${factory_path}")"
if [[ "${factory_size}" != "4194304" ]]; then
  printf '完整镜像大小不正确：%s 字节\n' "${factory_size}" >&2
  exit 1
fi

boot_magic="$(xxd -p -s 4096 -l 1 "${factory_path}")"
partition_magic="$(xxd -p -s 32768 -l 2 "${factory_path}")"
app_magic="$(xxd -p -s 65536 -l 1 "${factory_path}")"
if [[ "${boot_magic}" != "e9" || "${partition_magic}" != "aa50" || "${app_magic}" != "e9" ]]; then
  printf '完整镜像结构检查失败。\n' >&2
  exit 1
fi

printf '==> 打包 macOS 刷机工具\n'
pack_root="${staging_dir}/MiaoPet-ESP32-${version}-macOS-arm64"
mkdir -p "${pack_root}/firmware"
"${repo_root}/tools/xiaomiao-flasher/build_app.sh" \
  --esptool "${esptool_bin}" \
  --firmware "${app_path}" \
  --output "${pack_root}/MiaoPet固件写入器.app"
cp "${app_path}" "${factory_path}" "${pack_root}/firmware/"
cp "${repo_root}/docs/flashing.md" "${pack_root}/刷机说明.md"

(
  cd "${pack_root}/firmware"
  shasum -a 256 "${app_name}" "${factory_name}" > SHA256SUMS.txt
)

ditto -c -k --sequesterRsrc --keepParent \
  "${pack_root}" "${staging_dir}/${pack_name}"

mkdir -p "${release_dir}"
cp "${app_path}" "${factory_path}" "${staging_dir}/${pack_name}" "${release_dir}/"
(
  cd "${release_dir}"
  shasum -a 256 "${app_name}" "${factory_name}" "${pack_name}" > SHA256SUMS.txt
)

printf '\nRelease %s 已生成：\n' "${version_number}"
find "${release_dir}" -maxdepth 1 -type f -print | sort
