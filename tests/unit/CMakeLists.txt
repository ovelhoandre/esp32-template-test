cmake_minimum_required(VERSION 3.16)

project(dp_unit_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(dp_unit_tests
    test_main.c
    test_pg_selection.c
    test_playback_state.c
    test_audio_asset_policy.c
    test_diagnostics.c
    test_safe_boot.c
    test_app_controller_boot.c
    esp_stubs/esp_stubs.c
    ../../components/domain/pg_selection.c
    ../../components/domain/playback_state.c
    ../../components/diagnostics/diag.c
    ../../components/storage/audio_assets.c
)

target_include_directories(dp_unit_tests PRIVATE
    .
    esp_stubs
    ../../components/domain/include
    ../../components/diagnostics/include
    ../../components/storage/include
    ../../components/platform/include
)

target_compile_options(dp_unit_tests PRIVATE -Wall -Wextra -Werror)
