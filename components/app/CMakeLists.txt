idf_component_register(
    SRCS "app_controller.c"
    INCLUDE_DIRS "include"
    REQUIRES audio domain diagnostics drivers storage platform freertos
)
