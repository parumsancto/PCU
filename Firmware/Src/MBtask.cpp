#include "MBtask.hpp"

#include "MemoryOrganization.h"
#include "PCUkernelConf.hpp"
#include "CommutationUnit.h"
#include "SafetyUnit.h"

#include "stm32f4xx_hal.h"

// Указатель на счетчик времени
TimeCounter 			*pTmr = NULL;
// Указатель на интерфейс ModBus
ModBusRS485slave 		*pMB = NULL;
// Указатель на регистры ModBus
ModBusHoldingRegisters	*pMBregs = NULL;
//=============================================================================
// CRC32
extern CRC_HandleTypeDef hcrc;
// для использования информации о секциях
#pragma section=".text"
#pragma section=".checksum"
//=============================================================================

// Переменые для хранения предидущих значений настроек интерфейса при
// удаленном изменении настроек
uint32_t	PrevBaudVal, PrevStopBitsVal;
bool		fBaudReset = false, fStopBitsReset = false;

void ModBusInit()
{
	HW_RS485	settings;
	uint32_t	SerialSpeed = 115200;
	uint8_t	mbAddr = 0;
	//
	// для импорта контрольной суммы прошивки
	extern uint32_t __checksum;
	// читаем CRC в локальную переменную
	uint32_t	rdCRC = __checksum;
	// Расчитанная CRC прошивки
	uint32_t	calcCRC = 0;
	// Код результата проверки CRC прошивки
	uint16_t	crcChecResult = 0;
	// информация о границах памяти
	uint32_t* pPGRbegin = (uint32_t*)__section_begin(".text");		// получаем начало прошивки
	uint32_t* pPRGend = (uint32_t*)__section_begin(".checksum");	// получаем начало CRC (конец прошивки)
	//
	// Код причины перезагрузки БСК
	uint16_t	resetSource;
	
	// Чтение аппаратно заданого ModBus адреса
	//
	if (HAL_GPIO_ReadPin(ADR1_GPIO_Port, ADR1_Pin) == GPIO_PIN_RESET)
		mbAddr |= 1;
	if (HAL_GPIO_ReadPin(ADR2_GPIO_Port, ADR2_Pin) == GPIO_PIN_RESET)
		mbAddr |= 1 << 1;
	if (HAL_GPIO_ReadPin(ADR3_GPIO_Port, ADR3_Pin) == GPIO_PIN_RESET)
		mbAddr |= 1 << 2;
	if (HAL_GPIO_ReadPin(ADR4_GPIO_Port, ADR4_Pin) == GPIO_PIN_RESET)
		mbAddr |= 1 << 3;
	mbAddr += MB_ADDR_SHIFT_VALUE;
	
	// Расчет CRC прошивки и сравнение с записаным в прошивке CRC
	//
	calcCRC = HAL_CRC_Calculate(&hcrc, pPGRbegin, pPRGend - pPGRbegin);
	if (calcCRC == rdCRC)
		crcChecResult = 1;
	else
		crcChecResult = 2;
	
	// Чтение причин перезагрузки БСК
	resetSource = RCC->CSR >> 25;
		
	// Настройки RS485 порта
	//
	settings.USARTn = USART1;
	settings.StopBits = UART_STOPBITS_1;
	settings.Baudrate = SerialSpeed;
	settings.DR_GPIOx = GPIOA;
	settings.DR_GPIO_Pin_x = GPIO_PIN_12;
	settings.TX_GPIOx = GPIOA;
	settings.TX_GPIO_Pin_x = GPIO_PIN_9;
	settings.RX_GPIOx = GPIOA;
	settings.RX_GPIO_Pin_x = GPIO_PIN_10;
	settings.DMApriority = DMA_PRIORITY_VERY_HIGH;
	
	// Создание таймера для расчета врени применения удаленно измененных настроек,
	// таймеров диагностики СК
	pTmr = new TimeCounter (HAL_RCC_GetHCLKFreq()/(HAL_RCC_GetHCLKFreq()/1000));
	
	// Создание регистров ModBus
	pMBregs = new ModBusHoldingRegisters;
	
	// Инициализация ModBus регистров значениями по умолчанию
	pMBregs->InitRegister(MB_ADDR_SHIFT, MB_ADDR_SHIFT_VALUE, false);
	pMBregs->InitRegister(MB_ID, 2, false);
	pMBregs->InitRegister(MB_DEV_REV, HAL_GetDEVID(), false);
	pMBregs->InitRegister(MB_DEV_ID, HAL_GetREVID(), false);
	pMBregs->InitRegister(MB_SN, *((uint32_t*)SERIAL_NUM_ADDR), false);
	pMBregs->InitRegister(MB_SOFWARE_VERSION, SOFT_VER, false);
	pMBregs->InitRegister(MB_CRC_SOFTWARE_HI, rdCRC>>16, false);
	pMBregs->InitRegister(MB_CRC_SOFTWARE_LOW, (uint16_t)rdCRC, false);
	pMBregs->InitRegister(MB_CHECK_SOFTWARE_CRC_RESULT, crcChecResult, false);
	// Регистр сброса процессора и перегрузки БСК
	pMBregs->InitRegister(MB_RESET_COMMAND, 0, true);
	pMBregs->InitRegister(MB_RESET_SOURCE, (uint16_t)resetSource, false);	
	pMBregs->InitRegister(MB_BAUDRATE, (uint16_t)(SerialSpeed / 100), true, false, 96, 9216);
	pMBregs->InitRegister(MB_STOP_BITS, 1, true, false, 0, 2);
	pMBregs->InitRegister(MB_V_BSK, 3300, false);
	pMBregs->InitRegister(MB_CRC_ERR_COUNT, 0, false);
	//pMBregs->InitRegister(MB_CRC_ERR_PERIOD, 0, false);
	pMBregs->InitRegister(MB_TRASH_PACETS_NUM, 0, false);
	pMBregs->InitRegister(MB_TEMPERATURE_HI_TRESHOLD, 80, true, true, 30, 80);
	pMBregs->InitRegister(MB_TEMPERATURE, 0, false);
	pMBregs->InitRegister(MB_P_PC_MAX, MAX_PC_POWER, false);
     //pMBregs->InitRegister(MB_T_START, 500, true, true);
	pMBregs->InitRegister(MB_T_MASTER_REQUEST, 1000, true, true, 10, 10000);
	pMBregs->InitRegister(MB_PCU_OPMODE, 0, false);
     pMBregs->InitRegister(MB_FLASH_WRITE_CYCLES_NUM, 1, false);
	// Регистр команд ПО БСК
	pMBregs->InitRegister(MB_PCU_COMMANDS, 1, true);
	// Регистр максимального времени удержания одинаковых команд сотояния СК
	pMBregs->InitRegister(MB_PC_STATE_CHANGE_TIMEOUT, 200, true, true, 150, 3601);
	// ...
	/* Регистры чтения текущего состояния СК с 1 по 8
	Состояние каждого СК кодируется числом от 0 до 3. 
	0)	неопределённое состояние. Выставляется после пуска БСК до первого измерения состояния.
	1)	СК замкнут.
	2)	СК разомкнут.
	3)	СК в режиме «мигание».
	*/
	pMBregs->InitRegister(MB_PC1_STATE, 0, false);
	pMBregs->InitRegister(MB_PC2_STATE, 0, false);
	pMBregs->InitRegister(MB_PC3_STATE, 0, false);
	pMBregs->InitRegister(MB_PC4_STATE, 0, false);
	pMBregs->InitRegister(MB_PC5_STATE, 0, false);
	pMBregs->InitRegister(MB_PC6_STATE, 0, false);
	pMBregs->InitRegister(MB_PC7_STATE, 0, false);
	pMBregs->InitRegister(MB_PC8_STATE, 0, false);
	/* Битовый регистр значений Uk для всех СК 
	Шифруются битами младшего байта слова с 0 по 7 (СК 1 - 8).
	*/
	pMBregs->InitRegister(MB_UK_VOTLTAGE, 0, false);
	// Мощность, (измеренная на СК с 1 по 8), Вт
	pMBregs->InitRegister(MB_PC1_POWER, 0, false);
	pMBregs->InitRegister(MB_PC2_POWER, 0, false);
	pMBregs->InitRegister(MB_PC3_POWER, 0, false);
	pMBregs->InitRegister(MB_PC4_POWER, 0, false);
	pMBregs->InitRegister(MB_PC5_POWER, 0, false);
	pMBregs->InitRegister(MB_PC6_POWER, 0, false);
	pMBregs->InitRegister(MB_PC7_POWER, 0, false);
	pMBregs->InitRegister(MB_PC8_POWER, 0, false);
	/* Регистр установки состояния СК с 1 по 8 
	  Коды команд управления СК:
	0 - 	не менять состояние СК.
	1 - 	замкнуть СК.
	2 - 	разомкнуть СК.
	3 - 	активировать режим мигания.
	*/
	pMBregs->InitRegister(MB_PC1_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC2_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC3_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC4_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC5_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC6_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC7_SET_STATE, 2, true);
	pMBregs->InitRegister(MB_PC8_SET_STATE, 2, true);
	/* Причины отключений СК с 1 по 8
	Коды причин отключения СК: 
	0 - 	СК разомкнут по команде мастера
	1 - 	СК разомкнут после запуска БСК
	2 - 	СК разомкнут по причине - не управляется или обрыв
	3 - 	СК разомкнут по причине КЗ
	4 - 	СК замкнут или в режиме мигания
	*/
	pMBregs->InitRegister(MB_PC1_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC2_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC3_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC4_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC5_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC6_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC7_TURN_OFF_RESON, 1, true);
	pMBregs->InitRegister(MB_PC8_TURN_OFF_RESON, 1, true);
	// Ограниченная мощность СК с 1 по 8, Вт
	pMBregs->InitRegister(MB_PC1_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC2_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC3_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC4_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC5_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC6_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC7_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	pMBregs->InitRegister(MB_PC8_SET_POWER_TRASHOLD, MAX_PC_POWER, true, true, 10, MAX_PC_POWER);
	// Максимальная зафиксированная мощность через СК с 1 по 8, Вт
	pMBregs->InitRegister(MB_PC1_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC2_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC3_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC4_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC5_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC6_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC7_MAX_POWER, 0, false, true);
	pMBregs->InitRegister(MB_PC8_MAX_POWER, 0, false, true);
	// Период мигания СК для режима «мигание», мс
	pMBregs->InitRegister(MB_T_BLINKING, 1000, true, true, 1000, 4000);
	// Воздействие на реле коммутации силовой фазы БСК
	pMBregs->InitRegister(MB_WDG_STATE, 0, false);
	// Разрешение автоматически выключать силовое реле при пробое СК
	pMBregs->InitRegister(MB_WDG_OFF_BREAKDOWN, 1, true, true, 0, 1);
	// Разрешение автоматически выключать силовое реле при превышении значения 
	// оконного сумматора (измерителя тока)
	pMBregs->InitRegister(MB_WDG_OFF_WIN_SUM, 1, true, true, 0, 1);
	// ...
	// Режим подсистемы измерения напряжения.
	// 0 – рабочий, 1 – калибровка, 2 – сохранить коэффициент.
	pMBregs->InitRegister(MB_POWER_IN_OPMODE, 0, true);
	// Ширина окна усреднения напряжения входной фазы. 10 … 200
	pMBregs->InitRegister(MB_V_AVG_WINDOW_LEN, 150, true, true, 10, 200);
	// Частота питающей СК фазы, Гц
	pMBregs->InitRegister(MB_POWER_FREQ, 0, false);
	// Измеренное напряжение с трансформатора напряжения входной фазы (усредненное), мВ
	pMBregs->InitRegister(MB_V_TRANS_POWER_IN_AVG, 900, false);
	// Напряжение входной фазы * 100, В
	pMBregs->InitRegister(MB_V_POWER_IN, 0, false);
	// Коэффициент преобразования трансформатора напряжения * 10^3
	pMBregs->InitRegister(MB_POWER_IN_K, 46332, true, true);
	// Количество точек измерения напряжения на полуволну
	pMBregs->InitRegister(MB_POINTS_PER_HALF_WAWE, 0, false);
	// Нижний рабочий порог входной фазы.
	pMBregs->InitRegister(MB_PC_VOLTAGE_LOW_TRASHOLD, 150, true, true, 150, 200);
	// Верхний рабочий порог входной фазы.
	pMBregs->InitRegister(MB_PC_VOLTAGE_HI_TRASHOLD, 270, true, true, 230, 270);
	// Калибровочное напряжение №1 * 100
	pMBregs->InitRegister(MB_CALIBR_1_V, 0, true);
	// Состояние калибровочного напряжения №1. 
	// 0 – ожидание ввода, 1 – удержание введенного значения, 
	// 2 – команда сохранить, 3 – команда очистить.
	pMBregs->InitRegister(MB_CALIBR_1_MODE, 0, true);
	// Отклонение коэффициента №1 от среднего по всем коэффициентам * 1000.
	pMBregs->InitRegister(MB_CALIBR_1_DEVIATION, 0, false);
	// Аналогично MB_CALIBR_1*
	pMBregs->InitRegister(MB_CALIBR_2_V, 0, true);
	pMBregs->InitRegister(MB_CALIBR_2_MODE, 0, true);
	pMBregs->InitRegister(MB_CALIBR_2_DEVIATION, 0, false);
	// Аналогично MB_CALIBR_1*
	pMBregs->InitRegister(MB_CALIBR_3_V, 0, true);
	pMBregs->InitRegister(MB_CALIBR_3_MODE, 0, true);
	pMBregs->InitRegister(MB_CALIBR_3_DEVIATION, 0, false);
	// Аналогично MB_CALIBR_1*
	pMBregs->InitRegister(MB_CALIBR_4_V, 0, true);
	pMBregs->InitRegister(MB_CALIBR_4_MODE, 0, true);
	pMBregs->InitRegister(MB_CALIBR_4_DEVIATION, 0, false);
	// ...
	// Режим подсистемы измерения тока
	pMBregs->InitRegister(MB_CURRENT_MEAS_OPMODE, 0, true);
	// Ёмкость оконных сумматоров
	pMBregs->InitRegister(MB_WIN_SUM_SIZE, 4, true, true, 2, 20);
	// Количество периодов интегрирования
	pMBregs->InitRegister(MB_INTEGR_PERIODS, 10, true, true, 3, 15);
	// Номинал первого эталонного сопротивления
	pMBregs->InitRegister(MB_RPC1, 0, true, true);
	// Номинал второго эталонного сопротивления
	pMBregs->InitRegister(MB_RPC2, 17690, true, true);
	// Номинал третьего эталонного сопротивления
	pMBregs->InitRegister(MB_RPC3, 5900, true, true);
	// Номинал четвертого эталонного сопротивления
	pMBregs->InitRegister(MB_RPC4, 3000, true, true);
	// Ток в каналах
	pMBregs->InitRegister(MB_CURRENT_CH1, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH2, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH3, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH4, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH5, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH6, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH7, 0, false);
	pMBregs->InitRegister(MB_CURRENT_CH8, 0, false);
	// Показания АЦП (эффективное значение) в каналах	
	pMBregs->InitRegister(MB_ADC_CH1, 0, false);
	pMBregs->InitRegister(MB_ADC_CH2, 0, false);
	pMBregs->InitRegister(MB_ADC_CH3, 0, false);
	pMBregs->InitRegister(MB_ADC_CH4, 0, false);
	pMBregs->InitRegister(MB_ADC_CH5, 0, false);
	pMBregs->InitRegister(MB_ADC_CH6, 0, false);
	pMBregs->InitRegister(MB_ADC_CH7, 0, false);
	pMBregs->InitRegister(MB_ADC_CH8, 0, false);
	// Коэффициенты преобразования измерителей тока
	pMBregs->InitRegister(MB_KI_CH1, 374, true, true);
	pMBregs->InitRegister(MB_KI_CH2, 376, true, true);
	pMBregs->InitRegister(MB_KI_CH3, 371, true, true);
	pMBregs->InitRegister(MB_KI_CH4, 362, true, true);
	pMBregs->InitRegister(MB_KI_CH5, 375, true, true);
	pMBregs->InitRegister(MB_KI_CH6, 374, true, true);
	pMBregs->InitRegister(MB_KI_CH7, 367, true, true);
	pMBregs->InitRegister(MB_KI_CH8, 363, true, true);
	// Уровень нуля измерителей тока
	pMBregs->InitRegister(MB_ADC_LEV0_CH1, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH2, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH3, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH4, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH5, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH6, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH7, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	pMBregs->InitRegister(MB_ADC_LEV0_CH8, ADC_MAX_VAL / 2, true, true, 
		  (uint16_t)ADC_LEV_0_TRASHOLD_MIN, (uint16_t)ADC_LEV_0_TRASHOLD_MAX);
	// Измерительное сопротивление (Rs) измерителей тока	
	pMBregs->InitRegister(MB_RS_CH1, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH2, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH3, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH4, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH5, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH6, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH7, 5000, true, true);
	pMBregs->InitRegister(MB_RS_CH8, 5000, true, true);
	// Предельное значение для оконных сумматоров
	pMBregs->InitRegister(MB_WIN_SUM_TRASHOLD, 0, false);
	// Значения оконных сумматоров
	pMBregs->InitRegister(MB_WIN_SUM_CH1, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH2, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH3, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH4, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH5, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH6, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH7, 0, false);
	pMBregs->InitRegister(MB_WIN_SUM_CH8, 0, false);
     // ...
	// Система диагностики
	// СК1
	/* // Тестовые парметры
	pMBregs->InitRegister(MB_PC1_LC, 2, true);
	pMBregs->InitRegister(MB_PC1_CLC, 1, true);
	pMBregs->InitRegister(MB_PC1_PNOISE, 5000, true);
	pMBregs->InitRegister(MB_PC1_PSC, 30, true);
	pMBregs->InitRegister(MB_PC1_P1, 10, true);
	pMBregs->InitRegister(MB_PC1_UMIN, 180, true);
	pMBregs->InitRegister(MB_PC1_UMAX, 250, true);
	pMBregs->InitRegister(MB_PC1_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC1_DIAG_CODE, 0, false);
	*/
	pMBregs->InitRegister(MB_PC1_LC, 0, true);
	pMBregs->InitRegister(MB_PC1_CLC, 0, true);
	pMBregs->InitRegister(MB_PC1_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC1_PSC, 0, true);
	pMBregs->InitRegister(MB_PC1_P1, 0, true);
	pMBregs->InitRegister(MB_PC1_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC1_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC1_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC1_DIAG_CODE, 0, false);
	// СК2
	pMBregs->InitRegister(MB_PC2_LC, 0, true);
	pMBregs->InitRegister(MB_PC2_CLC, 0, true);
	pMBregs->InitRegister(MB_PC2_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC2_PSC, 0, true);
	pMBregs->InitRegister(MB_PC2_P1, 0, true);
	pMBregs->InitRegister(MB_PC2_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC2_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC2_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC2_DIAG_CODE, 0, false);
	// СК3
	pMBregs->InitRegister(MB_PC3_LC, 0, true);
	pMBregs->InitRegister(MB_PC3_CLC, 0, true);
	pMBregs->InitRegister(MB_PC3_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC3_PSC, 0, true);
	pMBregs->InitRegister(MB_PC3_P1, 0, true);
	pMBregs->InitRegister(MB_PC3_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC3_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC3_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC3_DIAG_CODE, 0, false);
	// СК4
	pMBregs->InitRegister(MB_PC4_LC, 0, true);
	pMBregs->InitRegister(MB_PC4_CLC, 0, true);
	pMBregs->InitRegister(MB_PC4_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC4_PSC, 0, true);
	pMBregs->InitRegister(MB_PC4_P1, 0, true);
	pMBregs->InitRegister(MB_PC4_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC4_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC4_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC4_DIAG_CODE, 0, false);
	// СК5
	pMBregs->InitRegister(MB_PC5_LC, 0, true);
	pMBregs->InitRegister(MB_PC5_CLC, 0, true);
	pMBregs->InitRegister(MB_PC5_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC5_PSC, 0, true);
	pMBregs->InitRegister(MB_PC5_P1, 0, true);
	pMBregs->InitRegister(MB_PC5_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC5_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC5_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC5_DIAG_CODE, 0, false);
	// СК6
	pMBregs->InitRegister(MB_PC6_LC, 0, true);
	pMBregs->InitRegister(MB_PC6_CLC, 0, true);
	pMBregs->InitRegister(MB_PC6_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC6_PSC, 0, true);
	pMBregs->InitRegister(MB_PC6_P1, 0, true);
	pMBregs->InitRegister(MB_PC6_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC6_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC6_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC6_DIAG_CODE, 0, false);
	// СК7
	pMBregs->InitRegister(MB_PC7_LC, 0, true);
	pMBregs->InitRegister(MB_PC7_CLC, 0, true);
	pMBregs->InitRegister(MB_PC7_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC7_PSC, 0, true);
	pMBregs->InitRegister(MB_PC7_P1, 0, true);
	pMBregs->InitRegister(MB_PC7_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC7_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC7_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC7_DIAG_CODE, 0, false);
	// СК8
	pMBregs->InitRegister(MB_PC8_LC, 0, true);
	pMBregs->InitRegister(MB_PC8_CLC, 0, true);
	pMBregs->InitRegister(MB_PC8_RESERVED, 0, true);
	pMBregs->InitRegister(MB_PC8_PSC, 0, true);
	pMBregs->InitRegister(MB_PC8_P1, 0, true);
	pMBregs->InitRegister(MB_PC8_UMIN, 0, true);
	pMBregs->InitRegister(MB_PC8_UMAX, 0, true);
	pMBregs->InitRegister(MB_PC8_TYPE, 0, true);
	pMBregs->InitRegister(MB_PC8_DIAG_CODE, 0, false);
	
	
	// Инициализация энергонезависимой памяти
	//
	// Если flash память не инициализируется или не получается загрузить регистры
	if (pMBregs->InitFlashMem(1, 2, MB_FLASH_WRITE_CYCLES_NUM) != pMBregs->OK ||
	    !pMBregs->LoadFromFlash())
		// Запись кода ошибки flash
		pMBregs->InitRegister(MB_FLASH_WRITE_CYCLES_NUM, 0xFFFF, false);
	
	// создание ModBus
	pMB = new ModBusRS485slave (&settings, mbAddr);
	/*
	while (1)
	{
		if (pMB->Task() == pMB->MESSAGE_SECSEED)
		{
			while (!pMB->IsTransmitComplete());
			pMB->ResetTransmitter();
		}
	}
	*/
	
	
	/*
	uint8_t rxBuf[64];
	pMBif = new RS485 (&settings, 64);
	pMBif->iii();

	pMBif->BeginTransmit(str1, 21);
	pMBif->BeginTransmit(str2, 14);
	
	while (1)
	{
		if (pMBif->IsRXcomplete())
		{
			uint32_t	size;
			
			//pMBif->CopyReceiveBuf(rxBuf, &size);
			//pMBif->ResetReceiveBuf();
			pMBif->GetReceiveBuf(rxBuf, &size);
			
			pMBif->BeginTransmit(rxBuf, size);
		}
	}
	*/

	/*	
	TimeCounter tmr(HAL_RCC_GetHCLKFreq()/(HAL_RCC_GetHCLKFreq()/1000));
	pTmr = &tmr;
	tmr.SetCounter_ms(tmr.T1, 3000);
	while (1)
		if (tmr.CheckCounter(tmr.T1))
		{
			pMBif->BeginTransmit(str4, 10);
			tmr.SetCounter_ms(tmr.T1, 1500);
		}
	*/
	
	/*
	//OnePulseTimer	opTmr;
	//pOPtmr = &opTmr;
	pOPtmr = new OnePulseTimer();
	pOPtmr->Enable();
	while (!pOPtmr->IsInit());
	pOPtmr->WeakRun(6000);
	
	//
	while (1)		
		if (pOPtmr->IsTimeOut())
		{
			pMBif->BeginTransmit(str3, 9);
			pOPtmr->WeakRun(6000);
			pOPtmr->PowerRun(4000);
			//pOPtmr->State = pOPtmr->INIT_WAIT_CONFIRM;
		}
	*/
	
}

uint8_t ModBusTask()
{
	uint8_t	ret = pMB->Task();
	uint16_t	temp16;
	
	// Обработка ошибок ModBus
	if (ret == pMB->ERR_CRC_MISMATCH)
	{
		// Чтение количества ошибок CRC в принятых пакетах
		pMBregs->GetRegisterValue(MB_CRC_ERR_COUNT, &temp16);		
		temp16++;
		// Запись количества ошибок CRC в принятых пакетах
		pMBregs->SetRegisterValue(MB_CRC_ERR_COUNT, temp16);
		
	}
	else if (ret == pMB->ERR_MESSAGE_TOO_SHORT)
	{
		// Чтение количества коротких сообщнений
		pMBregs->GetRegisterValue(MB_TRASH_PACETS_NUM, &temp16);		
		temp16++;
		// Запись количества коротких сообщнений
		pMBregs->SetRegisterValue(MB_TRASH_PACETS_NUM, temp16);
	}
		
	// Если есть запрос на изменение скорости интерфейса
	if (fBaudReset)
	{
		uint16_t reg;
		fBaudReset = false;
while (!pMB->IsTransmitComplete());
		// Чтение устанавливаемой скорости интерфейса RS485
		pMBregs->GetRegisterValue(MB_BAUDRATE, &reg);		
		// Если установка новой настройки скорости удалась
		if (pMB->ResetIfBaudRate(reg * 100))
			// Запуск таймера ожидания подтверждения настройки
			pTmr->SetCounter_ms(pTmr->T1, 10000);
		else
			// Возврат в регистр старой настройки скорости интерфейса
			pMBregs->SetRegisterValue(MB_BAUDRATE, PrevBaudVal / 100);
	}
	// Если сработал таймер ожидания подтверждения настройки скорости интерфейса
	if (pTmr->CheckCounter(pTmr->T1))
	{
		// Удаление таймера
		pTmr->DeleteCounter(pTmr->T1);
		// Возврат старой скорости интерфейса
		pMB->ResetIfBaudRate(PrevBaudVal);
		// Возврат старого значения в регистр скороти ModBus
		pMBregs->SetRegisterValue(MB_BAUDRATE, PrevBaudVal / 100);
	}
	
	// Если есть запорс на изменение настройки стоповых бит
	if (fStopBitsReset)
	{
		uint16_t reg, sett;
		fStopBitsReset = false;
		// Чтение устанавливаемой настройки стоп бит
		pMBregs->GetRegisterValue(MB_STOP_BITS, &reg);
		if (reg == 1)
			sett = UART_STOPBITS_1;
		else if (reg == 2)
			sett = UART_STOPBITS_2;
		else
		{
			// Возврат в регистр старой настройки
			if (PrevStopBitsVal == UART_STOPBITS_1)
				pMBregs->SetRegisterValue(MB_STOP_BITS, 1);
			else if (PrevStopBitsVal == UART_STOPBITS_2)
				pMBregs->SetRegisterValue(MB_STOP_BITS, 2);
			return ret;
		}
		// Если установка новой настройки удалась
		if (pMB->ResetIfStopBits(sett))
			// Запуск таймера ожидания подтверждения настройки
			pTmr->SetCounter_ms(pTmr->T2, 10000);
		else
		{
			// Возврат в регистр старой настройки
			if (PrevStopBitsVal == UART_STOPBITS_1)
				pMBregs->SetRegisterValue(MB_STOP_BITS, 1);
			else if (PrevStopBitsVal == UART_STOPBITS_2)
				pMBregs->SetRegisterValue(MB_STOP_BITS, 2);
		}
	}
	// Если сработал таймер ожидания подтверждения настройки стоповых бит
	if (pTmr->CheckCounter(pTmr->T2))
	{
		// Удаление таймера
		pTmr->DeleteCounter(pTmr->T2);
		// Возврат старой скорости интерфейса
		pMB->ResetIfStopBits(PrevStopBitsVal);
		// Возврат в регистр старой настройки
		if (PrevStopBitsVal == UART_STOPBITS_1)
			pMBregs->SetRegisterValue(MB_STOP_BITS, 1);
		else if (PrevStopBitsVal == UART_STOPBITS_2)
			pMBregs->SetRegisterValue(MB_STOP_BITS, 2);
	}
	
	return ret;
}


bool OnePulseTimer::Init()
{
	/*
	// Использование таймера TIM1
	TIM_ClockConfigTypeDef sClockSourceConfig;
	TIM_MasterConfigTypeDef sMasterConfig;

	__HAL_RCC_TIM1_CLK_ENABLE();
	
	hTmr.Lock = HAL_UNLOCKED;
	hTmr.Instance = TIM1;
	hTmr.Init.Prescaler = 80 - 1;
	hTmr.Init.CounterMode = TIM_COUNTERMODE_UP;
	hTmr.Init.Period = period_ns;
	hTmr.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	hTmr.Init.RepetitionCounter = 0;
	if (HAL_TIM_Base_Init(&hTmr) != HAL_OK)
	{
		return false;
	}
	
	HAL_NVIC_SetPriority(TIM1_UP_TIM10_IRQn, 0, 1);
	HAL_NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);

	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	if (HAL_TIM_ConfigClockSource(&hTmr, &sClockSourceConfig) != HAL_OK)
	{
		return false;
	}

	if (HAL_TIM_OnePulse_Init(&hTmr, TIM_OPMODE_SINGLE) != HAL_OK)
	{
		return false;
	}

	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	if (HAL_TIMEx_MasterConfigSynchronization(&hTmr, &sMasterConfig) != HAL_OK)
	{
		return false;
	}
	
	return true;
	*/
	
	__HAL_RCC_TIM11_CLK_ENABLE();
	
	hTmr.Instance = TIM11;
	hTmr.Init.Prescaler = 80;
	//hTmr.Init.Prescaler = 40000;
	hTmr.Init.CounterMode = TIM_COUNTERMODE_UP;
	hTmr.Init.Period = 1;
	hTmr.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	if (HAL_TIM_Base_Init(&hTmr) != HAL_OK)
		return false;
	
	HAL_NVIC_SetPriority(TIM1_TRG_COM_TIM11_IRQn, 1, 1);
	HAL_NVIC_EnableIRQ(TIM1_TRG_COM_TIM11_IRQn);
	
	if (HAL_TIM_OnePulse_Init(&hTmr, TIM_OPMODE_SINGLE) != HAL_OK)
		return false;
	
	return true;
}

void OnePulseTimer::DeInit()
{
	__HAL_RCC_TIM11_CLK_DISABLE();
}

// чтение регистра хранения ModBus
// true - успешно
// false - ошибка
bool ModBusRS485slave::ReadHoldingRegisterEx(const uint16_t Addr, uint16_t * const Register) const
{
	return pMBregs->ReadRegister(Addr, Register);
}

// запись ргистра хранения ModBus
// true - успешно
// false - ошибка
bool ModBusRS485slave::WriteHoldingRegisterEx(const uint16_t Addr, const uint16_t Register)
{
	// Ветвление в зависимости от адреса записываемого регистра
	switch (Addr)
	{
	case MB_RESET_COMMAND:	// регистр сброса процессора
		if (Register == 666)
		{
			NVIC_SystemReset ();
		}
		break;
	case MB_BAUDRATE:	// попытка записать новую скорось интерфейса RS485
	{
		// Если запущен таймер ожидания подтверждения настройки стоп бит
		if (pTmr->CheckTimer(pTmr->T2))
			return false;
		
		uint16_t reg;
		// Чтение текущей скорости интерфейса RS485
		pMBregs->GetRegisterValue(Addr, &reg);
		// Если таймер ожидания подтверждения настройки запущен
		if (pTmr->CheckTimer(pTmr->T1))
		// Это вторая попытка записи за установленый период
		// Значит это подтверждение настройки
		{
			// Если записываемая скорость равна установленой
			if (reg == Register)
			{
				// Удаление таймера ожидания подтверждения записи новой настройки
				pTmr->DeleteCounter(pTmr->T1);
				return true;
			}
			else
				// Если записываемая скорость не равна установленной
				return false;
		}
		else
		// Таймер ожидания подтверждения настройки не запущен
		// Значит это первая попытка записи новой настройки
		{
			// Если новая настройка равна старой
			if (Register == reg)
				return true;
			
			// Сохранение текущей насторйки чтоб можно было к ней вернуться
			PrevBaudVal = pMB->GetBaudRate();
			// Запись в регистр ModBus новой настройки скорости
			pMBregs->SetRegisterValue(Addr, Register);
			// Установка флага изменения скорости
			fBaudReset = true;
			return true;
		}
	}
	case MB_STOP_BITS:
	{
		// Если запущен таймер ожидания подтверждения настройки скорости
		if (pTmr->CheckTimer(pTmr->T1))
			return false;
		
		uint16_t reg;
		// Чтение текущего количества стоп бит
		pMBregs->GetRegisterValue(Addr, &reg);
		// Если таймер ожидания подтверждения настройки запущен
		if (pTmr->CheckTimer(pTmr->T2))
		// Это вторая попытка записи за установленый период
		// Значит это подтверждение настройки
		{
			// Если записываемая насторйка равна установленой
			if (reg == Register)
			{
				// Удаление таймера ожидания подтверждения записи новой настройки
				pTmr->DeleteCounter(pTmr->T2);
				return true;
			}
			else
				// Если записываемая скорость не равна установленной
				return false;
		}
		else
		// Таймер ожидания подтверждения настройки не запущен
		// Значит это первая попытка записи новой настройки
		{
			// Если новая настройка равна старой
			if (Register == reg)
				return true;
			
			// Сохранение текущей насторйки чтоб можно было к ней вернуться
			PrevStopBitsVal = pMB->GetStopBits();
			// Запись в регистр ModBus новой настройки скорости
			pMBregs->SetRegisterValue(Addr, Register);
			// Установка флага изменения скорости
			fStopBitsReset = true;
			return true;
		}
	}
	// Установка ограничения мощьности сразу в оба регистра
	//
	case MB_PC1_PSC:
	case MB_PC1_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC1_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC1_SET_POWER_TRASHOLD, Register);
	case MB_PC2_PSC:
	case MB_PC2_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC2_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC2_SET_POWER_TRASHOLD, Register);
	case MB_PC3_PSC:
	case MB_PC3_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC3_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC3_SET_POWER_TRASHOLD, Register);
	case MB_PC4_PSC:
	case MB_PC4_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC4_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC4_SET_POWER_TRASHOLD, Register);
	case MB_PC5_PSC:
	case MB_PC5_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC5_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC5_SET_POWER_TRASHOLD, Register);
	case MB_PC6_PSC:
	case MB_PC6_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC6_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC6_SET_POWER_TRASHOLD, Register);
	case MB_PC7_PSC:
	case MB_PC7_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC7_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC7_SET_POWER_TRASHOLD, Register);
	case MB_PC8_PSC:
	case MB_PC8_SET_POWER_TRASHOLD:
		return pMBregs->WriteRegister(MB_PC8_PSC, Register) &&
			pMBregs->WriteRegister(MB_PC8_SET_POWER_TRASHOLD, Register);
	}
	
	return pMBregs->WriteRegister(Addr, Register);
}

void ModBusRS485slave::Func43_EncapsulatedInterfaceTransport()
{
	/*
	uint16_t		tmp16, maxP;
	
	// Если адрес широковещательный - это синхроимпульс
	if (MB.RXbuf[0] == 0)
	{
		CU::BlinkingTask (true, MB.RXbuf[2]==0?false:true);
		return;
	}
	
	tmp16 = ((uint16_t)(MB.RXbuf[2])) << 8 | MB.RXbuf[3];

	// Считывание принятых в команде данных 
	// и запись их в соответствующие регистры ModBus
	pMBregs->SetRegisterValue(MB_PC8_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC7_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC6_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC5_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC4_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC3_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC2_SET_STATE, tmp16 & 0x0003);
	tmp16 = tmp16 >> 2;
	pMBregs->SetRegisterValue(MB_PC1_SET_STATE, tmp16 & 0x0003);
	
	// Запись ответного сообщения
	//
	// Напряжение
	pMBregs->GetRegisterValue(MB_V_POWER_IN, &tmp16);
	tmp16 = tmp16 / 100;
	if (tmp16 <= 255)
		MB.TXbuf[2] = (uint8_t)tmp16; 
	else
		MB.TXbuf[2] = 255;
	// Мощьности через каналы
	pMBregs->GetRegisterValue(MB_P_PC_MAX, &maxP);
	for (uint8_t ch = 0; ch < PCU_PC_NUM; ch++)
	{
		tmp16 = (uint16_t)((float)tmp16/10.0) * 256 / maxP;
		tmp16 = tmp16 * 256 / maxP;
		MB.TXbuf[ch + 3] = (uint8_t)tmp16;
	}
	// Биты Uk
	pMBregs->GetRegisterValue(MB_UK_VOTLTAGE, &tmp16);
	MB.TXbuf[11] = (uint8_t)tmp16;
	
	// инициируем отправку сообщения
	BeginTransmitting(12);
	*/
	
	uint16_t		RXcommand, tmp16, tmp16_2;
	
	// Если адрес широковещательный - это синхроимпульс
	if (MB.RXbuf[0] == 0)
	{
		CU::BlinkingTask (true, MB.RXbuf[2]==0?false:true);
		return;
	}
	
	// Сохранение принятых команд
	RXcommand = ((uint16_t)(MB.RXbuf[2])) << 8 | MB.RXbuf[3];

	// Запись ответного сообщения
	//
	// Напряжение
	pMBregs->GetRegisterValue(MB_V_POWER_IN, &tmp16);
	tmp16 = tmp16 / 100;
	if (tmp16 <= 255)
		MB.TXbuf[2] = (uint8_t)tmp16; 
	else
		MB.TXbuf[2] = 255;
	// Мощьности через каналы
	for (uint8_t ch = 0; ch < PCU_PC_NUM; ch++)
	{
		pMBregs->GetRegisterValue(MB_PC1_POWER + ch, &tmp16);
		MB.TXbuf[3 + ch * 2] = (uint8_t)(tmp16 >> 8);
		MB.TXbuf[3 + ch * 2 + 1] = (uint8_t)tmp16;
	}	
	// Коды диагностики
	pMBregs->GetRegisterValue(MB_PC1_DIAG_CODE, &tmp16);
	pMBregs->GetRegisterValue(MB_PC2_DIAG_CODE, &tmp16_2);
	MB.TXbuf[11+8] = (uint8_t)tmp16 << 4 | ((uint8_t)tmp16_2 & 0x0F);
	pMBregs->GetRegisterValue(MB_PC3_DIAG_CODE, &tmp16);
	pMBregs->GetRegisterValue(MB_PC4_DIAG_CODE, &tmp16_2);
	MB.TXbuf[12+8] = (uint8_t)tmp16 << 4 | ((uint8_t)tmp16_2 & 0x0F);
	pMBregs->GetRegisterValue(MB_PC5_DIAG_CODE, &tmp16);
	pMBregs->GetRegisterValue(MB_PC6_DIAG_CODE, &tmp16_2);
	MB.TXbuf[13+8] = (uint8_t)tmp16 << 4 | ((uint8_t)tmp16_2 & 0x0F);
	pMBregs->GetRegisterValue(MB_PC7_DIAG_CODE, &tmp16);
	pMBregs->GetRegisterValue(MB_PC8_DIAG_CODE, &tmp16_2);
	MB.TXbuf[14+8] = (uint8_t)tmp16 << 4 | ((uint8_t)tmp16_2 & 0x0F);	
	
	// инициируем отправку сообщения
	BeginTransmitting(15+8);
	
	// Сохраняем целевое состояние СК в модуль безопасности
	SU::SetTargetPcState (RXcommand);
	
	// Считывание принятых в команде данных 
	// и запись их в соответствующие регистры ModBus
	pMBregs->SetRegisterValue(MB_PC8_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC7_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC6_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC5_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC4_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC3_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC2_SET_STATE, RXcommand & 0x0003);
	RXcommand = RXcommand >> 2;
	pMBregs->SetRegisterValue(MB_PC1_SET_STATE, RXcommand & 0x0003);
}