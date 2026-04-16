/**
 * ESP32-S3-EYE 电子手表项目
 * 表盘模块头文件
 * 
 * 功能：
 * - 表盘模式：显示时间、日期、状态
 * - 流体模式：基于 IMU 的粒子流体模拟
 * - 按键处理
 */

#ifndef WATCH_FACE_H
#define WATCH_FACE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 手表模式枚举
typedef enum {
    WATCH_MODE_WATCH = 0,   // 表盘模式
    WATCH_MODE_FLUID,       // 流体模式
    WATCH_MODE_MAX
} watch_mode_t;

// 表盘主题枚举
typedef enum {
    WATCH_THEME_CLASSIC = 0,   // 经典主题
    WATCH_THEME_MODERN,        // 现代主题
    WATCH_THEME_MAX
} watch_theme_t;

/**
 * 初始化手表模块
 * 包括 IMU 初始化、LVGL 界面创建等
 */
void watch_face_init(void);

/**
 * 切换手表模式（表盘 <-> 流体）
 */
void watch_face_toggle_mode(void);

/**
 * 切换表盘主题
 */
void watch_face_toggle_theme(void);

/**
 * 重置流体模拟
 */
void watch_face_reset_fluid(void);

/**
 * 旋转重力方向
 * @param angle 旋转角度（度），正值为顺时针，负值为逆时针
 */
void watch_face_rotate_gravity(float angle);

/**
 * 设置系统时间
 * @param year 年（如 2026）
 * @param month 月（1-12）
 * @param day 日（1-31）
 * @param hour 时（0-23）
 * @param minute 分（0-59）
 * @param second 秒（0-59）
 */
void watch_face_set_time(uint16_t year, uint8_t month, uint8_t day,
                         uint8_t hour, uint8_t minute, uint8_t second);

/**
 * 获取当前模式
 * @return 当前手表模式
 */
watch_mode_t watch_face_get_mode(void);

/**
 * 获取当前主题
 * @return 当前表盘主题
 */
watch_theme_t watch_face_get_theme(void);

#ifdef __cplusplus
}
#endif

#endif // WATCH_FACE_H