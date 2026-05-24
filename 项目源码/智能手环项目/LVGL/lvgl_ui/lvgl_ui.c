#include "lvgl_ui.h"
#include "rtc.h"
#include "usart.h"
#include "MPU6050.h"
#include "FreeRTOS.h"
#include "event_groups.h"


// 定义事件标志位（每个位代表一个事件）
#define HRSP_BIT    (1 << 0)  // 第0位：心率 血氧
#define STEP_BIT    (1 << 1)  // 第1位：计步
#define RTC_BIT     (1 << 2)  // 第2位：RTC
#define DHT11_BIT   (1 << 3)  // 第3位：DHT11
#define TASK_CLEAR_BIT          (0x00)   // 清空
// 创建事件组句柄
extern EventGroupHandle_t g_xEventGroup;


/* 全局变量定义 */
SystemContext g_ctx = {0};      // 时间结构体
extern SemaphoreHandle_t g_xMutex; // 互斥锁，初始化为NULL
EnvironmentData g_env_data = {0}; // 环境数据
StepData g_step_data = {0};       // 计步数据
SleepData g_sleep_data = {0};     // 睡眠数据

/* 全局屏幕数组定义 */
lv_obj_t *screen_list[PAGE_COUNT] = {0};

/* 当前激活页面 */
volatile PageType current_page = PAGE_MAIN;


/* 主页面全局组件定义 */
lv_obj_t *main_screen = NULL;
lv_obj_t *time_row = NULL;
lv_obj_t *time_label = NULL;
lv_obj_t *second_label = NULL;
lv_obj_t *ampm_label = NULL;
lv_obj_t *date_label = NULL;
lv_obj_t *weekday_label = NULL;

/* 心率页面全局组件定义 */
lv_obj_t *heart_rate_screen = NULL;
lv_obj_t *hr_title = NULL;
lv_obj_t *hr_value = NULL;
lv_obj_t *hr_unit = NULL;
lv_obj_t *hr_chart = NULL;
lv_chart_series_t *hr_series = NULL;

/* 血氧页面全局组件定义 */
lv_obj_t *spo2_screen = NULL;
lv_obj_t *spo2_title = NULL;
lv_obj_t *spo2_value = NULL;
lv_obj_t *spo2_unit = NULL;
lv_obj_t *spo2_chart = NULL;
lv_chart_series_t *spo2_series = NULL;

/* 计步页面全局组件定义 */
lv_obj_t *step_screen = NULL;
lv_obj_t *step_title = NULL;
lv_obj_t *step_value = NULL;
lv_obj_t *step_unit = NULL;
//lv_obj_t *step_chart = NULL;
//lv_chart_series_t *step_series = NULL;
//lv_obj_t *calorie_value = NULL;
//lv_obj_t *calorie_unit = NULL;
//lv_obj_t *distance_value = NULL;
//lv_obj_t *distance_unit = NULL;

/* 时间设置页面全局组件定义 */
lv_obj_t *time_settings_screen = NULL;
lv_obj_t *ts_title = NULL;
lv_obj_t *hour_slider = NULL;
lv_obj_t *hour_label = NULL;
lv_obj_t *minute_slider = NULL;
lv_obj_t *minute_label = NULL;
lv_obj_t *second_slider = NULL;
lv_obj_t *s_second_label = NULL;
//lv_obj_t *year_slider = NULL;
//lv_obj_t *year_label = NULL;
//lv_obj_t *month_slider = NULL;
//lv_obj_t *month_label = NULL;
//lv_obj_t *day_slider = NULL;
//lv_obj_t *day_label = NULL;
//lv_obj_t *week_slider = NULL;
//lv_obj_t *week_label = NULL;
lv_obj_t *apply_time_btn = NULL;
lv_obj_t *apply_time_label = NULL;

/* 温湿度页面全局组件定义 */
lv_obj_t *temperature_screen = NULL;
lv_obj_t *temp_title = NULL;
lv_obj_t *temp_value = NULL;
lv_obj_t *temp_unit = NULL;
lv_obj_t *humidity_value = NULL;
lv_obj_t *humidity_unit = NULL;

/* 睡眠检测页面全局组件定义 */
lv_obj_t *sleep_screen = NULL;
lv_obj_t *sleep_title = NULL;
//lv_obj_t *sleep_status = NULL;
lv_obj_t *sleep_duration = NULL;
lv_obj_t *sleep_quality = NULL;
//lv_obj_t *sleep_chart = NULL;
//lv_chart_series_t *sleep_series = NULL;
//lv_obj_t *deep_sleep = NULL;
//lv_obj_t *light_sleep = NULL;
//lv_obj_t *awake_time = NULL;

/* 休眠页面全局组件定义 */
lv_obj_t *sleep_mode_screen = NULL;
//lv_obj_t *sleep_mode_label = NULL;

/* 设置页面全局组件定义 */
lv_obj_t *settings_screen = NULL;
lv_obj_t *settings_title = NULL;
lv_obj_t *main_btn = NULL;
lv_obj_t *hr_btn = NULL;
lv_obj_t *spo2_btn = NULL;
lv_obj_t *step_btn = NULL;
lv_obj_t *time_settings_btn = NULL;
lv_obj_t *temp_btn = NULL;
lv_obj_t *settings_back_btn = NULL;
lv_obj_t *sleep_btn = NULL;
/* 字体声明 */
LV_FONT_DECLARE(my_font_ttf);



/* 屏幕切换回调函数 */
static void screen_switch_callback(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    PageType target_page = (PageType)lv_obj_get_user_data(obj);
    
	// 事件组控制任务
//	if(target_page == PAGE_HEART_RATE || target_page == PAGE_SPO2)
//		xEventGroupSetBits(g_xEventGroup, HRSP_BIT);//心率血氧
//	if(target_page == PAGE_STEP)
//		xEventGroupSetBits(g_xEventGroup, STEP_BIT);//计步
//	if(target_page == PAGE_MAIN)
//		xEventGroupSetBits(g_xEventGroup, RTC_BIT);//RTC
//	if(target_page == PAGE_TEMPERATURE)
//		xEventGroupSetBits(g_xEventGroup, DHT11_BIT);//RTC
	
	//跳转屏幕
	load_screen(target_page, LV_SCR_LOAD_ANIM_OVER_LEFT);
	
}

/* 时间标签点击回调函数 */
static void time_label_click_callback(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
		
		// 进入设置页面清除事件组
		xEventGroupSetBits(g_xEventGroup, TASK_CLEAR_BIT);
		
        load_screen(PAGE_SETTINGS, LV_SCR_LOAD_ANIM_OVER_RIGHT);
    }
	
}

/* 应用时间设置回调函数 */
static void apply_time_callback(lv_event_t *e) {
	// 获取小时、分钟、秒
    uint8_t hour = lv_slider_get_value(hour_slider);
    uint8_t minute = lv_slider_get_value(minute_slider);
    uint8_t second = lv_slider_get_value(second_slider);
	// 获取年、月、日、星期
    uint16_t year = g_ctx.year-2000;
    uint8_t month = g_ctx.month;
    uint8_t day = g_ctx.day;
    uint8_t weekend = g_ctx.weekend;
	
	// 申请互斥锁
//    if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        printf("[set_time]%04d-%02d-%02d %02d:%02d:%02d 星期:%d \r\n", 
               year+2000, month, day, hour, minute, second, weekend);
        
        // 重置RTC时间
        Reset_Rtc_Init(hour, minute, second, year, month, day, weekend);
        
//        // 释放互斥锁
//        xSemaphoreGive(g_xMutex);
        
        // 更新全局时间上下文
//        g_ctx.hour = hour;
//        g_ctx.minute = minute;
//        g_ctx.second = second;
//        g_ctx.year = year;
//        g_ctx.month = month;
//        g_ctx.day = day;
//        g_ctx.weekend = weekend;
        
        // 切换回主页面并更新时间显示
        load_screen(PAGE_MAIN, LV_SCR_LOAD_ANIM_OVER_LEFT);
//        update_time_display();
//		
//    } else {
//        printf("设置时间失败：获取互斥锁超时\n");
//    }
}

/* 滑块值变化回调函数 */
static void slider_event_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    char buf[16];
    
    if(slider == hour_slider) {
        snprintf(buf, sizeof(buf), "小时 : %02d", lv_slider_get_value(slider));
        lv_label_set_text(hour_label, buf);
    } else if(slider == minute_slider) {
        snprintf(buf, sizeof(buf), "分钟 : %02d", lv_slider_get_value(slider));
        lv_label_set_text(minute_label, buf);
    } else if(slider == second_slider) {
        snprintf(buf, sizeof(buf), "秒钟 : %02d", lv_slider_get_value(slider));
        lv_label_set_text(s_second_label, buf);
    }
//	else if(slider == year_slider) {
//        snprintf(buf, sizeof(buf), "年份 : %04d", lv_slider_get_value(slider));
//        lv_label_set_text(year_label, buf);
//    }else if(slider == month_slider) {
//        snprintf(buf, sizeof(buf), "月份 : %02d", lv_slider_get_value(slider));
//        lv_label_set_text(month_label, buf);
//    }else if(slider == day_slider) {
//        snprintf(buf, sizeof(buf), "日期 : %02d", lv_slider_get_value(slider));
//        lv_label_set_text(day_label, buf);
//    }else if(slider == week_slider) {
//        snprintf(buf, sizeof(buf), "星期 : %01d", lv_slider_get_value(slider));
//        lv_label_set_text(week_label, buf);
//    }
}

/* 创建主页面（时间显示） */
static lv_obj_t *create_main_screen(void) {
    // 创建新屏幕
    main_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(main_screen, lv_color_hex(0x2D3250), 0);
    lv_obj_set_style_bg_grad_color(main_screen, lv_color_hex(0x424769), 0);
    lv_obj_set_style_bg_grad_dir(main_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建时间行容器
    time_row = lv_obj_create(main_screen);
    lv_obj_remove_style_all(time_row);
    lv_obj_set_size(time_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_center(time_row);
    lv_obj_set_flex_flow(time_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(time_row, LV_FLEX_ALIGN_SPACE_EVENLY,
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 创建时间标签
    time_label = lv_label_create(time_row);
    lv_label_set_text(time_label, "00:00");
    lv_obj_set_style_text_font(time_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(time_label, lv_color_white(), 0);
	// 启用标签的点击事件
	lv_obj_add_flag(time_label, LV_OBJ_FLAG_CLICKABLE);
    // 添加点击事件回调
    lv_obj_add_event_cb(time_label, time_label_click_callback, LV_EVENT_CLICKED, NULL);
    
    // 创建秒标签
    second_label = lv_label_create(time_row);
    lv_label_set_text(second_label, "00");
    lv_obj_set_style_text_font(second_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(second_label, lv_color_hex(0x888888), 0);
    
    // 创建上午/下午标签
    ampm_label = lv_label_create(time_row);
    lv_label_set_text(ampm_label, "AM");
    lv_obj_set_style_text_font(ampm_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(ampm_label, lv_color_hex(0x7077A1), 0);
    
    // 创建日期标签
    date_label = lv_label_create(main_screen);
    lv_label_set_text(date_label, "2025-06-05");
    lv_obj_align_to(date_label, time_row, LV_ALIGN_OUT_BOTTOM_MID, -45, 20);
    lv_obj_set_style_text_font(date_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(date_label, lv_color_hex(0xF6B17A), 0);
    
    // 创建星期标签
    weekday_label = lv_label_create(main_screen);
    lv_label_set_text(weekday_label, "星期 五 ");
    lv_obj_align_to(weekday_label, date_label, LV_ALIGN_OUT_BOTTOM_MID, -50, 10);
    lv_obj_set_style_text_font(weekday_label, &my_font_ttf, 0);
    lv_obj_set_style_text_color(weekday_label, lv_color_hex(0x7077A1), 0);
    
    return main_screen;
}

/* 创建心率页面 */
static lv_obj_t *create_heart_rate_screen(void) {
    // 创建新屏幕
    heart_rate_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(heart_rate_screen, lv_color_hex(0x2A1A3A), 0);
    lv_obj_set_style_bg_grad_color(heart_rate_screen, lv_color_hex(0x4A2B5A), 0);
    lv_obj_set_style_bg_grad_dir(heart_rate_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    hr_title = lv_label_create(heart_rate_screen);
    lv_label_set_text(hr_title, "心率监测");
    lv_obj_align(hr_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(hr_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(hr_title, lv_color_hex(0xD0A0FF), 0);
    
    // 启用标题的点击事件
    lv_obj_add_flag(hr_title, LV_OBJ_FLAG_CLICKABLE);
    // 添加点击事件回调，点击标题返回主页面
    lv_obj_add_event_cb(hr_title, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(hr_title, (void *)PAGE_MAIN);
    
    // 创建心率值行容器
    lv_obj_t *hr_value_row = lv_obj_create(heart_rate_screen);
    lv_obj_remove_style_all(hr_value_row);
    lv_obj_set_size(hr_value_row, lv_pct(80), LV_SIZE_CONTENT);
    lv_obj_align_to(hr_value_row, hr_title, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
    lv_obj_set_flex_flow(hr_value_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hr_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 创建心率值
    hr_value = lv_label_create(hr_value_row);
    lv_label_set_text(hr_value, "--");
    lv_obj_set_style_text_font(hr_value, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(hr_value, lv_color_hex(0xFF6B8B), 0);
    
    // 创建心率单位标签
    hr_unit = lv_label_create(hr_value_row);
    lv_label_set_text(hr_unit, "BPM");
    lv_obj_set_style_text_font(hr_unit, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(hr_unit, lv_color_hex(0x7077A1), 0);
    
    // 创建心率图表
    hr_chart = lv_chart_create(heart_rate_screen);
    lv_obj_set_size(hr_chart, lv_pct(85), lv_pct(40));
    lv_obj_align_to(hr_chart, hr_value_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    lv_chart_set_type(hr_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_range(hr_chart, LV_CHART_AXIS_PRIMARY_Y, 40, 120);
    lv_chart_set_div_line_count(hr_chart, 3, 0);
    lv_obj_set_style_bg_opa(hr_chart, LV_OPA_0, LV_PART_MAIN);
    
    // 添加心率数据系列
    hr_series = lv_chart_add_series(hr_chart, lv_color_hex(0xFF6B8B), LV_CHART_AXIS_PRIMARY_Y);
    
    return heart_rate_screen;
}

/* 创建血氧页面 */
static lv_obj_t *create_spo2_screen(void) {
    // 创建新屏幕
    spo2_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(spo2_screen, lv_color_hex(0x1A3A4A), 0);
    lv_obj_set_style_bg_grad_color(spo2_screen, lv_color_hex(0x2B5A7A), 0);
    lv_obj_set_style_bg_grad_dir(spo2_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    spo2_title = lv_label_create(spo2_screen);
    lv_label_set_text(spo2_title, "血氧监测 ");
    lv_obj_align(spo2_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(spo2_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(spo2_title, lv_color_hex(0xA0D0FF), 0);
    
    // 启用标题的点击事件
    lv_obj_add_flag(spo2_title, LV_OBJ_FLAG_CLICKABLE);
    // 添加点击事件回调，点击标题返回主页面
    lv_obj_add_event_cb(spo2_title, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(spo2_title, (void *)PAGE_MAIN);
    
    // 创建血氧值行容器
    lv_obj_t *spo2_value_row = lv_obj_create(spo2_screen);
    lv_obj_remove_style_all(spo2_value_row);
    lv_obj_set_size(spo2_value_row, lv_pct(80), LV_SIZE_CONTENT);
    lv_obj_align_to(spo2_value_row, spo2_title, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
    lv_obj_set_flex_flow(spo2_value_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(spo2_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 创建血氧值
    spo2_value = lv_label_create(spo2_value_row);
    lv_label_set_text(spo2_value, "--");
    lv_obj_set_style_text_font(spo2_value, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(spo2_value, lv_color_hex(0x6B8BFF), 0);
    
    // 创建血氧单位标签
    spo2_unit = lv_label_create(spo2_value_row);
    lv_label_set_text(spo2_unit, "%");
    lv_obj_set_style_text_font(spo2_unit, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(spo2_unit, lv_color_hex(0x7077A1), 0);
    
    // 创建血氧图表
    spo2_chart = lv_chart_create(spo2_screen);
    lv_obj_set_size(spo2_chart, lv_pct(85), lv_pct(40));
    lv_obj_align_to(spo2_chart, spo2_value_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    lv_chart_set_type(spo2_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_range(spo2_chart, LV_CHART_AXIS_PRIMARY_Y, 85, 100);
    lv_chart_set_div_line_count(spo2_chart, 3, 0);
    lv_obj_set_style_bg_opa(spo2_chart, LV_OPA_0, LV_PART_MAIN);
    
    // 添加血氧数据系列
    spo2_series = lv_chart_add_series(spo2_chart, lv_color_hex(0x6B8BFF), LV_CHART_AXIS_PRIMARY_Y);
    
    return spo2_screen;
}

/* 创建计步页面 */
static lv_obj_t *create_step_screen(void) {
    // 创建新屏幕
    step_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(step_screen, lv_color_hex(0x1A3A2A), 0);
    lv_obj_set_style_bg_grad_color(step_screen, lv_color_hex(0x2B5A3A), 0);
    lv_obj_set_style_bg_grad_dir(step_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    step_title = lv_label_create(step_screen);
    lv_label_set_text(step_title, "计步监测 ");
    lv_obj_align(step_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(step_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(step_title, lv_color_hex(0x80FF80), 0);
    
    // 启用标题的点击事件
    lv_obj_add_flag(step_title, LV_OBJ_FLAG_CLICKABLE);
    // 添加点击事件回调，点击标题返回主页面
    lv_obj_add_event_cb(step_title, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(step_title, (void *)PAGE_MAIN);
    
    // 创建步数显示行容器
    lv_obj_t *step_value_row = lv_obj_create(step_screen);
    lv_obj_remove_style_all(step_value_row);
    lv_obj_set_size(step_value_row, lv_pct(80), LV_SIZE_CONTENT);
    lv_obj_align_to(step_value_row, step_title, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
    lv_obj_set_flex_flow(step_value_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(step_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 创建步数显示
    step_value = lv_label_create(step_value_row);
    lv_label_set_text(step_value, "--");
    lv_obj_set_style_text_font(step_value, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(step_value, lv_color_hex(0x00CC00), 0);
    
    // 创建步数单位标签
    step_unit = lv_label_create(step_value_row);
    lv_label_set_text(step_unit, "步 ");
    lv_obj_set_style_text_font(step_unit, &my_font_ttf, 0);
    lv_obj_set_style_text_color(step_unit, lv_color_hex(0x7077A1), 0);
    
//    // 创建卡路里显示行容器
//    lv_obj_t *calorie_value_row = lv_obj_create(step_screen);
//    lv_obj_remove_style_all(calorie_value_row);
//    lv_obj_set_size(calorie_value_row, lv_pct(80), LV_SIZE_CONTENT);
//    lv_obj_align_to(calorie_value_row, step_value_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
//    lv_obj_set_flex_flow(calorie_value_row, LV_FLEX_FLOW_ROW);
//    lv_obj_set_flex_align(calorie_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
//                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
//    
//    // 创建卡路里显示
//    calorie_value = lv_label_create(calorie_value_row);
//    lv_label_set_text(calorie_value, "--");
//    lv_obj_set_style_text_font(calorie_value, &lv_font_montserrat_28, 0);
//    lv_obj_set_style_text_color(calorie_value, lv_color_hex(0xFF9900), 0);
//    
//    // 创建卡路里单位标签
//    calorie_unit = lv_label_create(calorie_value_row);
//    lv_label_set_text(calorie_unit, "kcal");
//    lv_obj_set_style_text_font(calorie_unit, &lv_font_montserrat_18, 0);
//    lv_obj_set_style_text_color(calorie_unit, lv_color_hex(0x7077A1), 0);
//    
//    // 创建距离显示行容器
//    lv_obj_t *distance_value_row = lv_obj_create(step_screen);
//    lv_obj_remove_style_all(distance_value_row);
//    lv_obj_set_size(distance_value_row, lv_pct(80), LV_SIZE_CONTENT);
//    lv_obj_align_to(distance_value_row, calorie_value_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
//    lv_obj_set_flex_flow(distance_value_row, LV_FLEX_FLOW_ROW);
//    lv_obj_set_flex_align(distance_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
//                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
//    
//    // 创建距离显示
//    distance_value = lv_label_create(distance_value_row);
//    lv_label_set_text(distance_value, "--");
//    lv_obj_set_style_text_font(distance_value, &lv_font_montserrat_28, 0);
//    lv_obj_set_style_text_color(distance_value, lv_color_hex(0x0066CC), 0);
//    
//    // 创建距离单位标签
//    distance_unit = lv_label_create(distance_value_row);
//    lv_label_set_text(distance_unit, "km");
//    lv_obj_set_style_text_font(distance_unit, &lv_font_montserrat_18, 0);
//    lv_obj_set_style_text_color(distance_unit, lv_color_hex(0x7077A1), 0);
//    
//    // 创建步数图表
//    step_chart = lv_chart_create(step_screen);
//    lv_obj_set_size(step_chart, lv_pct(85), lv_pct(35));
//    lv_obj_align_to(step_chart, distance_value_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
//    lv_chart_set_type(step_chart, LV_CHART_TYPE_LINE);
//    lv_chart_set_range(step_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 10000);
//    lv_chart_set_div_line_count(step_chart, 2, 0);
//    lv_obj_set_style_bg_opa(step_chart, LV_OPA_0, LV_PART_MAIN);
//    
//    // 添加步数数据系列
//    step_series = lv_chart_add_series(step_chart, lv_color_hex(0x00CC00), LV_CHART_AXIS_PRIMARY_Y);
//    
    return step_screen;
}

/* 创建时间设置页面 */
static lv_obj_t *create_time_settings_screen(void) {
	
	uint16_t temp_year = 0;
	uint8_t temp_hours = 0, temp_minutes = 0, temp_seconds = 0, temp_months = 0, temp_days = 0, temp_weekdays = 0;
	temp_hours = g_ctx.hour;temp_minutes = g_ctx.minute;temp_seconds = g_ctx.second;
	temp_year = g_ctx.year;temp_months = g_ctx.month;temp_days = g_ctx.day;temp_weekdays = g_ctx.weekend;
	
    // 创建新屏幕
    time_settings_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(time_settings_screen, lv_color_hex(0x3A2A1A), 0);
    lv_obj_set_style_bg_grad_color(time_settings_screen, lv_color_hex(0x5A4A2B), 0);
    lv_obj_set_style_bg_grad_dir(time_settings_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    ts_title = lv_label_create(time_settings_screen);
    lv_label_set_text(ts_title, "时间设置");
    lv_obj_align(ts_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(ts_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(ts_title, lv_color_hex(0xFFD0A0), 0);
    
    // 启用标题的点击事件
    lv_obj_add_flag(ts_title, LV_OBJ_FLAG_CLICKABLE);
    // 添加点击事件回调，点击标题返回主页面
    lv_obj_add_event_cb(ts_title, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(ts_title, (void *)PAGE_MAIN);
    
    // 创建小时滑块
    hour_slider = lv_slider_create(time_settings_screen);
    lv_obj_set_size(hour_slider, lv_pct(60), 20);
    lv_obj_align_to(hour_slider, ts_title, LV_ALIGN_OUT_BOTTOM_MID, -30, 30);
    lv_slider_set_range(hour_slider, 0, 23);
    lv_slider_set_value(hour_slider, (int32_t)temp_hours, LV_ANIM_OFF);
    lv_obj_add_event_cb(hour_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    hour_label = lv_label_create(time_settings_screen);
    lv_label_set_text(hour_label, "小时 : 12");
    lv_obj_align_to(hour_label, hour_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
    lv_obj_set_style_text_font(hour_label, &my_font_ttf, 0);
    lv_obj_set_style_text_color(hour_label, lv_color_hex(0xFFFFFF), 0);
	
    // 创建分钟滑块
    minute_slider = lv_slider_create(time_settings_screen);
    lv_obj_set_size(minute_slider, lv_pct(60), 20);
    lv_obj_align_to(minute_slider, hour_slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
    lv_slider_set_range(minute_slider, 0, 59);
    lv_slider_set_value(minute_slider, (int32_t)temp_minutes, LV_ANIM_OFF);
    lv_obj_add_event_cb(minute_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    minute_label = lv_label_create(time_settings_screen);
    lv_label_set_text(minute_label, "分钟 : 00");
    lv_obj_align_to(minute_label, minute_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
    lv_obj_set_style_text_font(minute_label, &my_font_ttf, 0);
    lv_obj_set_style_text_color(minute_label, lv_color_hex(0xFFFFFF), 0);
	
    // 创建秒钟滑块
    second_slider = lv_slider_create(time_settings_screen);
    lv_obj_set_size(second_slider, lv_pct(60), 20);
    lv_obj_align_to(second_slider, minute_slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
    lv_slider_set_range(second_slider, 0, 59);
    lv_slider_set_value(second_slider, (int32_t)temp_seconds, LV_ANIM_OFF);
    lv_obj_add_event_cb(second_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    s_second_label = lv_label_create(time_settings_screen);
    lv_label_set_text(s_second_label, "秒钟 : 00");
    lv_obj_align_to(s_second_label, second_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
    lv_obj_set_style_text_font(s_second_label, &my_font_ttf, 0);
	lv_obj_set_style_text_color(s_second_label, lv_color_hex(0xFFFFFF), 0);
    
//	// 创建年份滑块
//    year_slider = lv_slider_create(time_settings_screen);
//    lv_obj_set_size(year_slider, lv_pct(60), 20);
//    lv_obj_align_to(year_slider, second_slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
//    lv_slider_set_range(year_slider, 2020, 2100);
//    lv_slider_set_value(year_slider, (int32_t)temp_year, LV_ANIM_OFF);
//    lv_obj_add_event_cb(year_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
//    
//    year_label = lv_label_create(time_settings_screen);
//    lv_label_set_text(year_label, "年份 : 2025");
//    lv_obj_align_to(year_label, year_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
//    lv_obj_set_style_text_font(year_label, &my_font_ttf, 0);
//	lv_obj_set_style_text_color(year_label, lv_color_hex(0xFFFFFF), 0);
//    
//    // 创建月份滑块
//    month_slider = lv_slider_create(time_settings_screen);
//    lv_obj_set_size(month_slider, lv_pct(60), 20);
//    lv_obj_align_to(month_slider, year_slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
//    lv_slider_set_range(month_slider, 1, 12);
//    lv_slider_set_value(month_slider, (int32_t)temp_months, LV_ANIM_OFF);
//    lv_obj_add_event_cb(month_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
//    
//    month_label = lv_label_create(time_settings_screen);
//    lv_label_set_text(month_label, "月份 : 06");
//    lv_obj_align_to(month_label, month_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
//    lv_obj_set_style_text_font(month_label, &my_font_ttf, 0);
//    lv_obj_set_style_text_color(month_label, lv_color_hex(0xFFFFFF), 0);
//	
//    // 创建日期滑块
//    day_slider = lv_slider_create(time_settings_screen);
//    lv_obj_set_size(day_slider, lv_pct(60), 20);
//    lv_obj_align_to(day_slider, month_slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
//    lv_slider_set_range(day_slider, 1, 31);
//    lv_slider_set_value(day_slider, (int32_t)temp_days, LV_ANIM_OFF);
//    lv_obj_add_event_cb(day_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
//    
//    day_label = lv_label_create(time_settings_screen);
//    lv_label_set_text(day_label, "日期 : 05");
//    lv_obj_align_to(day_label, day_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
//    lv_obj_set_style_text_font(day_label, &my_font_ttf, 0);
//	lv_obj_set_style_text_color(day_label, lv_color_hex(0xFFFFFF), 0);
//    
//    // 创建星期滑块
//    week_slider = lv_slider_create(time_settings_screen);
//    lv_obj_set_size(week_slider, lv_pct(60), 20);
//    lv_obj_align_to(week_slider, day_slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
//    lv_slider_set_range(week_slider, 1, 7);
//    lv_slider_set_value(week_slider, (int32_t)temp_weekdays, LV_ANIM_OFF);
//    lv_obj_add_event_cb(week_slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
//    
//    week_label = lv_label_create(time_settings_screen);
//    lv_label_set_text(week_label, "星期 : 5");
//    lv_obj_align_to(week_label, week_slider, LV_ALIGN_OUT_TOP_MID, -10, -10);
//    lv_obj_set_style_text_font(week_label, &my_font_ttf, 0);
//	lv_obj_set_style_text_color(week_label, lv_color_hex(0xFFFFFF), 0);
	
	// 设置滑块粗细
	static lv_style_t style_slider;
	lv_style_init(&style_slider);
	lv_style_set_bg_opa(&style_slider, LV_OPA_COVER);
	lv_style_set_bg_color(&style_slider, lv_color_hex(0xAAAAAA));
	lv_style_set_radius(&style_slider, LV_RADIUS_CIRCLE);
	lv_style_set_height(&style_slider, 5); // 调整滑块轨道粗细

	static lv_style_t style_knob;
	lv_style_init(&style_knob);
	lv_style_set_bg_opa(&style_knob, LV_OPA_COVER);
	lv_style_set_bg_color(&style_knob, lv_color_hex(0x007BFF));
	lv_style_set_border_color(&style_knob, lv_color_hex(0x0056B3));
	lv_style_set_border_width(&style_knob, 2);
	lv_style_set_radius(&style_knob, LV_RADIUS_CIRCLE);
	lv_style_set_width(&style_knob, 16);  // 调整滑块按钮宽度
	lv_style_set_height(&style_knob, 16); // 调整滑块按钮高度
	
	//小时
	lv_obj_add_style(hour_slider, &style_slider, LV_PART_INDICATOR);
	lv_obj_add_style(hour_slider, &style_knob, LV_PART_KNOB);
	//分钟
	lv_obj_add_style(minute_slider, &style_slider, LV_PART_INDICATOR);
	lv_obj_add_style(minute_slider, &style_knob, LV_PART_KNOB);
	//秒钟
	lv_obj_add_style(second_slider, &style_slider, LV_PART_INDICATOR);
	lv_obj_add_style(second_slider, &style_knob, LV_PART_KNOB);
//	//年
//	lv_obj_add_style(year_slider, &style_slider, LV_PART_INDICATOR);
//	lv_obj_add_style(year_slider, &style_knob, LV_PART_KNOB);
//	//月
//	lv_obj_add_style(month_slider, &style_slider, LV_PART_INDICATOR);
//	lv_obj_add_style(month_slider, &style_knob, LV_PART_KNOB);
//	//日
//	lv_obj_add_style(day_slider, &style_slider, LV_PART_INDICATOR);
//	lv_obj_add_style(day_slider, &style_knob, LV_PART_KNOB);
//	//星期
//	lv_obj_add_style(week_slider, &style_slider, LV_PART_INDICATOR);
//	lv_obj_add_style(week_slider, &style_knob, LV_PART_KNOB);
	
    // 创建应用按钮
    apply_time_btn = lv_btn_create(time_settings_screen);
    lv_obj_set_size(apply_time_btn, 150, 45);
    lv_obj_align_to(apply_time_btn, second_slider, LV_ALIGN_OUT_BOTTOM_MID, 30, 30);
    lv_obj_add_event_cb(apply_time_btn, apply_time_callback, LV_EVENT_CLICKED, NULL);
    
    apply_time_label = lv_label_create(apply_time_btn);
    lv_label_set_text(apply_time_label, " 确认修改 ");
	lv_obj_set_style_text_font(apply_time_label, &my_font_ttf, 0);
    lv_obj_center(apply_time_label);
    
    return time_settings_screen;
}

/* 创建温湿度页面 */
static lv_obj_t *create_temperature_screen(void) {
    // 创建新屏幕
    temperature_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(temperature_screen, lv_color_hex(0x1A3A2A), 0);
    lv_obj_set_style_bg_grad_color(temperature_screen, lv_color_hex(0x2B5A3A), 0);
    lv_obj_set_style_bg_grad_dir(temperature_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    temp_title = lv_label_create(temperature_screen);
    lv_label_set_text(temp_title, "温湿度监测 ");
    lv_obj_align(temp_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(temp_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(temp_title, lv_color_hex(0xA0FFD0), 0);
    
    // 启用标题的点击事件
    lv_obj_add_flag(temp_title, LV_OBJ_FLAG_CLICKABLE);
    // 添加点击事件回调，点击标题返回主页面
    lv_obj_add_event_cb(temp_title, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(temp_title, (void *)PAGE_MAIN);
    
    // 创建温度值行容器
    lv_obj_t *temp_value_row = lv_obj_create(temperature_screen);
    lv_obj_remove_style_all(temp_value_row);
    lv_obj_set_size(temp_value_row, lv_pct(80), LV_SIZE_CONTENT);
    lv_obj_align_to(temp_value_row, temp_title, LV_ALIGN_OUT_BOTTOM_MID, 0, 40);
    lv_obj_set_flex_flow(temp_value_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(temp_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 创建温度值
    temp_value = lv_label_create(temp_value_row);
    lv_label_set_text(temp_value, "--");
    lv_obj_set_style_text_font(temp_value, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(temp_value, lv_color_hex(0xFF6B6B), 0);
    
    // 创建温度单位标签
    temp_unit = lv_label_create(temp_value_row);
    lv_label_set_text(temp_unit, "°C");
    lv_obj_set_style_text_font(temp_unit, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(temp_unit, lv_color_hex(0x7077A1), 0);
    
    // 创建湿度值行容器
    lv_obj_t *humidity_value_row = lv_obj_create(temperature_screen);
    lv_obj_remove_style_all(humidity_value_row);
    lv_obj_set_size(humidity_value_row, lv_pct(80), LV_SIZE_CONTENT);
    lv_obj_align_to(humidity_value_row, temp_value_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
    lv_obj_set_flex_flow(humidity_value_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(humidity_value_row, LV_FLEX_ALIGN_SPACE_AROUND, 
                         LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 创建湿度值
    humidity_value = lv_label_create(humidity_value_row);
    lv_label_set_text(humidity_value, "--");
    lv_obj_set_style_text_font(humidity_value, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(humidity_value, lv_color_hex(0x6B8BFF), 0);
    
    // 创建湿度单位标签
    humidity_unit = lv_label_create(humidity_value_row);
    lv_label_set_text(humidity_unit, "%");
    lv_obj_set_style_text_font(humidity_unit, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(humidity_unit, lv_color_hex(0x7077A1), 0);
    
    return temperature_screen;
}

/* 创建睡眠检测页面 */
static lv_obj_t *create_sleep_screen(void) {
    // 创建新屏幕
    sleep_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(sleep_screen, lv_color_hex(0x2A1A2A), 0);
    lv_obj_set_style_bg_grad_color(sleep_screen, lv_color_hex(0x4A2B4A), 0);
    lv_obj_set_style_bg_grad_dir(sleep_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    sleep_title = lv_label_create(sleep_screen);
    lv_label_set_text(sleep_title, "睡眠监测 ");
    lv_obj_align(sleep_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(sleep_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(sleep_title, lv_color_hex(0xFFA0FF), 0);
    
    // 启用标题的点击事件，点击返回主页面
    lv_obj_add_flag(sleep_title, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(sleep_title, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(sleep_title, (void *)PAGE_MAIN);
    
    // 创建深度睡眠时长标签
    sleep_duration = lv_label_create(sleep_screen);
    lv_label_set_text(sleep_duration, "深度睡眠: 0:00:00 ");
    lv_obj_align(sleep_duration, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(sleep_duration, &my_font_ttf, 0);
    lv_obj_set_style_text_color(sleep_duration, lv_color_hex(0x8B65AE), 0);
	
	// 创建睡眠质量标签
	sleep_quality = lv_label_create(sleep_screen);
	lv_label_set_text(sleep_quality, "质量:未知 ");//三种优质，差劣，中等
    lv_obj_align_to(sleep_quality,sleep_duration , LV_ALIGN_BOTTOM_MID, 0, 50);
	lv_obj_set_style_text_font(sleep_quality, &my_font_ttf, 0);
    lv_obj_set_style_text_color(sleep_quality, lv_color_hex(0xFFFFFF), 0);
	
    return sleep_screen;
}

/* 创建休眠页面 */
static lv_obj_t *create_sleep_mode_screen(void) {
    // 创建新屏幕
    sleep_mode_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(sleep_mode_screen, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(sleep_mode_screen, LV_OPA_COVER, 0);
    
    return sleep_mode_screen;
}

/* 创建设置页面 */
static lv_obj_t *create_settings_screen(void) {
    // 创建新屏幕
    settings_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(settings_screen, lv_color_hex(0x3A1A3A), 0);
    lv_obj_set_style_bg_grad_color(settings_screen, lv_color_hex(0x5A2B5A), 0);
    lv_obj_set_style_bg_grad_dir(settings_screen, LV_GRAD_DIR_VER, 0);
    
    // 创建标题
    settings_title = lv_label_create(settings_screen);
    lv_label_set_text(settings_title, "设置 ");
    lv_obj_align(settings_title, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_text_font(settings_title, &my_font_ttf, 0);
    lv_obj_set_style_text_color(settings_title, lv_color_hex(0xFFA0FF), 0);
    
    // 创建主页面按钮
    main_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(main_btn, lv_pct(80), 50);
    lv_obj_align_to(main_btn, settings_title, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    lv_obj_add_event_cb(main_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_MAIN);
    lv_obj_set_user_data(main_btn, (void *)PAGE_MAIN);
    
    lv_obj_t *main_label = lv_label_create(main_btn);
    lv_label_set_text(main_label, "主页面 ");
	lv_obj_set_style_text_font(main_label, &my_font_ttf, 0);
    lv_obj_center(main_label);
    
    // 创建心率页面按钮
    hr_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(hr_btn, lv_pct(80), 50);
    lv_obj_align_to(hr_btn, main_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_event_cb(hr_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_HEART_RATE);
    lv_obj_set_user_data(hr_btn, (void *)PAGE_HEART_RATE);
    
    lv_obj_t *hr_label = lv_label_create(hr_btn);
    lv_label_set_text(hr_label, "心率监测 ");
	lv_obj_set_style_text_font(hr_label, &my_font_ttf, 0);
    lv_obj_center(hr_label);
    
    // 创建血氧页面按钮
    spo2_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(spo2_btn, lv_pct(80), 50);
    lv_obj_align_to(spo2_btn, hr_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_event_cb(spo2_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_SPO2);
    lv_obj_set_user_data(spo2_btn, (void *)PAGE_SPO2);
    
    lv_obj_t *spo2_label = lv_label_create(spo2_btn);
    lv_label_set_text(spo2_label, "血氧监测 ");
	lv_obj_set_style_text_font(spo2_label, &my_font_ttf, 0);
    lv_obj_center(spo2_label);
    
    // 创建计步页面按钮
    step_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(step_btn, lv_pct(80), 50);
    lv_obj_align_to(step_btn, spo2_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_event_cb(step_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_STEP);
    lv_obj_set_user_data(step_btn, (void *)PAGE_STEP);
    
    lv_obj_t *step_label = lv_label_create(step_btn);
    lv_label_set_text(step_label, "计步监测 ");
	lv_obj_set_style_text_font(step_label, &my_font_ttf, 0);
    lv_obj_center(step_label);
    
    // 创建时间设置页面按钮
    time_settings_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(time_settings_btn, lv_pct(80), 50);
    lv_obj_align_to(time_settings_btn, step_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_event_cb(time_settings_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_TIME_SETTINGS);
    lv_obj_set_user_data(time_settings_btn, (void *)PAGE_TIME_SETTINGS);
    
    lv_obj_t *time_settings_label = lv_label_create(time_settings_btn);
    lv_label_set_text(time_settings_label, "时间设置 ");
	lv_obj_set_style_text_font(time_settings_label, &my_font_ttf, 0);
    lv_obj_center(time_settings_label);
    
    // 创建温湿度页面按钮
    temp_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(temp_btn, lv_pct(80), 50);
    lv_obj_align_to(temp_btn, time_settings_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_event_cb(temp_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_TEMPERATURE);
    lv_obj_set_user_data(temp_btn, (void *)PAGE_TEMPERATURE);
    
    lv_obj_t *temp_label = lv_label_create(temp_btn);
    lv_label_set_text(temp_label, "温湿度监测 ");
	lv_obj_set_style_text_font(temp_label, &my_font_ttf, 0);
    lv_obj_center(temp_label);
    
	// 创建睡眠检测页面按钮
    sleep_btn = lv_btn_create(settings_screen);
    lv_obj_set_size(sleep_btn, lv_pct(80), 50);
    lv_obj_align_to(sleep_btn, temp_btn, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_event_cb(sleep_btn, screen_switch_callback, LV_EVENT_CLICKED, (void *)PAGE_SLEEP);
    lv_obj_set_user_data(sleep_btn, (void *)PAGE_SLEEP);
    
    lv_obj_t *sleep_label = lv_label_create(sleep_btn);
    lv_label_set_text(sleep_label, "睡眠监测 ");
    lv_obj_set_style_text_font(sleep_label, &my_font_ttf, 0);
    lv_obj_center(sleep_label);
	
    return settings_screen;
}
  

/* 初始化所有屏幕 */
void init_all_screens(void) {
    // 创建并存储所有屏幕
    screen_list[PAGE_MAIN] = create_main_screen();//主页面（时间）
    screen_list[PAGE_HEART_RATE] = create_heart_rate_screen();//心率页面
    screen_list[PAGE_SPO2] = create_spo2_screen();//血氧页面
    screen_list[PAGE_STEP] = create_step_screen();//计步页面 
    screen_list[PAGE_TIME_SETTINGS] = create_time_settings_screen();//时间设置页面
    screen_list[PAGE_TEMPERATURE] = create_temperature_screen();//温湿度页面
    screen_list[PAGE_SETTINGS] = create_settings_screen(); //设置页面
    screen_list[PAGE_SLEEP] = create_sleep_screen();       // 睡眠检测页面
    screen_list[PAGE_SLEEP_MODE] = create_sleep_mode_screen(); // 休眠页面
    
    // 加载默认屏幕（主页面）
    load_screen(PAGE_MAIN, LV_SCR_LOAD_ANIM_NONE);
}

/* 加载指定屏幕并应用动画 */
void load_screen(PageType page_type, lv_scr_load_anim_t anim_type) {
    if(page_type >= PAGE_COUNT) return;
    
    // 使用指定动画加载新屏幕
    lv_scr_load_anim(screen_list[page_type], anim_type, 300, 0, false);
    
    // 更新当前页面状态
    current_page = page_type;
}

/* 更新时间显示 */
void update_time_display(void) {
    char buf[32];
    
//    if(xSemaphoreTake(g_xMutex, portMAX_DELAY) == pdTRUE) {
        // 更新时间标签（HH:MM）
        if(g_ctx.hour > 12) {
            snprintf(buf, sizeof(buf), "%02d:%02d", g_ctx.hour-12, g_ctx.minute);
            lv_label_set_text(time_label, buf);
        } else {
            snprintf(buf, sizeof(buf), "%02d:%02d", g_ctx.hour, g_ctx.minute);
            lv_label_set_text(time_label, buf);
        }
        
        // 更新秒标签（SS）
        snprintf(buf, sizeof(buf), "%02d", g_ctx.second);
        lv_label_set_text(second_label, buf);
        
        // 更新AM/PM标签
        lv_label_set_text(ampm_label, (g_ctx.hour < 12) ? "AM" : "PM");
        
        // 更新日期标签（YYYY-MM-DD）
        snprintf(buf, sizeof(buf), "%04d-%02d-%02d", g_ctx.year, g_ctx.month, g_ctx.day);
        lv_label_set_text(date_label, buf);
        
        // 更新星期标签
        switch(g_ctx.weekend) {
            case 1: lv_label_set_text(weekday_label, "星期 一 "); break;
            case 2: lv_label_set_text(weekday_label, "星期 二 "); break;
            case 3: lv_label_set_text(weekday_label, "星期 三 "); break;
            case 4: lv_label_set_text(weekday_label, "星期 四 "); break;
            case 5: lv_label_set_text(weekday_label, "星期 五 "); break;
            case 6: lv_label_set_text(weekday_label, "星期 六 "); break;
            case 7: lv_label_set_text(weekday_label, "星期 日 "); break;
        }
		
		
//        xSemaphoreGive(g_xMutex);
//    }
}

/* 更新心率显示 */
void update_heart_rate_display(int heart_rate) {
    char buf[8];
    
    if(hr_value) {
        snprintf(buf, sizeof(buf), "%d", heart_rate);
        lv_label_set_text(hr_value, buf);
        
        // 根据心率值变色
        lv_color_t hr_color = (heart_rate > 100) ? lv_color_hex(0xFF3333) : 
                             (heart_rate < 60)  ? lv_color_hex(0xAAAAFF) : 
                             lv_color_hex(0xFF6B8B);
        lv_obj_set_style_text_color(hr_value, hr_color, 0);
    }

    // 更新图表数据
    if(hr_chart && hr_series) {
        static uint16_t data_cnt = 0;
        lv_chart_set_next_value(hr_chart, hr_series, heart_rate);
        if(data_cnt++ > 24) {
            lv_chart_refresh(hr_chart);
            data_cnt = 0;
        }
    }
}

/* 更新血氧显示 */
void update_spo2_display(int spo2) {
    char buf[8];
    
    if(spo2_value) {
        snprintf(buf, sizeof(buf), "%d", spo2);
        lv_label_set_text(spo2_value, buf);
        
        // 根据血氧值变色
        lv_color_t spo2_color = (spo2 < 90)  ? lv_color_hex(0xFF3333) : 
                               (spo2 < 95)  ? lv_color_hex(0xFFAA33) : 
                               lv_color_hex(0x6B8BFF);
        lv_obj_set_style_text_color(spo2_value, spo2_color, 0);
    }

    // 更新图表数据
    if(spo2_chart && spo2_series) {
        static uint16_t data_cnt = 0;
        lv_chart_set_next_value(spo2_chart, spo2_series, spo2);
        if(data_cnt++ > 24) {
            lv_chart_refresh(spo2_chart);
            data_cnt = 0;
        }
    }
}

/* 更新计步显示 */
void update_step_display(void) {
    char buf[16];
    int target_steps = 10000; // 目标步数
    
    // 更新步数显示
    if(step_value) {
        snprintf(buf, sizeof(buf), "%d", g_step_data.steps);
        lv_label_set_text(step_value, buf);
        
        // 根据步数完成情况改变文字颜色
        lv_color_t step_color;
        if(g_step_data.steps >= target_steps) {
            step_color = lv_color_hex(0x00CC00); // 完成目标：绿色
        } else if(g_step_data.steps >= target_steps * 0.5) {
            step_color = lv_color_hex(0xFF9900); // 完成一半：橙色
        } else {
            step_color = lv_color_hex(0xFF3333); // 未完成一半：红色
        }
        lv_obj_set_style_text_color(step_value, step_color, 0);
    }
    
}

/* 更新温湿度显示 */
void update_environment_display(uint8_t *temp_and_hum_data) {
    char buf[16];
    
	g_env_data.temperature_h = temp_and_hum_data[2];
	g_env_data.temperature_l = temp_and_hum_data[3];
	g_env_data.humidity_h = temp_and_hum_data[0];
	g_env_data.humidity_l = temp_and_hum_data[1];
	
//    if(xSemaphoreTake(g_xMutex, portMAX_DELAY) == pdTRUE) {
        // 更新温度显示
        if(temp_value) {
            snprintf(buf, sizeof(buf), "%d.%d", g_env_data.temperature_h,g_env_data.temperature_l);
            lv_label_set_text(temp_value, buf);
        }
        
        // 更新湿度显示
        if(humidity_value) {
            snprintf(buf, sizeof(buf), "%d.%d", g_env_data.humidity_h, g_env_data.humidity_l);
            lv_label_set_text(humidity_value, buf);
        }
        
//        xSemaphoreGive(g_xMutex);
//    }
}

/* 更新睡眠检测显示 */
void update_sleep_display(uint8_t heart_rate, uint8_t spo2) {
    char buf[32];
    
    if (g_sleep_data.deep_sleep_duration) {
        // 1. 计算并显示深度睡眠时长（小时:分钟:秒钟）
        uint32_t total_seconds = g_sleep_data.deep_sleep_duration; 
        uint8_t hours = total_seconds / 3600;
        uint8_t minutes = (total_seconds % 3600) / 60;
        uint8_t seconds = total_seconds % 60;
        
        snprintf(buf, sizeof(buf), "深度睡眠: %d:%02d:%02d ", hours, minutes, seconds);
        lv_label_set_text(sleep_duration, buf);

        // 2. 根据心率和血氧评估睡眠质量
        /* 睡眠质量评估规则：
         * - 优质（2）：心率≤60且血氧≥95%
         * - 中等（1）：心率≤70或血氧≥90%
         * - 差（0）：其他情况
         */
        uint8_t quality_status;
        if (heart_rate <= 75 && spo2 >= 95) {
            quality_status = 2;  // 优质
        } 
        else if (heart_rate <= 85 || spo2 >= 90) {
            quality_status = 1;  // 中等
        } 
        else {
            quality_status = 0;  // 差劣
        }

        // 更新全局睡眠数据
        g_sleep_data.sleep_quality_status = quality_status;

        // 3. 更新UI显示（文本+颜色）
        const char* quality_text;
        lv_color_t text_color;
        
        switch (quality_status) {
            case 2:  // 优质
                quality_text = "质量:优质 ";
                text_color = lv_color_hex(0x00FF7F); // 亮绿色
                break;
                
            case 1:  // 中等
                quality_text = "质量:中等 ";
                text_color = lv_color_hex(0xFFA500); // 橙色
                break;
                
            default: // 差劣
                quality_text = "质量:差劣 ";
                text_color = lv_color_hex(0xFF4500); // 红色
                break;
        }
        
        lv_label_set_text(sleep_quality, quality_text);
        lv_obj_set_style_text_color(sleep_quality, text_color, LV_PART_MAIN);
    }
}
			

/* 设置当前时间 */
void set_current_time(uint8_t hour, uint8_t minute, uint8_t second) {
	
//    if(xSemaphoreTake(g_xMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
//		
//		printf("[set_time]%d:%d:%d \r\n", hour, minute, second);
//		
//		Reset_Rtc_Init(hour, minute, second, g_ctx.year, g_ctx.month, g_ctx.day, g_ctx.weekend);
//		
//        xSemaphoreGive(g_xMutex);
//    }
}    

