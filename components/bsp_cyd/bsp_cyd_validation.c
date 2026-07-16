#include "bsp_cyd_validation.h"

#include "bsp_cyd_internal.h"
#include "esp_log.h"

static const char *TAG = BSP_CYD_LOG_TAG;

esp_err_t bsp_cyd_validate_display_colors(const bsp_cyd_display_config_t *config,
                                          uint32_t dwell_time_ms) {
    if (config == NULL || dwell_time_ms == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Starting display color validation");

    esp_err_t err = bsp_cyd_backlight_init();
    if (err != ESP_OK) {
        return err;
    }

    err = bsp_cyd_display_init(config);
    if (err != ESP_OK) {
        return err;
    }

    err = bsp_cyd_set_brightness(BSP_CYD_DISPLAY_VALIDATION_BRIGHTNESS_PERCENT);
    if (err != ESP_OK) {
        bsp_cyd_display_deinit();
        return err;
    }

    err = bsp_cyd_display_run_color_validation(config, dwell_time_ms);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Display color validation failed: %s", esp_err_to_name(err));
        bsp_cyd_display_deinit();
        return err;
    }

    ESP_LOGI(TAG, "Display color validation transfers completed");
    return ESP_OK;
}
