#include "CommutationUnit.h"

#include "CurrentMeasuringUnit.h"
#include "MBtask.hpp"
#include "DiagnosticUnit.h"

namespace CU {	// Commutation Unit

// Флаги режима мигания для каждого СК, true -  режим мигания активен
bool	BlinkingFlags[PCU_PC_NUM];
// Флаг разрешения выставления состояний СК (для синхронзации с периодом мигания)
bool fSetPCstateAssepted; 
// Флаг текущей фазы мигания (для синхронизации состояния всех мигающих СК)
bool BlinkingPhase;
// Период мигания, мс
u16	Tl;

// флаг ошибки состояния СК
bool PCstateErr;

// Читает состояние СК из регистров GPIO и записывает его в регистры ModBus
void ReadPCstate ();
// Читает команды состояния из регистров ModBus и устанавливает их в регистры GPIO
void SetPCstate ();

// Управление пинами контроллера
//
// Устанавливает состояние пинов процессора
void SetOutState(const uint8_t outNum, const uint8_t state);
// Читает состояние пинов процессора
bool GetOutState(const uint8_t outNum);

void Init ()
{
	// Очистка флагов режима мигания
	for (uint8_t flag = 0; flag < PCU_PC_NUM; flag++)
		BlinkingFlags[flag] = false;
	// Очистка ошибок
	PCstateErr = false;
	// Чтение периода таймера мигания
	pMBregs->GetRegisterValue(MB_T_BLINKING, &Tl);
	//
	BlinkingPhase = false;
	fSetPCstateAssepted = true;
}

void FreqIRQhandler()
{
	// Если выставление состояний СК разрешено
	if (fSetPCstateAssepted)
	{
		fSetPCstateAssepted = false;
		// Установка состояний СК в соответствии с кодами в регистрах ModBus
		SetPCstate ();
	}
	// Чтение состояний СК и устанока кодов состояний в регистры ModBus
	ReadPCstate();
}

void BlinkingTask(const bool ajust, const bool phase)
{	
	// Перезапуск таймера
	StartBlinkingTimer();
	
	if (ajust)
	{
		if (BlinkingPhase != phase)
			// Разрешение установки состояний СК из регистров ModBus в регистры GPIO
			fSetPCstateAssepted = true;
		
		// Смена фазы мигания на заданную в синхроимпульсе
		BlinkingPhase = phase;
	}
	else
	{
		// Смена фазы мигания
		BlinkingPhase = !BlinkingPhase;
		// Разрешение установки состояний СК из регистров ModBus в регистры GPIO
		fSetPCstateAssepted = true;
	}
}

void StartBlinkingTimer()
{
	// Чтение периода таймера мигания
	pMBregs->GetRegisterValue(MB_T_BLINKING, &Tl);
	// Установка периода таймера мигания
	BLINKING_TIM_PERIOD(Tl-1)
	// Запуск таймера
	START_BLINKING_TIM;
}

void StopBlinkingTimer()
{
	// Установка состояний СК в соответствии с кодами в регистрах ModBus
	SetPCstate ();
	// Остановка таймера
	STOP_BLINKING_TIM;
}

bool GetPCstate (uint8_t pcNum)
{
	if ( pcNum < 1 || pcNum > PCU_PC_NUM )					return false;
	
	return GetOutState(pcNum);
}

void SetPCstate(uint8_t pcNum, const PCstateCommands pcStateCode, const PCoffReasons reason)
{
	uint16_t	pcOFFreason;   // код причины отключения СК
	uint8_t		pcIndex = pcNum - 1;
	
	// Если входные значения вне диапазона
	if (pcStateCode != PC_SET_NOTHING && 
	    pcStateCode != PC_SET_ON && 
	    pcStateCode != PC_SET_OFF && 
	    pcStateCode != PC_SET_BLINKING &&
	    pcNum < 1 || pcNum > PCU_PC_NUM)
		return;
	
	// Если защитное отключение СК по оконному сумматору или не управляемости СК
	if (pcStateCode == PC_SET_OFF && 
		(reason == REASON_WIN_SUM_TRASHOLD || 
		 reason == REASON_WIN_SUM_TRASHOLD_NB ||
		 reason == REASON_UNCONTROL))
	{
		// Отмена режима мигания СК
		BlinkingFlags[pcIndex] = false;
		// Мгновенное выключение СК
		SetOutState (pcNum, OUT_PASSIVE);
		// Сохранение причины отклчюения для блокировки повторного включения 
		// без сброса причины (выключением СК)
		//pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcIndex, reason);
	}
	else
		// Запись в регистр команды установки состояния текущего СК
		pMBregs->SetRegisterValue(MB_PC1_SET_STATE + pcIndex, pcStateCode);
	
	// Если целевое состояние не "откл"
	if (pcStateCode != PC_SET_OFF)
		return;
	
	// Чтение причины отключения текущего СК
	pMBregs->GetRegisterValue(MB_PC1_TURN_OFF_RESON + pcIndex, &pcOFFreason);	
	
	// Если причина прошлого отключения "оконным сумматором по превышению тока" 
	// или пробой
	if (pcOFFreason == REASON_WIN_SUM_TRASHOLD_NB || 
		pcOFFreason == REASON_BREAKDOWN)
	{
		// Смена причины отключения, 
		// только если отключение по запуску (реле) рабочего режима
		if (reason == REASON_DEFAULT_STATE)
			pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcIndex, reason);
	}
	else
		pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcIndex, reason);
}

void SetAllPCstate(const PCstateCommands pcStateCode, const PCoffReasons reason)
{
	// Применение команды ко всем СК
	for (uint8_t pc = 1; pc <= PCU_PC_NUM; pc++)
		SetPCstate(pc, pcStateCode, reason);
}

// Читает состояние СК из регистров GPIO и записывает его в регистры ModBus
void ReadPCstate ()
{
	// Перебор всех СК
	for (uint8_t 	pcNum = 0; pcNum < PCU_PC_NUM; pcNum++)
	{
		// Если флаг мигания для СК установлен и СК замкнут
		if ( BlinkingFlags[pcNum] && GetOutState(pcNum + 1) )
			// Запись состояния "СК в режиме «мигание», замкнут" 
			pMBregs->SetRegisterValue(MB_PC1_STATE + pcNum, PC_STATE_BINKING_ON);
		// Если флаг мигания для СК установлен и СК разомкнут
		else if ( BlinkingFlags[pcNum] && !GetOutState(pcNum + 1) )
			// Запись состояния "СК в режиме «мигание», разомкнут" 
			pMBregs->SetRegisterValue(MB_PC1_STATE + pcNum, PC_STATE_BINKING_OFF);
		// Если состояние вывода управления текущего СК активное (замкнут)
		else if (GetOutState(pcNum + 1))
			// Запись состояния "СК замкнут"
			pMBregs->SetRegisterValue(MB_PC1_STATE + pcNum, PC_STATE_ON);
		// Если состояние вывода управления текущего СК пассивное (разомкнут)
		else
			// Запись состояния "СК разомкнут"
			pMBregs->SetRegisterValue(MB_PC1_STATE + pcNum, PC_STATE_OFF);
	}
}

// Читает команды состояния из регистров ModBus и устанавливает их в регистры GPIO
void SetPCstate ()
{
	uint16_t	pcStateCommand,// код команды установки состояния СК
				pcOFFreason;   // код причины отключения СК
	bool		pcState;		// текущее состояние СК
	
	// Перебор всех СК
	for (uint8_t pcNum = 0; pcNum < PCU_PC_NUM; pcNum++)
	{
		// Чтение команды установки состояния текущего СК
		pMBregs->GetRegisterValue(MB_PC1_SET_STATE + pcNum, &pcStateCommand);
		// Чтение причины отключения текущего СК
		pMBregs->GetRegisterValue(MB_PC1_TURN_OFF_RESON + pcNum, &pcOFFreason);
		
		// Если команда на замыкание СК и причина размыкания не обрыв и 
		// не КЗ и 
		// не перегрузка и
		// не блокиировка
		if (pcStateCommand == PC_SET_ON &&
		    pcOFFreason != REASON_WIN_SUM_TRASHOLD &&
			pcOFFreason != REASON_WIN_SUM_TRASHOLD_NB &&
		    pcOFFreason != REASON_OWERLOAD && 
		    pcOFFreason != REASON_UNCONTROL &&
			pcOFFreason != REASON_BREAKDOWN)
		{
			// Если выход сейчас разомкнут
			if ( !GetOutState(pcNum+1) )
			{
				// отключение реакции системы диагностики
				DU::StartDeadTime (pcNum + 1);
				// отключение измерения тока
				CMU::SetDeadCycleCurMeas (pcNum + 1);
				// отключение реакции оконного сумматора
				CMU::SetDeadHalfCycleWinSum(pcNum + 1);
			}
			
			BlinkingFlags[pcNum] = false;		// отмена режима мигания СК
			SetOutState(pcNum + 1, OUT_ACTIVE);// замыкание СК
			
			// Установка кода причины отключения "СК замкнут или в режиме мигания"
			pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcNum, REASON_ON_OR_BLNKING);
			pcStateCommand = PC_SET_NOTHING;	// Установка кода команды "Не менять состояние СК"
		}
		// Если команда на размыкание СК
		else if (pcStateCommand == PC_SET_OFF)
		{
			bool		outState = GetOutState(pcNum+1);
			// Если выход сейчас замкнут
			if ( outState )
			{
				// отключение реакции системы диагностики
				DU::StartDeadTime (pcNum + 1);
				// отключение измерения тока
				CMU::SetDeadCycleCurMeas (pcNum + 1);
			}
			
			BlinkingFlags[pcNum] = false;		// отмена режима мигания СК
			SetOutState(pcNum + 1, OUT_PASSIVE);// размыкание СК
			
			// Если нет класификатора причины размыкания
			if (pcOFFreason == REASON_ON_OR_BLNKING)
				// установка кода причины отключеня "CК разомкнут по команде мастера"
				pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcNum, REASON_COMMAND);
			
			// Если выход сейчас разомкнут и 
			// СК был разомкнут по перегрузке или оконному сумматору или неуправляемости
			if (!outState && 
				(pcOFFreason == REASON_OWERLOAD ||
				 pcOFFreason == REASON_WIN_SUM_TRASHOLD/* ||
				 pcOFFreason == REASON_UNCONTROL*/) )
				// установка кода причины отключеня "CК разомкнут по команде мастера"
				pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcNum, REASON_COMMAND);
			pcStateCommand = PC_SET_NOTHING;	// Установка кода команды "Не менять состояние СК"
		}
		// Если команда на установку режима мигания СК и 
		// причина размыкания не обрыв и 
		// не КЗ и
		// не перегрузка и
		// не блокиировка
		else if (pcStateCommand == PC_SET_BLINKING &&
		    pcOFFreason != REASON_WIN_SUM_TRASHOLD &&
			pcOFFreason != REASON_WIN_SUM_TRASHOLD_NB &&
		    pcOFFreason != REASON_OWERLOAD &&
		    pcOFFreason != REASON_UNCONTROL &&
			pcOFFreason != REASON_BREAKDOWN)
		{
			BlinkingFlags[pcNum] = true;		// установка режима мигания СК
			pcStateCommand = PC_SET_NOTHING;	// Установка кода команды "Не менять состояние СК"
			// Установка кода причины отключения "СК замкнут или в режиме мигания"
			pMBregs->SetRegisterValue(MB_PC1_TURN_OFF_RESON + pcNum, REASON_ON_OR_BLNKING);
		}
		// Если не команда удержания текущего состояния
		// то есть код коаманды вне диапазона
		else if (pcStateCommand != PC_SET_NOTHING)
		{
			PCstateErr = true;	// выставление флага ошибки
			pcStateCommand = PC_SET_NOTHING;	// Установка кода команды "Не менять состояние СК"
		}
		
		// Если для текущего СК активен режим мигания
		if (BlinkingFlags[pcNum])
		{
			// Чтение состояния текущего СК
			pcState = GetOutState(pcNum + 1);
			if (BlinkingPhase && !pcState)
			{
				CMU::SetDeadHalfCycleWinSum(pcNum + 1);	// отключение реакции оконного сумматора
				DU::StartDeadTime (pcNum + 1);		// отключение реакции системы диагностики
				CMU::SetDeadCycleCurMeas (pcNum + 1);	// отключение измерения тока
				
				SetOutState(pcNum + 1 ,OUT_ACTIVE);	// замыкание СК
			}
			else if (!BlinkingPhase && pcState)
			{
				DU::StartDeadTime (pcNum + 1);		// отключение реакции системы диагностики
				CMU::SetDeadCycleCurMeas (pcNum + 1);	// отключение измерения тока
				
				SetOutState(pcNum + 1 ,OUT_PASSIVE);	// размыкание СК
			}
		}
		
		// Запись в регистр команды установки состояния текущего СК
		pMBregs->SetRegisterValue(MB_PC1_SET_STATE + pcNum, pcStateCommand);
	}
}
				
void SetOutState(const uint8_t outNum, const uint8_t state)
{
	if (state != OUT_ACTIVE && state != OUT_PASSIVE)
		return;
	
	switch (outNum)
	{
	case 1:
		SET_OUT1_STATE(state);		// команда СК
		break;
	case 2:
		SET_OUT2_STATE(state);		// команда СК
		break;
	case 3:
		SET_OUT3_STATE(state);		// команда СК
		break;
	case 4:
		SET_OUT4_STATE(state);		// команда СК
		break;
	case 5:
		SET_OUT5_STATE(state);		// команда СК
		break;
	case 6:
		SET_OUT6_STATE(state);		// команда СК
		break;
	case 7:
		SET_OUT7_STATE(state);		// команда СК
		break;
	case 8:
		SET_OUT8_STATE(state);		// команда СК
		break;
	}
}
	
bool GetOutState(const uint8_t outNum)
{
	switch (outNum)
	{
	case 1:
		return GET_OUT1_STATE;
	case 2:
		return GET_OUT2_STATE;
	case 3:
		return GET_OUT3_STATE;
	case 4:
		return GET_OUT4_STATE;
	case 5:
		return GET_OUT5_STATE;
	case 6:
		return GET_OUT6_STATE;
	case 7:
		return GET_OUT7_STATE;
	case 8:
		return GET_OUT8_STATE;
	}
	return true;
}

#undef OFF_REASON_MASTER
#undef OFF_REASON_START
#undef OFF_REASON_BREAK
#undef OFF_REASON_SC
#undef OFF_REASON_ON_BLINK

} // CU