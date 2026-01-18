/**
 * @file system_info.h
 * @brief System Information Module Interface
 * 
 * This module provides system information and control functions
 * for the ESP32, including chip info, memory stats, and uptime.
 */

#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Data Structures
 ******************************************************************************/

/**
 * @brief System information structure
 */
typedef struct {
    char chip_model[32];        /**< Chip model name (e.g., "ESP32-D0WDQ6") */
    uint8_t cores;              /**< Number of CPU cores */
    uint32_t flash_size;        /**< Flash size in bytes */
    uint32_t free_heap;         /**< Current free heap memory in bytes */
    uint32_t min_free_heap;     /**< Minimum free heap since boot */
    uint32_t uptime_seconds;    /**< Uptime in seconds */
    char firmware_version[16];  /**< Firmware version string */
} system_info_t;

/*******************************************************************************
 * Functions
 ******************************************************************************/

/**
 * @brief Get system information
 * 
 * Populates the system_info_t structure with current system data
 * retrieved from ESP-IDF system APIs.
 * 
 * @param info Pointer to system_info_t structure to populate
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if info is NULL
 */
esp_err_t system_get_info(system_info_t *info);

/**
 * @brief Get system uptime in seconds
 * 
 * @return Uptime in seconds since boot
 */
uint32_t system_get_uptime(void);

/**
 * @brief Format uptime as human-readable string
 * 
 * Formats uptime as "Xd Xh Xm Xs" or shorter variants.
 * 
 * @param seconds Uptime in seconds
 * @param buffer Buffer to store formatted string
 * @param buffer_size Size of buffer (recommended: 32 bytes)
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if buffer is NULL
 */
esp_err_t system_format_uptime(uint32_t seconds, char *buffer, size_t buffer_size);

/**
 * @brief Reboot the device
 * 
 * Triggers a software reset of the ESP32 after a short delay.
 * This function does not return.
 */
void system_reboot(void);

/**
 * @brief Get firmware version string
 * 
 * @return Pointer to static firmware version string
 */
const char* system_get_version(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_INFO_H */
