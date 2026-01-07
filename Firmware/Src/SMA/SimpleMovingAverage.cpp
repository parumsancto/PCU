#include "SimpleMovingAverage.hpp"

SimpleMovingAverage::SimpleMovingAverage(const uint8_t valueBitSize, const uint16_t windowLength, const bool autofill)
:	pCntx8(NULL),
	pCntx16(NULL),
	pCntx32(NULL)
{
	Autofill = autofill;
	// Если размер усредняемого значения в допустимом диапазоне
	if (valueBitSize > 0 && valueBitSize <= 32)
		// Выделение памяти под буфер усреднения
		Init(valueBitSize, windowLength, autofill);
	// Если размер усредняемого значения вне допустимого диапазона
	else
		// Запись кода ошибки инициализации
		ValueSize = 0;
}

SimpleMovingAverage::~SimpleMovingAverage()
{
	DeInit();
}

bool SimpleMovingAverage::Init(const uint8_t valueBitSize, const uint16_t windowLength, const bool autofill)
{	
	// Освобождение памяти
	DeInit();
	
	Autofill = autofill;
	
	// Если усредняемое значение в диапазоне 0 ... 255
	if (valueBitSize > 0 && valueBitSize <= 8)
	{ 
		ValueSize = 8;
		pCntx8 = new SMA8context;
		pCntx8->WindowLength = windowLength;
	}
	// Если усредняемое значение в диапазоне 0 ... 65 535
	else if (valueBitSize > 8 && valueBitSize <= 16)
	{
		ValueSize = 16;
		pCntx16 = new SMA16context;
		pCntx16->WindowLength = windowLength;
		
	}
	// Если усредняемое значение в диапазоне 0 ... 4 294 967 295
	else if (valueBitSize > 16 && valueBitSize <= 32)
	{
		ValueSize = 32;
		pCntx32 = new SMA32context;
		pCntx32->WindowLength = windowLength;
	}
	// Если размер усредняемого значения вне допустимого диапазона 
	else
	{
		ValueSize = 0;
		return false;
	}
	
	return true;
}    

void SimpleMovingAverage::DeInit()
{
	if (pCntx8 != NULL)
	{
		delete pCntx8;
		pCntx8 = NULL;
	}
	
	if (pCntx16 != NULL)
	{
		delete pCntx16;
		pCntx16 = NULL;
	}	
	if (pCntx32 != NULL)
	{
		delete pCntx32;
		pCntx32 = NULL;
	}
}

void SimpleMovingAverage::Push (const uint8_t val_8)
{
	// Если буфер для усреднения не выделен
	if (ValueSize == 0)	return;
	
	// Если уровень заполнения буфера равен ширине окна усреднения (буфер полон)
	if (pCntx8->pBuf->size() == pCntx8->WindowLength)
	{
		// Вычитание из суммы самого старого значения из буфера
		pCntx8->Sum -= pCntx8->pBuf->front();
		// Сложение суммы и самого нового значения (полученного)
		pCntx8->Sum += val_8;
		// Удаление самого старого значения из буфера 
		pCntx8->pBuf->pop();
		// Добавление в буфер нового значения (полученного)
		pCntx8->pBuf->push(val_8);
	}
	// Если уровень заполнения буфера меньше ширины окна усреднения
	// и активно автозаполнение
	else if (pCntx8->pBuf->size() < pCntx8->WindowLength && Autofill)
		// Заполнение буфера одним (полученым) значением
		while(pCntx8->pBuf->size() < pCntx8->WindowLength)
		{
			// Вставка значения в буфер
			pCntx8->pBuf->push(val_8);
			// Инкремент суммы буферезированных значений 
			// на вставленное значение
			pCntx8->Sum += val_8;
		}
	// Если уровень заполнения буфера меньше ширины окна усреднения
	// и не активно автозаполнение
	else if (pCntx8->pBuf->size() < pCntx8->WindowLength && !Autofill)
	{
		// Сложение суммы и самого нового значения (полученного)
		pCntx8->Sum += val_8;
		// Добавление в буфер нового значения (полученного)
		pCntx8->pBuf->push(val_8);
	}
	// Если состояниебуфера не определено. (буфер перепонен)
	else
		pCntx8->Clean();
	
	// Расчет текущего скользящего среднего значения
	pCntx8->AvgVal = (float)pCntx8->Sum / (float)pCntx8->pBuf->size();
}

void SimpleMovingAverage::Push (const uint16_t val_16)
{
	// Если буфер для усреднения не выделен
	if (ValueSize == 0)	return;
	
	// Если уровень заполнения буфера равен ширине окна усреднения (буфер полон)
	if (pCntx16->pBuf->size() == pCntx16->WindowLength)
	{
		// Вычитание из суммы самого старого значения из буфера
		pCntx16->Sum -= pCntx16->pBuf->front();
		// Сложение суммы и самого нового значения (полученного)
		pCntx16->Sum += val_16;
		// Удаление самого старого значения из буфера 
		pCntx16->pBuf->pop();
		// Добавление в буфер нового значения (полученного)
		pCntx16->pBuf->push(val_16);
	}
	// Если уровень заполнения буфера меньше ширины окна усреднения
	// и активно автозаполнение
	else if (pCntx16->pBuf->size() < pCntx16->WindowLength && Autofill)
		// Заполнение буфера одним (полученым) значением
		while(pCntx16->pBuf->size() < pCntx16->WindowLength)
		{
			// Вставка значения в буфер
			pCntx16->pBuf->push(val_16);
			// Инкремент суммы буферезированных значений 
			// на вставленное значение
			pCntx16->Sum += val_16;
		}
	// Если уровень заполнения буфера меньше ширины окна усреднения
	// и не активно автозаполнение
	else if (pCntx16->pBuf->size() < pCntx16->WindowLength && !Autofill)
	{
		// Сложение суммы и самого нового значения (полученного)
		pCntx16->Sum += val_16;
		// Добавление в буфер нового значения (полученного)
		pCntx16->pBuf->push(val_16);
	}
	// Если состояниебуфера не определено. (буфер перепонен)
	else
	{
		pCntx16->Clean();
		/*// Очистка буфера
		while (!pCntx16->pBuf->empty())
			pCntx16->pBuf->pop();
		// Очистка суммы буферезированных значений
		pCntx16->Sum = 0;
		*/
	}
	/*
	{
		queue <uint16_t> empty;
		pBuf16->swap(empty);
	}
	*/
	
	// Расчет текущего скользящего среднего значения
	pCntx16->AvgVal = (float)pCntx16->Sum / (float)pCntx16->pBuf->size();
}

void SimpleMovingAverage::Push (const uint32_t val_32)
{
	// Если буфер для усреднения не выделен
	if (ValueSize == 0)	return;
	
	// Если уровень заполнения буфера равен ширине окна усреднения (буфер полон)
	if (pCntx32->pBuf->size() == pCntx32->WindowLength)
	{
		// Вычитание из суммы самого старого значения из буфера
		pCntx32->Sum -= pCntx32->pBuf->front();
		// Сложение суммы и самого нового значения (полученного)
		pCntx32->Sum += val_32;
		// Удаление самого старого значения из буфера 
		pCntx32->pBuf->pop();
		// Добавление в буфер нового значения (полученного)
		pCntx32->pBuf->push(val_32);
	}
	// Если уровень заполнения буфера меньше ширины окна усреднения
	// и активно автозаполнение
	else if (pCntx32->pBuf->size() < pCntx32->WindowLength && Autofill)
		// Заполнение буфера одним (полученым) значением
		while(pCntx32->pBuf->size() < pCntx32->WindowLength)
		{
			// Вставка значения в буфер
			pCntx32->pBuf->push(val_32);
			// Инкремент суммы буферезированных значений 
			// на вставленное значение
			pCntx32->Sum += val_32;
		}
	// Если уровень заполнения буфера меньше ширины окна усреднения
	// и не активно автозаполнение
	else if (pCntx32->pBuf->size() < pCntx32->WindowLength && !Autofill)
	{
		// Сложение суммы и самого нового значения (полученного)
		pCntx32->Sum += val_32;
		// Добавление в буфер нового значения (полученного)
		pCntx32->pBuf->push(val_32);
	}
	// Если состояние буфера не определено. (буфер перепонен)
	else
		pCntx32->Clean();
	
	// Расчет текущего скользящего среднего значения
	pCntx32->AvgVal = (float)pCntx32->Sum / (float)pCntx32->pBuf->size();
}