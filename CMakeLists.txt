# ESPAwakener - ESP32 Wake-on-LAN Device
# Top-level CMakeLists.txt for ESP-IDF project

cmake_minimum_required(VERSION 3.16)

# Include component directories
set(EXTRA_COMPONENT_DIRS 
    ${CMAKE_CURRENT_SOURCE_DIR}/components
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(esp_awakener)
