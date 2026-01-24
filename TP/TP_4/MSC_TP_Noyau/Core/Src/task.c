/*
 * task.c
 *
 *  Created on: Nov 21, 2025
 *      Author: sammy
 */

#include "task.h"

TaskHandle_t h_task_shell;

void task_shell (void* unused)
{
	shell_init();
	shell_add('f', fonction, "Une fonction inutile");
	shell_add('a', addition, "Ma super addition");
	shell_add('l', ToggleLED, "Une fonction qui prend en paramètre Period_toggle compris entre 0 et 4.9s.");
	shell_add('s', spam, "spam avec message nombre frequence");
	shell_add('t', Shell_Command_Stats, "Return stats");/*
	shell_add('i',id_sensor, "Return who Am I of ADXL sensor");
	shell_add('d',DisplaySensor, "Return value of accelerometer of ADXL sensor");*/
	shell_run();

	// une tâche ne doit JAMAIS retourner ou alors utiliser vtaskdelete
	// ici dans tout les cas c'est une boucle infini donc ne retournera rien.
}


/*
TaskHandle_t h_task_overflow;

void task_stack_overflow(void *unused) {
    // Tentative d'allouer 2000 octets sur une pile de 1024 octets
    // Le compilateur peut parfois optimiser cela, pour être sûr on écrit dedans.
    volatile uint8_t grosTableau[2000];

    // On remplit le tableau pour être sûr d'écraser la mémoire
    for(int i = 0; i < 2000; i++) {
        grosTableau[i] = 0xBB;
    }

    for(;;) {
        vTaskDelay(100);
    }
}*/

int btn_flag;
TaskHandle_t h_task_ToggleLED;

void task_ToggleLED(void * unused)
{
	HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, RESET);
	vTaskSuspend(NULL);
	for (;;){
		HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
		vTaskDelay(Period_Toggle);
	}
}


TaskHandle_t h_task_spam;

void task_spam(void * unused)
{
	vTaskSuspend(NULL);
	for (;;){
		for(int i = 0; i < number_msg; i++){
			printf("%s \r\n", message);
			vTaskDelay(Period_Delay_msg);
		}
		vTaskResume(h_task_shell); //without this line the shell command line doesn't display properly
		vTaskSuspend(NULL);
	}
}


//SemaphoreHandle_t sem_task;
//sem_task = xSemaphoreCreateBinary();
TaskHandle_t HandleTaskTake;

void taskGive(void * unused)
{
	uint32_t taskGive_delay = DELAY_100MS;
	uint32_t CurrentTime;
	for(;;)
	{
		printf("TaskGive: I'm going to give a semaphore \r\n");
		//xSemaphoreGive(sem_task);
		xTaskNotifyGive(HandleTaskTake);
		printf("TaskGive: I gave semaphore \r\n");

		CurrentTime= HAL_GetTick();
		if (xQueueSend(TaskGT_queue, &CurrentTime, 0) != pdPASS)
			printf("Queue full !\r\n");

		vTaskDelay(taskGive_delay);
		taskGive_delay+=DELAY_100MS;
	}
}

void taskTake(void * unused)
{
	uint32_t ReceivedTick;
	for(;;)
	{
		printf("TaskTake: I'm going to take a semaphore \r\n");
		uint32_t status = ulTaskNotifyTake(pdTRUE, DELAY_1S);
		if (xQueueReceive(TaskGT_queue, &ReceivedTick, portMAX_DELAY) == pdTRUE)
		{
			printf("Current tick received : %lu\r\n", ReceivedTick);
		}
		//if (xSemaphoreTake(sem_task, pdMS_TO_TICKS(1000)) == pdTRUE)
		if (status > 0)
		{
			printf("TaskTake: I took semaphore \r\n");
		}
		else
		{
			printf("TaskTake ERROR: semaphore NOT received within 1s!\r\n");
			printf("TaskTake: Performing software reset...\r\n");
			NVIC_SystemReset();
		}
	}
}



void task_bug(void * pvParameters)
{
	int delay = (int) pvParameters;
	for(;;)
	{
		if (xSemaphoreTake(Task_bug_mutex, portMAX_DELAY) == pdTRUE)
		{
			printf("Je suis %s et je m'endors pour \
			%d ticks\r\n", pcTaskGetName(NULL), delay);
			xSemaphoreGive(Task_bug_mutex);
		}
		else
		{
			printf("%s ERROR: semaphore mutex NOT received within %lu !\r\n", pcTaskGetName(NULL), portMAX_DELAY);
			printf("Performing software reset...\r\n");
			NVIC_SystemReset();
		}
		vTaskDelay(delay);
	}
}


TaskHandle_t h_task_IdSensor;
void task_IdSensor(void * unused)
{
	printf("idSensor start (Mode SPI)\r\n");

	// On suspend la tâche au démarrage (attente d'un appel shell/bouton)
	vTaskSuspend(NULL);

	for (;;)
	{
		printf("Tentative de lecture SPI...\r\n");
		id_capteur();
		// La tâche se rendort jusqu'au prochain appel
		vTaskSuspend(NULL);
	}
}

TaskHandle_t h_task_ConfigSensor;
void task_configSensor(void * unused)
{
	printf("ConfigSensor init (Mode SPI)\r\n");
	// On suspend la tâche au démarrage (attente d'un appel shell/bouton)
	vTaskSuspend(NULL);

	for (;;)
	{
		printf("Tentative de Config sensor...\r\n");
		ConfigSensor();
		printf("Config sensor terminé...\r\n");
		// La tâche se rendort jusqu'au prochain appel
		vTaskSuspend(NULL);
	}
}

SemaphoreHandle_t SemDataReady;
QueueHandle_t TaskRead_queue;
#define TaskRead_iter_max 8

TaskHandle_t h_task_ReadSensor;
void Task_ReadSensor(void * unused)
{
	SemDataReady = xSemaphoreCreateBinary();
	TaskRead_queue = xQueueCreate(8, sizeof(AxisData_t));
	for(;;)
	{
		if (xSemaphoreTake(SemDataReady, portMAX_DELAY) == pdTRUE)
		{
			ReadSensor();
		}
	}
}
TaskHandle_t h_task_DisplaySensor;
void task_DisplaySensor(void *unused){
	AxisData_t receivedData;
	vTaskSuspend(NULL);
	for(;;)
	{
		if (xQueueReceive(TaskRead_queue, &receivedData, portMAX_DELAY) == pdTRUE)
		{
			// Affichage découplé de la lecture
			printf("X: %d | Y: %d | Z: %d \r\n", receivedData.x, receivedData.y, receivedData.z);
		}
		vTaskSuspend(NULL);
	}
}


