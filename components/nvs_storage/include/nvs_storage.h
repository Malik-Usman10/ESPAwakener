/**
 * @file nvs_storage.h
 * @brief NVS Storage Module Interface
 * 
 * This module provides abstraction for persistent storage operations
 * using ESP-IDF's Non-Volatile Storage (NVS) library.
 */

#ifndef NVS_STORAGE_H
#define NVS_STORAGE_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Initialization
 ******************************************************************************/

/**
 * @brief Initialize NVS storage
 * 
 * Initializes the NVS flash partition. If the partition is corrupted or
 * has incompatible version, it will be erased and reinitialized.
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t nvs_storage_init(void);

/*******************************************************************************
 * Wi-Fi Credentials Storage
 ******************************************************************************/

/**
 * @brief Save Wi-Fi station credentials to NVS
 * 
 * @param ssid Wi-Fi SSID (max 32 characters)
 * @param password Wi-Fi password (max 64 characters)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t nvs_save_wifi_credentials(const char *ssid, const char *password);

/**
 * @brief Load Wi-Fi station credentials from NVS
 * 
 * @param ssid Buffer to store SSID (must be at least 33 bytes)
 * @param password Buffer to store password (must be at least 65 bytes)
 * @return ESP_OK on success, ESP_ERR_NVS_NOT_FOUND if not set
 */
esp_err_t nvs_load_wifi_credentials(char *ssid, char *password);

/**
 * @brief Check if Wi-Fi credentials are stored
 * 
 * @return true if credentials exist, false otherwise
 */
bool nvs_has_wifi_credentials(void);

/*******************************************************************************
 * Access Point Configuration Storage
 ******************************************************************************/

/**
 * @brief Save Access Point configuration to NVS
 * 
 * @param ssid AP SSID (max 32 characters)
 * @param password AP password (min 8, max 64 characters)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t nvs_save_ap_config(const char *ssid, const char *password);

/**
 * @brief Load Access Point configuration from NVS
 * 
 * @param ssid Buffer to store SSID (must be at least 33 bytes)
 * @param password Buffer to store password (must be at least 65 bytes)
 * @return ESP_OK on success, ESP_ERR_NVS_NOT_FOUND if not set
 */
esp_err_t nvs_load_ap_config(char *ssid, char *password);

/*******************************************************************************
 * WoL Device Storage
 ******************************************************************************/

/* Forward declaration - actual struct defined in wol_manager.h */
struct wol_device;
typedef struct wol_device wol_device_t;

/**
 * @brief Save WoL devices to NVS
 * 
 * Stores the device list as a JSON blob in NVS.
 * 
 * @param devices Array of WoL devices
 * @param count Number of devices in array
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t nvs_save_wol_devices(const wol_device_t *devices, int count);

/**
 * @brief Load WoL devices from NVS
 * 
 * @param devices Array to store loaded devices
 * @param count Pointer to store number of devices loaded
 * @return ESP_OK on success, ESP_ERR_NVS_NOT_FOUND if not set
 */
esp_err_t nvs_load_wol_devices(wol_device_t *devices, int *count);

#ifdef __cplusplus
}
#endif

#endif /* NVS_STORAGE_H */
