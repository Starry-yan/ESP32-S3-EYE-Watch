# ESP32-S3-EYE 电子手表项目
# 主程序组件 CMakeLists.txt

idf_component_register(
    SRCS
        "main.c"
        "watch_face.c"
        "watch_zh_patch_font.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        esp_lcd
        esp_lvgl_port
        bsp_esp32_s3_eye
        esp_button
        driver
        esp_timer
)