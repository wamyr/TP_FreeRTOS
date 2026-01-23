/*
 * ADXL_sensor.c
 *
 *  Created on: Jan 13, 2026
 *      Author: garbe
 */
#include "ADXL_sensor.h"

HAL_StatusTypeDef status;
uint16_t Adress_size = 1;


void id_capteur(void){
	uint8_t reg_addr = 0x00; // Registre DEVID
	uint8_t tx_buffer;       // Buffer d'envoi
	uint8_t rx_buffer = 0;   // Buffer de réception
	// --- ÉTAPE 1 : Préparation de l'adresse ---
	// Pour lire en SPI sur l'ADXL345, il faut mettre le Bit 7 à 1.
	// 0x00 (DEVID) | 0x80 (Bit de lecture) = 0x80
	tx_buffer = reg_addr | 0x80;

	// --- ÉTAPE 2 : Chip Select BAS (Activation) ---
	// Adaptez GPIOA et GPIO_PIN_4 selon votre configuration CubeMX
	HAL_GPIO_WritePin(Cs_GPIO_Port, Cs_Pin, GPIO_PIN_RESET);

	// --- ÉTAPE 3 : Transaction SPI ---
	// 1. On envoie l'adresse du registre à lire
	if (HAL_SPI_Transmit(&hspi2, &tx_buffer, 1, 100) == HAL_OK)
	{
		// 2. On reçoit la réponse (l'ADXL envoie la donnée)
		if (HAL_SPI_Receive(&hspi2, &rx_buffer, 1, 100) == HAL_OK)
		{
			printf("Succes ! ID lu : 0x%02X (Attendu: 0xE5)\r\n", rx_buffer);
		}
		else
		{
			printf("Erreur Reception SPI.\r\n");
		}
	}
	else
	{
		printf("Erreur Transmission SPI.\r\n");
	}

	// --- ÉTAPE 4 : Chip Select HAUT (Désactivation) ---
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

	printf("idSensor stop \r\n");
}

// Définitions des registres utiles pour l'exemple
#define ADXL345_REG_POWER_CTL    0x2D
#define ADXL345_REG_DATA_FORMAT  0x31

/**
 * @brief  Écrit une valeur dans un registre de l'ADXL345
 * @param  regAddr: Adresse du registre (ex: 0x2D)
 * @param  value: Valeur à écrire (ex: 0x08)
 */
void ADXL_Write(uint8_t regAddr, uint8_t value)
{
	//peut être protégé avec des sémaphores
	uint8_t data[2];

	// SPI Write Protocol ADXL345:
	// Bit 7 à 0 (Write) | Bit 6 à 0 (Single Byte)
	// Donc on envoie l'adresse brute (tant qu'elle est < 0x7F)
	data[0] = regAddr;
	data[1] = value;

	// 1. CS Low (Activation)
	HAL_GPIO_WritePin(Cs_GPIO_Port, Cs_Pin, GPIO_PIN_RESET);

	// 2. Transmission des 2 octets (Adresse + Valeur)
	HAL_SPI_Transmit(&hspi2, data, 2, 100);

	// 3. CS High (Désactivation)
	HAL_GPIO_WritePin(Cs_GPIO_Port, Cs_Pin, GPIO_PIN_SET);
}

void ADXL_Read(uint8_t regAddr, uint8_t *rxBuffer, uint8_t size)
{
	// SPI Read Protocol ADXL345:
	// Bit 7 = 1 (Read Mode)
	// Bit 6 = 1 si on lit plusieurs octets (Multi-byte mode), sinon 0

	// On prépare l'adresse à envoyer
	regAddr |= 0x80; // Met le bit 7 à 1 (Lecture)

	if (size > 1) {
		regAddr |= 0x40; // Met le bit 6 à 1 (Auto-increment pour lecture multiple)
	}

	// 1. CS Low (Activation)
	HAL_GPIO_WritePin(Cs_GPIO_Port, Cs_Pin, GPIO_PIN_RESET);

	// 2. Envoi de l'adresse du registre qu'on veut lire
	HAL_SPI_Transmit(&hspi2, &regAddr, 1, 100);

	// 3. Réception des données (L'horloge tourne, le MISO envoie les data)
	HAL_SPI_Receive(&hspi2, rxBuffer, size, 100);

	// 4. CS High (Désactivation)
	HAL_GPIO_WritePin(Cs_GPIO_Port, Cs_Pin, GPIO_PIN_SET);
}

void ConfigSensor(void){
	//wake up sensor
	uint8_t Power_ctl = 0x2d;
	uint8_t Power_ctl_value = 0x08;

	ADXL_Write(Power_ctl, Power_ctl_value);
	//interrupt activate
	uint8_t int_enable_add = 0x2e;
	uint8_t int_enable_value = 0x80;

	ADXL_Write(int_enable_add, int_enable_value);
/*
	//Accelerometer Full resolution
	uint8_t FR_acc_add = 0x31;
	uint8_t FR_acc_value = 0x09;

	ADXL_Write(FR_acc_add, FR_acc_value);
*/
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	/* Prevent unused argument(s) compilation warning */
	if (GPIO_Pin == Read_interrupt_Pin){
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;

		// On "donne" le sémaphore depuis l'interruption
		xSemaphoreGiveFromISR(SemDataReady, &xHigherPriorityTaskWoken);

		// Si la tâche qui attend ce sémaphore est plus prioritaire que la tâche en cours,
		// on force un changement de contexte immédiat pour y aller tout de suite.
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}

void ReadSensor(void)
{

	uint8_t sensor_add = 0x32;
	uint8_t sensor_length = 6;
	uint8_t sensor_value[sensor_length];
	ADXL_Read(sensor_add, sensor_value, sensor_length);
	// Préparation du paquet à envoyer
	AxisData_t dataToSend;
	union u converter;

	// Conversion X
	converter.bytes.lsb = sensor_value[0];
	converter.bytes.msb = sensor_value[1];
	dataToSend.x = converter.value;

	// Conversion Y
	converter.bytes.lsb = sensor_value[2];
	converter.bytes.msb = sensor_value[3];
	dataToSend.y = converter.value;

	// Conversion Z
	converter.bytes.lsb = sensor_value[4];
	converter.bytes.msb = sensor_value[5];
	dataToSend.z = converter.value;

	// Envoi du paquet complet dans la queue
	// On envoie UN seul item qui contient tout
	xQueueSend(TaskRead_queue, &dataToSend, 10);
}

