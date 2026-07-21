#include "bsp_cyd_internal.h"
#include "board_pins.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch_xpt2046.h"
#include "esp_log.h"

static const char *TAG = BSP_CYD_LOG_TAG;

static esp_lcd_panel_io_handle_t s_touch_io;
static esp_lcd_touch_handle_t s_touch;
static bool s_touch_spi_initialized;
static bool s_touch_initialized;
static bsp_cyd_touch_mode_t s_touch_mode;

void bsp_cyd_touch_deinit(void) {
    if (s_touch != NULL) {
        esp_lcd_touch_del(s_touch);
        s_touch = NULL;
    }
    if (s_touch_io != NULL) {
        esp_lcd_panel_io_del(s_touch_io);
        s_touch_io = NULL;
    }
    if (s_touch_spi_initialized) {
        spi_bus_free(CYD_TOUCH_HOST);
        s_touch_spi_initialized = false;
    }
    s_touch_initialized = false;
    s_touch_mode = BSP_CYD_TOUCH_MODE_PRODUCTION;
}

esp_err_t bsp_cyd_touch_get_handle(esp_lcd_touch_handle_t *touch) {
    if (touch == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_touch_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    *touch = s_touch;
    return ESP_OK;
}

esp_err_t bsp_cyd_touch_init(const bsp_cyd_display_config_t *config) {
    return bsp_cyd_touch_init_mode(config, BSP_CYD_TOUCH_MODE_PRODUCTION);
}

esp_err_t bsp_cyd_touch_init_mode(const bsp_cyd_display_config_t *config,
                                  bsp_cyd_touch_mode_t mode) {
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_touch_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    const spi_bus_config_t bus_config = {
        .sclk_io_num = CYD_PIN_TOUCH_SCLK,
        .mosi_io_num = CYD_PIN_TOUCH_MOSI,
        .miso_io_num = CYD_PIN_TOUCH_MISO,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
    };

    esp_err_t err = spi_bus_initialize(CYD_TOUCH_HOST, &bus_config, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        return err;
    }
    s_touch_spi_initialized = true;

    const esp_lcd_panel_io_spi_config_t io_config =
        ESP_LCD_TOUCH_IO_SPI_XPT2046_CONFIG(CYD_PIN_TOUCH_CS);
    err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t) CYD_TOUCH_HOST,
                                   &io_config,
                                   &s_touch_io);
    if (err != ESP_OK) {
        bsp_cyd_touch_deinit();
        return err;
    }

    if (mode != BSP_CYD_TOUCH_MODE_PRODUCTION &&
        mode != BSP_CYD_TOUCH_MODE_RAW_VALIDATION) {
        bsp_cyd_touch_deinit();
        return ESP_ERR_INVALID_ARG;
    }

    const bool raw_validation = mode == BSP_CYD_TOUCH_MODE_RAW_VALIDATION;
    const esp_lcd_touch_config_t touch_config = {
        .x_max = config->width,
        .y_max = config->height,
        .rst_gpio_num = GPIO_NUM_NC,
        .int_gpio_num = GPIO_NUM_NC,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = false,
            .mirror_x = raw_validation ? false : true,
            .mirror_y = false,
        },
    };

    err = esp_lcd_touch_new_spi_xpt2046(s_touch_io, &touch_config, &s_touch);
    if (err != ESP_OK) {
        bsp_cyd_touch_deinit();
        return err;
    }

    s_touch_initialized = true;
    s_touch_mode = mode;
    ESP_LOGI(TAG, "XPT2046 initialized at %dx%d on SPI3 (polling)",
             config->width, config->height);
    return ESP_OK;
}

esp_err_t bsp_cyd_touch_read_raw(bsp_cyd_raw_touch_sample_t *sample) {
    if (sample == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *sample = (bsp_cyd_raw_touch_sample_t) { 0 };

#if CONFIG_XPT2046_CONVERT_ADC_TO_COORDS
    ESP_LOGE(TAG, "Raw touch unavailable: ADC-to-coordinate conversion is enabled");
    return ESP_ERR_NOT_SUPPORTED;
#else
    if (!s_touch_initialized || s_touch_mode != BSP_CYD_TOUCH_MODE_RAW_VALIDATION) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = esp_lcd_touch_read_data(s_touch);
    if (err != ESP_OK) {
        return err;
    }

    esp_lcd_touch_point_data_t point = { 0 };
    uint8_t point_count = 0;
    err = esp_lcd_touch_get_data(s_touch, &point, &point_count, 1);
    if (err != ESP_OK) {
        return err;
    }
    if (point_count == 0) {
        return ESP_OK;
    }
    if (point.x > 4095 || point.y > 4095) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    sample->contact = true;
    sample->coordinate_valid = true;
    sample->raw_x = point.x;
    sample->raw_y = point.y;
    sample->strength = point.strength;
    return ESP_OK;
#endif
}
