#include "RS485_HAL_IT.hpp"

/*
uint32_t	T1start;
uint32_t	T1end;
uint32_t	T3start;
uint32_t	T3end;
uint32_t T2;	// для замера интервала времни
*/
extern DMA_HandleTypeDef hdma_usart1_tx;

RS485::RS485(const HW_RS485 * const hw, const uint32_t rxBufSize)
: 	fHWinit(false),
	RXon(false),
	TXon(false),
	TXcomlete(true),
	HW(*hw),
	// Установка констант для текущего процессора
	#ifdef STM32F401
		//DMArxStream(DMA2_Stream2),
		//DMArxChannel(DMA_CHANNEL_4),
		//DMArxIRQn(DMA2_Stream2_IRQn),
		DMAtxStream(DMA2_Stream7),
		DMAtxChannel(DMA_CHANNEL_4),
		DMAtxIRQn(DMA2_Stream7_IRQn),
		USARTtx_IRQn(USART1_IRQn),
		hDMAtx(hdma_usart1_tx),
		PreemptPriority(1)
	#elif
		#error "Class RS485 not defined for current processor."
	#endif
	//RXbufSize(rxBufSize),
{
	#ifdef CATCHING_ERRORS
	ERR_SOURCE = CONSTRUCTOR;
	ERR_CODE = ERR_NO;
	ERR_EXTEND = 0;
	#endif	// CATCHING_ERRORS
	
	// Присвоение указателей на структуры потоков DMA cтруктуре контекста UART
	//__HAL_LINKDMA(&hUART,hdmarx,hDMArx);
	__HAL_LINKDMA(&hUART,hdmatx,hDMAtx);
	//
	
	ResetCounter = 0;
	UART_NoiseErrorCounter = 0;
	UART_FrameErrorCounter = 0;
	UART_OverRunErrorCounter = 0;
	
	// Выделение памяти под приёмный буфер
	hUART.pRxBuffPtr = new uint8_t [rxBufSize];
	hUART.RxXferSize = rxBufSize;
		
	// Расчет временного интервала в 3,5 байта при данной скорости интерфейса
	TimeSeparator_ns = (uint32_t)(1000000.0 * 11.0 * 3.5) / HW.Baudrate;
	
	// Инициализация RS485
	HWinit();
	// настройка драйвера канала RS485 на прием
	SetTransceiver(RECEIVER_ON);
}      

RS485::~RS485()
{
	HWdeInit();
	//
	//delete [] pRXbuf;
	delete [] hUART.pRxBuffPtr;
}

bool RS485::HWinit()
{			
	GPIO_InitTypeDef GPIO_InitStruct;
	
	fHWinit = false;
	#ifdef CATCHING_ERRORS
	ERR_SOURCE = HW_INIT;
	ERR_CODE = ERR_NO;
	#endif	// CATCHING_ERRORS
	
	// Включение тактирования GPIO
	if (!GPIO_CLK_ENABLE(HW.DR_GPIOx))
		return false;
	if (!GPIO_CLK_ENABLE(HW.RX_GPIOx))
		return false;
	if (!GPIO_CLK_ENABLE(HW.TX_GPIOx))
		return false;   
  
	// Запись конфигурации UART порта для RS485 в глобальную структуру-дескриптор порта
	hUART.Instance        = HW.USARTn;
	hUART.Init.BaudRate   = HW.Baudrate;
	hUART.Init.WordLength = UART_WORDLENGTH_8B;
	hUART.Init.StopBits   = HW.StopBits;
	hUART.Init.Parity     = UART_PARITY_NONE;
	hUART.Init.HwFlowCtl  = UART_HWCONTROL_NONE;
	hUART.Init.Mode       = UART_MODE_TX_RX;
	hUART.Init.OverSampling = UART_OVERSAMPLING_8;
	// Освобождение модуля USART
	if(HAL_UART_DeInit(&hUART) != HAL_OK)	// Если не удалось освободить
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_HW_DEINIT;
		#endif	// CATCHING_ERRORS
		return false; 
	}  

	// =======================================================================
	// НИЗКОУРОВНЕВЫЕ НАСТРОЙКИ
	//
	// Allocate lock resource and initialize it
	hUART.Lock = HAL_UNLOCKED;
	// Включение тактирования модуля USART
	if (!USART_CLK_ENABLE(HW.USARTn))
		return false;
#ifdef STM32F401
	// DMA controller clock enable
	if (HW.USARTn == USART1 || HW.USARTn == USART6)
		__HAL_RCC_DMA2_CLK_ENABLE();
	else if (HW.USARTn == USART2)
		__HAL_RCC_DMA1_CLK_ENABLE();
	else
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_HW_INIT_1;
		#endif	// CATCHING_ERRORS
		return false; 
	}
	
#else
#error "Function HWinit() not defined for current pcossor. #1"
#endif
	// Настройка пинов GPIO
	// Настройка пина управления драйвером интерфейса RS485
	GPIO_InitStruct.Pin = HW.DR_GPIO_Pin_x;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_GPIO_Init(HW.DR_GPIOx, &GPIO_InitStruct);	// инициализация пина
	RXon = true;
	// Настройка пинов RX и TX на альтернативные функции
	GPIO_InitStruct.Pin = HW.RX_GPIO_Pin_x;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	// Настройка альтернативной функции в зависимости от номера пина и UARTа
#ifdef STM32F401
	if (HW.USARTn == USART1 && HW.RX_GPIO_Pin_x == GPIO_PIN_10 && HW.TX_GPIO_Pin_x == GPIO_PIN_9)
		GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
	else if (HW.USARTn == USART1 && HW.RX_GPIO_Pin_x == GPIO_PIN_7 && HW.TX_GPIO_Pin_x == GPIO_PIN_6)
		GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
// =========================================================================== дописать присвоение альтернативных функций
	//else if (USARTx == USART2 && )
	//	GPIO_InitStruct.Alternate = 
	//else if (USARTx == USART6 && )
	//	GPIO_InitStruct.Alternate = 
// ======================================================================================================================
	else
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_HW_INIT_2;
		#endif	// CATCHING_ERRORS
		return false; 
	}
#else
#error "Function HWinit() not defined for current pcossor. #2"
#endif
	HAL_GPIO_Init(HW.RX_GPIOx, &GPIO_InitStruct);
	GPIO_InitStruct.Pin = HW.TX_GPIO_Pin_x;
	HAL_GPIO_Init(HW.TX_GPIOx, &GPIO_InitStruct);
	// Peripheral interrupt init
	//HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
	//HAL_NVIC_EnableIRQ(USART1_IRQn);
	
	// Настройка DMA
	// DMA приёмника
	/*
	hUART.hdmarx->Instance = DMArxStream;
	hUART.hdmarx->Init.Channel = DMArxChannel;
	hUART.hdmarx->Init.Direction = DMA_PERIPH_TO_MEMORY;
	hUART.hdmarx->Init.PeriphInc = DMA_PINC_DISABLE;
	hUART.hdmarx->Init.MemInc = DMA_MINC_ENABLE;
	hUART.hdmarx->Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	hUART.hdmarx->Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
	hUART.hdmarx->Init.Mode = DMA_NORMAL;
	hUART.hdmarx->Init.Priority = HW.DMApriority;
	hUART.hdmarx->Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	if (HAL_DMA_Init(hUART.hdmarx) != HAL_OK)
	{
		ERR_CODE = ERR_HW_INIT_3;
		return false;
	}
	*/
	// DMA передатчика
	hUART.hdmatx->Instance = DMAtxStream;
	hUART.hdmatx->Init.Channel = DMAtxChannel;
	hUART.hdmatx->Init.Direction = DMA_MEMORY_TO_PERIPH;
	hUART.hdmatx->Init.PeriphInc = DMA_PINC_DISABLE;
	hUART.hdmatx->Init.MemInc = DMA_MINC_ENABLE;
	hUART.hdmatx->Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	hUART.hdmatx->Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
	hUART.hdmatx->Init.Mode = DMA_NORMAL;
	hUART.hdmatx->Init.Priority = HW.DMApriority;
	hUART.hdmatx->Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	if (HAL_DMA_Init(hUART.hdmatx) != HAL_OK)
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_HW_INIT_4;
		#endif	// CATCHING_ERRORS
		return false;
	}
	// Прерывания DMA
	// DMA2_Stream2_IRQn interrupt configuration
	//HAL_NVIC_SetPriority(DMArxIRQn, PreemptPriority, 0);
	//HAL_NVIC_EnableIRQ(DMArxIRQn);
	// DMA2_Stream7_IRQn interrupt configuration
	HAL_NVIC_SetPriority(DMAtxIRQn, PreemptPriority, 0);
	HAL_NVIC_EnableIRQ(DMAtxIRQn);
	// =======================================================================

	
	hUART.gState = HAL_UART_STATE_BUSY;
	// Disable the peripheral
	__HAL_UART_DISABLE(&hUART);
	// Set the UART Communication parameters 
	UART_SetConfig(&hUART);
	// In asynchronous mode, the following bits must be kept cleared: 
	//- LINEN, CLKEN, LBDIE bits in the USART_CR2 register,
	CLEAR_BIT(hUART.Instance->CR2, (USART_CR2_LINEN | USART_CR2_CLKEN | USART_CR2_LBDIE));
	//- SCEN, HDSEL, IREN, CTSIE, EIE  bits in the USART_CR3 register.
	CLEAR_BIT(hUART.Instance->CR3, (USART_CR3_SCEN | USART_CR3_HDSEL | USART_CR3_IREN | USART_CR3_CTSIE | USART_CR3_EIE));
	//- биты разрешения прерываний
	CLEAR_BIT(hUART.Instance->CR1, (USART_CR1_IDLEIE | USART_CR1_TCIE | USART_CR1_RXNEIE | USART_CR1_TXEIE | USART_CR1_PEIE));
	// Enable the peripheral
	__HAL_UART_ENABLE(&hUART);
	// Очистка бит события для предотвращения внеочередного прерывания
	CLEAR_BIT(hUART.Instance->SR, (USART_SR_TC | USART_SR_TXE));

	// Initialize the UART state
	hUART.ErrorCode = HAL_UART_ERROR_NONE;
	hUART.gState= HAL_UART_STATE_READY;
	hUART.RxState= HAL_UART_STATE_READY;

	fHWinit = true;
	return true;		
}

void RS485::HWdeInit()
{
	#ifdef CATCHING_ERRORS
	ERR_SOURCE = HW_DEINIT;
	ERR_CODE = ERR_NO;
	#endif	// CATCHING_ERRORS
	
	GPIO_InitTypeDef GPIO_InitStruct;

	// Деактивация DMA и USART
	#ifdef CATCHING_ERRORS
	//if (HAL_DMA_DeInit(hUART.hdmarx) != HAL_OK)
	//	ERR_CODE = ERR_HW_DEINIT_1;
	if (HAL_DMA_DeInit(hUART.hdmatx) != HAL_OK)
		ERR_CODE = ERR_HW_DEINIT_2;
	if (HAL_UART_DeInit(&hUART) != HAL_OK)
		ERR_CODE = ERR_HW_DEINIT_3;
	#else
	//HAL_DMA_DeInit(hUART.hdmarx);
	HAL_DMA_DeInit(hUART.hdmatx);
	HAL_UART_DeInit(&hUART);
	#endif
	
	// Выключение тактирования USART
	USART_CLK_DISABLE(HW.USARTn);
	
	// Настройка пинов GPIO на вход
	GPIO_InitStruct.Pin = HW.DR_GPIO_Pin_x;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	HAL_GPIO_Init(HW.DR_GPIOx, &GPIO_InitStruct);
	GPIO_InitStruct.Pin = HW.RX_GPIO_Pin_x;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	HAL_GPIO_Init(HW.RX_GPIOx, &GPIO_InitStruct);
	GPIO_InitStruct.Pin = HW.TX_GPIO_Pin_x;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	HAL_GPIO_Init(HW.TX_GPIOx, &GPIO_InitStruct);
	
	fHWinit = false;
}

bool RS485::Enable() 
{
	uint32_t counter = 0;
	
	// Если UART и DMA успешно инициализированы и таймер инициализирован
	if (fHWinit && OPtmr.IsInit())
	{
		// Запуск тестовой прогонки таймера
		OPtmr.Enable();
		// Ожидание тестового прерывания таймера
		while (!OPtmr.IsInitConfirm() && ++counter < MAX_WAIT_CYCLE);
		// Если прерывания так и не дождались
		if (counter >= MAX_WAIT_CYCLE)
			return false;
		else
		{
			// USART interrapt configuration
			HAL_NVIC_SetPriority(USARTtx_IRQn, PreemptPriority, 1);
			HAL_NVIC_EnableIRQ(USARTtx_IRQn);
			return true;
		}
	}
	else
		return false;
}

bool RS485::ResetIfSett(const uint32_t Baudrate, const uint32_t StopBits)
{
	if (Baudrate <= 921600 && Baudrate >= 9600)
		HW.Baudrate = Baudrate;
	else 
		return false;
	
	if (StopBits == UART_STOPBITS_1 || StopBits == UART_STOPBITS_2)
		HW.StopBits = StopBits;
	else
		return false;
	
	// Расчет временного интервала в 3,5 байта при данной скорости интерфейса
	TimeSeparator_ns = (uint32_t)(1000000.0 * 11.0 * 3.5) / HW.Baudrate;
	
	return Reset();
}

bool RS485::USART_CLK_ENABLE(USART_TypeDef *USARTx)
{
#ifdef STM32F401
	if (USARTx == USART1)
		__HAL_RCC_USART1_CLK_ENABLE();
	else if (USARTx == USART2)
		__HAL_RCC_USART2_CLK_ENABLE();
	else if (USARTx == USART6)
		__HAL_RCC_USART6_CLK_ENABLE();
	else
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_INVALID_USART;
		#endif	// CATCHING_ERRORS
		return false;
	}
	return true;
#elif
#error "Function USART_CLK_ENABLE(USART_TypeDef *USARTx) not defined for current processor."
#endif
}

bool RS485::USART_CLK_DISABLE(USART_TypeDef *USARTx)
{
#ifdef STM32F401
	if (USARTx == USART1)
		__HAL_RCC_USART1_CLK_DISABLE();
	else if (USARTx == USART2)
		__HAL_RCC_USART2_CLK_DISABLE();
	else if (USARTx == USART6)
		__HAL_RCC_USART6_CLK_DISABLE();
	else
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_INVALID_USART;
		#endif	// CATCHING_ERRORS
		return false;
	}
	return true;
#elif
#error "Function USART_CLK_DISABLE(USART_TypeDef *USARTx) not defined for current processor."
#endif
}

bool RS485::GPIO_CLK_ENABLE(GPIO_TypeDef *GPIOx)
{
#ifdef STM32F427
	if (GPIOx == GPIOA)
		__HAL_RCC_GPIOA_CLK_ENABLE();
	else if (GPIOx == GPIOB)
		__HAL_RCC_GPIOB_CLK_ENABLE();
	else if (GPIOx == GPIOC)
		__HAL_RCC_GPIOC_CLK_ENABLE();
	else if (GPIOx == GPIOD)
		__HAL_RCC_GPIOD_CLK_ENABLE();
	else if (GPIOx == GPIOE)
		__HAL_RCC_GPIOE_CLK_ENABLE();
	else if (GPIOx == GPIOF)
		__HAL_RCC_GPIOF_CLK_ENABLE();
	else if (GPIOx == GPIOG)
		__HAL_RCC_GPIOG_CLK_ENABLE();
	else if (GPIOx == GPIOH)
		__HAL_RCC_GPIOH_CLK_ENABLE();
	else if (GPIOx == GPIOI)
		__HAL_RCC_GPIOI_CLK_ENABLE();
	else
	{
		ERR_CODE = ERR_INVALID_GPIO;
		return false;
	}
	return true;
#elif defined (STM32F401)
	if (GPIOx == GPIOA)
		__HAL_RCC_GPIOA_CLK_ENABLE();
	else if (GPIOx == GPIOB)
		__HAL_RCC_GPIOB_CLK_ENABLE();
	else if (GPIOx == GPIOC)
		__HAL_RCC_GPIOC_CLK_ENABLE();
	else if (GPIOx == GPIOD)
		__HAL_RCC_GPIOD_CLK_ENABLE();
	else if (GPIOx == GPIOE)
		__HAL_RCC_GPIOE_CLK_ENABLE();
	else if (GPIOx == GPIOH)
		__HAL_RCC_GPIOH_CLK_ENABLE();
	else
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_INVALID_GPIO;
		#endif	// CATCHING_ERRORS
		return false;
	}
	return true;
#elif
#error "Function GPIO_CLK_ENABLE(GPIO_TypeDef *GPIOx) not defined for current pcossor."
#endif
/*
#pragma diag_suppress=Pe111
	return false;
#pragma diag_default=Pe111
*/
}

void RS485::UART_SetConfig(UART_HandleTypeDef *huart)
{
  uint32_t tmpreg = 0x00U;
  
  /* Check the parameters */
  assert_param(IS_UART_BAUDRATE(huart->Init.BaudRate));
  assert_param(IS_UART_STOPBITS(huart->Init.StopBits));
  assert_param(IS_UART_PARITY(huart->Init.Parity));
  assert_param(IS_UART_MODE(huart->Init.Mode));

  /*-------------------------- USART CR2 Configuration -----------------------*/
  tmpreg = huart->Instance->CR2;

  /* Clear STOP[13:12] bits */
  tmpreg &= (uint32_t)~((uint32_t)USART_CR2_STOP);

  /* Configure the UART Stop Bits: Set STOP[13:12] bits according to huart->Init.StopBits value */
  tmpreg |= (uint32_t)huart->Init.StopBits;
  
  /* Write to USART CR2 */
  WRITE_REG(huart->Instance->CR2, (uint32_t)tmpreg);

  /*-------------------------- USART CR1 Configuration -----------------------*/
  tmpreg = huart->Instance->CR1;

  /* Clear M, PCE, PS, TE and RE bits */
  tmpreg &= (uint32_t)~((uint32_t)(USART_CR1_M | USART_CR1_PCE | USART_CR1_PS | USART_CR1_TE | \
                                   USART_CR1_RE | USART_CR1_OVER8));

  /* Configure the UART Word Length, Parity and mode: 
     Set the M bits according to huart->Init.WordLength value 
     Set PCE and PS bits according to huart->Init.Parity value
     Set TE and RE bits according to huart->Init.Mode value
     Set OVER8 bit according to huart->Init.OverSampling value */
  tmpreg |= (uint32_t)huart->Init.WordLength | huart->Init.Parity | huart->Init.Mode | huart->Init.OverSampling;
  
  /* Write to USART CR1 */
  WRITE_REG(huart->Instance->CR1, (uint32_t)tmpreg);
  
  /*-------------------------- USART CR3 Configuration -----------------------*/  
  tmpreg = huart->Instance->CR3;
  
  /* Clear CTSE and RTSE bits */
  tmpreg &= (uint32_t)~((uint32_t)(USART_CR3_RTSE | USART_CR3_CTSE));
  
  /* Configure the UART HFC: Set CTSE and RTSE bits according to huart->Init.HwFlowCtl value */
  tmpreg |= huart->Init.HwFlowCtl;
  
  /* Write to USART CR3 */
  WRITE_REG(huart->Instance->CR3, (uint32_t)tmpreg);
  
  /* Check the Over Sampling */
  if(huart->Init.OverSampling == UART_OVERSAMPLING_8)
  {
    /*-------------------------- USART BRR Configuration ---------------------*/
    if((huart->Instance == USART1) || (huart->Instance == USART6))
    {
      huart->Instance->BRR = UART_BRR_SAMPLING8(HAL_RCC_GetPCLK2Freq(), huart->Init.BaudRate);
    }
    else
    {
      huart->Instance->BRR = UART_BRR_SAMPLING8(HAL_RCC_GetPCLK1Freq(), huart->Init.BaudRate);
    }
  }
  else
  {
    /*-------------------------- USART BRR Configuration ---------------------*/
    if((huart->Instance == USART1) || (huart->Instance == USART6))
    {
      huart->Instance->BRR = UART_BRR_SAMPLING16(HAL_RCC_GetPCLK2Freq(), huart->Init.BaudRate);
    }
    else
    {
      huart->Instance->BRR = UART_BRR_SAMPLING16(HAL_RCC_GetPCLK1Freq(), huart->Init.BaudRate);
    }
  }
}

bool RS485::Reset()
{
	bool ret;
	
	ResetCounter++;
	
	HWdeInit();
	ret = HWinit();
	//Enable();			
			
	//HAL_UART_DeInit(&hUART);
	//HAL_UART_Init(&hUART);
	
	SetTransceiver (RECEIVER_ON);
	
	// USART interrapt configuration
	HAL_NVIC_SetPriority(USARTtx_IRQn, PreemptPriority, 1);
	HAL_NVIC_EnableIRQ(USARTtx_IRQn);
	
	return ret;
}

// управление драйвером канала RS485
void RS485::SetTransceiver(DrvStates state)
{
	#ifdef CATCHING_ERRORS
	ERR_SOURCE = SET_TRANSCEIVER;
	ERR_CODE = ERR_NO;
	ERR_EXTEND = 0xAA;
	#endif	// CATCHING_ERRORS
	
	uint32_t	counter = 0;
	
	if (!fHWinit)
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = HW_NOT_INIT;
		#endif	// CATCHING_ERRORS
		HWinit();
	}
	
	while (hUART.Lock == HAL_LOCKED && (++counter < MAX_WAIT_CYCLE));
	if (counter >= MAX_WAIT_CYCLE)
	{
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_UART_LOCKED;
		#endif	// CATCHING_ERRORS
		counter = 0;
		return;
	}
	else
		hUART.Lock = HAL_LOCKED;
	
	// Обработка непредусмотренных состояний
	if ((state == RECEIVER_ON || state == TRANSMITTER_ON) && !RXon && !TXon)
	{
		HWdeInit();
		HWinit();
	}
	
	// Обработка принятой команды целевого состояния
	switch(state)
	{
	case RECEIVER_ON:		// включить приемник
		RXon = true;
		TXon = false;
		// Сброс приёмного буфера
		ResetReceiveBuf();
		// Выключение прерывания и передатчика
		CLEAR_BIT(HW.USARTn->CR1, USART_CR1_TE | USART_CR1_TCIE);
		// настройка драйвера RS485 на прием
		//HAL_GPIO_WritePin(HW.DR_GPIOx, HW.DR_GPIO_Pin_x, GPIO_PIN_RESET);
		HW.DR_GPIOx->BSRR = HW.DR_GPIO_Pin_x << 16;
		// очистка бита прерывания RXNE
		CLEAR_BIT(hUART.Instance->SR, USART_SR_RXNE);
		// Включение прерывания по приёму байта и по ошибкам UART
		SET_BIT(hUART.Instance->CR1, USART_CR1_RE | USART_CR1_RXNEIE);
		//SET_BIT(hUART.Instance->CR3, USART_CR3_EIE);
		//
		#ifdef CATCHING_ERRORS
		ERR_EXTEND = RECEIVER_ON;
		#endif	// CATCHING_ERRORS
		break;
	case TRANSMITTER_ON:	// включить передатчик
		RXon = false;
		TXon = true;
		// Выключение приёмника и прерывания
		CLEAR_BIT(HW.USARTn->CR1, USART_CR1_RE | USART_CR1_RXNEIE);
		//CLEAR_BIT(hUART.Instance->CR3, USART_CR3_EIE);
		// настройка драйвер на передачу
		//HAL_GPIO_WritePin(HW.DR_GPIOx, HW.DR_GPIO_Pin_x, GPIO_PIN_SET);
		HW.DR_GPIOx->BSRR = HW.DR_GPIO_Pin_x;
		// Очистка флага прерывания передатчика
		CLEAR_BIT(HW.USARTn->SR, USART_SR_TC);
		// Включение передатчика и прерывания
		SET_BIT(HW.USARTn->CR1, USART_CR1_TE | USART_CR1_TCIE);
		#ifdef CATCHING_ERRORS
		ERR_EXTEND = TRANSMITTER_ON;
		#endif	// CATCHING_ERRORS
		break;
	case TRANSCEIVER_OFF:
		// настройка драйвера на прием
		HW.DR_GPIOx->BSRR = HW.DR_GPIO_Pin_x << 16;
		// Выключение приёмника и прерывания
		CLEAR_BIT(HW.USARTn->CR1, USART_CR1_RE | USART_CR1_RXNEIE);
		// Выключение прерывания и передатчика
		CLEAR_BIT(HW.USARTn->CR1, USART_CR1_TE | USART_CR1_TCIE);
		//
		RXon = false;
		TXon = false;
		//
		#ifdef CATCHING_ERRORS
		ERR_EXTEND = TRANSCEIVER_OFF;
		#endif	// CATCHING_ERRORS
		break;
	default:
		SetTransceiver(RECEIVER_ON);
		//
		#ifdef CATCHING_ERRORS
		ERR_CODE = UNKNOWN_STATE;
		#endif	// CATCHING_ERRORS
		break;
	}
	
	hUART.Lock = HAL_UNLOCKED;
}

void RS485::BeginTransmit(uint8_t * const pBuf, const uint32_t bufSize)
{
	#ifdef CATCHING_ERRORS
	ERR_SOURCE = BEGIN_TRANSMIT;
	ERR_CODE = ERR_NO;
	ERR_EXTEND = bufSize;
	#endif	// CATCHING_ERRORS
	
	if (!fHWinit)	return;
	
	// Если UART не готов
	//if (hUART.gState != HAL_UART_STATE_READY)
	if (!IsTransmitComplete())
	{
		uint32_t	counter = 0;		
		// ожидание конца предидущей передачи
		while (hUART.gState != HAL_UART_STATE_READY && (++counter < MAX_WAIT_CYCLE/2))
			for (uint32_t t = 0; t < 5000; t++);
		if (hUART.gState != HAL_UART_STATE_READY)
		{
			ResetTransmitter();
			while (hUART.gState != HAL_UART_STATE_READY && (++counter < MAX_WAIT_CYCLE));
			if (counter >= MAX_WAIT_CYCLE)
			{
				#ifdef CATCHING_ERRORS
				ERR_CODE = ERR_TRANSMITTER_READY_WAIT_TRASHOLD;
				#endif	// CATCHING_ERRORS
				return;
			}
		}
	}
	// Переключение в режим передатчика
	SetTransceiver (TRANSMITTER_ON);
	// Сброс флага окончания передачи
	TXcomlete = false;
	// Если начало передачи через DMA вернуло ошибку
	if(HAL_UART_Transmit_DMA(&hUART, pBuf, bufSize) != HAL_OK)
	{
		ResetTransmitter();
		SetTransceiver (RECEIVER_ON);
		#ifdef CATCHING_ERRORS
		ERR_CODE = ERR_IN_TRANSMIT;
		#endif	// CATCHING_ERRORS
		return;
	}
//T3start = HAL_GetTick();
}

void RS485::IRQ_UARTtx_Handler()
{
	//if (GetTransceiver() == RECEIVER_ON)	return;
	
	uint32_t isrflags   = READ_REG(hUART.Instance->SR);
	uint32_t cr1its     = READ_REG(hUART.Instance->CR1);
	uint32_t cr3its     = READ_REG(hUART.Instance->CR3);

	// UART in mode Transmitter end Transmit Comlete interrapt ---------------
	if(((isrflags & USART_SR_TC) != RESET) && ((cr1its & USART_CR1_TCIE) != RESET))
	{
		// Disable the UART Transmit Complete Interrupt   
		CLEAR_BIT(hUART.Instance->CR1, USART_CR1_TCIE);
		//CLEAR_BIT(hUART.Instance->SR, USART_SR_TC);

		// Tx process is ended, restore hUART.gState to Ready
		hUART.gState = HAL_UART_STATE_READY;

		SetTransceiver (RECEIVER_ON);

//T3end = HAL_GetTick();
//ResetReceiver();
		TXcomlete = true;
		return;
	}
}




void RS485::CopyReceiveBuf(uint8_t * const pBufer, uint32_t * const size)
{
	//
	*size = hUART.RxXferCount;
	//
	for (uint16_t i = 0; i < hUART.RxXferCount; i++)
		pBufer[i] = hUART.pRxBuffPtr[i];
	//
	//hUART.RxXferCount = 0;
}

void RS485::ResetReceiveBuf()
{
	// Process Locked
	//__HAL_LOCK(&hUART);
	hUART.Lock = HAL_LOCKED;

	hUART.RxXferCount = 0;

	hUART.ErrorCode = HAL_UART_ERROR_NONE;
	//hUART.RxState = HAL_UART_STATE_BUSY_RX;
	
	// Очистка бит события
	CLEAR_BIT(hUART.Instance->SR, (USART_SR_PE | USART_SR_FE | USART_SR_NE | USART_SR_ORE | USART_SR_RXNE));

	// Process Unlocked
	__HAL_UNLOCK(&hUART);

	// Enable the UART Error Interrupt: (Frame error, noise error, overrun error)
	//SET_BIT(hUART.Instance->CR3, USART_CR3_EIE);
	// Enable the UART Parity Error
	//SET_BIT(hUART.Instance->CR1, USART_CR1_PEIE);

	hUART.gState = HAL_UART_STATE_READY;
}

void RS485::IRQ_UARTrx_Handler()
{
	//if (GetTransceiver() == TRANSMITTER_ON)	return;
	
	uint32_t	isrflags		= READ_REG(hUART.Instance->SR);
	uint32_t	cr1its    	= READ_REG(hUART.Instance->CR1);
	uint32_t	cr3its   		= READ_REG(hUART.Instance->CR3);
	uint32_t	errorflags	= (isrflags & (uint32_t)(USART_SR_PE | USART_SR_FE | USART_SR_ORE | USART_SR_NE));
	uint8_t	rxByte		= hUART.Instance->DR;
	
	// Если установлен хоть один флаг ошибки
	if((errorflags != RESET))// && (((cr3its & USART_CR3_EIE) != RESET) || ((cr1its & (USART_CR1_RXNEIE | USART_CR1_PEIE)) != RESET)))
	{
		// UART noise error interrupt occurred -----------------------------------
		if(((isrflags & USART_SR_NE) != RESET) && ((cr3its & USART_CR3_EIE) != RESET))
		{
			hUART.ErrorCode |= HAL_UART_ERROR_NE;
			UART_NoiseErrorCounter++;
		}

		// UART frame error interrupt occurred -----------------------------------
		if(((isrflags & USART_SR_FE) != RESET))
		{
			UART_FrameErrorCounter++;
			hUART.ErrorCode |= HAL_UART_ERROR_FE;
		}

		/// UART Over-Run interrupt occurred --------------------------------------
		if(((isrflags & USART_SR_ORE) != RESET))
		{
			UART_OverRunErrorCounter++;
			ResetReceiveBuf();
			hUART.ErrorCode |= HAL_UART_ERROR_ORE;
		}
		
		// Очистка бит события
		CLEAR_BIT(hUART.Instance->SR, (USART_SR_PE | USART_SR_FE | USART_SR_NE | USART_SR_ORE));
		
		//hUART.RxXferCount = 0;
	}	//End if some error occurs
	
	
	if(((isrflags & USART_SR_RXNE) != RESET) && ((cr1its & USART_CR1_RXNEIE) != RESET))
	{
		// Disable Interrupt flag  
		//CLEAR_BIT(hUART.Instance->CR1, USART_CR1_RXNEIE);
		//CLEAR_BIT(hUART.Instance->SR, USART_SR_RXNE);
		
		if (OPtmr.IsTimeOut())
		{
			hUART.RxXferCount = 0;
			OPtmr.WeakRun(TimeSeparator_ns);
//T1start = HAL_GetTick();
		}
		else
			OPtmr.PowerRun(TimeSeparator_ns);
		
		// Запись принятого байта в буфер
		hUART.pRxBuffPtr[hUART.RxXferCount++] = rxByte;
		
		if (hUART.RxXferCount >= hUART.RxXferSize)
			hUART.RxXferCount = 0;
	}
}


// ============================================================================
// ============================ Timer =========================================
// ============================================================================
OnePulseTimer::OnePulseTimer() 
:	IsInitFlag(false)
{
	// Начальная инициализация таймера и прерывания
	if (Init())
		State = INIT_WAIT_CONFIRM;
	else
		State = INIT_ERROR; 
}

OnePulseTimer::~OnePulseTimer() 
{
	DeInit();
}

bool OnePulseTimer::Init_TIM11_STM32F401(uint16_t Prescaler)
{	
	__HAL_RCC_TIM11_CLK_ENABLE();
	
	hTmr.Instance = TIM11;
	hTmr.Init.Prescaler = Prescaler;
	hTmr.Init.CounterMode = TIM_COUNTERMODE_UP;
	hTmr.Init.Period = 1;
	hTmr.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	if (HAL_TIM_Base_Init(&hTmr) != HAL_OK)
		return false;
	
	HAL_NVIC_SetPriority(TIM1_TRG_COM_TIM11_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(TIM1_TRG_COM_TIM11_IRQn);
	
	if (HAL_TIM_OnePulse_Init(&hTmr, TIM_OPMODE_SINGLE) != HAL_OK)
		return false;
	
	return true;
}

void OnePulseTimer::DeInit_TIM11_STM32F401()
{
	__HAL_RCC_TIM11_CLK_DISABLE();
}

void OnePulseTimer::Enable() 
{
	if (State == INIT_WAIT_CONFIRM)
	{
		// Очистка флага прерывания таймера
		__HAL_TIM_CLEAR_IT(&hTmr, TIM_IT_UPDATE);
		// Включение таймера и прерывания таймера
		HAL_TIM_Base_Start_IT(&hTmr);
	}
}

// ============================================================================
// ============================================================================
// ============================================================================