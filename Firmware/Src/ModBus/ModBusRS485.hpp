/*
Порядок работы с классом ModBusRS485.
1. Перед подключением директивой #include нужно обьявить пару констант.
	1.1 Выбрать способ хранения и обработки запросов к ModBus регистрам. 
	_SRAM_HOLDING_REGISTERS_ или  _EX_HOLDING_REGISTERS_
	1.2 Определить количество регистров MOD_BUS_HOLDING_REGISTERS_COUNT и 
	максимально количество регистров в запросе MOD_BUS_HOLDING_REGISTERS_LIMIT
		Эти настройки нужно прописать в файле "ModBusConf.hpp"
2. Перед использованием функций класса ModBusRS485 нужно проверить успешность инициализации:
	IsInit();
	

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
ModBusRS485 MBmaster(hw, 1);
delete hw;
		
*/

#ifndef _MOD_BUS_RS485_INCLUDED_
#define _MOD_BUS_RS485_INCLUDED_


#include "ModBusSlaveConf.hpp"

#if defined (USE_STDPERIPH_DRIVER)
#pragma message("RS485 class using SPL.")
#include "ModBusRS485master.hpp"
#include "ModBusRS485slave.hpp"
#elif defined (USE_HAL)
#pragma message("RS485 class using HAL and Interrapts.")
#include "ModBusRS485slave_IT.hpp"
#include "ModBusRS485master_IT.hpp"
#else
#error "Please use Std Peripheral Library (SPL) or Hardware Abstraction Level (HAL)!"
#endif

 
#endif	// _MOD_BUS_RS485_INCLUDED_
