#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "bsp.h"

TaskHandle_t    redTsk; /* Handle for the red task. */
TaskHandle_t    greenTsk; /* Handle for the green task. */
SemaphoreHandle_t xSemaphoreRedReady;
SemaphoreHandle_t xSemaphoreGreenReady;

/**
 * @brief Blink task.
 * 
 * @param args Task period (uint32_t).
 */

void red_task(void *args);
void green_task(void *args);


/*************************************************************/

/**
 * @brief Main function.
 * 
 * @return int 
 */
int main()
{
    BSP_Init();             /* Initialize all components on the lab-kit. */
    
    xSemaphoreRedReady = xSemaphoreCreateBinary();
    xSemaphoreGreenReady = xSemaphoreCreateBinary();
    
    // delete the deadlock at the beginning, let green go first
    xSemaphoreGive(xSemaphoreGreenReady);

    /* Create the tasks. */
    BSP_SetLED(LED_RED, 1);
    BSP_SetLED(LED_GREEN, 1);

    
    
    xTaskCreate(red_task, "Red Task", 512, (void*) 2000, 2, &redTsk);
    xTaskCreate(green_task, "Green Task", 512, (void*) 2000, 2, &greenTsk);

    vTaskStartScheduler();  /* Start the scheduler. */
    
    while (true) { 
        sleep_ms(1000); /* Should not reach here... */
    }
}
/*-----------------------------------------------------------*/

void red_task(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;  /* Get period (in ticks) from argument. */
    uint8_t mod_value = 0;

    for (;;) {
        xSemaphoreTake(xSemaphoreGreenReady, portMAX_DELAY);
        switch(mod_value) {
            case 0:
                BSP_SetLED(LED_RED, 1);
                mod_value = (mod_value + 1) % 4;
                printf("Red task: ON\n");
                break;
            case 1:
                BSP_SetLED(LED_RED, 1);
                mod_value = (mod_value + 1) % 4;
                printf("Red task: ON\n");
                break;
            case 2:
                BSP_SetLED(LED_RED, 0);
                mod_value = (mod_value + 1) % 4;
                printf("Red task: OFF\n");
                break;
            case 3:
                BSP_SetLED(LED_RED, 0);
                mod_value = (mod_value + 1) % 4;
                printf("Red task: OFF\n");
                break;
            default:
                break;
        }
        
        xSemaphoreGive(xSemaphoreRedReady);
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */

    }
}

void green_task(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */
    uint8_t mod_value = 0;


    for (;;) {
        xSemaphoreTake(xSemaphoreRedReady, portMAX_DELAY);
        switch(mod_value) {
            case 0:
                BSP_SetLED(LED_GREEN, 1);
                mod_value = (mod_value + 1) % 4;
                printf("Green task: ON\n");
                break;
            case 1:
                BSP_SetLED(LED_GREEN, 0);
                mod_value = (mod_value + 1) % 4;
                printf("Green task: OFF\n");
                break;
            case 2:
                BSP_SetLED(LED_GREEN, 0);
                mod_value = (mod_value + 1) % 4;
                printf("Green task: OFF\n");
                break;
            case 3:
                BSP_SetLED(LED_GREEN, 1);
                mod_value = (mod_value + 1) % 4;
                printf("Green task: ON\n");
                break;
            default:
                break;
        }
        xSemaphoreGive(xSemaphoreGreenReady);
       
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
    }
}
/*-----------------------------------------------------------*/
