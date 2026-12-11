cmake_minimum_required(VERSION 3.22)
set(IDF_TARGET esp32s31)
set(COMPONENTS main)
set(MOSAICO_VIBE_DIR "$ENV{MOSAICO_VIBE_DIR}" CACHE PATH "Pinned ESP-Mosaico Vibe workspace")
set(MOSAICO_UTILS_ROOT "${MOSAICO_VIBE_DIR}/submodule/esp-mosaico-utils")
set(MOSAICO_BSP_ROOT "$ENV{MOSAICO_BSP_ROOT}" CACHE PATH "Pinned ESP-Mosaico BSP with NAND storage")
set(mosaico_tools "${MOSAICO_UTILS_ROOT}/mosaico-tools")
if(NOT EXISTS "${mosaico_tools}/cmake/mosaico_idf_project.cmake")
    message(FATAL_ERROR "Set MOSAICO_VIBE_DIR to the pinned workspace with its submodules")
endif()
set(MOSAICO_APP_PROJECT_ID "03e7ca5e037f4285aa386ea18bbaf0c3")
set(SDKCONFIG "${CMAKE_BINARY_DIR}/sdkconfig")
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
list(APPEND EXTRA_COMPONENT_DIRS
    "${MOSAICO_UTILS_ROOT}/ESP-Iris/components/esp_iris"
    "${MOSAICO_BSP_ROOT}/components/esp-mosaico-bsp"
    "${MOSAICO_BSP_ROOT}/components/mosaico_nand_storage"
    "${mosaico_tools}/components/esp_mosaico_app_recovery")
include("${mosaico_tools}/cmake/mosaico_idf_project.cmake")
project(stall_controller VERSION 1.0.1)
include("${mosaico_tools}/cmake/system_update.cmake")
