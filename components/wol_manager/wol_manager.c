/**
 * @file wol_manager.c
 * @brief Wake-on-LAN Manager Module Implementation
 * 
 * Implements WoL device management and magic packet transmission.
 */

#include "wol_manager.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include <string.h>
#include <ctype.h>

static const char *TAG = "wol_manager";

/*******************************************************************************
 * Private Variables
 ******************************************************************************/

/* Device storage */
static wol_device_t s_devices[WOL_MAX_DEVICES];
static int s_device_count = 0;

/* Scheduler task handle */
static TaskHandle_t s_scheduler_task = NULL;

/* NVS namespace and keys */
#define NVS_NAMESPACE   "wol"
#define NVS_KEY_COUNT   "count"
#define NVS_KEY_DATA    "data"

/* Scheduler configuration */
#define SCHEDULER_INTERVAL_MS   60000   /* Check every minute */
#define SCHEDULER_STACK_SIZE    4096
#define SCHEDULER_PRIORITY      5

/*******************************************************************************
 * Private Function Declarations
 ******************************************************************************/

static void wol_scheduler_task(void *arg);
static esp_err_t wol_save_devices(void);
static esp_err_t wol_load_devices(void);

/*******************************************************************************
 * MAC Address Functions
 ******************************************************************************/

bool wol_validate_mac(const char *mac)
{
    if (mac == NULL) {
        return false;
    }

    /* Check length: XX:XX:XX:XX:XX:XX = 17 characters */
    if (strlen(mac) != 17) {
        return false;
    }

    /* Check format */
    for (int i = 0; i < 17; i++) {
        if (i % 3 == 2) {
            /* Should be colon separator */
            if (mac[i] != ':') {
                return false;
            }
        } else {
            /* Should be hex digit */
            if (!isxdigit((unsigned char)mac[i])) {
                return false;
            }
        }
    }

    return true;
}

esp_err_t wol_parse_mac(const char *mac_str, uint8_t *mac_bytes)
{
    if (mac_str == NULL || mac_bytes == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!wol_validate_mac(mac_str)) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Parse each byte */
    for (int i = 0; i < 6; i++) {
        char byte_str[3] = {mac_str[i * 3], mac_str[i * 3 + 1], '\0'};
        mac_bytes[i] = (uint8_t)strtol(byte_str, NULL, 16);
    }

    return ESP_OK;
}

esp_err_t wol_format_mac(const uint8_t *mac_bytes, char *mac_str)
{
    if (mac_bytes == NULL || mac_str == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    snprintf(mac_str, WOL_MAC_STR_LEN, "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_bytes[0], mac_bytes[1], mac_bytes[2],
             mac_bytes[3], mac_bytes[4], mac_bytes[5]);

    return ESP_OK;
}

/*******************************************************************************
 * Magic Packet Functions
 ******************************************************************************/

esp_err_t wol_build_magic_packet(const uint8_t *mac_bytes, uint8_t *packet)
{
    if (mac_bytes == NULL || packet == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* First 6 bytes: synchronization stream (0xFF) */
    memset(packet, 0xFF, 6);

    /* Next 96 bytes: target MAC repeated 16 times */
    for (int i = 0; i < 16; i++) {
        memcpy(packet + 6 + (i * 6), mac_bytes, 6);
    }

    return ESP_OK;
}

esp_err_t wol_send_packet(const char *mac)
{
    if (mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Parse MAC address */
    uint8_t mac_bytes[6];
    esp_err_t ret = wol_parse_mac(mac, mac_bytes);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Invalid MAC address: %s", mac);
        return ret;
    }

    /* Build magic packet */
    uint8_t packet[WOL_MAGIC_PACKET_LEN];
    wol_build_magic_packet(mac_bytes, packet);

    /* Create UDP socket */
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        ESP_LOGE(TAG, "Failed to create socket: %d", errno);
        return ESP_FAIL;
    }

    /* Enable broadcast */
    int broadcast = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast)) < 0) {
        ESP_LOGE(TAG, "Failed to set broadcast option: %d", errno);
        close(sock);
        return ESP_FAIL;
    }

    /* Set destination address (broadcast) */
    struct sockaddr_in dest_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(WOL_UDP_PORT),
        .sin_addr.s_addr = htonl(INADDR_BROADCAST),
    };

    /* Send packet */
    int sent = sendto(sock, packet, WOL_MAGIC_PACKET_LEN, 0,
                      (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    
    close(sock);

    if (sent != WOL_MAGIC_PACKET_LEN) {
        ESP_LOGE(TAG, "Failed to send packet: %d", errno);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Magic packet sent to %s", mac);

    /* Update last_sent timestamp for the device */
    for (int i = 0; i < s_device_count; i++) {
        if (strcasecmp(s_devices[i].mac_str, mac) == 0) {
            s_devices[i].last_sent = esp_timer_get_time() / 1000;
            break;
        }
    }

    return ESP_OK;
}

esp_err_t wol_send_all(void)
{
    for (int i = 0; i < s_device_count; i++) {
        wol_send_packet(s_devices[i].mac_str);
    }
    return ESP_OK;
}

/*******************************************************************************
 * Device Management
 ******************************************************************************/

esp_err_t wol_add_device(const char *name, const char *mac, int interval_minutes)
{
    if (name == NULL || mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!wol_validate_mac(mac)) {
        ESP_LOGE(TAG, "Invalid MAC address format: %s", mac);
        return ESP_ERR_INVALID_ARG;
    }

    /* Check if device already exists (update it) */
    for (int i = 0; i < s_device_count; i++) {
        if (strcasecmp(s_devices[i].mac_str, mac) == 0) {
            /* Update existing device */
            strncpy(s_devices[i].name, name, WOL_DEVICE_NAME_MAX_LEN - 1);
            s_devices[i].name[WOL_DEVICE_NAME_MAX_LEN - 1] = '\0';
            s_devices[i].interval_minutes = interval_minutes;
            ESP_LOGI(TAG, "Updated device: %s (%s)", name, mac);
            return wol_save_devices();
        }
    }

    /* Check if we have room for new device */
    if (s_device_count >= WOL_MAX_DEVICES) {
        ESP_LOGE(TAG, "Device list full");
        return ESP_ERR_NO_MEM;
    }

    /* Add new device */
    wol_device_t *device = &s_devices[s_device_count];
    strncpy(device->name, name, WOL_DEVICE_NAME_MAX_LEN - 1);
    device->name[WOL_DEVICE_NAME_MAX_LEN - 1] = '\0';
    
    /* Store MAC in both formats */
    wol_parse_mac(mac, device->mac);
    wol_format_mac(device->mac, device->mac_str);  /* Normalize to uppercase */
    
    device->interval_minutes = interval_minutes;
    device->last_sent = 0;

    s_device_count++;

    ESP_LOGI(TAG, "Added device: %s (%s), interval: %d min", 
             name, device->mac_str, interval_minutes);

    return wol_save_devices();
}

esp_err_t wol_remove_device(const char *mac)
{
    if (mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Find device */
    int found_index = -1;
    for (int i = 0; i < s_device_count; i++) {
        if (strcasecmp(s_devices[i].mac_str, mac) == 0) {
            found_index = i;
            break;
        }
    }

    if (found_index < 0) {
        ESP_LOGW(TAG, "Device not found: %s", mac);
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "Removing device: %s (%s)", 
             s_devices[found_index].name, mac);

    /* Shift remaining devices */
    for (int i = found_index; i < s_device_count - 1; i++) {
        s_devices[i] = s_devices[i + 1];
    }
    s_device_count--;

    return wol_save_devices();
}

esp_err_t wol_get_devices(wol_device_t *devices, int *count)
{
    if (devices == NULL || count == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    memcpy(devices, s_devices, sizeof(wol_device_t) * s_device_count);
    *count = s_device_count;

    return ESP_OK;
}

int wol_get_device_count(void)
{
    return s_device_count;
}

/*******************************************************************************
 * NVS Storage
 ******************************************************************************/

static esp_err_t wol_save_devices(void)
{
    nvs_handle_t handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Save device count */
    ret = nvs_set_u8(handle, NVS_KEY_COUNT, (uint8_t)s_device_count);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save device count: %s", esp_err_to_name(ret));
        nvs_close(handle);
        return ret;
    }

    /* Save device data as blob */
    if (s_device_count > 0) {
        ret = nvs_set_blob(handle, NVS_KEY_DATA, s_devices, 
                          sizeof(wol_device_t) * s_device_count);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save device data: %s", esp_err_to_name(ret));
            nvs_close(handle);
            return ret;
        }
    }

    ret = nvs_commit(handle);
    nvs_close(handle);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Saved %d devices to NVS", s_device_count);
    }

    return ret;
}

static esp_err_t wol_load_devices(void)
{
    nvs_handle_t handle;
    esp_err_t ret = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (ret != ESP_OK) {
        /* No saved data - this is OK for first boot */
        if (ret == ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGI(TAG, "No saved devices found");
            return ESP_OK;
        }
        return ret;
    }

    /* Load device count */
    uint8_t count = 0;
    ret = nvs_get_u8(handle, NVS_KEY_COUNT, &count);
    if (ret != ESP_OK) {
        nvs_close(handle);
        if (ret == ESP_ERR_NVS_NOT_FOUND) {
            return ESP_OK;
        }
        return ret;
    }

    if (count > WOL_MAX_DEVICES) {
        count = WOL_MAX_DEVICES;
    }

    /* Load device data */
    if (count > 0) {
        size_t size = sizeof(wol_device_t) * count;
        ret = nvs_get_blob(handle, NVS_KEY_DATA, s_devices, &size);
        if (ret == ESP_OK) {
            s_device_count = count;
            ESP_LOGI(TAG, "Loaded %d devices from NVS", s_device_count);
        }
    }

    nvs_close(handle);
    return ret;
}

/*******************************************************************************
 * Scheduler Task
 ******************************************************************************/

static void wol_scheduler_task(void *arg)
{
    ESP_LOGI(TAG, "WoL scheduler task started");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(SCHEDULER_INTERVAL_MS));

        int64_t now_ms = esp_timer_get_time() / 1000;

        for (int i = 0; i < s_device_count; i++) {
            wol_device_t *device = &s_devices[i];
            
            /* Skip devices with no interval (manual only) */
            if (device->interval_minutes <= 0) {
                continue;
            }

            /* Calculate time since last send */
            int64_t interval_ms = (int64_t)device->interval_minutes * 60 * 1000;
            int64_t elapsed_ms = now_ms - device->last_sent;

            if (elapsed_ms >= interval_ms) {
                ESP_LOGI(TAG, "Scheduled send for: %s", device->name);
                wol_send_packet(device->mac_str);
            }
        }
    }
}

/*******************************************************************************
 * Initialization
 ******************************************************************************/

esp_err_t wol_manager_init(void)
{
    /* Load saved devices */
    esp_err_t ret = wol_load_devices();
    if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGE(TAG, "Failed to load devices: %s", esp_err_to_name(ret));
    }

    /* Start scheduler task */
    BaseType_t task_ret = xTaskCreate(
        wol_scheduler_task,
        "wol_scheduler",
        SCHEDULER_STACK_SIZE,
        NULL,
        SCHEDULER_PRIORITY,
        &s_scheduler_task
    );

    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create scheduler task");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "WoL manager initialized with %d devices", s_device_count);
    return ESP_OK;
}
