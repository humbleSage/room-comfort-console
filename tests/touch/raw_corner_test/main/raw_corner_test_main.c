#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>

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
#error "raw_corner_test requires CONFIG_XPT2046_CONVERT_ADC_TO_COORDS=n"
#endif

#define TEST_SEQUENCE_VERSION       "1"
#define TEST_BRIGHTNESS_PERCENT     70
#define CORNER_COUNT                4
#define SAMPLES_PER_CORNER          25
#define POLL_INTERVAL_MS            40
#define CONTACT_QUALIFY_POLLS       3
#define RELEASE_QUALIFY_POLLS       3
#define INITIAL_OBSERVATION_POLLS   50
#define LOGICAL_WIDTH               240
#define LOGICAL_HEIGHT              320
#define TARGET_SIZE                 30
#define TARGET_CENTER_INSET         18
#define TARGET_VISIBLE_MARGIN       3
#define TARGET_LEFT_X               TARGET_VISIBLE_MARGIN
#define TARGET_RIGHT_X              (LOGICAL_WIDTH - TARGET_VISIBLE_MARGIN - TARGET_SIZE)
#define TARGET_TOP_Y                TARGET_VISIBLE_MARGIN
#define TARGET_BOTTOM_Y             (LOGICAL_HEIGHT - TARGET_VISIBLE_MARGIN - TARGET_SIZE)
#define TARGET_CENTER_MARKER_SIZE   6
#define STATUS_TEXT_WIDTH           160
#define STATUS_TEXT_X               ((LOGICAL_WIDTH - STATUS_TEXT_WIDTH) / 2)
#define STATUS_TITLE_Y              116
#define STATUS_INSTRUCTION_Y        152
#define STATUS_PROGRESS_Y           198

_Static_assert(TARGET_SIZE + (2 * TARGET_VISIBLE_MARGIN) <= LOGICAL_WIDTH,
               "Target must fit within logical display width");
_Static_assert(TARGET_SIZE + (2 * TARGET_VISIBLE_MARGIN) <= LOGICAL_HEIGHT,
               "Target must fit within logical display height");
_Static_assert(TARGET_LEFT_X + TARGET_SIZE <= LOGICAL_WIDTH,
               "Left target must fit within logical display");
_Static_assert(TARGET_RIGHT_X >= 0 && TARGET_RIGHT_X + TARGET_SIZE <= LOGICAL_WIDTH,
               "Right target must fit within logical display");
_Static_assert(TARGET_TOP_Y + TARGET_SIZE <= LOGICAL_HEIGHT,
               "Top target must fit within logical display");
_Static_assert(TARGET_BOTTOM_Y >= 0 && TARGET_BOTTOM_Y + TARGET_SIZE <= LOGICAL_HEIGHT,
               "Bottom target must fit within logical display");
_Static_assert(TARGET_LEFT_X + (TARGET_SIZE / 2) == TARGET_CENTER_INSET,
               "Left target center inset must match configured inset");
_Static_assert(LOGICAL_WIDTH - (TARGET_RIGHT_X + (TARGET_SIZE / 2)) == TARGET_CENTER_INSET,
               "Horizontal opposite-edge target insets must be symmetric");
_Static_assert(TARGET_TOP_Y + (TARGET_SIZE / 2) == TARGET_CENTER_INSET,
               "Top target center inset must match configured inset");
_Static_assert(LOGICAL_HEIGHT - (TARGET_BOTTOM_Y + (TARGET_SIZE / 2)) == TARGET_CENTER_INSET,
               "Vertical opposite-edge target insets must be symmetric");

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
    uint16_t x[SAMPLES_PER_CORNER];
    uint16_t y[SAMPLES_PER_CORNER];
    uint8_t sample_count;
    uint16_t min_x;
    uint16_t max_x;
    uint32_t sum_x;
    uint16_t min_y;
    uint16_t max_y;
    uint32_t sum_y;
    uint32_t qualification_ms;
    uint32_t collection_ms;
    uint32_t release_ms;
    uint32_t rejected_attempts;
    uint32_t read_errors;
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
    bool accepted_attempt;
    bool release_seen;
    uint32_t target_shown_ms;
    uint32_t first_contact_ms;
    uint32_t collection_start_ms;
    uint32_t accepted_ms;
    uint32_t first_release_ms;
} test_context_t;

static const char *TAG = "raw_corner_test";
static const char *const s_corner_names[CORNER_COUNT] = {
    "TOP-LEFT", "TOP-RIGHT", "BOTTOM-LEFT", "BOTTOM-RIGHT"
};
static lv_obj_t *s_target;
static lv_obj_t *s_title;
static lv_obj_t *s_instruction;
static lv_obj_t *s_progress;

static uint32_t now_ms(void) {
    return (uint32_t) (xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/* All functions named ui_* acquire the BSP LVGL lock internally. */
static void ui_create(void) {
    bsp_cyd_lock();
    lv_obj_t *screen = lv_screen_active();
    lv_obj_clean(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x102030), LV_PART_MAIN);

    s_title = lv_label_create(screen);
    lv_obj_set_width(s_title, STATUS_TEXT_WIDTH);
    lv_obj_set_style_text_align(s_title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_title, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_pos(s_title, STATUS_TEXT_X, STATUS_TITLE_Y);

    s_instruction = lv_label_create(screen);
    lv_obj_set_width(s_instruction, STATUS_TEXT_WIDTH);
    lv_obj_set_style_text_align(s_instruction, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_instruction, lv_color_hex(0x80FFFF), LV_PART_MAIN);
    lv_obj_set_pos(s_instruction, STATUS_TEXT_X, STATUS_INSTRUCTION_Y);

    s_progress = lv_label_create(screen);
    lv_obj_set_width(s_progress, STATUS_TEXT_WIDTH);
    lv_obj_set_style_text_align(s_progress, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(s_progress, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_pos(s_progress, STATUS_TEXT_X, STATUS_PROGRESS_Y);

    s_target = lv_obj_create(screen);
    lv_obj_set_size(s_target, TARGET_SIZE, TARGET_SIZE);
    lv_obj_set_style_radius(s_target, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0xFF3030), LV_PART_MAIN);
    lv_obj_set_style_border_color(s_target, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(s_target, 3, LV_PART_MAIN);
    lv_obj_clear_flag(s_target, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_target, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *center_marker = lv_obj_create(s_target);
    lv_obj_set_size(center_marker, TARGET_CENTER_MARKER_SIZE, TARGET_CENTER_MARKER_SIZE);
    lv_obj_set_style_radius(center_marker, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(center_marker, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_border_width(center_marker, 0, LV_PART_MAIN);
    lv_obj_clear_flag(center_marker, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_center(center_marker);

    lv_label_set_text(s_title, "Raw touch validation");
    lv_label_set_text(s_instruction, "Leave the screen untouched");
    lv_label_set_text(s_progress, "Observing no-contact: 0/50");
    bsp_cyd_unlock();
}

static void ui_initial_progress(uint32_t poll) {
    bsp_cyd_lock();
    lv_label_set_text_fmt(s_progress, "Observing no-contact: %" PRIu32 "/%d",
                          poll, INITIAL_OBSERVATION_POLLS);
    bsp_cyd_unlock();
}

static void ui_wait_initial_release(void) {
    bsp_cyd_lock();
    lv_label_set_text(s_instruction, "Release screen fully to begin");
    lv_label_set_text(s_progress, "Waiting for stable no-contact");
    bsp_cyd_unlock();
}

static void ui_show_target(corner_id_t corner) {
    static const int16_t target_x[CORNER_COUNT] = {
        TARGET_LEFT_X, TARGET_RIGHT_X, TARGET_LEFT_X, TARGET_RIGHT_X
    };
    static const int16_t target_y[CORNER_COUNT] = {
        TARGET_TOP_Y, TARGET_TOP_Y, TARGET_BOTTOM_Y, TARGET_BOTTOM_Y
    };
    bsp_cyd_lock();
    lv_obj_set_pos(s_target, target_x[corner], target_y[corner]);
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0xFF3030), LV_PART_MAIN);
    lv_obj_clear_flag(s_target, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text_fmt(s_title, "%s  (%d/4)", s_corner_names[corner], corner + 1);
    lv_label_set_text(s_instruction, "Press and hold the target");
    lv_label_set_text_fmt(s_progress, "Samples: 0/%d", SAMPLES_PER_CORNER);
    bsp_cyd_unlock();
}

static void ui_collecting(uint8_t count) {
    bsp_cyd_lock();
    lv_label_set_text(s_instruction, "Hold steady...");
    lv_label_set_text_fmt(s_progress, "Samples: %u/%d", count, SAMPLES_PER_CORNER);
    bsp_cyd_unlock();
}

static void ui_retry(void) {
    bsp_cyd_lock();
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0xFFB000), LV_PART_MAIN);
    lv_label_set_text(s_instruction, "Released too soon\nRelease fully, then retry");
    lv_label_set_text(s_progress, "Attempt rejected; samples cleared");
    bsp_cyd_unlock();
}

static void ui_accepted(void) {
    bsp_cyd_lock();
    lv_obj_set_style_bg_color(s_target, lv_color_hex(0x20D060), LV_PART_MAIN);
    lv_label_set_text(s_instruction, "Corner accepted\nRelease fully");
    lv_label_set_text_fmt(s_progress, "%d samples recorded", SAMPLES_PER_CORNER);
    bsp_cyd_unlock();
}

static void ui_complete(void) {
    bsp_cyd_lock();
    lv_obj_add_flag(s_target, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_title, "RAW TOUCH TEST COMPLETE");
    lv_label_set_text(s_instruction, "Four corners recorded\nReset board to repeat");
    lv_label_set_text(s_progress, "Review serial log and operator response");
    bsp_cyd_unlock();
}

static void clear_attempt(corner_result_t *result) {
    result->sample_count = 0;
    result->min_x = UINT16_MAX;
    result->max_x = 0;
    result->sum_x = 0;
    result->min_y = UINT16_MAX;
    result->max_y = 0;
    result->sum_y = 0;
    result->qualification_ms = 0;
    result->collection_ms = 0;
    result->release_ms = 0;
}

static void add_sample(corner_result_t *result,
                       const bsp_cyd_raw_touch_sample_t *sample) {
    const uint8_t index = result->sample_count;
    result->x[index] = sample->raw_x;
    result->y[index] = sample->raw_y;
    if (sample->raw_x < result->min_x) result->min_x = sample->raw_x;
    if (sample->raw_x > result->max_x) result->max_x = sample->raw_x;
    if (sample->raw_y < result->min_y) result->min_y = sample->raw_y;
    if (sample->raw_y > result->max_y) result->max_y = sample->raw_y;
    result->sum_x += sample->raw_x;
    result->sum_y += sample->raw_y;
    result->sample_count++;
}

static void log_corner(const test_context_t *test, corner_id_t corner) {
    const corner_result_t *r = &test->results[corner];
    ESP_LOGI(TAG, "CORNER_RESULT_BEGIN name=%s index=%d", s_corner_names[corner], corner + 1);
    ESP_LOGI(TAG, "samples=%u x_min=%u x_max=%u x_avg=%" PRIu32 " x_range=%u",
             r->sample_count, r->min_x, r->max_x,
             r->sum_x / r->sample_count, r->max_x - r->min_x);
    ESP_LOGI(TAG, "samples=%u y_min=%u y_max=%u y_avg=%" PRIu32 " y_range=%u",
             r->sample_count, r->min_y, r->max_y,
             r->sum_y / r->sample_count, r->max_y - r->min_y);
    ESP_LOGI(TAG, "qualification_ms=%" PRIu32 " collection_ms=%" PRIu32
             " release_ms=%" PRIu32 " rejected_attempts=%" PRIu32
             " read_errors=%" PRIu32,
             r->qualification_ms, r->collection_ms, r->release_ms,
             r->rejected_attempts, r->read_errors);
    ESP_LOGI(TAG, "CORNER_RESULT_END name=%s", s_corner_names[corner]);
}

static void reject_attempt(test_context_t *test) {
    corner_result_t *result = &test->results[test->corner];
    result->rejected_attempts++;
    clear_attempt(result);
    test->accepted_attempt = false;
    test->release_seen = false;
    test->consecutive_release = 0;
    test->state = STATE_WAIT_RELEASE;
    ESP_LOGW(TAG, "%s attempt rejected; separate presses will not be combined",
             s_corner_names[test->corner]);
    ui_retry();
}

static esp_err_t poll_sample(test_context_t *test,
                             bsp_cyd_raw_touch_sample_t *sample) {
    esp_err_t err = bsp_cyd_raw_touch_validation_read(sample);
    if (err != ESP_OK) {
        test->consecutive_errors++;
        if (test->state != STATE_INITIAL_OBSERVATION && test->corner < CORNER_COUNT) {
            test->results[test->corner].read_errors++;
        } else {
            test->initial_errors++;
        }
        ESP_LOGE(TAG, "Touch read error: %s", esp_err_to_name(err));
    } else {
        test->consecutive_errors = 0;
    }
    return err;
}

static void log_metadata(const bsp_cyd_display_config_t *config) {
    const esp_app_desc_t *app = esp_app_get_description();
    ESP_LOGI(TAG, "TEST_METADATA_BEGIN");
    ESP_LOGI(TAG, "Test: Room Comfort Console raw four-corner touch validation");
    ESP_LOGI(TAG, "Sequence version: %s", TEST_SEQUENCE_VERSION);
    ESP_LOGI(TAG, "Firmware: %s %s", app->project_name, app->version);
    ESP_LOGI(TAG, "Built: %s %s", app->date, app->time);
    ESP_LOGI(TAG, "ESP-IDF: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "Reset reason: %d", esp_reset_reason());
    ESP_LOGI(TAG, "Display controller: ILI9341");
    ESP_LOGI(TAG, "Touch controller: XPT2046");
    ESP_LOGI(TAG, "Orientation: portrait; logical resolution: %dx%d", config->width, config->height);
    ESP_LOGI(TAG, "Display transform: swap_xy=%d mirror_x=%d mirror_y=%d",
             config->swap_xy, config->mirror_x, config->mirror_y);
    ESP_LOGI(TAG, "Raw definition: driver-filtered and driver-averaged 12-bit ADC; no scaling/swap/mirror/calibration");
    ESP_LOGI(TAG, "Samples/corner=%d poll_ms=%d contact_polls=%d release_polls=%d initial_ms=%d",
             SAMPLES_PER_CORNER, POLL_INTERVAL_MS, CONTACT_QUALIFY_POLLS,
             RELEASE_QUALIFY_POLLS, INITIAL_OBSERVATION_POLLS * POLL_INTERVAL_MS);
    ESP_LOGI(TAG, "Target order: TOP-LEFT, TOP-RIGHT, BOTTOM-LEFT, BOTTOM-RIGHT");
    ESP_LOGI(TAG, "TEST_METADATA_END");
}

static void log_summary(const test_context_t *test) {
    ESP_LOGI(TAG, "RAW_TOUCH_SUMMARY_BEGIN");
    ESP_LOGI(TAG, "Initial no-contact: contact=false coordinate_valid=false reports=%" PRIu32,
             test->initial_no_contact);
    ESP_LOGI(TAG, "Initial unexpected contact reports=%" PRIu32 " read_errors=%" PRIu32,
             test->initial_contact, test->initial_errors);
    ESP_LOGI(TAG, "No stale coordinate was interpreted as valid when coordinate_valid=false");
    for (corner_id_t corner = 0; corner < CORNER_COUNT; ++corner) {
        log_corner(test, corner);
    }
    ESP_LOGI(TAG, "Responsiveness evidence is timing under a %d ms poll policy, not automatic UI acceptance",
             POLL_INTERVAL_MS);
    ESP_LOGI(TAG, "Operator responsiveness assessment required: PASS or FAIL");
    ESP_LOGI(TAG, "Results are raw measurements, not calibration values");
    ESP_LOGI(TAG, "Successful runtime intentionally retained; reset board to repeat");
    ESP_LOGI(TAG, "RAW_TOUCH_SUMMARY_END");
}

void app_main(void) {
    const bsp_cyd_display_config_t config = {
        .width = 240,
        .height = 320,
        .swap_xy = false,
        .mirror_x = true,
        .mirror_y = false,
    };
    test_context_t test = { .state = STATE_INITIAL_OBSERVATION };

    log_metadata(&config);
    esp_err_t err = bsp_cyd_raw_touch_validation_init(&config, TEST_BRIGHTNESS_PERCENT);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Validation initialization failed: %s", esp_err_to_name(err));
        bsp_cyd_raw_touch_validation_deinit();
        return;
    }
    ui_create();

    uint32_t observation_polls = 0;
    while (test.state != STATE_COMPLETE) {
        bsp_cyd_raw_touch_sample_t sample;
        err = poll_sample(&test, &sample);
        const uint32_t timestamp = now_ms();

        if (test.consecutive_errors >= 10) {
            ESP_LOGE(TAG, "Controlled abort after 10 consecutive touch read errors");
            bsp_cyd_raw_touch_validation_deinit();
            return;
        }

        switch (test.state) {
        case STATE_INITIAL_OBSERVATION:
            observation_polls++;
            if (err == ESP_OK && !sample.contact && !sample.coordinate_valid) {
                test.initial_no_contact++;
                test.consecutive_release++;
            } else if (err == ESP_OK) {
                test.initial_contact++;
                test.consecutive_release = 0;
            }
            ui_initial_progress(observation_polls);
            if (observation_polls >= INITIAL_OBSERVATION_POLLS) {
                ESP_LOGI(TAG, "NO_CONTACT_OBSERVATION contact=false coordinate_valid=false count=%" PRIu32
                         " unexpected_contact=%" PRIu32 " errors=%" PRIu32,
                         test.initial_no_contact, test.initial_contact, test.initial_errors);
                ESP_LOGI(TAG, "Coordinates are invalid during no-contact; no stale value is consumed");
                if (test.consecutive_release >= RELEASE_QUALIFY_POLLS) {
                    test.state = STATE_SHOW_TARGET;
                } else {
                    test.state = STATE_INITIAL_RELEASE;
                    ui_wait_initial_release();
                }
            }
            break;

        case STATE_INITIAL_RELEASE:
            if (err == ESP_OK && !sample.contact && !sample.coordinate_valid) {
                test.consecutive_release++;
                if (test.consecutive_release >= RELEASE_QUALIFY_POLLS) {
                    test.state = STATE_SHOW_TARGET;
                }
            } else if (err == ESP_OK) {
                test.consecutive_release = 0;
            }
            break;

        case STATE_SHOW_TARGET:
            clear_attempt(&test.results[test.corner]);
            test.consecutive_contact = 0;
            test.consecutive_release = 0;
            test.accepted_attempt = false;
            test.release_seen = false;
            test.target_shown_ms = timestamp;
            ui_show_target(test.corner);
            test.state = STATE_WAIT_CONTACT;
            break;

        case STATE_WAIT_CONTACT:
            if (err == ESP_OK && sample.contact && sample.coordinate_valid) {
                test.first_contact_ms = timestamp;
                test.consecutive_contact = 1;
                ESP_LOGI(TAG, "%s contact detected after %" PRIu32 " ms under %d ms polling",
                         s_corner_names[test.corner], timestamp - test.target_shown_ms, POLL_INTERVAL_MS);
                test.state = STATE_QUALIFY_CONTACT;
            }
            break;

        case STATE_QUALIFY_CONTACT:
            if (err != ESP_OK) {
                reject_attempt(&test);
            } else if (sample.contact && sample.coordinate_valid) {
                test.consecutive_contact++;
                if (test.consecutive_contact >= CONTACT_QUALIFY_POLLS) {
                    test.results[test.corner].qualification_ms = timestamp - test.first_contact_ms;
                    test.collection_start_ms = timestamp;
                    test.state = STATE_COLLECT;
                    ui_collecting(0);
                }
            } else {
                reject_attempt(&test);
            }
            break;

        case STATE_COLLECT:
            if (err != ESP_OK || !sample.contact || !sample.coordinate_valid) {
                reject_attempt(&test);
            } else {
                corner_result_t *result = &test.results[test.corner];
                add_sample(result, &sample);
                ui_collecting(result->sample_count);
                if (result->sample_count == SAMPLES_PER_CORNER) {
                    result->collection_ms = timestamp - test.collection_start_ms;
                    test.accepted_ms = timestamp;
                    test.accepted_attempt = true;
                    test.release_seen = false;
                    test.consecutive_release = 0;
                    test.state = STATE_WAIT_RELEASE;
                    ui_accepted();
                }
            }
            break;

        case STATE_WAIT_RELEASE:
            if (err == ESP_OK && !sample.contact && !sample.coordinate_valid) {
                if (!test.release_seen) {
                    test.release_seen = true;
                    test.first_release_ms = timestamp;
                    ESP_LOGI(TAG, "%s release: contact=false coordinate_valid=false",
                             s_corner_names[test.corner]);
                }
                test.consecutive_release++;
                if (test.consecutive_release >= RELEASE_QUALIFY_POLLS) {
                    if (test.accepted_attempt) {
                        corner_result_t *result = &test.results[test.corner];
                        result->release_ms = test.first_release_ms - test.accepted_ms;
                        ESP_LOGI(TAG, "%s release detected in %" PRIu32
                                 " ms; stable release qualified in %" PRIu32
                                 " ms; last valid coordinate not reused",
                                 s_corner_names[test.corner], result->release_ms,
                                 timestamp - test.first_release_ms);
                        log_corner(&test, test.corner);
                        if (test.corner == CORNER_BOTTOM_RIGHT) {
                            test.state = STATE_COMPLETE;
                        } else {
                            test.corner++;
                            test.state = STATE_SHOW_TARGET;
                        }
                    } else {
                        clear_attempt(&test.results[test.corner]);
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

        if (test.state != STATE_COMPLETE) {
            vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
        }
    }

    log_summary(&test);
    ui_complete();
    while (true) {
        vTaskDelay(portMAX_DELAY);
    }
}
