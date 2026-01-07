#ifndef _MOD_BUS_HOLDING_REGISTERS_INCLUDED_
#define _MOD_BUS_HOLDING_REGISTERS_INCLUDED_

#include <stdint.h>
#include "ModBusSlaveConf.hpp"

struct FlashSectorContext
{
	uint32_t	BaseAddr;	// Адрес начала сектора
	uint32_t	Size;	// Размер в байтах
};

//
//
class ModBusHoldingRegisters
{
public:
	explicit ModBusHoldingRegisters();
	~ModBusHoldingRegisters();
	
public:
	// Функци для связи с классом ModBusSlave
	// Обладают встроенным механизмом ограничения доступа
	//
	bool WriteRegister(const uint16_t Addr, const uint16_t Register);
	bool ReadRegister(const uint16_t Addr, uint16_t * const Register) const;
	// Конец функций для связи с классом ModBusSlave
public:
	//============================= FLASH ====================================
	// Функции сохранения регистров во внутренюю FLASH память
	//
	/*
	Структура отформатированного сектора.
	Минимальная структурнаяединица - слово (32 бита).
	Слово 1:		ID файловой системы
	Слово 2:		CRC сектора
	Слово 3:		количество перезаписей сектора 1
	Слово 4:		количество перезаписей сектора 2
	Слово 5:		флаг активности сектора (1 - сектор используется)
	Слово 6:		количество регистров в памяти сектора
	Слова 7 .. n:	полезные данные сектора.
				Полезными данными являются регистры ModBus.
				Старшие два байта хранят адрес регистра
				младшие два байта - зачение.

	*/
	// Инициализирует flash хранилище
	// sectorOneNum - номер первого сектора 0 .. 
	// sectorTwoNum - номер второго сектора 0 ..
	// writeCyclesRegAddr - адрес регистра (массив Registers),
	//			куда записывать количество перезаписей flash хранилища
	// Возвращает следующие коды:
	enum {
		OK,
		// Входные данные вне допустимого диапазона
		INPUT_DATA_OUT_OF_ORDER,
		// flash память уже инициализирована
		ALREADY_INIT		
	};
	uint8_t InitFlashMem (const uint8_t sectorOneNum, 
					  const uint8_t sectorTwoNum, 
					  const uint16_t writeCyclesRegAddr);
	// Созраняет регистры с флагом энергонезависимоти в flash память
	bool SaveToFlash();
	//
	bool LoadFromFlash();
	//========================================================================

public:
	// Функции с неограниченными правами для доступа к регистрам 
	//
	// Начальная инициализация регистра
	// Addr: адрес регистра
	// Value: значение регистра
	// Access: доступ к регистру
	// PowerSave: флаг сохранеия регистра в энергонезависимую память
	// Min: минимальное значение регитсра
	// Max: максимальное допустимое значение регистра
	void InitRegister(const uint16_t Addr, const uint16_t Value, 
				   const bool Access, const bool PowerSave = false,
				   const uint16_t Min = 0, const uint16_t Max = 0xFFFF);
	// Метод для установки значения регистра
	// Addr: адрес регистра
	// Value: значение регистра
	void SetRegisterValue(const uint16_t Addr, const uint16_t Value);
	// Метод для чтения значения регистра
	// Addr: адрес регистра
	// Value: указатель на значение регистра
	void GetRegisterValue(const uint16_t Addr, uint16_t * const Value);

private:
	// Регистры ModBus
	uint16_t	Registers[MOD_BUS_HOLDING_REGISTERS_COUNT];
	uint16_t	RegistersMin[MOD_BUS_HOLDING_REGISTERS_COUNT];
	uint16_t	RegistersMax[MOD_BUS_HOLDING_REGISTERS_COUNT];
	// Таблица флагов доступа к регистрам через функции WriteRegister и ReadRegister
	// true: доступ записи
	// false: только чтение
	bool		RegsAccess[MOD_BUS_HOLDING_REGISTERS_COUNT];
	//  Таблица флагов сохранения регистров в энергонезависимую память
	bool		RegsPowerSave[MOD_BUS_HOLDING_REGISTERS_COUNT];
	
private:
	//============================= FLASH ====================================
	// Функции сохранения регистров во внутренюю FLASH память
	//
	bool IsFlashLocked();
	void FlashLock();
	void FlashUnLock();
	bool WaitEndOfOperation();
	bool WaitWhileBusy();
	uint8_t FlashWriteWord(const uint32_t addr, const uint32_t data);
	bool FlashReadWord(const uint32_t addr, uint32_t * const data);
	bool FlashEraseSector(const uint8_t sectorNum);
	bool FlashMove(const uint32_t srcAddr, const uint32_t dstAddr);
	bool IsFormated(const uint32_t sectorNum);
	// Форматирует указаный сектор (с полным очищением сектора)
	// и записывает в него соответсвующие регистры ModBus
	// sectorNum - номер сектора для форматирования
	bool Format(const uint8_t sectorNum);
	bool IsSectorActive(const uint8_t sectorNum);
	bool RedFlashModuleErrors();
	//========================================================================

private:
	//============================= FLASH ====================================
	// Переменные и константы функций работы с внктренней FLASH памятью
	//
	enum {
		FLASH_UNLOCK_ERR,
		FLASH_LOCK_ERR,
		FLASH_WAIT_TIMEOUT,
		FLASH_LOCKED,
		FLASH_MODULE_ERR
	};
	// Аппаратнозависимая часть
	#if defined(STM32F401xB)
	// Количество секторов
	static const uint8_t	SectorsAmount = 5;
	#elif defined(STM32F401xC)
	// Количество секторов
	static const uint8_t	SectorsAmount = 6;
	#elif defined(STM32F427xx)
	// Количество секторов
	static const uint8_t	SectorsAmount = 24;
	#else
	#error "No code for current processor!"
	#endif
	// Контексты секторов (заполняются в функ. InitFlashMem) 
	FlashSectorContext		SectorsCntx[SectorsAmount];
	
	// Константы функций сохранения регистров в FLASH память
	static const uint32_t	FsId = 0x00000100;
	static const uint8_t	IDshift = 8;
	static const uint8_t	CRCshift = 12;
	static const uint8_t	WriteCyclesShift = 16;
	static const uint8_t	RESERVE = 20;
	static const uint8_t	ActiveFlagShift = 24;
	static const uint8_t	RegistersNumShift = 28;
	static const uint8_t	BaseDataShift = 32;
	static const uint32_t	WaitCycles = 1000;
	// Переменные функций сохранения регистров в FLASH память
	bool		IsFlashMemInit;
	uint8_t	Sector1Num;
	uint8_t	Sector2Num;
	uint8_t	ActiveSector;
	uint16_t	WriteCyclesNumRegAddr;
	//========================================================================
		
private:

};
 
#endif	// _MOD_BUS_HOLDING_REGISTERS_INCLUDED_
