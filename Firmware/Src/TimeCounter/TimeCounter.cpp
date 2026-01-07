#include "TimeCounter.hpp"

TimeCounter::TimeCounter(const uint32_t irqFreq_Hz)
{
	double temp;
	
	temp = 1.0 * 1000000.0 / (double)irqFreq_Hz * 0.001;
	//temp = 1000.0 / (double)irqFreq_Hz;
	MSperTick = (uint16_t)temp;
	temp = (temp - MSperTick) * 1000;
	NSperTick = (uint16_t)temp;
	
	for (uint32_t id = T1; id < CountersNumb; id++)
	{
		hTimer[id].Counter = 0;
		hTimer[id].Lock = false;
		hTimer[id].InUse = false;
	}
}

TimeCounter::~TimeCounter()
{
}

bool TimeCounter::SetCounter_ms(const uint8_t ID, const uint32_t value)
{
	if (ID >= CountersNumb)
		return false;
	
	if (hTimer[ID].Lock == true)
		return false;
	else
		hTimer[ID].Lock = true;
	
	uint64_t	liTmp;

	if (MSperTick > 0)
		hTimer[ID].Counter = value / MSperTick;
	else if (NSperTick > 0)
	{
		liTmp = value * (NSperTick * 1000);
		if (liTmp <= 0xFFFFFFFF)
			hTimer[ID].Counter = (uint32_t)liTmp;
	}
	else			
		return false;
	
	hTimer[ID].InUse = true;
	hTimer[ID].Lock = false;
	return true;
}

bool TimeCounter::SetCounter_ns(const uint8_t ID, const uint32_t value)
{
	if (ID >= CountersNumb)
		return false;
	
	return false;
}

bool TimeCounter::ResetCounter_ms(const uint8_t ID, const uint32_t value)
{
	if (ID >= CountersNumb)
		return false;
	
	if (hTimer[ID].Lock == true)
		hTimer[ID].Lock = false;
	
	return SetCounter_ms (ID, value);
}

bool TimeCounter::ResetCounter_ns(const uint8_t ID, const uint32_t value)
{
	if (ID >= CountersNumb)
		return false;
	
	if (hTimer[ID].Lock == true)
		hTimer[ID].Lock = false;
	
	return SetCounter_ns (ID, value);
}

bool TimeCounter::CheckCounter(const uint8_t ID)
{
	if (!hTimer[ID].InUse)
		return false;
	
	if (hTimer[ID].Counter == 0)
		return true;
	else
		return false;
}

void TimeCounter::DeleteCounter(const uint8_t ID)
{
	if (ID >= CountersNumb)
		return;
	
	hTimer[ID].Lock = true;
	hTimer[ID].Counter = 0;
	hTimer[ID].InUse = false;
	hTimer[ID].Lock = false;
}

void TimeCounter::IRQ_Timer_Handler()
{
	for (uint32_t id = T1; id < CountersNumb; id++)
		if (hTimer[id].Counter > 0)
			hTimer[id].Counter--;
}