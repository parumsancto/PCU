
#ifndef _TIME_COUNTER_INCLUDED_
#define _TIME_COUNTER_INCLUDED_

#include <stdint.h>

// ============================================================================
// ============================ Timer Counter =================================
// ============================================================================
struct TimeCounterHandler
{
	//uint8_t	ID;
	bool		Lock;		// блокировка объекта
	bool		InUse;		// флаг активности объекта
	uint32_t	Counter;	// счетчик
};
//
//
class TimeCounter
{
public:
	explicit TimeCounter(const uint32_t irqFreq_Hz);
	~TimeCounter();
	
public:
	// Идентификаторы таймеров
	enum CountersID {
		T1 = 0,
		T2,
		T3,
		// Таймеры системы диагностики
		// Таймеры задержки диагностики
		T4_PC1,
		T4_PC2,
		T4_PC3,
		T4_PC4,
		T4_PC5,
		T4_PC6,
		T4_PC7,
		T4_PC8,
		// Таймеры задержки диагностики пробоя
		T5_PC1,
		T5_PC2,
		T5_PC3,
		T5_PC4,
		T5_PC5,
		T5_PC6,
		T5_PC7,
		T5_PC8,
		CountersNumb
	};
public:
	// Запуск таймера
	// ID: идентификатор таймера (должен быть свободен)
	// value: задержка срабатываиня
	// Возвращает:
	// true: таймер начал отсчет
	// false: ошибка установки
	bool SetCounter_ms(const uint8_t ID, const uint32_t value);
	bool SetCounter_ns(const uint8_t ID, const uint32_t value);
	
	// Перезапуск таймера (запускает даже еще не сработавший таймер)
	// ID: идентификатор таймера (должен быть свободен)
	// value: задержка срабатываиня
	// Возвращает:
	// true: таймер начал отсчет
	// false: ошибка установки
	bool ResetCounter_ms(const uint8_t ID, const uint32_t value);
	bool ResetCounter_ns(const uint8_t ID, const uint32_t value);
	
	// Проверка таймера на занятость
	// ID: идентификатор таймера
	// Возвращает:
	// true: занят
	// false: свободен
	inline bool CheckTimer(const uint8_t ID) {
		return hTimer[ID].InUse;
	}
	// Проверка таймера на истечение времени
	// ID: идентификатор таймера
	// Возвращает:
	// true: время истекло
	// false: время еще отсчитывается
	bool CheckCounter(const uint8_t ID);
	// Освобождает таймер
	// ID: идентификатор таймера
	void DeleteCounter(const uint8_t ID);
	// Обработчик прерывания таймера
	void IRQ_Timer_Handler();
	
private:
	// Массив структур объектов таймера
	TimeCounterHandler	hTimer[CountersNumb];
	// перриод тика = MSperTick * 1000 + NSperTick (нс)
	uint16_t			MSperTick;
	uint16_t			NSperTick;
	
private:
};

#endif // _TIME_COUNTER_INCLUDED_