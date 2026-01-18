/**
 * @file api_handlers.c
 * @brief REST API Handlers Implementation
 * 
 * Implements all REST API endpoints for the ESPAwakener web interface.
 */

#include "api_handlers.h"
#include "wifi_manager.h"
#include "wol_manager.h"
#include "system_info.h"
#include "json_helper.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "api_handlers";

/* Response buffer size */
#define RESPONSE_BUFFER_SIZE    2048
#define REQUEST_BUFFER_SIZE     512

/*******************************************************************************
 * Helper Functions
 ******************************************************************************/

static void send_json_response(httpd_req_t *req, const char *json)
{
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_send(req, json, strlen(json));
}

static void send_error_response(httpd_req_t *req, int status, const char *error)
{
    char buffer[256];
    json_builder_t builder;
    json_init(&builder, buffer, sizeof(buffer));
    
    json_object_start(&builder);
    json_add_bool(&builder, "success", false);
    json_add_string(&builder, "error", error);
    json_object_end(&builder);
    
    httpd_resp_set_status(req, status == 400 ? "400 Bad Request" :
                               status == 404 ? "404 Not Found" :
                               status == 503 ? "503 Service Unavailable" :
                               "500 Internal Server Error");
    send_json_response(req, buffer);
}

static void send_success_response(httpd_req_t *req)
{
    char buffer[64];
    json_builder_t builder;
    json_init(&builder, buffer, sizeof(buffer));
    
    json_object_start(&builder);
    json_add_bool(&builder, "success", true);
    json_object_end(&builder);
    
    send_json_response(req, buffer);
}

static int read_request_body(httpd_req_t *req, char *buffer, size_t size)
{
    int content_len = req->content_len;
    if (content_len <= 0) {
        buffer[0] = '\0';
        return 0;
    }
    
    if (content_len >= (int)size) {
        content_len = size - 1;
    }
    
    int received = httpd_req_recv(req, buffer, content_len);
    if (received <= 0) {
        buffer[0] = '\0';
        return 0;
    }
    
    buffer[received] = '\0';
    return received;
}

/*******************************************************************************
 * System API Handlers
 ******************************************************************************/

esp_err_t api_system_info_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "GET /api/system/info");
    
    system_info_t info;
    if (system_get_info(&info) != ESP_OK) {
        send_error_response(req, 500, "Failed to get system info");
        return ESP_OK;
    }
    
    wifi_status_t wifi_status;
    wifi_get_status(&wifi_status);
    
    char uptime_str[32];
    system_format_uptime(info.uptime_seconds, uptime_str, sizeof(uptime_str));
    
    char buffer[RESPONSE_BUFFER_SIZE];
    json_builder_t builder;
    json_init(&builder, buffer, sizeof(buffer));
    
    json_object_start(&builder);
    json_add_bool(&builder, "success", true);
    json_add_key(&builder, "data");
    json_object_start(&builder);
    
    json_add_string(&builder, "chip_model", info.chip_model);
    json_add_int(&builder, "cores", info.cores);
    json_add_uint(&builder, "flash_size", info.flash_size);
    json_add_uint(&builder, "free_heap", info.free_heap);
    json_add_uint(&builder, "min_free_heap", info.min_free_heap);
    json_add_string(&builder, "wifi_mode", wifi_mode_to_string(wifi_status.mode));
    json_add_string(&builder, "sta_ip", wifi_status.sta_ip);
    json_add_string(&builder, "ap_ip", wifi_status.ap_ip);
    json_add_string(&builder, "uptime", uptime_str);
    json_add_uint(&builder, "uptime_seconds", info.uptime_seconds);
    json_add_string(&builder, "firmware_version", info.firmware_version);
    
    json_object_end(&builder);
    json_object_end(&builder);
    
    send_json_response(req, buffer);
    return ESP_OK;
}

esp_err_t api_system_reboot_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/system/reboot");
    
    send_success_response(req);
    
    /* Delay to allow response to be sent */
    vTaskDelay(pdMS_TO_TICKS(500));
    system_reboot();
    
    return ESP_OK;
}

esp_err_t api_system_restart_wifi_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/system/restart-wifi");
    
    esp_err_t ret = wifi_restart();
    if (ret != ESP_OK) {
        send_error_response(req, 500, "Failed to restart Wi-Fi");
        return ESP_OK;
    }
    
    send_success_response(req);
    return ESP_OK;
}

/*******************************************************************************
 * Wi-Fi API Handlers
 ******************************************************************************/

esp_err_t api_wifi_scan_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "GET /api/wifi/scan");
    
    wifi_scan_result_t results[WIFI_SCAN_MAX_AP];
    int count = WIFI_SCAN_MAX_AP;
    
    esp_err_t ret = wifi_scan_networks(results, &count);
    if (ret != ESP_OK) {
        send_error_response(req, 500, "Scan failed");
        return ESP_OK;
    }
    
    char buffer[RESPONSE_BUFFER_SIZE];
    json_builder_t builder;
    json_init(&builder, buffer, sizeof(buffer));
    
    json_object_start(&builder);
    json_add_bool(&builder, "success", true);
    json_add_key(&builder, "data");
    json_object_start(&builder);
    json_add_key(&builder, "networks");
    json_array_start(&builder);
    
    for (int i = 0; i < count; i++) {
        json_object_start(&builder);
        json_add_string(&builder, "ssid", results[i].ssid);
        json_add_int(&builder, "rssi", results[i].rssi);
        json_add_bool(&builder, "secure", results[i].secure);
        json_object_end(&builder);
        if (i < count - 1) json_comma(&builder);
    }
    
    json_array_end(&builder);
    json_object_end(&builder);
    json_object_end(&builder);
    
    send_json_response(req, buffer);
    return ESP_OK;
}

esp_err_t api_wifi_connect_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/wifi/connect");
    
    char body[REQUEST_BUFFER_SIZE];
    if (read_request_body(req, body, sizeof(body)) <= 0) {
        send_error_response(req, 400, "Missing request body");
        return ESP_OK;
    }
    
    char ssid[33] = {0};
    char password[65] = {0};
    
    if (!json_get_string_value(body, "ssid", ssid, sizeof(ssid))) {
        send_error_response(req, 400, "Missing ssid field");
        return ESP_OK;
    }
    
    json_get_string_value(body, "password", password, sizeof(password));
    
    esp_err_t ret = wifi_connect_sta(ssid, password);
    if (ret != ESP_OK) {
        send_error_response(req, 500, "Connection failed");
        return ESP_OK;
    }
    
    send_success_response(req);
    return ESP_OK;
}

esp_err_t api_wifi_status_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "GET /api/wifi/status");
    
    wifi_status_t status;
    wifi_get_status(&status);
    
    char buffer[512];
    json_builder_t builder;
    json_init(&builder, buffer, sizeof(buffer));
    
    json_object_start(&builder);
    json_add_bool(&builder, "success", true);
    json_add_key(&builder, "data");
    json_object_start(&builder);
    
    json_add_string(&builder, "mode", wifi_mode_to_string(status.mode));
    json_add_bool(&builder, "sta_connected", status.sta_connected);
    json_add_string(&builder, "sta_ssid", status.sta_ssid);
    json_add_string(&builder, "sta_ip", status.sta_ip);
    json_add_string(&builder, "ap_ssid", status.ap_ssid);
    json_add_string(&builder, "ap_ip", status.ap_ip);
    json_add_int(&builder, "ap_clients", status.ap_clients);
    
    json_object_end(&builder);
    json_object_end(&builder);
    
    send_json_response(req, buffer);
    return ESP_OK;
}

esp_err_t api_ap_config_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/ap/config");
    
    char body[REQUEST_BUFFER_SIZE];
    if (read_request_body(req, body, sizeof(body)) <= 0) {
        send_error_response(req, 400, "Missing request body");
        return ESP_OK;
    }
    
    char ssid[33] = {0};
    char password[65] = {0};
    
    if (!json_get_string_value(body, "ssid", ssid, sizeof(ssid))) {
        send_error_response(req, 400, "Missing ssid field");
        return ESP_OK;
    }
    
    if (!json_get_string_value(body, "password", password, sizeof(password))) {
        send_error_response(req, 400, "Missing password field");
        return ESP_OK;
    }
    
    if (!wifi_validate_ap_password(password)) {
        send_error_response(req, 400, "AP password must be at least 8 characters");
        return ESP_OK;
    }
    
    esp_err_t ret = wifi_configure_ap(ssid, password);
    if (ret != ESP_OK) {
        send_error_response(req, 500, "Failed to configure AP");
        return ESP_OK;
    }
    
    send_success_response(req);
    return ESP_OK;
}

/*******************************************************************************
 * WoL API Handlers
 ******************************************************************************/

esp_err_t api_wol_list_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "GET /api/wol/list");
    
    wol_device_t devices[WOL_MAX_DEVICES];
    int count = 0;
    wol_get_devices(devices, &count);
    
    char buffer[RESPONSE_BUFFER_SIZE];
    json_builder_t builder;
    json_init(&builder, buffer, sizeof(buffer));
    
    json_object_start(&builder);
    json_add_bool(&builder, "success", true);
    json_add_key(&builder, "data");
    json_object_start(&builder);
    json_add_key(&builder, "devices");
    json_array_start(&builder);
    
    for (int i = 0; i < count; i++) {
        json_object_start(&builder);
        json_add_string(&builder, "name", devices[i].name);
        json_add_string(&builder, "mac", devices[i].mac_str);
        json_add_int(&builder, "interval", devices[i].interval_minutes);
        json_object_end(&builder);
        if (i < count - 1) json_comma(&builder);
    }
    
    json_array_end(&builder);
    json_object_end(&builder);
    json_object_end(&builder);
    
    send_json_response(req, buffer);
    return ESP_OK;
}

esp_err_t api_wol_add_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/wol/add");
    
    char body[REQUEST_BUFFER_SIZE];
    if (read_request_body(req, body, sizeof(body)) <= 0) {
        send_error_response(req, 400, "Missing request body");
        return ESP_OK;
    }
    
    char name[WOL_DEVICE_NAME_MAX_LEN] = {0};
    char mac[WOL_MAC_STR_LEN] = {0};
    int interval = 0;
    
    if (!json_get_string_value(body, "name", name, sizeof(name))) {
        send_error_response(req, 400, "Missing name field");
        return ESP_OK;
    }
    
    if (!json_get_string_value(body, "mac", mac, sizeof(mac))) {
        send_error_response(req, 400, "Missing mac field");
        return ESP_OK;
    }
    
    if (!wol_validate_mac(mac)) {
        send_error_response(req, 400, "Invalid MAC address format");
        return ESP_OK;
    }
    
    json_get_int_value(body, "interval", &interval);
    
    esp_err_t ret = wol_add_device(name, mac, interval);
    if (ret == ESP_ERR_NO_MEM) {
        send_error_response(req, 400, "Device list full");
        return ESP_OK;
    } else if (ret != ESP_OK) {
        send_error_response(req, 500, "Failed to add device");
        return ESP_OK;
    }
    
    send_success_response(req);
    return ESP_OK;
}

esp_err_t api_wol_remove_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/wol/remove");
    
    char body[REQUEST_BUFFER_SIZE];
    if (read_request_body(req, body, sizeof(body)) <= 0) {
        send_error_response(req, 400, "Missing request body");
        return ESP_OK;
    }
    
    char mac[WOL_MAC_STR_LEN] = {0};
    
    if (!json_get_string_value(body, "mac", mac, sizeof(mac))) {
        send_error_response(req, 400, "Missing mac field");
        return ESP_OK;
    }
    
    esp_err_t ret = wol_remove_device(mac);
    if (ret == ESP_ERR_NOT_FOUND) {
        send_error_response(req, 404, "Device not found");
        return ESP_OK;
    } else if (ret != ESP_OK) {
        send_error_response(req, 500, "Failed to remove device");
        return ESP_OK;
    }
    
    send_success_response(req);
    return ESP_OK;
}

esp_err_t api_wol_send_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "POST /api/wol/send");
    
    char body[REQUEST_BUFFER_SIZE];
    if (read_request_body(req, body, sizeof(body)) <= 0) {
        send_error_response(req, 400, "Missing request body");
        return ESP_OK;
    }
    
    char mac[WOL_MAC_STR_LEN] = {0};
    
    if (!json_get_string_value(body, "mac", mac, sizeof(mac))) {
        send_error_response(req, 400, "Missing mac field");
        return ESP_OK;
    }
    
    if (!wol_validate_mac(mac)) {
        send_error_response(req, 400, "Invalid MAC address format");
        return ESP_OK;
    }
    
    esp_err_t ret = wol_send_packet(mac);
    if (ret != ESP_OK) {
        send_error_response(req, 503, "Failed to send magic packet");
        return ESP_OK;
    }
    
    send_success_response(req);
    return ESP_OK;
}
