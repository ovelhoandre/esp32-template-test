#pragma once

#include "esp_err.h"

#define ESP_RETURN_ON_FALSE(condition, err_code, tag, format, ...) \
    do { \
        (void)(tag); \
        if (!(condition)) { \
            return (err_code); \
        } \
    } while (0)

#define ESP_RETURN_ON_ERROR(expression, tag, format, ...) \
    do { \
        (void)(tag); \
        esp_err_t _err_rc = (expression); \
        if (_err_rc != ESP_OK) { \
            return _err_rc; \
        } \
    } while (0)
