/**
 * @file http_server.h
 * @brief HTTP Server Module Interface
 * 
 * This module manages the ESP HTTP server, serving static files
 * and routing API requests to appropriate handlers.
 */

#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "esp_err.h"
#include "esp_http_server.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Functions
 ******************************************************************************/

/**
 * @brief Initialize and start HTTP server
 * 
 * Starts the HTTP server on port 80 and registers all URI handlers
 * for static files and API endpoints.
 * 
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t http_server_init(void);

/**
 * @brief Stop HTTP server
 * 
 * @return ESP_OK on success
 */
esp_err_t http_server_stop(void);

/**
 * @brief Get HTTP server handle
 * 
 * @return Server handle or NULL if not running
 */
httpd_handle_t http_server_get_handle(void);

#ifdef __cplusplus
}
#endif

#endif /* HTTP_SERVER_H */
