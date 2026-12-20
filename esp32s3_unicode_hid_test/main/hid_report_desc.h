#pragma once

#include <stdint.h>

/**
 * 8 字节输入报告结构体：
 * [Byte 0]    修饰键位图 (Left/Right Ctrl, Shift, Alt, GUI) - 1B
 * [Byte 1]    保留填充 - 1B
 * [Byte 2..3] UTF-16LE 编码单元 (Usage Page 0x10 Unicode) - 2B
 * [Byte 4..7] 保留填充 - 4B
 */
typedef struct __attribute__((packed)) {
    uint8_t modifier;       // 1B: 修饰键
    uint8_t reserved0;      // 1B: 填充
    uint8_t utf16le[2];     // 2B: UTF-16LE 字符 (utf16le[0]=低字节, utf16le[1]=高字节)
    uint8_t reserved1[4];   // 4B: 填充
} hid_unicode_report_t;

_Static_assert(sizeof(hid_unicode_report_t) == 8, "HID Unicode input report must be 8 bytes");

/**
 * USB HID 报告描述符（无 Report ID，单输入报告固定 8 字节）
 */
static const uint8_t hid_unicode_report_desc[] = {
    0x05, 0x01,                         // Usage Page (Generic Desktop - 0x01)
    0x09, 0x06,                         // Usage (Keyboard - 0x06) -> 让 Windows 识别为 HID 键盘
    0xA1, 0x01,                         // Collection (Application)

    // ---- 1. 修饰键 (1 Byte = 8 bits) ----
    0x05, 0x07,                         //   Usage Page (Keyboard/Keypad - 0x07)
    0x19, 0xE0,                         //   Usage Minimum (Left Control - 0xE0)
    0x29, 0xE7,                         //   Usage Maximum (Right GUI - 0xE7)
    0x15, 0x00,                         //   Logical Minimum (0)
    0x25, 0x01,                         //   Logical Maximum (1)
    0x75, 0x01,                         //   Report Size (1 bit)
    0x95, 0x08,                         //   Report Count (8)
    0x81, 0x02,                         //   Input (Data, Variable, Absolute)

    // ---- 2. 填充字节 (1 Byte = 8 bits) ----
    0x75, 0x08,                         //   Report Size (8 bits)
    0x95, 0x01,                         //   Report Count (1)
    0x81, 0x01,                         //   Input (Constant, Array, Absolute)

    // ---- 3. UTF-16LE 字符字段 (2 Bytes = 16 bits, Unicode Page 0x10) ----
    0x05, 0x10,                         //   Usage Page (Unicode - 0x10)
    0x1A, 0x00, 0x00,                   //   Usage Minimum (0x0000)
    0x2A, 0xFF, 0xFF,                   //   Usage Maximum (0xFFFF)
    0x15, 0x00,                         //   Logical Minimum (0)
    0x27, 0xFF, 0xFF, 0x00, 0x00,       //   Logical Maximum (65535, 用 32-bit 正整数避免被解析为 -1)
    0x75, 0x10,                         //   Report Size (16 bits)
    0x95, 0x01,                         //   Report Count (1)
    0x81, 0x00,                         //   Input (Data, Array, Absolute)

    // ---- 4. 尾部填充 (4 Bytes = 32 bits) ----
    0x75, 0x08,                         //   Report Size (8 bits)
    0x95, 0x04,                         //   Report Count (4)
    0x81, 0x01,                         //   Input (Constant, Array, Absolute)

    // ---- 5. 标准键盘状态灯输出报告 (1 Byte Output, 提高 Windows 键盘驱动兼容性) ----
    0x05, 0x08,                         //   Usage Page (LEDs - 0x08)
    0x19, 0x01,                         //   Usage Minimum (Num Lock - 0x01)
    0x29, 0x05,                         //   Usage Maximum (Kana - 0x05)
    0x15, 0x00,                         //   Logical Minimum (0)
    0x25, 0x01,                         //   Logical Maximum (1)
    0x75, 0x01,                         //   Report Size (1 bit)
    0x95, 0x05,                         //   Report Count (5)
    0x91, 0x02,                         //   Output (Data, Variable, Absolute)
    0x75, 0x03,                         //   Report Size (3 bits)
    0x95, 0x01,                         //   Report Count (1)
    0x91, 0x01,                         //   Output (Constant, Array, Absolute)

    0xC0                                // End Collection
};
