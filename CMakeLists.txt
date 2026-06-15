cmake_minimum_required(VERSION 3.16)

# ESP-ADF extends the ESP-IDF build system when ADF_PATH is configured.
# Keep it optional at bootstrap time so the project can still be inspected with
# ESP-IDF alone before audio hardware decisions are made.
if(DEFINED ENV{ADF_PATH} AND NOT "$ENV{ADF_PATH}" STREQUAL "")
    if(EXISTS "$ENV{ADF_PATH}/CMakeLists.txt")
        include($ENV{ADF_PATH}/CMakeLists.txt)
    else()
        message(FATAL_ERROR "ADF_PATH is set but $ENV{ADF_PATH}/CMakeLists.txt was not found")
    endif()
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32-dp-indedu)

fatfs_create_spiflash_image(audio "${CMAKE_CURRENT_LIST_DIR}/audio" FLASH_IN_PROJECT)
