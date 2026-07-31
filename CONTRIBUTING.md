# 参与开发

欢迎修 bug、补文档、增加测试，或者提交一只来源清楚、在 160×128 屏幕上
看得明白的新宠物。

提交前请注意：

- 硬件引脚和设备差异放在清楚标注的配置层，不要散落在游戏代码里。
- 发布构建固定依赖版本，不使用 `latest`。
- 修改游戏规则时，同时补充或更新桌面端测试。
- 不要提交真实设备的 Flash、NVS、coredump、日志或原厂固件。
- 新像素素材需要记录来源、作者、许可证和文件校验值。
- 公开分支不接收品牌角色、商业固件转录数据或无法确认再分发许可的素材。

## 本地检查

```sh
./scripts/run_native_tests.sh
SOURCE_DATE_EPOCH=1767225600 XIAOMIAO_BUILD_TZ_MINUTES=480 \
  .venv/bin/pio run -d firmware -e xiaomiao
git diff --check
```

## 提交说明

提交标题请简短说明做了什么，例如：

- `fix: prevent stamina underflow after battle`
- `ui: redraw feeding frame`
- `docs: clarify factory image flashing`

代码、生成素材和发布文件尽量分开提交，之后查问题会轻松很多。
