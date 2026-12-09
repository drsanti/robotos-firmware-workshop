get_filename_component(SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
idf_component_register(
    INCLUDE_DIRS
        "${SDK_ROOT}/include/firmware-esp32-s3-dev/ai"
        "${SDK_ROOT}/models"
    REQUIRES robotos_fw_prebuilt esp_timer freertos log esp_partition spi_flash
)
foreach(_lib
    robotos_ai
    robotos_speech
    robotos_ml
    robotos_imu
    robotos_imu_features
    robotos_kws_features
    robotos_tflm
    espressif__esp-tflite-micro
    espressif__esp-nn
)
    if(EXISTS "${SDK_ROOT}/lib/lib${_lib}.a")
        add_prebuilt_library(${_lib}_lib "${SDK_ROOT}/lib/lib${_lib}.a"
            REQUIRES robotos_fw_prebuilt esp_timer freertos log esp_partition spi_flash)
        target_link_libraries(${COMPONENT_LIB} INTERFACE ${_lib}_lib)
    endif()
endforeach()
target_link_libraries(${COMPONENT_LIB} INTERFACE stdc++ m)
