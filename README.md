# MiaoPet ESP32

![ESP32](https://img.shields.io/badge/ESP32-PlatformIO-E7352C)
![Tests](https://img.shields.io/badge/native%20tests-18%2F18-2E7D32)
![License](https://img.shields.io/badge/code-MIT-blue)

把一台“小喵编程机”改成电子宠物机。

它能吃饭、训练、打架、睡觉和进化，也会在关机以后记住进度——毕竟养了
半天，重启后变成陌生人就太伤感情了。

目前只在项目使用的 ESP32-D0WD“小喵编程机”和 160×128 ST7735 屏幕上
实际测试过。相同芯片不代表一定兼容，刷其他设备前请先核对引脚和 Flash
布局。

**[看实际界面和运行方式 →](https://usottobloom-art.github.io/miaopet-esp32/)**
　·　**[下载可刷固件 →](https://github.com/usottobloom-art/miaopet-esp32/releases/latest)**

## 只想刷机？

很正常，不是每个人都想先读架构图。

到 [Releases](https://github.com/usottobloom-art/miaopet-esp32/releases/latest)
下载已经编译好的文件：

| 文件 | 用途 |
|---|---|
| `MiaoPet-ESP32-v0.1.0-macOS-arm64.zip` | Apple 芯片 Mac 的完整刷机包，第一次安装最省事 |
| `MiaoPet-ESP32-v0.1.0-factory.bin` | 完整 4 MB 镜像，写入 `0x0`；会清空原固件和存档 |
| `MiaoPet-ESP32-v0.1.0-app.bin` | 只更新应用，写入 `0x10000`；仅适合同分区版本 |
| `SHA256SUMS.txt` | 检查文件有没有下载坏 |

完整步骤见 [刷机说明](docs/flashing.md)。先备份，再动手。电子宠物可以重养，
原厂固件未必还能找到。

## 现在能做什么

| 功能 | 当前实现 |
|---|---|
| 养成 | 42 个原创形态、6 个家族、36 条成长与融合路线 |
| 操作 | 状态、喂食、训练、战斗、清理、休息和设置 |
| 存档 | 两份记录轮换保存，带序号、长度检查、CRC32 和写后回读 |
| 时间 | 手动设置，或连接 Wi-Fi 后通过 NTP 校时 |
| 离线变化 | 重新取得可信时间后，最多补算 24 小时 |
| 画面 | 中文点阵菜单、全屏移动、进食、清理、训练和战斗动画 |
| 测试 | 18 项桌面规则测试，并通过 ESP32 固件编译 |

## 玩起来是什么样

方向键选功能，A 确认，B 返回。第一次启动先选择一个宠物家族，之后通过
喂食、训练、战斗和照料改变状态及成长路线。

训练和战斗会直接播放短动画并结算结果，没有需要盯着进度条按键的小游戏。
存档写入 NVS；再次开机时会优先读取最新且校验正常的一份。

## 代码大概怎么分

```mermaid
flowchart TD
  A[按键 / 时间 / Wi-Fi] --> B[游戏规则与内容]
  B --> C[状态和事件]
  C --> D[160×128 像素界面]
  C --> E[NVS 双槽存档]
  C --> F[蜂鸣器反馈]
  E --> G[CRC32 + 写后回读]
```

不依赖硬件的规则可以直接在电脑上测试。详细拆分见
[固件结构](docs/architecture.md)，引脚和已知硬件范围见
[硬件记录](docs/hardware.md)。

## 自己编译

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/pio run -d firmware -e xiaomiao
```

串口不会写死在工程里。刷写时显式选择设备端口：

```sh
.venv/bin/pio run -d firmware -e xiaomiao \
  -t upload --upload-port /dev/cu.usbmodemXXXX
```

## 测试

```sh
./scripts/run_native_tests.sh
```

脚本会重新编译并运行 18 项规则、时间、存档、进化、战斗、内容目录和像素朝向测试，不复用旧二进制。

## 目录

```text
firmware/       ESP32 固件、原创内容、规则、UI、存档与测试
scripts/        可复现原生测试入口
docs/           展示页、刷机说明、架构与硬件记录
tools/          macOS 刷机工具源码
```

## 素材和许可

项目最初参考了 Berat Özdemir 的
[DigimonVPet](https://github.com/Berational91/DigimonVPet) MIT 项目，之后重新
整理了游戏规则、存档、时间、界面和公开角色内容。

公开仓库里的名称、成长路线和一位像素轮廓由本项目重新制作；网页演示使用
原创或 CC0 素材。字体、依赖和素材来源记录在 [NOTICE.md](NOTICE.md)。

真实设备备份、原厂固件和没有再分发许可的素材不会放进公开仓库。本项目也
不是任何硬件或娱乐品牌的官方产品。
