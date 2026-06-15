idf_component_register(
    SRCS "board_config.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_driver_i2c diagnostics
)
