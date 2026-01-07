#include "InputPowerManager.h"

#include "MBtask.hpp"

namespace IPM {	// InputPowerManager

bool		PowerInputState = false;	
// Флаг аварийного отключения реле силовой фазы
// Блокирует включение до момента когда источник аварийного отключения 
// включит реле сам
bool		fBlock = false;
	
// переменные для таймера задержки
uint32_t	Tic;
bool		fTic = true;	

// возвращает false пока не пройдет переданное через delay_ms время 
bool DelayTimer (const uint16_t delay_ms)
{
	// Если таймер задержки не установлен
	if (!fTic)
	{
		// Сохранение ожидаемого значения счетчика
		Tic = HAL_GetTick() + delay_ms;
		fTic = true;
		return false;
	}
	// Если таймер задержки установлен и задержка прошла
	else if (HAL_GetTick() >= Tic)
	{
		fTic = false;
		return true;
	}
	return false;
}	
	
void Task ()
{
	// Подача стоба на пин поддержки реле силовой фазы в скоммутированном состоянии
	//
	// Если прошло время полупериода строба
	if (DelayTimer(1))
		// Если разрешена силовая запитка
		if (PowerInputState)
		{
			// Смена состояния пина управления
			HAL_GPIO_TogglePin(PWM_10KHz_GPIO_Port, PWM_10KHz_Pin);
			// Установка регистра ModBus для сигнализации активного состояния
			pMBregs->SetRegisterValue(MB_WDG_STATE, 1);
		}
		// Если запрещена силовая запитка
		else
			// Установка регистра ModBus для сигнализации пассивного состояния
			pMBregs->SetRegisterValue(MB_WDG_STATE, 0);
}

void SetPowerInputState (const who sourceID, const bool state) 
{
	uint16_t	opMode;	
	
	// Если источник высокоприоритетный
	if (sourceID == VMU_FREQ_IRQ)
	{
		fBlock = !state;
		PowerInputState = state;
	}
	else
	{
		// Если управление не заблокировано
		if (!fBlock)
			PowerInputState = state;
	}
	
	// Блокировка включения
	//
	// Чтение режима работы БСК
	pMBregs->GetRegisterValue(MB_PCU_OPMODE, &opMode);
	// В режиме STOP и режиме калибровки измерителя напряжения
	// Если режим работы СТОП и целевое состояние силового реле активное
	if ((opMode == PCU_OPMODE_STOP || opMode == PCU_OPMODE_V_CALIBR) && state)
		// Установка пассивного состояния силового реле
		PowerInputState = false;
}

bool GetPowerInputState ()
{
	return PowerInputState;
}

} // IPM