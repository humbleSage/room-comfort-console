#include "bsp_cyd.h"
#include "board_pins.h"
#include "bsp_cyd_internal.h"
#include "esp_log.h"

static const char *TAG = BSP_CYD_LOG_TAG;

esp_err_t bsp_cyd_init(const bsp_cyd_display_config_t *config) {
    ESP_LOGI(TAG, "Initializing CYD BSP");
    ESP_LOGI(TAG, "Display: %dx%d", config->width, config->height);
    ESP_LOGI(TAG, "SPI host: %d", CYD_LCD_HOST);

    return ESP_OK;
}
