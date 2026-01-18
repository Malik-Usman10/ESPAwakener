/**
 * @file api_handlers.h
 * @brief REST API Handlers Interface
 * 
 * This module implements all REST API endpoint handlers for the
 * ESPAwakener web interface.
 */

#ifndef API_HANDLERS_H
#define API_HANDLERS_H

#include "esp_http_server.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * System API Handlers
 ******************************************************************************/

/**
 * @brief GET /api/system/info - Get system information
 */
esp_err_t api_system_info_handler(httpd_req_t *req);

/**
 * @brief POST /api/system/reboot - Reboot device
 */
esp_err_t api_system_reboot_handler(httpd_req_t *req);

/**
 * @brief POST /api/system/restart-wifi - Restart Wi-Fi stack
 */
esp_err_t api_system_restart_wifi_handler(httpd_req_t *req);

/*******************************************************************************
 * Wi-Fi API Handlers
 ******************************************************************************/

/**
 * @brief GET /api/wifi/scan - Scan for Wi-Fi networks
 */
esp_err_t api_wifi_scan_handler(httpd_req_t *req);

/**
 * @brief POST /api/wifi/connect - Connect to Wi-Fi network
 */
esp_err_t api_wifi_connect_handler(httpd_req_t *req);

/**
 * @brief GET /api/wifi/status - Get Wi-Fi status
 */
esp_err_t api_wifi_status_handler(httpd_req_t *req);

/**
 * @brief POST /api/ap/config - Configure Access Point
 */
esp_err_t api_ap_config_handler(httpd_req_t *req);

/*******************************************************************************
 * WoL API Handlers
 ******************************************************************************/

/**
 * @brief GET /api/wol/list - List WoL devices
 */
esp_err_t api_wol_list_handler(httpd_req_t *req);

/**
 * @brief POST /api/wol/add - Add WoL device
 */
esp_err_t api_wol_add_handler(httpd_req_t *req);

/**
 * @brief POST /api/wol/remove - Remove WoL device
 */
esp_err_t api_wol_remove_handler(httpd_req_t *req);

/**
 * @brief POST /api/wol/send - Send magic packet
 */
esp_err_t api_wol_send_handler(httpd_req_t *req);

#ifdef __cplusplus
}
#endif

#endif /* API_HANDLERS_H */
