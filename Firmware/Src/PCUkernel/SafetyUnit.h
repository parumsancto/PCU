#ifndef _SU_
#define _SU_

#include "PCUkernelConf.hpp"
#include <stdint.h>

namespace SU {	// SafetyUnit
/*
*/
	
// Защита от потери связи с мастером
//
// Начало задержки ожидания запросов мастера
void StartMasterRequestDelay ();

// Возвращает true, если время ожидания запросов мастера истекло
bool IsMasterRequestDelayOver ();


// Защита от одинаковых команд мастера на протяжении длительного времени
//
// Получение команды от мастера
// state - закодированное состояние всех СК
void SetTargetPcState ( const uint32_t state );
void ResetTargetPcState ();

// Возвращает true, если целевые состояния не меняются
// на протяжении заданного времени
bool IsTargetPcStateNotChange ();
	
} // SU
#endif	// _SU_