#include "bsp_cyd_internal.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"

static const char *TAG = BSP_CYD_LOG_TAG;
static lv_display_t *s_lvgl_display;
static bool s_lvgl_initialized;

static void bsp_cyd_lvgl_create_validation_screen(void) {
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x102840), LV_PART_MAIN);

    lv_obj_t *border = lv_obj_create(screen);
    lv_obj_set_size(border, LV_PCT(88), LV_PCT(88));
    lv_obj_center(border);
    lv_obj_set_style_bg_opa(border, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(border, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(border, 4, LV_PART_MAIN);
    lv_obj_set_style_radius(border, 8, LV_PART_MAIN);
    lv_obj_clear_flag(border, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, "LVGL display OK");
    lv_obj_set_style_text_color(label, lv_color_hex(0x00FFFF), LV_PART_MAIN);
    lv_obj_center(label);
}

esp_err_t bsp_cyd_lvgl_init(const bsp_cyd_display_config_t *config) {
    if (config == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_lvgl_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_lcd_panel_io_handle_t panel_io = NULL;
    esp_lcd_panel_handle_t panel = NULL;
    esp_err_t err = bsp_cyd_display_get_handles(&panel_io, &panel);
    if (err != ESP_OK) {
        return err;
    }

    const lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    err = lvgl_port_init(&port_config);
    if (err != ESP_OK) {
        return err;
    }

    const lvgl_port_display_cfg_t display_config = {
        .io_handle = panel_io,
        .panel_handle = panel,
        .buffer_size = config->width * BSP_CYD_LVGL_BUFFER_HEIGHT,
        .double_buffer = false,
        .hres = config->width,
        .vres = config->height,
        .monochrome = false,
        /*
         * E32R28T panel orientation correction:
         * The LVGL framebuffer requires X-axis mirroring for
         * correct physical orientation on this CYD revision.
         */
        .rotation = {
            .swap_xy = false,
            .mirror_x = true,
            .mirror_y = false,
        },
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,
        },
    };

    s_lvgl_display = lvgl_port_add_disp(&display_config);
    if (s_lvgl_display == NULL) {
        lvgl_port_deinit();
        return ESP_ERR_NO_MEM;
    }

    s_lvgl_initialized = true;
    bsp_cyd_lock();
    bsp_cyd_lvgl_create_validation_screen();
    bsp_cyd_unlock();

    ESP_LOGI(TAG, "LVGL display registered at %dx%d", config->width, config->height);
    return ESP_OK;
}

void bsp_cyd_lock(void) {
    if (s_lvgl_initialized) {
        (void) lvgl_port_lock(0);
    }
}

void bsp_cyd_unlock(void) {
    if (s_lvgl_initialized) {
        lvgl_port_unlock();
    }
}
