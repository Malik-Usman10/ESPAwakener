# System Info Component

idf_component_register(
    SRCS "system_info.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_system esp_timer spi_flash
)
