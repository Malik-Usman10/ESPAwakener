# HTTP Server Component

idf_component_register(
    SRCS "http_server.c" "api_handlers.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_http_server wifi_manager wol_manager system_info json_helper
    EMBED_FILES
        "${CMAKE_SOURCE_DIR}/frontend/index.html"
        "${CMAKE_SOURCE_DIR}/frontend/style.css"
        "${CMAKE_SOURCE_DIR}/frontend/app.js"
)
