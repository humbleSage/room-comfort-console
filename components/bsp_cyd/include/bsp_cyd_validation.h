#pragma once

#include <stdint.h>

#include "bsp_cyd.h"
#include "esp_err.h"

#define BSP_CYD_DISPLAY_VALIDATION_BRIGHTNESS_PERCENT 70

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
