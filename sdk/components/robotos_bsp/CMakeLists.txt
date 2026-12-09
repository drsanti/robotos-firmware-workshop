get_filename_component(SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
if(NOT DEFINED BOARD OR BOARD STREQUAL "")
    set(BOARD "es3c28p")
endif()
set(BOARD_DIR "${SDK_ROOT}/ports/boards/${BOARD}")
if(NOT IS_DIRECTORY "${BOARD_DIR}")
    message(FATAL_ERROR "Unknown BOARD='${BOARD}' in SDK (expected directory under ports/boards/)")
endif()
file(GLOB BOARD_SRCS "${BOARD_DIR}/*.c")
idf_component_register(
    SRCS
        "${SDK_ROOT}/ports/esp_idf.c"
        "${SDK_ROOT}/ports/zpeer_null.c"
        ${BOARD_SRCS}
    INCLUDE_DIRS
        "${SDK_ROOT}/ports"
        "${BOARD_DIR}"
        "${SDK_ROOT}/include/firmware-esp32-s3-dev"
    REQUIRES
        robotos_fw_prebuilt
        robotos_ai_prebuilt
        esp_driver_uart
        esp_driver_gpio
        esp_driver_usb_serial_jtag
        esp_app_format
        esp_timer
        esp_lcd
        esp_driver_spi
        esp_driver_ledc
        esp_driver_rmt
        esp_driver_i2s
        esp_driver_i2c
        esp_adc
        spi_flash
        esp_partition
        nvs_flash
)
target_compile_definitions(${COMPONENT_LIB} PUBLIC ROBOTOS_BOARD_${BOARD}=1)
target_link_options(${COMPONENT_LIB} INTERFACE
    "-Wl,-u,bsp_mic_enable"
    "-Wl,-u,bsp_audio_read"
    "-Wl,-u,bsp_mic_gain"
    "-Wl,-u,bsp_mic_mute"
    "-Wl,-u,bsp_imu_read"
)
