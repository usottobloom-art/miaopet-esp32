# MiaoPet macOS flasher prototype

这是一个 AppleScript + zsh 的轻量 macOS 刷机工作流。双击 `.app` 后可以从
访达选择 `.bin`，工具会检测串口、备份完整 4 MB Flash、写入并校验。

## 安全行为

- 应用镜像写入 `0x10000`，只适用于已经采用相同分区表的设备。
- 4 MB 工厂镜像写入 `0x0`，会覆盖存档和 Wi-Fi 设置，并要求二次确认。
- 备份目录默认位于
  `~/Library/Application Support/MiaoPet Flasher/backups`。
- 进程使用 `umask 077`，备份目录强制为 owner-only。
- 支持 esptool 4.x 的下划线命令和 5.x 的连字符命令。
- 不再写死本机用户名、项目目录、串口或固件路径。

## 从源码构建 `.app`

先安装仓库根 `requirements.txt`，然后运行：

```sh
./build_app.sh --output "$HOME/Desktop/MiaoPet固件写入器.app"
```

构建脚本默认使用仓库虚拟环境里的 Python/esptool。若要制作完全独立的应用，
可以传入 Espressif 官方独立版可执行文件：

```sh
./build_app.sh \
  --esptool /path/to/esptool \
  --output "$HOME/Desktop/MiaoPet固件写入器.app"
```

如果经过发布审查，可附带一份默认应用固件：

```sh
./build_app.sh \
  --esptool /path/to/esptool \
  --firmware /path/to/approved-app.bin \
  --output "$HOME/Desktop/MiaoPet固件写入器.app"
```

固件会随 SHA-256 文件一起复制。Git 仓库本身不保存 BIN。

## 无硬件自检

```sh
./flash.command --self-test
```

自检只验证 esptool 与备份路径配置，不读取或写入设备。
