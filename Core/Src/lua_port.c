/*
 * lua_port.c
 *
 *  Created on: Nov 25, 2026
 *      Author: Hamza
 */


#include "lua_port.h"

void* LUA_FreeRTOS_Allocator(void *ud, void *ptr, size_t osize, size_t nsize)
{
  //free path
    if (nsize == 0) {
        if (ptr != NULL) {
            vPortFree(ptr);
        }
        return NULL;
    }

  //malloc path
    if (ptr == NULL) {
        return pvPortMalloc(nsize);
    }

  //realloc path
    void *new_ptr = pvPortMalloc(nsize);
    if (new_ptr != NULL) {
        size_t copy_size = (osize < nsize) ? osize : nsize;
        memcpy(new_ptr, ptr, copy_size);
        vPortFree(ptr);
    }
    return new_ptr;
}
