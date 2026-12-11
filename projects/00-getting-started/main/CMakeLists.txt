idf_component_register(
    SRCS "main.c" "ui_plain.c"
    INCLUDE_DIRS "."
    REQUIRES robotos_bsp nvs_flash
)
