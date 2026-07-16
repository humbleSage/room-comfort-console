#include "bsp_cyd_validation.h"
#include "esp_app_desc.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define COLOR_DWELL_TIME_MS 10000
#define VALIDATION_SEQUENCE_VERSION "1"

static const char *TAG = "display_color_test";

void app_main(void) {
    const bsp_cyd_display_config_t config = {
        .width = 240,
        .height = 320,
        .swap_xy = false,
        .mirror_x = true,
        .mirror_y = false,
    };
    const esp_app_desc_t *app = esp_app_get_description();

    ESP_LOGI(TAG, "Room Comfort Console display color validation");
    ESP_LOGI(TAG, "Sequence version: %s", VALIDATION_SEQUENCE_VERSION);
    ESP_LOGI(TAG, "Firmware: %s %s", app->project_name, app->version);
    ESP_LOGI(TAG, "Built: %s %s", app->date, app->time);
    ESP_LOGI(TAG, "ESP-IDF: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "Reset reason: %d", esp_reset_reason());
    ESP_LOGI(TAG, "Panel: ILI9341, resolution: %dx%d", config.width, config.height);
    ESP_LOGI(TAG,
             "Orientation: swap_xy=%d mirror_x=%d mirror_y=%d",
             config.swap_xy,
             config.mirror_x,
             config.mirror_y);
    ESP_LOGI(TAG,
             "Brightness: %d%%, dwell: %d ms",
             BSP_CYD_DISPLAY_VALIDATION_BRIGHTNESS_PERCENT,
             COLOR_DWELL_TIME_MS);
    ESP_LOGI(TAG, "Expected sequence: RED, GREEN, BLUE, BLACK, WHITE");

    ESP_ERROR_CHECK(bsp_cyd_validate_display_colors(&config, COLOR_DWELL_TIME_MS));

    ESP_LOGI(TAG, "All display transfers completed without software errors");
    ESP_LOGI(TAG, "Visual acceptance requires photographs and operator inspection");
    ESP_LOGI(TAG, "WHITE remains displayed; reset the board to repeat the sequence");

    while (true) {
        vTaskDelay(portMAX_DELAY);
    }
}
