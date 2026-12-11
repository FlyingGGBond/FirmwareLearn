#ifndef __MODBUS_H__
#define __MODBUS_H__
#include "modbus_master.h"
#include "modbus_register.h"
#include "modbus_slave.h"
#if defined MODBUS_MASTER

extern modbus_t modbus;

extern void Modbus_Init(void);
extern void Modbus_Loop(void);

#endif

#if defined MODBUS_SLAVE

extern modbus_t modbus;

extern void Modbus_Init(void);
extern void Modbus_Loop(void);
#endif

#endif
