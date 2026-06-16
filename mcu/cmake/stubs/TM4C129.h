#ifndef CMAKE_TM4C129_STUB_H
#define CMAKE_TM4C129_STUB_H

#include <stdint.h>

#include "tm4c1294ncpdt.h"

#ifndef __FPU_USED
#define __FPU_USED 0
#endif

typedef struct
{
    volatile uint32_t CPUID;
    volatile uint32_t ICSR;
    volatile uint32_t VTOR;
    volatile uint32_t AIRCR;
    volatile uint32_t SCR;
    volatile uint32_t CCR;
    volatile uint8_t SHP[12U];
    volatile uint32_t SHCSR;
    volatile uint32_t CFSR;
    volatile uint32_t HFSR;
    volatile uint32_t DFSR;
    volatile uint32_t MMFAR;
    volatile uint32_t BFAR;
    volatile uint32_t AFSR;
    uint32_t RESERVED0[18U];
    volatile uint32_t CPACR;
} SCB_Type;

#define SCB ((SCB_Type *)0xE000ED00UL)
#define SCB_CCR_UNALIGN_TRP_Msk (1UL << 3)

#endif
