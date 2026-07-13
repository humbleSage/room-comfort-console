#include "bsp_cyd.h"
#include "bsp_cyd_internal.h"
#include "esp_log.h"

static const char *TAG = BSP_CYD_LOG_TAG;

esp_err_t bsp_cyd_set_brightness(uint8_t percent) {
    ESP_LOGI(TAG, "Brightness: %d%%", percent);

    return ESP_OK;
}
