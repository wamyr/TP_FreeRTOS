/*
 * task.h
 *
 *  Created on: Nov 21, 2025
 *      Author: sammy
 */

#ifndef INC_TASK_H_
#define INC_TASK_H_

#include <stdio.h>
#include "cmsis_os.h"
#include "gpio.h"
#include "fonctions.h"
#include "Shell.h"
#include "Const.h"
#include "ADXL_sensor.h"
#include "spi.h"

#define ADXL345_REG_DEVID          0x00
#define ADXL345_REG_POWER_CTL      0x2D
#define ADXL345_REG_DATA_FORMAT    0x31
#define ADXL345_REG_DATAX0         0x32

#define PERIOD_TOGGLE (100 / portTICK_PERIOD_MS) // Corresponds to 100ms.
#define DELAY_100MS (100 / portTICK_PERIOD_MS)
#define DELAY_1S (1000 / portTICK_PERIOD_MS) // Corresponds to 1000ms.


extern TaskHandle_t h_task_ToggleLED ;
extern int btn_flag ;
extern TaskHandle_t h_task_spam;
extern TaskHandle_t HandleTaskTake;
extern TaskHandle_t h_task_shell;
extern TaskHandle_t h_task_overflow;
extern TaskHandle_t h_task_IdSensor;
extern TaskHandle_t h_task_ConfigSensor;
extern SemaphoreHandle_t SemDataReady;
extern QueueHandle_t TaskRead_queue;
extern TaskHandle_t h_task_DisplaySensor;
extern TaskHandle_t h_task_ReadSensor;
extern TaskHandle_t h_task_ConfigSensor;

void task_IdSensor(void * unused);
void task_configSensor(void * unused);
void Task_ReadSensor(void * unused);
void task_DisplaySensor(void *unused);
void task_shell (void* unused);
void task_spam(void * unused);
void task_ToggleLED(void * unused);
void taskGive(void * unused);
void taskTake(void * unused);
void task_bug(void * pvParameters);
void task_stack_overflow(void *unused);

#endif /* INC_TASK_H_ */
