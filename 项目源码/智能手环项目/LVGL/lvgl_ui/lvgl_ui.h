#ifndef __LVGL_UI_H
#define __LVGL_UI_H

#include "stm32f4xx.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include <stdio.h>
#include <stdlib.h>
#include "usart.h"
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "queue.h"
#include "semphr.h"
#include "rtc.h"

/* 页面类型枚举 */
typedef enum {
    PAGE_MAIN = 0,          // 主页面（时间）
    PAGE_HEART_RATE,        // 心率页面
    PAGE_SPO2,              // 血氧页面
    PAGE_STEP,              // 计步页面
    PAGE_TIME_SETTINGS,     // 时间设置页面
    PAGE_TEMPERATURE,       // 温湿度页面
    PAGE_SETTINGS,          // 设置页面
	PAGE_SLEEP,             // 睡眠检测页面
    PAGE_SLEEP_MODE,        // 休眠页面
    PAGE_COUNT              // 页面总数
} PageType;


/* 系统时间结构体 */
typedef struct {
    uint16_t year;          // 年
    uint8_t month;          // 月
    uint8_t day;            // 日
    uint8_t hour;           // 时
    uint8_t minute;         // 分
    uint8_t second;         // 秒
    uint8_t weekend;        // 星期 (1-7)
} SystemContext;

/* 温湿度数据结构体 */
typedef struct {
    uint8_t temperature_h;      // 温度整数
	uint8_t temperature_l;      // 温度小数
    uint8_t humidity_h;         // 湿度整数
	uint8_t humidity_l;         // 湿度小数
} EnvironmentData;

/* 计步数据结构体 */
typedef struct {
    uint32_t steps;         // 步数
    float distance;         // 距离(km)
    float calories;        // 卡路里(kcal)
} StepData;

/* 睡眠数据结构体 */
typedef struct {
    uint32_t deep_sleep_duration;         // 睡眠时长(分钟)
	uint8_t sleep_quality_status;  		  // 睡眠质量(0:差，1：中；2：好)s
    // 清醒时间(分钟)
} SleepData;

/* 外部变量声明 */
extern SystemContext g_ctx;
extern SemaphoreHandle_t g_xMutex;
extern lv_obj_t *screen_list[PAGE_COUNT];
extern EnvironmentData g_env_data;
extern StepData g_step_data;
extern SleepData g_sleep_data;

/* 主页面全局组件 */
extern lv_obj_t *main_screen;
extern lv_obj_t *time_row;
extern lv_obj_t *time_label;
extern lv_obj_t *second_label;
extern lv_obj_t *ampm_label;
extern lv_obj_t *date_label;
extern lv_obj_t *weekday_label;

/* 心率页面全局组件 */
extern lv_obj_t *heart_rate_screen;
extern lv_obj_t *hr_title;
extern lv_obj_t *hr_value;
extern lv_obj_t *hr_unit;
extern lv_obj_t *hr_chart;
extern lv_chart_series_t *hr_series;

/* 血氧页面全局组件 */
extern lv_obj_t *spo2_screen;
extern lv_obj_t *spo2_title;
extern lv_obj_t *spo2_value;
extern lv_obj_t *spo2_unit;
extern lv_obj_t *spo2_chart;
extern lv_chart_series_t *spo2_series;

/* 计步页面全局组件 */
extern lv_obj_t *step_screen;
extern lv_obj_t *step_title;
extern lv_obj_t *step_value;
extern lv_obj_t *step_unit;
extern lv_obj_t *step_chart;
extern lv_chart_series_t *step_series;
extern lv_obj_t *calorie_value;
extern lv_obj_t *calorie_unit;
extern lv_obj_t *distance_value;
extern lv_obj_t *distance_unit;

/* 时间设置页面全局组件 */
extern lv_obj_t *time_settings_screen;
extern lv_obj_t *ts_title;
extern lv_obj_t *hour_slider;
extern lv_obj_t *hour_label;
extern lv_obj_t *minute_slider;
extern lv_obj_t *minute_label;
extern lv_obj_t *second_slider;
extern lv_obj_t *s_second_label;
extern lv_obj_t *apply_time_btn;
extern lv_obj_t *apply_time_label;

/* 温湿度页面全局组件 */
extern lv_obj_t *temperature_screen;
extern lv_obj_t *temp_title;
extern lv_obj_t *temp_value;
extern lv_obj_t *temp_unit;
extern lv_obj_t *humidity_value;
extern lv_obj_t *humidity_unit;

/* 睡眠检测页面全局组件 */
extern lv_obj_t *sleep_screen;
extern lv_obj_t *sleep_title;
extern lv_obj_t *sleep_status;
extern lv_obj_t *sleep_duration;
extern lv_obj_t *sleep_quality;
extern lv_obj_t *sleep_chart;
extern lv_chart_series_t *sleep_series;
extern lv_obj_t *deep_sleep;
extern lv_obj_t *light_sleep;
extern lv_obj_t *awake_time;

/* 休眠页面全局组件 */
extern lv_obj_t *sleep_mode_screen;
extern lv_obj_t *sleep_mode_label;

/* 设置页面全局组件 */
extern lv_obj_t *settings_screen;
extern lv_obj_t *settings_title;
extern lv_obj_t *main_btn;
extern lv_obj_t *hr_btn;
extern lv_obj_t *spo2_btn;
extern lv_obj_t *step_btn;
extern lv_obj_t *time_settings_btn;
extern lv_obj_t *temp_btn;
extern lv_obj_t *sleep_btn;
extern lv_obj_t *settings_back_btn;

/* 函数声明 */
void init_all_screens(void);
void load_screen(PageType page_type, lv_scr_load_anim_t anim_type);
void update_time_display(void);
void update_heart_rate_display(int heart_rate);
void update_spo2_display(int spo2);
void update_step_display(void);
void update_environment_display(uint8_t *temp_and_hum_data);
void update_sleep_display(uint8_t heart_rate, uint8_t spo2);
void set_current_time(uint8_t hour, uint8_t minute, uint8_t second);

#endif    