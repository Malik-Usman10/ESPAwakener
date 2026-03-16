/**
 * @file wifi_manager.h
 * @brief Wi-Fi Manager Module Interface
 * 
 * This module handles Wi-Fi station and access point configuration,
 * including scanning, connecting, and managing network state.
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "esp_err.h"
#include "esp_wifi_types.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Constants
 ******************************************************************************/

#define WIFI_SSID_MAX_LEN       32
#define WIFI_PASS_MAX_LEN       64
#define WIFI_SCAN_MAX_AP        20
#define WIFI_RECONNECT_DELAY_MS    5000
#define WIFI_AP_PASS_MIN_LEN    8

/*******************************************************************************
 * Data Structures
 ******************************************************************************/

/**
 * @brief Wi-Fi scan result for a single network
 */
typedef struct {
    char ssid[WIFI_SSID_MAX_LEN + 1];   /**< Network SSID */
    int8_t rssi;                         /**< Signal strength (dBm) */
    wifi_auth_mode_t authmode;           /**< Authentication mode */
    bool secure;                         /**< True if network requires password */
} wifi_scan_result_t;

/**
 * @brief Current Wi-Fi status
 */
typedef struct {
    wifi_mode_t mode;                    /**< Current Wi-Fi mode */
    bool sta_connected;                  /**< True if connected to AP */
    char sta_ip[16];                     /**< Station IP address */
    char sta_ssid[WIFI_SSID_MAX_LEN + 1]; /**< Connected SSID */
    char ap_ip[16];                      /**< AP IP address */
    char ap_ssid[WIFI_SSID_MAX_LEN + 1]; /**< AP SSID */
    uint8_t ap_clients;                  /**< Number of connected AP clients */
} wifi_status_t;

/**
 * @brief Wi-Fi connection error codes
 */
typedef enum {
    WIFI_ERR_NONE = 0,
    WIFI_ERR_SSID_NOT_FOUND,
    WIFI_ERR_WRONG_PASSWORD,
    WIFI_ERR_CONNECTION_TIMEOUT,
    WIFI_ERR_AP_REJECTED,
    WIFI_ERR_INTERNAL
} wifi_error_t;

/*******************************************************************************
 * Initialization
 ******************************************************************************/

/**
 * @brief Initialize Wi-Fi manager
 * 
 * Initializes the Wi-Fi subsystem, loads saved credentials from NVS,
 * and starts in AP+STA mode. If saved STA credentials exist, attempts
 * to connect automatically.
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t wifi_manager_init(void);

/*******************************************************************************
 * Station Mode Functions
 ******************************************************************************/

/**
 * @brief Scan for available Wi-Fi networks
 * 
 * Performs an active scan and returns list of discovered networks.
 * 
 * @param results Array to store scan results
 * @param count Pointer to store number of networks found (input: max size)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t wifi_scan_networks(wifi_scan_result_t *results, int *count);

/**
 * @brief Connect to a Wi-Fi network
 * 
 * Attempts to connect to the specified network. On success, credentials
 * are saved to NVS for automatic reconnection on boot.
 * 
 * @param ssid Network SSID
 * @param password Network password (can be empty for open networks)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t wifi_connect_sta(const char *ssid, const char *password);

/**
 * @brief Disconnect from current Wi-Fi network
 * 
 * @return ESP_OK on success
 */
esp_err_t wifi_disconnect_sta(void);

/**
 * @brief Get last connection error
 * 
 * @return Last wifi_error_t value
 */
wifi_error_t wifi_get_last_error(void);

/*******************************************************************************
 * Access Point Mode Functions
 ******************************************************************************/

/**
 * @brief Configure Access Point
 * 
 * Sets up the ESP32 as a Wi-Fi access point with the specified credentials.
 * 
 * @param ssid AP SSID (max 32 characters)
 * @param password AP password (min 8 characters for WPA2)
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if password too short
 */
esp_err_t wifi_configure_ap(const char *ssid, const char *password);

/**
 * @brief Validate AP password
 * 
 * Checks if password meets minimum length requirement (8 characters).
 * 
 * @param password Password to validate
 * @return true if valid, false otherwise
 */
bool wifi_validate_ap_password(const char *password);

/*******************************************************************************
 * Status Functions
 ******************************************************************************/

/**
 * @brief Get current Wi-Fi status
 * 
 * @param status Pointer to wifi_status_t structure to populate
 * @return ESP_OK on success
 */
esp_err_t wifi_get_status(wifi_status_t *status);

/**
 * @brief Restart Wi-Fi stack
 * 
 * Restarts the Wi-Fi subsystem without full device reboot.
 * 
 * @return ESP_OK on success
 */
esp_err_t wifi_restart(void);

/**
 * @brief Get Wi-Fi mode as string
 * 
 * @param mode Wi-Fi mode
 * @return String representation ("STA", "AP", "STA+AP", "OFF")
 */
const char* wifi_mode_to_string(wifi_mode_t mode);

#ifdef __cplusplus
}
#endif

#endif /* WIFI_MANAGER_H */
