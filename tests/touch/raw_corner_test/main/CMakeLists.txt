idf_component_register(
    SRCS "raw_corner_test_main.c"
    INCLUDE_DIRS "."
    REQUIRES
        bsp_cyd
        esp_app_format
        esp_system
        lvgl
)
