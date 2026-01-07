#include "CpuTemperatureUnit.h"
#include "SimpleMovingAverage.hpp"
#include "MBtask.hpp"

namespace CPUTU {	// CpuTemperatureUnit

// Скользящая средняя для усреднения показаний АЦП датсика температуры
SimpleMovingAverage		SMAtemperature(12, 150);
// Флаг периода синусоиды. Выставляется при пересечении силовой синусоидой нуля.
// Служит для синхронизации отбора показаний темперауры с силовой синусоидой.
bool					fPeriodIRQ = false;

// переменные для таймера задержки
uint32_t	Tic;
bool		fTic = false;

	
void Init ()
{
}

void FreqIRQhandler()
{
	// Выставление флага периода синусоиды
	fPeriodIRQ = true;
}

void VmeasuringIRQhandler(const uint16_t Vmeasure)
{
	uint16_t	temp;
	
	pMBregs->GetRegisterValue(MB_POWER_FREQ, &temp);
	// Если выставлен флаг периода синусоиды или силовая синусоида отсутствует
	if (fPeriodIRQ || temp == 0)
	{
		// Фиксация показаний датчика температуры
		SMAtemperature.Push((uint16_t)Vmeasure);
		// Очистка флага периода синусоиды
		fPeriodIRQ = false;
	}
}

void Task()
{	
	// Если таймер задержки не установлен
	if (!fTic)
	{
		// Сохранение ожидаемого значения счетчика
		Tic = HAL_GetTick() + 1500;
		fTic = true;
	}
	// Если таймер задержки установлен и задержка прошла
	else if (HAL_GetTick() >= Tic)
	{
		fTic = false;
		
		float	temperature;
		uint16_t	temp16;
		
		// Расчет напряжения на датчике температуры
		temperature = SMAtemperature.fGetAvg() / (4095.0 / ADC_V_REF);
		// Расчет температуры в градусах цельсия
		temperature = (((temperature - 760.0) / 2.5) + 25.0);
		// Сохранение температуры в регистр ModBus
		pMBregs->SetRegisterValue(MB_TEMPERATURE, lround(temperature * 100.0));
		
		// Выключение силового реле 
		// при достижении максимальной температуры процессора
		//
		pMBregs->GetRegisterValue(MB_TEMPERATURE_HI_TRESHOLD, &temp16);
		if (lround(temperature) >= temp16)
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_STOP);
	}
}

} // CPUTU