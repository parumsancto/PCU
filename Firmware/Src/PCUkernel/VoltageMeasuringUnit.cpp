#include "VoltageMeasuringUnit.h"

#include <math.h>

#include "SimpleMovingAverage.hpp"
#include "CommutationUnit.h"
#include "InputPowerManager.h"
#include "MBtask.hpp"

namespace VMU {	// Voltage Measuring Unit

// Переменные частотомера силовой фазы
// Период таймера по которому вызывается TimerIRQhandler(), мкс
uint16_t				TickTmrPeriod;
uint8_t					FreqCounter;   // Счетчик полупериодов
uint8_t					Freq; 
uint32_t				TimeCounter;	// Счетчик времени
SimpleMovingAverage		SMA_Freq;      // Скользящая средняя частоты силовой фазы
//
// Счетчик количества измерений АЦП за полупериод
uint8_t			ADCirqCounter;
// Порядковый номер измерения АЦП, которое соответствует пику полуволны
uint8_t			ADCirqChecPoint;

// Измерение наличия напряжения на выходе СК
//
// Счетчики инкрементируются если зафиксировано напряжение на выходе
// Каждые полпериода состояние счетчиков сравнивается с количеством измерений
uint16_t		UkCounters[PCU_PC_NUM];
//
// Переменные измерителя напряжения силовой фазы
uint16_t			V0;					// Напряжение нулевой точки в единицах АЦП
float				Kv;					// Коэфициент преобразования напряжения
uint16_t			Vmin, Vmax, 		// Экстремумы для расчета напряжения силовой фазы
					V0min, V0max;		// Пределы, используемые при расчете силовой фазы
SimpleMovingAverage	SMA_Vmin, SMA_Vmax;	// Скользящие средние экстремумов для расчета напряжения силовой фазы
SimpleMovingAverage	SMA_Vmeasure;		// Скользящие средние текущего напряжения с АЦП.
										// Используется для быстрой оценки напряжения сети.
uint16_t			PointsPerHalfWawe;	// Количество точек измерения напряжения в полуволне
uint16_t			Uin_min_trash,		// Нижний рабочий порог входной фазы
					Uin_max_trash;		// Верхний рабочий порог входной фазы
const uint8_t		Hysteresis = 20;	// Гистерезис

// Флаг обновления параметров (амплитудного и эффективного напряжения)
bool	fUpdate;

// Ошибки измерения напряжения
enum	VmeasERR
{
	NO_ERR,		// Нет ошибок
	RANGE_ERR		// Напряжение слишком маленькое для измерения
} VMerr;

bool	GetFstate (const uint8_t fNum);
	
void Init (const uint16_t tickTimerPeriod_us)
{
	// Инициализация частотомера
	TickTmrPeriod = tickTimerPeriod_us;
	FreqCounter = 0;
	TimeCounter = 0;
	Freq = 0;

	// Обнуление счетчиков
	for ( uint8_t i = 0; i < PCU_PC_NUM; i++)
		UkCounters[i] = 0;
	
	// Инициализация измерителя напряжения
	uint16_t	wLen, temp16;
	pMBregs->GetRegisterValue(MB_V_AVG_WINDOW_LEN, &wLen);
	pMBregs->GetRegisterValue(MB_POWER_IN_K, &temp16);
	Kv = (float)temp16 * 0.01;
	V0 = ADC_MAX_VAL / 2;
	Vmin = V0;
	Vmax = V0;
	V0min = V0 - V0/10;
	V0max = V0 + V0/10;
	SMA_Vmin.Init(12, wLen);
	SMA_Vmax.Init(12, wLen);
	VMerr = NO_ERR;
	SMA_Freq.Init(8, 10);
	SMA_Vmeasure.Init(12, 10);
	//
	pMBregs->GetRegisterValue(MB_PC_VOLTAGE_LOW_TRASHOLD, &temp16);
	Uin_min_trash = temp16 * 100;
	pMBregs->GetRegisterValue(MB_PC_VOLTAGE_HI_TRASHOLD, &temp16);
	Uin_max_trash = temp16 * 100;
	//
	ADCirqCounter = 0;
	ADCirqChecPoint = 0;
	
	fUpdate = false;
	
	// Инициализация режима калибровки
	VCM_Init();
}

void TimerIRQhandler()
{		
	// Инкремент счетчика времени на период его таймера
	TimeCounter += TickTmrPeriod;
	
	// Если прошло полсекунды времени
	if (TimeCounter >= (1000000/2))
	{
		// Обнуление счетчика времени
		TimeCounter = 0;
		// Если зафиксирован хоть один полупериод
		if (FreqCounter > 0)
		{	
			// Запись частоты в скользящую среднюю
			SMA_Freq.Push((uint8_t)FreqCounter);
			// сохранение среднего значения частоты
			Freq = SMA_Freq.GetAvg();
			// Выравнивание частоты для устранения неточностей при округлении
			(Freq == 49 || Freq == 51) ? Freq = 50 : Freq = Freq;		
			
			pMBregs->SetRegisterValue(MB_POWER_FREQ, Freq);
			// Обнуление счетчика полупериодов
			FreqCounter = 0;
		}
		else
		{
			TimeCounter = 0;
			
			Freq = 0;
			pMBregs->SetRegisterValue(MB_POWER_FREQ, Freq);
			
			// Обнуление измеренного напряжения
			pMBregs->SetRegisterValue(MB_V_POWER_IN, 0);
			
			PointsPerHalfWawe = 0;
			pMBregs->SetRegisterValue(MB_POINTS_PER_HALF_WAWE, PointsPerHalfWawe);
			
			CU::SetAllPCstate(CU::PC_SET_OFF, CU::REASON_VOLTAGE_DOWN);
		}
	}
}

void FreqIRQhandler()
{
	//========================================================================
	// Инкремент счетчика полупериодов
	FreqCounter++;
	// Расчет порядкового номера измерения АЦП, 
	// которое приходиться на пик синусоиды
	ADCirqChecPoint = ADCirqCounter / 2;
	// Обнуление счетчика измерений АЦП
	ADCirqCounter = 0;
	//========================================================================
	
	//========================================================================
	// Если экстремумы не найдены
	if (Vmin == Vmax)
		VMerr = RANGE_ERR;
	// Если обрабатывается прерывание по пересечению нуля снизу вверх
	// (была пройдена отрицательная полуволна)
	else if (Vmin < V0max && Vmax < V0max)
		SMA_Vmin.Push(Vmin);
	// Если обрабатывается прерывание по пересечению нуля сверху вниз
	// (была пройдена положительная полуволна)
	else if (Vmin > V0min && Vmax > V0min)
		SMA_Vmax.Push(Vmax);
	else
		VMerr = RANGE_ERR;
	//========================================================================

	//========================================================================
	// Если мы находимся в парном периоде.
	// Условие срабатывает каждый второй период (может сработать на третий,
	// когда происходит сброс счетчика периодов в непарном 
	// периоде: 48 срабатывание, 49 сброс, 0, 1 , 2 срабатывание)
	if ((FreqCounter % 2) == 0)
	{
		//===================================================================
		// Перерасчет амплитудного напряжения (усредненного)
		// из единиц АЦП в милливольты
		float Vamp = (float)(SMA_Vmax.GetAvg() - SMA_Vmin.GetAvg()) / 2.0 / 
					(ADC_MAX_VAL / ADC_V_REF);
		// Расчет и сохранение эффективного напряжения
		//			 - амплитудное напряжение 
		//			|       - коэфициент преобразования
		//			|	  |
		float Vpwr = (Vamp * Kv) / sqrt(2.0) * 0.1;
		// _____________________________________|____________________
		// коэффициент получен из соотношения 100 / 1000 = 0.1       |
		// 100 - сдвиг запятой для сохранения в регистр ModBus,      |
		// 1000 - деление для преобразования из милливольт в вольты. |
		// ----------------------------------------------------------
		// Сохранение усредненного амплитудного напряжения
		pMBregs->SetRegisterValue(MB_V_TRANS_POWER_IN_AVG, lround(Vamp));
		// Cохранение эффективного напряжения
		pMBregs->SetRegisterValue(MB_V_POWER_IN, lround(Vpwr));
		//===================================================================
		
		fUpdate = true;
		
		//===================================================================
		// Обработка напряжения на входе БСК
		// Если напряжение в допустимом диапазоне
		if (Vpwr < (Uin_max_trash - Hysteresis))
		{ 
			// Замыкание входного реле силовой фазы БСК
			IPM::SetPowerInputState(IPM::VMU_FREQ_IRQ, true);
		}
		else if (Vpwr > Uin_max_trash)
		{
			// Размыкание входного реле силовой фазы БСК
			IPM::SetPowerInputState(IPM::VMU_FREQ_IRQ, false);
			// Выключение всех СК
			CU::SetAllPCstate(CU::PC_SET_OFF, CU::REASON_VOLTAGE_DOWN);
		}
		//===================================================================
	}
	//========================================================================
	// очистка экстремумов, подготовка к следующей полуволне
	Vmin = V0;
	Vmax = V0;
	//========================================================================
	
	//========================================================================	
	// Извлечение данных о напряжении на выходах СК
	uint16_t	Uk = 0;
	for ( uint8_t i = 0; i < PCU_PC_NUM; i++)
	{
		if (UkCounters[i] > (PointsPerHalfWawe/3))
			Uk |= 1 << i;
		
		UkCounters[i] = 0;
	}
	// Сохранение Uk в регистры ModBus
	pMBregs->SetRegisterValue(MB_UK_VOTLTAGE, Uk);
	//========================================================================	

	//========================================================================	
	// Запись количества измерений в полуволне
	pMBregs->SetRegisterValue(MB_POINTS_PER_HALF_WAWE, PointsPerHalfWawe);
	// Обнуление счетчика количества измерений в полуволне
	PointsPerHalfWawe = 0;
	//========================================================================
}

void VmeasuringIRQhandler (const uint16_t Vmeasure)
{
	// Добавление нового значения напряжения на усреднение
	SMA_Vmeasure.Push(Vmeasure);
	// Инкремент количества измерений
	PointsPerHalfWawe++;
	
	//========================================================================
	// Если измеренное напряжение в рамках нечувствительности
	if (Freq < 40 && SMA_Vmeasure.GetAvg() > V0min && SMA_Vmeasure.GetAvg() < V0max)
	{
		// Сохранение измеренного напряжения
		pMBregs->SetRegisterValue(MB_V_TRANS_POWER_IN_AVG, Vmeasure);
		// Сохранение эффективного напряжения
		pMBregs->SetRegisterValue(MB_V_POWER_IN, 0);
	}
	// Если измеренное напряжение в ожидаемом (нормальном) диапазоне измерений
	else
	{
		// Поиск экстремумов напряжения
		//
		// Если измеренное напряжение больше максимального
		if (Vmeasure > Vmax)
			Vmax = Vmeasure;
		// Если измеренное напряжение меньше минимального
		else if (Vmeasure < Vmin)
			Vmin = Vmeasure;
	}
	//========================================================================
	
	//========================================================================
	/*
	// Если текущее измерение АЦП приходиться на пик полуволны
	if (ADCirqCounter >= ADCirqChecPoint)
	{
		uint16_t	Uk = 0;
		
		// Блокировка повторной фиксации Uk в этом полупериоде
		ADCirqChecPoint = 0xFF;
		
		// Опрос состояния всех входов Uk
		for (uint8_t f = 1, shift = 0; f <= PCU_PC_NUM; f++, shift++)
		{
			// Если вход в активном состоянии
			if (GetFstate(f))
				// Виставление флага активного состояния Uk
				Uk |= 1 << shift;
		}
		// Сохранение Uk в регистры ModBus
		//pMBregs->SetRegisterValue(MB_UK_VOTLTAGE, Uk);
	}
	// Инкремент счетчика количества измерений АЦП за полупериод
	ADCirqCounter++;
	*/	
	// Опрос состояния всех входов Uk
	for (uint8_t f = 1, i = 0; f <= PCU_PC_NUM; f++, i++)
	{
		// Если вход в активном состоянии
		if (GetFstate(f))
			// Инкремент счетчика
			UkCounters[i]++;
	}
	//========================================================================
}

bool	GetFstate (const uint8_t fNum)
{
	switch (fNum)
	{
	case 1:
		return HAL_GPIO_ReadPin(F1_GPIO_Port, F1_Pin) == GPIO_PIN_RESET;
	case 2:
		return HAL_GPIO_ReadPin(F2_GPIO_Port, F2_Pin) == GPIO_PIN_RESET;
	case 3:
		return HAL_GPIO_ReadPin(F3_GPIO_Port, F3_Pin) == GPIO_PIN_RESET;
	case 4:
		return HAL_GPIO_ReadPin(F4_GPIO_Port, F4_Pin) == GPIO_PIN_RESET;
	case 5:
		return HAL_GPIO_ReadPin(F5_GPIO_Port, F5_Pin) == GPIO_PIN_RESET;
	case 6:
		return HAL_GPIO_ReadPin(F6_GPIO_Port, F6_Pin) == GPIO_PIN_RESET;
	case 7:
		return HAL_GPIO_ReadPin(F7_GPIO_Port, F7_Pin) == GPIO_PIN_RESET;
	case 8:
		return HAL_GPIO_ReadPin(F8_GPIO_Port, F8_Pin) == GPIO_PIN_RESET;
	}
	return false;
}

} // VMU