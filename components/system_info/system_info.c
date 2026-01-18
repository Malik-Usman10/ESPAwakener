/**
 * @file system_info.c
 * @brief System Information Module Implementation
 * 
 * Implements system information retrieval using ESP-IDF APIs.
 */

#include "system_info.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "system_info";

/* Firmware version - defined in app_config.h but duplicated here for independence */
#define FIRMWARE_VERSION "1.0.0"

/*******************************************************************************
 * Private Functions
 ******************************************************************************/

/**
 * @brief Get chip model name string
 */
static void get_chip_model_name(esp_chip_model_t model, char *buffer, size_t size)
{
    const char *name;
    switch (model) {
        case CHIP_ESP32:
            name = "ESP32";
            break;
        case CHIP_ESP32S2:
            name = "ESP32-S2";
            break;
        case CHIP_ESP32S3:
            name = "ESP32-S3";
            break;
        case CHIP_ESP32C3:
            name = "ESP32-C3";
            break;
        case CHIP_ESP32C2:
            name = "ESP32-C2";
            break;
        case CHIP_ESP32C6:
            name = "ESP32-C6";
            break;
        case CHIP_ESP32H2:
            name = "ESP32-H2";
            break;
        default:
            name = "Unknown";
            break;
    }
    strncpy(buffer, name, size - 1);
    buffer[size - 1] = '\0';
}

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

esp_err_t system_get_info(system_info_t *info)
{
    if (info == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Get chip information */
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    
    get_chip_model_name(chip_info.model, info->chip_model, sizeof(info->chip_model));
    info->cores = chip_info.cores;

    /* Get flash size */
    uint32_t flash_size;
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        info->flash_size = flash_size;
    } else {
        info->flash_size = 0;
    }

    /* Get heap information */
    info->free_heap = esp_get_free_heap_size();
    info->min_free_heap = esp_get_minimum_free_heap_size();

    /* Get uptime */
    info->uptime_seconds = system_get_uptime();

    /* Set firmware version */
    strncpy(info->firmware_version, FIRMWARE_VERSION, sizeof(info->firmware_version) - 1);
    info->firmware_version[sizeof(info->firmware_version) - 1] = '\0';

    ESP_LOGD(TAG, "System info: %s, %d cores, %lu bytes flash, %lu bytes free heap",
             info->chip_model, info->cores, 
             (unsigned long)info->flash_size, 
             (unsigned long)info->free_heap);

    return ESP_OK;
}

uint32_t system_get_uptime(void)
{
    /* esp_timer_get_time() returns microseconds since boot */
    int64_t uptime_us = esp_timer_get_time();
    return (uint32_t)(uptime_us / 1000000);
}

esp_err_t system_format_uptime(uint32_t seconds, char *buffer, size_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t days = seconds / 86400;
    uint32_t hours = (seconds % 86400) / 3600;
    uint32_t minutes = (seconds % 3600) / 60;
    uint32_t secs = seconds % 60;

    int written;
    if (days > 0) {
        written = snprintf(buffer, buffer_size, "%lud %luh %lum %lus",
                          (unsigned long)days, (unsigned long)hours,
                          (unsigned long)minutes, (unsigned long)secs);
    } else if (hours > 0) {
        written = snprintf(buffer, buffer_size, "%luh %lum %lus",
                          (unsigned long)hours, (unsigned long)minutes,
                          (unsigned long)secs);
    } else if (minutes > 0) {
        written = snprintf(buffer, buffer_size, "%lum %lus",
                          (unsigned long)minutes, (unsigned long)secs);
    } else {
        written = snprintf(buffer, buffer_size, "%lus", (unsigned long)secs);
    }

    if (written < 0 || (size_t)written >= buffer_size) {
        buffer[buffer_size - 1] = '\0';
        return ESP_ERR_INVALID_SIZE;
    }

    return ESP_OK;
}

void system_reboot(void)
{
    ESP_LOGI(TAG, "Rebooting in 1 second...");
    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();
    /* This function does not return */
}

const char* system_get_version(void)
{
    return FIRMWARE_VERSION;
}
