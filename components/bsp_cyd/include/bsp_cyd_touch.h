#pragma once

#include <stdint.h>

#include "esp_err.h"

typedef struct {
    uint16_t raw_x_at_logical_left;
    uint16_t raw_x_at_logical_right;
    uint16_t raw_y_at_logical_top;
    uint16_t raw_y_at_logical_bottom;
    uint16_t logical_width;
    uint16_t logical_height;
} bsp_cyd_touch_calibration_t;

typedef struct {
    uint16_t x;
    uint16_t y;
} bsp_cyd_touch_point_t;

/**
 * @brief Map raw touch values into portrait logical coordinates.
 *
 * This pure value operation assumes reversed raw X and normal raw Y axes. It
 * performs integer nearest rounding and clamps to the configured logical area.
 */
esp_err_t bsp_cyd_touch_map_raw(const bsp_cyd_touch_calibration_t *calibration,
                                uint16_t raw_x,
                                uint16_t raw_y,
                                bsp_cyd_touch_point_t *logical_point);
