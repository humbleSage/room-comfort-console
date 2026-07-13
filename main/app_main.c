#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "bsp_cyd.h"

static const char *TAG = "main";

typedef struct {
    const char *project_name;
    const char *version;
    const char *build_date;
    const char *build_time;
    const char *idf_version;
    esp_reset_reason_t reset_reason;
} firmware_info_t;

static firmware_info_t firmware_info_read(void)
{
    const esp_app_desc_t *app = esp_app_get_description();

    firmware_info_t info = {
        .project_name = app->project_name,
        .version = app->version,
        .build_date = app->date,
        .build_time = app->time,
        .idf_version = app->idf_ver,
        .reset_reason = esp_reset_reason(),
    };

    return info;
}

// The following code block commented out to test the initial BSP implementation.
/*void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);

    firmware_info_t firmware = firmware_info_read();

    ESP_LOGI(TAG, "\n\n");
    ESP_LOGI(TAG, "****************************************");
    ESP_LOGI(TAG, "********* ROOM COMFORT CONSOLE *********");
    ESP_LOGI(TAG, "************ VERSION  %s ************", firmware.version);
    ESP_LOGI(TAG, "****************************************");
    ESP_LOGI(TAG, "%s Booting", firmware.project_name);
    ESP_LOGI(TAG, "built = %s %s", firmware.build_date, firmware.build_time);
    ESP_LOGI(TAG, "esp-idf = %s", firmware.idf_version);
    ESP_LOGI(TAG, "cores = %d : revision = %d", chip.cores, chip.revision);
    ESP_LOGI(TAG, "reset_reason = %d", firmware.reset_reason);
    ESP_LOGI(TAG, "free_heap = %u : minimum_heap = %u",
             (unsigned)esp_get_free_heap_size(),
             (unsigned)esp_get_minimum_free_heap_size());
    ESP_LOGI(TAG, "****************************************");
}*/

void app_main(void) {
    const bsp_cyd_display_config_t cfg = {
        .width = 240,
        .height = 320,
        .swap_xy = false,
        .mirror_x = false,
        .mirror_y = false,
    };

    ESP_ERROR_CHECK(bsp_cyd_init(&cfg));
    ESP_ERROR_CHECK(bsp_cyd_set_brightness(50));
}
