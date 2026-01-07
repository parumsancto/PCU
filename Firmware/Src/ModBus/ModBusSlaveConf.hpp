#ifndef _MODBUS_CONF_
#define _MODBUS_CONF_

#define _EX_HOLDING_REGISTERS_//_SRAM_HOLDING_REGISTERS_

// Количество Holding регистров
#define MOD_BUS_HOLDING_REGISTERS_COUNT		500
// Максимальное количество регистров разрешенное в одном запросе
#define MOD_BUS_HOLDING_REGISTERS_LIMIT		125

#define PRODUCT_SERIAL_NUMBER				2017
#define MOD_BUS_CONTROLLER_ID				2
#define MOD_BUS_DEF_ADDR					254

#endif	// _MODBUS_CONF_
