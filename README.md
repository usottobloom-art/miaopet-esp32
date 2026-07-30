# MiaoPet ESP32

![ESP32](https://img.shields.io/badge/ESP32-PlatformIO-E7352C)
![Tests](https://img.shields.io/badge/native%20tests-18%2F18-2E7D32)
![License](https://img.shields.io/badge/code-MIT-blue)

把搭载 ESP32 和 160×128 ST7735 屏幕的“小喵编程机”改造成中文像素电子宠物：可照料、训练、战斗、进化、休息，并在断电后可靠恢复进度。

**[查看交互式项目展示 →](https://usottobloom-art.github.io/miaopet-esp32/)**

这是作品集使用的 clean-room public edition：角色名称、成长路线和点阵轮廓均为独立设计，演示素材采用原创或明确 CC0 内容。设备研究档案、真实 Flash/NVS 备份、商业固件转录表和无再分发权素材不在公开历史中。

## 30 秒了解项目

| 能力 | 实现 |
|---|---|
| 游戏循环 | 42 个原创形态、6 个家族、36 条成长/融合路线 |
| 可靠存档 | NVS 双槽轮换、版本、递增序号、长度与 CRC32、写后回读 |
| 时间系统 | 手动时间、Wi-Fi/NTP 校时、最多 24 小时受控离线成长 |
| 小屏 UI | 中文点阵、双帧待机、全屏移动、进食、清洁、训练与战斗动画 |
| 工程验证 | 18 项原生测试；ESP32 固件从干净环境构建成功 |
| 资源占用 | RAM 47,552 B（14.5%）；Flash 972,517 B（30.9%） |

## 产品主循环

- 七项直接操作：状态、喂食、训练、战斗、清理、休息、设置。
- 六个实体按键；A 确认，B 返回，方向键导航。
- 饱腹、力量、心情、体力、清洁、经验、战绩和进化条件。
- 短时训练与战斗动画，不使用难以解释的进度条或时机小游戏。
- 第一次使用选择家族；最终形态通过另一家族的究极形态融合获得。

## 架构

```mermaid
flowchart TD
  A[Buttons / Time / Wi-Fi] --> B[Pure rules + public content]
  B --> C[Game state and events]
  C --> D[160×128 pixel UI]
  C --> E[NVS Save V4]
  C --> F[Audio feedback]
  E --> G[dual slots + CRC32 + read-back]
```

模块说明见 [docs/architecture.md](docs/architecture.md)，已验证硬件与引脚见 [docs/hardware.md](docs/hardware.md)。

## 构建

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
docs/           GitHub Pages 作品集、架构与硬件说明
.github/        自动构建与测试
```

## 来源与许可

项目从 Berat Özdemir 的 [DigimonVPet](https://github.com/Berational91/DigimonVPet) MIT 原型演进而来；本公开版不包含其品牌角色素材。代码许可见 [LICENSE](LICENSE)，字体、CC0 素材和第三方依赖边界见 [NOTICE.md](NOTICE.md)。项目与任何娱乐或硬件品牌均无隶属或背书关系。
