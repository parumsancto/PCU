
#ifndef _SIMPLE_MOVING_AVERAGE_INCLUDED_
#define _SIMPLE_MOVING_AVERAGE_INCLUDED_

#include <stdint.h>
//#include <stdio.h>
#include <math.h>
#include <queue>

//
struct SMA8context
{
public:
	SMA8context() {
		pBuf = new std::queue <uint8_t>;
		Sum = 0;
		AvgVal = 0;
	}
	//
	void Clean () {
		// Очистка буфера
		while (!pBuf->empty())
			pBuf->pop();
		// Очистка суммы буферезированных значений
		Sum = 0;
		AvgVal = 0;
	}
	// Ширина окна 1 .. 65535
	uint16_t			WindowLength;
	// =======================================================================
	// Буфер для значений длиной 16 бит
	std::queue <uint8_t> *	pBuf;
	// Сумма всех значений из буфера
	uint32_t			Sum;
	// =======================================================================
	// 
	// Усредненное значение
	float			AvgVal;
};
//
struct SMA16context
{
public:
	SMA16context() {
		pBuf = new std::queue <uint16_t>;
		Sum = 0;
		AvgVal = 0;
	}
	//
	void Clean () {
		// Очистка буфера
		while (!pBuf->empty())
			pBuf->pop();
		// Очистка суммы буферезированных значений
		Sum = 0;
		AvgVal = 0;
	}
	// Ширина окна 1 .. 65535
	uint16_t			WindowLength;
	// =======================================================================
	// Буфер для значений длиной 16 бит
	std::queue <uint16_t> *	pBuf;
	// Сумма всех значений из буфера
	uint32_t			Sum;
	// =======================================================================
	// 
	// Усредненное значение
	float			AvgVal;
};

//
struct SMA32context
{
public:
	SMA32context() {
		pBuf = new std::queue <uint32_t>;
		Sum = 0;
		AvgVal = 0;
	}
	//
	void Clean () {
		// Очистка буфера
		while (!pBuf->empty())
			pBuf->pop();
		// Очистка суммы буферезированных значений
		Sum = 0;
		AvgVal = 0;
	}
	// Ширина окна 1 .. 65535
	uint16_t			WindowLength;
	// =======================================================================
	// Буфер для значений длиной 16 бит
	std::queue <uint32_t> *	pBuf;
	// Сумма всех значений из буфера
	uint64_t			Sum;
	// =======================================================================
	// 
	// Усредненное значение
	float			AvgVal;
};

//
class SimpleMovingAverage
{
public:
	// valueBitSize: размер усредняемых значений в битах
	//			 (максимальный возможный размер одного значения)
	// windowLength: ширина окна усреднения 
	// autofill:	true - при первом вызове Push() произойдет автозаполнение 
	//			массива устреднения переданым в Push значением,
	//			flalse - не произойдет.
	explicit SimpleMovingAverage(const uint8_t valueBitSize = 0, const uint16_t windowLength = 0, const bool autofill = true);
	~SimpleMovingAverage();
	
public:
	// Инициализирует скользящую среднюю. Выделяется память под буфер.
	// При повторном вызове - память освобождается и выделяется под новые нужды.
	// valueBitSize: размер усредняемых значений в битах
	//			 (максимальный возможный размер одного значения)
	// windowLength: ширина окна усреднения 
	bool Init(const uint8_t valueBitSize, const uint16_t windowLength, const bool autofill = true);
	// Добавляет новое значение в массив для усреднения
	void Push (const uint8_t val_8);
	void Push (const uint16_t val_16);
	void Push (const uint32_t val_32);
	// Возвращает текущее значение средней 
	// (значение средней адекватно даже если массив усреднения 
	// не полностью заполнен)
	inline uint32_t GetAvg () const {
		if (pCntx8 != NULL)
			return lround(pCntx8->AvgVal);
		else if (pCntx16 != NULL)
			return lround(pCntx16->AvgVal);
		else if (pCntx32 != NULL)
			return lround(pCntx32->AvgVal);
		else
			return NULL;
	}
	inline float fGetAvg () const {
		if (pCntx8 != NULL)
			return pCntx8->AvgVal;
		else if (pCntx16 != NULL)
			return pCntx16->AvgVal;
		else if (pCntx32 != NULL)
			return pCntx32->AvgVal;
		else
			return NULL;
	}
	// Возвращает последнее, записанное в массив для усреднений, значение
	inline uint32_t Back () const {
		if (pCntx8 != NULL && pCntx8->pBuf->size() > 0)
			return pCntx8->pBuf->back();
		else if (pCntx16 != NULL && pCntx16->pBuf->size() > 0)
			return pCntx16->pBuf->back();
		else if (pCntx32 != NULL && pCntx32->pBuf->size() > 0)
			return pCntx32->pBuf->back();
		else
			return NULL;
	}
	
	inline uint16_t Size () const {
		if (pCntx8 != NULL)
			return pCntx8->WindowLength;
		else if (pCntx16 != NULL)
			return pCntx16->WindowLength;
		else if (pCntx32 != NULL)
			return pCntx32->WindowLength;
		else
			return NULL;
	}

	inline void Clean () {
		if (pCntx8 != NULL)
			return pCntx8->Clean();
		else if (pCntx16 != NULL)
			return pCntx16->Clean();
		else if (pCntx32 != NULL)
			return pCntx32->Clean();
		else
			return;
	}
public:
	
private:
	// Флаг автозаполнения
	bool				Autofill;
	// Размер принимаемых значений (в битах)
	uint8_t			ValueSize;
	// Указатели на массивы с данными для усреднения
	SMA8context		*pCntx8;
	SMA16context		*pCntx16;
	SMA32context		*pCntx32;
	
private:
	// Освобождает память, выделенную при инициализации
	void DeInit ();
};

#endif // _SIMPLE_MOVING_AVERAGE_INCLUDED_