/*
дописать обработку номеров UART - HWinit( ... );
дописать деструктор
*/

/*
Порядок работы с библиотекой.
1. Заполнить структуру HW_RS485 данными о используемом UART, DMA и настройками 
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
	hw->TX_RX_DMA_Priority = DMA_Priority_VeryHigh;
	//
	hw->USART_InitStruct.USART_BaudRate = 230400;//  9600
	hw->USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	hw->USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	hw->USART_InitStruct.USART_Parity = USART_Parity_No;
	hw->USART_InitStruct.USART_StopBits = USART_StopBits_1;
	hw->USART_InitStruct.USART_WordLength = USART_WordLength_8b;

2. Передать структуру в клас RS485
	RS485	ifRS485(hw, 1024);
	delete hw;
*/

#ifndef _RS485_SPL_INCLUDED_
#define _RS485_SPL_INCLUDED_

// подключение кода
//
#ifdef STM32F4XX
#include "stm32f4xx.h"
#include "stm32f4xx_dma.h"
#include "stm32f4xx_usart.h"
#endif

#include <math.h>

#define MAX_WAIT_CYCLE (0xFFFF-1)

//typedef unsigned char byte;

// структура привязки интерфейса RS485 к конткретному USART и DMA
struct HW_RS485
{
public:
	HW_RS485() {
		TX_RX_DMA_Priority = DMA_Priority_Low;
	}
	// расшифровка названия переменных:
	// n - номер USART
	// x - любое доступное для данного процессора число, 
	// 	  в каждом названии переменной может быть разное
	//
	// USART
	USART_TypeDef *	USARTn;
	uint32_t			USARTn_RCC_APB_x_Periph;
	uint8_t			GPIO_AF_USARTn;
	// USAR TX port
	uint16_t			TX_GPIO_Pin_x;
	GPIO_TypeDef *		TX_GPIOx;
	uint32_t			TX_RCC_AHB_x_Periph_GPIO;
	uint8_t			TX_GPIO_PinSource_x;
	// USART RX port
	uint16_t			RX_GPIO_Pin_x;
	GPIO_TypeDef *		RX_GPIOx;
	uint32_t			RX_RCC_AHB_x_Periph_GPIO;
	uint8_t			RX_GPIO_PinSource_x;
	// Driver port
	uint16_t			DR_GPIO_Pin_x;
	GPIO_TypeDef *		DR_GPIOx;
	uint32_t			DR_RCC_AHB_x_Periph_GPIO;
	// DMA TX and RX chennels
	uint32_t			DMA_RCC_AHB_x_Periph_DMAx;
	uint32_t			TX_DMA_Channel_x;
	DMA_Stream_TypeDef *TX_DMAx_Stream_x;
	uint32_t            TX_DMA_FLAGSx;	// флаги DMA требующие очистки перед седуюшей транзакцией по DMA
	uint32_t            TX_DMA_FLAG_TCIFx;
	uint32_t			RX_DMA_Channel_x;
	DMA_Stream_TypeDef *RX_DMAx_Stream_x;
	uint32_t            RX_DMA_FLAGSx;	// флаги DMA требующие очистки перед седуюшей транзакцией по DMA
	uint32_t            RX_DMA_FLAG_TCIFx;
	uint32_t			TX_RX_DMA_Priority;	// DMA приоритет каналов TX и RX
	// USART settings
	USART_InitTypeDef 	USART_InitStruct;
	
};

//
//
class RS485
{
public:
	// конструктор
	// hw: указатель на структуру настроек
	// rxBufSize: размер приемного буфера
	explicit RS485(const HW_RS485 * const hw, const uint32_t rxBufSize);
	~RS485();
	
public:
	// аппаратная настройка UART интерфейса
	void HWinit();
	void HWdeInit();
	//	
	inline bool IsHWinit() const {
		return fHWinit;
	}
	//
	// команды управления драйвером канала RS485
	enum{
		RECEIVER_ON = 0,
		TRANSMITTER_ON = 1,
		TRANSCEIVER_OFF = 2
	};
	// управление драйвером канала RS485
	void SetTransceiver(uint8_t State);
	inline uint8_t GetTransceiver() {
		if (RXon && !TXon)
			return RECEIVER_ON;
		else if (!RXon && TXon)
			return TRANSMITTER_ON;
		else if (!RXon && !TXon)
			return TRANSCEIVER_OFF;
		else
		{
			SetTransceiver(RECEIVER_ON);
			return RECEIVER_ON; 
		}
	}
	
	
	// Управление передатчиком
	//
	void BeginTransmit(const uint8_t * const pBuf, const uint32_t bufSize);
	//
	inline bool IsTransmitComplete() const {
		bool flagStatus = (DMA_GetFlagStatus(HW.TX_DMAx_Stream_x, HW.TX_DMA_FLAG_TCIFx) == SET);
		if (flagStatus)
			DMA_ClearFlag(HW.TX_DMAx_Stream_x, HW.TX_DMA_FLAG_TCIFx);
		return flagStatus;
	}
	inline bool IsTransmitterOn() const {
		return (DMA_GetCmdStatus(HW.TX_DMAx_Stream_x) == ENABLE);
	}
	//
	inline void ResetTransmitter() {
		uint32_t counter = 0;
		while (DMA_GetCmdStatus(HW.TX_DMAx_Stream_x) == ENABLE && counter < MAX_WAIT_CYCLE)
			counter++;
		// очистка флагов передатчика
		DMA_ClearFlag(HW.TX_DMAx_Stream_x, HW.TX_DMA_FLAGSx);
	}
	
	// Управление приёмником
	//
     inline const uint8_t * GetReceiveBuf(uint32_t * const size) const {
		*size = GetReceivedDataSize();
		return pRXbuf;
	}
	//
	inline uint32_t GetReceivedDataSize() const {
		return RXbufSize - DMA_GetCurrDataCounter(HW.RX_DMAx_Stream_x);
	}
	//
	inline bool IsReceiveComplete() const {
		bool flagStatus = DMA_GetFlagStatus(HW.RX_DMAx_Stream_x, HW.RX_DMA_FLAG_TCIFx) == SET;
		if (flagStatus)
			DMA_ClearFlag(HW.RX_DMAx_Stream_x, HW.RX_DMA_FLAG_TCIFx);
		return flagStatus;
	}
	//
	inline bool IsReceiverOn() const {
		return (DMA_GetCmdStatus(HW.RX_DMAx_Stream_x) == ENABLE);
	}
	//
	inline void ResetReceiver() {
		uint32_t counter = 0;
		while (DMA_GetCmdStatus(HW.RX_DMAx_Stream_x) == ENABLE && counter < MAX_WAIT_CYCLE)
			counter++;
		// очистка флагов передатчика
		DMA_ClearFlag(HW.RX_DMAx_Stream_x, HW.RX_DMA_FLAGSx);
	}
	//
	void ResetReceiveBuf();
	
public:
	static const uint8_t LibVer = 3;
	
protected:
	// настройки интерфейсов
	//
	// структура регистров конторллера и нстроек USART
	HW_RS485			HW;
	// Буфер принятых данных
	//
	uint8_t			*pRXbuf;
	const uint32_t		RXbufSize;
	uint32_t			RXbufCounter;
	// флаги
	//
	// флаг аппаратной настройки UART интерфейса (true - настроен)
	bool				fHWinit;
	bool				RXon;
	bool				TXon;

};

#endif	// _RS485_SPL_INCLUDED_
