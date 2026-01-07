#ifndef _CPUTU_
#define _CPUTU_

#include "PCUkernelConf.hpp"
#include <stdint.h>

namespace CPUTU {	// CpuTemperatureUnit
/*
*/
//=============================================================================
//========================= CpuTemperatureUnit.cpp ============================
//
void Init ();
// Обработчик прерывания одного полупериода силовой синусоиды
void FreqIRQhandler();
// Обработчик прерывания регулярного преобразования АЦП
// Vmeasure: значение АЦП датчика температуры
void VmeasuringIRQhandler(const uint16_t Vmeasure);
// Задача для цикла многозадачности
// Выполняется расчет температуры каждые полторы секунды
void Task();
//=============================================================================


} // CPUTU
#endif	// _CPUTU_