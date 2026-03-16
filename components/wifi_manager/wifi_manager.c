/**
 * @file wifi_manager.c
 * @brief Wi-Fi Manager Module Implementation
 * 
 * Implements Wi-Fi station and access point management using ESP-IDF APIs.
 */

#include "wifi_manager.h"
#include "nvs_storage.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_timer.h"
#include <string.h>

static const char *TAG = "wifi_manager";

/*******************************************************************************
 * Private Variables
 ******************************************************************************/

/* Event group for Wi-Fi events */
static EventGroupHandle_t s_wifi_event_group;

/* Event bits */
#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_FAIL_BIT       BIT1

/* Network interfaces */
static esp_netif_t *s_sta_netif = NULL;
static esp_netif_t *s_ap_netif = NULL;

/* Connection state */
static wifi_error_t s_last_error = WIFI_ERR_NONE;
static int s_retry_count = 0;

/* Timer for reconnection retries */
static esp_timer_handle_t s_reconnect_timer = NULL;

/* Default AP configuration */
#define DEFAULT_AP_SSID     "ESPAwakener-AP"
#define DEFAULT_AP_PASS     "esp32admin"
#define AP_CHANNEL          1
#define AP_MAX_CONNECTIONS  4

/*******************************************************************************
 * Event Handlers
 ******************************************************************************/

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG, "STA started");
                break;
                
            case WIFI_EVENT_STA_DISCONNECTED: {
                wifi_event_sta_disconnected_t *event = 
                    (wifi_event_sta_disconnected_t *)event_data;
                ESP_LOGW(TAG, "Disconnected from AP, reason: %d", event->reason);
                s_last_error = WIFI_ERR_CONNECTION_TIMEOUT;
                
                /* Schedule reconnection attempt with delay if not already scheduled */
                if (s_reconnect_timer) {
                    s_retry_count++;
                    ESP_LOGI(TAG, "Retrying connection in %d ms (attempt %d)", WIFI_RECONNECT_DELAY_MS, s_retry_count);
                    esp_timer_start_once(s_reconnect_timer, WIFI_RECONNECT_DELAY_MS * 1000);
                } else {
                    /* Fallback to immediate reconnect if timer initialization failed */
                    esp_wifi_connect();
                }
                break;
            }
            
            case WIFI_EVENT_AP_STACONNECTED: {
                wifi_event_ap_staconnected_t *event = 
                    (wifi_event_ap_staconnected_t *)event_data;
                ESP_LOGI(TAG, "Station connected to AP, MAC: " MACSTR, 
                         MAC2STR(event->mac));
                break;
            }
            
            case WIFI_EVENT_AP_STADISCONNECTED: {
                wifi_event_ap_stadisconnected_t *disc_event = 
                    (wifi_event_ap_stadisconnected_t *)event_data;
                ESP_LOGI(TAG, "Station disconnected from AP, MAC: " MACSTR,
                         MAC2STR(disc_event->mac));
                break;
            }
            
            default:
                break;
        }
    } else if (event_base == IP_EVENT) {
        if (event_id == IP_EVENT_STA_GOT_IP) {
            ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
            s_retry_count = 0;
            s_last_error = WIFI_ERR_NONE;
            
            /* Stop any pending reconnection timer */
            if (s_reconnect_timer) {
                esp_timer_stop(s_reconnect_timer);
            }
            
            xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        }
    }
}

/*******************************************************************************
 * Timer Callbacks
 ******************************************************************************/

static void wifi_reconnect_timer_callback(void* arg)
{
    ESP_LOGI(TAG, "Executing scheduled reconnection attempt...");
    esp_wifi_connect();
}

/*******************************************************************************
 * Initialization
 ******************************************************************************/

esp_err_t wifi_manager_init(void)
{
    esp_err_t ret;

    /* Create event group */
    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == NULL) {
        ESP_LOGE(TAG, "Failed to create event group");
        return ESP_ERR_NO_MEM;
    }

    /* Create reconnection timer */
    const esp_timer_create_args_t reconnect_timer_args = {
        .callback = &wifi_reconnect_timer_callback,
        .name = "wifi_reconnect"
    };
    ret = esp_timer_create(&reconnect_timer_args, &s_reconnect_timer);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create reconnect timer: %s", esp_err_to_name(ret));
        /* We continue, but reconnection delay won't work properly */
    }

    /* Initialize TCP/IP stack */
    ret = esp_netif_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init netif: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Create default event loop */
    ret = esp_event_loop_create_default();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "Failed to create event loop: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Create default network interfaces */
    s_sta_netif = esp_netif_create_default_wifi_sta();
    s_ap_netif = esp_netif_create_default_wifi_ap();

    /* Initialize Wi-Fi with default config */
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init wifi: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Register event handlers */
    ret = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                              &wifi_event_handler, NULL, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register wifi event handler");
        return ret;
    }

    ret = esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                              &wifi_event_handler, NULL, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register IP event handler");
        return ret;
    }

    /* Set mode to AP+STA */
    ret = esp_wifi_set_mode(WIFI_MODE_APSTA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set wifi mode: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Configure AP with default or saved settings */
    char ap_ssid[33] = DEFAULT_AP_SSID;
    char ap_pass[65] = DEFAULT_AP_PASS;
    nvs_load_ap_config(ap_ssid, ap_pass);
    
    wifi_config_t ap_config = {
        .ap = {
            .channel = AP_CHANNEL,
            .max_connection = AP_MAX_CONNECTIONS,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .required = false,
            },
        },
    };
    strncpy((char *)ap_config.ap.ssid, ap_ssid, sizeof(ap_config.ap.ssid) - 1);
    strncpy((char *)ap_config.ap.password, ap_pass, sizeof(ap_config.ap.password) - 1);
    ap_config.ap.ssid_len = strlen(ap_ssid);

    ret = esp_wifi_set_config(WIFI_IF_AP, &ap_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set AP config: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Start Wi-Fi */
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start wifi: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Wi-Fi AP started: %s", ap_ssid);

    /* Try to connect to saved STA network */
    char sta_ssid[33];
    char sta_pass[65];
    if (nvs_load_wifi_credentials(sta_ssid, sta_pass) == ESP_OK) {
        ESP_LOGI(TAG, "Found saved credentials, connecting to: %s", sta_ssid);
        wifi_connect_sta(sta_ssid, sta_pass);
    }

    return ESP_OK;
}

/*******************************************************************************
 * Station Mode Functions
 ******************************************************************************/

esp_err_t wifi_scan_networks(wifi_scan_result_t *results, int *count)
{
    if (results == NULL || count == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int max_count = *count;
    *count = 0;

    /* Start scan */
    wifi_scan_config_t scan_config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = false,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
        .scan_time = {
            .active = {
                .min = 100,
                .max = 300,
            },
        },
    };

    esp_err_t ret = esp_wifi_scan_start(&scan_config, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Scan start failed: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Get scan results */
    uint16_t ap_count = 0;
    ret = esp_wifi_scan_get_ap_num(&ap_count);
    if (ret != ESP_OK) {
        return ret;
    }

    if (ap_count == 0) {
        ESP_LOGI(TAG, "No networks found");
        return ESP_OK;
    }

    /* Allocate temporary buffer for scan results */
    uint16_t fetch_count = (ap_count < max_count) ? ap_count : max_count;
    wifi_ap_record_t *ap_records = malloc(sizeof(wifi_ap_record_t) * fetch_count);
    if (ap_records == NULL) {
        return ESP_ERR_NO_MEM;
    }

    ret = esp_wifi_scan_get_ap_records(&fetch_count, ap_records);
    if (ret != ESP_OK) {
        free(ap_records);
        return ret;
    }

    /* Copy to output format */
    for (int i = 0; i < fetch_count; i++) {
        strncpy(results[i].ssid, (char *)ap_records[i].ssid, WIFI_SSID_MAX_LEN);
        results[i].ssid[WIFI_SSID_MAX_LEN] = '\0';
        results[i].rssi = ap_records[i].rssi;
        results[i].authmode = ap_records[i].authmode;
        results[i].secure = (ap_records[i].authmode != WIFI_AUTH_OPEN);
    }

    *count = fetch_count;
    free(ap_records);

    ESP_LOGI(TAG, "Scan complete, found %d networks", *count);
    return ESP_OK;
}

esp_err_t wifi_connect_sta(const char *ssid, const char *password)
{
    if (ssid == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Connecting to: %s", ssid);

    /* Reset state */
    s_retry_count = 0;
    s_last_error = WIFI_ERR_NONE;
    xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT);

    /* Configure STA */
    wifi_config_t sta_config = {0};
    strncpy((char *)sta_config.sta.ssid, ssid, sizeof(sta_config.sta.ssid) - 1);
    if (password != NULL) {
        strncpy((char *)sta_config.sta.password, password, 
                sizeof(sta_config.sta.password) - 1);
    }
    sta_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    esp_err_t ret = esp_wifi_set_config(WIFI_IF_STA, &sta_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set STA config: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Start connection */
    ret = esp_wifi_connect();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start connection: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Wait for connection result */
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE, pdFALSE,
                                           pdMS_TO_TICKS(10000));

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to %s", ssid);
        /* Save credentials on successful connection */
        nvs_save_wifi_credentials(ssid, password ? password : "");
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Failed to connect to %s", ssid);
        return ESP_FAIL;
    } else {
        ESP_LOGE(TAG, "Connection timeout");
        s_last_error = WIFI_ERR_CONNECTION_TIMEOUT;
        return ESP_ERR_TIMEOUT;
    }
}

esp_err_t wifi_disconnect_sta(void)
{
    return esp_wifi_disconnect();
}

wifi_error_t wifi_get_last_error(void)
{
    return s_last_error;
}

/*******************************************************************************
 * Access Point Mode Functions
 ******************************************************************************/

bool wifi_validate_ap_password(const char *password)
{
    if (password == NULL) {
        return false;
    }
    return strlen(password) >= WIFI_AP_PASS_MIN_LEN;
}

esp_err_t wifi_configure_ap(const char *ssid, const char *password)
{
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!wifi_validate_ap_password(password)) {
        ESP_LOGE(TAG, "AP password must be at least %d characters", WIFI_AP_PASS_MIN_LEN);
        return ESP_ERR_INVALID_ARG;
    }

    wifi_config_t ap_config = {
        .ap = {
            .channel = AP_CHANNEL,
            .max_connection = AP_MAX_CONNECTIONS,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .required = false,
            },
        },
    };
    strncpy((char *)ap_config.ap.ssid, ssid, sizeof(ap_config.ap.ssid) - 1);
    strncpy((char *)ap_config.ap.password, password, sizeof(ap_config.ap.password) - 1);
    ap_config.ap.ssid_len = strlen(ssid);

    esp_err_t ret = esp_wifi_set_config(WIFI_IF_AP, &ap_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set AP config: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Save to NVS */
    nvs_save_ap_config(ssid, password);

    ESP_LOGI(TAG, "AP configured: %s", ssid);
    return ESP_OK;
}

/*******************************************************************************
 * Status Functions
 ******************************************************************************/

esp_err_t wifi_get_status(wifi_status_t *status)
{
    if (status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(status, 0, sizeof(wifi_status_t));

    /* Get current mode */
    esp_wifi_get_mode(&status->mode);

    /* Get STA info */
    wifi_config_t sta_config;
    if (esp_wifi_get_config(WIFI_IF_STA, &sta_config) == ESP_OK) {
        strncpy(status->sta_ssid, (char *)sta_config.sta.ssid, WIFI_SSID_MAX_LEN);
    }

    /* Check if connected */
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
        status->sta_connected = true;
        strncpy(status->sta_ssid, (char *)ap_info.ssid, WIFI_SSID_MAX_LEN);
    }

    /* Get STA IP */
    if (s_sta_netif != NULL) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(s_sta_netif, &ip_info) == ESP_OK) {
            snprintf(status->sta_ip, sizeof(status->sta_ip), IPSTR, 
                     IP2STR(&ip_info.ip));
        }
    }

    /* Get AP info */
    wifi_config_t ap_config;
    if (esp_wifi_get_config(WIFI_IF_AP, &ap_config) == ESP_OK) {
        strncpy(status->ap_ssid, (char *)ap_config.ap.ssid, WIFI_SSID_MAX_LEN);
    }

    /* Get AP IP */
    if (s_ap_netif != NULL) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(s_ap_netif, &ip_info) == ESP_OK) {
            snprintf(status->ap_ip, sizeof(status->ap_ip), IPSTR,
                     IP2STR(&ip_info.ip));
        }
    }

    /* Get number of connected clients */
    wifi_sta_list_t sta_list;
    if (esp_wifi_ap_get_sta_list(&sta_list) == ESP_OK) {
        status->ap_clients = sta_list.num;
    }

    return ESP_OK;
}

esp_err_t wifi_restart(void)
{
    ESP_LOGI(TAG, "Restarting Wi-Fi...");
    
    esp_err_t ret = esp_wifi_stop();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to stop wifi: %s", esp_err_to_name(ret));
        return ret;
    }

    vTaskDelay(pdMS_TO_TICKS(500));

    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start wifi: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Reconnect to saved network */
    char sta_ssid[33];
    char sta_pass[65];
    if (nvs_load_wifi_credentials(sta_ssid, sta_pass) == ESP_OK) {
        wifi_connect_sta(sta_ssid, sta_pass);
    }

    ESP_LOGI(TAG, "Wi-Fi restarted");
    return ESP_OK;
}

const char* wifi_mode_to_string(wifi_mode_t mode)
{
    switch (mode) {
        case WIFI_MODE_STA:
            return "STA";
        case WIFI_MODE_AP:
            return "AP";
        case WIFI_MODE_APSTA:
            return "STA+AP";
        case WIFI_MODE_NULL:
        default:
            return "OFF";
    }
}
