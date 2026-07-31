# 第三方代码与素材说明

这里记录公开仓库中使用到的外部代码、字体和美术素材。MIT 许可证只覆盖
本项目有权授权的代码，不会自动替第三方品牌或素材授权。

## 代码

- The original ESP32 V-Pet prototype is Copyright (c) 2021 Berat Özdemir and
  distributed under the MIT License.
- TFT_eSPI is maintained by Bodmer; the build pins version 2.5.31.
- WiFiManager is maintained by tzapu; the build pins version 2.0.17.

每个依赖继续遵循自己的许可证。PlatformIO 会在编译时下载它们，本仓库没有
复制这些依赖的源码。

## 字体

`firmware/third_party/ark_pixel_font/` 下的 Ark Pixel Font 使用目录中附带
的 SIL Open Font License。

## 公开美术内容

公开版的宠物名称、成长路线和程序生成的一位轮廓由本项目重新制作。用于
研究和网页展示的 CC0 素材，其来源、作者、许可和校验值记录在：

- `firmware/assets/cc0_source_v6/SOURCES.md`
- `firmware/assets/ui_v8/SOURCES.md`

下载归档和保存的来源网页不进入 Git 历史。

## 没有放进公开仓库的内容

- 真实设备的 Flash 或 NVS 备份；
- 原厂及商业固件；
- 商业固件转录数据；
- 第三方品牌角色名称；
- 无法确认再分发许可的角色图像。

本项目不是相关硬件厂商或娱乐品牌的官方项目。
