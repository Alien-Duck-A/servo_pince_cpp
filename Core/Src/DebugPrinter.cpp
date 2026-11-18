/*
 * DebugPrinter.cpp
 *
 *  Created on: Nov 18, 2026
 *      Author: davi
 */
#include "DebugPrinter.hpp"
#include "usart.h"
#include <stdarg.h>
#include <stdio.h>

extern UART_HandleTypeDef huart2;

extern "C" void debugPrintf(const char* fmt, ...)
{
    char buf[128];

    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (len < 0) return;
    if (len >= (int)sizeof(buf)) len = sizeof(buf) - 1;

    HAL_UART_Transmit(&huart2, (uint8_t*)buf, (uint16_t)len, 100);
}



