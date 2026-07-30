#!/bin/zsh

set -u
set -o pipefail
umask 077

readonly SCRIPT_DIR="${0:A:h}"
readonly REPO_CANDIDATE="${SCRIPT_DIR:h:h}"
if [[ -n "${XIAOMIAO_PROJECT_ROOT:-}" ]]; then
  readonly PROJECT_ROOT="${XIAOMIAO_PROJECT_ROOT}"
elif [[ -f "${REPO_CANDIDATE}/requirements.txt" ]]; then
  readonly PROJECT_ROOT="${REPO_CANDIDATE}"
else
  readonly PROJECT_ROOT=""
fi

readonly DEFAULT_FIRMWARE_BIN="${SCRIPT_DIR}/firmware/default-app.bin"
readonly DEFAULT_SHA256_FILE="${SCRIPT_DIR}/firmware/default-app.sha256"
readonly BACKUP_DIR="${XIAOMIAO_BACKUP_DIR:-${HOME}/Library/Application Support/MiaoPet Flasher/backups}"
readonly BAUD_RATE="460800"
readonly FULL_FLASH_SIZE="4194304"
readonly APP_MIN_SIZE="65536"
readonly APP_MAX_SIZE="3145728"

firmware_bin=""
write_mode="app"
self_test=false

while (( $# > 0 )); do
  case "$1" in
    --firmware)
      (( $# >= 2 )) || exit 2
      firmware_bin="$2"
      shift 2
      ;;
    --mode)
      (( $# >= 2 )) || exit 2
      write_mode="$2"
      shift 2
      ;;
    --self-test)
      self_test=true
      shift
      ;;
    *)
      print "未知参数：$1"
      exit 2
      ;;
  esac
done

show_dialog() {
  local message="$1"
  local icon_name="${2:-note}"
  /usr/bin/osascript - "${message}" "${icon_name}" <<'APPLESCRIPT'
on run argv
  set messageText to item 1 of argv
  set iconName to item 2 of argv
  set AppleScript's text item delimiters to "\\n"
  set messageLines to text items of messageText
  set AppleScript's text item delimiters to return
  set messageText to messageLines as text
  set AppleScript's text item delimiters to ""
  if iconName is "stop" then
    display dialog messageText with title "小喵固件写入器" buttons {"好"} default button "好" with icon stop
  else
    display dialog messageText with title "小喵固件写入器" buttons {"好"} default button "好" with icon note
  end if
end run
APPLESCRIPT
}

fail() {
  local message="$1"
  print
  print "错误：${message}"
  print "没有继续写入设备。"
  show_dialog "${message}\n\n没有继续写入设备，请查看终端记录。" "stop"
  exit 1
}

print "========================================"
print "        小喵固件写入器 1.1"
print "========================================"
print

typeset -a ESPTOOL_CMD
if [[ -n "${XIAOMIAO_ESPTOOL:-}" && -x "${XIAOMIAO_ESPTOOL}" ]]; then
  ESPTOOL_CMD=("${XIAOMIAO_ESPTOOL}")
elif [[ -x "${SCRIPT_DIR}/esptool" ]]; then
  ESPTOOL_CMD=("${SCRIPT_DIR}/esptool")
elif [[ -n "${PROJECT_ROOT}" && -x "${PROJECT_ROOT}/.venv/bin/python" ]] &&
    "${PROJECT_ROOT}/.venv/bin/python" -m esptool version >/dev/null 2>&1; then
  ESPTOOL_CMD=("${PROJECT_ROOT}/.venv/bin/python" -m esptool)
elif (( $+commands[esptool] )); then
  ESPTOOL_CMD=("${commands[esptool]}")
else
  fail "找不到 esptool。请安装 requirements.txt 中锁定的版本，或设置 XIAOMIAO_ESPTOOL。"
fi

esptool_version_output=$("${ESPTOOL_CMD[@]}" version 2>/dev/null) ||
  fail "esptool 无法运行。"
if [[ "${esptool_version_output}" == *"v5."* ||
      "${esptool_version_output}" == *" 5."* ]]; then
  readonly CMD_IMAGE_INFO="image-info"
  readonly CMD_READ_FLASH="read-flash"
  readonly CMD_WRITE_FLASH="write-flash"
  readonly CMD_VERIFY_FLASH="verify-flash"
else
  readonly CMD_IMAGE_INFO="image_info"
  readonly CMD_READ_FLASH="read_flash"
  readonly CMD_WRITE_FLASH="write_flash"
  readonly CMD_VERIFY_FLASH="verify_flash"
fi

if [[ "${self_test}" == true ]]; then
  print "自检通过：${esptool_version_output}"
  print "备份目录：${BACKUP_DIR}"
  exit 0
fi

if [[ -z "${firmware_bin}" && -f "${DEFAULT_FIRMWARE_BIN}" ]]; then
  firmware_bin="${DEFAULT_FIRMWARE_BIN}"
fi
[[ -n "${firmware_bin}" ]] ||
  fail "没有选择固件，且应用包内未附带默认固件。"
[[ -f "${firmware_bin}" ]] ||
  fail "找不到所选固件：${firmware_bin}"
[[ "${firmware_bin:l}" == *.bin ]] ||
  fail "所选文件不是 .bin 固件。"
[[ "${write_mode}" == "app" || "${write_mode}" == "factory" ]] ||
  fail "写入类型无效：${write_mode}"

firmware_size=$(/usr/bin/stat -f "%z" "${firmware_bin}" 2>/dev/null || print 0)
actual_sha256=$(/usr/bin/shasum -a 256 "${firmware_bin}" | /usr/bin/awk '{print $1}')

if [[ "${firmware_bin}" == "${DEFAULT_FIRMWARE_BIN}" &&
      -f "${DEFAULT_SHA256_FILE}" ]]; then
  expected_sha256=$(/usr/bin/awk 'NF {print $1; exit}' "${DEFAULT_SHA256_FILE}")
  [[ -n "${expected_sha256}" &&
      "${actual_sha256}" == "${expected_sha256}" ]] ||
    fail "正式固件校验值不一致。为防止刷错文件，写入已经停止。"
fi

if [[ "${write_mode}" == "app" ]]; then
  (( firmware_size >= APP_MIN_SIZE && firmware_size <= APP_MAX_SIZE )) ||
    fail "应用固件大小应在64KB到3MB之间；所选文件为 ${firmware_size} 字节。"
  app_magic=$(/usr/bin/xxd -p -l 1 "${firmware_bin}" 2>/dev/null || print "")
  [[ "${app_magic:l}" == "e9" ]] ||
    fail "所选应用文件没有ESP32镜像头（首字节不是 0xE9）。"
  write_address="0x10000"
  mode_description="应用固件（保留存档和Wi-Fi设置）"
else
  (( firmware_size == FULL_FLASH_SIZE )) ||
    fail "完整镜像必须正好为4MB（4194304字节）；所选文件为 ${firmware_size} 字节。"
  bootloader_magic=$(/usr/bin/xxd -p -s 4096 -l 1 "${firmware_bin}" 2>/dev/null || print "")
  partition_magic=$(/usr/bin/xxd -p -s 32768 -l 2 "${firmware_bin}" 2>/dev/null || print "")
  application_magic=$(/usr/bin/xxd -p -s 65536 -l 1 "${firmware_bin}" 2>/dev/null || print "")
  [[ "${bootloader_magic:l}" == "e9" &&
      "${partition_magic:l}" == "aa50" &&
      "${application_magic:l}" == "e9" ]] ||
    fail "所选4MB文件不包含有效的ESP32引导程序、分区表和应用镜像。"
  write_address="0x0"
  mode_description="完整镜像（覆盖整机、存档和Wi-Fi设置）"
fi

typeset -a detected_ports
detected_ports=(
  /dev/cu.usbmodem*(N)
  /dev/cu.SLAB_USBtoUART*(N)
  /dev/cu.wchusbserial*(N)
)

(( ${#detected_ports[@]} > 0 )) ||
  fail "没有找到USB串口。请连接小喵后重试。"
(( ${#detected_ports[@]} == 1 )) ||
  fail "检测到多个USB串口，请只保留一台小喵连接后重试：\n${(j:\n:)detected_ports}"

readonly DEVICE_PORT="${detected_ports[1]}"
print "写入工具：${esptool_version_output}"
print "设备端口：${DEVICE_PORT}"
print "所选固件：${firmware_bin}"
print "文件大小：${firmware_size} 字节"
print "写入类型：${mode_description}"
print "写入地址：${write_address}"
print "SHA-256 ：${actual_sha256}"
print

if [[ "${write_mode}" == "app" ]]; then
  "${ESPTOOL_CMD[@]}" "${CMD_IMAGE_INFO}" "${firmware_bin}" >/dev/null 2>&1 ||
    fail "esptool 无法识别所选应用BIN文件。"
fi

if [[ "${write_mode}" == "factory" ]]; then
  final_confirmation=$(/usr/bin/osascript - "${firmware_bin}" <<'APPLESCRIPT'
on run argv
  try
    set selectedPath to item 1 of argv
    set answer to display dialog "最后确认：即将从 0x0 写入完整4MB镜像。" & return & return & selectedPath & return & return & "当前游戏进度和Wi-Fi设置会被覆盖，但写入前会先生成完整备份。" with title "完整覆盖整机" buttons {"取消", "确认写入4MB镜像"} default button "取消" cancel button "取消" with icon stop
    return button returned of answer
  on error number -128
    return "取消"
  end try
end run
APPLESCRIPT
)
  if [[ "${final_confirmation}" != "确认写入4MB镜像" ]]; then
    print "用户取消了完整镜像写入。"
    exit 0
  fi
fi

/bin/mkdir -p "${BACKUP_DIR}" ||
  fail "无法创建备份目录：${BACKUP_DIR}"
/bin/chmod 700 "${BACKUP_DIR}" ||
  fail "无法保护备份目录权限：${BACKUP_DIR}"

timestamp=$(/bin/date "+%Y-%m-%d-%H-%M-%S")
readonly BACKUP_BIN="${BACKUP_DIR}/xiaomiao-before-desktop-flash-${timestamp}.bin"
readonly LOG_FILE="${BACKUP_DIR}/flash-${timestamp}.log"

exec > >(/usr/bin/tee -a "${LOG_FILE}") 2>&1

print "步骤 1/3：完整备份设备Flash..."
"${ESPTOOL_CMD[@]}" \
  --chip esp32 \
  --port "${DEVICE_PORT}" \
  --baud "${BAUD_RATE}" \
  "${CMD_READ_FLASH}" 0x0 0x400000 "${BACKUP_BIN}" ||
  fail "备份失败，尚未写入固件。"

backup_size=$(/usr/bin/stat -f "%z" "${BACKUP_BIN}" 2>/dev/null || print 0)
[[ "${backup_size}" == "${FULL_FLASH_SIZE}" ]] ||
  fail "备份文件大小异常，尚未写入固件。"

print
print "步骤 2/3：写入${mode_description}..."
"${ESPTOOL_CMD[@]}" \
  --chip esp32 \
  --port "${DEVICE_PORT}" \
  --baud "${BAUD_RATE}" \
  "${CMD_WRITE_FLASH}" "${write_address}" "${firmware_bin}" ||
  fail "固件写入失败。原机完整备份位于：${BACKUP_BIN}"

print
print "步骤 3/3：校验Flash内容..."
"${ESPTOOL_CMD[@]}" \
  --chip esp32 \
  --port "${DEVICE_PORT}" \
  --baud "${BAUD_RATE}" \
  "${CMD_VERIFY_FLASH}" "${write_address}" "${firmware_bin}" ||
  fail "写入后的校验失败。请不要继续使用设备，保留终端记录。"

print
print "========================================"
print "写入和校验均已成功。"
print "完整备份：${BACKUP_BIN}"
print "操作日志：${LOG_FILE}"
print "========================================"

if [[ "${write_mode}" == "app" ]]; then
  result_note="存档与Wi-Fi设置已保留。"
else
  result_note="完整镜像已写入；原进度可从自动备份恢复。"
fi
show_dialog "固件写入和校验均已成功。\n\n${result_note}\n完整备份已经保存到：\n${BACKUP_BIN}" "note"
