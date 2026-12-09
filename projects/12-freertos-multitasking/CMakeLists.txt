cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED BOARD OR BOARD STREQUAL "")
    set(BOARD "es3c28p")
endif()
if(NOT DEFINED SDK_ROOT)
    get_filename_component(SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../sdk" ABSOLUTE)
endif()
if(NOT EXISTS "${SDK_ROOT}/components/robotos_fw_prebuilt/CMakeLists.txt")
    message(FATAL_ERROR "Shared SDK not found at ${SDK_ROOT}. Keep the workshop folder layout intact.")
endif()
set(EXTRA_COMPONENT_DIRS
    "${SDK_ROOT}/components/robotos_fw_prebuilt"
    "${SDK_ROOT}/components/robotos_ai_prebuilt"
    "${SDK_ROOT}/components/robotos_bsp"
)
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(robotos_12_freertos_multitasking)
