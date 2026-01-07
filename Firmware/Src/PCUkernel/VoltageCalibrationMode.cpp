
#include "VoltageMeasuringUnit.h"
#include "MBtask.hpp"
#include "SimpleMovingAverage.hpp"
#include <math.h>

namespace VMU {	// Voltage Measuring Unit
// Скользящие средние экстремумов для расчета напряжения силовой фазы
extern SimpleMovingAverage	SMA_Vmin, SMA_Vmax;
// Количество калибровочных точек
static const uint8_t	VC_MODE_POINT_NB = 4;
	
// массив коэффициентов калибровки для калибровочных точек
float			KvClbr[VC_MODE_POINT_NB];

void VCM_Init ()
{
}

void VoltageCalibrationModeTask()
{
	uint16_t		opMode;			// режим работы модуля измерения напряжения
	const uint8_t	calPointShift = 3;	// сдвиг регистров ModBus для перехода на следующую калибровочную точку
	
	// чтение режима работы измерителя напряжения
	pMBregs->GetRegisterValue(MB_POWER_IN_OPMODE, &opMode);
	// ветвление по режиму работы измерителя напряжения
	switch (opMode)
	{
	case 0:	// рабочий режим
		pMBregs->SetRegisterValue(MB_CALIBR_1_V, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_1_MODE, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_1_DEVIATION, 0);
		KvClbr[0] = 0;
		pMBregs->SetRegisterValue(MB_CALIBR_2_V, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_2_MODE, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_2_DEVIATION, 0);
		KvClbr[1] = 0;
		pMBregs->SetRegisterValue(MB_CALIBR_3_V, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_3_MODE, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_3_DEVIATION, 0);
		KvClbr[2] = 0;
		pMBregs->SetRegisterValue(MB_CALIBR_4_V, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_4_MODE, 0);
		pMBregs->SetRegisterValue(MB_CALIBR_4_DEVIATION, 0);
		KvClbr[3] = 0;
		break;
	case 1:	// режим калибровки
		{
		uint16_t	calPointMode,	// режим калибровочной точки
				calPointV;	// Введенное напряжение в калибровочной точке
		uint8_t	div = 0;
		float 	V,             // Введенное пользователем напряжение
				vSense;		// Измеренное напряжение
			
		Kv = 0;	// Обнуление среднего коэффициента
		// перебор контекстов всех калибровочных точек
		for (uint8_t p = 0; p < VC_MODE_POINT_NB; p++)
		{
			pMBregs->GetRegisterValue(MB_CALIBR_1_MODE + p*calPointShift, &calPointMode);
			if (calPointMode == 1)
			{
				// Накопление суммы всех удерживаемых коэффициентов 
				Kv += KvClbr[p];
				div++;
			}
		}
		// расчет среднего коэффициента
		Kv = Kv / (float)div;
		// Сохранение среднего коэффициента
		pMBregs->SetRegisterValue(MB_POWER_IN_K, lround(Kv * 100.0));
		
		// перебор контекстов всех калибровочных точек
		for (uint8_t p = 0; p < VC_MODE_POINT_NB; p++)
		{
			pMBregs->GetRegisterValue(MB_CALIBR_1_MODE + p*calPointShift, &calPointMode);
			//
			pMBregs->GetRegisterValue(MB_CALIBR_1_V + p*calPointShift, &calPointV);
			V = calPointV * 10.0;	// пересчет в милливольты
			// Если калибровочная точка в режиме ожидания ввода
			if (calPointMode == 0 && calPointV > 0)
			{
			}
			// Если калибровочная точка в режиме удержания введенного значения
			else if (calPointMode == 1)
			{			
				// Расчет квадрата отклонения коэффициента в текущей точки от среднего коэффициента
				// и сохраение его (квадрата отклонения) в регистр текущей точки
				//pMBregs->SetRegisterValue(MB_CALIBR_1_DEVIATION + p*calPointShift, lround(pow(fabs(KvClbr[p] - Kv), 2) * 1000.0));
				// Расчет отклонения коэффициента в текущей точке от среднего коэффициента
				// и сохраение его (отклонения) в регистр текущей точки
				pMBregs->SetRegisterValue(MB_CALIBR_1_DEVIATION + p*calPointShift, lround(fabs(KvClbr[p] - Kv) * 1000.0));
			}
			// Поступила команда на сохранение значения калибровочной точки
			else if (calPointMode == 2)
			{
				// расчет калибровочного коэффициента
				//
				// Расчет амплитудного напяжения в милливольтах по последним измерениям (без усреднения)
				vSense = (SMA_Vmax.Back() - SMA_Vmin.Back()) / 2.0 / (ADC_MAX_VAL / ADC_V_REF);
				// Расчет калибровочного коэфициента
				KvClbr[p] =(V * sqrt(2.0)) / (float)vSense;
				// Переход в режим удержания введеннго значения точки калибровки
				pMBregs->SetRegisterValue(MB_CALIBR_1_MODE + p*calPointShift, 1);
			}
			// Поступила команда на очистку калибровойчной точки
			else if (calPointMode == 3)
			{
				pMBregs->SetRegisterValue(MB_CALIBR_1_DEVIATION + p*calPointShift, 0);
				pMBregs->SetRegisterValue(MB_CALIBR_1_V + p*calPointShift, 0);
				pMBregs->SetRegisterValue(MB_CALIBR_1_MODE + p*calPointShift, 0);
				KvClbr[p] = 0;
			}			
		}
		break;
		}
	case 2:	// команда сохранения коэффициента измерителя напряжения
		// Сохранение коэффициента
		pMBregs->SetRegisterValue(MB_POWER_IN_K, lround(Kv * 100.0));
		// Сохранение в энергонезависимую память
		if (pMBregs->SaveToFlash())
			// Перевод подсистемы измерения напряжения в рабочий режим
			pMBregs->SetRegisterValue(MB_POWER_IN_OPMODE, 0);
		else
			// Запись кода ошибки
			pMBregs->SetRegisterValue(MB_POWER_IN_OPMODE, 3);
		break;
	}
}

} // VMU