#include "bsp_cyd_touch.h"

#include <stdint.h>

static int64_t divide_nearest_nonnegative(int64_t numerator, int64_t denominator) {
    return (numerator + denominator / 2) / denominator;
}

esp_err_t bsp_cyd_touch_map_raw(const bsp_cyd_touch_calibration_t *calibration,
                                uint16_t raw_x,
                                uint16_t raw_y,
                                bsp_cyd_touch_point_t *logical_point) {
    if (calibration == NULL || logical_point == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (calibration->logical_width < 2 || calibration->logical_height < 2 ||
        calibration->raw_x_at_logical_left <= calibration->raw_x_at_logical_right ||
        calibration->raw_y_at_logical_bottom <= calibration->raw_y_at_logical_top) {
        return ESP_ERR_INVALID_ARG;
    }

    const int64_t logical_x_max = (int64_t) calibration->logical_width - 1;
    const int64_t logical_y_max = (int64_t) calibration->logical_height - 1;
    int64_t logical_x;
    int64_t logical_y;

    if (raw_x >= calibration->raw_x_at_logical_left) {
        logical_x = 0;
    } else if (raw_x <= calibration->raw_x_at_logical_right) {
        logical_x = logical_x_max;
    } else {
        const int64_t numerator =
            ((int64_t) calibration->raw_x_at_logical_left - (int64_t) raw_x) * logical_x_max;
        const int64_t denominator =
            (int64_t) calibration->raw_x_at_logical_left -
            (int64_t) calibration->raw_x_at_logical_right;
        logical_x = divide_nearest_nonnegative(numerator, denominator);
    }

    if (raw_y <= calibration->raw_y_at_logical_top) {
        logical_y = 0;
    } else if (raw_y >= calibration->raw_y_at_logical_bottom) {
        logical_y = logical_y_max;
    } else {
        const int64_t numerator =
            ((int64_t) raw_y - (int64_t) calibration->raw_y_at_logical_top) * logical_y_max;
        const int64_t denominator =
            (int64_t) calibration->raw_y_at_logical_bottom -
            (int64_t) calibration->raw_y_at_logical_top;
        logical_y = divide_nearest_nonnegative(numerator, denominator);
    }

    if (logical_x < 0) logical_x = 0;
    if (logical_x > logical_x_max) logical_x = logical_x_max;
    if (logical_y < 0) logical_y = 0;
    if (logical_y > logical_y_max) logical_y = logical_y_max;

    logical_point->x = (uint16_t) logical_x;
    logical_point->y = (uint16_t) logical_y;
    return ESP_OK;
}
