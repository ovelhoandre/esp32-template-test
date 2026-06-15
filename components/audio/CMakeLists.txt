idf_component_register(
    SRCS "audio_player.c"
    INCLUDE_DIRS "include"
    REQUIRES audio_pipeline audio_stream esp-adf-libs platform diagnostics storage domain drivers
)
