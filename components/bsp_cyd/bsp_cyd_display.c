#include <stdbool.h>
#include <stdint.h>

#include "bsp_cyd_internal.h"
#include "board_pins.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define BSP_CYD_LCD_PHYSICAL_WIDTH       240
#define BSP_CYD_LCD_PHYSICAL_HEIGHT      320
#define BSP_CYD_LCD_BITS_PER_PIXEL       16
#define BSP_CYD_LCD_PIXEL_CLOCK_HZ       (20 * 1000 * 1000)
#define BSP_CYD_LCD_TEST_STRIPE_HEIGHT   20
#define BSP_CYD_LCD_MAX_LOGICAL_WIDTH    BSP_CYD_LCD_PHYSICAL_HEIGHT
#define BSP_CYD_LCD_MAX_TRANSFER_SIZE    (BSP_CYD_LCD_MAX_LOGICAL_WIDTH * \
                                          BSP_CYD_LVGL_BUFFER_HEIGHT * \
                                          sizeof(uint16_t))

static const char *TAG = BSP_CYD_LOG_TAG;

static esp_lcd_panel_io_handle_t s_panel_io;
static esp_lcd_panel_handle_t s_panel;
static bool s_spi_bus_initialized;
static bool s_display_initialized;

static bool IRAM_ATTR bsp_cyd_display_transfer_done(esp_lcd_panel_io_handle_t panel_io,
                                                     esp_lcd_panel_io_event_data_t *event_data,
                                                     void *user_ctx) {
    (void) panel_io;
    (void) event_data;

    BaseType_t task_woken = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t) user_ctx, &task_woken);
    return task_woken == pdTRUE;
}

void bsp_cyd_display_deinit(void) {
    if (s_panel != NULL) {
        esp_lcd_panel_del(s_panel);
        s_panel = NULL;
    }
    if (s_panel_io != NULL) {
        esp_lcd_panel_io_del(s_panel_io);
        s_panel_io = NULL;
    }
    if (s_spi_bus_initialized) {
        spi_bus_free(CYD_LCD_HOST);
        s_spi_bus_initialized = false;
    }
    s_display_initialized = false;
}

static uint16_t bsp_cyd_display_test_color(int32_t x, int32_t y, int32_t width, int32_t height) {
    const int32_t marker_size = 20;

    if (x < marker_size && y < marker_size) {
        return 0xFFFF; /* White: top-left orientation marker. */
    }
    if (x >= width - marker_size && y < marker_size) {
        return 0xFFE0; /* Yellow: top-right orientation marker. */
    }
    if (x < marker_size && y >= height - marker_size) {
        return 0x07FF; /* Cyan: bottom-left orientation marker. */
    }
    if (x >= width - marker_size && y >= height - marker_size) {
        return 0xF81F; /* Magenta: bottom-right orientation marker. */
    }

    const int32_t band = (y * 4) / height;
    switch (band) {
        case 0:
            return 0xF800; /* Red. */
        case 1:
            return 0x07E0; /* Green. */
        case 2:
            return 0x001F; /* Blue. */
        default:
            return 0x0000; /* Black. */
    }
}

static esp_err_t bsp_cyd_display_draw_test_pattern(int32_t width,
                                                   int32_t height,
                                                   SemaphoreHandle_t transfer_done) {
    const size_t pixel_count = (size_t) width * BSP_CYD_LCD_TEST_STRIPE_HEIGHT;
    uint16_t *pixels = heap_caps_malloc(pixel_count * sizeof(uint16_t), MALLOC_CAP_DMA);
    if (pixels == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = ESP_OK;
    for (int32_t y_start = 0; y_start < height; y_start += BSP_CYD_LCD_TEST_STRIPE_HEIGHT) {
        const int32_t stripe_height = (height - y_start < BSP_CYD_LCD_TEST_STRIPE_HEIGHT)
                                      ? height - y_start
                                      : BSP_CYD_LCD_TEST_STRIPE_HEIGHT;

        for (int32_t y = 0; y < stripe_height; ++y) {
            for (int32_t x = 0; x < width; ++x) {
                const uint16_t color = bsp_cyd_display_test_color(x, y_start + y, width, height);
                pixels[(y * width) + x] = SPI_SWAP_DATA_TX(color, BSP_CYD_LCD_BITS_PER_PIXEL);
            }
        }

        err = esp_lcd_panel_draw_bitmap(s_panel, 0, y_start, width, y_start + stripe_height, pixels);
        if (err != ESP_OK) {
            break;
        }

        if (xSemaphoreTake(transfer_done, pdMS_TO_TICKS(1000)) != pdTRUE) {
            err = ESP_ERR_TIMEOUT;
            break;
        }
    }

    free(pixels);
    return err;
}

esp_err_t bsp_cyd_display_get_handles(esp_lcd_panel_io_handle_t *panel_io,
                                      esp_lcd_panel_handle_t *panel) {
    if (panel_io == NULL || panel == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_display_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    *panel_io = s_panel_io;
    *panel = s_panel;
    return ESP_OK;
}

esp_err_t bsp_cyd_display_run_diagnostic(const bsp_cyd_display_config_t *config) {
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_display_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    SemaphoreHandle_t transfer_done = xSemaphoreCreateBinary();
    if (transfer_done == NULL) {
        return ESP_ERR_NO_MEM;
    }

    const esp_lcd_panel_io_callbacks_t diagnostic_callbacks = {
        .on_color_trans_done = bsp_cyd_display_transfer_done,
    };
    esp_err_t err = esp_lcd_panel_io_register_event_callbacks(s_panel_io,
                                                               &diagnostic_callbacks,
                                                               transfer_done);
    if (err == ESP_OK) {
        err = bsp_cyd_display_draw_test_pattern(config->width,
                                                config->height,
                                                transfer_done);
    }

    const esp_lcd_panel_io_callbacks_t no_callbacks = { 0 };
    const esp_err_t unregister_err = esp_lcd_panel_io_register_event_callbacks(s_panel_io,
                                                                                &no_callbacks,
                                                                                NULL);
    vSemaphoreDelete(transfer_done);

    return err != ESP_OK ? err : unregister_err;
}

esp_err_t bsp_cyd_display_init(const bsp_cyd_display_config_t *config) {
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_display_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    const int32_t expected_width = config->swap_xy
                                   ? BSP_CYD_LCD_PHYSICAL_HEIGHT
                                   : BSP_CYD_LCD_PHYSICAL_WIDTH;
    const int32_t expected_height = config->swap_xy
                                    ? BSP_CYD_LCD_PHYSICAL_WIDTH
                                    : BSP_CYD_LCD_PHYSICAL_HEIGHT;
    if (config->width != expected_width || config->height != expected_height) {
        ESP_LOGE(TAG, "Invalid geometry %dx%d for swap_xy=%d",
                 config->width, config->height, config->swap_xy);
        return ESP_ERR_INVALID_ARG;
    }

    const spi_bus_config_t bus_config = {
        .sclk_io_num = CYD_PIN_LCD_SCLK,
        .mosi_io_num = CYD_PIN_LCD_MOSI,
        .miso_io_num = CYD_PIN_LCD_MISO,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = BSP_CYD_LCD_MAX_TRANSFER_SIZE,
    };

    esp_err_t err = spi_bus_initialize(CYD_LCD_HOST, &bus_config, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        bsp_cyd_display_deinit();
        return err;
    }
    s_spi_bus_initialized = true;

    esp_lcd_panel_io_spi_config_t io_config = ILI9341_PANEL_IO_SPI_CONFIG(
        CYD_PIN_LCD_CS,
        CYD_PIN_LCD_DC,
        NULL,
        NULL
    );
    io_config.pclk_hz = BSP_CYD_LCD_PIXEL_CLOCK_HZ;

    err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t) CYD_LCD_HOST,
                                   &io_config,
                                   &s_panel_io);
    if (err != ESP_OK) {
        bsp_cyd_display_deinit();
        return err;
    }

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = CYD_PIN_LCD_RESET,
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 0, 0)
        .rgb_endian = LCD_RGB_ENDIAN_BGR,
#else
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
#endif
        .bits_per_pixel = BSP_CYD_LCD_BITS_PER_PIXEL,
    };

    err = esp_lcd_new_panel_ili9341(s_panel_io, &panel_config, &s_panel);
    if (err == ESP_OK) {
        err = esp_lcd_panel_reset(s_panel);
    }
    if (err == ESP_OK) {
        err = esp_lcd_panel_init(s_panel);
    }
    if (err == ESP_OK) {
        err = esp_lcd_panel_swap_xy(s_panel, config->swap_xy);
    }
    if (err == ESP_OK) {
        err = esp_lcd_panel_mirror(s_panel, config->mirror_x, config->mirror_y);
    }
    if (err == ESP_OK) {
        err = esp_lcd_panel_disp_on_off(s_panel, true);
    }
    if (err != ESP_OK) {
        bsp_cyd_display_deinit();
        return err;
    }

    s_display_initialized = true;
    ESP_LOGI(TAG, "ILI9341 initialized at %dx%d on SPI2", config->width, config->height);
    return ESP_OK;
}
