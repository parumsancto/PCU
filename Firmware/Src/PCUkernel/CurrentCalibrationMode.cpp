#include "CurrentMeasuringUnit.h"

#include "CommutationUnit.h"
#include "SimpleMovingAverage.hpp"
//#include "MovingHarmonicMean.hpp"
#include "MBtask.hpp"

#include <math.h>

namespace CMU {	// Current Measuring Unit

// Коэффициенты преобразования измерителей тока
float			Ki[PCU_PC_NUM] = {0}, Ki_pc[PCU_PC_NUM][4];
// Эталонные сопротивления
float			Rpc[4] = {1811.0, 589.0, 214.0, 1};
// Измерительные сопротивления (Rs) измерителей тока 
float			Rs[PCU_PC_NUM] = {0};
uint8_t			FastClbrConstErrVal = 0;
enum	CalibrationTypes {
	EMPTY_TYPE,
	FAST,		// Быстрая (все СК одним сопротивлением отдновременнно)
	CORRECT		// Правильная (каждый СК индивидуально)
	
} ClbrType = EMPTY_TYPE;
//
uint16_t	IrefreshT;
uint16_t	UkrefreshT = 500;

//extern uint8_t				ConstErr[PCU_PC_NUM];
extern uint16_t			ADClev0[PCU_PC_NUM];
extern SimpleMovingAverage	Us[PCU_PC_NUM];
//extern MovingHarmonicMean	Us[PCU_PC_NUM];

// переменные для таймера задержки
uint32_t	Tic;
bool		fTic;
//
bool DelayTimer (const uint16_t delay_ms);
void ResetDelayTimer();


void ClbrInit ()
{
	uint16_t	temp16;
	
	// Чтение номиналов эталонных сопротивлений
	pMBregs->GetRegisterValue(MB_RPC1, &temp16);
	Rpc[0] = (float)temp16 * 0.1;
	pMBregs->GetRegisterValue(MB_RPC2, &temp16);
	Rpc[1] = (float)temp16 * 0.1;
	pMBregs->GetRegisterValue(MB_RPC3, &temp16);
	Rpc[2] = (float)temp16 * 0.1;
	pMBregs->GetRegisterValue(MB_RPC4, &temp16);
	Rpc[3] = (float)temp16 * 0.1;
	
	// Перебор всех СК
	for (uint16_t i = 0; i < PCU_PC_NUM; i++)
	{
		// Чтение коэффициентов преобразования измерителей тока
		pMBregs->GetRegisterValue(MB_KI_CH1 + i, &temp16);
		Ki[i] = (float)temp16 * 0.000001;
		// Чтение измерительных сопротивлений (Rs) измерителей тока
		pMBregs->GetRegisterValue(MB_RS_CH1 + i, &temp16);
		Rs[i] = (float)temp16 * 0.01;
	}
}

uint8_t	ClbrState = 0;
// Флаг-команда ожидания для процудуры калибровки
bool		IsClbrProcWait = false;
uint16_t	ClbrADC;
void InitClbrProc ()
{
	ClbrState = 0;
	IsClbrProcWait = false;
}

// chNum: номер СК
// rPC: сопротивление, подключенное к СК, Ом
// pKi: указатель на рассчиьаный коэффициент
// constErr: линейная погрешность
// pAdc:
bool ClbrCh ( const uint8_t chNum, 
		    const float rPC, 
		    float * const pKi, 
		    const uint8_t constErr = 0, 
		    uint16_t * const pAdc = NULL )
{
	uint16_t	pcState = CU::PC_STATE_ON,
			Upc_rms,
			pcIndex = chNum - 1;
	//		uiVsense_avg;
	//float	fVsense_avg;
	
	//
	if (rPC == 0 || (chNum == 0 || chNum > PCU_PC_NUM))
		return false;
	
	// Если активен флаг ожидания
	if (IsClbrProcWait)
	{
		pMBregs->GetRegisterValue(MB_PC1_STATE + chNum - 1, &pcState);
		// Если СК выключен
		if (pcState == CU::PC_STATE_OFF)
		{
			ClbrState++;
			IsClbrProcWait = false;
		}
		else
			return false;
	}
	
	switch (ClbrState)
	{
	// Включение СК, начало измерений
	case 0:
		ResetDelayTimer();
		CU::SetPCstate (chNum, CU::PC_SET_ON);
		ClbrState++;
		break;
	
	// Чтение измерений, расчет коэффициента, выключение СК
	case 1:
		if (DelayTimer(IrefreshT))
		{				
			// Чтение напряжения на входе БСК
			pMBregs->GetRegisterValue(MB_V_POWER_IN, &Upc_rms);
			// Чтеине эффективного значения АЦП
			pMBregs->GetRegisterValue(MB_ADC_CH1 + pcIndex, &ClbrADC);
			
			/*
			// Нормированние эффективного напряжения
			//
			// Если измеренное напряжение в канале больше или равно уровню нуля
			if (ClbrADC >= ADClev0[pcIndex])
				ClbrADC = ClbrADC - ADClev0[pcIndex];
			// Если измеренное напрядение в канале меньше уровня нуля
			else if (ClbrADC < ADClev0[pcIndex])
				ClbrADC = ADClev0[pcIndex] - ClbrADC;
			*/
			
			// Расчет эффективного значения минус сдвиг нуля
			if ( ClbrADC > constErr )
				ClbrADC = ClbrADC - constErr;
			else
				ClbrADC = 0;
			
			// Расчет коэффициента
			*pKi = ((float)Upc_rms * 0.01 * Rs[pcIndex]) / 
				(rPC * (float)ClbrADC * 1000.0);
			
			// Выключение СК
			CU::SetPCstate (chNum, CU::PC_SET_OFF);
			IsClbrProcWait = true;
		}		
		break;
	
	// Сброс калибровки, подготовка к новой калибровке
	case 2:
		InitClbrProc();
		ResetDelayTimer();
		if (pAdc != NULL)
			*pAdc = ClbrADC;
		return true;
	}
	return false;
}


#define FAST_TYPE_INCREMENT_STEP	\
	if (ClbrType == FAST)\
	{\
		uint16_t	temp16;\
		pMBregs->GetRegisterValue(MB_CURRENT_MEAS_OPMODE, &temp16);\
		pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, ++temp16);\
	}

void CurrentCalibrationModeTask()
{
	uint16_t	mode;
	
	// Чтение номиналов эталонных сопротивлений
	pMBregs->GetRegisterValue(MB_RPC1, &mode);
	Rpc[0] = (float)mode * 0.1;
	pMBregs->GetRegisterValue(MB_RPC2, &mode);
	Rpc[1] = (float)mode * 0.1;
	pMBregs->GetRegisterValue(MB_RPC3, &mode);
	Rpc[2] = (float)mode * 0.1;
	pMBregs->GetRegisterValue(MB_RPC4, &mode);
	Rpc[3] = (float)mode * 0.1;
	
	// Чтение режима работы подсистемы измерения тока
	pMBregs->GetRegisterValue(MB_CURRENT_MEAS_OPMODE, &mode);
	switch (mode)
	{
	case 0:	// рабоий режим
		break;
	case 1:	// режим калибровки
		InitClbrProc();
		ResetDelayTimer();	// Сброс таймера задержки
		ClbrType = EMPTY_TYPE;
		IrefreshT = Us[0].Size() * 1000 / CMU_ADC_RFEQ + 3000;
		FastClbrConstErrVal = 0;
		pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 4);
		break;
	case 2:	// команда сохранения параметров
		// Сохранение в энергонезависимую память
		if (pMBregs->SaveToFlash())
			// Перевод подсистемы измерения напряжения в рабочий режим
			pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 0);
		else
			// Запись кода ошибки
			pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 3);
		break;
	case 3:	// ошибка при сохранении параметров
		break;
	case 4:	// калибровка нуля
		// Выключение каналов
		CU::SetAllPCstate(CU::PC_SET_OFF);
		if (DelayTimer(IrefreshT))
		{
			uint16_t	temp16;
			ResetDelayTimer();
			
			// Сохранение нулевого уровня тока в каналах
			for (uint8_t pc = 0; pc < PCU_PC_NUM; pc++)
			{
				//pMBregs->GetRegisterValue(MB_ADC_CH1 + pc, &temp16);
				//temp16 = lround( sqrt( Us[pc].fGetAvg() ) );
				temp16 = lround( Us[pc].fGetAvg() );
				Us[pc].Clean ();
				
				
				// Если дрейф нуля в диапазоне
				if ( temp16 >= ADC_LEV_0_TRASHOLD_MIN && 
				     temp16 <= ADC_LEV_0_TRASHOLD_MAX )
				{
					pMBregs->SetRegisterValue(MB_ADC_LEV0_CH1 + pc, temp16);
				}
				// Если дрейф нуля меньше минимума
				else if ( temp16 < ADC_LEV_0_TRASHOLD_MIN )
				{
					pMBregs->SetRegisterValue(MB_ADC_LEV0_CH1 + pc, 
										 (uint16_t)ADC_LEV_0_TRASHOLD_MIN);
					pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 102);
				}
				// Если дрейф нуля больше максимума
				else if ( temp16 > ADC_LEV_0_TRASHOLD_MAX )
				{
					pMBregs->SetRegisterValue(MB_ADC_LEV0_CH1 + pc, 
										 (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
					pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 102);
				}
				
				pMBregs->GetRegisterValue(MB_ADC_LEV0_CH1 + pc, &temp16);
				ADClev0[pc] = temp16;
			}
			pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 5);
		}
		break;
	case 5:	// ожидание подключения первого эталонного сопротивления
		break;
	case 6:	// подтверждение подключения первого эталонного сопротивления,
			// определение типа калибровки
		// Включение первого СК
		CU::SetPCstate (1, CU::PC_SET_ON);
		// Если прошло время реакции на включение СК
		if (DelayTimer(UkrefreshT))
		{
			uint16_t	uk;
			
			// Чтение флагов Uk
			pMBregs->GetRegisterValue(MB_UK_VOTLTAGE, &uk);
			
			// Выключение первого СК	
			CU::SetPCstate (1, CU::PC_SET_OFF);
			
			// Если все флаги активны
			if (uk == 0xFF)
				ClbrType = FAST;
			// Если активен флаг первого СК
			else if (uk == 0x01)
				ClbrType = CORRECT;
			else
			{
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 100);
				break;
			}
			// Переход на следующий шаг
			pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 7);
		}
		break;
	case 7:
		// Если калибровка в быстром режиме
		if(Rpc[0] == 0 && ClbrType == FAST)
		{
			const uint8_t	pcNum = 1;			// номер СК
			const uint8_t	pcIndex = pcNum - 1;	// индекс СК
			uint16_t	adcVal;
			// Проведение процедуры калибровки с целью замерять токи утечки
			// через светодиодную индикацию
			if(ClbrCh(pcNum, 1, &Ki_pc[pcIndex][0], 0, &adcVal))
			{
				// Расчет среднего тока утечки в единицах АЦП
				//FastClbrConstErrVal = (float)adcVal / (float)PCU_PC_NUM;
				FastClbrConstErrVal = adcVal;
				//FastClbrConstErrVal = FastClbrConstErrVal * (PCU_PC_NUM - 1);
				// Переход на следующий шаг
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 24);
			}
		}
		// Если калибровка в точном режиме
		else if(Rpc[0] > 0 && ClbrType == CORRECT)
			pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 9);
		else
			pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 101);
		break;
	case 8:
		break;
	case 9:	
		{
			const uint8_t	pcNum = 1;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 10);
			break;
		}
	case 10:
		break;
	case 11:
		{
			const uint8_t	pcNum = 2;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 12);
			break;
		}
	case 12:
		break;
	case 13:	
		{
			const uint8_t	pcNum = 3;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 14);
			break;
		}
	case 14:
		break;
	case 15:
		{
			const uint8_t	pcNum = 4;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 16);
			break;
		}
	case 16:
		break;
	case 17:
		{
			const uint8_t	pcNum = 5;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 18);
			break;
		}
	case 18:
		break;
	case 19:
		{
			const uint8_t	pcNum = 6;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 20);
			break;
		}
	case 20:
		break;
	case 21:
		{
			const uint8_t	pcNum = 7;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 22);
			break;
		}
	case 22:
		break;
	case 23:
		{
			const uint8_t	pcNum = 8;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 0;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))	
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 24);
			break;
		}
	case 24:
		break;
	case 25:	
		{
			const uint8_t	pcNum = 1;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 26);
			break;
		}
	case 26:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 27:
		{
			const uint8_t	pcNum = 2;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 28);
			break;
		}
	case 28:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 29:	
		{
			const uint8_t	pcNum = 3;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 30);
			break;
		}
	case 30:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 31:
		{
			const uint8_t	pcNum = 4;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 32);
			break;
		}
	case 32:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 33:
		{
			const uint8_t	pcNum = 5;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 34);
			break;
		}
	case 34:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 35:
		{
			const uint8_t	pcNum = 6;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 36);
			break;
		}
	case 36:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 37:
		{
			const uint8_t	pcNum = 7;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 38);
			break;
		}
	case 38:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 39:
		{
			const uint8_t	pcNum = 8;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 1;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))	
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 40);
			break;
		}
	case 40:
		break;
	case 41:	
		{
			const uint8_t	pcNum = 1;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 42);
			break;
		}
	case 42:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 43:
		{
			const uint8_t	pcNum = 2;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 44);
			break;
		}
	case 44:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 45:	
		{
			const uint8_t	pcNum = 3;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 46);
			break;
		}
	case 46:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 47:
		{
			const uint8_t	pcNum = 4;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 48);
			break;
		}
	case 48:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 49:
		{
			const uint8_t	pcNum = 5;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 50);
			break;
		}
	case 50:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 51:
		{
			const uint8_t	pcNum = 6;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 52);
			break;
		}
	case 52:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 53:
		{
			const uint8_t	pcNum = 7;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 54);
			break;
		}
	case 54:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 55:
		{
			const uint8_t	pcNum = 8;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 2;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))	
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 56);
			break;
		}
	case 56:
		break;
	case 57:	
		{
			const uint8_t	pcNum = 1;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 58);
			break;
		}
	case 58:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 59:
		{
			const uint8_t	pcNum = 2;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 60);
			break;
		}
	case 60:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 61:	
		{
			const uint8_t	pcNum = 3;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 62);
			break;
		}
	case 62:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 63:
		{
			const uint8_t	pcNum = 4;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 64);
			break;
		}
	case 64:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 65:
		{
			const uint8_t	pcNum = 5;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 66);
			break;
		}
	case 66:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 67:
		{
			const uint8_t	pcNum = 6;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE,68);
			break;
		}
	case 68:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 69:
		{
			const uint8_t	pcNum = 7;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))		
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 70);
			break;
		}
	case 70:
		FAST_TYPE_INCREMENT_STEP
		break;
	case 71:
		{
			const uint8_t	pcNum = 8;
			const uint8_t	pcIndex = pcNum - 1;
			const uint8_t	rNum = 3;
			if (ClbrCh(pcNum, Rpc[rNum], &Ki_pc[pcIndex][rNum], FastClbrConstErrVal))	
				pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 72);
			break;
		}
	case 72:
		// Перебор всех СК
		for (uint16_t i = 0; i < PCU_PC_NUM; i++)
		{
			if (ClbrType == FAST)
				Ki[i] = (Ki_pc[i][1] + Ki_pc[i][2] + Ki_pc[i][3]) / 3;
			else if (ClbrType == CORRECT)
				Ki[i] = (Ki_pc[i][0] + Ki_pc[i][1] + Ki_pc[i][2] + Ki_pc[i][3]) / 3;
			
			pMBregs->SetRegisterValue(MB_KI_CH1 + i, lround(Ki[i] * 1000000.0));
		}
		pMBregs->SetRegisterValue(MB_CURRENT_MEAS_OPMODE, 73);
		break;
	case 73:
		break;
		
	case 100: // ОШИБКА - несоответствие сигналов Uk
		break;
	case 101: // ОШИБКА - невозможно определить тип процедуры калибровки
		break;
	case 102: // ОШИБКА - уровень нуля измерителей тока вне диапазона
		break;
	}
}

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

void ResetDelayTimer()
{
	fTic = false;
}

} // CMU