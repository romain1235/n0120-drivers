#ifndef STM32H725_CLOCK_H
#define STM32H725_CLOCK_H

#include <stdint.h>

#ifndef RCC_BASE
#define RCC_BASE 0x58024400UL
#endif

#define RCC_CR      (*(volatile uint32_t *)(RCC_BASE + 0x00))
#define RCC_CFGR    (*(volatile uint32_t *)(RCC_BASE + 0x08))
#define RCC_PLLCFGR (*(volatile uint32_t *)(RCC_BASE + 0x0C))

#define RCC_CR_HSION  (1U << 0)
#define RCC_CR_HSIRDY (1U << 2)
#define RCC_CR_PLL1ON (1U << 24)
#define RCC_CR_PLL1RDY (1U << 25)

/* Force HSI, disable PLL1 — état après reset froid, utile si le BL avait monté la PLL. */
static inline void clock_use_hsi64mhz(void)
{
    RCC_CR |= RCC_CR_HSION;
    while ((RCC_CR & RCC_CR_HSIRDY) == 0) {
    }

    RCC_CR &= ~RCC_CR_PLL1ON;
    while (RCC_CR & RCC_CR_PLL1RDY) {
    }

    RCC_CFGR &= ~7U;
    RCC_CFGR |= 0U;
}

#endif
