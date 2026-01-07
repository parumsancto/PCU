#include "DiagnosticUnit.h"

#include "math.h"

#include "MBtask.hpp"
#include "CommutationUnit.h"
#include "CurrentMeasuringUnit.h"
#include "InputPowerManager.h"

extern TimeCounter 		*pTmr;

namespace DU {	// DiagnosticUnit
// Возвращает ID таймера задержки диагностии для указанного номера СК
TimeCounter::CountersID PCtoTmrID (const uint8_t pcNum);
// Возвращает ID таймера задержки диагностики пробоя для указанного номера СК
TimeCounter::CountersID PCtoBreakdownTmrID (const uint8_t pcNum);

// Сбрасывает код диагностики
void ResetDiagnostic ()
{
}

void StartDeadTime (const uint8_t pcNum)
{
	uint16_t		integrPeriods;//, winSumSize;
	uint32_t		DeadTimeMs = 250;
	uint32_t		BreakdownDeadTimeMs = 1000;
	
	//pMBregs->GetRegisterValue(MB_WIN_SUM_SIZE, &winSumSize);
	// Чтение количество периодов интегрирования для измерителя тока
	pMBregs->GetRegisterValue(MB_INTEGR_PERIODS, &integrPeriods);
	// Расчет времени игнорирования (в мс) диагностики СК после переключения
	//			-- умножение на 1000 чтоб получить миллисекунды
	//			|              -- длина скользящей средней
	//			|			|
	DeadTimeMs = 1000 * VOLT_MEAS_INTEGR_SIZE(integrPeriods+CMU::STAB_PERIODS) / CMU_ADC_RFEQ;
	DeadTimeMs += DeadTimeMs;	// чтоб наверняка успели обновиться измерения тока
	
	if ( pcNum < 1 || pcNum > PCU_PC_NUM )
		return;
	
	pTmr->ResetCounter_ms (PCtoTmrID(pcNum), DeadTimeMs);
	pTmr->ResetCounter_ms (PCtoBreakdownTmrID(pcNum), BreakdownDeadTimeMs);
}

// Расчитывает код диагностики
void DoDiagnostic ()
{
	uint16_t	P1_half, Pcontr, Umeas, pcState, uk, 
			LC,		// КЛ
			CLC,		// ККЛ
			P1, Umin, Umax, offReason, Psc,
			diagCode,
			tmp16;
	bool	Uk;
	bool	wdgOffBreakdown;
	float	Pmeas;
	
	pMBregs->GetRegisterValue(MB_V_POWER_IN, &Umeas);
	Umeas = Umeas / 100;
	pMBregs->GetRegisterValue(MB_UK_VOTLTAGE, &uk);
	pMBregs->GetRegisterValue(MB_WDG_OFF_BREAKDOWN, &tmp16);
	wdgOffBreakdown = tmp16 == 0 ? false : true;
	
	// Перебор всех СК
	for ( uint8_t pc = 0, shift1 = 0, shift2 = 0; 
		 pc < PCU_PC_NUM; 
		 pc++, shift1+=10, shift2++ )
	{
		diagCode = INDETERMINABLE;
		
		// Чтение параметров диагностики текущего СК
		//
		pMBregs->GetRegisterValue(MB_PC1_LC + shift1, &LC);
		pMBregs->GetRegisterValue(MB_PC1_CLC + shift1, &CLC);
		pMBregs->GetRegisterValue(MB_PC1_PSC + shift1, &Psc);
		pMBregs->GetRegisterValue(MB_PC1_TURN_OFF_RESON + shift2, &offReason);
		pMBregs->GetRegisterValue(MB_PC1_P1 + shift1, &P1);
		pMBregs->GetRegisterValue(MB_PC1_UMIN + shift1, &Umin);
		pMBregs->GetRegisterValue(MB_PC1_UMAX + shift1, &Umax);
		
		// Если диагностические параметры вне диапазона
		if (LC == 0 &&
		    CLC > LC &&
			Psc == 0 &&
			P1 == 0 &&
			Umin >= Umax)
			continue;
		
		// Чтение измеренных параметров текущего СК
		//
		pMBregs->GetRegisterValue(MB_PC1_POWER + shift2, &tmp16);
		Pmeas = (float)tmp16 * 0.1;
		pMBregs->GetRegisterValue(MB_PC1_STATE + shift2, &pcState);
		
	     //
		P1_half = P1/2;
		Pcontr = P1 * CLC;
		Uk = (uk & (1<<shift2)) > 0;
		
		// определение классификатора СК
		//
		if ( pcState == CU::PC_STATE_ON || 
		     pcState == CU::PC_STATE_BINKING_ON )
		{
			uint16_t	Pnorm_min = P1 * LC - P1_half;
			uint16_t	Pnorm_max = P1 * LC + P1_half;
			uint16_t	Pcontr_mod = (uint16_t)abs((float)(Pcontr - P1_half));
			
			if (Pmeas >= Pcontr_mod && Pmeas < Pnorm_max && Uk)
				diagCode = NORMAL_ON;
			if (Pmeas >= Pnorm_max && Uk)
				diagCode = OVERLOAD;
			if (Pmeas <= Pnorm_min && Uk)
				diagCode = UNDERLOAD;
			if (Pmeas > Psc)
				diagCode = SHORT_CIRCUIT;
			if (Pmeas <= Pcontr_mod && Pmeas > P1_half && Uk)
				diagCode = CRITICAL_UNDERLOAD;
			if (Pmeas <= P1_half && Uk)
				diagCode = NO_LOAD;
			if (Pmeas <= P1_half && !Uk)
				diagCode = BREAK_PC_CONTROL;
			if (Pmeas >= P1_half && Pmeas <= Psc && !Uk)
				diagCode = BREAK_PC_UK_SENSOR;
			
			// Игнорирование диагностики СК после переключения
			// Если время отключенной диагностики не истекло
			if ( !pTmr->CheckCounter(PCtoTmrID(pc+1)) )
				diagCode = NORMAL_ON;
		}
		else if ( pcState == CU::PC_STATE_OFF || 
			     pcState == CU::PC_STATE_BINKING_OFF )
		{
			if (Pmeas < P1_half && !Uk)
				diagCode = NORMAL_OFF;
			if (Pmeas >= P1_half && !Uk)
				diagCode = BREAK_CURRENT_SENSOR;
			// Если пробой СК
			if (Pmeas >= P1_half && Uk)
				diagCode = BREAKDOWN;
			if (Pmeas < P1_half && Uk)
				diagCode = CABLE_SHORT_CIRCUIT;
			
			// Игнорирование диагностики СК после переключения
			// Если время отключенной диагностики не истекло
			if ( !pTmr->CheckCounter(PCtoTmrID(pc+1)) )
				diagCode = NORMAL_OFF;
			else
			{
				// Если пробой СК и разрешено отключение реле и
				// прошло время игнорирования диагностики пробоя
				if (Pmeas >= P1_half && Uk && 
					wdgOffBreakdown && 
					pTmr->CheckCounter(PCtoBreakdownTmrID(pc+1)))
				{
					// Отключение канала с выставлением причины
					CU::SetPCstate (pc + 1, CU::PC_SET_OFF, CU::REASON_BREAKDOWN);
					// Выключение силового реле
					pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_STOP);
					IPM::SetPowerInputState(IPM::DIAGNOSTIC_UNIT, false);
					// Перебор всех СК
					for (u8 pcN = 1; pcN <= PCU_PC_NUM; pcN++)
					{
						if ( pcN != (pc + 1) )
							// Выключение СК
							CU::SetPCstate(pcN, CU::PC_SET_OFF, CU::REASON_UNCONTROL);
					}
				}
			}
		}
		
		// проверка измеренного на СК напряжения на вхождение в диапазон
		if (Umeas < Umin || Umeas > Umax)
			diagCode = VOLTAGE_OUT_OF_RANGE;
		
		// Если СК заблокирован после КЗ или перегрузки
		if (offReason == CU::REASON_OWERLOAD || 
			offReason == CU::REASON_WIN_SUM_TRASHOLD ||
			offReason == CU::REASON_WIN_SUM_TRASHOLD_NB)
			diagCode = SHORT_CIRCUIT;
		// Если СК заблокирован после пробоя
		if ( offReason == CU::REASON_BREAKDOWN )
			diagCode = BREAKDOWN;
		// Если СК заблокирован после выключения силового реле
		if ( offReason == CU::REASON_UNCONTROL )
			diagCode = BLOCKED_BY_POWER_RELAY;
		
		// Запись кода диагностики текущего СК
		pMBregs->SetRegisterValue(MB_PC1_DIAG_CODE + shift1, diagCode);
	}
}

TimeCounter::CountersID PCtoTmrID (const uint8_t pcNum)
{
	switch (pcNum)
	{
		case 1:	return pTmr->T4_PC1;
		case 2:	return pTmr->T4_PC2;
		case 3:	return pTmr->T4_PC3;
		case 4:	return pTmr->T4_PC4;
		case 5:	return pTmr->T4_PC5;
		case 6:	return pTmr->T4_PC6;
		case 7:	return pTmr->T4_PC7;
		case 8:	return pTmr->T4_PC8;
		default:	return pTmr->CountersNumb;
	}
}

TimeCounter::CountersID PCtoBreakdownTmrID (const uint8_t pcNum)
{
	switch (pcNum)
	{
		case 1:	return pTmr->T5_PC1;
		case 2:	return pTmr->T5_PC2;
		case 3:	return pTmr->T5_PC3;
		case 4:	return pTmr->T5_PC4;
		case 5:	return pTmr->T5_PC5;
		case 6:	return pTmr->T5_PC6;
		case 7:	return pTmr->T5_PC7;
		case 8:	return pTmr->T5_PC8;
		default:	return pTmr->CountersNumb;
	}
}

} // DU