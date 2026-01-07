#include "CurrentMeasuringUnit.h"

#include "CommutationUnit.h"
#include "MBtask.hpp"
#include "SimpleMovingAverage.hpp"
#include "MovingHarmonicMean.hpp"
#include "InputPowerManager.h"

#include <math.h>

namespace CMU {	// Current Measuring Unit

// Счетчик полупериодов
uint16_t			HalfPeriodCounter;
// Количество полупериодов для усреднения
uint16_t			IntegrationHalfPeriodsNum;
// Количество периодов интегрирования
uint8_t				AvgPeriods;
// Уровни виртуального нуля АЦП
uint16_t			ADClev0[PCU_PC_NUM];
// Константная погрешность каналов СК
//uint8_t			ConstErr[PCU_PC_NUM];
// БИХ фильтр
uint8_t		IirK = 20;
float		IirA = (IirK - 1.0)/IirK,
			IirB = 1.0 / IirK;
uint32_t	IirPrevY[PCU_PC_NUM];
// Скользящая средняя для интегрирования нормированного напряжения 
// с измерителя тока
SimpleMovingAverage	Us[PCU_PC_NUM];
//MovingHarmonicMean		Us[PCU_PC_NUM];
// Коэффициенты преобразования измерителей тока
extern float		Ki[PCU_PC_NUM];
// Эталонные сопротивления
extern float		Rpc[4];
// Измерительные сопротивления (Rs) измерителей тока 
extern float		Rs[PCU_PC_NUM];

// Переменные сторожевого таймера
// Время срабатывания таймера
uint32_t			WatchDogTic;
// Флаг таймера
bool				WatchDogFlag;
// Функция "сторожевой таймер" для фиксации факта отсутствия нормальных импульсов 
// от измерителя полупериодов и АЦП
void WatchDog ();

// Переменные и константы оконного сумматора
// Размер оконного сумматора
uint8_t	WinSummSize = 4;
SimpleMovingAverage		WinSum[PCU_PC_NUM];
static const uint16_t	WinSumTrashold = (ADC_MAX_VAL / 2) - 100;
// Счетчики полупериодов без отключения по показаниям оконного сумматора
uint8_t				WinSumDeadCycles[PCU_PC_NUM];
// Счетчики полупериодов без измерения для измерителя тока
uint8_t				CurMeasDeadCycles[PCU_PC_NUM];

// Флаг обновления параметров (показаний АЦП, тока)
bool		fUpdate;

// Расчет интегрированных показаний АЦП и эффективного тока
inline void CalcCurrent ();
//
void ClbrInit ();

void Init ()
{
	uint16_t	temp16;
	
	// задание начального значения счетчику полупериодов
	HalfPeriodCounter = 0;
	
	// Запись ёмкости оконных сумматоров
	//pMBregs->SetRegisterValue(MB_WIN_SUM_SIZE, WinSummSize);
	// Запись предельного значения оконных сумматоров
	pMBregs->SetRegisterValue(MB_WIN_SUM_TRASHOLD, WinSumTrashold);
	
    // Чтение ёмкости оконных сумматоров
	pMBregs->GetRegisterValue(MB_WIN_SUM_SIZE, &temp16);
    WinSummSize = temp16;
	// Чтение кличества периодов интегрирования
	pMBregs->GetRegisterValue(MB_INTEGR_PERIODS, &temp16);
	AvgPeriods = temp16;
	// Расчет и сохранение количества полупериодов интегрирования
	IntegrationHalfPeriodsNum = AvgPeriods * 2;
	
	// Перебор всех СК
	for (uint16_t i = 0; i < PCU_PC_NUM; i++)
	{
		// Чтение уровня нуля измерителей тока
		pMBregs->GetRegisterValue(MB_ADC_LEV0_CH1 + i, &temp16);
		//
		//ConstErr[i] = temp16;
		ADClev0[i] = temp16;
		//ConstErr[i] = 0;
		// Расчет уровня нуля как половины диапазона АЦП
		//ADClev0[i] = ADC_MAX_VAL / 2;
		// Расчет уровня нуля по уровню 1 В
		//ADClev0[i] = (uint16_t)round(((float)ADC_MAX_VAL * 1000.0) / ADC_V_REF);
		
		// Инициализация скользящих средних показаний измеретелей тока
		Us[i].Init(16, VOLT_MEAS_INTEGR_SIZE(AvgPeriods), false);
		//Us[i].Init(VOLT_MEAS_INTEGR_SIZE(AvgPeriods), false);
		//Us[i].Init(25, VOLT_MEAS_INTEGR_SIZE(AvgPeriods), false);
		// Инициализация скользящих средних оконных сумматоров
		WinSum[i].Init(12, WinSummSize, false);
		//
		WinSumDeadCycles[i] = 0;
		//
		CurMeasDeadCycles[i] = 0;
		//
		IirPrevY[i] = 0;
	}
	
	ClbrInit();
	
	fUpdate = false;
	
	WatchDogTic = HAL_GetTick();
	WatchDogFlag = false;
}

void Task()
{
	// Вызов сторожевого таймера
	WatchDog ();
	
	// Перебор всех СК
	for (uint16_t curPC = 0; curPC < PCU_PC_NUM; curPC++)
	{
		// Запись значения оконного сумматора текущего СК
		pMBregs->SetRegisterValue(MB_WIN_SUM_CH1 + curPC, WinSum[curPC].GetAvg());
	}
}

void FreqIRQhandler()
{
	// Сброс сторожевого флага
	WatchDogFlag = false;
	// Инкремент счетчика полупериодов
	HalfPeriodCounter++;
	// Если прошло преднастроенное число полупериодов
	if (HalfPeriodCounter >= IntegrationHalfPeriodsNum)
	{
		// Обнуление счетчика полупериодов
		HalfPeriodCounter = 0;
		// Расчет тока
		CalcCurrent();
		// Выставление флага обновления
		fUpdate = true;
	}
	
	// Декремент счетчиков
	//
	// Перебор каналов оконного сумматора
	for (uint8_t pcNum = 0; pcNum < PCU_PC_NUM; pcNum++)
		if (WinSumDeadCycles[pcNum] > 0)
			WinSumDeadCycles[pcNum]--;
	// Перебор каналов измерения тока
	for (uint8_t pcNum = 0; pcNum < PCU_PC_NUM; pcNum++)
		if (CurMeasDeadCycles[pcNum] > 0)
			CurMeasDeadCycles[pcNum]--;
}

void VmeasuringIRQhandler (const uint16_t * const pVmeasure)
{
	uint32_t	adcNorm;
	uint16_t	tmp16;
	bool	wdgOffWinSum;
	
	pMBregs->GetRegisterValue(MB_WDG_OFF_WIN_SUM, &tmp16);
	wdgOffWinSum = tmp16 == 0 ? false : true;
	
	// Перебор каналов измерения тока,
	// нормализация сигнала относительно уровня нуля и сохранение в массив усреднения
	for (uint16_t i = 0; i < PCU_PC_NUM; i++)
	{
		uint16_t		mode;
		// Чтение режима работы подсистемы измерения тока
		pMBregs->GetRegisterValue(MB_CURRENT_MEAS_OPMODE, &mode);
		// Если режим - калибровка нуля
		if ( mode == 4 )
		{
			// Запись ненормированного напряжения в массив усреднения
			//Us[i].Push((uint32_t) (pVmeasure[i] * pVmeasure[i])); // квадратическое усреднение
			Us[i].Push((uint16_t) pVmeasure[i]);
			//Us[i].Push((uint32_t) (pVmeasure[i]));	// гармоническое усреднение
			continue;
		}
		
		//uint32_t	adcStub;
		//adcStub = lround(IirA * IirPrevY[i] + IirB * pVmeasure[i]);
		//IirPrevY[i] = adcStub;
		
		// Нормированние измеренного напряжения
		//
		// Если измеренное напряжение в канале больше или равно уровню нуля
		if (pVmeasure[i] >= ADClev0[i])
			adcNorm = pVmeasure[i] - ADClev0[i];
		// Если измеренное напрядение в канале меньше уровня нуля
		else if (pVmeasure[i] < ADClev0[i])
			adcNorm = ADClev0[i] - pVmeasure[i];
		
		//
		if ( adcNorm > 5 )
			adcNorm = adcNorm;
		else
			adcNorm = 0;
		
		// Если нет блокировки измерения тока после переключения СК
		if (CurMeasDeadCycles[i] == 0)
		{
			// Запись квадрата нормированного напряжения в массив усреднения
			//Us[i].Push((uint32_t)(adcNorm * adcNorm));
			Us[i].Push((uint16_t)adcNorm);
		}
		
		
		// Запись нормированнного значения напряжения в оконный сумматор
		WinSum[i].Push((uint16_t)adcNorm);
		// Если усредненное напряжение оконного сумматора больше предела
		// и прошли мертвые циклы
		// и разрешена реакция
		if ( WinSum[i].GetAvg() > WinSumTrashold && WinSumDeadCycles[i] == 0 &&
			 wdgOffWinSum)
		{
			// Если СК уже выключен
			if ( !CU::GetPCstate(i+1) )
			{
				// Выключение силового реле
				pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_STOP);
				IPM::SetPowerInputState(IPM::CURRENT_MEAS_UNIT, false);
				// Перебор всех СК
				for (u8 pcN = 1; pcN <= PCU_PC_NUM; pcN++)
				{
					if ( pcN == (i + 1) )
						// Отключение канала с выставлением причины
						CU::SetPCstate (pcN, CU::PC_SET_OFF, CU::REASON_WIN_SUM_TRASHOLD_NB);
					else
						// Выключение СК
						CU::SetPCstate (pcN, CU::PC_SET_OFF, CU::REASON_UNCONTROL);
				}
			}
			else
			{
				// Отключение канала с выставлением причины
				CU::SetPCstate (i+1, CU::PC_SET_OFF, CU::REASON_WIN_SUM_TRASHOLD);
				//
				SetDeadHalfCycleWinSum (i+1);
			}
		}
	}
}

void SetDeadHalfCycleWinSum(const uint8_t pcNum)
{
	WinSumDeadCycles[pcNum - 1] = WinSummSize;
	// Очистка оконного сумматора
	WinSum[pcNum - 1].Clean();
}

void SetDeadCycleCurMeas(const uint8_t pcNum)
{
	CurMeasDeadCycles[pcNum - 1] = 2 * STAB_PERIODS;
}

void WatchDog ()
{
	// Если сторожевой флаг сброшен
	if (!WatchDogFlag)
	{
		// Сохранение ожидаемого значения счетчика
		WatchDogTic = HAL_GetTick() + 40;
		//
		WatchDogFlag = true;
	}
	
	// Если сторожевой флаг установлен и прошло лимитное время
	if (WatchDogFlag && HAL_GetTick() >= WatchDogTic)
	{	// Срабатывание сторожевой функции
		// Обнуление счетчика полупериодов
		HalfPeriodCounter = 0;
		// Расчет тока
		CalcCurrent ();
		//
		WatchDogFlag = false;
	}
}

inline void CalcCurrent ()
{
	// Перебор каналов измерения тока
	for (uint8_t pcInd = 0; pcInd < PCU_PC_NUM; pcInd++)
	{	
		double	dTemp;
		
		// Расчет эффективного напряжения измерителя тока (в единицах АЦП) для текущего СК
		//dTemp = sqrt(Us[pcInd].fGetAvg());
		dTemp = Us[pcInd].fGetAvg();
		// Очистка массива интегрирования
		//Us[pcInd].Clean(); // занимает слишком много времени - сбивает расчет частоты фазы
		
		// Сохранение эффективного напряжения в регистры ModBus
		pMBregs->SetRegisterValue(MB_ADC_CH1 + pcInd, lround(dTemp));
		
		/*
		// Нормированние эффективного напряжения
		//
		// Если измеренное напряжение в канале больше или равно уровню нуля
		if (dTemp >= ADClev0[pcInd])
			dTemp = dTemp - ADClev0[pcInd];
		// Если измеренное напрядение в канале меньше уровня нуля
		else if (dTemp < ADClev0[pcInd])
			dTemp = ADClev0[pcInd] - dTemp;
		*/
		/*
		// Вычитание постоянной погрешности эффективного напряжения
		if (dTemp >= ConstErr[pcInd])
			dTemp -= ConstErr[pcInd];
		else
			dTemp = 0;
		*/
		
		// Расчет эффективного тока для текущего СК
		dTemp = (1000000.0 * Ki[pcInd] * dTemp) / (double)Rs[pcInd];	// пересчет в ток, А
		// Сохранение эффективного тока в регистры ModBus
		pMBregs->SetRegisterValue(MB_CURRENT_CH1 + pcInd, lround(dTemp));
	}
}

} // CMU