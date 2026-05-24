#include "lvgl_helps.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_demo_widgets.h"
#include <stdio.h>
#include <stdlib.h>
#include "usart.h"

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "queue.h"
#include "semphr.h"

//void _ui_screen_change(lv_obj_t ** target, lv_screen_load_anim_t fademode, int spd, int delay,
//                       void (*target_init)(void))
//{
//    if(*target == NULL)
//        target_init();
//    lv_screen_load_anim(*target, fademode, spd, delay, false);
//}

