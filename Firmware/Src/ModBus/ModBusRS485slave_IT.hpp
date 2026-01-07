/*
Порядок работы с классом ModBusRS485slave.
1. Перед подключением директивой #include нужно обьявить пару констант.
	1.1 Выбрать способ хранения и обработки запросов к ModBus регистрам. 
	_SRAM_HOLDING_REGISTERS_ или  _EX_HOLDING_REGISTERS_
	1.2 Определить количество регистров MOD_BUS_HOLDING_REGISTERS_COUNT и 
	максимально количество регистров в запросе MOD_BUS_HOLDING_REGISTERS_LIMIT
		Эти настройки нужно прописать в файле "ModBusSlaveConf.hpp"
2. Перед использованием функций класса ModBusRS485slave нужно проверить успешность инициализации:
	IsInit();
3. Вызывать Task() в цикле. Task обрабатывает сообщения.
	Приём и передача данных идет через DMA без использования прерываний.
	

Пример использования:
HW_RS485	*hw = new HW_RS485;
hw->USARTn = USART3;
hw->USARTn_RCC_APB_x_Periph = RCC_APB1Periph_USART3;
hw->GPIO_AF_USARTn = GPIO_AF_USART3;
// USAR TX port
hw->TX_GPIO_Pin_x = GPIO_Pin_8;
hw->TX_GPIOx = GPIOD;
hw->TX_RCC_AHB_x_Periph_GPIO = RCC_AHB1Periph_GPIOD;
hw->TX_GPIO_PinSource_x = GPIO_PinSource8;
// USART RX port
hw->RX_GPIO_Pin_x = GPIO_Pin_9;
hw->RX_GPIOx = GPIOD;
hw->RX_RCC_AHB_x_Periph_GPIO = RCC_AHB1Periph_GPIOD;
hw->RX_GPIO_PinSource_x = GPIO_PinSource9;
// Driver port
hw->DR_GPIO_Pin_x = GPIO_Pin_13;
hw->DR_GPIOx = GPIOD;
hw->DR_RCC_AHB_x_Periph_GPIO = RCC_AHB1Periph_GPIOD;
// DMA TX and RX chennels
hw->DMA_RCC_AHB_x_Periph_DMAx = RCC_AHB1Periph_DMA1;
hw->TX_DMA_Channel_x = DMA_Channel_4;
hw->TX_DMAx_Stream_x = DMA1_Stream3;
hw->TX_DMA_FLAGSx = DMA_FLAG_TCIF3 | DMA_FLAG_HTIF3 | DMA_FLAG_TEIF3 | DMA_FLAG_DMEIF3 | DMA_FLAG_FEIF3;
hw->TX_DMA_FLAG_TCIFx = DMA_FLAG_TCIF3;
hw->RX_DMA_Channel_x = DMA_Channel_4;
hw->RX_DMAx_Stream_x = DMA1_Stream1;
hw->RX_DMA_FLAGSx = DMA_FLAG_TCIF1 | DMA_FLAG_HTIF1 | DMA_FLAG_TEIF1 | DMA_FLAG_DMEIF1 | DMA_FLAG_FEIF1;
hw->RX_DMA_FLAG_TCIFx = DMA_FLAG_TCIF1;
//
hw->USART_InitStruct.USART_BaudRate = 115200;
hw->USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
hw->USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
hw->USART_InitStruct.USART_Parity = USART_Parity_No;
hw->USART_InitStruct.USART_StopBits = USART_StopBits_1;
hw->USART_InitStruct.USART_WordLength = USART_WordLength_8b;
ModBusRS485slave MBmaster(hw, 1);
delete hw;

while (true)
{
	if (MBmaster.Task() == MBmaster.NO_MESSAGE)
		vTaskDelay(1 / portTICK_RATE_MS);
}
		
*/

#ifndef _MOD_BUS_RS485_SLAVE_INCLUDED_
#define _MOD_BUS_RS485_SLAVE_INCLUDED_

#include "RS485_HAL_IT.hpp"
#include "ModBusSlaveConf.hpp"

// Запись в код программы версии данной библиотеки
// расшифровка версии: {версия ModBus}.{версия RS485}.{версия TMR}
__root const char ModBusSlaveVersionSTR [] = "ModBus slave library version 6.4.2 (for STM32 ARM Cortex M4) 09.12.2016";
// также коды версий записаны в константах LibVer для каждой из подбиблиотек
// ========================================================================= //


// *** Определение места хранения регистров хранения ModBus
//#define _SRAM_HOLDING_REGISTERS_
//#define _EX_HOLDING_REGISTERS_
//
// _SRAM_HOLDING_REGISTERS_ - использовать регистры ModBus которые будут расположены в памяти данных контроллера
// _EX_HOLDING_REGISTERS_ - использовать регистры хранимые в другом месте
//		В этом случае такие регистры обьявляются вне этой библиотеки,
//		а для обеспечения работы данной библиотеки нужно определить функции
//        inline bool ModBusRS485slave::ReadHoldingRegisterEx(uint16_t Addr, uint16_t *Register); - чтение регистра
//        inline bool ModBusRS485slave::WriteHoldingRegisterEx(uint16_t Addr, uint16_t Register); - запись регистра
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
struct ModBusSlaveContext
{
public:
	ModBusSlaveContext() 
	:	RXbufSize(MOD_BUS_HOLDING_REGISTERS_LIMIT*2+9),
		TXbufSize(MOD_BUS_HOLDING_REGISTERS_LIMIT*2+9)
	{
		RXbuf = new uint8_t [RXbufSize];
		TXbuf = RXbuf;
	}
	~ModBusSlaveContext() {
		delete [] RXbuf;
	}
public:
	bool 		fInit;	// флаг инициализации (true - инициализировано)
	uint8_t 		DevAddr;
	
	// Буфер для принятых посылок ModBus
	// (максимальная длина Preset Multiple Regs сообщения - 259 bytes)
	const uint16_t	RXbufSize;
	uint8_t		*RXbuf;
	uint16_t		RXdataSize;
	// Буфер для передаваемых посылок ModBus
	//
	const uint16_t	TXbufSize;
	uint8_t		*TXbuf;
};


// реализация подчиненного сети ModBus RTU
//
class ModBusRS485slave : public RS485
{
public:
	explicit ModBusRS485slave(const HW_RS485 * const hw, const uint8_t MBAddr);
	~ModBusRS485slave();
	
public:
	static const uint8_t 	LibVer = 6;	// версия данного класса
	const uint16_t			SN;			// серийный номер
	const uint16_t			ID;  		// идентификатор контроллера		  

	// задача ModBus для цикла циклической многозадачности
	//
	enum {
		MESSAGE_SECSEED,		// сообщение обработано
		ADDR_MISMATCH,			// несовпадает адрес подчиненного
		ERR_MESSAGE_TOO_SHORT,	// принятый буфер короче самой короткой посылки
		ERR_CRC_MISMATCH,		// несовпадение CRC опсылки
		ERR_ILLEGAL_FUNCTION,	// необрабатываемая функция в посылке
		ERR_MESSAGE_FAIL,		// ошибка обработки сообщения
		NO_MESSAGE			// нет сообщения для обработки
	};
	uint8_t Task();

	#ifdef _EX_HOLDING_REGISTERS_			// если определено "расширеные регистры"
									// то для манипуляции с регистрами ModBus
									// используются следующие функции
	// чтение регистра хранения ModBus
	// true - успешно
	// false - ошибка
	virtual bool ReadHoldingRegisterEx(const uint16_t Addr, uint16_t * const Register) const;
	// запись ргистра хранения ModBus
	// true - успешно
	// false - ошибка
	virtual bool WriteHoldingRegisterEx(const uint16_t Addr, const uint16_t Register);
	#endif	// def _EX_HOLDING_REGISTERS_
	
	inline uint8_t GetMBaddr () const {
		return MB.DevAddr;
	}

protected: // разрешение классу-родителю использование следующих функций
	// настраивает ModBus
	void Init();
	inline bool IsInit() const {
		return MB.fInit;
	}
	
private:
	/*
	enum {
		MIN_MSG_LEN = 4		// длина самого короткого сообщения ModBus, байт
	};
	*/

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
	//
	#ifdef _SRAM_HOLDING_REGISTERS_
	uint16_t ModBusHoldingRegisters[MOD_BUS_HOLDING_REGISTERS_COUNT];
	#endif

	ModBusSlaveContext MB;      		// контекст ModBus
	
private:
	// сброс буфера ModBus
	inline void ResetModBusBuffer() {
		//MB.RXbufCurPos = 0;		// сброс адреса
		MB.RXdataSize = 0;
	}

	// проверяет флаг окончания передачи и 
	// включает приёмник, когда передача завершена
	//void TXprocedure(void);

	// проверяет буфер приёмника, фиксирует приём сообщения,
	// выставляет флаг окончания приёма
	void RXprocedure(void);

	// Начинает передачу сообщения из буфера ModBus
	// передается записаное в Count количество байт + 2 байта CRC16.
	void BeginTransmitting(const uint16_t Count);

	// расчет контрольной суммы CRC16 произвольного буффера
	// возвращает контрольную сумму
	// последовательность байт: HiLo
	uint16_t CRC16(const uint8_t * Buf,		// указатель на буфер 
				uint32_t Len);      		// длина буфера в байтах

	// дополняет сообщение в буффере ModBus кодом ошибки и отправляет
	void TransmitError(const uint8_t ErrCode);

	// чтение регистра хранения ModBus
	// true - успешно
	// false - ошибка
	inline bool ReadHoldingRegister(const uint16_t Addr, uint16_t * const Register) const {
		#ifdef _SRAM_HOLDING_REGISTERS_
		if (Addr < MOD_BUS_HOLDING_REGISTERS_COUNT)
		{
			*Register = ModBusHoldingRegisters[Addr];
			return true;
		}
		else
			return false;
		#endif
		#ifdef _EX_HOLDING_REGISTERS_
		return ReadHoldingRegisterEx(Addr, Register);
		#endif
	}
	// запись ргистра хранения ModBus
	// true - успешно
	// false - ошибка
	inline bool WriteHoldingRegister(const uint16_t Addr, const uint16_t Register) {
		#ifdef _SRAM_HOLDING_REGISTERS_
		if (Addr < MOD_BUS_HOLDING_REGISTERS_COUNT)
		{
			ModBusHoldingRegisters[Addr] = Register;
			return true;
		}
		else
			return false;
		#endif
		#ifdef _EX_HOLDING_REGISTERS_
		return WriteHoldingRegisterEx(Addr, Register);
		#endif
	}

	// ModBus функции
	//
	// обрабатывают сообщение формируют и отправляют ответ
	void Func03_ReadHoldingRegisters();			// чтение регистров хранения
	void Func16_PresetMultipleRegisters();			// запись в регистры хранения
	void Func17_ReadDeviceIdentifier();			// чтение идентификатора устройства
	virtual void Func43_EncapsulatedInterfaceTransport();
};
// ##############################################################################################################################################//
 
#endif	// _MOD_BUS_RS485_SLAVE_INCLUDED_
