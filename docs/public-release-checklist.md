# Public release gate

This repository starts from a clean public history. Before every release:

- Run all 18 native tests and the ESP32 PlatformIO build.
- Run secret, absolute-path and large-file scans over the staged tree.
- Keep real Flash, NVS, coredumps, Wi-Fi data and factory readbacks out of Git.
- Build release images from blank persistence partitions.
- Verify every third-party asset has source, author and license metadata.
- Publish application images with SHA-256 checksums; never publish device dumps.
- Confirm the hardware matrix: screen, buttons, audio, save recovery, time,
  Wi-Fi setup, cold boot and power loss.
