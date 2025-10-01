#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "bsp.h"

TaskHandle_t    Atsk; /* Handle for Task A. */
TaskHandle_t    Btsk; /* Handle for Task B. */

// Simple shared memory - just one integer
int sharedAddress = 0;                   // The shared memory location
SemaphoreHandle_t xMutex = NULL;         // Mutex to protect shared memory
SemaphoreHandle_t xMutex2 = NULL;        // Mutex to protect shared memory
SemaphoreHandle_t xMutex3 = NULL;        // Mutex to protect shared memory
/**
 * @brief Task A: Sends integers to Task B and prints the result.
 * 
 * @param args Task period (uint32_t).
 */
void A(void *args);

/**
 * @brief Task B: Receives integers from Task A, multiplies by -1, and sends back.
 * 
 * @param args Task period (uint32_t).
 */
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

    /* Create the mutex. */
    xMutex = xSemaphoreCreateMutex();
    xMutex2 = xSemaphoreCreateMutex();
    xMutex3 = xSemaphoreCreateMutex();

    xSemaphoreTake(xMutex2, portMAX_DELAY);
    xSemaphoreTake(xMutex3, portMAX_DELAY);


    /* Create the tasks. */
    xTaskCreate(A, "A task", 512, (void*) pdMS_TO_TICKS(1000), 2, &Atsk);
    xTaskCreate(B, "B task", 512, (void*) pdMS_TO_TICKS(1000), 2, &Btsk);

    
    vTaskStartScheduler();  /* Start the scheduler. */
    
    while (true) { 
        sleep_ms(1000); /* Should not reach here... */
    }
}
/*-----------------------------------------------------------*/

void A(void *args) {
    const TickType_t xPeriod = (TickType_t)args;
    int counter = 1;
    
    for (;;) {
        // Write to shared memory and print
        xSemaphoreTake(xMutex, portMAX_DELAY);
        sharedAddress = counter;
        printf("Sending   : %d\n", counter);
        
        xSemaphoreGive(xMutex3);
        
    

        xSemaphoreTake(xMutex2, portMAX_DELAY);
        printf("Receiving : %d\n", sharedAddress);
        counter++;
        xSemaphoreGive(xMutex);
        
        vTaskDelay(xPeriod);
    }
}

void B(void *args) {
    const TickType_t xPeriod = (TickType_t)args;

    for (;;) {
        // Read from shared memory, multiply by -1, write back and print
        xSemaphoreTake(xMutex3, portMAX_DELAY);
        sharedAddress = sharedAddress * (-1);
        xSemaphoreGive(xMutex2);
        
        vTaskDelay(xPeriod);
    }
}
/*-----------------------------------------------------------*/
