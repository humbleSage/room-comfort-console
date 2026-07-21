#pragma once

#include "bsp_cyd.h"
#include "bsp_cyd_validation.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"

#define BSP_CYD_LOG_TAG "bsp_cyd"
#define BSP_CYD_LVGL_BUFFER_HEIGHT 32

typedef enum {
    BSP_CYD_TOUCH_MODE_PRODUCTION,
    BSP_CYD_TOUCH_MODE_RAW_VALIDATION,
} bsp_cyd_touch_mode_t;

esp_err_t bsp_cyd_backlight_init(void);
esp_err_t bsp_cyd_display_init(const bsp_cyd_display_config_t *config);
void bsp_cyd_display_deinit(void);
esp_err_t bsp_cyd_display_get_handles(esp_lcd_panel_io_handle_t *panel_io,
                                      esp_lcd_panel_handle_t *panel);
/* Standalone pre-LVGL validation path; never called during normal startup. */
esp_err_t bsp_cyd_display_run_color_validation(const bsp_cyd_display_config_t *config,
                                               uint32_t dwell_time_ms);
esp_err_t bsp_cyd_lvgl_init(const bsp_cyd_display_config_t *config);
void bsp_cyd_lvgl_deinit(void);
esp_err_t bsp_cyd_touch_init(const bsp_cyd_display_config_t *config);
esp_err_t bsp_cyd_touch_init_mode(const bsp_cyd_display_config_t *config,
                                  bsp_cyd_touch_mode_t mode);
void bsp_cyd_touch_deinit(void);
esp_err_t bsp_cyd_touch_read_raw(bsp_cyd_raw_touch_sample_t *sample);
esp_err_t bsp_cyd_touch_get_handle(esp_lcd_touch_handle_t *touch);
esp_err_t bsp_cyd_lvgl_add_touch(void);
void bsp_cyd_lvgl_remove_touch(void);
