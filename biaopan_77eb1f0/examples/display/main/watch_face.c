/**
 * ESP32-S3-EYE 电子手表项目
 * 表盘模块实现文件
 *
 * 功能：
 * - 表盘模式：显示时间、日期、状态
 * - 流体模式：基于 IMU 的粒子流体模拟
 * - 按键处理
 */

#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "esp_lvgl_port.h"
#include "lvgl.h"

#include "bsp/button.h"
#include "bsp/esp32_s3_eye.h"

#include "watch_face.h"

// 引入中文字体
#include "watch_zh_patch_font.c"

static const char *TAG = "watch_face";

// 屏幕尺寸
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320

// 流体粒子数量
#define FLUID_PARTICLE_COUNT 80
// 流体粒子最大速度
#define FLUID_MAX_SPEED 3.0f
// 流体粒子大小
#define FLUID_PARTICLE_SIZE 6

// 时间更新间隔 (ms)
#define TIME_UPDATE_INTERVAL 1000
// 流体更新间隔 (ms)
#define FLUID_UPDATE_INTERVAL 30

// 当前手表状态
static watch_mode_t s_current_mode = WATCH_MODE_WATCH;
static watch_theme_t s_current_theme = WATCH_THEME_CLASSIC;

// LVGL 对象
static lv_obj_t *main_screen = NULL;
static lv_obj_t *watch_label = NULL;
static lv_obj_t *date_label = NULL;
static lv_obj_t *status_label = NULL;
static lv_obj_t *fluid_canvas = NULL;

// 流体粒子数组
typedef struct
{
    float x, y;   // 位置
    float vx, vy; // 速度
    float ax, ay; // 加速度
} particle_t;

static particle_t s_particles[FLUID_PARTICLE_COUNT];

// 重力方向（弧度）
static float s_gravity_angle = 0.0f;

// 时间
static struct
{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} s_current_time = {2026, 4, 13, 12, 0, 0};

// 定时器
static esp_timer_handle_t s_time_timer = NULL;
static esp_timer_handle_t s_fluid_timer = NULL;

// 前向声明
static void update_watch_display(void);
static void update_fluid_display(void);
static void fluid_simulation_step(void);

/**
 * 初始化时间
 */
static void time_init(void)
{
    // 获取系统时间（实际项目中应从 RTC 或 NTP 获取）
    s_current_time.year = 2026;
    s_current_time.month = 4;
    s_current_time.day = 13;
    s_current_time.hour = 12;
    s_current_time.minute = 0;
    s_current_time.second = 0;
}

/**
 * 更新时间（模拟时间流逝）
 */
static void update_time(void)
{
    s_current_time.second++;
    if (s_current_time.second >= 60)
    {
        s_current_time.second = 0;
        s_current_time.minute++;
        if (s_current_time.minute >= 60)
        {
            s_current_time.minute = 0;
            s_current_time.hour++;
            if (s_current_time.hour >= 24)
            {
                s_current_time.hour = 0;
                s_current_time.day++;
                // 简化：每月 30 天
                if (s_current_time.day > 30)
                {
                    s_current_time.day = 1;
                    s_current_time.month++;
                    if (s_current_time.month > 12)
                    {
                        s_current_time.month = 1;
                        s_current_time.year++;
                    }
                }
            }
        }
    }
}

/**
 * 初始化流体粒子
 */
static void fluid_init(void)
{
    srand(esp_timer_get_time());

    for (int i = 0; i < FLUID_PARTICLE_COUNT; i++)
    {
        s_particles[i].x = (float)(rand() % SCREEN_WIDTH);
        s_particles[i].y = (float)(rand() % SCREEN_HEIGHT);
        s_particles[i].vx = 0.0f;
        s_particles[i].vy = 0.0f;
        s_particles[i].ax = 0.0f;
        s_particles[i].ay = 0.0f;
    }

    s_gravity_angle = 0.0f; // 重力向下
}

/**
 * 重置流体
 */
void watch_face_reset_fluid(void)
{
    ESP_LOGI(TAG, "Resetting fluid simulation");
    lvgl_port_lock(0);
    fluid_init();
    lvgl_port_unlock();
}

/**
 * 旋转重力方向
 */
void watch_face_rotate_gravity(float angle_deg)
{
    s_gravity_angle += angle_deg * M_PI / 180.0f;
    // 限制角度范围
    while (s_gravity_angle > M_PI)
        s_gravity_angle -= 2 * M_PI;
    while (s_gravity_angle < -M_PI)
        s_gravity_angle += 2 * M_PI;

    ESP_LOGI(TAG, "Gravity angle: %.2f degrees", s_gravity_angle * 180.0f / M_PI);
}

/**
 * 流体模拟单步计算
 */
static void fluid_simulation_step(void)
{
    // 计算重力分量
    float gx = sinf(s_gravity_angle) * 0.1f;
    float gy = -cosf(s_gravity_angle) * 0.1f;

    for (int i = 0; i < FLUID_PARTICLE_COUNT; i++)
    {
        particle_t *p = &s_particles[i];

        // 应用重力
        p->ax = gx;
        p->ay = gy;

        // 更新速度
        p->vx += p->ax;
        p->vy += p->ay;

        // 速度限制
        float speed = sqrtf(p->vx * p->vx + p->vy * p->vy);
        if (speed > FLUID_MAX_SPEED)
        {
            p->vx = p->vx / speed * FLUID_MAX_SPEED;
            p->vy = p->vy / speed * FLUID_MAX_SPEED;
        }

        // 添加阻尼
        p->vx *= 0.98f;
        p->vy *= 0.98f;

        // 更新位置
        p->x += p->vx;
        p->y += p->vy;

        // 边界碰撞
        if (p->x < FLUID_PARTICLE_SIZE)
        {
            p->x = FLUID_PARTICLE_SIZE;
            p->vx = -p->vx * 0.7f;
        }
        if (p->x > SCREEN_WIDTH - FLUID_PARTICLE_SIZE)
        {
            p->x = SCREEN_WIDTH - FLUID_PARTICLE_SIZE;
            p->vx = -p->vx * 0.7f;
        }
        if (p->y < FLUID_PARTICLE_SIZE)
        {
            p->y = FLUID_PARTICLE_SIZE;
            p->vy = -p->vy * 0.7f;
        }
        if (p->y > SCREEN_HEIGHT - FLUID_PARTICLE_SIZE)
        {
            p->y = SCREEN_HEIGHT - FLUID_PARTICLE_SIZE;
            p->vy = -p->vy * 0.7f;
        }
    }

    // 粒子间简单碰撞（简化版）
    for (int i = 0; i < FLUID_PARTICLE_COUNT; i++)
    {
        for (int j = i + 1; j < FLUID_PARTICLE_COUNT; j++)
        {
            particle_t *p1 = &s_particles[i];
            particle_t *p2 = &s_particles[j];

            float dx = p2->x - p1->x;
            float dy = p2->y - p1->y;
            float dist = sqrtf(dx * dx + dy * dy);
            float min_dist = FLUID_PARTICLE_SIZE * 2;

            if (dist < min_dist && dist > 0.001f)
            {
                // 推开粒子
                float overlap = min_dist - dist;
                float nx = dx / dist;
                float ny = dy / dist;

                p1->x -= nx * overlap * 0.5f;
                p1->y -= ny * overlap * 0.5f;
                p2->x += nx * overlap * 0.5f;
                p2->y += ny * overlap * 0.5f;
            }
        }
    }
}

/**
 * 时间定时器回调
 */
static void time_timer_callback(void *arg)
{
    update_time();
    update_watch_display();
}

/**
 * 流体定时器回调
 */
static void fluid_timer_callback(void *arg)
{
    lvgl_port_lock(0);
    fluid_simulation_step();
    update_fluid_display();
    lvgl_port_unlock();
}

/**
 * 创建表盘界面
 */
static void create_watch_ui(void)
{
    // 创建主屏幕
    main_screen = lv_obj_create(NULL);
    lv_obj_set_size(main_screen, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_bg_color(main_screen, lv_color_hex(0x1A1A2E), 0);
    lv_obj_set_style_border_width(main_screen, 0, 0);

    // 创建时间标签
    watch_label = lv_label_create(main_screen);
    lv_label_set_text(watch_label, "12:00");
    lv_obj_set_style_text_color(watch_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(watch_label, &lv_font_montserrat_48, 0);
    lv_obj_align(watch_label, LV_ALIGN_CENTER, 0, -40);

    // 创建日期标签
    date_label = lv_label_create(main_screen);
    lv_label_set_text(date_label, "2026-04-13 周日");
    lv_obj_set_style_text_color(date_label, lv_color_hex(0xA0A0A0), 0);
    lv_obj_set_style_text_font(date_label, &lv_font_montserrat_16, 0);
    lv_obj_align(date_label, LV_ALIGN_CENTER, 0, 20);

    // 创建状态标签
    status_label = lv_label_create(main_screen);
    lv_label_set_text(status_label, "MODE: WATCH");
    lv_obj_set_style_text_color(status_label, lv_color_hex(0x00FF88), 0);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);
    lv_obj_align(status_label, LV_ALIGN_BOTTOM_MID, 0, -10);

    // 创建流体 Canvas（初始隐藏）
    fluid_canvas = lv_canvas_create(main_screen);
    lv_canvas_set_buffer(fluid_canvas, NULL, SCREEN_WIDTH, SCREEN_HEIGHT, LV_IMG_CF_TRUE_COLOR);
    lv_obj_set_size(fluid_canvas, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_align(fluid_canvas, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(fluid_canvas, LV_OBJ_FLAG_HIDDEN);

    lv_scr_load(main_screen);
}

/**
 * 更新表盘显示
 */
static void update_watch_display(void)
{
    if (watch_label && date_label && status_label)
    {
        char time_str[16];
        char date_str[32];

        snprintf(time_str, sizeof(time_str), "%02d:%02d", s_current_time.hour, s_current_time.minute);

        const char *weekdays[] = {"周一", "周二", "周三", "周四", "周五", "周六", "周日"};
        int weekday = (s_current_time.day + 3) % 7; // 简化计算
        snprintf(date_str, sizeof(date_str), "%04d-%02d-%02d %s", s_current_time.year, s_current_time.month,
                 s_current_time.day, weekdays[weekday]);

        lv_label_set_text(watch_label, time_str);
        lv_label_set_text(date_label, date_str);

        const char *mode_str = (s_current_mode == WATCH_MODE_WATCH) ? "MODE: WATCH" : "MODE: FLUID";
        lv_label_set_text(status_label, mode_str);
    }
}

/**
 * 更新流体显示
 */
static void update_fluid_display(void)
{
    if (!fluid_canvas)
        return;

    // 创建图像缓冲区
    static lv_color_t buf[SCREEN_WIDTH * SCREEN_HEIGHT];

    // 清空背景
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++)
    {
        buf[i] = lv_color_hex(0x1A1A2E);
    }

    // 绘制粒子
    for (int i = 0; i < FLUID_PARTICLE_COUNT; i++)
    {
        int px = (int)s_particles[i].x;
        int py = (int)s_particles[i].y;

        // 绘制圆形粒子
        for (int dy = -FLUID_PARTICLE_SIZE; dy <= FLUID_PARTICLE_SIZE; dy++)
        {
            for (int dx = -FLUID_PARTICLE_SIZE; dx <= FLUID_PARTICLE_SIZE; dx++)
            {
                if (dx * dx + dy * dy <= FLUID_PARTICLE_SIZE * FLUID_PARTICLE_SIZE)
                {
                    int x = px + dx;
                    int y = py + dy;
                    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT)
                    {
                        // 根据速度设置颜色
                        float speed =
                            sqrtf(s_particles[i].vx * s_particles[i].vx + s_particles[i].vy * s_particles[i].vy);
                        uint8_t r = (uint8_t)(100 + speed * 30);
                        uint8_t g = (uint8_t)(200 + speed * 20);
                        uint8_t b = (uint8_t)(255 - speed * 20);
                        buf[y * SCREEN_WIDTH + x] = lv_color_hex((r << 16) | (g << 8) | b);
                    }
                }
            }
        }
    }

    // 更新 Canvas
    lv_canvas_set_buffer(fluid_canvas, buf, SCREEN_WIDTH, SCREEN_HEIGHT, LV_IMG_CF_TRUE_COLOR);
    lv_canvas_fill_bg(fluid_canvas, lv_color_hex(0x1A1A2E), LV_OPA_COVER);
}

/**
 * 切换到表盘模式
 */
static void switch_to_watch_mode(void)
{
    ESP_LOGI(TAG, "Switching to WATCH mode");
    lv_obj_clear_flag(fluid_canvas, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(main_screen, LV_OBJ_FLAG_HIDDEN);
}

/**
 * 切换到流体模式
 */
static void switch_to_fluid_mode(void)
{
    ESP_LOGI(TAG, "Switching to FLUID mode");
    lv_obj_add_flag(fluid_canvas, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(main_screen, LV_OBJ_FLAG_HIDDEN);
}

/**
 * 切换手表模式
 */
void watch_face_toggle_mode(void)
{
    s_current_mode = (s_current_mode == WATCH_MODE_WATCH) ? WATCH_MODE_FLUID : WATCH_MODE_WATCH;

    lvgl_port_lock(0);
    if (s_current_mode == WATCH_MODE_WATCH)
    {
        switch_to_watch_mode();
    }
    else
    {
        switch_to_fluid_mode();
    }
    lvgl_port_unlock();
}

/**
 * 切换表盘主题
 */
void watch_face_toggle_theme(void)
{
    s_current_theme = (s_current_theme == WATCH_THEME_CLASSIC) ? WATCH_THEME_MODERN : WATCH_THEME_CLASSIC;

    ESP_LOGI(TAG, "Theme changed to: %s", s_current_theme == WATCH_THEME_CLASSIC ? "CLASSIC" : "MODERN");

    lvgl_port_lock(0);

    if (s_current_theme == WATCH_THEME_CLASSIC)
    {
        lv_obj_set_style_bg_color(main_screen, lv_color_hex(0x1A1A2E), 0);
        lv_obj_set_style_text_color(watch_label, lv_color_hex(0xFFFFFF), 0);
    }
    else
    {
        lv_obj_set_style_bg_color(main_screen, lv_color_hex(0x0D0D1A), 0);
        lv_obj_set_style_text_color(watch_label, lv_color_hex(0xFFD700), 0);
    }

    lvgl_port_unlock();
}

/**
 * 获取当前模式
 */
watch_mode_t watch_face_get_mode(void)
{
    return s_current_mode;
}

/**
 * 获取当前主题
 */
watch_theme_t watch_face_get_theme(void)
{
    return s_current_theme;
}

/**
 * 设置系统时间
 */
void watch_face_set_time(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second)
{
    s_current_time.year = year;
    s_current_time.month = month;
    s_current_time.day = day;
    s_current_time.hour = hour;
    s_current_time.minute = minute;
    s_current_time.second = second;

    update_watch_display();
}

/**
 * 初始化手表模块
 */
void watch_face_init(void)
{
    ESP_LOGI(TAG, "Initializing watch face...");

    // 初始化时间
    time_init();

    // 初始化流体
    fluid_init();

    // 创建 UI
    lvgl_port_lock(0);
    create_watch_ui();
    lvgl_port_unlock();

    // 创建时间定时器
    esp_timer_create_args_t time_timer_args = {.callback = time_timer_callback,
                                               .arg = NULL,
                                               .dispatch_method = ESP_TIMER_TASK,
                                               .name = "time_timer",
                                               .skip_unhandled_events = true};
    esp_timer_create(&time_timer_args, &s_time_timer);
    esp_timer_start_periodic(s_time_timer, TIME_UPDATE_INTERVAL * 1000);

    // 创建流体定时器
    esp_timer_create_args_t fluid_timer_args = {.callback = fluid_timer_callback,
                                                .arg = NULL,
                                                .dispatch_method = ESP_TIMER_TASK,
                                                .name = "fluid_timer",
                                                .skip_unhandled_events = true};
    esp_timer_create(&fluid_timer_args, &s_fluid_timer);
    esp_timer_start_periodic(s_fluid_timer, FLUID_UPDATE_INTERVAL * 1000);

    ESP_LOGI(TAG, "Watch face initialized");
    ESP_LOGI(TAG, "Current mode: %s", s_current_mode == WATCH_MODE_WATCH ? "WATCH" : "FLUID");
}