#include <RS485.hpp>

RS485::RS485(const HW_RS485 * const hw, const uint32_t rxBufSize)
: 	fHWinit(false),
	RXon(false),
	TXon(false),
	HW(*hw),
	RXbufSize(rxBufSize)
{
	pRXbuf = new uint8_t [RXbufSize];
	RXbufCounter = RXbufSize;
	
	HWinit();
	// настройка драйвера канала RS485 на прием
	SetTransceiver(RECEIVER_ON);
}      

RS485::~RS485()
{
	HWdeInit();
	//
	delete [] pRXbuf;
}

#ifdef STM32F4XX
void RS485::HWinit()
{
	GPIO_InitTypeDef 	GPIO_InitStructure;
	DMA_InitTypeDef 	DMA_InitStruct;
	
	GPIO_StructInit(&GPIO_InitStructure);
	DMA_StructInit(&DMA_InitStruct);
	
	if (fHWinit)	HWdeInit();
	
	fHWinit = false;
	
	// Enable PORTs GPIO clock
	RCC_AHB1PeriphClockCmd(HW.RX_RCC_AHB_x_Periph_GPIO | HW.TX_RCC_AHB_x_Periph_GPIO | HW.DR_RCC_AHB_x_Periph_GPIO, ENABLE);
	
	// включение тактирования альтернативных функций
	//RCC_APB2PeriphClockCmd(RCC_APB2ENR_AFIOEN, ENABLE);
	// Enable UART clock
	//
	if (HW.USARTn == USART1 || HW.USARTn == USART6)
		RCC_APB2PeriphClockCmd(HW.USARTn_RCC_APB_x_Periph, ENABLE);
	else
		RCC_APB1PeriphClockCmd(HW.USARTn_RCC_APB_x_Periph, ENABLE);
	// включение тактирования DMA
	RCC_AHB1PeriphClockCmd(HW.DMA_RCC_AHB_x_Periph_DMAx, ENABLE);
	
	// Connect PXx to USARTx_Tx
	GPIO_PinAFConfig(HW.TX_GPIOx, HW.TX_GPIO_PinSource_x, HW.GPIO_AF_USARTn);
	// Connect PXx to USARTx_Rx
	GPIO_PinAFConfig(HW.RX_GPIOx, HW.RX_GPIO_PinSource_x, HW.GPIO_AF_USARTn);
	
	// Configure USART Tx as alternate function 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Pin = HW.TX_GPIO_Pin_x;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(HW.TX_GPIOx, &GPIO_InitStructure);

	// Configure USART Rx as alternate function
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Pin = HW.RX_GPIO_Pin_x;
	GPIO_Init(HW.RX_GPIOx, &GPIO_InitStructure);

	// Configure driver pin
	GPIO_InitStructure.GPIO_Pin = HW.DR_GPIO_Pin_x;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_Init(HW.DR_GPIOx, &GPIO_InitStructure);

	// USART configuration
	USART_Init(HW.USARTn, &HW.USART_InitStruct);
	
	// настройка DMA для передачи данных
	DMA_InitStruct.DMA_Channel = HW.TX_DMA_Channel_x;
	DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&(HW.USARTn->DR);
	DMA_InitStruct.DMA_Memory0BaseAddr = 0;
	DMA_InitStruct.DMA_DIR = DMA_DIR_MemoryToPeripheral;
	DMA_InitStruct.DMA_BufferSize = 0;
	DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;
	DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
	DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
	DMA_InitStruct.DMA_Mode = DMA_Mode_Normal;
	DMA_InitStruct.DMA_Priority = HW.TX_RX_DMA_Priority;
	DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;
	//DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;
	//DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;  
	DMA_Init(HW.TX_DMAx_Stream_x, &DMA_InitStruct);
	
	// настройка DMA для приёма данных
	DMA_InitStruct.DMA_Channel = HW.RX_DMA_Channel_x;
	DMA_InitStruct.DMA_Memory0BaseAddr = (uint32_t)pRXbuf;
	DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralToMemory;
	DMA_InitStruct.DMA_BufferSize = RXbufSize; 
	DMA_Init(HW.RX_DMAx_Stream_x, &DMA_InitStruct);
	
	// Enable USART
	USART_Cmd(HW.USARTn, ENABLE);
	
	USART_DMACmd(HW.USARTn, USART_DMAReq_Tx | USART_DMAReq_Rx, ENABLE);
	DMA_Cmd(HW.RX_DMAx_Stream_x, ENABLE);
	
	fHWinit = true;		
}

void RS485::HWdeInit()
{
	GPIO_InitTypeDef 	GPIO_InitStructure;

	GPIO_StructInit(&GPIO_InitStructure);
	
	DMA_Cmd(HW.RX_DMAx_Stream_x, DISABLE);
	ResetReceiver();	
	DMA_Cmd(HW.TX_DMAx_Stream_x, DISABLE);
	ResetTransmitter();
	DMA_DeInit(HW.TX_DMAx_Stream_x);
	DMA_DeInit(HW.RX_DMAx_Stream_x);
	
	USART_DMACmd(HW.USARTn, USART_DMAReq_Tx | USART_DMAReq_Rx, DISABLE);
	USART_Cmd(HW.USARTn, DISABLE);
	USART_DeInit(HW.USARTn);
	
	// ПОРТЫ
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = HW.DR_GPIO_Pin_x | HW.RX_GPIO_Pin_x | HW.TX_GPIO_Pin_x;
	GPIO_Init(HW.TX_GPIOx, &GPIO_InitStructure);
	GPIO_Init(HW.RX_GPIOx, &GPIO_InitStructure);
	GPIO_Init(HW.DR_GPIOx, &GPIO_InitStructure);
	
	// выключение тактирования DMA
	RCC_AHB1PeriphClockCmd(HW.DMA_RCC_AHB_x_Periph_DMAx, DISABLE);
	// Disable UART clock
	//
	if (HW.USARTn == USART1 || HW.USARTn == USART6)
		RCC_APB2PeriphClockCmd(HW.USARTn_RCC_APB_x_Periph, DISABLE);
	else
		RCC_APB1PeriphClockCmd(HW.USARTn_RCC_APB_x_Periph, DISABLE);
	// Disable PORTs GPIO clock
	RCC_AHB1PeriphClockCmd(HW.RX_RCC_AHB_x_Periph_GPIO | HW.TX_RCC_AHB_x_Periph_GPIO | HW.DR_RCC_AHB_x_Periph_GPIO, DISABLE);
	
	fHWinit = false;
}
#endif	// def STM32F4XX

// управление драйвером канала RS485
void RS485::SetTransceiver(uint8_t State)
{
	if (!fHWinit)	return;
	
	if ((State == RECEIVER_ON || State == TRANSMITTER_ON) && !RXon && !TXon)
		// Enable USART
		USART_Cmd(HW.USARTn, ENABLE);	
	
	switch(State)
	{
	case RECEIVER_ON:		// включить приемник
		RXon = true;
		TXon = false;
		// настройка драйвер на прием
		GPIO_ResetBits(HW.DR_GPIOx, HW.DR_GPIO_Pin_x);			
		break;
	case TRANSMITTER_ON:	// включить передатчик
		RXon = false;
		TXon = true;
		// настройка драйвер на передачу
		GPIO_SetBits(HW.DR_GPIOx, HW.DR_GPIO_Pin_x);	
		break;
	case TRANSCEIVER_OFF:
		// настройка драйвера на прием
		GPIO_ResetBits(HW.DR_GPIOx, HW.DR_GPIO_Pin_x);
		// Disable USART
		USART_Cmd(HW.USARTn, DISABLE);
		//
		RXon = false;
		TXon = false;
		break;
	default:
		SetTransceiver(RECEIVER_ON);
	}
}

void RS485::BeginTransmit(const uint8_t * const pBuf, const uint32_t bufSize)
{
	if (!fHWinit)	return;
	
	// ожидание конца предидущей передачи
	//while (DMA_GetCmdStatus(HW.TX_DMAx_Stream_x) == ENABLE);
	// очистка флагов передатчика
	//DMA_ClearFlag(HW.TX_DMAx_Stream_x, HW.TX_DMA_FLAGSx);
	ResetTransmitter();
	
	SetTransceiver (TRANSMITTER_ON);
	
	// Write to DMAy Streamx NDTR register
	DMA_SetCurrDataCounter(HW.TX_DMAx_Stream_x, bufSize);
	// Write to DMAy Streamx M0AR
	DMA_MemoryTargetConfig(HW.TX_DMAx_Stream_x, (uint32_t)pBuf, DMA_Memory_0);
	//
	DMA_Cmd(HW.TX_DMAx_Stream_x, ENABLE);
}




void RS485::ResetReceiveBuf()
{
	if (!fHWinit)	return;
	
	DMA_Cmd(HW.RX_DMAx_Stream_x, DISABLE);
	ResetReceiver();
	//DMA_ClearFlag(HW.RX_DMAx_Stream_x, HW.RX_DMA_FLAG_TCIFx);
	DMA_GetCmdStatus(HW.RX_DMAx_Stream_x);
	DMA_SetCurrDataCounter(HW.RX_DMAx_Stream_x, RXbufSize);
	DMA_Cmd(HW.RX_DMAx_Stream_x, ENABLE);
	
}