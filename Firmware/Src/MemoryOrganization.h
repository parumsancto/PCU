/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef _MEMORY_ORGANIZATION_H_
#define _MEMORY_ORGANIZATION_H_

//#define VECTOR_TABLE_SIZE			

// Sector 0
#define VECTOR_TABLE_START			0x08000000
#define VECTOR_TABLEEND				0x08007FFF

// Sector 1
// регистры ModBus
// Sector 2
// регистры ModBus

// Sector 3
#define SERIAL_NUM_ADDR				0x0800C000	// Серийный номер
#define PCB_REVISION_ADDR			0x0800C004	// Ревизия ПП
#define PCB_CONFIGURATION_ADDR		0x0800C008	// Конфигурация ПП

// Sector 4
#define FIRMWARE_START				0x08010000
#define FIRMWARE_END				0x0801FFFF

#endif	// _MEMORY_ORGANIZATION_H_
