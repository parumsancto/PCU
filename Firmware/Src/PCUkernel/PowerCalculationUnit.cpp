#include "PowerCalculationUnit.h"

#include "CommutationUnit.h"
#include "VoltageMeasuringUnit.h"
#include "CurrentMeasuringUnit.h"
#include "MBtask.hpp"

#include <math.h>

namespace PWCU {	// PowerCalculationUnit
     
//static const uint16_t	POWER_UPDATE_PERIOD_MS = 2000;
//bool		fTmr = false;	//
//uint32_t	TmrTic;		//

// Выполняет расчет мощности, обновление максимумов мощности, 
// выключение каналов по перегрузке
void MakeCalculations();
	
void Init ()
{
}

/*
void Task()
{
	// Если флаг таймера сброшен
	if (!fTmr)
	{
		// Сохранение ожидаемого значения счетчика
		TmrTic = HAL_GetTick() + POWER_UPDATE_PERIOD_MS;
		//
		fTmr = true;
	}	
	// Если сторожевой флаг установлен и прошло лимитное время
	if (fTmr && HAL_GetTick() >= TmrTic)
	{	// Срабатывание таймера
		fTmr = false;
		
		MakeCalculations();
	}
}
*/

void Task()
{
	// Если есть свежие измерения тока и напряжения
	if (VMU::fUpdate && CMU::fUpdate)
	{	
		// Сброс флагов наличия свежих измерений
		VMU::fUpdate = false;
		CMU::fUpdate = false;
		
		// Расчет мощности,
		// обновление максимумов мощности, 
		// выключение каналов по перегрузке
		MakeCalculations();
	}
}


inline void MakeCalculations()
{
	uint16_t	temp16,
			up;		// округленное целое значение мощности через СК
	float	u,		// текущее значение напряжения на СК
			i, 		// текущее значение тока через СК
			p;		// текущая мощность через СК

	// Чтение текущего напряжения
	pMBregs->GetRegisterValue(MB_V_POWER_IN, &temp16);
	u = (float)temp16 * 0.01;
	// Перебор всех СК
	for (uint16_t pcN = 0; pcN < PCU_PC_NUM; pcN++)
	{
		// Чтение тока текущего СК
		pMBregs->GetRegisterValue(MB_CURRENT_CH1 + pcN, &temp16);
		i = (float)temp16 * 0.001;
		// Расчет мощности через текущий СК
		p = u * i;
		up = lround(p);
		// Сохранение расчитанной мощности в регистр ModBus
		pMBregs->SetRegisterValue(MB_PC1_POWER + pcN, lround(p * 10.0));
		//===================================================================
		// Чтение максимальной зафиксированной мощьности через СК
		pMBregs->GetRegisterValue(MB_PC1_MAX_POWER + pcN, &temp16);
		// Если текущая мощьность больше максимально зафиксированной
		if (up > temp16)
			// Обновление максимально зафиксированной мощности на текущую
			pMBregs->SetRegisterValue(MB_PC1_MAX_POWER + pcN, up);
		//===================================================================
		// Чтение уставки максимально - допустимой мощьности через СК
		pMBregs->GetRegisterValue(MB_PC1_SET_POWER_TRASHOLD + pcN, &temp16);
		// Если текущая мощность больше максимально допустимой и СК включен
		if ( up >= temp16 && CU::GetPCstate(pcN+1) )
			// Отключение СК с выставлением причины отключения
			CU::SetPCstate(pcN + 1, CU::PC_SET_OFF, CU::REASON_OWERLOAD);
	}
}

} // PWCU