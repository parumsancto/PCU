#ifndef _DU_
#define _DU_

#include "PCUkernelConf.hpp"
#include <stdint.h>

namespace DU {	// DiagnosticUnit
/*
*/
//=============================================================================
//========================= DiagnosticUnit.cpp ============================
// класификаторы состояний СК
enum PCstateClassifier {
	INDETERMINABLE = 0,			// Невозможно определить
	NORMAL_ON = 1,				// Норма (включено)
	OVERLOAD = 2,				// Перегрузка
	UNDERLOAD = 3,				// Недогрузка
	SHORT_CIRCUIT = 4,			// КЗ в канале
	CRITICAL_UNDERLOAD = 5,		// Критическая недогрузка
	NO_LOAD = 6,				// Нет нагрузки
	BREAK_PC_CONTROL = 7,		// Обрыв управления СК
	BREAK_PC_UK_SENSOR = 8,   	// Обрыв датчика СК
	NORMAL_OFF = 9,              // Норма (выключено)
	BREAK_CURRENT_SENSOR = 10,	// Неисправность измерителя тока
	BREAKDOWN = 11,				// Пробой СК
	CABLE_SHORT_CIRCUIT = 12,	// Смыкание кабеля
	VOLTAGE_OUT_OF_RANGE = 13,	// Выход напряжения за рабочий диапазон
	BLOCKED_BY_POWER_RELAY = 14	// Заблокирован в выкл. сост. после выключения силового реле
};

// Сбрасывает код диагностики
void ResetDiagnostic ();
//
void StartDeadTime (const uint8_t pcNum);
// Расчитывает код диагностики
void DoDiagnostic ();
//=============================================================================

} // DU
#endif	// _DU_