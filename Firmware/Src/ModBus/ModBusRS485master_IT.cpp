#include "ModBusRS485master_IT.hpp"
#include "CRCtable.hpp"

ModBusRS485master::ModBusRS485master(const HW_RS485 * const hw, const uint16_t waitTimeMs)
	: RS485(hw, MAX_MOD_BUS_MSG_SIZE),
	MB(MAX_MOD_BUS_MSG_SIZE)
{	
	// установка времени ожидания передачи сообщения
	// так чтоб небыло выхода за диапазон
	if ((waitTimeMs == 0 || waitTimeMs > 0) && waitTimeMs <= 7)
		WaitTimeMs = 3 + TRANSMIT_WAIT_CYCLE;
	else
		WaitTimeMs = waitTimeMs - TRANSMIT_WAIT_CYCLE;
	
	Init();  
}

ModBusRS485master::~ModBusRS485master()
{
}

// настраивает ModBus
void ModBusRS485master::Init()
{
	MB.fInit = false;
	
	// установка флага обработки сообщения чтоб избежать обработки
	// несуществующего сообщения при запуске контролера
	MB.fMessageProcessed = true;
	MB.fRxComplete = false;
	MB.fTxComplete = false;
	MB.BufCurPos = 0;
	MB.DataSize = 0;
	
	MB.fInit = true;
}

//
bool ModBusRS485master::TXprocedure(void) 
{
	if (IsTransmitComplete())
	{
		ResetTransmitter();
		ResetReceiveBuf();
		SetTransceiver (RECEIVER_ON);
		
		return true;
	}
	else
		return false;
}

// 
void ModBusRS485master::RXprocedure(void) 
{
	// Если включен передатчик
	if (GetTransceiver() == TRANSMITTER_ON)
		return;
	
	// Сохранение длины принятых данных
	MB.BufCurPos = GetReceivedDataSize();
	
	MB.fRxComplete = false;
	if (MB.DataSize == MB.BufCurPos)
	{
		const uint8_t *pRXbuf = GetReceiveBuf((uint32_t*)&MB.DataSize);
		for (uint32_t i = 0; i < MB.DataSize; i++)
			MB.pBuf[i] = pRXbuf[i];
		ResetReceiveBuf();
		MB.BufCurPos = 0;
		MB.fRxComplete = true;
		MB.fMessageProcessed = false;
	}
	
	if (!IsReceiverOn())
	{
		HWdeInit();
		HWinit();
	}
}

void ModBusRS485master::BeginTransmitting(const uint16_t Count)
{
	uint16_t messageCRC;
	
	// запись CRC осообщения
	//
	messageCRC = CRC16(MB.pBuf, Count);
	MB.pBuf[Count] = messageCRC;
	MB.pBuf[Count+1] = messageCRC>>8;
	MB.DataSize = Count + 2;

	// включение передатчика
	RS485::SetTransceiver(RS485::TRANSMITTER_ON);
	// начало передачи
	RS485::BeginTransmit(MB.pBuf, MB.DataSize);
}

// расчет контрольной суммы CRC16 произвольного буффера
uint16_t ModBusRS485master::CRC16(const uint8_t * Buf, uint32_t Len)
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

// задача ModBus для цикла циклической многозадачности
uint8_t ModBusRS485master::Task()
{
	TXprocedure();
	RXprocedure();
	
	if (MB.fRxComplete == true &&			// 
		MB.fMessageProcessed == false)  	// и сообщение не обработано
		
	{                                       // то обработаем сообщение
		uint16_t	CRCm,  // CRCmessage
				CRCc;  // CRCcalculated
		
		// установка флага обработки сообщения
		MB.fMessageProcessed = true;
		
		// Если длина сообщения меньше самой короткой
		if (MB.DataSize < MIN_MSG_SIZE)	return MESSAGE_FAIL;
		
		// проверка на ошибки CRC
		//
		// считаем CRC принятого сообщения
		CRCm =	((uint16_t)MB.pBuf[MB.DataSize-1])<<8 | 
				MB.pBuf[MB.DataSize-2];	
		// расчитаем CRC сообщения
		CRCc = CRC16(MB.pBuf, MB.DataSize-2);
		// сравнение CRC
		if (CRCc != CRCm ||				// проверка CRC сообщения
		    MB.pBuf[0] != MB.SlaveAddr)	// проверка адреса в сообщении
		                                   // если CRC или адрес не совпадают
			return MESSAGE_FAIL;	     // вернем код ошибки
		
		if (MB.FuncCode == MB.pBuf[1])
			return MESSAGE_SECSEED;
		else if ((MB.FuncCode | 0x80) == MB.pBuf[1])
			return MESSAGE_WITH_ERROR;
		else
			return MESSAGE_FAIL;
		
	}
	else
		return NO_MESSAGE;                      // вернем "нет сообщения для обработки"
}

// чтение регистров хранения
uint8_t ModBusRS485master::ReadHoldingRegisters(const uint8_t slaveAddr, const uint16_t startAddr, const uint8_t count, uint16_t * const pBuf)
{
	uint32_t	time = TRANSMIT_WAIT_CYCLE;
	uint8_t	ret;
	
	MB.SlaveAddr = slaveAddr;
	MB.FuncCode = F03_READ_HOLDING_REGISTERS;
	
	// заполняем сообщение
	//
	MB.pBuf[0] = MB.SlaveAddr;
	MB.pBuf[1] = MB.FuncCode;
	MB.pBuf[2] = startAddr >> 8;
	MB.pBuf[3] = startAddr;
	MB.pBuf[4] = count >> 8;
	MB.pBuf[5] = count;
     
	// инициируем отправку сообщения
	BeginTransmitting(6);
	// Сохраняем длину ожидаемого ответа
	MB.DataSize = F03_BASE_SIZE + MOD_BUS_REGISTER_SIZE * count;
	
	/*
	while (time-- > 1)
		if (IsTransmitComplete())
		{
			ResetTransmitter();
			ResetReceiveBuf();
			SetTransceiver (RECEIVER_ON);
			break;
		}
		else
			DelayMs(1);
	
	// если ожидание передачи закончилось по таймауту и передача не состоялась
	if (time == 1)	
	{
		ResetTransmitter();
		ResetReceiveBuf();
		SetTransceiver (RECEIVER_ON);
		return F03_DONT_TRANSMIT_MSG;
	}
	*/
	// Ожидание окончания передачи сообщения
	while (time-- > 1)
		if (TXprocedure())
			break;
		else
			DelayMs(1);
	// если ожидание передачи закончилось по таймауту и передача не состоялась
	if (time == 1)	
	{
		ResetTransmitter();
		ResetReceiveBuf();
		SetTransceiver (RECEIVER_ON);
		return F03_DONT_TRANSMIT_MSG;
	}

	// добавление к времени второй половины максимального времени одидания
	time = WaitTimeMs - TRANSMIT_WAIT_CYCLE;
	
	// ожидаем приёма соосбщения
	while (time-- > 1)
	{
		ret = Task();
		if (ret == MESSAGE_SECSEED)
		{
			if (count == (MB.pBuf[2] / 2))
			{
				for (uint16_t i = 0, j = 3; i < count; i++, j+=2)
					pBuf[i] = MB.pBuf[j] << 8 | MB.pBuf[j + 1];
				
				return F03_OK;
			}
			else
				return F03_WRONG_RESPONSE_COUNT;
		}
		else if (ret == MESSAGE_WITH_ERROR)
		{
			pBuf[0] = MB.pBuf[2];
			return F03_MESSAGE_WITH_ERROR;
		}
		else if (ret == MESSAGE_FAIL)
			return F03_WRONG_RESPONSE;
		
		DelayMs(1);
	}
	return F03_TIMEOUT;	
}

uint8_t ModBusRS485master::EncapsulatedInterfaceTransportRTB(const uint8_t PCUaddr, uint8_t * const pBuf)
{
	uint32_t	time = TRANSMIT_WAIT_CYCLE;	// время ожидания
	uint8_t	ret;
	
	MB.SlaveAddr = PCUaddr;
	MB.FuncCode = F2B_ENCAPSULATED_INTERFACE_TRANSPORT;
	
	// заполняем сообщение
	//
	MB.pBuf[0] = MB.SlaveAddr;
	MB.pBuf[1] = MB.FuncCode;
	MB.pBuf[2] = pBuf[0];
	MB.pBuf[3] = pBuf[1];
     
	// инициируем отправку сообщения
	BeginTransmitting(4);
	// запись длины ожидаемого ответа
	MB.DataSize = F2B_RESPONSE_SIZE;	
	
	// оидание передачи запроса
	while (time-- > 1)
		if (IsTransmitComplete())
		{
			ResetTransmitter();
			ResetReceiveBuf();
			SetTransceiver (RECEIVER_ON);
			break;
		}
		else
			DelayMs(1);
	
	// если ожидание передачи закончилось по таймауту и передача не состоялась
	if (time == 1)	
	{
		ResetTransmitter();
		ResetReceiveBuf();
		SetTransceiver (RECEIVER_ON);
		return F2B_DONT_TRANSMIT_MSG;
	}
	
	// добавление к времени второй половины максимального времени одидания
	time = WaitTimeMs - TRANSMIT_WAIT_CYCLE;
	
	// ожидаем приёма ответа
	while (time-- > 1)
	{
		ret = Task();
		if (ret == MESSAGE_SECSEED)
		{
			for (uint8_t i = 0; i < MaxEITRTBbufSize; i++)
				pBuf[i] = MB.pBuf[2 + i];
			
			return F2B_OK;
		}
		else if (ret == MESSAGE_WITH_ERROR)
		{
			pBuf[0] = MB.pBuf[2];
			return F2B_MESSAGE_WITH_ERROR;
		}
		else if (ret == MESSAGE_FAIL)
			return F2B_WRONG_RESPONSE;
		
		DelayMs(1);
	}
	
	return F2B_TIMEOUT;
}

/*
// запись в регистры хранения
void ModBusRS485master::Func16_PresetMultipleRegisters()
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
void ModBusRS485master::Func17_ReadDeviceIdentifier()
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
*/