#include "bsp_cyd_internal.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"

static const char *TAG = BSP_CYD_LOG_TAG;
static lv_display_t *s_lvgl_display;
static lv_indev_t *s_lvgl_touch;
static lv_obj_t *s_touch_cursor;
static bool s_lvgl_initialized;

static void bsp_cyd_lvgl_touch_event(lv_event_t *event) {
    if (s_touch_cursor == NULL) {
        return;
    }

    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_PRESSED) {
        lv_obj_set_style_text_color(s_touch_cursor, lv_color_hex(0xFF3030), LV_PART_MAIN);
    } else if (code == LV_EVENT_RELEASED) {
        lv_obj_set_style_text_color(s_touch_cursor, lv_color_hex(0xA0A0A0), LV_PART_MAIN);
    }
}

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

static void bsp_cyd_lvgl_create_touch_cursor(void) {
    s_touch_cursor = lv_label_create(lv_layer_top());
    lv_label_set_text(s_touch_cursor, "+");
    lv_obj_set_style_text_color(s_touch_cursor, lv_color_hex(0xA0A0A0), LV_PART_MAIN);
    lv_obj_set_style_text_font(s_touch_cursor, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_indev_set_cursor(s_lvgl_touch, s_touch_cursor);
    lv_indev_add_event_cb(s_lvgl_touch, bsp_cyd_lvgl_touch_event, LV_EVENT_ALL, NULL);
}

void bsp_cyd_lvgl_remove_touch(void) {
    if (s_lvgl_touch != NULL) {
        lvgl_port_remove_touch(s_lvgl_touch);
        s_lvgl_touch = NULL;
    }
    if (s_touch_cursor != NULL && s_lvgl_initialized) {
        bsp_cyd_lock();
        lv_obj_delete(s_touch_cursor);
        s_touch_cursor = NULL;
        bsp_cyd_unlock();
    }
}

esp_err_t bsp_cyd_lvgl_add_touch(void) {
    if (!s_lvgl_initialized || s_lvgl_display == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_lvgl_touch != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_lcd_touch_handle_t touch = NULL;
    esp_err_t err = bsp_cyd_touch_get_handle(&touch);
    if (err != ESP_OK) {
        return err;
    }

    const lvgl_port_touch_cfg_t touch_config = {
        .disp = s_lvgl_display,
        .handle = touch,
        .scale = {
            .x = 1.0f,
            .y = 1.0f,
        },
    };

    s_lvgl_touch = lvgl_port_add_touch(&touch_config);
    if (s_lvgl_touch == NULL) {
        return ESP_ERR_NO_MEM;
    }

    bsp_cyd_lock();
    bsp_cyd_lvgl_create_touch_cursor();
    bsp_cyd_unlock();

    ESP_LOGI(TAG, "XPT2046 registered as LVGL pointer input");
    return ESP_OK;
}

void bsp_cyd_lvgl_deinit(void) {
    if (!s_lvgl_initialized) {
        return;
    }

    bsp_cyd_lvgl_remove_touch();
    if (s_lvgl_display != NULL) {
        lvgl_port_remove_disp(s_lvgl_display);
        s_lvgl_display = NULL;
    }
    lvgl_port_deinit();
    s_lvgl_initialized = false;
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
        .rotation = {
            .swap_xy = config->swap_xy,
            .mirror_x = config->mirror_x,
            .mirror_y = config->mirror_y,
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
