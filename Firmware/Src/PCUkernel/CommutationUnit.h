//enum PCstateCommands;

#ifndef _CU_
#define _CU_

#include "PCUkernelConf.hpp"
#include <stdint.h>

namespace CU {	// Commutation Unit
/*
*/
// Коды состояния СК
//
enum {
	// Неопределённое состояние. 
	// Выставляется после пуска БСК до первого измерения состояния.
	PC_STATE_INDEFINITE = 0,
	// СК замкнут
	PC_STATE_ON = 1,
	// СК разомкнут
	PC_STATE_OFF = 2,
	// СК в режиме «мигание», замкнут
	PC_STATE_BINKING_ON = 3,
	// СК в режиме «мигание», разомкнут
	PC_STATE_BINKING_OFF = 4
};
// Коды команд управления СК
//
enum PCstateCommands{
	// Не менять состояние СК
	PC_SET_NOTHING = 0,
	// Замкнуть СК
	PC_SET_ON = 1,
	// Разомкнуть СК
	PC_SET_OFF = 2,
	// Активировать режим мигания
	PC_SET_BLINKING = 3
};
// Причины размыкания СК
//
enum PCoffReasons{
	// Ккоманда мастера
	REASON_COMMAND = 0,
	REASON_DEFAULT_STATE = 1,	// после запуска БСК
	REASON_UNCONTROL = 2,       // не управляется (из-за разомкнутого силового реле)
	REASON_BREAKDOWN = 3,		// СК был разомкнут по пробою 
	REASON_ON_OR_BLNKING = 4,	// замкнут или в режиме мигания
	REASON_VOLTAGE_DOWN = 5,	// разомкнут после пропадания напряжения фазы
	REASON_WIN_SUM_TRASHOLD = 6,// оконным сумматором по превышению тока
	REASON_OWERLOAD = 7,		// перегрузка (превышение мощности через СК)
	REASON_REQUEST_TIMEOUT = 8,	// СК разомкнут после превышения максимального 
								// времени между запросами мастера сети.
	REASON_CONSTANT_PC_STATE = 9,// СК разомкнут из-за неизменяемых состояний СК
	REASON_WIN_SUM_TRASHOLD_NB = 10,  // оконным сумматором по превышению тока,
									  // не сбрасываемая причина 
									  // (для того чтоб мастер успевал прочесть)
};

//=============================================================================
//======================== CommutationUnit.cpp ===========================
// Инициализирует модуль коммутиций
// mode: режим работы тактирования мигания СК. true - мастер, тактирует, 
// false - подчиненный читает импульсы.
void Init ();
// Обработчик прерывания одного полупериода силовой синусоиды
// В этом обработчике исполняются команды установкии состояния СК
// и читаются текущие состояния СК
void FreqIRQhandler();
// Задача мигания СК
// Должна вызываться периодически с периодом = период мигания / 2
// ajust: требование жесткой корректировки фазы мигания 
//		(true - корректировать жестко)
// phase: фаза жесткой корректировки (фаза в которую нужно выставить мигание)
void BlinkingTask(const bool ajust = false, const bool phase = false);
// Запуск таймера периода мигания
void StartBlinkingTimer();
// Остановка таймера периода мигания
void StopBlinkingTimer();

// Читает состояние СК
// pcNum: номар СК 1 .. PCU_PC_NUM
// Возвращает true, если СК включен, false - выключен или pcNum вне диапазона.
bool GetPCstate (uint8_t pcNum);
// Интерфейстная функция для установки состояния СК
// pcNum: номар СК 1 .. PCU_PC_NUM
// pcStateCode: коды команд управления СК
// reason: причины размыкания СК
void SetPCstate(uint8_t pcNum, const PCstateCommands pcStateCode, const PCoffReasons reason = REASON_COMMAND);
// Аналогично SetPCstate для всех СК
void SetAllPCstate(const PCstateCommands pcStateCode, const PCoffReasons reason = REASON_COMMAND);

//=============================================================================


} // CU
#endif	// _CU_