get_filename_component(SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
idf_component_register(
    INCLUDE_DIRS
        "${SDK_ROOT}/include/firmware-esp32-s3-dev"
        "${SDK_ROOT}/include/firmware-esp32-s3-dev/serial_proto"
        "${SDK_ROOT}/include/firmware-esp32-s3-dev/robotos_proto"
        "${SDK_ROOT}/include/firmware-esp32-s3-dev/vendor/nanopb"
        "${SDK_ROOT}/include/firmware-esp32-s3-dev/middleware"
        "${SDK_ROOT}/include/firmware-esp32-s3-dev/ui"
    REQUIRES freertos esp_timer
)
add_prebuilt_library(robotos_fw_lib "${SDK_ROOT}/lib/librobotos_fw.a"
    REQUIRES freertos esp_timer)
target_link_libraries(${COMPONENT_LIB} INTERFACE robotos_fw_lib m)
