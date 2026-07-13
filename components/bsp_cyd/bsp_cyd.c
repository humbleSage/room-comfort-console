#include "bsp_cyd.h"
#include "board_pins.h"
#include "esp_log.h"

static const char *TAG = "bsp_cyd";

esp_err_t bsp_cyd_init(const bsp_cyd_display_config_t *config) {
    ESP_LOGI(TAG, "Initializing CYD BSP");
    ESP_LOGI(TAG, "Display: %dx%d", config->width, config->height);
    ESP_LOGI(TAG, "SPI host: %d", CYD_LCD_HOST);

    return ESP_OK;
}

esp_err_t bsp_cyd_set_brightness(uint8_t percent) {
    ESP_LOGI(TAG, "Brightness: %d%%", percent);

    return ESP_OK;
}

void bsp_cyd_lock(void) {

}

void bsp_cyd_unlock(void) {

}