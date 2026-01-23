/*
 * ADXL_sensor.h
 *
 *  Created on: Jan 13, 2026
 *      Author: garbe
 */

#ifndef INC_ADXL_SENSOR_H_
#define INC_ADXL_SENSOR_H_

#include "main.h"
#include <stdio.h>
#include "task.h"

void id_capteur(void);
void ADXL_Write(uint8_t regAddr, uint8_t value);
void ConfigSensor(void);
void ReadSensor(void);
void ADXL_Read(uint8_t regAddr, uint8_t *rxBuffer, uint8_t size);

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} AxisData_t;

union u {
	uint16_t value;       // la valeur complète sur 16 bits

	struct
	{
		uint8_t lsb;               // Least Significant Byte (octet bas)
		uint8_t msb;               // Most Significant Byte (octet haut)
	} bytes;
};

#endif /* INC_ADXL_SENSOR_H_ */
