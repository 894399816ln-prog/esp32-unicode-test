#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_err.h"

#include "tinyusb.h"
#include "class/hid/hid_device.h"
#include "hid_report_desc.h"

static const char *TAG = "unicode_hid";

#define BOOT_BUTTON_GPIO        GPIO_NUM_0
#define CHAR_PRESS_HOLD_MS      15   // 按下保持时间 (ms)
#define CHAR_INTER_DELAY_MS     25   // 释放后字符间隔 (ms)，单字符总周期 ~40ms (位于 10-50ms 区间)
#define INITIAL_SEND_DELAY_MS   3000 // USB 挂载后延时发送，确保主机驱动就绪

/* -------------------- USB 描述符配置 -------------------- */

static const tusb_desc_device_t hid_device_descriptor = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = 0x303A, // Espressif VID
    .idProduct          = 0x4010, // Unicode HID Verification PID
    .bcdDevice          = 0x0100,
    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,
    .bNumConfigurations = 0x01
};

static const char *hid_string_descriptor[5] = {
    (const char[]){0x09, 0x04},   // 0: English (0x0409)
    "BlueKeyboardLab",            // 1: Manufacturer
    "ESP32-S3 Unicode HID",       // 2: Product
    "2026122001",                 // 3: Serial Number
    "Unicode HID Keyboard",       // 4: HID Interface
};

#define TUSB_DESC_TOTAL_LEN (TUD_CONFIG_DESC_LEN + CFG_TUD_HID * TUD_HID_DESC_LEN)

static const uint8_t hid_configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, TUSB_DESC_TOTAL_LEN, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
    TUD_HID_DESCRIPTOR(0, 4, false, sizeof(hid_unicode_report_desc), 0x81, 16, 10),
};

/* -------------------- TinyUSB HID 必需回调 -------------------- */

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    (void)instance;
    return hid_unicode_report_desc;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                               hid_report_type_t report_type,
                               uint8_t *buffer, uint16_t reqlen)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const *buffer, uint16_t bufsize)
{
    (void)instance;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)bufsize;
}

/* -------------------- UTF-8 -> UTF-16LE 转换 -------------------- */

size_t utf8_to_utf16le(const char *utf8_str, uint8_t *out_utf16le, size_t max_units)
{
    if (utf8_str == NULL || out_utf16le == NULL || max_units == 0) {
        return 0;
    }

    const uint8_t *p = (const uint8_t *)utf8_str;
    size_t unit_count = 0;

    while (*p != '\0' && unit_count < max_units) {
        uint32_t codepoint = 0;
        uint8_t b0 = *p;

        if (b0 < 0x80) {
            codepoint = b0;
            p += 1;
        } else if ((b0 & 0xE0) == 0xC0) {
            if ((p[1] & 0xC0) != 0x80) {
                p += 1;
                continue;
            }
            codepoint = ((uint32_t)(b0 & 0x1F) << 6) |
                        ((uint32_t)(p[1] & 0x3F));
            p += 2;
            if (codepoint < 0x80) {
                continue;
            }
        } else if ((b0 & 0xF0) == 0xE0) {
            if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) {
                p += 1;
                continue;
            }
            codepoint = ((uint32_t)(b0 & 0x0F) << 12) |
                        ((uint32_t)(p[1] & 0x3F) << 6) |
                        ((uint32_t)(p[2] & 0x3F));
            p += 3;
            if (codepoint < 0x0800 || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
                continue;
            }
        } else if ((b0 & 0xF8) == 0xF0) {
            if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 || (p[3] & 0xC0) != 0x80) {
                p += 1;
                continue;
            }
            codepoint = ((uint32_t)(b0 & 0x07) << 18) |
                        ((uint32_t)(p[1] & 0x3F) << 12) |
                        ((uint32_t)(p[2] & 0x3F) << 6) |
                        ((uint32_t)(p[3] & 0x3F));
            p += 4;
            if (codepoint < 0x10000 || codepoint > 0x10FFFF) {
                continue;
            }
            if (unit_count + 2 > max_units) {
                break;
            }
            codepoint -= 0x10000;
            uint16_t high_surrogate = (uint16_t)(0xD800 + (codepoint >> 10));
            uint16_t low_surrogate  = (uint16_t)(0xDC00 + (codepoint & 0x3FF));

            out_utf16le[unit_count * 2]     = (uint8_t)(high_surrogate & 0xFF);
            out_utf16le[unit_count * 2 + 1] = (uint8_t)((high_surrogate >> 8) & 0xFF);
            unit_count++;

            out_utf16le[unit_count * 2]     = (uint8_t)(low_surrogate & 0xFF);
            out_utf16le[unit_count * 2 + 1] = (uint8_t)((low_surrogate >> 8) & 0xFF);
            unit_count++;
            continue;
        } else {
            p += 1;
            continue;
        }

        out_utf16le[unit_count * 2]     = (uint8_t)(codepoint & 0xFF);
        out_utf16le[unit_count * 2 + 1] = (uint8_t)((codepoint >> 8) & 0xFF);
        unit_count++;
    }

    return unit_count;
}

/* -------------------- Unicode HID 发送逻辑 -------------------- */

static bool wait_hid_ready(uint32_t timeout_ms)
{
    uint32_t elapsed = 0;
    while (!tud_hid_ready()) {
        if (!tud_mounted() || elapsed >= timeout_ms) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
        elapsed++;
    }
    return true;
}

static bool send_single_utf16le_unit(uint8_t lo_byte, uint8_t hi_byte)
{
    hid_unicode_report_t report;
    memset(&report, 0, sizeof(report));

    report.utf16le[0] = lo_byte;
    report.utf16le[1] = hi_byte;

    if (!wait_hid_ready(200)) {
        return false;
    }
    tud_hid_report(0, &report, sizeof(report));
    vTaskDelay(pdMS_TO_TICKS(CHAR_PRESS_HOLD_MS));

    memset(&report, 0, sizeof(report));
    if (!wait_hid_ready(200)) {
        return false;
    }
    tud_hid_report(0, &report, sizeof(report));
    vTaskDelay(pdMS_TO_TICKS(CHAR_INTER_DELAY_MS));

    return true;
}

esp_err_t send_unicode_string(const char *utf8_str)
{
    if (!tud_mounted()) {
        ESP_LOGW(TAG, "USB HID 未挂载，放弃发送");
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t utf16le_buf[256];
    size_t units = utf8_to_utf16le(utf8_str, utf16le_buf, sizeof(utf16le_buf) / 2);
    if (units == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "准备发送字符串 \"%s\"，共 %u 个 UTF-16LE 单元", utf8_str, (unsigned)units);

    for (size_t i = 0; i < units; i++) {
        uint8_t lo = utf16le_buf[i * 2];
        uint8_t hi = utf16le_buf[i * 2 + 1];
        uint16_t code_unit = (uint16_t)lo | ((uint16_t)hi << 8);

        ESP_LOGI(TAG, "  [%u/%u] 发送 U+%04X (UTF-16LE: %02X %02X)",
                 (unsigned)(i + 1), (unsigned)units, code_unit, lo, hi);

        if (!send_single_utf16le_unit(lo, hi)) {
            ESP_LOGE(TAG, "发送中断：HID 端点未就绪");
            return ESP_FAIL;
        }
    }

    ESP_LOGI(TAG, "字符串发送完成");
    return ESP_OK;
}

/* -------------------- 主函数入口 -------------------- */

static void init_boot_button(void)
{
    const gpio_config_t btn_cfg = {
        .pin_bit_mask = (1ULL << BOOT_BUTTON_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&btn_cfg);
}

void app_main(void)
{
    init_boot_button();

    ESP_LOGI(TAG, "初始化 TinyUSB HID 设备...");
    const tinyusb_config_t tusb_cfg = {
        .device_descriptor        = &hid_device_descriptor,
        .string_descriptor        = hid_string_descriptor,
        .string_descriptor_count  = sizeof(hid_string_descriptor) / sizeof(hid_string_descriptor[0]),
        .external_phy             = false,
#if (TUD_OPT_HIGH_SPEED)
        .fs_configuration_descriptor = hid_configuration_descriptor,
        .hs_configuration_descriptor = hid_configuration_descriptor,
        .qualifier_descriptor        = NULL,
#else
        .configuration_descriptor    = hid_configuration_descriptor,
#endif
    };
    ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));
    ESP_LOGI(TAG, "TinyUSB 初始化完成，等待电脑枚举挂载...");

    while (!tud_mounted()) {
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    ESP_LOGI(TAG, "USB 已挂载！将在 %d ms 后自动发送 \"你好\"，请确保电脑记事本处于焦点...", INITIAL_SEND_DELAY_MS);
    vTaskDelay(pdMS_TO_TICKS(INITIAL_SEND_DELAY_MS));

    // 上电自动发送“你好” (U+4F60 U+597D)
    static const char *TEST_STR = "\xE4\xBD\xA0\xE5\xA5\xBD";
    send_unicode_string(TEST_STR);

    // 主循环：按下板载 BOOT 键 (GPIO0) 可随时重发
    while (1) {
        if (gpio_get_level(BOOT_BUTTON_GPIO) == 0) {
            vTaskDelay(pdMS_TO_TICKS(30));
            if (gpio_get_level(BOOT_BUTTON_GPIO) == 0) {
                send_unicode_string(TEST_STR);
                while (gpio_get_level(BOOT_BUTTON_GPIO) == 0) {
                    vTaskDelay(pdMS_TO_TICKS(20));
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
