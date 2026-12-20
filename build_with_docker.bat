@echo off
chcp 65001 >nul
echo 正在通过官方 Docker 镜像 (espressif/idf:v5.3.2) 编译固件并合并为单文件 .bin...
docker run --rm -v "%cd%":/project -w /project espressif/idf:v5.3.2 bash -c "idf.py set-target esp32s3 && idf.py build && cd build && esptool.py --chip esp32s3 merge_bin -o ../esp32s3_unicode_hid_merged_0x0.bin @flash_args"
if %ERRORLEVEL% EQU 0 (
    echo.
    echo [成功] 已生成单文件完整固件: esp32s3_unicode_hid_merged_0x0.bin
    echo 请使用浏览器打开 https://espressif.github.io/esptool-js/ ，烧录地址填 0x0 即可一键刷入！
) else (
    echo.
    echo [失败] 请确认已安装并启动 Docker Desktop。
)
pause
