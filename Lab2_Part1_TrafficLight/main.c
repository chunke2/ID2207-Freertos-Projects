#include "bsp.h"
#include <stdio.h>
#include "pico/stdlib.h"

// 状态枚举
typedef enum {
    STATE_RED,
    STATE_RED_YELLOW,
    STATE_GREEN,
    STATE_YELLOW
} TrafficState;



// 根据新状态更新 LED
void apply_traffic_state(TrafficState state);

// 主入口
int main(void) {
    stdio_init_all();  // 初始化串口输出
    BSP_Init();

    TrafficState state = STATE_RED;
    uint64_t start_time = time_us_64();  // 记录状态进入时刻
    uint64_t current= 0;
    
    BSP_SetLED(LED_RED,1);
    printf("Traffic Light Started - RED ON\n");
    while (1) {
        current = time_us_64();
        
        if (state == STATE_RED && current - start_time >= 3000000) {
            state = STATE_RED_YELLOW;
            apply_traffic_state(state);
            start_time = time_us_64();
        }
        else if (state == STATE_RED_YELLOW && current - start_time >= 1000000) {
            state = STATE_GREEN;
            apply_traffic_state(state);
            start_time = time_us_64();
        }
        else if (state == STATE_GREEN && current - start_time >= 3000000) {
            state = STATE_YELLOW;
            apply_traffic_state(state);
            start_time = time_us_64();
        }
        else if (state == STATE_YELLOW && current - start_time >= 1000000) {
            state = STATE_RED;
            apply_traffic_state(state);
            start_time = time_us_64();
        }
    }

    return 0;
}

//-----------------------------------------------------------------------------
// 以下函数留空，由你在后续填充具体逻辑
//-----------------------------------------------------------------------------



void apply_traffic_state(TrafficState state) {
    if (state == STATE_RED) {
        BSP_SetLED(LED_RED,1);
        BSP_SetLED(LED_YELLOW,0);
        BSP_SetLED(LED_GREEN,0);
        printf("RED ON\n");
    }
    else if (state == STATE_RED_YELLOW) {
        BSP_SetLED(LED_YELLOW,1);
        BSP_SetLED(LED_RED,1);
        BSP_SetLED(LED_GREEN,0);
        printf("RED + YELLOW ON\n");
    }
    else if (state == STATE_GREEN) {
        BSP_SetLED(LED_GREEN,1);
        BSP_SetLED(LED_RED,0);
        BSP_SetLED(LED_YELLOW,0);
        printf("GREEN ON\n");
    }
    else if (state == STATE_YELLOW) {
        BSP_SetLED(LED_YELLOW,1);
        BSP_SetLED(LED_RED,0);
        BSP_SetLED(LED_GREEN,0);
        printf("YELLOW ON\n");
    }
}
