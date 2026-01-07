
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  ** This notice applies to any and all portions of this file
  * that are not between comment pairs USER CODE BEGIN and
  * USER CODE END. Other portions of this file, whether 
  * inserted by the user or by software development tools
  * are owned by their respective copyright owners.
  *
  * COPYRIGHT(c) 2018 STMicroelectronics
  *
  * Redistribution and use in source and binary forms, with or without modification,
  * are permitted provided that the following conditions are met:
  *   1. Redistributions of source code must retain the above copyright notice,
  *      this list of conditions and the following disclaimer.
  *   2. Redistributions in binary form must reproduce the above copyright notice,
  *      this list of conditions and the following disclaimer in the documentation
  *      and/or other materials provided with the distribution.
  *   3. Neither the name of STMicroelectronics nor the names of its contributors
  *      may be used to endorse or promote products derived from this software
  *      without specific prior written permission.
  *
  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
  * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
  * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"

/* USER CODE BEGIN Includes */
#include "MemoryOrganization.h"
#include "MBtask.hpp"
#include "SimpleMovingAverage.hpp"
//
#include "VoltageMeasuringUnit.h"
#include "CurrentMeasuringUnit.h"
#include "CommutationUnit.h"
#include "InputPowerManager.h"
#include "CpuTemperatureUnit.h"
#include "PowerCalculationUnit.h"
#include "DiagnosticUnit.h"
#include "SafetyUnit.h"

/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

CRC_HandleTypeDef hcrc;

IWDG_HandleTypeDef hiwdg;

TIM_HandleTypeDef htim9;
TIM_HandleTypeDef htim10;
TIM_HandleTypeDef htim11;

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_tx;

/* USER CODE BEGIN PV */
/* Private variables ---------------------------------------------------------*/
#ifdef __cplusplus
 extern "C" {
#endif
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_CRC_Init(void);
static void MX_IWDG_Init(void);
static void MX_TIM9_Init(void);
static void MX_TIM10_Init(void);
static void MX_TIM11_Init(void);
static void MX_USART1_UART_Init(void);

/* USER CODE BEGIN PFP */
#ifdef __cplusplus
}
#endif
/* Private function prototypes -----------------------------------------------*/
/* USER CODE END PFP */

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  *
  * @retval None
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
	uint8_t			MBret;
	
	// Задержка пуска системы чтоб прошли переходные процессы,
	// успал довставиться разьем при старте под напряжением
	for (uint32_t t = 0; t < 500000; t++);
  /* USER CODE END 1 */

  /* MCU Configuration----------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_CRC_Init();
  //MX_IWDG_Init();
  MX_TIM9_Init();
  MX_TIM10_Init();
  MX_TIM11_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
//========================================================================
	// Установка адреса таблицы векторов прерываний 
	// на сдвинутую позицию начала программы
	//SCB->VTOR = 0x08008000;
	//========================================================================
	//
	ModBusInit();
	VMU::Init(1000);
	CMU::Init();
	CU::Init();
	MX_IWDG_Init();
	PWCU::Init();
	CPUTU::Init();
	//========================================================================
	/*
	// Перенастройка пинов ADR 1,2,3 для вывода диагностических сигналов
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.Pin = ADR1_Pin | ADR2_Pin | ADR3_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
	//HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
	//HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
	//HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
	*/
	//========================================================================
	//
	// Включение прерывания таймера тригера запуска измерений тока
	__HAL_TIM_ENABLE_IT(&htim10, TIM_IT_UPDATE); 
	// Включение счетчика таймера (самого таймера)
	__HAL_TIM_ENABLE(&htim10);
	//
	// Включение ModBus интерфейса
	if (!pMB->Enable())
	{
		// Обработка ошибки создания (включения) ModBus интерфейса
		while(1){RTS_BLINKING}
	}
	
	// Если серийный номер БСК не введен
	//if ( (uint16_t)(*((uint32_t*)SERIAL_NUM_ADDR)) == 0xFFFF )
	//	while(1){RTS_BLINKING}
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (true)
	{
		uint16_t	temp16;
		
		MBret = ModBusTask();	// обработка запросов ModBus
		
		// Если была успешная обработка ModBus запроса
		if ( MBret == ModBusRS485slave::MESSAGE_SECSEED )
		{
			// Переустановка времени таймера
			SU::StartMasterRequestDelay();
		}
		// Если небыло успешной обработки ModBus запроса и время таймера вышло
		else if ( SU::IsMasterRequestDelayOver() )
		{
			// Выключение всех СК
			CU::SetAllPCstate(CU::PC_SET_OFF, CU::REASON_REQUEST_TIMEOUT);
		}
		
		// Проверка зависания одинаковых команд на СК
		//
		// Чтение режима работы БСК
		pMBregs->GetRegisterValue(MB_PCU_OPMODE, &temp16);
		if ( SU::IsTargetPcStateNotChange() && temp16 == PCU_OPMODE_WORKING )
		{
			//
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_STOP);
			// Размыкание входного реле силовой фазы БСК
			IPM::SetPowerInputState(IPM::VMU_FREQ_IRQ, false);
			// Выключение всех СК
			CU::SetAllPCstate(CU::PC_SET_OFF, CU::REASON_UNCONTROL);
		}
		
		// Если серийный номер БСК не введен
		if ( (uint16_t)(*((uint32_t*)SERIAL_NUM_ADDR)) == 0xFFFF ||
		    	(uint16_t)(*((uint32_t*)SERIAL_NUM_ADDR)) == 0 )
		{
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_NEED_SN);
			HAL_IWDG_Refresh(&hiwdg);
			continue;
		}
		
		// Чтение команды БСК
		pMBregs->GetRegisterValue(MB_PCU_COMMANDS, &temp16);
		// Ветвление в зависимости от команды БСК и выполнение команды
		switch (temp16)
		{
		case PCU_COMMAND_NOP:
			break;
		case PCU_COMMAND_STOP:
			// Выключение всех СК
			CU::SetAllPCstate(CU::PC_SET_OFF, CU::REASON_UNCONTROL);
			// Остановка таймера мигания
			CU::StopBlinkingTimer();
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_STOP);
			pMBregs->SetRegisterValue(MB_PCU_COMMANDS, PCU_COMMAND_NOP);
			IPM::SetPowerInputState(IPM::MAIN_CYCLE, false);
			break;
		case PCU_COMMAND_V_CALIBR:
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_V_CALIBR);
			pMBregs->SetRegisterValue(MB_PCU_COMMANDS, PCU_COMMAND_NOP);
			IPM::SetPowerInputState(IPM::MAIN_CYCLE, false);
			break;
		case PCU_COMMAND_I_CALIBR:
			// Запуск таймера мигания
			CU::StartBlinkingTimer();
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_I_CALIBR);
			pMBregs->SetRegisterValue(MB_PCU_COMMANDS, PCU_COMMAND_NOP);
			IPM::SetPowerInputState(IPM::MAIN_CYCLE, true);
			break;
		case PCU_COMMAND_WORKING:
			// Запуск таймера мигания
			CU::StartBlinkingTimer();
			pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_WORKING);
			pMBregs->SetRegisterValue(MB_PCU_COMMANDS, PCU_COMMAND_NOP);
			
			// Перебор всех СК
			for (uint8_t pcNum = 1; pcNum <= PCU_PC_NUM; pcNum++)
			{
				// отключение реакции системы диагностики
				DU::StartDeadTime (pcNum);
				// отключение измерения тока
				CMU::SetDeadCycleCurMeas (pcNum);
				// отключение реакции оконного сумматора
				CMU::SetDeadHalfCycleWinSum(pcNum);
				//
				CU::SetPCstate(pcNum, CU::PC_SET_OFF, CU::REASON_DEFAULT_STATE);
			}
				
			
			IPM::SetPowerInputState(IPM::MAIN_CYCLE, true);
			break;
		case PCU_COMMAND_SAVE_TO_EEP:
			// Сохранение в энергонезависимую память
			if (!pMBregs->SaveToFlash())
				// Запись кода ошибки
				pMBregs->SetRegisterValue(MB_PCU_OPMODE, PCU_OPMODE_SAVE_TO_EEP_ERR);
			pMBregs->SetRegisterValue(MB_PCU_COMMANDS, PCU_COMMAND_NOP);
			break;
		case PCU_COMMAND_RESET_MAX_POWER:
			// Сброс максимальной зафиксированная мощность через все СК
			for (uint8_t pc = 0; pc < PCU_PC_NUM; pc++)
				pMBregs->SetRegisterValue(MB_PC1_MAX_POWER + pc, 0);
			pMBregs->SetRegisterValue(MB_PCU_COMMANDS, PCU_COMMAND_SAVE_TO_EEP);
			break;
		default:
			break;
		}
		
		// Чтение режима работы БСК
		pMBregs->GetRegisterValue(MB_PCU_OPMODE, &temp16);
		// Выбор режима работы БСК
		switch (temp16)
		{
		case PCU_OPMODE_STOP:
			SU::ResetTargetPcState ();
			// Выключение всех СК
			CU::SetAllPCstate(CU::PC_SET_OFF, CU::REASON_UNCONTROL);
			break;
		case PCU_OPMODE_V_CALIBR:
			SU::ResetTargetPcState ();
			VMU::VoltageCalibrationModeTask();
			break;
		case PCU_OPMODE_I_CALIBR:
			SU::ResetTargetPcState ();
			CMU::CurrentCalibrationModeTask();
			break;
		case PCU_OPMODE_WORKING:
			break;
		default:
			break;
		}
		
		CPUTU::Task();
		CMU::Task();
		IPM::Task();
		PWCU::Task();
		//
		if ( temp16 == PCU_OPMODE_STOP ||
		     temp16 == PCU_OPMODE_WORKING )
			// Диагностика СК
			DU::DoDiagnostic ();
		
		HAL_IWDG_Refresh(&hiwdg);

  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */

	}
  /* USER CODE END 3 */

}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{

  RCC_OscInitTypeDef RCC_OscInitStruct;
  RCC_ClkInitTypeDef RCC_ClkInitStruct;

    /**Configure the main internal regulator output voltage 
    */
  __HAL_RCC_PWR_CLK_ENABLE();

  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

    /**Initializes the CPU, AHB and APB busses clocks 
    */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI | RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 160;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Initializes the CPU, AHB and APB busses clocks 
    */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure the Systick interrupt time 
    */
  HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq()/1000);

    /**Configure the Systick 
    */
  HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);

  /* SysTick_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(SysTick_IRQn, 2, 0);
}

/* ADC1 init function */
static void MX_ADC1_Init(void)
{

  ADC_ChannelConfTypeDef sConfig;

    /**Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion) 
    */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 10;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_15;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_14;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_7;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = 5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = 6;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = 7;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = 8;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 9;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time. 
    */
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  sConfig.Rank = 10;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/* CRC init function */
static void MX_CRC_Init(void)
{

  hcrc.Instance = CRC;
  if (HAL_CRC_Init(&hcrc) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/* IWDG init function */
static void MX_IWDG_Init(void)
{

  hiwdg.Instance = IWDG;
  hiwdg.Init.Prescaler = IWDG_PRESCALER_32;
  hiwdg.Init.Reload = 500;
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/* TIM9 init function */
static void MX_TIM9_Init(void)
{

  TIM_ClockConfigTypeDef sClockSourceConfig;

  htim9.Instance = TIM9;
  htim9.Init.Prescaler = 40000;
  htim9.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim9.Init.Period = 65535;
  htim9.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  if (HAL_TIM_Base_Init(&htim9) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim9, &sClockSourceConfig) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

  if (HAL_TIM_OnePulse_Init(&htim9, TIM_OPMODE_SINGLE) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/* TIM10 init function */
static void MX_TIM10_Init(void)
{

  htim10.Instance = TIM10;
  htim10.Init.Prescaler = 80;
  htim10.Init.CounterMode = TIM_COUNTERMODE_UP;
  //htim10.Init.Period = 799;
  //htim10.Init.Period = 127;
  htim10.Init.Period = 399;
  htim10.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  if (HAL_TIM_Base_Init(&htim10) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/* TIM11 init function */
static void MX_TIM11_Init(void)
{

  htim11.Instance = TIM11;
  htim11.Init.Prescaler = 80;
  htim11.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim11.Init.Period = 0;
  htim11.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  if (HAL_TIM_Base_Init(&htim11) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/* USART1 init function */
static void MX_USART1_UART_Init(void)
{

  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

}

/** 
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void) 
{
  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
  /* DMA2_Stream7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);

}

/** Configure pins as 
        * Analog 
        * Input 
        * Output
        * EVENT_OUT
        * EXTI
*/
static void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct;

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, OUT1_Pin|OUT2_Pin|OUT3_Pin|OUT4_Pin 
                          |OUT5_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, OUT6_Pin|OUT7_Pin|OUT8_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(PWM_10KHz_GPIO_Port, PWM_10KHz_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(UART_RTS_GPIO_Port, UART_RTS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : OUT1_Pin OUT2_Pin OUT3_Pin OUT4_Pin 
                           OUT5_Pin */
  GPIO_InitStruct.Pin = OUT1_Pin|OUT2_Pin|OUT3_Pin|OUT4_Pin 
                          |OUT5_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;//GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : OUT6_Pin OUT7_Pin OUT8_Pin */
  GPIO_InitStruct.Pin = OUT6_Pin|OUT7_Pin|OUT8_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;//GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PWM_10KHz_Pin */
  GPIO_InitStruct.Pin = PWM_10KHz_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(PWM_10KHz_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : ADR4_Pin F8_Pin F7_Pin F6_Pin 
                           F5_Pin F4_Pin F3_Pin F2_Pin 
                           F1_Pin */
  GPIO_InitStruct.Pin = ADR4_Pin|F8_Pin|F7_Pin|F6_Pin 
                          |F5_Pin|F4_Pin|F3_Pin|F2_Pin 
                          |F1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pins : ADR3_Pin ADR2_Pin ADR1_Pin */
  GPIO_InitStruct.Pin = ADR3_Pin|ADR2_Pin|ADR1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : SYNC_Pin */
  GPIO_InitStruct.Pin = SYNC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;//GPIO_NOPULL;
  HAL_GPIO_Init(SYNC_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : UART_RTS_Pin */
  GPIO_InitStruct.Pin = UART_RTS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(UART_RTS_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 2);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

}

/* USER CODE BEGIN 4 */
#ifdef __cplusplus
 extern "C" {
#endif
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  file: The file name as string.
  * @param  line: The line in file as a number.
  * @retval None
  */
void _Error_Handler(char *file, int line)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  while(1)
  {
		RTS_BLINKING
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
#ifdef __cplusplus
 }
#endif
/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
