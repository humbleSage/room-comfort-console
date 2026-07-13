#pragma once

#include "bsp_cyd.h"

#define BSP_CYD_LOG_TAG "bsp_cyd"

esp_err_t bsp_cyd_backlight_init(void);
esp_err_t bsp_cyd_display_init(const bsp_cyd_display_config_t *config);
