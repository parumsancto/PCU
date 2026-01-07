/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H__
#define __MAIN_H__

/* Includes ------------------------------------------------------------------*/

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/

#define OUT1_Pin GPIO_PIN_2
#define OUT1_GPIO_Port GPIOE
#define OUT2_Pin GPIO_PIN_3
#define OUT2_GPIO_Port GPIOE
#define OUT3_Pin GPIO_PIN_4
#define OUT3_GPIO_Port GPIOE
#define OUT4_Pin GPIO_PIN_5
#define OUT4_GPIO_Port GPIOE
#define OUT5_Pin GPIO_PIN_6
#define OUT5_GPIO_Port GPIOE
#define OUT6_Pin GPIO_PIN_13
#define OUT6_GPIO_Port GPIOC
#define OUT7_Pin GPIO_PIN_14
#define OUT7_GPIO_Port GPIOC
#define OUT8_Pin GPIO_PIN_15
#define OUT8_GPIO_Port GPIOC
#define Q1_Pin GPIO_PIN_0
#define Q1_GPIO_Port GPIOH
#define Q2_Pin GPIO_PIN_1
#define Q2_GPIO_Port GPIOH
#define ADC8_Pin GPIO_PIN_3
#define ADC8_GPIO_Port GPIOA
#define ADC7_Pin GPIO_PIN_4
#define ADC7_GPIO_Port GPIOA
#define ADC6_Pin GPIO_PIN_5
#define ADC6_GPIO_Port GPIOA
#define ADC5_Pin GPIO_PIN_6
#define ADC5_GPIO_Port GPIOA
#define ADC4_Pin GPIO_PIN_7
#define ADC4_GPIO_Port GPIOA
#define ADC3_Pin GPIO_PIN_4
#define ADC3_GPIO_Port GPIOC
#define ADC2_Pin GPIO_PIN_5
#define ADC2_GPIO_Port GPIOC
#define ADC1_Pin GPIO_PIN_0
#define ADC1_GPIO_Port GPIOB
#define VOTMETR_Pin GPIO_PIN_1
#define VOTMETR_GPIO_Port GPIOB
#define PWM_10KHz_Pin GPIO_PIN_15
#define PWM_10KHz_GPIO_Port GPIOB
#define ADR4_Pin GPIO_PIN_15
#define ADR4_GPIO_Port GPIOD
#define ADR3_Pin GPIO_PIN_6
#define ADR3_GPIO_Port GPIOC
#define ADR2_Pin GPIO_PIN_7
#define ADR2_GPIO_Port GPIOC
#define ADR1_Pin GPIO_PIN_8
#define ADR1_GPIO_Port GPIOC
#define SYNC_Pin GPIO_PIN_8
#define SYNC_GPIO_Port GPIOA
#define SYNC_EXTI_IRQn EXTI9_5_IRQn
#define UART_TX_Pin GPIO_PIN_9
#define UART_TX_GPIO_Port GPIOA
#define UART_RX_Pin GPIO_PIN_10
#define UART_RX_GPIO_Port GPIOA
#define UART_RTS_Pin GPIO_PIN_12
#define UART_RTS_GPIO_Port GPIOA
#define SWDIO_Pin GPIO_PIN_13
#define SWDIO_GPIO_Port GPIOA
#define SWCLK_Pin GPIO_PIN_14
#define SWCLK_GPIO_Port GPIOA
#define F8_Pin GPIO_PIN_0
#define F8_GPIO_Port GPIOD
#define F7_Pin GPIO_PIN_1
#define F7_GPIO_Port GPIOD
#define F6_Pin GPIO_PIN_2
#define F6_GPIO_Port GPIOD
#define F5_Pin GPIO_PIN_3
#define F5_GPIO_Port GPIOD
#define F4_Pin GPIO_PIN_4
#define F4_GPIO_Port GPIOD
#define F3_Pin GPIO_PIN_5
#define F3_GPIO_Port GPIOD
#define F2_Pin GPIO_PIN_6
#define F2_GPIO_Port GPIOD
#define F1_Pin GPIO_PIN_7
#define F1_GPIO_Port GPIOD
#define SWO_Pin GPIO_PIN_3
#define SWO_GPIO_Port GPIOB

/* ########################## Assert Selection ############################## */
/**
  * @brief Uncomment the line below to expanse the "assert_param" macro in the 
  *        HAL drivers code
  */
/* #define USE_FULL_ASSERT    1U */

/* USER CODE BEGIN Private defines */
#define RTS_BLINKING \
	for (uint64_t t = 0; t < 1000000; t++);\
	  HAL_GPIO_TogglePin(UART_RTS_GPIO_Port, UART_RTS_Pin);\
	  for (uint64_t t = 0; t < 1000000; t++);\
	  HAL_GPIO_TogglePin(UART_RTS_GPIO_Port, UART_RTS_Pin);

/* USER CODE END Private defines */

#ifdef __cplusplus
 extern "C" {
#endif
void _Error_Handler(char *, int);

#define Error_Handler() _Error_Handler(__FILE__, __LINE__)
#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H__ */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
