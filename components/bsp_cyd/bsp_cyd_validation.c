#include "bsp_cyd_validation.h"

#include "bsp_cyd_internal.h"
#include "esp_log.h"

static const char *TAG = BSP_CYD_LOG_TAG;

typedef struct {
    bool backlight;
    bool display;
    bool lvgl;
    bool touch;
} bsp_cyd_raw_validation_stages_t;

static bsp_cyd_raw_validation_stages_t s_raw_stages;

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

void bsp_cyd_raw_touch_validation_deinit(void) {
    if (s_raw_stages.lvgl) {
        bsp_cyd_lvgl_deinit();
        s_raw_stages.lvgl = false;
    }
    if (s_raw_stages.touch) {
        bsp_cyd_touch_deinit();
        s_raw_stages.touch = false;
    }
    if (s_raw_stages.display) {
        bsp_cyd_display_deinit();
        s_raw_stages.display = false;
    }
    if (s_raw_stages.backlight) {
        (void) bsp_cyd_set_brightness(0);
        s_raw_stages.backlight = false;
    }
}

esp_err_t bsp_cyd_raw_touch_validation_init(const bsp_cyd_display_config_t *config,
                                            uint8_t brightness_percent) {
    if (config == NULL || brightness_percent > 100) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_raw_stages.backlight || s_raw_stages.display ||
        s_raw_stages.lvgl || s_raw_stages.touch) {
        return ESP_ERR_INVALID_STATE;
    }
#if CONFIG_XPT2046_CONVERT_ADC_TO_COORDS
    ESP_LOGE(TAG, "Raw validation requires CONFIG_XPT2046_CONVERT_ADC_TO_COORDS=n");
    return ESP_ERR_NOT_SUPPORTED;
#else
    esp_err_t err = bsp_cyd_backlight_init();
    if (err != ESP_OK) {
        return err;
    }
    s_raw_stages.backlight = true;
    err = bsp_cyd_set_brightness(0);
    if (err == ESP_OK) {
        err = bsp_cyd_display_init(config);
    }
    if (err == ESP_OK) {
        s_raw_stages.display = true;
        err = bsp_cyd_lvgl_init(config);
    }
    if (err == ESP_OK) {
        s_raw_stages.lvgl = true;
        err = bsp_cyd_touch_init_mode(config, BSP_CYD_TOUCH_MODE_RAW_VALIDATION);
    }
    if (err == ESP_OK) {
        s_raw_stages.touch = true;
        err = bsp_cyd_set_brightness(brightness_percent);
    }
    if (err != ESP_OK) {
        bsp_cyd_raw_touch_validation_deinit();
    }
    return err;
#endif
}

esp_err_t bsp_cyd_raw_touch_validation_read(bsp_cyd_raw_touch_sample_t *sample) {
    if (!s_raw_stages.touch) {
        return ESP_ERR_INVALID_STATE;
    }
    return bsp_cyd_touch_read_raw(sample);
}
