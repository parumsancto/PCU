#include "ModBusHoldingRegisters.hpp"
//#include "stm32f4xx.h"

#if defined(STM32F401xB) || defined(STM32F401xC)
#include "stm32f4xx.h"
#include "stm32f401xc.h"
#elif defined(STM32F427xx)
#include "stm32f4xx.h"
#include "stm32f427xx.h" 
#else
#error "No code for current processor!"
#endif

#ifndef FLASH_KEY1
	#define FLASH_KEY1               0x45670123U
	#define FLASH_KEY2               0xCDEF89ABU
#endif

#ifndef IS_FLASH_ADDRESS
#define IS_FLASH_ADDRESS(ADDRESS) ((((ADDRESS) >= FLASH_BASE) && ((ADDRESS) <= FLASH_END)) || \
                                   (((ADDRESS) >= FLASH_OTP_BASE) && ((ADDRESS) <= FLASH_OTP_END)))
#endif

#ifndef FLASH_PSIZE_WORD
#define FLASH_PSIZE_WORD           0x00000200U
#endif

// Аппаратный модуль расчета CRC32, дескриптор
extern CRC_HandleTypeDef hcrc;

ModBusHoldingRegisters::ModBusHoldingRegisters()
:	IsFlashMemInit(false)
{	
	for (uint32_t i = 0; i < MOD_BUS_HOLDING_REGISTERS_COUNT; i++)
	{
		Registers[i] = 0xFFFF;
		RegistersMin[i] = 0;
		RegistersMax[i] = 0xFFFF;
		RegsAccess[i] = true;
		RegsPowerSave[i] = false;
	}
}

ModBusHoldingRegisters::~ModBusHoldingRegisters()
{
}

bool ModBusHoldingRegisters::WriteRegister(const uint16_t Addr, const uint16_t Register)
{
	// Если адрес в диапазоне
	if (Addr < MOD_BUS_HOLDING_REGISTERS_COUNT)
	{
		// Если разрешен доступ к регитсру
		if (RegsAccess[Addr])
		{
			// Если записываемое значение в разрешенном диапазоне
			if (Register >= RegistersMin[Addr] && Register <= RegistersMax[Addr])
				Registers[Addr] = Register;
			// Если записываемое значение меньше минимального
			else if (Register < RegistersMin[Addr])
				Registers[Addr] = RegistersMin[Addr];
			// Если записываемое значение больше максимального
			else if (Register > RegistersMax[Addr])
				Registers[Addr] = RegistersMax[Addr];
			return true;
		}
		else
			return false;
	}
	else
		return false;
}

bool ModBusHoldingRegisters::ReadRegister(const uint16_t Addr, uint16_t * const Register) const
{
	if (Addr < MOD_BUS_HOLDING_REGISTERS_COUNT)
	{
		*Register = Registers[Addr];
		return true;
	}
	else
		return false;
}

void ModBusHoldingRegisters::InitRegister(const uint16_t Addr, const uint16_t Value, 
								  const bool Access, const bool PowerSave,
								  const uint16_t Min, const uint16_t Max)
{
	if (Addr >= MOD_BUS_HOLDING_REGISTERS_COUNT)
		return;
	
	Registers[Addr] = Value;
	RegsAccess[Addr] = Access;
	RegsPowerSave[Addr] = PowerSave;
	RegistersMin[Addr] = Min;
	RegistersMax[Addr] = Max;
}

void ModBusHoldingRegisters::SetRegisterValue(const uint16_t Addr, const uint16_t Value)
{
	if (Addr >= MOD_BUS_HOLDING_REGISTERS_COUNT)
		return;
	
	if ( Registers[Addr] != Value )
		Registers[Addr] = Value;
}

void  ModBusHoldingRegisters::GetRegisterValue(const uint16_t Addr, uint16_t * const Value)
{
	if (Addr >= MOD_BUS_HOLDING_REGISTERS_COUNT)
		return;
	
	*Value = Registers[Addr];
}

//=============================================================================

uint8_t ModBusHoldingRegisters::InitFlashMem (const uint8_t sectorOneNum, const uint8_t sectorTwoNum, const uint16_t writeCyclesRegAddr)
{
	bool fSec1, fSec2;
	// Если инициализация уже была пройдена
	if (IsFlashMemInit)
		return ALREADY_INIT;
	
	#define KB	1024
	#if defined(STM32F401xB)
	SectorsCntx[0].BaseAddr = 0x08000000;
	SectorsCntx[0].Size = 16 * KB;
	SectorsCntx[1].BaseAddr = 0x08004000;
	SectorsCntx[1].Size = 16 * KB;
	SectorsCntx[2].BaseAddr = 0x08008000;
	SectorsCntx[2].Size = 16 * KB;
	SectorsCntx[3].BaseAddr = 0x0800C000;
	SectorsCntx[3].Size = 16 * KB;
	SectorsCntx[4].BaseAddr = 0x08010000;
	SectorsCntx[4].Size = 64 * KB;
	#elif defined(STM32F401xC)
	SectorsCntx[0].BaseAddr = 0x08000000;
	SectorsCntx[0].Size = 16 * KB;
	SectorsCntx[1].BaseAddr = 0x08004000;
	SectorsCntx[1].Size = 16 * KB;
	SectorsCntx[2].BaseAddr = 0x08008000;
	SectorsCntx[2].Size = 16 * KB;
	SectorsCntx[3].BaseAddr = 0x0800C000;
	SectorsCntx[3].Size = 16 * KB;
	SectorsCntx[4].BaseAddr = 0x08010000;
	SectorsCntx[4].Size = 64 * KB;
	SectorsCntx[5].BaseAddr = 0x08020000;
	SectorsCntx[5].Size = 128 * KB;
	#elif defined(STM32F427xx)
	SectorsCntx[0].BaseAddr = 0x08000000;
	SectorsCntx[0].Size = 16 * KB;
	SectorsCntx[1].BaseAddr = 0x08004000;
	SectorsCntx[1].Size = 16 * KB;
	SectorsCntx[2].BaseAddr = 0x08008000;
	SectorsCntx[2].Size = 16 * KB;
	SectorsCntx[3].BaseAddr = 0x0800C000;
	SectorsCntx[3].Size = 16 * KB;
	SectorsCntx[4].BaseAddr = 0x08010000;
	SectorsCntx[4].Size = 64 * KB;
	SectorsCntx[5].BaseAddr = 0x08020000;
	SectorsCntx[5].Size = 128 * KB;
	SectorsCntx[6].BaseAddr = 0x08040000;
	SectorsCntx[6].Size = 128 * KB;
	SectorsCntx[7].BaseAddr = 0x08060000;
	SectorsCntx[7].Size = 128 * KB;
	SectorsCntx[8].BaseAddr = 0x08080000;
	SectorsCntx[8].Size = 128 * KB;
	SectorsCntx[9].BaseAddr = 0x080A0000;
	SectorsCntx[9].Size = 128 * KB;
	SectorsCntx[10].BaseAddr = 0x080C0000;
	SectorsCntx[10].Size = 128 * KB;
	SectorsCntx[11].BaseAddr = 0x080E0000;
	SectorsCntx[11].Size = 128 * KB;
	SectorsCntx[12].BaseAddr = 0x08100000;
	SectorsCntx[12].Size = 16 * KB;
	SectorsCntx[13].BaseAddr = 0x08104000;
	SectorsCntx[13].Size = 16 * KB;
	SectorsCntx[14].BaseAddr = 0x08108000;
	SectorsCntx[14].Size = 16 * KB;
	SectorsCntx[15].BaseAddr = 0x0810C000;
	SectorsCntx[15].Size = 16 * KB;
	SectorsCntx[16].BaseAddr = 0x08110000;
	SectorsCntx[16].Size = 64 * KB;
	SectorsCntx[17].BaseAddr = 0x08120000;
	SectorsCntx[17].Size = 128 * KB;
	SectorsCntx[18].BaseAddr = 0x08140000;
	SectorsCntx[18].Size = 128 * KB;
	SectorsCntx[19].BaseAddr = 0x08160000;
	SectorsCntx[19].Size = 128 * KB;
	SectorsCntx[20].BaseAddr = 0x08180000;
	SectorsCntx[20].Size = 128 * KB;
	SectorsCntx[21].BaseAddr = 0x081A0000;
	SectorsCntx[21].Size = 128 * KB;
	SectorsCntx[22].BaseAddr = 0x081C0000;
	SectorsCntx[22].Size = 128 * KB;
	SectorsCntx[23].BaseAddr = 0x081E0000;
	SectorsCntx[23].Size = 128 * KB;
	#else
	#error "No code for current processor!"
	#endif
	#undef	KB
	// Если номера секторов за диапазоном доступных
	if (sectorOneNum >= SectorsAmount || sectorTwoNum >= SectorsAmount)
		return INPUT_DATA_OUT_OF_ORDER;
	
	// Сохранение номеров секторов
	Sector1Num = sectorOneNum;
	Sector2Num = sectorTwoNum;
	WriteCyclesNumRegAddr = writeCyclesRegAddr;
	ActiveSector = 0xFF;
	
	// Разблокировка памяти
	FlashUnLock();
	
	// Поиск файловой системы, выбор активного сектора
	//
	fSec1 = IsFormated(sectorOneNum);
	fSec2 = IsFormated(sectorTwoNum);
	// Если нет файловой системы и в первом и во втором секторе
	if (!fSec1 && !fSec2)
		// Затирание сектора, форматирование под файловую систему
		Format(sectorOneNum);
	// Если файловая система есть и в первом и во втором секторе
	else if (fSec1 && fSec2)
	{
		// Поиск активной файловой системы
		// Если оба сектора активны
		if (IsSectorActive(sectorOneNum) && IsSectorActive(sectorTwoNum))
		// Возможно если питание процессора пропадет когда старый сектор
		// еще не деактивирован, а новый уже активирован.
		{
			// Выбор сектора с большим количеством перезаписей
		}
		// Если активен сектор 1
		else if (IsSectorActive(sectorOneNum))
			ActiveSector = sectorOneNum;
		// Если активен сектор 2
		else if (IsSectorActive(sectorTwoNum))
			ActiveSector = sectorTwoNum;
		// Если ниодин сектор не активен
		else
			// Затирание сектора, форматирование под файловую систему
			Format(sectorOneNum);
	}
	// Если файловая система есть в первом секторе
	else if (fSec1 && !fSec2)
		ActiveSector = sectorOneNum;
	// Если файловая система есть в втором секторе
	else if (!fSec1 && fSec2)
		ActiveSector = sectorTwoNum;
	
	// Блокировка памяти
	FlashLock();
	
	IsFlashMemInit = true;
	return OK;
}

bool ModBusHoldingRegisters::SaveToFlash()
{
	uint8_t	freeSectorNum;		// номер свободного сектора
	uint32_t	writesCounter = 0;  // счетчик перезаписей flash памяти
	// Начальные адреса секторов в памяти
	uint32_t	activeSectorBase = SectorsCntx[ActiveSector].BaseAddr,
			freeSectorBase = NULL;
	uint16_t	regsCounter = 0;	// количество регистров, сохраненных в flash
	uint32_t	calcCRC;			// расчитанная CRC нового сектора
	
	if (!IsFlashMemInit)	return false;
	//Registers[WriteCyclesNumRegAddr] = ;
	// Поиск свободного сектора
	if (ActiveSector == Sector1Num)
		freeSectorNum = Sector2Num;
	else if (ActiveSector == Sector2Num)
		freeSectorNum = Sector1Num;
	else
		return false;
	freeSectorBase = SectorsCntx[freeSectorNum].BaseAddr;
	// Чтение счетчика перезаписей памяти
	if (!FlashReadWord(activeSectorBase + WriteCyclesShift, &writesCounter))
		return false;
	// Разблокировка памяти
	FlashUnLock();
	// Очистка и форматирование свободного сектора
	if (!FlashEraseSector(freeSectorNum))
		return false;
	//
	if (FlashWriteWord(freeSectorBase + IDshift, FsId) != this->OK)
	{
		// Блокировка памяти
		FlashLock();
		return false;
	}
	writesCounter++;
	Registers[WriteCyclesNumRegAddr] = writesCounter;
	if (FlashWriteWord(freeSectorBase + WriteCyclesShift, writesCounter) != this->OK)
	{
		// Блокировка памяти
		FlashLock();
		return false;
	}
	// Перебор всех ModBus регитсров и сохранение в flash тех, 
	// которые с соответствующим флагом
	for (uint16_t addr = 0; addr < MOD_BUS_HOLDING_REGISTERS_COUNT; addr++)
		if (RegsPowerSave[addr])
		{
			FlashWriteWord(freeSectorBase + BaseDataShift + (regsCounter * 4), (uint32_t)addr << 16 | Registers[addr]);
			regsCounter++;
		}
	// Сохранение количества записаных в flash регистров		
	if (FlashWriteWord(freeSectorBase + RegistersNumShift, regsCounter) != this->OK)
	{
		// Блокировка памяти
		FlashLock();
		return false;
	}	
	// Установка флага активности сектора
	if (FlashWriteWord(freeSectorBase + ActiveFlagShift, 1) != this->OK)
	{
		// Блокировка памяти
		FlashLock();
		return false;
	}
	// Расчет CRC сектора
	calcCRC = HAL_CRC_Calculate(&hcrc, (uint32_t*)(freeSectorBase + WriteCyclesShift + 1), (SectorsCntx[freeSectorNum].Size - WriteCyclesShift) / 4); 
	// Запись CRC сектора
	if (FlashWriteWord(freeSectorBase + CRCshift, calcCRC) != this->OK)
	{
		// Блокировка памяти
		FlashLock();
		return false;
	}
	// Снятие флага активности старого сектора
	FlashWriteWord(activeSectorBase + ActiveFlagShift, 0);
	// Блокировка памяти
	FlashLock();
	//
	ActiveSector = freeSectorNum;
	
	return true;
}

bool ModBusHoldingRegisters::LoadFromFlash()
{
	uint16_t	mbAddr,		// ModBus адрес регистра
			regData;		// содержимое регистра
	uint32_t	regsNum,		// количество регистров в flash памяти
			regRegord,     // запись из flash с информацией регисра.
						// Формат в комментариях к InitFlashMem()
			flashCycles;
	// проверка целосности активного сектора
	if (!IsFormated(ActiveSector))	return false;
	if (!IsSectorActive(ActiveSector))	return false;
	// Чтение количества хранящихся во flash регитсров
	if (!FlashReadWord(SectorsCntx[ActiveSector].BaseAddr + RegistersNumShift, &regsNum))
		return false;
	// Чтение количества перезаписей flash
	if (!FlashReadWord(SectorsCntx[ActiveSector].BaseAddr + WriteCyclesShift, &flashCycles))
		return false;
	Registers[WriteCyclesNumRegAddr] = flashCycles;
	
	// Перебор всех ModBus регитсров в flash и чтение из flash тех,
	// которые с соответствующим флагом
	for (uint32_t reg = SectorsCntx[ActiveSector].BaseAddr + BaseDataShift, counter = 0; 
		counter < regsNum;
		reg+=4, counter++)
	{
		// Чтение регистра из flash
		if (!FlashReadWord(reg, &regRegord))
			return false;
		// Извлечение ModBus адреса регистра
		mbAddr =  (uint16_t)(regRegord >> 16);
		// Извлечение данных регистра
		regData = (uint16_t)regRegord;
		// Если адрес считанного регистра в диапазоне допустимых и
		// считанный регистр должен был быть сохранен в flash
		if (mbAddr < MOD_BUS_HOLDING_REGISTERS_COUNT && RegsPowerSave[mbAddr])
		{
			if (regData < RegistersMin[mbAddr])
				Registers[mbAddr] = RegistersMin[mbAddr];	
			else if (regData > RegistersMax[mbAddr])
				Registers[mbAddr] = RegistersMax[mbAddr];	
			else
				Registers[mbAddr] = regData;
		}
	}
	
	return true;
}

bool ModBusHoldingRegisters::IsFlashLocked()
{
	return ((FLASH->CR & FLASH_CR_LOCK) != 0);
}

void ModBusHoldingRegisters::FlashLock()
{
	// Set the LOCK Bit to lock the FLASH Registers access
	FLASH->CR |= FLASH_CR_LOCK; 
}

void ModBusHoldingRegisters::FlashUnLock()
{
	IsFlashLocked();
	{
		// Authorize the FLASH Registers access
		FLASH->KEYR = FLASH_KEY1;
		FLASH->KEYR = FLASH_KEY2;
	}
}

bool ModBusHoldingRegisters::WaitEndOfOperation()
{
	uint32_t	cycle = 0;
	
	while (FLASH->SR & FLASH_SR_EOP)
		if (cycle++ >= WaitCycles)
			return false;

	return true;
}

bool ModBusHoldingRegisters::WaitWhileBusy()
{
	uint32_t	cycle = 0;
	
	while (FLASH->SR & FLASH_SR_BSY)
		if (cycle++ >= WaitCycles)
			return false;

	return true;
}

uint8_t ModBusHoldingRegisters::FlashWriteWord(const uint32_t addr, const uint32_t data)
{
	if (!WaitWhileBusy())
		return FLASH_WAIT_TIMEOUT;
	if (IsFlashLocked())
		return FLASH_LOCKED;
	
	// If the previous operation is completed, proceed to program the new data
	CLEAR_BIT(FLASH->CR, FLASH_CR_PSIZE);
	FLASH->CR |= FLASH_PSIZE_WORD;
	FLASH->CR |= FLASH_CR_PG;
	
	if (!WaitWhileBusy())
		return FLASH_WAIT_TIMEOUT;

	*(__IO uint32_t*)addr = data;
	
	//if (!WaitBhileBusy())
	//	return FLASH_WAIT_TIMEOUT;
	
	// If the program operation is completed, disable the PG Bit
	FLASH->CR &= (~FLASH_CR_PG);
	
	if (RedFlashModuleErrors())
		return OK;
	else
		return FLASH_MODULE_ERR;
}

bool ModBusHoldingRegisters::FlashReadWord(const uint32_t addr, uint32_t * const data)
{
	*data = (*(__IO uint32_t*)addr);
	return true;
}

bool ModBusHoldingRegisters::FlashEraseSector(const uint8_t sectorNum)
{
	uint8_t	snbMask = 0;
	if (sectorNum >= SectorsAmount)
		return false;
	
	if ((FLASH->SR & FLASH_SR_BSY) != 0)
		return false;
	
	#if defined(STM32F401xB) || defined(STM32F401xC)
	snbMask = sectorNum << FLASH_CR_SNB_Pos;
	#elif defined(STM32F427xx)
	if (sectorNum <= 11)
		snbMask = sectorNum << FLASH_CR_SNB_Pos;
	else if (sectorNum >= 12 && sectorNum <= 23)
		snbMask = ((sectorNum - 12) | 0x10) << FLASH_CR_SNB_Pos;
	else
		return false;
	#else
	#error "No code for current processor!"
	#endif
	
	if (FLASH->SR & FLASH_SR_EOP)
		FLASH->SR = FLASH_SR_EOP;
	
	// Активация очистки сектора и выбор сектора
	FLASH->CR |= FLASH_CR_SER | snbMask;
	// Запуск очистки выбранного сектора
	FLASH->CR |= FLASH_CR_STRT;
	
	while (FLASH->SR & FLASH_SR_BSY);
	
	FLASH->CR &= ~FLASH_CR_SER;
	FLASH->CR &= ~(0xF << FLASH_CR_SNB_Pos);
	
	if (RedFlashModuleErrors())
		return true;
	else
		return false;
}

bool ModBusHoldingRegisters::FlashMove(const uint32_t srcAddr, const uint32_t dstAddr)
{
	return false;
}

bool ModBusHoldingRegisters::IsFormated(const uint32_t sectorNum)
{
	uint32_t	fsID, rdCRC, calcCRC;
	// Чтение идентификатора ФС
	FlashReadWord(SectorsCntx[sectorNum].BaseAddr + IDshift, &fsID);
	// Проверка совпаденя идентификатора ФС
	if (fsID != FsId)
		return false;
	// Чтение CRC
	FlashReadWord(SectorsCntx[sectorNum].BaseAddr + CRCshift, &rdCRC);
	// Расчет CRC
	calcCRC = HAL_CRC_Calculate(&hcrc, (uint32_t*)(SectorsCntx[sectorNum].BaseAddr + WriteCyclesShift + 1), (SectorsCntx[sectorNum].Size - WriteCyclesShift) / 4); 
	// Проверка совпаденя контрольной суммы ФС
	if (calcCRC != rdCRC)
		return false;
	
	return true;
}

bool ModBusHoldingRegisters::Format(const uint8_t sectorNum)
{
	uint32_t	baseAddr = SectorsCntx[sectorNum].BaseAddr,
			calcCRC = 0,
			writesCounter = 1;	// Счетчик перезаписей памяти
	uint16_t	regsCounter = 0;
	
	// Очистка сектора
	if (!FlashEraseSector(sectorNum))
		return false;
	// Запись разметки ФС в сектор
	//
	if (FlashWriteWord(baseAddr + IDshift, FsId) != this->OK)
		return false;
	Registers[WriteCyclesNumRegAddr] = writesCounter;
	if (FlashWriteWord(baseAddr + WriteCyclesShift, writesCounter) != this->OK)
		return false;
	// Перебор всех ModBus регитсров и сохранение в flash тех, 
	// которые с соответствующим флагом
	for (uint16_t addr = 0; addr < MOD_BUS_HOLDING_REGISTERS_COUNT; addr++)
		if (RegsPowerSave[addr])
		{
			if (FlashWriteWord(baseAddr + BaseDataShift + (regsCounter * 4), (uint32_t)addr << 16 | Registers[addr]) != this->OK)
				return false;
			regsCounter++;
		}
	// Сохранение количества записаных в flash регистров		
	FlashWriteWord(baseAddr + RegistersNumShift, regsCounter);
	// Установка флага активности сектора
	if (FlashWriteWord(baseAddr + ActiveFlagShift, 1) != this->OK)
		return false;
	// Расчет CRC сектора
	calcCRC = HAL_CRC_Calculate(&hcrc, (uint32_t*)(baseAddr + WriteCyclesShift + 1), (SectorsCntx[sectorNum].Size - WriteCyclesShift) / 4); 
	// Запись CRC сектора
	if (FlashWriteWord(baseAddr + CRCshift, calcCRC) != this->OK)
		return false;

	return true;
}

bool ModBusHoldingRegisters::IsSectorActive(const uint8_t sectorNum)
{
	uint32_t	fActive;
	// Чтение флага активности
	FlashReadWord(SectorsCntx[sectorNum].BaseAddr + ActiveFlagShift, &fActive);
	
	return (fActive == 1);
}

bool ModBusHoldingRegisters::RedFlashModuleErrors()
{
	return true;
}