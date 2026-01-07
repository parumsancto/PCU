#ifndef _MB_TASK_
#define _MB_TASK_

#include "ModBusRS485.hpp"
#include "ModBusHoldingRegisters.hpp"
#include "TimeCounter.hpp"
#include "PCU_MBregsAddrs.h"

typedef uint8_t	u8;
typedef uint16_t	u16;

// Указатель на счетчик времени
extern TimeCounter *pTmr;
// Указатель на интерфейс ModBus
extern ModBusRS485slave *pMB;
// Указатель на регистры ModBus
extern ModBusHoldingRegisters	*pMBregs;


// Инициализаци всего стека ModBus
// Вызвать один раз перед выполнением основного цикла программы
void ModBusInit();
// Задача ModBus
// Вызывать в основном цикле программы
uint8_t ModBusTask();

#endif	// _MB_TASK_