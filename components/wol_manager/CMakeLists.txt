# WoL Manager Component

idf_component_register(
    SRCS "wol_manager.c"
    INCLUDE_DIRS "include"
    REQUIRES lwip nvs_flash freertos esp_timer
)
