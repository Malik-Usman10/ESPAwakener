/**
 * @file nvs_storage.c
 * @brief NVS Storage Module Implementation
 * 
 * Implements persistent storage for Wi-Fi credentials, AP configuration,
 * and WoL device settings using ESP-IDF's NVS library.
 */

#include "nvs_storage.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "nvs_storage";

/* NVS namespace names */
#define NVS_NAMESPACE_WIFI  "wifi"
#define NVS_NAMESPACE_WOL   "wol"

/* NVS key names */
#define KEY_STA_SSID    "sta_ssid"
#define KEY_STA_PASS    "sta_pass"
#define KEY_AP_SSID     "ap_ssid"
#define KEY_AP_PASS     "ap_pass"
#define KEY_WOL_DATA    "wol_data"
#define KEY_WOL_COUNT   "wol_count"

/*******************************************************************************
 * Initialization
 ******************************************************************************/

esp_err_t nvs_storage_init(void)
{
    esp_err_t ret = nvs_flash_init();
    
    /* If NVS partition is corrupted or incompatible, erase and reinitialize */
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition needs to be erased");
        ret = nvs_flash_erase();
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to erase NVS: %s", esp_err_to_name(ret));
            return ret;
        }
        ret = nvs_flash_init();
    }
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "NVS initialized successfully");
    } else {
        ESP_LOGE(TAG, "NVS initialization failed: %s", esp_err_to_name(ret));
    }
    
    return ret;
}

/*******************************************************************************
 * Wi-Fi Credentials Storage
 ******************************************************************************/

esp_err_t nvs_save_wifi_credentials(const char *ssid, const char *password)
{
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE_WIFI, NVS_READWRITE, &handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS handle: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_set_str(handle, KEY_STA_SSID, ssid);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save SSID: %s", esp_err_to_name(ret));
        nvs_close(handle);
        return ret;
    }

    ret = nvs_set_str(handle, KEY_STA_PASS, password);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save password: %s", esp_err_to_name(ret));
        nvs_close(handle);
        return ret;
    }

    ret = nvs_commit(handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit NVS: %s", esp_err_to_name(ret));
    } else {
        ESP_LOGI(TAG, "Wi-Fi credentials saved");
    }

    nvs_close(handle);
    return ret;
}

esp_err_t nvs_load_wifi_credentials(char *ssid, char *password)
{
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE_WIFI, NVS_READONLY, &handle);
    if (ret != ESP_OK) {
        return ret;
    }

    size_t ssid_len = 33;
    size_t pass_len = 65;

    ret = nvs_get_str(handle, KEY_STA_SSID, ssid, &ssid_len);
    if (ret != ESP_OK) {
        nvs_close(handle);
        return ret;
    }

    ret = nvs_get_str(handle, KEY_STA_PASS, password, &pass_len);
    nvs_close(handle);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Wi-Fi credentials loaded for SSID: %s", ssid);
    }

    return ret;
}

bool nvs_has_wifi_credentials(void)
{
    char ssid[33];
    char password[65];
    return nvs_load_wifi_credentials(ssid, password) == ESP_OK;
}

/*******************************************************************************
 * Access Point Configuration Storage
 ******************************************************************************/

esp_err_t nvs_save_ap_config(const char *ssid, const char *password)
{
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE_WIFI, NVS_READWRITE, &handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS handle: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = nvs_set_str(handle, KEY_AP_SSID, ssid);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save AP SSID: %s", esp_err_to_name(ret));
        nvs_close(handle);
        return ret;
    }

    ret = nvs_set_str(handle, KEY_AP_PASS, password);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save AP password: %s", esp_err_to_name(ret));
        nvs_close(handle);
        return ret;
    }

    ret = nvs_commit(handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to commit NVS: %s", esp_err_to_name(ret));
    } else {
        ESP_LOGI(TAG, "AP configuration saved");
    }

    nvs_close(handle);
    return ret;
}

esp_err_t nvs_load_ap_config(char *ssid, char *password)
{
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE_WIFI, NVS_READONLY, &handle);
    if (ret != ESP_OK) {
        return ret;
    }

    size_t ssid_len = 33;
    size_t pass_len = 65;

    ret = nvs_get_str(handle, KEY_AP_SSID, ssid, &ssid_len);
    if (ret != ESP_OK) {
        nvs_close(handle);
        return ret;
    }

    ret = nvs_get_str(handle, KEY_AP_PASS, password, &pass_len);
    nvs_close(handle);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "AP configuration loaded for SSID: %s", ssid);
    }

    return ret;
}

/*******************************************************************************
 * WoL Device Storage - Placeholder for task 5.6
 ******************************************************************************/

/* Note: Full implementation will be added in task 5.6 when wol_device_t is defined */
