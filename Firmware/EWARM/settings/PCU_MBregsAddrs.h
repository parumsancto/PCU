#ifndef _PCU_MB_REGS_ADDRS_
#define _PCU_MB_REGS_ADDRS_

// Определение адресов ModBus Holding Registers Блока Силовых Контактов
// Согласно ДКР.БСК.ПА.12
//
// Сдвиг ModBus адреса БСК (адрес=сдвиг+адрес_с_адаптера)
#define MB_ADDR_SHIFT				0
// Идентификатор типа устройства(всегда 1 для всех БСК).
#define MB_ID            			1
// Device revision процессора БУШ, младшие байты
#define MB_DEV_REV					2
// Device identifier процессора БУШ, старшие байты
#define MB_DEV_ID					3
// Серийный номер БСК 
#define MB_SN            			4
// Версия ПО БСК
#define MB_SOFWARE_VERSION			5
// CRC ПО БСК, старший байт
#define MB_CRC_SOFTWARE_HI			6
// CRC ПО БСК, младший байт
#define MB_CRC_SOFTWARE_LOW			7
// Результат проверки CRC ПО БСК
/*
Проверка CRC ПО БСК выполняется путём вычисления неизменяемой части кода ПО БСК 
// и сверки его с значением CRC, вычисленным и записанным при производстве, 
// после сброса МС и по команде от MS. Регистр результата проверки CRC ПО БСК 
// может содержать:
1 – 	проверка успешно выполнена после MC reset
2 – 	CRC ПО БСК не совпадает.
*/
#define MB_CHECK_SOFTWARE_CRC_RESULT	8
// Регистр сброса процессора и перегрузки БСК
#define MB_RESET_COMMAND				9
// Код причины перезагрузки МС
#define MB_RESET_SOURCE				10
// Скорость интерфейса RS485 / 100
#define MB_BAUDRATE      			11
// Количество стоп бит 1 или 2
#define MB_STOP_BITS				12
// Напряжение питания процессора (низковольтной части) Vbsk , мА
#define MB_V_BSK					13
// Количество ошибок CRC в принятых пакетах
#define MB_CRC_ERR_COUNT				14
// Интервал времени подсчёта ошибок CRC, мин
#define MB_TRASH_PACETS_NUM			15
// Верхний порог температуры процессора БСК, °C. 30 … 80. 
#define MB_TEMPERATURE_HI_TRESHOLD		16
// Температура процессора БСК, °C
#define MB_TEMPERATURE				17
// Максимальная мощность СК, Вт. Заводское ограничение.
#define MB_P_PC_MAX					18
// Максимально допустимое время между запросами мастера сети, мс.
#define MB_T_MASTER_REQUEST			19
// Режим работы БСК. 0 – СТОП, 1 – работа, 2 – калибровка измерителя напряжения, 3 - …
#define MB_PCU_OPMODE				20
// Количество перезаписей flash памяти для хранения энергонезависимых настроек БСК
#define MB_FLASH_WRITE_CYCLES_NUM	21
// Регистр команд ПО БСК
#define MB_PCU_COMMANDS				22
// Регистр максимального времени удержания одинаковых команд сотояния СК
#define MB_PC_STATE_CHANGE_TIMEOUT	23
// ... 23 - 99 резерв 
/* Регистры чтения текущего состоя СК с 1 по 8
Состояние каждого СК кодируется числом от 0 до 3. 
0)	неопределённое состояние. Выставляется после пуска БСК до первого измерения состояния.
1)	СК замкнут.
2)	СК разомкнут.
3)	СК в режиме «мигание».
*/
#define MB_PC1_STATE				100
#define MB_PC2_STATE				101
#define MB_PC3_STATE				102
#define MB_PC4_STATE				103
#define MB_PC5_STATE				104
#define MB_PC6_STATE				105
#define MB_PC7_STATE				106
#define MB_PC8_STATE				107
// Битовый регистр значений Uk для всех СК
// Шифруются битами младшего байта слова с 0 по 7 (СК 1 - 8).
#define MB_UK_VOTLTAGE				108
// Мощность, (измеренная на СК с 1 по 8) / 10, Вт
#define MB_PC1_POWER				109
#define MB_PC2_POWER				110
#define MB_PC3_POWER				111
#define MB_PC4_POWER				112
#define MB_PC5_POWER				113
#define MB_PC6_POWER				114
#define MB_PC7_POWER				115
#define MB_PC8_POWER				116
/* Регистр установки состояния СК с 1 по 8 
Коды команд управления СК:
0)	не менять состояние СК.
1)	замкнуть СК.
2)	разомкнуть СК.
3)	активировать режим мигания.
*/
#define MB_PC1_SET_STATE				117
#define MB_PC2_SET_STATE				118
#define MB_PC3_SET_STATE				119
#define MB_PC4_SET_STATE				120
#define MB_PC5_SET_STATE				121
#define MB_PC6_SET_STATE				122
#define MB_PC7_SET_STATE				123
#define MB_PC8_SET_STATE				124
/*
Причины отключений СК с 1 по 8 
Коды причин отключения описаны в enum PCoffReasons
*/
#define MB_PC1_TURN_OFF_RESON			125
#define MB_PC2_TURN_OFF_RESON			126
#define MB_PC3_TURN_OFF_RESON			127
#define MB_PC4_TURN_OFF_RESON			128
#define MB_PC5_TURN_OFF_RESON			129
#define MB_PC6_TURN_OFF_RESON			130
#define MB_PC7_TURN_OFF_RESON			131
#define MB_PC8_TURN_OFF_RESON			132
// Ограниченная мощность СК с 1 по 8, Вт 
#define MB_PC1_SET_POWER_TRASHOLD		133
#define MB_PC2_SET_POWER_TRASHOLD		134
#define MB_PC3_SET_POWER_TRASHOLD		135
#define MB_PC4_SET_POWER_TRASHOLD		136
#define MB_PC5_SET_POWER_TRASHOLD		137
#define MB_PC6_SET_POWER_TRASHOLD		138
#define MB_PC7_SET_POWER_TRASHOLD		139
#define MB_PC8_SET_POWER_TRASHOLD		140
// Максимальная зафиксированная мощность через СК с 1 по 8, Вт
#define MB_PC1_MAX_POWER				141
#define MB_PC2_MAX_POWER				142
#define MB_PC3_MAX_POWER				143
#define MB_PC4_MAX_POWER				144
#define MB_PC5_MAX_POWER				145
#define MB_PC6_MAX_POWER				146
#define MB_PC7_MAX_POWER				147
#define MB_PC8_MAX_POWER				148
// Период мигания СК для режима «мигание», мс
#define MB_T_BLINKING				149
// Воздействие на реле коммутации силовой фазы БСК
#define MB_WDG_STATE				150
// Разрешение автоматически выключать силовое реле при пробое СК
#define MB_WDG_OFF_BREAKDOWN		151
// Разрешение автоматически выключать силовое реле при превышении значения 
// оконного сумматора (измерителя тока)
#define MB_WDG_OFF_WIN_SUM			152
// ... 150 - 199 резерв

// Режим подсистемы измерения напряжения.
// 0 – рабочий, 1 – калибровка, 2 – сохранить коэффициент, 3 - ошибка при сохранении коэфициента. 
#define MB_POWER_IN_OPMODE			200
// Ширина окна усреднения напряжения входной фазы. 10 … 200
#define MB_V_AVG_WINDOW_LEN			201
// Частота питающей СК фазы, Гц.
#define MB_POWER_FREQ				202
// Измеренное напряжение с трансформатора напряжения входной фазы (усредненное), мВ
#define MB_V_TRANS_POWER_IN_AVG		203
// Напряжение входной фазы * 100, В 
#define MB_V_POWER_IN				204
// Коэффициент преобразования трансформатора напряжения * 10^4
#define MB_POWER_IN_K				205 
// Количество точек измерения напряжения на полуволну
#define MB_POINTS_PER_HALF_WAWE		206
// Нижний рабочий порог входной фазы
#define MB_PC_VOLTAGE_LOW_TRASHOLD		207
// Верхний рабочий порог входной фазы
#define MB_PC_VOLTAGE_HI_TRASHOLD		208
// Калибровочное напряжение №1 * 100
#define MB_CALIBR_1_V				209
// Состояние калибровочного напряжения №1. 
// 0 – ожидание ввода, 1 – удержание введенного значения, 
// 2 – команда сохранить, 3 – команда очистить.
#define MB_CALIBR_1_MODE				210
// Отклонение коэффициента №1 от среднего по всем коэффициентам * 1000
#define MB_CALIBR_1_DEVIATION			211
// Регистры 211-213, 214-216, 217-219 аналогично регистрам 208-210
#define MB_CALIBR_2_V				212
#define MB_CALIBR_2_MODE				213
#define MB_CALIBR_2_DEVIATION			214
#define MB_CALIBR_3_V				215
#define MB_CALIBR_3_MODE				216
#define MB_CALIBR_3_DEVIATION			217
#define MB_CALIBR_4_V				218
#define MB_CALIBR_4_MODE				219
#define MB_CALIBR_4_DEVIATION			220
// ...
// Режим подсистемы измерения тока
#define MB_CURRENT_MEAS_OPMODE		300
// Ёмкость оконных сумматоров
#define MB_WIN_SUM_SIZE				301
// Количество периодов интегрирования
#define MB_INTEGR_PERIODS			302
// Номинал первого эталонного сопротивления
#define MB_RPC1					303
// Номинал второго эталонного сопротивления
#define MB_RPC2					304
// Номинал третьего эталонного сопротивления
#define MB_RPC3					305
// Номинал четвертого эталонного сопротивления
#define MB_RPC4					306
// Ток в каналах
#define MB_CURRENT_CH1				307
#define MB_CURRENT_CH2				308
#define MB_CURRENT_CH3				309
#define MB_CURRENT_CH4				310
#define MB_CURRENT_CH5				311
#define MB_CURRENT_CH6				312
#define MB_CURRENT_CH7				313
#define MB_CURRENT_CH8				314
// Показания АЦП (эффективное значение) в каналах 
#define MB_ADC_CH1					315
#define MB_ADC_CH2					316
#define MB_ADC_CH3					317
#define MB_ADC_CH4					318
#define MB_ADC_CH5					319
#define MB_ADC_CH6					320
#define MB_ADC_CH7					321
#define MB_ADC_CH8					322
// Коэффициенты преобразования измерителей тока
#define MB_KI_CH1					323
#define MB_KI_CH2					324
#define MB_KI_CH3					325
#define MB_KI_CH4					326
#define MB_KI_CH5					327
#define MB_KI_CH6					328
#define MB_KI_CH7					329
#define MB_KI_CH8					330
// Уровень нуля измерителей тока
#define MB_ADC_LEV0_CH1				331
#define MB_ADC_LEV0_CH2				332
#define MB_ADC_LEV0_CH3				333
#define MB_ADC_LEV0_CH4				334
#define MB_ADC_LEV0_CH5				335
#define MB_ADC_LEV0_CH6				336
#define MB_ADC_LEV0_CH7				337
#define MB_ADC_LEV0_CH8				338
// Измерительное сопротивление (Rs) измерителей тока  
#define MB_RS_CH1					339
#define MB_RS_CH2					340
#define MB_RS_CH3					341
#define MB_RS_CH4					342
#define MB_RS_CH5					343
#define MB_RS_CH6					344
#define MB_RS_CH7					345
#define MB_RS_CH8					346
// Предельное значение для оконных сумматоров
#define MB_WIN_SUM_TRASHOLD			347
// Значения оконных сумматоров
#define MB_WIN_SUM_CH1				348
#define MB_WIN_SUM_CH2				349
#define MB_WIN_SUM_CH3				350
#define MB_WIN_SUM_CH4				351
#define MB_WIN_SUM_CH5				352
#define MB_WIN_SUM_CH6				353
#define MB_WIN_SUM_CH7				354
#define MB_WIN_SUM_CH8				355
// ...
// Система  диагностики
// СК1 - КЛ
#define MB_PC1_LC					400
// СК1 - ККЛ
#define MB_PC1_CLC					401
// СК1 - зарезервировано
#define MB_PC1_RESERVED				402
// СК1 - Ркз
#define MB_PC1_PSC					403
// СК1 - Р1
#define MB_PC1_P1					404
// СК1 - Umin
#define MB_PC1_UMIN					405
// СК1 - Umax                             
#define MB_PC1_UMAX					406
// СК1 - тип сигнала
#define MB_PC1_TYPE					407
// СК1 - код диагностики
#define MB_PC1_DIAG_CODE				408
// ...
// СК2, аналогично СК1
#define MB_PC2_LC					410
#define MB_PC2_CLC					411
#define MB_PC2_RESERVED				412
#define MB_PC2_PSC					413
#define MB_PC2_P1					414
#define MB_PC2_UMIN					415                           
#define MB_PC2_UMAX					416
#define MB_PC2_TYPE					417
#define MB_PC2_DIAG_CODE				418
// ...
// СК3, аналогично СК1
#define MB_PC3_LC					420
#define MB_PC3_CLC					421
#define MB_PC3_RESERVED				422
#define MB_PC3_PSC					423
#define MB_PC3_P1					424
#define MB_PC3_UMIN					425                           
#define MB_PC3_UMAX					426
#define MB_PC3_TYPE					427
#define MB_PC3_DIAG_CODE				428
// ...
// СК4, аналогично СК1
#define MB_PC4_LC					430
#define MB_PC4_CLC					431
#define MB_PC4_RESERVED				432
#define MB_PC4_PSC					433
#define MB_PC4_P1					434
#define MB_PC4_UMIN					435                           
#define MB_PC4_UMAX					436
#define MB_PC4_TYPE					437
#define MB_PC4_DIAG_CODE				438
// ...
// СК5, аналогично СК1
#define MB_PC5_LC					440
#define MB_PC5_CLC					441
#define MB_PC5_RESERVED				442
#define MB_PC5_PSC					443
#define MB_PC5_P1					444
#define MB_PC5_UMIN					445                           
#define MB_PC5_UMAX					446
#define MB_PC5_TYPE					447
#define MB_PC5_DIAG_CODE				448
// ...
// СК6, аналогично СК1
#define MB_PC6_LC					450
#define MB_PC6_CLC					451
#define MB_PC6_RESERVED				452
#define MB_PC6_PSC					453
#define MB_PC6_P1					454
#define MB_PC6_UMIN					455                           
#define MB_PC6_UMAX					456
#define MB_PC6_TYPE					457
#define MB_PC6_DIAG_CODE				458
// ...
// СК7, аналогично СК1
#define MB_PC7_LC					460
#define MB_PC7_CLC					461
#define MB_PC7_RESERVED				462
#define MB_PC7_PSC					463
#define MB_PC7_P1					464
#define MB_PC7_UMIN					465                           
#define MB_PC7_UMAX					466
#define MB_PC7_TYPE					467
#define MB_PC7_DIAG_CODE				468
// ...
// СК8, аналогично СК1
#define MB_PC8_LC					470
#define MB_PC8_CLC					471
#define MB_PC8_RESERVED				472
#define MB_PC8_PSC					473
#define MB_PC8_P1					474
#define MB_PC8_UMIN					475                           
#define MB_PC8_UMAX					476
#define MB_PC8_TYPE					477
#define MB_PC8_DIAG_CODE				478
// ...

#endif	// _PCU_MB_REGS_ADDRS_