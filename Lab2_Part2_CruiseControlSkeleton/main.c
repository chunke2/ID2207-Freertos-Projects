/**
 * @file main.c
 * @author Ingo Sander (ingo@kth.se)
 * @brief Skeleton for cruise control application
 *        The skeleton code runs on the ES-Lab-Kit, 
 *        has very limited functionality and needs to be
 *        modified.
 *          
 * @version 0.1
 * @date 2025-09-12
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "bsp.h"
#include "hardware/clocks.h" 
#include "hardware/gpio.h"
#include "timers.h"

#define GAS_STEP 2  /* Defines how much the throttle is increased if GAS_STEP is asserted */
#define GAS_PEDAL_PIN SW_7
#define CRUISE_CONTROL_PIN SW_6
#define BRAKE_PEDAL_PIN SW_5

#define Switch10 SW_10
#define Switch11 SW_11
#define Switch12 SW_12
#define Switch13 SW_13
#define Switch14 SW_14
#define Switch15 SW_15
#define Switch16 SW_16
#define Switch17 SW_17



/* Definition of handles for tasks */
TaskHandle_t    xButton_handle; /* Handle for the Button task */
TaskHandle_t    xControl_handle; /* Handle for the Control task */
TaskHandle_t    xVehicle_handle; /* Handle for the Vehicle task */
TaskHandle_t    xDisplay_handle; /* Handle for the Display task */
//TaskHandle_t    xwatchDog_handle; /* Handle for the Watchdog task */

TaskHandle_t    xhelper_handle; /* Handle for the Helper task */
TaskHandle_t    xloadConfiguration_handle; /* Handle for the Load Configuration task */

TimerHandle_t    xwatchDogTimer; /* Handle for the Watchdog timer */

/* Definition of handles for queues */
QueueHandle_t xQueueVelocity;
QueueHandle_t xQueuePosition;
QueueHandle_t xQueueThrottle;
QueueHandle_t xQueueCruiseControl;
QueueHandle_t xQueueGasPedal;
QueueHandle_t xQueueBrakePedal;

bool Notoverload = false;
bool SystemOverloaded = false;  // Track overload state


/**
 * @brief Initialize the board
 * 
 */


bool BSP_ReadGasPedal() {
    return !gpio_get(GAS_PEDAL_PIN);  // 按下返回 true
}

bool BSP_ReadBrakePedal() {
    return !gpio_get(BRAKE_PEDAL_PIN);  // 按下返回 true
}

bool BSP_ReadCruiseControl() {
    return !gpio_get(CRUISE_CONTROL_PIN);  // 按下返回 true
}



/**
 * @brief The button task shall monitor the input buttons and send the values to the
 *        other tasks 
 * 
 * ==> MODIFY THIS TASK! 
 *     Currently the buttons are ignored. Use busy wait I/O to monitor the buttons
 *     
 * @param args 
 */
void vButtonTask(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */

    for (;;) {
        bool value_gas_pedal = BSP_ReadGasPedal();
        bool value_brake_pedal = BSP_ReadBrakePedal();
        bool value_cruise_control = BSP_ReadCruiseControl();

        // Set LEDs according to button states
        BSP_SetLED(LED_GREEN, value_gas_pedal);   // Green for gas pedal
        BSP_SetLED(LED_RED, value_brake_pedal);   // Red for brake

        xQueueOverwrite(xQueueGasPedal,&value_gas_pedal);
        xQueueOverwrite(xQueueBrakePedal,&value_brake_pedal);
        xQueueOverwrite(xQueueCruiseControl,&value_cruise_control);
        
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
    }
}

/**
 * @brief watch dog task (COMMENTED OUT - replaced by timer)
 * 
 */
/*
void vwatchDog(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   // Get period (in ticks) from argument.

    for (;;) {
        
        if(Notoverload) {
            Notoverload = false;
            printf("System  OK\n");

        } else {
            printf("System overload\n");
            BSP_SetLED(LED_RED, true);
            BSP_SetLED(LED_GREEN, true);
            BSP_SetLED(LED_YELLOW, true);
            for(int i = 0; i < 24; i++) {
                    BSP_ShiftRegisterSetLED(i, true);
            }
            vTaskDelay(pdMS_TO_TICKS(500));
            
        }
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   // Wait for the next release.
    }
}
*/

/**
 * @brief Watchdog timer callback function - replaces the watchdog task
 * Timer automatically handles periodic execution (1000ms)
 */
void vWatchdogTimerCallback(TimerHandle_t xTimer) {
    if(Notoverload) {
        Notoverload = false;
        if(SystemOverloaded) {
            // System recovered from overload
            printf("System recovered - OK\n");
            SystemOverloaded = false;
            // Clear overload indication - turn off all shift register LEDs
            for(int i = 0; i < 24; i++) {
                BSP_ShiftRegisterSetLED(i, false);
            }
        } else {
            printf("System OK\n");
        }
    } else {
        if(!SystemOverloaded) {
            // New overload detected
            printf("System overload detected!\n");
            SystemOverloaded = true;
            // Turn on all shift register LEDs to indicate overload
            for(int i = 0; i < 24; i++) {
                BSP_ShiftRegisterSetLED(i, true);
            }
        }
        // Don't repeatedly print overload message or control main LEDs
    }
}

 
/** 
 * @brief Helper task
 * 
 */
void vhelper(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */

    for (;;) {
        Notoverload = true;
        
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
    }
}

/** 
 * @brief Read load configuration
 * 
 */
uint8_t read_load_config(){
    bool switch10 = !gpio_get(Switch10);
    bool switch11 = !gpio_get(Switch11);
    bool switch12 = !gpio_get(Switch12);
    bool switch13 = !gpio_get(Switch13);
    bool switch14 = !gpio_get(Switch14);
    bool switch15 = !gpio_get(Switch15);
    bool switch16 = !gpio_get(Switch16);
    bool switch17 = !gpio_get(Switch17);

    uint8_t config_value = (switch10 << 7) | (switch11 << 6) | (switch12 << 5) | (switch13 << 4) |
                            (switch14 << 3) | (switch15 << 2) | (switch16 << 1) | (switch17 << 0);
    // 移除printf，由调用函数决定是否输出
    return config_value;
}

/** 
 * @brief Load configuration task
 * 
 */
void vloadConfiguration(void *args) { 
    TickType_t xLastWakeTime = 0;   
    const TickType_t xPeriod = (int)args;  // 从参数获取周期（25ms）
    uint8_t prev_load_config = 0;  // 存储上一次的配置值

    for (;;) {  // 添加无限循环
        uint8_t load_config = read_load_config();
        
        // 只在配置值发生变化时输出
        if(load_config != prev_load_config) {
            printf("Load configuration value: %d\n", load_config);
            prev_load_config = load_config;
        }
        
        uint32_t load_time_ms = load_config / 10;  // X/10 ms
        
        // 执行忙等待以消耗CPU时间
        if(load_time_ms > 0) {
            busy_wait_ms(load_time_ms);
        }
        
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* 等待下一个周期 */
    }
}



/**
 * @brief The control tasks calculates the new throttle using your 
 *        control algorithm and the current values.
 * 
 * ==> MODIFY THIS TASK!
 *     Currently the throttle has a fixed value of 80
 *
 * @param args 
 */
void vControlTask(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */
    
    uint16_t throttle = 0;
    uint16_t cruise_target_velocity = 0;  // Target velocity for cruise control (not throttle!)
    uint16_t velocity;
    bool cruise_control_button;
    bool cruise_control_button_prev = false;
    bool cruise_control_active = false;
    bool gas_pedal;
    bool brake_pedal;

    for (;;) {
        // Read current values from queues
        xQueuePeek(xQueueCruiseControl, &cruise_control_button, (TickType_t)0);
        xQueuePeek(xQueueGasPedal, &gas_pedal, (TickType_t)0);   
        xQueuePeek(xQueueVelocity, &velocity, (TickType_t)0);     
        xQueuePeek(xQueueBrakePedal, &brake_pedal, (TickType_t)0);

        // BRAKE has highest priority - deactivates cruise control
        if(brake_pedal) {
            throttle = 0;
            cruise_control_active = false;
        }
        // GAS_PEDAL deactivates cruise control  
        else if(gas_pedal) {
            cruise_control_active = false;
            throttle += GAS_STEP;
            if(throttle > 80) {
                throttle = 80;
            }
        }
        // Cruise control button edge detection
        else if(cruise_control_button && !cruise_control_button_prev) {
            // Activate cruise control if: velocity >= 25 m/s and no pedals active
            if(velocity >= 250 && !gas_pedal && !brake_pedal) {
                if(!cruise_control_active) {
                    cruise_control_active = true;
                    cruise_target_velocity = velocity;  // Save CURRENT VELOCITY as target
                    printf("Cruise Control ON - Target: %d.%d m/s\n", velocity/10, velocity%10);
                } else {
                    cruise_control_active = false;
                    printf("Cruise Control OFF\n");
                }
            } else {
                printf("Cruise Control activation failed - Speed: %d.%d m/s (min 25.0 m/s required)\n", 
                       velocity/10, velocity%10);
            }
        }
        // Cruise control active - maintain speed within ±4 m/s
        else if(cruise_control_active) {
            int16_t speed_error = velocity - cruise_target_velocity;
            
            // Speed tolerance: ±40 units = ±4.0 m/s
            if(speed_error < -40) {  // Too slow (more than 4.0 m/s below target)
                throttle += GAS_STEP;
                if(throttle > 80) throttle = 80;
            } else if(speed_error > 40) {  // Too fast (more than 4.0 m/s above target)
                throttle -= GAS_STEP;
                if(throttle < 0) throttle = 0;
            }
            // If within tolerance (-40 to +40), keep current throttle
        }
        // No input - coast to stop
        else {
            throttle = 0;
        }

        // Set cruise control LED (Yellow) - only Control Task manages this
        BSP_SetLED(LED_YELLOW, cruise_control_active);
        
        // Save button state for edge detection
        cruise_control_button_prev = cruise_control_button;

        xQueueOverwrite(xQueueThrottle, &throttle);
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
    }
}

/**
 * @brief The function returns the new position depending on the input parameters.
 * 
 * ==> DO NOT CHANGE THIS FUNCTION !!!
 * 
 * @param position 
 * @param velocity 
 * @param acceleration 
 * @param time_interval 
 * @return 
 */
uint16_t adjust_position(uint16_t position, int16_t velocity,
                         int8_t acceleration, uint16_t time_interval)
{
  int16_t new_position = position + velocity * time_interval / 1000
    + acceleration / 2  * (time_interval / 1000) * (time_interval / 1000);

  if (new_position > 24000) {
    new_position -= 24000;
  } else if (new_position < 0){
    new_position += 24000;
  }

  return new_position;
}


/**
 * @brief The function returns the new velocity depending on the input parameters.
 * 
 * ==> DO NOT CHANGE THIS FUNCTION !!! 
 *
 * @param velocity 
 * @param acceleration 
 * @param brake_pedal 
 * @param time_interval 
 * @return 
 */
int16_t adjust_velocity(int16_t velocity, int8_t acceleration,  
		       bool brake_pedal, uint16_t time_interval)
{
  int16_t new_velocity;
  uint8_t brake_retardation = 50;

  if (brake_pedal == false) {
    new_velocity = velocity  + (float) (acceleration * time_interval) / 1000.0;
    if (new_velocity <= 0) {
        new_velocity = 0;
    }
  } 
  else { 
    if ((float) (brake_retardation * time_interval) / 1000 > velocity) {
       new_velocity = 0;
    }
    else {
      new_velocity = velocity - (float) brake_retardation * time_interval / 1000;
    }
  } 

  return new_velocity;
}

/**
 * @brief The vehicle task continuously calculates the velocity of the vehicle 
 *
 * ==> DO NOT CHANGE THIS TASK !!!  
 *
 * @param args 
 */
void vVehicleTask(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */
    uint16_t throttle;
    bool brake_pedal;
                           /* Approximate values*/
    int8_t acceleration;  /* Value between 40 and -20 (4.0 m/s^2 and -2.0 m/s^2) */
    int8_t retardation;   /* Value between 20 and -10 (2.0 m/s^2 and -1.0 m/s^2) */
    uint16_t position = 0; /* Value between 0 and 24000 (0.0 m and 2400.0 m)  */
    uint16_t velocity = 0; /* Value between -200 and 700 (-20.0 m/s amd 70.0 m/s) */
    uint16_t wind_factor;   /* Value between -10 and 20 (2.0 m/s^2 and -1.0 m/s^2) */

    for (;;) {
        xQueuePeek(xQueueThrottle, &throttle, ( TickType_t ) 0);
        xQueuePeek(xQueueBrakePedal, &brake_pedal, ( TickType_t ) 0);

        /* Retardation : Factor of Terrain and Wind Resistance */
        if (velocity > 0)
	        wind_factor = velocity * velocity / 10000 + 1;
        else 
	        wind_factor = (-1) * velocity * velocity / 10000 + 1;
        
        // retardation = wind_factor; /* test Even ground */
        
        if (position < 4000) 
            retardation = wind_factor; // even ground
        else if (position < 8000)
            retardation = wind_factor + 8; // traveling uphill
        else if (position < 12000)
            retardation = wind_factor + 16; // traveling steep uphill
        else if (position < 16000)
            retardation = wind_factor; // even ground
        else if (position < 20000)
            retardation = wind_factor - 8; //traveling downhill
        else
            retardation = wind_factor - 16 ; // traveling steep downhill

        acceleration = throttle / 2 - retardation;	  
        position = adjust_position(position, velocity, acceleration, xPeriod); 
        velocity = adjust_velocity(velocity, acceleration, brake_pedal, xPeriod);         

 
        xQueueOverwrite(xQueueVelocity, &velocity);
        xQueueOverwrite(xQueuePosition, &position); 
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
    }
}

/**
 * @brief Show vehicle position on LED strip  
 * Each LED represents 100m interval of the 2400m track
 * @param position Current vehicle position (0-24000)
 */
void show_position(uint16_t position) {
    // Don't update position LEDs if system is overloaded
    if(SystemOverloaded) {
        return;  // Keep overload indication
    }
    
    // Calculate which LED should be lit (each LED = 100m)
    uint8_t led_index = position / 1000;  // 1000 units = 100m
    
    // Ensure we don't exceed LED array bounds
    if (led_index > 23) {
        led_index = 23;
    }
    
    // Clear all position LEDs first
    for (uint8_t i = 0; i < 24; i++) {
        BSP_ShiftRegisterSetLED(i, false);
    }
    
    // Light up the current position LED
    BSP_ShiftRegisterSetLED(led_index, true);
}

/**
 * @brief The display task shows:
 *        - throttle and velocity on seven segment display
 *        - position on the 24 LEDs
 */
void vDisplayTask(void *args) {
    TickType_t xLastWakeTime = 0;
    const TickType_t xPeriod = (int)args;   /* Get period (in ticks) from argument. */

    uint16_t velocity; 
    uint16_t throttle;  
    uint16_t position;
    uint16_t velocity_display;  // Velocity in m/s for display

    uint16_t prev_position = 0;

    for (;;) {
        xQueuePeek(xQueueVelocity, &velocity, (TickType_t)0);
        xQueuePeek(xQueuePosition, &position, (TickType_t)0);
        xQueuePeek(xQueueThrottle, &throttle, (TickType_t)0);

        // Convert velocity from internal units to m/s
        velocity_display = velocity / 10;

        // Display on seven segment displays: "TTVV" format
        // TT = throttle (left two digits), VV = velocity (right two digits)
        char display_str[5];
        sprintf(display_str, "%02d%02d", throttle, velocity_display);
        BSP_7SegDispString(display_str);

        // Display position on LED strip
        show_position(position);

        // Debug output
        if(position == prev_position) {
            // No change in position, skip printing
        } else {
            printf("Velocity: %d, Throttle: %d, Position: %d\n", velocity, throttle, position);
            prev_position = position;
        }
        
        
        vTaskDelayUntil(&xLastWakeTime, xPeriod);   /* Wait for the next release. */
    }
}

/**
 * @brief Main program that starts all the tasks and the scheduler
 * 
 * ==> MODIFY THE MAIN PROGRAM!
 *        - Convert the button and control tasks to periodic tasks
 *        - Adjust the priorities of the task so that they correspond
 *          to the rate-monotonic algorithm.
 * @return 
 */
int main()
{
    BSP_Init();  /* Initialize all components on the ES Lab-Kit. */

    /* Create the tasks with correct periods and priorities (Rate Monotonic)
     * Shorter period = Higher priority
     * Button: 50ms, Priority 7 (highest)
     * Vehicle: 100ms, Priority 6  
     * Control: 200ms, Priority 5
     * Display: 500ms, Priority 4 (lowest)
     */
    xTaskCreate(vButtonTask, "Button Task", 512, (void*)pdMS_TO_TICKS(50), 7, &xButton_handle);
    xTaskCreate(vVehicleTask, "Vehicle Task", 512, (void*)pdMS_TO_TICKS(100), 6, &xVehicle_handle); 
    xTaskCreate(vControlTask, "Control Task", 512, (void*)pdMS_TO_TICKS(200), 5, &xControl_handle);
    xTaskCreate(vDisplayTask, "Display Task", 512, (void*)pdMS_TO_TICKS(500), 4, &xDisplay_handle); 
    
    // Commented out - replaced by timer
    //xTaskCreate(vwatchDog, "watchDog", 512, (void*)pdMS_TO_TICKS(1000), 11, &xwatchDog_handle);
    
    // Create watchdog timer (replaces watchdog task)
    xwatchDogTimer = xTimerCreate(
        "WatchdogTimer",               /* Timer name */
        pdMS_TO_TICKS(1000),           /* 1000ms period */
        pdTRUE,                        /* Auto-reload (periodic) */
        (void*)0,                      /* Timer ID */
        vWatchdogTimerCallback         /* Callback function */
    );
    
    xTaskCreate(vhelper, "helper", 512, (void*)pdMS_TO_TICKS(1000), 1, &xhelper_handle);
    xTaskCreate(vloadConfiguration, "loadConfiguration", 512, (void*)pdMS_TO_TICKS(25), 3, &xloadConfiguration_handle);

    /* Create the message queues */
    xQueueCruiseControl = xQueueCreate( 1, sizeof(bool));
    xQueueGasPedal = xQueueCreate( 1, sizeof(bool));
    xQueueBrakePedal = xQueueCreate( 1, sizeof(bool));
    xQueueVelocity = xQueueCreate( 1, sizeof(uint16_t));
    xQueuePosition = xQueueCreate( 1, sizeof(uint16_t));
    xQueueThrottle = xQueueCreate( 1, sizeof(uint16_t));

    /* Start the watchdog timer */
    if(xwatchDogTimer != NULL) {
        xTimerStart(xwatchDogTimer, 0);
    }

    vTaskStartScheduler();  /* Start the scheduler. */
    
    return 0;
}
/*-----------------------------------------------------------*/
