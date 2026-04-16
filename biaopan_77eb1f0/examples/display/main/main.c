/**
 * ESP32-S3-EYE 电子手表项目
 * 应用入口文件
 * 
 * 功能：
 * - 初始化 BSP（显示屏、按键、IMU）
 * - 初始化 LVGL 图形库
 * - 创建手表主任务
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_check.h"
#include "esp_spiffs.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"

#include "esp_lvgl_port.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"

#include "bsp/esp32_s3_eye.h"
#include "bsp/button.h"

#include "watch_face.h"

static const char *TAG = "main";

// 手表任务栈大小
#define WATCH_TASK_STACK_SIZE 8192
// 手表任务优先级
#define WATCH_TASK_PRIORITY 5

// 事件组
static EventGroupHandle_t s_event_group;

// 事件位定义
#define WATCH_MODE_CHANGED_BIT (1 << 0)
#define FLUID_RESET_BIT (1 << 1)
#define THEME_CHANGED_BIT (1 << 2)

/**
 * 初始化事件组
 */
static void event_group_init(void)
{
    s_event_group = xEventGroupCreate();
    ESP_ASSERT(s_event_group != NULL);
}

/**
 * 初始化 SPIFFS 文件系统（用于存储字体等资源）
 */
static void spiffs_init(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 5,
        .format_if_mount_failed = true
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGW(TAG, "Failed to mount or format SPIFFS");
        } else {
            ESP_LOGW(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
        }
    }
}

/**
 * 初始化 LVGL 图形库
 */
static void lvgl_init(void)
{
    ESP_LOGI(TAG, "Initializing LVGL...");
    
    // 初始化 LVGL 端口
    ESP_ERROR_CHECK(lvgl_port_init());
    
    // 添加显示屏
    bsp_display_cfg_t disp_cfg = {
        .buf_size = 240 * 40,  // 缓冲区大小
        .full_buf_size = 240 * 320,  // 全缓冲区
        .flags = {
            .buff_dma = 1,
            .buff_spiram = 0,
            .sw_rotate = 0,
            .full_buf = 0
        }
    };
    
    bsp_display_start_with_config(&disp_cfg);
    
    ESP_LOGI(TAG, "LVGL initialized");
}

/**
 * 初始化按键
 */
static void button_init(void)
{
    ESP_LOGI(TAG, "Initializing buttons...");
    
    // ESP32-S3-EYE 有 4 个按键：MENU, PLAY, UP, DOWN
    // 按键初始化由 BSP 自动处理
    
    ESP_LOGI(TAG, "Buttons initialized");
}

/**
 * 初始化 IMU 传感器
 */
static void imu_init(void)
{
    ESP_LOGI(TAG, "Initializing IMU...");
    
    // IMU 初始化由 watch_face 模块处理
    // 这里只需要确保 I2C 总线已初始化
    
    ESP_LOGI(TAG, "IMU initialization pending");
}

/**
 * 手表主任务
 * 负责表盘显示、按键处理、流体模拟等
 */
static void watch_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Watch task started");
    
    // 初始化手表模块
    watch_face_init();
    
    EventBits_t uxBits;
    
    while (1) {
        // 等待事件
        uxBits = xEventGroupWaitBits(
            s_event_group,
            WATCH_MODE_CHANGED_BIT | FLUID_RESET_BIT | THEME_CHANGED_BIT,
            pdTRUE,  // 清除事件位
            pdFALSE,  // 任一事件触发
            pdMS_TO_TICKS(100)  // 超时时间
        );
        
        // 处理模式切换
        if (uxBits & WATCH_MODE_CHANGED_BIT) {
            watch_face_toggle_mode();
        }
        
        // 处理流体重置
        if (uxBits & FLUID_RESET_BIT) {
            watch_face_reset_fluid();
        }
        
        // 处理主题切换
        if (uxBits & THEME_CHANGED_BIT) {
            watch_face_toggle_theme();
        }
    }
}

/**
 * 按键回调函数
 */
static void menu_button_cb(button_handle_t btn, bsp_button_event_t event)
{
    if (event == BSP_BUTTON_PRESSED) {
        ESP_LOGI(TAG, "MENU button pressed");
        xEventGroupSetBits(s_event_group, WATCH_MODE_CHANGED_BIT);
    }
}

static void play_button_cb(button_handle_t btn, bsp_button_event_t event)
{
    if (event == BSP_BUTTON_SHORT_PRESS) {
        ESP_LOGI(TAG, "PLAY button short press");
        xEventGroupSetBits(s_event_group, THEME_CHANGED_BIT);
    } else if (event == BSP_BUTTON_LONG_PRESS) {
        ESP_LOGI(TAG, "PLAY button long press");
        xEventGroupSetBits(s_event_group, FLUID_RESET_BIT);
    }
}

static void up_button_cb(button_handle_t btn, bsp_button_event_t event)
{
    if (event == BSP_BUTTON_PRESSED) {
        ESP_LOGI(TAG, "UP button pressed");
        watch_face_rotate_gravity(10.0f);
    }
}

static void down_button_cb(button_handle_t btn, bsp_button_event_t event)
{
    if (event == BSP_BUTTON_PRESSED) {
        ESP_LOGI(TAG, "DOWN button pressed");
        watch_face_rotate_gravity(-10.0f);
    }
}

/**
 * 注册按键回调
 */
static void register_button_callbacks(void)
{
    // 获取按键句柄
    button_handle_t btn_menu = bsp_get_button(BSP_BUTTON_MENU);
    button_handle_t btn_play = bsp_get_button(BSP_BUTTON_PLAY);
    button_handle_t btn_up = bsp_get_button(BSP_BUTTON_UP);
    button_handle_t btn_down = bsp_get_button(BSP_BUTTON_DOWN);
    
    // 注册回调
    if (btn_menu) {
        button_register_callback(btn_menu, menu_button_cb, NULL);
    }
    if (btn_play) {
        button_register_callback(btn_play, play_button_cb, NULL);
    }
    if (btn_up) {
        button_register_callback(btn_up, up_button_cb, NULL);
    }
    if (btn_down) {
        button_register_callback(btn_down, down_button_cb, NULL);
    }
}

/**
 * 应用主函数
 */
void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  ESP32-S3-EYE Electronic Watch");
    ESP_LOGI(TAG, "  Watch Face + Fluid Simulation");
    ESP_LOGI(TAG, "========================================");
    
    // 初始化事件组
    event_group_init();
    
    // 初始化 SPIFFS
    spiffs_init();
    
    // 初始化 LVGL
    lvgl_init();
    
    // 初始化 IMU
    imu_init();
    
    // 初始化按键
    button_init();
    
    // 注册按键回调
    register_button_callbacks();
    
    // 创建手表任务
    xTaskCreate(watch_task, "watch_task", WATCH_TASK_STACK_SIZE, NULL, WATCH_TASK_PRIORITY, NULL);
    
    ESP_LOGI(TAG, "System started!");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Controls:");
    ESP_LOGI(TAG, "  MENU  - Toggle watch/fluid mode");
    ESP_LOGI(TAG, "  PLAY  - Switch theme (short press)");
    ESP_LOGI(TAG, "  PLAY  - Reset fluid (long press)");
    ESP_LOGI(TAG, "  UP    - Rotate gravity +10°");
    ESP_LOGI(TAG, "  DOWN  - Rotate gravity -10°");
    ESP_LOGI(TAG, "========================================");
}