/*
Порядок работы с классом ModBusRS485.
1. Перед подключением директивой #include нужно обьявить пару констант.
	1.1 Выбрать способ хранения и обработки запросов к ModBus регистрам. 
	_SRAM_HOLDING_REGISTERS_ или  _EX_HOLDING_REGISTERS_
	1.2 Определить количество регистров MOD_BUS_HOLDING_REGISTERS_COUNT и 
	максимально количество регистров в запросе MOD_BUS_HOLDING_REGISTERS_LIMIT
2. Перед использованием функций класса ModBusRS485 нужно проверить успешность инициализации:
	IsInit();
*/

#ifndef _MOD_BUS_RS485_MASTER_INCLUDED_
#define _MOD_BUS_RS485_MASTER_INCLUDED_

#include "RS485_HAL_IT.hpp"
//#include "ModBusRS485.hpp"
#include "ModBusConf.hpp"

// Запись в код программы версии данной библиотеки
// расшифровка версии: {версия ModBus}.{версия RS485}.{версия TMR}
__root const char ModBusMasterVersionSTR [] = "ModBus master library version 1.0.0 (for STM32 ARM Cortex M4) 13.09.2016";
// также коды версий записаны в констатнтах LibVer для каждой из подбиблиотек

// ========================================================================= //

// *** Определение места хранения регистров хранения ModBus
//#define _SRAM_HOLDING_REGISTERS_
//#define _EX_HOLDING_REGISTERS_
//
// _SRAM_HOLDING_REGISTERS_ - использовать регистры ModBus которые будут расположены в памяти данных контроллера
// _EX_HOLDING_REGISTERS_ - использовать регистры хранимые в другом месте
//		В этом случае такие регистры обьявляются вне этой библиотеки,
//		а для обеспечения работы данной библиотеки нужно определить функции
//        inline bool ModBusRS485::ReadHoldingRegisterEx(uint16_t Addr, uint16_t *Register); - чтение регистра
//        inline bool ModBusRS485::WriteHoldingRegisterEx(uint16_t Addr, uint16_t Register); - запись регистра
//		Они обьявлены ниже.
//		Еще раз: нужно написать тело каждой функции вне этого файла.
#if !defined (_SRAM_HOLDING_REGISTERS_) && !defined (_EX_HOLDING_REGISTERS_)
	#error "Please define ModBus registers befor using this library!"
#endif
	
#if defined (_SRAM_HOLDING_REGISTERS_)
	// настройки количества регистров ModBus
	//
	//#define MOD_BUS_HOLDING_REGISTERS_COUNT 32767	// колество ModBus регистров в памяти
											// (MOD_BUS_HOLDING_REGISTERS_COUNT-1)-адрес последнего регистра
	//#define MOD_BUS_HOLDING_REGISTERS_LIMIT 16     	// максимальное количество регистров в запросе
											// при чтении(записи) - не более 125
                                                		// не может быть больше чем количество ModBus регистров
	#if !defined (MOD_BUS_HOLDING_REGISTERS_COUNT) || !defined (MOD_BUS_HOLDING_REGISTERS_LIMIT)
		#error "Please define Holding registers count and Holding registers limit!"
	#endif
	#if (MOD_BUS_HOLDING_REGISTERS_LIMIT > MOD_BUS_HOLDING_REGISTERS_COUNT)
		#error "Holding registers count can not be lager then Holding registers limit!"
	#endif
#endif	// def _SRAM_HOLDING_REGISTERS_


// весь контекст ModBus
//
struct ModBusMasterContext
{
public:
	ModBusMasterContext(const  uint32_t bufSize) 
	:	BufSize(bufSize)
	{
		pBuf = new uint8_t [BufSize];
	}
	~ModBusMasterContext() {
		delete [] pBuf;
	}
public:
	bool 		fTxComplete;         // флаг окончания передачи
	bool			fRxComplete;		 // флаг окончания приёма
	bool 		fMessageProcessed;   // флаг обработки сообщения
	bool 		fInit;			 // флаг инициализации (true - инициализировано)
	
	uint8_t		SlaveAddr;
	uint8_t		FuncCode;
	
	// Буфер для посылок ModBus
	// (максимальная длина Preset Multiple Regs сообщения - 259 bytes)
	const uint32_t	BufSize;
	uint8_t		*pBuf;
	uint32_t		BufCurPos;  	 	// адрес обращения к буферу
	uint32_t		DataSize;
};


//
//
class ModBusRS485master : public RS485//private RS485
{
public:
	explicit ModBusRS485master(const HW_RS485 * const hw, const uint16_t waitTimeMs = 7);
	virtual ~ModBusRS485master();
	
public:
	static const uint8_t 	LibVer = 1;	// версия данного класса
	// настраивает ModBus
	//
	void Init();
	void DeInit();
	inline bool IsInit() const {
		return MB.fInit;
	}
	
	// ModBus функции
	//
	enum {
		F03_OK,
		// не удалось передать запрос
		F03_DONT_TRANSMIT_MSG,
		// в сообщении находится код ошибки подчиненного устройства
		// код ошибки записывается в первый байт буфера (pBuf[0])
		F03_MESSAGE_WITH_ERROR,
		// ошибка в формате ответа (CRC или длина меньше минимальной 
		// или не совпадает адрес подчиненного или код функции)
		F03_WRONG_RESPONSE,
		// неверна длина данных в ответе
		F03_WRONG_RESPONSE_COUNT,
		// истекло время ожидания, ответ не получен
		F03_TIMEOUT
	};
	uint8_t ReadHoldingRegisters(const uint8_t slaveAddr, const uint16_t startAddr, const uint8_t count, uint16_t * const pBuf);		// чтение регистров хранения
	//void Func16_PresetMultipleRegisters();		// запись в регистры хранения
	//void Func17_ReadDeviceIdentifier();		// чтение идентификатора устройства
		
	// Реализация протокола реального времени инкапсулированного в ModBus
	// PCUaddr: адрес БСК
	// pBuf: в первых 2х байтах нужно передать целевые коды состояний для СК 1 .. 8 (по 2 бита на СК)
	//	    при успешном выполнении, в этом буфере вернется тело ответного сообщения от БСК
	//	    при возврате кода F2B_MESSAGE_WITH_ERROR в первом байте (pBuf[0]) находится код ошибки подчиненного из принятого сообщения
	// функция возвращает коды:
	enum {
		F2B_OK,
		// не удалось передать запрос
		F2B_DONT_TRANSMIT_MSG,
		// пришел ответ от подчиненного с вложеной ошибкой
		F2B_MESSAGE_WITH_ERROR,
		// ошибка в ответе
		F2B_WRONG_RESPONSE,
		// истекло время ожидания, ответ не получен
		F2B_TIMEOUT
	};
	static const uint8_t MaxEITRTBbufSize = 10;
	uint8_t EncapsulatedInterfaceTransportRTB(const uint8_t PCUaddr, uint8_t * const pBuf);
	
	virtual void DelayMs(uint32_t TimeMs) const;
	
private:
	enum {
		// размер регистра ModBus, байт
		MOD_BUS_REGISTER_SIZE = 2,
		//
		MAX_MOD_BUS_MSG_SIZE = 259,
		// длина самого короткого сообщения ModBus, байт
		MIN_MSG_SIZE = 4,
		// Количнство циклов ожидания передачи сообщения
		TRANSMIT_WAIT_CYCLE = 4,
		// ReadHoldingRegisters
		// Код функции
		F03_READ_HOLDING_REGISTERS = 0x03,
		// длина константной части ответа функции ReadHoldingRegisters, байт
		F03_BASE_SIZE = 5,
		//
		// EncapsulatedInterfaceTransport
		// Код функции
		F2B_ENCAPSULATED_INTERFACE_TRANSPORT = 0x2B,
		//
		F2B_REQUEST_SIZE = 6,
		F2B_RESPONSE_SIZE = 14,
		//
		F2B_MEI_CANOPEN = 0x0D,
		F2B_MEI_GET_DEV_INFO = 0x0E
		//
	};

	// коды ошибок для ModBus функций
	//
	enum {
		ILLEGAL_FUNCTION_ERR = 1,	// Принятый код функции не может быть обработан на подчиненном
		ILLEGAL_DATA_ADDRESS = 2,	// Адрес данных указанный в запросе не доступен данному подчиненному.
		ILLEGAL_DATA_VALUE = 3,		// Величина содержащаяся в поле данных запроса является не допустимой
								// величиной для подчиненного.
		NEGATIVE_ACKNOWLEDGE = 7,	// Подчиненный не может выполнить программную функцию, принятую в запросе.
								// Этот код возвращается для неудачного программного запроса, использующего
								// функции с номерами 13 или 14. Главный должен запросить диагностическую
								// информацию или информацию обошибках с подчиненного.
		MEMORY_PARITY_ERROR = 8		// Подчиненный пытается читать расширенную память, но обнаружил ошибку
								// паритета. Главный может повторить запрос, но обычно в таких случаях
								// требуется ремонт.
	};

	uint32_t			WaitTimeMs;
	ModBusMasterContext	MB;      		// контекст ModBus
	
private:
	// сброс буфера ModBus
	inline void ResetModBusBuffer() {
		MB.BufCurPos = 0;		// сброс адреса
		MB.DataSize = 0;
	}
	
	// задача ModBus для цикла циклической многозадачности
	//
	enum {
		MESSAGE_SECSEED,		// сообщение обработано
		MESSAGE_WITH_ERROR,      // в сообщении находится код ошибки подчиненного устройства
		MESSAGE_FAIL,			// ошибка обработки сообщения
		NO_MESSAGE			// нет сообщения для обработки
	};
	uint8_t Task();

	//
	bool TXprocedure(void);

	// 
	void RXprocedure(void);

	// Начать передачу сообщения из буфера TX ModBus.
	// передается записаное в Count количество байт + 2 байта CRC16.
	inline void BeginTransmitting(const uint16_t Count);

	// расчет контрольной суммы CRC16 произвольного буффера
	// возвращает контрольную сумму; последовательность байт: HiLo
	uint16_t CRC16(const uint8_t * Buf,		// указатель на буфер 
				uint32_t Len);      		// длина буфера в байтах
};
// ##############################################################################################################################################//
 
#endif	// _MOD_BUS_RS485_MASTER_INCLUDED_
