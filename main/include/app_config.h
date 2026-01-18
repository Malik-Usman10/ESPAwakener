/**
 * @file app_config.h
 * @brief ESPAwakener Application Configuration Constants
 * 
 * This file contains all application-wide configuration constants
 * including default values, limits, and version information.
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*******************************************************************************
 * Version Information
 ******************************************************************************/
#define APP_NAME                    "ESPAwakener"
#define APP_VERSION                 "1.0.0"

/*******************************************************************************
 * Wi-Fi Configuration
 ******************************************************************************/
#define WIFI_DEFAULT_AP_SSID        "ESPAwakener-AP"
#define WIFI_DEFAULT_AP_PASS        "esp32admin"
#define WIFI_AP_CHANNEL             1
#define WIFI_AP_MAX_CONNECTIONS     4
#define WIFI_SCAN_MAX_AP            20
#define WIFI_CONNECT_TIMEOUT_MS     10000
#define WIFI_RECONNECT_DELAY_MS     5000

/* Minimum AP password length (WPA2 requirement) */
#define WIFI_AP_PASS_MIN_LEN        8

/*******************************************************************************
 * NVS Configuration
 ******************************************************************************/
#define NVS_NAMESPACE_WIFI          "wifi"
#define NVS_NAMESPACE_WOL           "wol"

#define NVS_KEY_STA_SSID            "sta_ssid"
#define NVS_KEY_STA_PASS            "sta_pass"
#define NVS_KEY_AP_SSID             "ap_ssid"
#define NVS_KEY_AP_PASS             "ap_pass"
#define NVS_KEY_WOL_DEVICES         "devices"
#define NVS_KEY_WOL_COUNT           "count"

/*******************************************************************************
 * WoL Configuration
 ******************************************************************************/
#define WOL_MAX_DEVICES             10
#define WOL_DEVICE_NAME_MAX_LEN     32
#define WOL_MAC_STR_LEN             18      /* "XX:XX:XX:XX:XX:XX\0" */
#define WOL_MAGIC_PACKET_LEN        102     /* 6 sync + 16*6 MAC */
#define WOL_UDP_PORT                9
#define WOL_BROADCAST_ADDR          "255.255.255.255"
#define WOL_SCHEDULER_INTERVAL_MS   60000   /* Check every minute */

/*******************************************************************************
 * HTTP Server Configuration
 ******************************************************************************/
#define HTTP_SERVER_PORT            80
#define HTTP_MAX_URI_HANDLERS       16
#define HTTP_RECV_BUFFER_SIZE       512
#define HTTP_SEND_BUFFER_SIZE       512

/*******************************************************************************
 * FreeRTOS Task Configuration
 ******************************************************************************/
#define WOL_TASK_STACK_SIZE         4096
#define WOL_TASK_PRIORITY           5

/*******************************************************************************
 * System Configuration
 ******************************************************************************/
#define SYSTEM_REBOOT_DELAY_MS      1000    /* Delay before reboot */

#endif /* APP_CONFIG_H */
