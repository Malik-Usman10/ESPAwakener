# Main component CMakeLists.txt

idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        nvs_flash
        esp_wifi
        esp_http_server
        esp_netif
        nvs_storage
        wifi_manager
        wol_manager
        system_info
        http_server
)
