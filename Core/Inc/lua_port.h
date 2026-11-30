/*
 * lua_port.h
 *
 *  Created on: Nov 25, 2026
 *      Author: Hamza
 */

#ifndef INC_LUA_PORT_H_
#define INC_LUA_PORT_H_

#include "FreeRTOS.h"
#include "task.h"
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
#include <string.h>

void* LUA_FreeRTOS_Allocator(void* ud, void* ptr, size_t osize, size_t nsize);
int LUA_Panic_Handler(lua_State* L);

#endif /* INC_LUA_PORT_H_ */
