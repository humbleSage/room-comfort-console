#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>

#include "bsp_cyd_touch.h"
#include "bsp_cyd_validation.h"
#include "esp_app_desc.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "sdkconfig.h"

#if CONFIG_XPT2046_CONVERT_ADC_TO_COORDS
#error "calibrated_corner_test requires CONFIG_XPT2046_CONVERT_ADC_TO_COORDS=n"
#endif

#define TEST_SEQUENCE_VERSION       "1"
#define TEST_BRIGHTNESS_PERCENT     70
#define CORNER_COUNT                4
#define SAMPLES_PER_ATTEMPT         25
#define POLL_INTERVAL_MS            40
#define CONTACT_QUALIFY_POLLS       3
#define RELEASE_QUALIFY_POLLS       3
#define INITIAL_OBSERVATION_POLLS   50
#define ACCEPTANCE_TOLERANCE        15
#define LOGICAL_WIDTH               240
#define LOGICAL_HEIGHT              320
#define TARGET_SIZE                 30
#define TARGET_CENTER_INSET         18
#define TARGET_VISIBLE_MARGIN       3
#define TARGET_LEFT_X               TARGET_VISIBLE_MARGIN
#define TARGET_RIGHT_X              (LOGICAL_WIDTH - TARGET_VISIBLE_MARGIN - TARGET_SIZE)
#define TARGET_TOP_Y                TARGET_VISIBLE_MARGIN
#define TARGET_BOTTOM_Y             (LOGICAL_HEIGHT - TARGET_VISIBLE_MARGIN - TARGET_SIZE)
#define TARGET_MARKER_SIZE          6
#define STATUS_WIDTH                160
#define STATUS_X                    ((LOGICAL_WIDTH - STATUS_WIDTH) / 2)
#define STATUS_TITLE_Y              116
#define STATUS_INSTRUCTION_Y        152
#define STATUS_PROGRESS_Y           198

_Static_assert(TARGET_LEFT_X + TARGET_SIZE <= LOGICAL_WIDTH, "left target does not fit");
_Static_assert(TARGET_RIGHT_X + TARGET_SIZE <= LOGICAL_WIDTH, "right target does not fit");
_Static_assert(TARGET_TOP_Y + TARGET_SIZE <= LOGICAL_HEIGHT, "top target does not fit");
_Static_assert(TARGET_BOTTOM_Y + TARGET_SIZE <= LOGICAL_HEIGHT, "bottom target does not fit");
_Static_assert(TARGET_LEFT_X + TARGET_SIZE / 2 == TARGET_CENTER_INSET, "left inset mismatch");
_Static_assert(LOGICAL_WIDTH - (TARGET_RIGHT_X + TARGET_SIZE / 2) == TARGET_CENTER_INSET,
               "horizontal inset mismatch");
_Static_assert(TARGET_TOP_Y + TARGET_SIZE / 2 == TARGET_CENTER_INSET, "top inset mismatch");
_Static_assert(LOGICAL_HEIGHT - (TARGET_BOTTOM_Y + TARGET_SIZE / 2) == TARGET_CENTER_INSET,
               "vertical inset mismatch");

typedef enum {
    CORNER_TOP_LEFT,
    CORNER_TOP_RIGHT,
    CORNER_BOTTOM_LEFT,
    CORNER_BOTTOM_RIGHT,
} corner_id_t;

typedef enum {
    STATE_INITIAL_OBSERVATION,
    STATE_INITIAL_RELEASE,
    STATE_SHOW_TARGET,
    STATE_WAIT_CONTACT,
    STATE_QUALIFY_CONTACT,
    STATE_COLLECT,
    STATE_WAIT_RELEASE,
    STATE_COMPLETE,
} test_state_t;

typedef struct {
    uint8_t count;
    uint16_t raw_min_x;
    uint16_t raw_max_x;
    uint64_t raw_sum_x;
    uint16_t raw_min_y;
    uint16_t raw_max_y;
    uint64_t raw_sum_y;
    uint16_t logical_min_x;
    uint16_t logical_max_x;
    uint64_t logical_sum_x;
    uint16_t logical_min_y;
    uint16_t logical_max_y;
    uint64_t logical_sum_y;
    int32_t error_x;
    int32_t error_y;
    uint16_t abs_error_x;
    uint16_t abs_error_y;
    uint32_t qualification_ms;
    uint32_t collection_ms;
    uint32_t release_ms;
    uint32_t rejected_attempts;
    uint32_t out_of_tolerance_attempts;
    uint32_t read_errors;
    bool pass;
} corner_result_t;

typedef struct {
    test_state_t state;
    corner_id_t corner;
    corner_result_t results[CORNER_COUNT];
    uint32_t initial_no_contact;
    uint32_t initial_contact;
    uint32_t initial_errors;
    uint8_t consecutive_contact;
    uint8_t consecutive_release;
    uint8_t consecutive_errors;
    bool completed_attempt;
    bool release_seen;
    uint32_t target_shown_ms;
    uint32_t first_contact_ms;
    uint32_t collection_start_ms;
    uint32_t attempt_complete_ms;
    uint32_t first_release_ms;
} test_context_t;

static const char *TAG = "cal_corner_test";
static const bsp_cyd_touch_calibration_t CALIBRATION = {
    .raw_x_at_logical_left = 3886,
    .raw_x_at_logical_right = 159,
    .raw_y_at_logical_top = 87,
    .raw_y_at_logical_bottom = 3763,
    .logical_width = LOGICAL_WIDTH,
    .logical_height = LOGICAL_HEIGHT,
};
static const char *const CORNER_NAMES[CORNER_COUNT] = {
    "TOP-LEFT", "TOP-RIGHT", "BOTTOM-LEFT", "BOTTOM-RIGHT"
};
static const uint16_t EXPECTED_X[CORNER_COUNT] = { 18, 222, 18, 222 };
static const uint16_t EXPECTED_Y[CORNER_COUNT] = { 18, 18, 302, 302 };
static lv_obj_t *s_target;
static lv_obj_t *s_title;
static lv_obj_t *s_instruction;
static lv_obj_t *s_progress;

static uint32_t now_ms(void) {
    return (uint32_t) (xTaskGetTickCount() * portTICK_PERIOD_MS);
}

static bool self_check_point(const char *name, uint16_t raw_x, uint16_t raw_y,
                             uint16_t expected_x, uint16_t expected_y) {
    bsp_cyd_touch_point_t point = { 0 };
    const esp_err_t err = bsp_cyd_touch_map_raw(&CALIBRATION, raw_x, raw_y, &point);
    const bool pass = err == ESP_OK && point.x == expected_x && point.y == expected_y;
    ESP_LOGI(TAG, "SELF_CHECK %s: %s raw=(%u,%u) expected=(%u,%u) actual=(%u,%u) err=%s",
             name, pass ? "PASS" : "FAIL", raw_x, raw_y, expected_x, expected_y,
             point.x, point.y, esp_err_to_name(err));
    return pass;
}

static bool self_check_error(const char *name,
                             const bsp_cyd_touch_calibration_t *calibration,
                             bsp_cyd_touch_point_t *output) {
    const esp_err_t err = bsp_cyd_touch_map_raw(calibration, 1000, 1000, output);
    const bool pass = err != ESP_OK;
    ESP_LOGI(TAG, "SELF_CHECK %s: %s err=%s", name, pass ? "PASS" : "FAIL",
             esp_err_to_name(err));
    return pass;
}

static bool run_mapping_self_checks(void) {
    bool pass = true;
    bsp_cyd_touch_point_t output;
    bsp_cyd_touch_calibration_t invalid;
    ESP_LOGI(TAG, "MAPPING_SELF_CHECK_BEGIN");
    pass &= self_check_point("endpoint_top_left", 3886, 87, 0, 0);
    pass &= self_check_point("endpoint_bottom_right", 159, 3763, 239, 319);
    pass &= self_check_point("mixed_top_right", 159, 87, 239, 0);
    pass &= self_check_point("mixed_bottom_left", 3886, 3763, 0, 319);
    pass &= self_check_point("clamp_above_left_top", 4095, 0, 0, 0);
    pass &= self_check_point("clamp_below_right_top", 0, 0, 239, 0);
    pass &= self_check_point("clamp_beyond_bottom", 3886, 4095, 0, 319);
    pass &= self_check_point("measured_top_left", 3592, 299, 19, 18);
    pass &= self_check_point("measured_top_right", 391, 289, 224, 18);
    pass &= self_check_point("measured_bottom_left", 3619, 3605, 17, 305);
    pass &= self_check_point("measured_bottom_right", 457, 3529, 220, 299);
    pass &= self_check_error("null_calibration", NULL, &output);
    pass &= self_check_error("null_output", &CALIBRATION, NULL);
    invalid = CALIBRATION;
    invalid.logical_width = 1;
    pass &= self_check_error("invalid_width", &invalid, &output);
    invalid = CALIBRATION;
    invalid.logical_height = 1;
    pass &= self_check_error("invalid_height", &invalid, &output);
    invalid = CALIBRATION;
    invalid.raw_x_at_logical_right = invalid.raw_x_at_logical_left;
    pass &= self_check_error("zero_x_span", &invalid, &output);
    invalid = CALIBRATION;
    invalid.raw_y_at_logical_bottom = invalid.raw_y_at_logical_top;
    pass &= self_check_error("zero_y_span", &invalid, &output);
    invalid = CALIBRATION;
    invalid.raw_x_at_logical_left = 100;
    invalid.raw_x_at_logical_right = 200;
    pass &= self_check_error("wrong_x_direction", &invalid, &output);
    invalid = CALIBRATION;
    invalid.raw_y_at_logical_top = 200;
    invalid.raw_y_at_logical_bottom = 100;
    pass &= self_check_error("wrong_y_direction", &invalid, &output);
    ESP_LOGI(TAG, "MAPPING_SELF_CHECK_END result=%s", pass ? "PASS" : "FAIL");
    return pass;
}

/* Every ui_* function owns the BSP LVGL lock for only its LVGL operations. */
static void ui_create(void) {
    bsp_cyd_lock();
    lv_obj_t *screen = lv_screen_active();
    lv_obj_clean(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x102030), LV_PART_MAIN);
    s_title = lv_label_create(screen);
    lv_obj_set_width(s_title, STATUS_WIDTH);
    lv_obj_set_pos(s_title, STATUS_X, STATUS_TITLE_Y);
    lv_obj_set_style_text_align(s_title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    s_instruction = lv_label_create(screen);
    lv_obj_set_width(s_instruction, STATUS_WIDTH);
    lv_obj_set_pos(s_instruction, STATUS_X, STATUS_INSTRUCTION_Y);
    lv_obj_set_style_text_align(s_instruction, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_instruction, lv_color_hex(0x80FFFF), LV_PART_MAIN);
    s_progress = lv_label_create(screen);
    lv_obj_set_width(s_progress, STATUS_WIDTH);
    lv_obj_set_pos(s_progress, STATUS_X, STATUS_PROGRESS_Y);
    lv_obj_set_style_text_align(s_progress, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_progress, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    s_target = lv_obj_create(screen);
    lv_obj_set_size(s_target, TARGET_SIZE, TARGET_SIZE);
    lv_obj_set_style_radius(s_target, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0xFF3030), LV_PART_MAIN);
    lv_obj_set_style_border_color(s_target, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(s_target, 3, LV_PART_MAIN);
    lv_obj_clear_flag(s_target, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(s_target, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *marker = lv_obj_create(s_target);
    lv_obj_set_size(marker, TARGET_MARKER_SIZE, TARGET_MARKER_SIZE);
    lv_obj_set_style_radius(marker, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(marker, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(marker, 0, LV_PART_MAIN);
    lv_obj_clear_flag(marker, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(marker);
    lv_label_set_text(s_title, "Calibrated touch test");
    lv_label_set_text(s_instruction, "Leave screen untouched");
    lv_label_set_text(s_progress, "No-contact: 0/50");
    bsp_cyd_unlock();
}

static void ui_observation(uint32_t count) {
    bsp_cyd_lock();
    lv_label_set_text_fmt(s_progress, "No-contact: %" PRIu32 "/%d", count,
                          INITIAL_OBSERVATION_POLLS);
    bsp_cyd_unlock();
}

static void ui_initial_release(void) {
    bsp_cyd_lock();
    lv_label_set_text(s_instruction, "Release fully to begin");
    lv_label_set_text(s_progress, "Waiting for stable release");
    bsp_cyd_unlock();
}

static void ui_show_target(corner_id_t corner) {
    static const int16_t x[CORNER_COUNT] = {
        TARGET_LEFT_X, TARGET_RIGHT_X, TARGET_LEFT_X, TARGET_RIGHT_X
    };
    static const int16_t y[CORNER_COUNT] = {
        TARGET_TOP_Y, TARGET_TOP_Y, TARGET_BOTTOM_Y, TARGET_BOTTOM_Y
    };
    bsp_cyd_lock();
    lv_obj_set_pos(s_target, x[corner], y[corner]);
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0xFF3030), LV_PART_MAIN);
    lv_obj_clear_flag(s_target, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(s_title, "%s (%d/4)", CORNER_NAMES[corner], corner + 1);
    lv_label_set_text(s_instruction, "Press center and hold");
    lv_label_set_text_fmt(s_progress, "Samples: 0/%d", SAMPLES_PER_ATTEMPT);
    bsp_cyd_unlock();
}

static void ui_collect(uint8_t count) {
    bsp_cyd_lock();
    lv_label_set_text(s_instruction, "Hold steady...");
    lv_label_set_text_fmt(s_progress, "Samples: %u/%d", count, SAMPLES_PER_ATTEMPT);
    bsp_cyd_unlock();
}

static void ui_short_retry(void) {
    bsp_cyd_lock();
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0xFFB000), LV_PART_MAIN);
    lv_label_set_text(s_instruction, "Released too soon\nRelease, then retry");
    lv_label_set_text(s_progress, "Attempt rejected");
    bsp_cyd_unlock();
}

static void ui_evaluated(const corner_result_t *result) {
    bsp_cyd_lock();
    lv_obj_set_style_bg_color(s_target,
                             lv_color_hex(result->pass ? 0x20D060 : 0xFFB000), LV_PART_MAIN);
    lv_label_set_text(s_instruction, result->pass ? "PASS\nRelease fully" : "RETRY\nRelease fully");
    lv_label_set_text_fmt(s_progress, "Error X=%" PRId32 " Y=%" PRId32,
                          result->error_x, result->error_y);
    bsp_cyd_unlock();
}

static void ui_complete(void) {
    bsp_cyd_lock();
    lv_obj_add_flag(s_target, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_title, "CALIBRATED TEST COMPLETE");
    lv_label_set_text(s_instruction, "Four corners PASS\nReset to repeat");
    lv_label_set_text(s_progress, "Review serial summary");
    bsp_cyd_unlock();
}

static void clear_attempt(corner_result_t *result) {
    result->count = 0;
    result->raw_min_x = UINT16_MAX;
    result->raw_max_x = 0;
    result->raw_sum_x = 0;
    result->raw_min_y = UINT16_MAX;
    result->raw_max_y = 0;
    result->raw_sum_y = 0;
    result->logical_min_x = UINT16_MAX;
    result->logical_max_x = 0;
    result->logical_sum_x = 0;
    result->logical_min_y = UINT16_MAX;
    result->logical_max_y = 0;
    result->logical_sum_y = 0;
    result->error_x = 0;
    result->error_y = 0;
    result->abs_error_x = 0;
    result->abs_error_y = 0;
    result->qualification_ms = 0;
    result->collection_ms = 0;
    result->release_ms = 0;
    result->pass = false;
}

static void add_sample(corner_result_t *r, const bsp_cyd_raw_touch_sample_t *raw,
                       const bsp_cyd_touch_point_t *logical) {
    if (raw->raw_x < r->raw_min_x) r->raw_min_x = raw->raw_x;
    if (raw->raw_x > r->raw_max_x) r->raw_max_x = raw->raw_x;
    if (raw->raw_y < r->raw_min_y) r->raw_min_y = raw->raw_y;
    if (raw->raw_y > r->raw_max_y) r->raw_max_y = raw->raw_y;
    if (logical->x < r->logical_min_x) r->logical_min_x = logical->x;
    if (logical->x > r->logical_max_x) r->logical_max_x = logical->x;
    if (logical->y < r->logical_min_y) r->logical_min_y = logical->y;
    if (logical->y > r->logical_max_y) r->logical_max_y = logical->y;
    r->raw_sum_x += raw->raw_x;
    r->raw_sum_y += raw->raw_y;
    r->logical_sum_x += logical->x;
    r->logical_sum_y += logical->y;
    r->count++;
}

static void evaluate(corner_result_t *r, corner_id_t corner) {
    const uint16_t average_x = (uint16_t) ((r->logical_sum_x + r->count / 2) / r->count);
    const uint16_t average_y = (uint16_t) ((r->logical_sum_y + r->count / 2) / r->count);
    r->error_x = (int32_t) average_x - EXPECTED_X[corner];
    r->error_y = (int32_t) average_y - EXPECTED_Y[corner];
    r->abs_error_x = (uint16_t) (r->error_x < 0 ? -r->error_x : r->error_x);
    r->abs_error_y = (uint16_t) (r->error_y < 0 ? -r->error_y : r->error_y);
    r->pass = r->abs_error_x <= ACCEPTANCE_TOLERANCE &&
              r->abs_error_y <= ACCEPTANCE_TOLERANCE;
    if (!r->pass) r->out_of_tolerance_attempts++;
}

static void log_attempt(const corner_result_t *r, corner_id_t corner) {
    const uint64_t raw_avg_x = (r->raw_sum_x + r->count / 2) / r->count;
    const uint64_t raw_avg_y = (r->raw_sum_y + r->count / 2) / r->count;
    const uint64_t logical_avg_x = (r->logical_sum_x + r->count / 2) / r->count;
    const uint64_t logical_avg_y = (r->logical_sum_y + r->count / 2) / r->count;
    ESP_LOGI(TAG, "ATTEMPT_BEGIN corner=%s result=%s", CORNER_NAMES[corner], r->pass ? "PASS" : "RETRY");
    ESP_LOGI(TAG, "raw count=%u x_min=%u x_max=%u x_avg=%" PRIu64 " x_range=%u",
             r->count, r->raw_min_x, r->raw_max_x, raw_avg_x, r->raw_max_x - r->raw_min_x);
    ESP_LOGI(TAG, "raw count=%u y_min=%u y_max=%u y_avg=%" PRIu64 " y_range=%u",
             r->count, r->raw_min_y, r->raw_max_y, raw_avg_y, r->raw_max_y - r->raw_min_y);
    ESP_LOGI(TAG, "logical x_min=%u x_max=%u x_avg=%" PRIu64 " x_range=%u",
             r->logical_min_x, r->logical_max_x, logical_avg_x,
             r->logical_max_x - r->logical_min_x);
    ESP_LOGI(TAG, "logical y_min=%u y_max=%u y_avg=%" PRIu64 " y_range=%u",
             r->logical_min_y, r->logical_max_y, logical_avg_y,
             r->logical_max_y - r->logical_min_y);
    ESP_LOGI(TAG, "expected=(%u,%u) error=(%" PRId32 ",%" PRId32 ") abs_error=(%u,%u)",
             EXPECTED_X[corner], EXPECTED_Y[corner], r->error_x, r->error_y,
             r->abs_error_x, r->abs_error_y);
    ESP_LOGI(TAG, "qualification_ms=%" PRIu32 " collection_ms=%" PRIu32
             " release_ms=%" PRIu32 " rejected=%" PRIu32 " out_of_tolerance=%" PRIu32
             " read_errors=%" PRIu32,
             r->qualification_ms, r->collection_ms, r->release_ms,
             r->rejected_attempts, r->out_of_tolerance_attempts, r->read_errors);
    ESP_LOGI(TAG, "ATTEMPT_END corner=%s result=%s", CORNER_NAMES[corner], r->pass ? "PASS" : "RETRY");
}

static void reject_short_attempt(test_context_t *test) {
    corner_result_t *r = &test->results[test->corner];
    r->rejected_attempts++;
    clear_attempt(r);
    test->completed_attempt = false;
    test->release_seen = false;
    test->consecutive_release = 0;
    test->state = STATE_WAIT_RELEASE;
    ESP_LOGW(TAG, "%s short attempt rejected; samples cleared", CORNER_NAMES[test->corner]);
    ui_short_retry();
}

static esp_err_t poll(test_context_t *test, bsp_cyd_raw_touch_sample_t *sample) {
    const esp_err_t err = bsp_cyd_raw_touch_validation_read(sample);
    if (err == ESP_OK) {
        test->consecutive_errors = 0;
    } else {
        test->consecutive_errors++;
        if (test->state == STATE_INITIAL_OBSERVATION) test->initial_errors++;
        else test->results[test->corner].read_errors++;
        ESP_LOGE(TAG, "Raw touch read failed: %s", esp_err_to_name(err));
    }
    return err;
}

static void log_metadata(const esp_app_desc_t *app) {
    ESP_LOGI(TAG, "TEST_METADATA_BEGIN");
    ESP_LOGI(TAG, "Firmware: %s %s", app->project_name, app->version);
    ESP_LOGI(TAG, "Sequence version: %s; built: %s %s", TEST_SEQUENCE_VERSION, app->date, app->time);
    ESP_LOGI(TAG, "ESP-IDF: %s; reset reason: %d", esp_get_idf_version(), esp_reset_reason());
    ESP_LOGI(TAG, "Orientation: portrait; logical resolution: %dx%d", LOGICAL_WIDTH, LOGICAL_HEIGHT);
    ESP_LOGI(TAG, "Calibration: x_left=%u x_right=%u y_top=%u y_bottom=%u",
             CALIBRATION.raw_x_at_logical_left, CALIBRATION.raw_x_at_logical_right,
             CALIBRATION.raw_y_at_logical_top, CALIBRATION.raw_y_at_logical_bottom);
    ESP_LOGI(TAG, "Policy: controlled inset extrapolation, integer nearest rounding, strict logical clamping");
    ESP_LOGI(TAG, "Tolerance: rectangular abs(error_x)<=%d and abs(error_y)<=%d",
             ACCEPTANCE_TOLERANCE, ACCEPTANCE_TOLERANCE);
    ESP_LOGI(TAG, "Targets: (18,18), (222,18), (18,302), (222,302)");
    ESP_LOGI(TAG, "Raw: driver-filtered/averaged 12-bit ADC before scaling, transforms, or calibration");
    ESP_LOGI(TAG, "Calibration is specific to this physical unit; production calibration remains inactive");
    ESP_LOGI(TAG, "TEST_METADATA_END");
}

void app_main(void) {
    const bsp_cyd_display_config_t display = {
        .width = LOGICAL_WIDTH, .height = LOGICAL_HEIGHT,
        .swap_xy = false, .mirror_x = true, .mirror_y = false,
    };
    test_context_t test = { .state = STATE_INITIAL_OBSERVATION };
    log_metadata(esp_app_get_description());
    if (!run_mapping_self_checks()) {
        ESP_LOGE(TAG, "Mapping self-check failed; hardware initialization aborted");
        return;
    }
    esp_err_t err = bsp_cyd_raw_touch_validation_init(&display, TEST_BRIGHTNESS_PERCENT);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Validation initialization failed: %s", esp_err_to_name(err));
        bsp_cyd_raw_touch_validation_deinit();
        return;
    }
    ui_create();

    uint32_t observation_count = 0;
    while (test.state != STATE_COMPLETE) {
        bsp_cyd_raw_touch_sample_t raw;
        err = poll(&test, &raw);
        const uint32_t timestamp = now_ms();
        if (test.consecutive_errors >= 10) {
            ESP_LOGE(TAG, "Controlled abort after 10 consecutive read errors");
            bsp_cyd_raw_touch_validation_deinit();
            return;
        }

        switch (test.state) {
        case STATE_INITIAL_OBSERVATION:
            observation_count++;
            if (err == ESP_OK && !raw.contact && !raw.coordinate_valid) {
                test.initial_no_contact++;
                test.consecutive_release++;
            } else if (err == ESP_OK) {
                test.initial_contact++;
                test.consecutive_release = 0;
            }
            ui_observation(observation_count);
            if (observation_count >= INITIAL_OBSERVATION_POLLS) {
                ESP_LOGI(TAG, "NO_CONTACT contact=false coordinate_valid=false count=%" PRIu32
                         " unexpected=%" PRIu32 " errors=%" PRIu32,
                         test.initial_no_contact, test.initial_contact, test.initial_errors);
                if (test.consecutive_release >= RELEASE_QUALIFY_POLLS) test.state = STATE_SHOW_TARGET;
                else { test.state = STATE_INITIAL_RELEASE; ui_initial_release(); }
            }
            break;
        case STATE_INITIAL_RELEASE:
            if (err == ESP_OK && !raw.contact && !raw.coordinate_valid) {
                if (++test.consecutive_release >= RELEASE_QUALIFY_POLLS) test.state = STATE_SHOW_TARGET;
            } else if (err == ESP_OK) test.consecutive_release = 0;
            break;
        case STATE_SHOW_TARGET:
            clear_attempt(&test.results[test.corner]);
            test.consecutive_contact = 0;
            test.consecutive_release = 0;
            test.completed_attempt = false;
            test.release_seen = false;
            test.target_shown_ms = timestamp;
            ui_show_target(test.corner);
            test.state = STATE_WAIT_CONTACT;
            break;
        case STATE_WAIT_CONTACT:
            if (err == ESP_OK && raw.contact && raw.coordinate_valid) {
                test.first_contact_ms = timestamp;
                test.consecutive_contact = 1;
                test.state = STATE_QUALIFY_CONTACT;
            }
            break;
        case STATE_QUALIFY_CONTACT:
            if (err != ESP_OK || !raw.contact || !raw.coordinate_valid) {
                reject_short_attempt(&test);
            } else if (++test.consecutive_contact >= CONTACT_QUALIFY_POLLS) {
                test.results[test.corner].qualification_ms = timestamp - test.first_contact_ms;
                test.collection_start_ms = timestamp;
                test.state = STATE_COLLECT;
                ui_collect(0);
            }
            break;
        case STATE_COLLECT:
            if (err != ESP_OK || !raw.contact || !raw.coordinate_valid) {
                reject_short_attempt(&test);
            } else {
                bsp_cyd_touch_point_t logical;
                err = bsp_cyd_touch_map_raw(&CALIBRATION, raw.raw_x, raw.raw_y, &logical);
                if (err != ESP_OK) {
                    ESP_LOGE(TAG, "Mapping failed unexpectedly: %s", esp_err_to_name(err));
                    bsp_cyd_raw_touch_validation_deinit();
                    return;
                }
                corner_result_t *r = &test.results[test.corner];
                add_sample(r, &raw, &logical);
                ui_collect(r->count);
                if (r->count == SAMPLES_PER_ATTEMPT) {
                    r->collection_ms = timestamp - test.collection_start_ms;
                    evaluate(r, test.corner);
                    test.attempt_complete_ms = timestamp;
                    test.completed_attempt = true;
                    test.release_seen = false;
                    test.consecutive_release = 0;
                    test.state = STATE_WAIT_RELEASE;
                    ui_evaluated(r);
                }
            }
            break;
        case STATE_WAIT_RELEASE:
            if (err == ESP_OK && !raw.contact && !raw.coordinate_valid) {
                if (!test.release_seen) {
                    test.release_seen = true;
                    test.first_release_ms = timestamp;
                }
                if (++test.consecutive_release >= RELEASE_QUALIFY_POLLS) {
                    corner_result_t *r = &test.results[test.corner];
                    if (test.completed_attempt) {
                        r->release_ms = test.first_release_ms - test.attempt_complete_ms;
                        log_attempt(r, test.corner);
                        if (r->pass) {
                            if (test.corner == CORNER_BOTTOM_RIGHT) test.state = STATE_COMPLETE;
                            else { test.corner++; test.state = STATE_SHOW_TARGET; }
                        } else {
                            clear_attempt(r);
                            test.state = STATE_SHOW_TARGET;
                        }
                    } else {
                        clear_attempt(r);
                        test.state = STATE_SHOW_TARGET;
                    }
                }
            } else if (err == ESP_OK) {
                test.release_seen = false;
                test.consecutive_release = 0;
            }
            break;
        case STATE_COMPLETE:
            break;
        }
        if (test.state != STATE_COMPLETE) vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
    }

    ESP_LOGI(TAG, "CALIBRATED_SUMMARY_BEGIN");
    for (corner_id_t corner = 0; corner < CORNER_COUNT; ++corner) log_attempt(&test.results[corner], corner);
    ESP_LOGI(TAG, "All four corners PASS within +/- %d pixels; no whole-surface claim is made",
             ACCEPTANCE_TOLERANCE);
    ESP_LOGI(TAG, "CALIBRATED_SUMMARY_END; runtime retained; reset to repeat");
    ui_complete();
    while (true) vTaskDelay(portMAX_DELAY);
}
