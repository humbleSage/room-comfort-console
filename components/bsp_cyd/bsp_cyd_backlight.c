#include "bsp_cyd.h"
#include "board_pins.h"
#include "bsp_cyd_internal.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = BSP_CYD_LOG_TAG;
static bool s_backlight_initialized;

esp_err_t bsp_cyd_backlight_init(void) {
    if (s_backlight_initialized) {
        return ESP_OK;
    }

    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << CYD_PIN_LCD_BACKLIGHT,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&config);
    if (err != ESP_OK) {
        return err;
    }

    err = gpio_set_level(CYD_PIN_LCD_BACKLIGHT, 0);
    if (err != ESP_OK) {
        return err;
    }

    s_backlight_initialized = true;
    return ESP_OK;
}

esp_err_t bsp_cyd_set_brightness(uint8_t percent) {
    if (!s_backlight_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (percent > 100) {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Brightness: %d%%", percent);

    /* PWM is intentionally deferred; any non-zero value enables the backlight. */
    return gpio_set_level(CYD_PIN_LCD_BACKLIGHT, percent > 0);
}
