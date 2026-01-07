#ifndef _PCU_KERNEL_CONF_
#define _PCU_KERNEL_CONF_

#include "stm32f4xx_hal.h"
//
// Количество силовых контактов
#define PCU_PC_NUM			8
// Количество измерений АЦП измерителя тока за период
#define CMU_ADC_RFEQ		2500//1250
// Нижний предел рабочей частоты
#define MIN_POWER_FREQ		40
// Верхний предел рабочей частоты
#define MAX_POWER_FREQ		60

// Константы для расчета напряжения. Зависят от выбранной разрядности АЦП и 
// уровня опрного напряжения АЦП.
// Писать обязательно с дробной частью, даже если она ноль (4096.0)
#define ADC_MAX_VAL			4096.0	// максимально значение, выдаваемое АЦП
#define ADC_V_REF			2500.0	// опорное напряжение АЦП Vref+, мВ
// Максимальное отклонение сдвига напряжения для измерителей тока, мВ
#define LEV_0_V_TRASHOLD		100.0
// Расчет максимального отклонения сдвига напряжения для измерителей тока в
// дискретах АЦП
#define ADC_LEV_0_TRASHOLD	(LEV_0_V_TRASHOLD / (ADC_V_REF/ADC_MAX_VAL))
// Пределы сдвига напряжения для измерителей тока в дискретах АЦП
#define ADC_LEV_0_TRASHOLD_MIN	(ADC_MAX_VAL / 2 - ADC_LEV_0_TRASHOLD)
#define ADC_LEV_0_TRASHOLD_MAX	(ADC_MAX_VAL / 2 + ADC_LEV_0_TRASHOLD)
//
// Значения по умолчанию для некоторых регистров ModBus
//s
// Сдвиг ModBus адреса БСК (адрес=сдвиг+адрес_с_адаптера)
#define MB_ADDR_SHIFT_VALUE	17
#define MAX_PC_POWER		750
#define SOFT_VER			15
//
// Определения макросов чтения состояния выводов управления силовыми контактами
// Макрос должен вернуть true, если вывод в активном состоянии (СК замкнут),
// и false - если в пассивном (СК разомкнут)
#define GET_OUT1_STATE	(HAL_GPIO_ReadPin(OUT1_GPIO_Port, OUT1_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT2_STATE	(HAL_GPIO_ReadPin(OUT2_GPIO_Port, OUT2_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT3_STATE	(HAL_GPIO_ReadPin(OUT3_GPIO_Port, OUT3_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT4_STATE	(HAL_GPIO_ReadPin(OUT4_GPIO_Port, OUT4_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT5_STATE	(HAL_GPIO_ReadPin(OUT5_GPIO_Port, OUT5_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT6_STATE	(HAL_GPIO_ReadPin(OUT6_GPIO_Port, OUT6_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT7_STATE	(HAL_GPIO_ReadPin(OUT7_GPIO_Port, OUT7_Pin) == \
		GPIO_PIN_RESET)
#define GET_OUT8_STATE	(HAL_GPIO_ReadPin(OUT8_GPIO_Port, OUT8_Pin) == \
		GPIO_PIN_RESET)

// Определения макросов установки состояния выводов упрявления силовыми контактами
// Макрос принимает константы OUT_ACTIVE и OUT_PASSIVE, устанавливает включенное
// и выключенное состояние СК соответственно
#define OUT_ACTIVE	1
#define OUT_PASSIVE	0
#define SET_OUT1_STATE(STATE)	HAL_GPIO_WritePin(OUT1_GPIO_Port, OUT1_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT2_STATE(STATE)	HAL_GPIO_WritePin(OUT2_GPIO_Port, OUT2_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT3_STATE(STATE)	HAL_GPIO_WritePin(OUT3_GPIO_Port, OUT3_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT4_STATE(STATE)	HAL_GPIO_WritePin(OUT4_GPIO_Port, OUT4_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT5_STATE(STATE)	HAL_GPIO_WritePin(OUT5_GPIO_Port, OUT5_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT6_STATE(STATE)	HAL_GPIO_WritePin(OUT6_GPIO_Port, OUT6_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT7_STATE(STATE)	HAL_GPIO_WritePin(OUT7_GPIO_Port, OUT7_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)
#define SET_OUT8_STATE(STATE)	HAL_GPIO_WritePin(OUT8_GPIO_Port, OUT8_Pin, \
		(STATE==OUT_ACTIVE)?GPIO_PIN_RESET:GPIO_PIN_SET)

//==============================================================================
// Определение макросов управления таймером режима мигания
//
extern TIM_HandleTypeDef htim9;	// дескриптор таймера
// Запуск таймера
static inline void StartBlinkingTim () {
	// Очистка флагов прерываний
	__HAL_TIM_CLEAR_IT(&htim9, TIM_IT_UPDATE | TIM_IT_CC1 | TIM_IT_CC2 | 
				    TIM_IT_CC3 | TIM_IT_CC4 | TIM_IT_COM | 
				    TIM_IT_TRIGGER | TIM_IT_BREAK);
	// Обнуление счетчика таймера
	__HAL_TIM_SET_COUNTER(&htim9, 0);
	// Включение прерывания таймера периода мигания СК
	__HAL_TIM_ENABLE_IT(&htim9, TIM_IT_UPDATE);
	// Включение счетчика таймера (самого таймера)
	__HAL_TIM_ENABLE(&htim9);
}
#define START_BLINKING_TIM	StartBlinkingTim()
// Остановка таймера
static inline void StopBlinkingTim () {
	// Выключение прерывания таймера периода мигания СК
	__HAL_TIM_DISABLE_IT(&htim9, TIM_IT_UPDATE); 
	// Выключение счетчика таймера (самого таймера)
	__HAL_TIM_DISABLE(&htim9); 
}
#define STOP_BLINKING_TIM	StopBlinkingTim()
// Настройка периода таймера
#define BLINKING_TIM_PERIOD(T_MS)	htim9.Init.Period = T_MS;\
							htim9.Instance->ARR = T_MS;
//==============================================================================

															
// Режимы работы и состояния БСК
//
#define PCU_OPMODE_STOP			1
#define PCU_OPMODE_V_CALIBR		2
#define PCU_OPMODE_I_CALIBR		3
#define PCU_OPMODE_WORKING		4
// ошибка сохранения в энергонезависимую память
#define PCU_OPMODE_SAVE_TO_EEP_ERR	5
// ожидание установки серийного номера
#define PCU_OPMODE_NEED_SN		6

// Команды БСК
#define PCU_COMMAND_NOP				0
#define PCU_COMMAND_STOP			1
#define PCU_COMMAND_V_CALIBR		2
#define PCU_COMMAND_I_CALIBR		3
#define PCU_COMMAND_WORKING			4
#define PCU_COMMAND_SAVE_TO_EEP		5
#define PCU_COMMAND_RESET_MAX_POWER	6

#endif // _PCU_KERNEL_CONF_