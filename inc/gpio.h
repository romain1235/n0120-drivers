#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

#define __IO volatile

/* ===== REAL STM32H725 memory map (RM0468) ===== */

#define GPIOA_BASE (0x58020000UL)
#define GPIOB_BASE (0x58020400UL)
#define GPIOC_BASE (0x58020800UL)
#define GPIOD_BASE (0x58020C00UL)
#define GPIOE_BASE (0x58021000UL)

#define RCC_BASE   (0x58024400UL)

/* ===== GPIO registers ===== */
typedef struct {
    __IO uint32_t MODER;   // 0x00
    __IO uint32_t OTYPER;  // 0x04
    __IO uint32_t OSPEEDR; // 0x08
    __IO uint32_t PUPDR;   // 0x0C
    __IO uint32_t IDR;     // 0x10
    __IO uint32_t ODR;     // 0x14
    __IO uint32_t BSRR;    // 0x18
    __IO uint32_t LCKR;    // 0x1C
    __IO uint32_t AFR[2];  // 0x20-0x24
} GPIO_TypeDef;

/* pointers */
#define GPIOA ((GPIO_TypeDef*)GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef*)GPIOB_BASE)
#define GPIOC ((GPIO_TypeDef*)GPIOC_BASE)
#define GPIOD ((GPIO_TypeDef*)GPIOD_BASE)
#define GPIOE ((GPIO_TypeDef*)GPIOE_BASE)
/* ===== RCC ===== */
#define RCC_AHB4ENR (*(volatile uint32_t*)(RCC_BASE + 0xE0))

#define RCC_AHB4ENR_GPIOAEN (1U << 0)
#define RCC_AHB4ENR_GPIOBEN (1U << 1)
#define RCC_AHB4ENR_GPIOCEN (1U << 2)
#define RCC_AHB4ENR_GPIODEN (1U << 3)
#define RCC_AHB4ENR_GPIOEEN (1U << 4)

#endif