#include "ModBusRS485slave_IT.hpp"
#include "CRCtable.hpp"

ModBusRS485slave::ModBusRS485slave(const HW_RS485 * const hw, const uint8_t MBAddr)
	: RS485(hw, MOD_BUS_HOLDING_REGISTERS_LIMIT * 2 + 9),
	SN(PRODUCT_SERIAL_NUMBER),
	ID(MOD_BUS_CONTROLLER_ID)
{	
	// запись ModBus адреса
	MB.DevAddr = MBAddr;
	
	#ifdef _SRAM_HOLDING_REGISTERS_
	// очистка ModBus регистров
	for (uint32_t i = 0; i < MOD_BUS_HOLDING_REGISTERS_COUNT; i++)
		ModBusHoldingRegisters[i] = 0;
	#endif
	
	Init();  
}

ModBusRS485slave::~ModBusRS485slave()
{
}

// настраивает ModBus
void ModBusRS485slave::Init()
{
	MB.fInit = false;
	
	// установка флага обработки сообщения чтоб избежать обработки
	// несуществующего сообщения при запуске контролера
	//MB.fMessageProcessed = true;
	//MB.fRxComplete = false;
	//MB.fTxComplete = false;
	//MB.RXbufCurPos = 0;
	MB.RXdataSize = 0;
	//MB.TXdataSize = 0;
	
	MB.fInit = true;
}

void DeInit()
{
}

/*
void ModBusRS485slave::TXprocedure(void) 
{
	if (IsTransmitComplete())
	{
		ResetTransmitter();
		SetTransceiver (RECEIVER_ON);
	}
}
*/

// 
void ModBusRS485slave::RXprocedure(void) 
{
	uint32_t	size;
	
	GetReceiveBuf(MB.RXbuf, &size);
	MB.RXdataSize = size;
	//MB.RXbufCurPos = 0;
	//MB.fRxComplete = true;
	//MB.fMessageProcessed = false;
}

void ModBusRS485slave::BeginTransmitting(const uint16_t Count)
{
	uint16_t messageCRC;
	
	// запись CRC осообщения
	//
	messageCRC = CRC16(MB.TXbuf, Count);
	MB.TXbuf[Count] = messageCRC;
	MB.TXbuf[Count+1] = messageCRC>>8;
	//MB.TXdataSize = Count + 2;

	// включение передатчика
	//RS485::SetTransceiver(RS485::TRANSMITTER_ON);
//WriteHoldingRegister(22, T1end - T1start);
//WriteHoldingRegister(23, HAL_GetTick() - T2);
//WriteHoldingRegister(24, T3end - T3start);
	// начало передачи
	//RS485::BeginTransmit(MB.TXbuf, MB.TXdataSize);
	RS485::BeginTransmit(MB.TXbuf, Count + 2);
}

// расчет контрольной суммы CRC16 произвольного буффера
uint16_t ModBusRS485slave::CRC16(const uint8_t * Buf, uint32_t Len)
{
	uint8_t uchCRCHi = 0xFF; 	// high byte of CRC initialized
	uint8_t uchCRCLo = 0xFF; 	// low byte of CRC initialized
	unsigned uIndex ; 				// will index into CRC lookup table
	
	while (Len--) 			// pass through message buffer
	{
		uIndex = uchCRCLo ^ *Buf++ ; 	// calculate the CRC
		uchCRCLo = uchCRCHi ^ auchCRCHi[uIndex] ;
		uchCRCHi = auchCRCLo[uIndex] ;
	}
	
	return (uchCRCHi << 8 | uchCRCLo) ;
}

// дополняет сообщение в буффере ModBus кодом ошибки и отправляет
void ModBusRS485slave::TransmitError(uint8_t ErrCode)
{
	// модификация кода функции для сообщения об ошибке
	MB.TXbuf[1] = MB.RXbuf[1] | 1<<7;
	// запись кода ошибки
	MB.TXbuf[2] = ErrCode;
	// инициация отправки сообщения
	BeginTransmitting(3);
}

// задача ModBus для цикла циклической многозадачности
uint8_t ModBusRS485slave::Task()
{
	if (IsRXcomplete())
	{
		uint16_t	CRCm,  // CRCmessage
				CRCc;  // CRCcalculated
		
		RXprocedure();
		
		if (MB.RXdataSize < 4)
		{
			//HAL_GetTick();
			return ERR_MESSAGE_TOO_SHORT;
		}
//T2 = HAL_GetTick();		
		// установка флага обработки сообщения
		//MB.fMessageProcessed = true;
		
		// считаем CRC принятого сообщения
		CRCm = ((uint16_t)MB.RXbuf[MB.RXdataSize-1])<<8 | 
			  MB.RXbuf[MB.RXdataSize-2];		
		// расчитаем CRC сообщения
		CRCc = CRC16(MB.RXbuf, MB.RXdataSize-2);

		// проверка на ошибки CRC
		if (CRCc != CRCm)				// проверка CRC сообщения
		                                   // если CRC или адрес не совпадают
			return ERR_CRC_MISMATCH;	     // вернем код ошибки
		
		// Если запрос широковещтельный и функция 43
		if (MB.RXbuf[0] == 0 && MB.RXbuf[1] == 43)
		{
			Func43_EncapsulatedInterfaceTransport();
			SetTransceiver (RECEIVER_ON);
			return MESSAGE_SECSEED; // возвращаем код "сообщение обработано"
		}
		
		// проверка на соответствие адреса подчиненного
		if (MB.RXbuf[0] != MB.DevAddr)
			return ADDR_MISMATCH;
		
		// обработка функции сообщения
		switch(MB.RXbuf[1])
		{
		case 3:
			Func03_ReadHoldingRegisters();
			break;
		case 16:
			Func16_PresetMultipleRegisters();
			break;
		case 17:
			Func17_ReadDeviceIdentifier();
			break;
		case 43:
			Func43_EncapsulatedInterfaceTransport();
			break;
		default:
			TransmitError(ILLEGAL_FUNCTION_ERR);	// отправка ошибки
			return ERR_ILLEGAL_FUNCTION;
		}
		return MESSAGE_SECSEED;      // возвращаем код "сообщение обработано"
	}
	else
		return NO_MESSAGE;           // вернем "нет сообщения для обработки"
}

// чтение регистров хранения
void ModBusRS485slave::Func03_ReadHoldingRegisters()
{
	uint16_t   	BeginAddr,	// адрес начала чтения
				Count,		// количество регистров для чтения
				Register,		// регистр
			 	i;

	// считываем адрес начала чтения регистров
	BeginAddr = (uint16_t)MB.RXbuf[2]<<8 | MB.RXbuf[3];
	// считываем количество регистров
	Count = (uint16_t)MB.RXbuf[4]<<8 | MB.RXbuf[5];
	// проверка на ошибки
	//
	if (Count > MOD_BUS_HOLDING_REGISTERS_LIMIT ||				// если количество регистров больше разрешенного или
		BeginAddr > (MOD_BUS_HOLDING_REGISTERS_COUNT-1) ||   		// адрес больше адреса последнего регистра или
		MB.RXdataSize < 8 ||                          			// длина сообщения меньше минимальной или
		(BeginAddr+Count) > MOD_BUS_HOLDING_REGISTERS_COUNT)		// диапазон чтения вне диапазона существующих регистров
	{                                                                // то отправим сообщение с кодом ошибки
		TransmitError(ILLEGAL_DATA_ADDRESS);
		return;
	}

	// побайтовое чтение регистров и запись их в буфер
	//
	for(MB.TXbuf[2] = 0, i = 3; i < Count*2+3; MB.TXbuf[2]+=2, i+=2, BeginAddr++)
	{
		// чтение регистра с проверкой ошибки
		if(ReadHoldingRegister(BeginAddr, &Register) == true)           // если чтение успешно,
		{                                                               // то запишем в буфер считаный регистр
			MB.TXbuf[i] = Register>>8;
			MB.TXbuf[i+1] = Register;
		}
		else										              // иначе
		{	                                        			    // отправим сообщение с ошибкой
			TransmitError(MEMORY_PARITY_ERROR);
			return;
		}
	}
	
	// инициируем отправку сообщения
	BeginTransmitting(i);
}

// запись в регистры хранения
void ModBusRS485slave::Func16_PresetMultipleRegisters()
{
	uint16_t   	BeginAddr,	// адрес начала записи
				Count,		// количество регистров для записи
				Register,		// регистр
				i, Counter;

	// считываем адрес начала записи регистров
	BeginAddr = (uint16_t)MB.RXbuf[2]<<8;
	BeginAddr |= MB.RXbuf[3];
	// считываем количество регистров
	Count = (uint16_t)MB.RXbuf[4]<<8;
	Count |= MB.RXbuf[5];
	// считаем счетчик байт
	Counter = MB.RXbuf[6];
	// проверка на ошибки
	//
	if (Count > MOD_BUS_HOLDING_REGISTERS_LIMIT |					// если количество регистров больше разрешенного или
		BeginAddr > (MOD_BUS_HOLDING_REGISTERS_COUNT-1) |   	  		// адрес больше адреса последнего регистра или
		MB.RXdataSize < 11 |                          	 			// длина сообщения меньше минимальной или
		(BeginAddr+Count) > MOD_BUS_HOLDING_REGISTERS_COUNT |			// диапазон записи вне диапазона существующих регистров, или
		Counter != (Count*2))								 	// значение счетчика не соответствует значению количества регистров
	{                                                                 	// то отправим сообщение с кодом ошибки
		TransmitError(ILLEGAL_DATA_ADDRESS);
		return;
	}

	// побайтовая запись регистров
	//
	for(i = 7; i < Count*2+7; i+=2, BeginAddr++, Counter-=2)
	{
		// извлечение регистра из буфера
		Register = (uint16_t)MB.RXbuf[i]<<8;
		Register |= MB.RXbuf[i+1];
		// запись регистра с проверкой ошибки
		if(WriteHoldingRegister(BeginAddr, Register) == false)		// если чтение провалено
		{	                                        			// отправим сообщение с ошибкой
			TransmitError(MEMORY_PARITY_ERROR);
			return;
		}
		if(Counter == 0)                                            // если счетчик байт уже достиг нуля,
														// а запись продолжается
		{                                                           // то отправим сообщение с кодом ошибки
			TransmitError(ILLEGAL_DATA_ADDRESS);
			return;
		}
	}
	// инициируем отправку сообщения
	BeginTransmitting(6);
}

// чтение идентификатора устройства
void ModBusRS485slave::Func17_ReadDeviceIdentifier()
{
	MB.TXbuf[2] = 5;
	MB.TXbuf[3] = 253;
	MB.TXbuf[4] = 0xFF;
	MB.TXbuf[5] = (uint8_t)(ID >> 8);
	MB.TXbuf[6] = (uint8_t)ID;
	MB.TXbuf[7] = (uint8_t)(SN>>8);
	MB.TXbuf[8] = (uint8_t)SN;
	// инициируем отправку сообщения
	BeginTransmitting(8);
}