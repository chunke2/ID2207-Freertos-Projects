#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "bsp.h"

TaskHandle_t    Atsk; /* Handle for the LED task. */
TaskHandle_t    Btsk; /* Handle for the Blink task. */
int shared_data = 0;
int increment = 1;
SemaphoreHandle_t AMutex = NULL;
SemaphoreHandle_t BMutex = NULL;

/**
 * @brief Blink task.
 * 
 * @param args Task period (uint32_t).
 */
void A(void *args);
void B(void *args);

/*************************************************************/

/**
 * @brief Main function.
 * 
 * @return int 
 */
int main()
{
    BSP_Init();             /* Initialize all components on the lab-kit. */

    /* Create the semaphore. */
    AMutex = xSemaphoreCreateMutex();
    BMutex = xSemaphoreCreateMutex();

    xSemaphoreTake(AMutex, portMAX_DELAY); /* Take the semaphore so that B goes first. */

    /* Create the tasks. */
    xTaskCreate(A, "A task", 512, (void*) 1000, 2, &Atsk);
    xTaskCreate(B, "B task", 512, (void*) 1000, 2, &Btsk);

    
    vTaskStartScheduler();  /* Start the scheduler. */
    
    while (true) { 
        sleep_ms(1000); /* Should not reach here... */
    }
}
/*-----------------------------------------------------------*/

void A(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */
    

    for (;;) {

        if(xSemaphoreTake(BMutex, portMAX_DELAY) == pdTRUE) {
            shared_data = shared_data + increment;
            printf("sending: %d\n", shared_data);
            vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
            increment++;
            xSemaphoreGive(AMutex);
        }
    }
    
}
void B(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */

    for (;;) {
        if(xSemaphoreTake(AMutex, portMAX_DELAY) == pdTRUE) {
            shared_data = shared_data - increment;
            printf("receiving: %d\n", shared_data);
            vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
            increment++;
            xSemaphoreGive(BMutex);
        }
    }
    
}
/*-----------------------------------------------------------*/
