// Реализация RS485 интерфейса через управление микросхемой типа ST485, 
// подключенной к порту UART и одному пину управления микросхемой.
// Зависит от библиотеки STM32Fxxx_HAL_Driver.
// Используются прерывания USART, DMA и SysTic таймер.
/*
Проверено на STM32F401RB USART1
Для других портов и процессоров нужно добавлять реализацию некоторых участков кода
*/
/*
Порядок работы с библиотекой.
0. Вызывать методы-обработчики в обработчиках прерываний USART и DMA.
   Для UART нужно сперва вызывать обраюотку rx потом tx,
   если это один обработчик прерывания.
1. Заполнить структуру HW_RS485 данными о используемом UART, настройками 
	HW_RS485	settings;
	
	settings.USARTn = USART1;
	settings.StopBits = UART_STOPBITS_1;
	settings.Baudrate = 9600;
	settings.DR_GPIOx = GPIOA;
	settings.DR_GPIO_Pin_x = GPIO_PIN_12;
	settings.TX_GPIOx = GPIOA;
	settings.TX_GPIO_Pin_x = GPIO_PIN_9;
	settings.RX_GPIOx = GPIOA;
	settings.RX_GPIO_Pin_x = GPIO_PIN_10;
	settings.DMApriority = DMA_PRIORITY_VERY_HIGH;

2. Передать структуру в клас RS485
	RS485 MBif(&settings, 64);
	// Если интерфейс успешно инициализировался
	bool IsOK = MBif.IsHWinit();	// IsHWinit() вернет true

3. Можно пользоваться интерфейсом
	uint8_t	pBuf[] = {"Hello word!"};
	MBif.BeginTransmit(pBuf, 11);
*/

#ifndef _RS485_HAL_IT_INCLUDED_
#define _RS485_HAL_IT_INCLUDED_

// подключение кода HAL
//
#ifdef STM32F401
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_dma.h"
#include "stm32f4xx_hal_uart.h"
#else
#error "No code for current processor!"
#endif
//
//

extern uint32_t	T1start;
extern uint32_t	T1end;
extern uint32_t	T3start;
extern uint32_t	T3end;
extern uint32_t	T2;

// ============================================================================
// ============================================================================
// ============================================================================
// структура привязки интерфейса RS485 к конткретному USART
// содержит необходимые для класса RS485 настройки
struct HW_RS485
{
public:
	HW_RS485() {
		// Умолчания
		USARTn = USART1;
		Baudrate = 9600;
		StopBits = UART_STOPBITS_1;		
		DMApriority = DMA_PRIORITY_LOW;
	}
	// расшифровка названия переменных:
	// n - номер USART
	// x - любое доступное для данного процессора число, 
	// 	  в каждом названии переменной может быть разное
	//
	// USART
	USART_TypeDef*		USARTn;
	uint32_t 			Baudrate;
	uint32_t 			StopBits;
	// USAR TX port
	GPIO_TypeDef 		*TX_GPIOx;
	uint16_t			TX_GPIO_Pin_x;
	// USART RX port
	GPIO_TypeDef 		*RX_GPIOx;
	uint16_t			RX_GPIO_Pin_x;
	// Driver port
	GPIO_TypeDef 		*DR_GPIOx;
	uint16_t			DR_GPIO_Pin_x;
	//
	uint32_t			DMApriority;	
};
// ============================================================================
// =========================== Таймер =========================================
// ============================================================================
// Таймер отсчитывает заданый интервал времени.
// Время в микросекундах от 1 до 65535 мкс.
//
// Алгоритм работы с таймером:
// 1. Перед созданием объекта таймера нужно определить функции Init() и 
//	 DeInit() и поместить функцию обработчик прерывания таймера IRQ_Handler()
//	 в системный обработчик прерывания UPDATE инициализированного 
//	 в Init() таймера.
//	 Определить Init и DeInit можно своим кодом или с помощью имеющихся
//	 функций, если оно подходят под процессор и соответствуют требованиям.
// 2. Создать объект таймера.
//	 OnePulseTimer Timer;
//	 или
//	 OnePulseTimer pTimer = new OnePulseTimer;
// 3. Вызвать Enable() дождаться тестового прерывания таймера и убедиться 
//	 что инициализация прошла успешно:
/*
	if (Timer.IsInit())
	{
		Timer.Enable();
		while (!Timer.IsInitConfirm()); // зависнет, если что-то 
								  // неправильно сделать
	}
	else
	{ // обработка ошибки инициализации таймера
	}
*/
// 4. Запускать таймер WeakRun или PowerRun и ждать срабатывания. Проверять
//	 истечение времени можно IsTimeOut(); 
class OnePulseTimer
{
public:
	explicit OnePulseTimer();
	~OnePulseTimer();
	
public:
	// Функция инициализации таймера
	// В ней нужно произвести все необходимые процедуры по инициализации,
	// кроме включения таймера и прерывания. Предделитель настроить таким
	// образом чтоб счетчик таймера срабатывал раз в микросекунду.
	// Все необходимые для инициализации данные нужно вносить в 
	// переменную класса (TIM_HandleTypeDef	hTmr;)
	virtual bool Init();
	// Функция деинициализации таймера
	// (аналогично Инициализации, только наоборот)
	virtual void DeInit();

public:
	// Функция инициализации таймера 11 для процессора STR32F401
	// Можно вызвать в Init() вместо своего кода 
	// Prescaler: предделитель системной частоты для таймера (нужно выставить 
	// такое значение чтоб таймер тикал раз в микросекунду)
	// Возвращает true при успешной инициализации и false при ошибочной
	bool Init_TIM11_STM32F401(uint16_t Prescaler);
	// Функция деинициализации таймера 11 для процессора STR32F401
	void DeInit_TIM11_STM32F401();

public:
	// Включение таймера и прерывания
	// Нужно запустить только один раз после создания объекта таймера перед 
	// началом использования.
	// После включения таймер запуститься на пробный интервал времени (1 мкс.)
	void Enable();
	
	// Запрос на запуск таймера
	// Выполниться только если таймер инициализирован и свободен в момент вызова
	// period_us: требуемый период срабатывания, мкс
	inline bool WeakRun(const uint16_t period_us) {
		// Если таймер отработал (свободен) или только проинициализирован
		if (State == TIME_OUT || State == INIT_OK)
		{
			// Перезапись периода таймера
			__HAL_TIM_SET_AUTORELOAD(&hTmr, period_us-1);
			// Очистка флага прерывания таймера
			__HAL_TIM_CLEAR_IT(&hTmr, TIM_IT_UPDATE);
			// Установка состояния таймера "занят"
			State = BUSY;
			// Запуск таймера и прерывания
			HAL_TIM_Base_Start_IT(&hTmr);
			return true;
		}
		else
			return false;
	}
	// Запрос на запуск таймера
	// Выполниться даже если таймер в момент вызова работает
	// period_us: требуемый период срабатывания, мкс
	inline bool PowerRun(const uint16_t period_us) {
		if (State == INIT_ERROR)	return false;
		
		// Перезапись периода таймера
		__HAL_TIM_SET_AUTORELOAD(&hTmr, period_us-1);
		// Обнуление счетчика таймера
		__HAL_TIM_SET_COUNTER(&hTmr, 0);
		// Включение прерывания таймера
		__HAL_TIM_ENABLE_IT(&hTmr, TIM_IT_UPDATE); 
		// Установка состояния таймера "занят"
		State = BUSY;
		// Включение счетчика таймера (самого таймера)
		__HAL_TIM_ENABLE(&hTmr);
		return true;
	}
	// Обработчик прерывания таймера
	// Нужно вызывать в системной функции обработки прерывания
	inline void IRQ_Handler() {
		// Если таймер работает
		if (State == BUSY)
		{
			// Если установлен флаг прервания по достижению значения счетчика
			// и это прерывание включено
			if(__HAL_TIM_GET_FLAG(&hTmr, TIM_FLAG_UPDATE) != RESET &&
			   __HAL_TIM_GET_IT_SOURCE(&hTmr, TIM_IT_UPDATE) != RESET)
			{
				State = TIME_OUT;
//T1end = HAL_GetTick();
			}
		}
		// Если таймер ждет подтверждения инициализации
		// (подтверждается один раз)
		else if (State == INIT_WAIT_CONFIRM)
		{
			// Если установлен флаг прервания по достижению значения счетчика
			// и это прерывание включено
			if(__HAL_TIM_GET_FLAG(&hTmr, TIM_FLAG_UPDATE) != RESET &&
			   __HAL_TIM_GET_IT_SOURCE(&hTmr, TIM_IT_UPDATE) != RESET)
			{
				State = INIT_OK;
				IsInitFlag = true;
			}
		}
		// Неизвестное состояния таймера
		else
		{
			State = UNHANDLED_INTERRAPT;
		}
		// Очистка флага прерывания таймера
		__HAL_TIM_CLEAR_IT(&hTmr, TIM_IT_UPDATE | TIM_IT_CC1);
	}
	// Возвращает true если таймер отсчитал время и
	// false - во всех остальных случаях
	inline bool IsTimeOut() const {
		return State == TIME_OUT;
	}
	// Взвращает true, если инициализация при создании объекта успешна
	// можно вызвать после создания класса перед запуском Enable чтоб убедиться
	// что функция Init() отработала успешно и можно вызывать Enable().
	inline bool IsInit() const {
		return State == INIT_WAIT_CONFIRM;
	}
	// Взвращает флаг подтверждения инициализации таймера
	inline bool IsInitConfirm() const {
		return IsInitFlag;
	}
	// Возвращает true если произошла ошибка при инициализации таймера
	// С ошибкой инициализации таймер дальше работать не будет.
	inline bool IsError() const {
		return State == INIT_ERROR;
	}
	
private:
	// Состояния тайммера
	enum {
		INIT_OK,			// Инициализация успешна, готовность к работе
		INIT_WAIT_CONFIRM,  // Настройки инициализации пройдены успешно
						// ожадается подтверждение пробного пуска таймера
		INIT_ERROR,		// Ошибка при инициализации
		BUSY,               // Таймер отсчитывает интервал времени
						// в данный момент
		TIME_OUT,           // Заданый интервал времени истек
		UNHANDLED_INTERRAPT // Необрабатываемое прерывание таймера.
						// Если был вызван обработчик прерывания,
						// но его вызова не ожидалось (таймер не запущен).
	} State;
	// Дескриптор таймера
	TIM_HandleTypeDef	hTmr;
	// Фоаг подтвержденной инициализации таймера
	// Если установлен - таймер готов к работе (если уже не занят)
	bool				IsInitFlag;
};
// ============================================================================
// ============================== RS485 =======================================
// ============================================================================
class RS485
{
public:
	// конструктор
	// hw: указатель на структуру настроек
	// rxBufSize: размер приемного буфера
	explicit RS485(const HW_RS485 * const hw, const uint32_t rxBufSize);
	~RS485();
	
public:	
	// Активация прерываиний
	// Нужно вызвать перед началом работы интерфейса
	// Невозможно вызвать из конструктора: используется подтверждение 
	// включения таймера в функции-обработчике таймера, которая вызывается
	// через указатель на данный клас, а в конструкторе указатель еще не создан.
	bool Enable();
	// Возвращает состояние инициализации интерфейса
	inline bool IsHWinit() const {
		return fHWinit;
	}
	// Возвращает текущую частоту интерфейса
	inline uint32_t GetBaudRate() const {
		return HW.Baudrate;
	}
	// возвращает количество стоп бит
	inline uint32_t GetStopBits() const {
		return HW.StopBits;
	}
	// Установка новых настроек скорости UART
	inline bool ResetIfBaudRate(const uint32_t Baudrate) {
		return ResetIfSett(Baudrate, HW.StopBits);
	}
	// Установка новых настроек количества стоп бит UART
	inline bool ResetIfStopBits(const uint32_t StopBits) {
		return ResetIfSett(HW.Baudrate, StopBits );
	}
	// =======================================================================
	// ===================== Управление передатчиком =========================
	//
	void BeginTransmit(uint8_t * const pBuf, const uint32_t bufSize);
	
	// Возвращает
	// true: передача буфера через DMA окончена
	// false: передача еще не окончена
	inline bool IsTransmitComplete() const {
		return TXcomlete;
	}
	// Обработчик прерывания предающего потока DMA
	// Нужно разместить в системную функцию-обработчик
	inline void IRQ_txDMA_Handler (void) {
		HAL_DMA_IRQHandler(hUART.hdmatx);
	}
	// Обработчик прерываний передатчика UART
	void IRQ_UARTtx_Handler();
	// =======================================================================
	// =================== Управление приёмником =============================
	// Копирует принятую посылку из внутреннего буфера
	// pBufer: указатель на буфер-получатель
	// size: возвращает размер скопированных данных 
	//	   (0 <= size <= принятый при инициализации размер приёмного буфера)
     void CopyReceiveBuf(uint8_t * const pBufer, uint32_t * const size);
	// Перемещает принятую посылку из внутреннего буфера, освобождает внутренний буфер
	// pBufer: указатель на буфер-получатель
	// size: возвращает размер скопированных данных 
	//	   (0 <= size <= принятый при инициализации размер приёмного буфера)
	inline void GetReceiveBuf(uint8_t * const pBufer, uint32_t * const size) {
		CopyReceiveBuf(pBufer, size);
		ResetReceiveBuf();
	}
	// Возвращает количество принятых байт в приёмном буфере
	inline uint32_t GetReceivedDataSize() const {
		return hUART.RxXferCount;
	}
	// Сбрасывает приёмный буфер
	void ResetReceiveBuf();
	// Обработчик прерываний приемника UART
	void IRQ_UARTrx_Handler();
	// =======================================================================
	// Таймер ================================================================
	// Обработчик прывания таймера
	inline void IRQ_Tmr_Handler() {
		OPtmr.IRQ_Handler();
	}
	// Возвращает true если пирём пакета ModBus окончен и пакет готов к обработке
	inline bool IsRXcomplete() {
		// Если в режиме приёмника активирован передатчик
		if (HAL_GPIO_ReadPin(HW.DR_GPIOx, HW.DR_GPIO_Pin_x) != GPIO_PIN_RESET && RXon)
			SetTransceiver (RECEIVER_ON);
		
		return OPtmr.IsTimeOut() && (hUART.RxXferCount > 0);
	}
	// =======================================================================
	
public:
	static const uint8_t LibVer = 5;	// версия
	static const uint8_t LibType = 2;	// HAL
	// =======================================================================
	// Определение ошибок и переменных для их записи
	// В исседуемых функциях записать код функции (ERR_SOURCE),
	// код ошибки (ERR_CODE) и дополнительную информацию (ERR_EXTEND)
	// потом можно смотреть эти переменных через дебагер или выводить
	#ifdef CATCHING_ERRORS
	// коды функций, в которых записываются коды ошибок
	enum {
		CONSTRUCTOR,
		HW_INIT,
		HW_DEINIT,
		BEGIN_TRANSMIT,
		SET_TRANSCEIVER
	} ERR_SOURCE;
	// коды ошибок
	enum {
		ERR_NO = 0,		// без ошибок
		ERR_INVALID_GPIO,   // Регистр GPIO не распознан
		ERR_INVALID_USART,	// Регистр USART не распознан
		ERR_HW_INIT_1,    	// Ошибки инициализации интерфейса RS485
		ERR_HW_INIT_2,      // |
		ERR_HW_INIT_3,      // |
		ERR_HW_INIT_4,      // |
		ERR_HW_DEINIT,      // -
		ERR_HW_DEINIT_1,   	// Ошибки де-инициализации интерфейса RS485
		ERR_HW_DEINIT_2,    // |
		ERR_HW_DEINIT_3,    // |
		ERR_HW_DEINIT_4,    // -
		ERR_IN_TRANSMIT,	//
		ERR_TRANSMITTER_READY_WAIT_TRASHOLD,	//
		ERR_HW_NOT_INIT,		// нет флага инициализации
		ERR_UNKNOWN_STATE,		// запрошено непредусмотренное состояние
		ERR_UART_LOCKED
		
	} ERR_CODE;
	// расширенная информация об ошибке	
	uint32_t	ERR_EXTEND;
	#endif	// CATCHING_ERRORS
	// =======================================================================
	
private:
	// =======================================================================
	// Служебные функции
	// аппаратная настройка UART интерфейса
	bool HWinit();
	// выключение интерфейса UART, сброс настроек
	void HWdeInit();
	// Включение тактирования USART
	bool USART_CLK_ENABLE(USART_TypeDef *USARTx);
	// Выключение тактирования USART
	bool USART_CLK_DISABLE(USART_TypeDef *USARTx);
	// Включение тактирования GPIO
	bool GPIO_CLK_ENABLE(GPIO_TypeDef *GPIOx);
	//
	void UART_SetConfig(UART_HandleTypeDef *huart);
	// Перезапускает интерфейс RS485
	// Возващает true в случае если небыло ошибок при перезапуске
	// и false, если были
	bool Reset();
	// Установка новых настроек UART
	bool ResetIfSett(const uint32_t Baudrate, const uint32_t StopBits);
	// =======================================================================
	// Управление драйвером RS485 ============================================
protected:	// разрешение классу-родителю использование следующих функций
	// команды управления драйвером канала RS485
	enum DrvStates{
		RECEIVER_ON = 0,
		TRANSMITTER_ON = 1,
		TRANSCEIVER_OFF = 2
	};
	// управление драйвером канала RS485
	void SetTransceiver(DrvStates state);
	// Чтение состояния драйвера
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
private:
	// =======================================================================
	// Служебные функции передатчика
	/*
	// Возвращает
	// true: передатчик включен, готов к передаче или передаёт данные
	// false: передатчик выключен, не настроен или в ошибке  
	inline bool IsTransmitterOn() {	
		return	((hUART.hdmatx->State != HAL_DMA_STATE_RESET) &&
				(hUART.hdmatx->State != HAL_DMA_STATE_TIMEOUT) &&
				(hUART.hdmatx->State != HAL_DMA_STATE_ERROR) &&
				(GetTransceiver() == TRANSMITTER_ON));
	}
	*/
protected:	// разрешение классу-родителю использование следующих функций
public:
	// Сброс передатчика
	inline void ResetTransmitter() {
		Reset();
	}
private:
	// =======================================================================
	// Служебные функции прёмника
	//
	/*
	inline bool IsReceiveComplete() const {
		return	(hUART.hdmarx->State == HAL_DMA_STATE_READY) &&
				(hUART.gState == HAL_UART_STATE_READY) &&
				(hUART.RxState == HAL_UART_STATE_READY);
	}
	*/
	//
	inline bool IsReceiverOn() const {
		//return (hUART.RxState != HAL_UART_STATE_RESET);
		return	READ_BIT(hUART.Instance->CR1, USART_CR1_RE) != RESET &&
				READ_BIT(hUART.Instance->CR1, USART_CR1_UE) != RESET;
	}
	//
	inline void ResetReceiver() {
		Reset();
		ResetReceiveBuf();
	}
	// =======================================================================

private:
	// Максимальное количество циклов ожидания события
	// Должно обеспечить задержку минимум в 1 мкс для того 
	// чтоб успешно прошла проверка таймера
	static const uint32_t	MAX_WAIT_CYCLE = (0xFFFF-1);
	// Счетчик сбросов интерфейса
	uint64_t				ResetCounter;
	// Счетчики ошибок линии UART
	//
	uint64_t				UART_NoiseErrorCounter;
	uint64_t                 UART_FrameErrorCounter;
	uint64_t				UART_OverRunErrorCounter;
     // переменные для хранения определения DMA
	/*
	DMA_Stream_TypeDef * const	DMArxStream;
	const uint32_t				DMArxChannel;
	const IRQn_Type			DMArxIRQn;
	*/
	// Используемый для передачи поток DMA
	DMA_Stream_TypeDef * const 	DMAtxStream;	
	// Используемый для передачи канал DMA
	const uint32_t				DMAtxChannel;
	// Код прерывания DMA передатчика
	const IRQn_Type			DMAtxIRQn;
	// Код прерывания используемого USART
	const IRQn_Type			USARTtx_IRQn;
	// приоритет группы прерываний 0-15, 0 - наивысший
	// Используется для таймера, DMA, USART прерываний
	const uint32_t				PreemptPriority;
	// Дескрипторы каналов DMA
	DMA_HandleTypeDef			hDMAtx; // ,hDMArx;
	// Дескриптор используемого UART
	// В дескрипторе флаги флаги состояния UART, указателд на RX буфер
	UART_HandleTypeDef			hUART;
	// структура регистров конторллера и настроек USART
	HW_RS485			HW;
	// Время в 3,5 слова для разделения пакетов ModBus, нс
	uint16_t			TimeSeparator_ns;
	// Таймер отсчета интервалов 3,5 слова
	OnePulseTimer		OPtmr;
	// флаги
	//
	// флаг аппаратной настройки UART интерфейса (true - настроен)
	bool				fHWinit;
	// Флаг активности приёмника
	bool				RXon;
	// Флаг активности передатчика
	bool				TXon;
	// Флаг окончания передачи данных
	bool				TXcomlete;
	//
};
// ============================================================================
// ============================================================================
// ============================================================================
#endif	// _RS485_HAL_IT_INCLUDED_
