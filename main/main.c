/**
 * @file main.c
 * @brief ESPAwakener Application Entry Point
 * 
 * This is the main entry point for the ESPAwakener application.
 * It initializes all components in the correct order and starts
 * the HTTP server and WoL scheduler task.
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "app_config.h"
#include "nvs_storage.h"
#include "wifi_manager.h"
#include "wol_manager.h"
#include "system_info.h"
#include "http_server.h"

static const char *TAG = "main";

/**
 * @brief Application entry point
 */
void app_main(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "  %s v%s", APP_NAME, APP_VERSION);
    ESP_LOGI(TAG, "=================================");

    /* Initialize NVS - required for Wi-Fi and configuration storage */
    ESP_LOGI(TAG, "Initializing NVS...");
    ret = nvs_storage_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize NVS: %s", esp_err_to_name(ret));
        return;
    }

    /* Initialize Wi-Fi manager */
    ESP_LOGI(TAG, "Initializing Wi-Fi manager...");
    ret = wifi_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize Wi-Fi: %s", esp_err_to_name(ret));
        return;
    }

    /* Initialize WoL manager */
    ESP_LOGI(TAG, "Initializing WoL manager...");
    ret = wol_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize WoL manager: %s", esp_err_to_name(ret));
        return;
    }

    /* Start HTTP server */
    ESP_LOGI(TAG, "Starting HTTP server...");
    ret = http_server_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server: %s", esp_err_to_name(ret));
        return;
    }

    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "  %s Ready!", APP_NAME);
    ESP_LOGI(TAG, "=================================");

    /* Main loop - keep the task alive */
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
