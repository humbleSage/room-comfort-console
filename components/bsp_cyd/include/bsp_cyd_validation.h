#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bsp_cyd.h"
#include "esp_err.h"

#define BSP_CYD_DISPLAY_VALIDATION_BRIGHTNESS_PERCENT 70

/**
 * @brief One raw XPT2046 validation sample.
 *
 * raw_x/raw_y are valid only when contact and coordinate_valid are both true.
 * They are driver-filtered and driver-averaged 12-bit ADC coordinates before
 * coordinate scaling, swapping, mirroring, or calibration.
 */
typedef struct {
    bool contact;
    bool coordinate_valid;
    uint16_t raw_x;
    uint16_t raw_y;
    uint16_t strength;
} bsp_cyd_raw_touch_sample_t;

/**
 * @brief Run the operator-observed ILI9341 full-screen color validation.
 *
 * This initializes only the display and backlight portions of the BSP. It is
 * intended for standalone validation firmware and must not be called after
 * bsp_cyd_init(), because LVGL owns panel transfers during normal operation.
 *
 * The sequence is red, green, blue, black, and white. The final white frame is
 * left on the panel after the function returns.
 *
 * @param config Display geometry and orientation.
 * @param dwell_time_ms Time each completed color remains visible.
 * @return ESP_OK when all panel transfers completed successfully.
 */
esp_err_t bsp_cyd_validate_display_colors(const bsp_cyd_display_config_t *config,
                                          uint32_t dwell_time_ms);

/**
 * @brief Initialize the standalone raw-touch validation lifecycle.
 *
 * Initializes the backlight, display, LVGL display, and touch controller. The
 * touch controller is not registered as an LVGL input device. This function is
 * only supported when CONFIG_XPT2046_CONVERT_ADC_TO_COORDS is disabled.
 */
esp_err_t bsp_cyd_raw_touch_validation_init(const bsp_cyd_display_config_t *config,
                                            uint8_t brightness_percent);

/** @brief Poll one value-only raw touch sample. */
esp_err_t bsp_cyd_raw_touch_validation_read(bsp_cyd_raw_touch_sample_t *sample);

/**
 * @brief Tear down completed validation initialization stages.
 *
 * Idempotent and intended for failures, aborts, or controlled shutdown. A
 * successful validation intentionally remains initialized until board reset.
 */
void bsp_cyd_raw_touch_validation_deinit(void);
