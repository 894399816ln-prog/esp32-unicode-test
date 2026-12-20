# ESP32-S3 Unicode HID (`Usage Page 0x10`) 最小验证固件工程

本工程用于验证 Windows 电脑能否在绕过输入法的情况下，通过 USB HID `Unicode Usage Page (0x10)` 直接接收 UTF-16LE 中文（`"你好"`，`U+4F60` + `U+597D`）。

---

## 零本地环境获取 `.bin` 固件与网页一键刷机（推荐）

如果你电脑上没有安装 ESP-IDF，按以下 3 步即可在约 2 分钟内拿到合并好的单文件 `.bin` 并通过浏览器直接刷入：

1. **上传至 GitHub 自动云端编译**
   - 在 GitHub 新建一个仓库（公开或私有均可），将本压缩包解压后的所有文件（注意包含隐藏目录 `.github/workflows/build_firmware.yml`）上传/推送上去。
   - 打开仓库顶部的 **Actions** 标签页，等待 `Build ESP32-S3 Unicode HID Firmware` 任务变绿（约 1~2 分钟）。
   - 点进该任务底部的 **Artifacts**，下载 `esp32s3-unicode-hid-firmware`，解压即可得到合并好的完整固件：**`esp32s3_unicode_hid_merged_0x0.bin`**。

2. **或者使用本地 Docker 一键编译**
   - 如果本地装有 Docker Desktop，直接双击运行 `build_with_docker.bat`（Windows）或执行 `bash build_with_docker.sh`（macOS/Linux），当前目录下会自动生成 `esp32s3_unicode_hid_merged_0x0.bin`。

3. **免安装工具，浏览器直接刷入固件**
   - 将 ESP32-S3 进入下载模式（按住 `BOOT` 键的同时插上 USB，或按住 `BOOT` 点按一下 `RST`）。
   - 用 Chrome 或 Edge 打开乐鑫官方网页烧录工具：`https://espressif.github.io/esptool-js/`
   - 点击 **Connect** 连接串口后：
     - **Flash Address** 填写：`0x0`
     - **File** 选择：`esp32s3_unicode_hid_merged_0x0.bin`
   - 点击 **Program** 烧录，完成后重新插拔 ESP32-S3 的 **原生 USB 口（GPIO19/GPIO20）** 即可测试。

---

## 测试方法

1. 将刷好固件的 ESP32-S3（原生 USB OTG 接口）插入 Windows 电脑，立即把鼠标焦点点进 **记事本（Notepad）**。
2. USB 挂载成功 3 秒后，固件会自动通过 HID `Usage Page 0x10` 发送 `"你好"`。
3. 之后每按一次板载 **`BOOT` 键（GPIO0）**，都会重新发送一次 `"你好"`，方便重复测试或配合 Wireshark (USBPcap) 抓包观察。
