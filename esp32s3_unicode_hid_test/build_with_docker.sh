#!/usr/bin/env bash
set -e
echo "正在通过官方 Docker 镜像 (espressif/idf:v5.3.2) 编译固件并合并为单文件 .bin..."
docker run --rm -v "${PWD}":/project -w /project espressif/idf:v5.3.2 bash -c "idf.py set-target esp32s3 && idf.py build && cd build && esptool.py --chip esp32s3 merge_bin -o ../esp32s3_unicode_hid_merged_0x0.bin @flash_args"
echo ""
echo "[成功] 已生成单文件完整固件: esp32s3_unicode_hid_merged_0x0.bin"
echo "可使用浏览器打开 https://espressif.github.io/esptool-js/ (地址填 0x0) 或运行: esptool.py --chip esp32s3 write_flash 0x0 esp32s3_unicode_hid_merged_0x0.bin"
