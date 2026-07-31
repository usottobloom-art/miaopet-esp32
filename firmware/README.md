# Firmware

这里放的是 MiaoPet ESP32 固件本体。目标硬件为 ESP32-D0WD、4 MB Flash、
ST7735 160×128 横屏和六个实体按键。项目介绍见仓库根目录
[`README.md`](../README.md)，刷机步骤见 [`docs/flashing.md`](../docs/flashing.md)。

## 构建配置

`platformio.ini` 固定以下核心版本：

- Espressif32 platform 6.5.0
- Arduino-ESP32 2.0.14
- TFT_eSPI 2.5.31
- WiFiManager 2.0.17

从仓库根目录构建：

```sh
.venv/bin/pio run -d firmware -e xiaomiao
```

串口由调用者显式指定，不写死在配置里：

```sh
.venv/bin/pio run -d firmware -e xiaomiao \
  -t upload --upload-port /dev/cu.usbmodemXXXX
```

需要可复现的发布元数据时设置：

```sh
SOURCE_DATE_EPOCH=1767225600 XIAOMIAO_BUILD_TZ_MINUTES=480 \
  .venv/bin/pio run -d firmware -e xiaomiao
```

## 主要模块

- `src/features/`：照料、战斗、进化和离线时间规则。
- `src/storage/`：V4 双槽、CRC、回读验证和旧档迁移。
- `src/Time/`：手动时间、可信 UTC、Wi-Fi/NTP。
- `src/ui/`、`src/VPetLCD/`：中文小屏 UI 与动画。
- `src/content/`：内容目录和成长配置。
- `test/native/`：可在电脑上编译的纯规则测试。

## 公开仓库里有什么

这里包含 42 个原创形态、36 条原创成长或融合路线，以及原创或许可明确的
点阵内容。真实设备备份、商业固件转录和没有再分发许可的素材不会进入公开
历史。详见
[`../NOTICE.md`](../NOTICE.md) 与
[`../docs/public-release-checklist.md`](../docs/public-release-checklist.md)。
