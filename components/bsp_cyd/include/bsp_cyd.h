#pragma once

#include <stdbool.h>
#include "esp_err.h"

typedef struct {
    int width;
    int height;
    bool swap_xy;
    bool mirror_x;
    bool mirror_y;
} bsp_cyd_display_config_t;

esp_err_t bsp_cyd_init(const bsp_cyd_display_config_t *config);
esp_err_t bsp_cyd_set_brightness(uint8_t percent);
void bsp_cyd_lock(void);
void bsp_cyd_unlock(void);

static void start_display(void) {
    const bsp_cyd_display_config_t cfg = {
        .width = 320,
        .height = 240,
        .swap_xy = false,
        .mirror_x = false,
        .mirror_y = false,
    };

    ESP_ERROR_CHECK(bsp_cyd_init(&cfg));
    ESP_ERROR_CHECK(bsp_cyd_set_brightness(70));

    bsp_cyd_lock();
    //lv_obj_t *label = lv_label_create(lv_screen_active());
    //lv_label_set_text(label, "Touch the corners.");
    //lv_obj_center(label);
    bsp_cyd_unlock();
}

typedef struct {
    int32_t raw_x_min, raw_x_max;
    int32_t raw_y_min, raw_y_max;
    bool swap_xy, invert_x, invert_y;
} touch_calibration_t;