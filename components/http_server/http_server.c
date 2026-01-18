/**
 * @file http_server.c
 * @brief HTTP Server Module Implementation
 * 
 * Implements the HTTP server for serving static files and API endpoints.
 */

#include "http_server.h"
#include "api_handlers.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "http_server";

/*******************************************************************************
 * Embedded Files (from main component)
 ******************************************************************************/

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[] asm("_binary_index_html_end");
extern const uint8_t style_css_start[] asm("_binary_style_css_start");
extern const uint8_t style_css_end[] asm("_binary_style_css_end");
extern const uint8_t app_js_start[] asm("_binary_app_js_start");
extern const uint8_t app_js_end[] asm("_binary_app_js_end");

/*******************************************************************************
 * Private Variables
 ******************************************************************************/

static httpd_handle_t s_server = NULL;

/*******************************************************************************
 * Static File Handlers
 ******************************************************************************/

static esp_err_t index_html_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char *)index_html_start, 
                    index_html_end - index_html_start);
    return ESP_OK;
}

static esp_err_t style_css_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, (const char *)style_css_start,
                    style_css_end - style_css_start);
    return ESP_OK;
}

static esp_err_t app_js_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "application/javascript");
    httpd_resp_send(req, (const char *)app_js_start,
                    app_js_end - app_js_start);
    return ESP_OK;
}

/*******************************************************************************
 * URI Handlers Registration
 ******************************************************************************/

static esp_err_t register_uri_handlers(httpd_handle_t server)
{
    /* Static file handlers */
    httpd_uri_t index_uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = index_html_handler,
    };
    httpd_register_uri_handler(server, &index_uri);

    httpd_uri_t css_uri = {
        .uri = "/style.css",
        .method = HTTP_GET,
        .handler = style_css_handler,
    };
    httpd_register_uri_handler(server, &css_uri);

    httpd_uri_t js_uri = {
        .uri = "/app.js",
        .method = HTTP_GET,
        .handler = app_js_handler,
    };
    httpd_register_uri_handler(server, &js_uri);

    /* System API handlers */
    httpd_uri_t system_info_uri = {
        .uri = "/api/system/info",
        .method = HTTP_GET,
        .handler = api_system_info_handler,
    };
    httpd_register_uri_handler(server, &system_info_uri);

    httpd_uri_t system_reboot_uri = {
        .uri = "/api/system/reboot",
        .method = HTTP_POST,
        .handler = api_system_reboot_handler,
    };
    httpd_register_uri_handler(server, &system_reboot_uri);

    httpd_uri_t system_restart_wifi_uri = {
        .uri = "/api/system/restart-wifi",
        .method = HTTP_POST,
        .handler = api_system_restart_wifi_handler,
    };
    httpd_register_uri_handler(server, &system_restart_wifi_uri);

    /* Wi-Fi API handlers */
    httpd_uri_t wifi_scan_uri = {
        .uri = "/api/wifi/scan",
        .method = HTTP_GET,
        .handler = api_wifi_scan_handler,
    };
    httpd_register_uri_handler(server, &wifi_scan_uri);

    httpd_uri_t wifi_connect_uri = {
        .uri = "/api/wifi/connect",
        .method = HTTP_POST,
        .handler = api_wifi_connect_handler,
    };
    httpd_register_uri_handler(server, &wifi_connect_uri);

    httpd_uri_t wifi_status_uri = {
        .uri = "/api/wifi/status",
        .method = HTTP_GET,
        .handler = api_wifi_status_handler,
    };
    httpd_register_uri_handler(server, &wifi_status_uri);

    httpd_uri_t ap_config_uri = {
        .uri = "/api/ap/config",
        .method = HTTP_POST,
        .handler = api_ap_config_handler,
    };
    httpd_register_uri_handler(server, &ap_config_uri);

    /* WoL API handlers */
    httpd_uri_t wol_list_uri = {
        .uri = "/api/wol/list",
        .method = HTTP_GET,
        .handler = api_wol_list_handler,
    };
    httpd_register_uri_handler(server, &wol_list_uri);

    httpd_uri_t wol_add_uri = {
        .uri = "/api/wol/add",
        .method = HTTP_POST,
        .handler = api_wol_add_handler,
    };
    httpd_register_uri_handler(server, &wol_add_uri);

    httpd_uri_t wol_remove_uri = {
        .uri = "/api/wol/remove",
        .method = HTTP_POST,
        .handler = api_wol_remove_handler,
    };
    httpd_register_uri_handler(server, &wol_remove_uri);

    httpd_uri_t wol_send_uri = {
        .uri = "/api/wol/send",
        .method = HTTP_POST,
        .handler = api_wol_send_handler,
    };
    httpd_register_uri_handler(server, &wol_send_uri);

    ESP_LOGI(TAG, "Registered all URI handlers");
    return ESP_OK;
}

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

esp_err_t http_server_init(void)
{
    if (s_server != NULL) {
        ESP_LOGW(TAG, "Server already running");
        return ESP_OK;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 16;
    config.stack_size = 8192;
    config.lru_purge_enable = true;

    ESP_LOGI(TAG, "Starting HTTP server on port %d", config.server_port);

    esp_err_t ret = httpd_start(&s_server, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start server: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = register_uri_handlers(s_server);
    if (ret != ESP_OK) {
        httpd_stop(s_server);
        s_server = NULL;
        return ret;
    }

    ESP_LOGI(TAG, "HTTP server started successfully");
    return ESP_OK;
}

esp_err_t http_server_stop(void)
{
    if (s_server == NULL) {
        return ESP_OK;
    }

    esp_err_t ret = httpd_stop(s_server);
    s_server = NULL;

    ESP_LOGI(TAG, "HTTP server stopped");
    return ret;
}

httpd_handle_t http_server_get_handle(void)
{
    return s_server;
}
