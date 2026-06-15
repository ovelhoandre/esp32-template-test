idf_component_register(
    SRCS "audio_assets.c"
    INCLUDE_DIRS "include"
    REQUIRES fatfs vfs diagnostics domain platform
)
