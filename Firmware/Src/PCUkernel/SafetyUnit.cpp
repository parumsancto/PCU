#include "SafetyUnit.h"

#include "math.h"

#include "MBtask.hpp"
#include "CommutationUnit.h"


namespace SU {	// SafetyUnit

uint32_t		TmrPoint = 0;

uint32_t		AllPcState,
				AllPcStateChangeTic = HAL_GetTick();

// 
void StartMasterRequestDelay ()
{
	uint16_t		Treq;
	
	// Чтение максимально допустимого времени между запросами мастера сети
	pMBregs->GetRegisterValue(MB_T_MASTER_REQUEST, &Treq);
	// Установка таймера на считанное время
	TmrPoint = HAL_GetTick () + Treq;
}

//
bool IsMasterRequestDelayOver ()
{
	return HAL_GetTick() >= TmrPoint;
}



void SetTargetPcState ( const uint32_t state )
{
	if ( AllPcState != state )
		AllPcStateChangeTic = HAL_GetTick();
	
	AllPcState = state;
}

void ResetTargetPcState ()
{
	AllPcStateChangeTic = HAL_GetTick();
}

bool IsTargetPcStateNotChange ()
{
	uint16_t		t;
	
	// Чтение максимально допустимого времени
	pMBregs->GetRegisterValue(MB_PC_STATE_CHANGE_TIMEOUT, &t);
	//t = 48;
	
	if ( t == 3601 )
		return false;
	else
		return (HAL_GetTick() - AllPcStateChangeTic)/1000 > t;
}

} // SU