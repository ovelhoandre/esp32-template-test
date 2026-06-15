#pragma once

void test_esp_log(const char *tag, const char *format, ...);

#define ESP_LOGE(tag, format, ...) test_esp_log((tag), (format), ##__VA_ARGS__)
#define ESP_LOGW(tag, format, ...) test_esp_log((tag), (format), ##__VA_ARGS__)
#define ESP_LOGI(tag, format, ...) test_esp_log((tag), (format), ##__VA_ARGS__)
#define ESP_LOGD(tag, format, ...) test_esp_log((tag), (format), ##__VA_ARGS__)
#define ESP_LOGV(tag, format, ...) test_esp_log((tag), (format), ##__VA_ARGS__)
