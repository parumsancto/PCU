
#ifndef _MOVING_HARMONIC_MEAN_INCLUDED_
#define _MOVING_HARMONIC_MEAN_INCLUDED_

#include <stdint.h>
//#include <stdio.h>
#include <math.h>
#include <queue>


//
class MovingHarmonicMean
{
public:
	// windowLength: ширина окна усреднения 
	// autofill:	true - при первом вызове Push() произойдет автозаполнение 
	//			массива устреднения переданым в Push значением,
	//			flalse - не произойдет.
	explicit MovingHarmonicMean(const uint16_t windowLength = 0, const bool autofill = true)
	:	WindowLength (windowLength),
		Autofill(autofill)
		
	{
		// Выделение памяти под буфер усреднения
		Init(windowLength, autofill);
	}

	~MovingHarmonicMean()
	{
		DeInit();
	}
	
public:
	// Инициализирует скользящую среднюю. Выделяется память под буфер.
	// При повторном вызове - память освобождается и выделяется под новые нужды.
	// windowLength: ширина окна усреднения 
	bool Init(const uint16_t windowLength, const bool autofill = true)
	{	
		// Освобождение памяти
		DeInit();
		
		WindowLength = windowLength;
		Autofill = autofill;
		
		Sum = 0;
		AvgVal = 0;
		
		return true;
	} 

	// Добавляет новое значение в массив для усреднения
	void Push (const uint32_t val)
	{
		if ( val == 0 )			return;

		float 	ftemp = 1.0 / (float)val;
		uint16_t	bufSize = Buf.size();
		
		// Если уровень заполнения буфера равен ширине окна усреднения (буфер полон)
		if ( bufSize == WindowLength )
		{
			// Вычитание из суммы самого старого значения из буфера
			Sum -= Buf.front();
			// Сложение суммы и обратного самому новому значению
			Sum += ftemp;
			// Удаление самого старого значения из буфера 
			Buf.pop();
			// Добавление в буфер обратного самому новому значению
			Buf.push( ftemp );
		}
		// Если уровень заполнения буфера меньше ширины окна усреднения
		// и активно автозаполнение
		else if (bufSize < WindowLength && Autofill)
		{
			// Заполнение буфера одним (полученым) значением
			while(Buf.size() < WindowLength)
			{
				// Заполнение буфера
				Buf.push( ftemp );
				// Инкремент суммы буферезированных значений 
				// на вставленное значение
				Sum += ftemp;
			}
		}
		// Если уровень заполнения буфера меньше ширины окна усреднения
		// и не активно автозаполнение
		else if (bufSize < WindowLength && !Autofill)
		{
			// Сложение суммы и обратного самому новому значению
			Sum += ftemp;
			// Добавление в буфер обратного самому новому значению
			Buf.push( ftemp );
		}
		// Если состояние буфера не определено. (буфер перепонен)
		else
			Clean();
		
		if ( Sum == 0 )
			AvgVal = 0;
		else
		{
			// Расчет текущего скользящего среднего значения
			AvgVal = (float)Buf.size() / Sum;
		}
	}
	// Возвращает текущее значение средней 
	// (значение средней адекватно даже если массив усреднения 
	// не полностью заполнен)
	inline float GetAvg () const { return AvgVal; }
	
	// Возвращает последнее, записанное в массив для усреднений, значение
	inline uint32_t Back () const {
		if ( Buf.size() > 0 )
			return (uint32_t) (1.0 / Buf.back());
		else
			return NULL;
	}
	
	//
	inline uint16_t Size () const { return WindowLength; }

	//
	void Clean ()
	{
		// Очистка буфера
		while ( !Buf.empty() )
			Buf.pop();
		
		// Очистка суммы буферезированных значений
		Sum = 0;
		AvgVal = 0;
	}
public:
	
private:
	// Флаг автозаполнения
	bool				Autofill;

	// Ширина окна 1 .. 65535
	uint16_t			WindowLength;
	// =======================================================================
	// Буфер для значений
	std::queue <float> 		Buf;
	// Сумма всех значений из буфера
	float			Sum;
	// =======================================================================
	// 
	// Усредненное значение
	float			AvgVal;
	
private:
	// Освобождает память, выделенную при инициализации
	void DeInit ()
	{
		// Очистка буфера
		while ( !Buf.empty() )
			Buf.pop();
	}
};

#endif // _MOVING_HARMONIC_MEAN_INCLUDED_