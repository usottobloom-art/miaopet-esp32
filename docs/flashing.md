# 刷机说明

如果你只想让小喵跑起来，不想先读完一份嵌入式论文，这一页就够了。

## 下载哪个文件

| 文件 | 适合谁 | 写入地址 |
|---|---|---:|
| `MiaoPet-ESP32-v0.1.0-factory.bin` | 第一次安装 MiaoPet | `0x0` |
| `MiaoPet-ESP32-v0.1.0-app.bin` | 已经使用相同分区表，只更新程序 | `0x10000` |
| `MiaoPet-ESP32-v0.1.0-macOS-arm64.zip` | Apple 芯片 Mac 用户，内含刷机工具和两种固件 | — |

第一次安装建议使用 `factory.bin`。它是完整 4 MB 镜像，会覆盖原来的
固件、存档和 Wi-Fi 设置。先备份不是胆小，是给未来的自己留条路。

`app.bin` 只适合已经安装过相同分区版本的设备。它通常会保留 NVS
里的游戏进度和 Wi-Fi 设置，但不能替代第一次安装所需的分区表和引导程序。

## macOS 图形工具

1. 下载并解压 `MiaoPet-ESP32-v0.1.0-macOS-arm64.zip`。
2. 连接设备，只保留这一台 ESP32 串口设备。
3. 打开“`MiaoPet固件写入器.app`”。
4. 第一次安装时选择 `firmware` 文件夹里的 `factory.bin`，再选择
   “完整镜像 0x0”。
5. 工具会先备份完整 Flash，然后写入并校验。

这个应用没有 Apple 开发者签名。如果 macOS 拦住它，可以在访达中右键应用，
选择“打开”；仍然被拦截时，在终端执行：

```sh
xattr -dr com.apple.quarantine "/你解压的位置/MiaoPet固件写入器.app"
```

刷机工具目前按“实验性”发布，只在 Apple 芯片 Mac 和项目使用的这款
小喵编程机上验证过。它会备份，但这不等于刷错型号也一定能救回来。

## 使用 esptool

完整镜像：

```sh
esptool --chip esp32 --port /dev/cu.usbmodemXXXX \
  write-flash 0x0 MiaoPet-ESP32-v0.1.0-factory.bin
```

应用镜像：

```sh
esptool --chip esp32 --port /dev/cu.usbmodemXXXX \
  write-flash 0x10000 MiaoPet-ESP32-v0.1.0-app.bin
```

esptool 4.x 使用下划线命令 `write_flash`，5.x 使用连字符命令
`write-flash`。端口名称以你的 Mac 实际显示为准。

## 校验下载文件

把 `SHA256SUMS.txt` 和下载文件放在同一目录：

```sh
shasum -a 256 -c SHA256SUMS.txt
```

看到 `OK` 再刷。电子宠物可以重养，原厂固件未必还能找到。
