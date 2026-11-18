/*
 * DebugPrinter.hpp
 *
 *  Created on: Nov 18, 2026
 *      Author: davi
 */

#ifndef INC_DEBUGPRINTER_HPP_
#define INC_DEBUGPRINTER_HPP_
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void debugPrintf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#ifdef __cplusplus
}
#endif

#ifdef DEBUG
    #define DEBUG_PRINT(fmt, ...) \
        debugPrintf("[%s:%d] " fmt "\r\n", __FILE__, __LINE__, ##__VA_ARGS__)
#else
    #define DEBUG_PRINT(fmt, ...) ((void)0)
#endif


#endif
