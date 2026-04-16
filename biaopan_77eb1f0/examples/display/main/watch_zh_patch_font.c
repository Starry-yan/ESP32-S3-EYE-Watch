/**
 * ESP32-S3-EYE 电子手表项目
 * 中文字体补丁文件
 * 
 * 由于 ESP32-S3 资源有限，这里使用简化的中文字符显示方案
 * 实际项目中可以使用 LVGL 的中文字体转换工具生成字体文件
 */

#include "lvgl.h"

// 声明中文字体（实际使用时需要通过 lvgl_font_conv 工具生成）
// 这里使用 LVGL 内置字体作为后备
LV_FONT_DECLARE(lv_font_montserrat_16)

/**
 * 中文字体补丁
 * 
 * 使用方法：
 * 1. 安装 lvgl_font_conv 工具：pip install lvgl_font_conv
 * 2. 生成中文字体：
 *    lvgl_font_conv --size 16 --range 0x4e00-0x9fff --format lvgl -o font_cn_16.c SimSun
 * 3. 将生成的文件包含到项目中
 * 
 * 常用中文字符 Unicode 范围：
 * - 常用汉字：0x4e00-0x9fff (20992 个字符)
 * - 扩展 A 区：0x3400-0x4dbf (6592 个字符)
 * - 数字和字母：0x0030-0x0039, 0x0041-0x005a, 0x0061-0x007a
 */

// 星期字符串（中文）
const char *watch_weekdays_cn[] = {
    "周一", "周二", "周三", "周四", "周五", "周六", "周日"
};

// 月份字符串（中文）
const char *watch_months_cn[] = {
    "一月", "二月", "三月", "四月", "五月", "六月",
    "七月", "八月", "九月", "十月", "十一月", "十二月"
};

// 模式字符串（中文）
const char *watch_mode_cn[] = {
    "表盘模式", "流体模式"
};

/**
 * 获取星期字符串
 * @param weekday 星期几 (0-6, 0=周一)
 * @return 星期字符串
 */
const char* watch_get_weekday_cn(int weekday)
{
    if (weekday < 0 || weekday > 6) return "未知";
    return watch_weekdays_cn[weekday];
}

/**
 * 获取月份字符串
 * @param month 月份 (1-12)
 * @return 月份字符串
 */
const char* watch_get_month_cn(int month)
{
    if (month < 1 || month > 12) return "未知";
    return watch_months_cn[month - 1];
}

/**
 * 获取模式字符串
 * @param mode 模式
 * @return 模式字符串
 */
const char* watch_get_mode_cn(int mode)
{
    if (mode < 0 || mode > 1) return "未知模式";
    return watch_mode_cn[mode];
}

/**
 * 创建中文字体（示例函数）
 * 
 * 实际使用中，应该使用 LVGL 字体转换工具生成字体文件
 * 这里提供一个示例，展示如何声明和使用字体
 */
void watch_font_init(void)
{
    // 如果使用自定义中文字体，在这里初始化
    // 例如：
    // extern lv_font_t my_cn_font;
    // lv_obj_set_style_text_font(label, &my_cn_font, 0);
    
    // 当前使用 LVGL 内置的 montserrat 字体（仅支持英文）
    // 中文显示需要使用特殊处理或外部字体文件
}