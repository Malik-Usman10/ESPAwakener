/**
 * @file wol_manager.h
 * @brief Wake-on-LAN Manager Module Interface
 * 
 * This module manages WoL device configuration and magic packet transmission.
 * It supports multiple devices with configurable send intervals and provides
 * a FreeRTOS task for automatic scheduled packet transmission.
 */

#ifndef WOL_MANAGER_H
#define WOL_MANAGER_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Constants
 ******************************************************************************/

#define WOL_MAX_DEVICES         10
#define WOL_DEVICE_NAME_MAX_LEN 32
#define WOL_MAC_STR_LEN         18      /* "XX:XX:XX:XX:XX:XX\0" */
#define WOL_MAGIC_PACKET_LEN    102     /* 6 sync + 16*6 MAC */
#define WOL_UDP_PORT            9

/*******************************************************************************
 * Data Structures
 ******************************************************************************/

/**
 * @brief WoL device configuration
 */
typedef struct wol_device {
    char name[WOL_DEVICE_NAME_MAX_LEN]; /**< Device friendly name */
    uint8_t mac[6];                      /**< MAC address bytes */
    char mac_str[WOL_MAC_STR_LEN];       /**< MAC address string "XX:XX:XX:XX:XX:XX" */
    int interval_minutes;                /**< Send interval (0 = manual only) */
    int64_t last_sent;                   /**< Timestamp of last packet sent (ms) */
} wol_device_t;

/*******************************************************************************
 * Initialization
 ******************************************************************************/

/**
 * @brief Initialize WoL manager
 * 
 * Loads saved devices from NVS and starts the scheduler task.
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t wol_manager_init(void);

/*******************************************************************************
 * MAC Address Functions
 ******************************************************************************/

/**
 * @brief Validate MAC address string format
 * 
 * Checks if the string matches format XX:XX:XX:XX:XX:XX where XX is
 * a valid hexadecimal byte (00-FF, case-insensitive).
 * 
 * @param mac MAC address string to validate
 * @return true if valid, false otherwise
 */
bool wol_validate_mac(const char *mac);

/**
 * @brief Parse MAC address string to bytes
 * 
 * Converts "XX:XX:XX:XX:XX:XX" format to 6-byte array.
 * 
 * @param mac_str MAC address string
 * @param mac_bytes Output buffer (must be at least 6 bytes)
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if invalid format
 */
esp_err_t wol_parse_mac(const char *mac_str, uint8_t *mac_bytes);

/**
 * @brief Format MAC bytes as string
 * 
 * Converts 6-byte array to "XX:XX:XX:XX:XX:XX" format.
 * 
 * @param mac_bytes MAC address bytes
 * @param mac_str Output buffer (must be at least WOL_MAC_STR_LEN bytes)
 * @return ESP_OK on success
 */
esp_err_t wol_format_mac(const uint8_t *mac_bytes, char *mac_str);

/*******************************************************************************
 * Device Management
 ******************************************************************************/

/**
 * @brief Add a WoL device
 * 
 * Adds a new device to the list. If a device with the same MAC already
 * exists, it will be updated.
 * 
 * @param name Device friendly name
 * @param mac MAC address string (XX:XX:XX:XX:XX:XX format)
 * @param interval_minutes Send interval in minutes (0 = manual only)
 * @return ESP_OK on success, ESP_ERR_NO_MEM if device list full
 */
esp_err_t wol_add_device(const char *name, const char *mac, int interval_minutes);

/**
 * @brief Remove a WoL device
 * 
 * @param mac MAC address string of device to remove
 * @return ESP_OK on success, ESP_ERR_NOT_FOUND if device not found
 */
esp_err_t wol_remove_device(const char *mac);

/**
 * @brief Get all WoL devices
 * 
 * @param devices Array to store devices (must be at least WOL_MAX_DEVICES)
 * @param count Pointer to store number of devices
 * @return ESP_OK on success
 */
esp_err_t wol_get_devices(wol_device_t *devices, int *count);

/**
 * @brief Get device count
 * 
 * @return Number of configured devices
 */
int wol_get_device_count(void);

/*******************************************************************************
 * Magic Packet Functions
 ******************************************************************************/

/**
 * @brief Build a magic packet
 * 
 * Creates a 102-byte magic packet: 6 bytes of 0xFF followed by
 * the target MAC address repeated 16 times.
 * 
 * @param mac_bytes Target MAC address (6 bytes)
 * @param packet Output buffer (must be at least WOL_MAGIC_PACKET_LEN bytes)
 * @return ESP_OK on success
 */
esp_err_t wol_build_magic_packet(const uint8_t *mac_bytes, uint8_t *packet);

/**
 * @brief Send magic packet to a device
 * 
 * Sends a WoL magic packet via UDP broadcast to the specified MAC address.
 * 
 * @param mac MAC address string (XX:XX:XX:XX:XX:XX format)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t wol_send_packet(const char *mac);

/**
 * @brief Send magic packet to all devices
 * 
 * Sends magic packets to all configured devices.
 * 
 * @return ESP_OK on success
 */
esp_err_t wol_send_all(void);

#ifdef __cplusplus
}
#endif

#endif /* WOL_MANAGER_H */
