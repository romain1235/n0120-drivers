#ifndef PWM_H
#define PWM_H
 
#include <stdint.h>
 
#define __IO volatile
 
/* ===== Timer base addresses (RM0468) ===== */
 
/* Advanced-control timers (APB2) */
#define TIM1_BASE   (0x40010000UL)
#define TIM8_BASE   (0x40010400UL)
 
/* General-purpose timers (APB1) */
#define TIM2_BASE   (0x40000000UL)  /* 32-bit */
#define TIM3_BASE   (0x40000400UL)
#define TIM4_BASE   (0x40000800UL)
#define TIM5_BASE   (0x40000C00UL)  /* 32-bit */
 
/* General-purpose timers (APB2) */
#define TIM12_BASE  (0x40001800UL)
#define TIM13_BASE  (0x40001C00UL)
#define TIM14_BASE  (0x40002000UL)
 
/* ===== Timer register structure ===== */
/* Covers TIM1, TIM2..TIM5, TIM8 (full featured) */
typedef struct {
    __IO uint32_t CR1;      /* 0x00 - Control register 1           */
    __IO uint32_t CR2;      /* 0x04 - Control register 2           */
    __IO uint32_t SMCR;     /* 0x08 - Slave mode control register  */
    __IO uint32_t DIER;     /* 0x0C - DMA/interrupt enable         */
    __IO uint32_t SR;       /* 0x10 - Status register              */
    __IO uint32_t EGR;      /* 0x14 - Event generation register    */
    __IO uint32_t CCMR1;    /* 0x18 - Capture/compare mode 1       */
    __IO uint32_t CCMR2;    /* 0x1C - Capture/compare mode 2       */
    __IO uint32_t CCER;     /* 0x20 - Capture/compare enable       */
    __IO uint32_t CNT;      /* 0x24 - Counter                      */
    __IO uint32_t PSC;      /* 0x28 - Prescaler                    */
    __IO uint32_t ARR;      /* 0x2C - Auto-reload register         */
    __IO uint32_t RCR;      /* 0x30 - Repetition counter (TIM1/8)  */
    __IO uint32_t CCR1;     /* 0x34 - Capture/compare register 1   */
    __IO uint32_t CCR2;     /* 0x38 - Capture/compare register 2   */
    __IO uint32_t CCR3;     /* 0x3C - Capture/compare register 3   */
    __IO uint32_t CCR4;     /* 0x40 - Capture/compare register 4   */
    __IO uint32_t BDTR;     /* 0x44 - Break and dead-time (TIM1/8) */
    __IO uint32_t DCR;      /* 0x48 - DMA control register         */
    __IO uint32_t DMAR;     /* 0x4C - DMA address for full transfer */
} TIM_TypeDef;
 
/* Pointers */
#define TIM1  ((TIM_TypeDef*)TIM1_BASE)
#define TIM2  ((TIM_TypeDef*)TIM2_BASE)
#define TIM3  ((TIM_TypeDef*)TIM3_BASE)
#define TIM4  ((TIM_TypeDef*)TIM4_BASE)
#define TIM5  ((TIM_TypeDef*)TIM5_BASE)
#define TIM8  ((TIM_TypeDef*)TIM8_BASE)
 
/* ===== RCC clock enables pour les timers ===== */
 
/* APB1LENR (offset 0xE8) : TIM2..TIM7, TIM12..TIM14 */
#define RCC_APB1LENR        (*(volatile uint32_t*)(0x58024400UL + 0xE8))
#define RCC_APB1LENR_TIM2EN (1U << 0)
#define RCC_APB1LENR_TIM3EN (1U << 1)
#define RCC_APB1LENR_TIM4EN (1U << 2)
#define RCC_APB1LENR_TIM5EN (1U << 3)
 
/* APB2ENR (offset 0xF0) : TIM1, TIM8 */
#define RCC_APB2ENR         (*(volatile uint32_t*)(0x58024400UL + 0xF0))
#define RCC_APB2ENR_TIM1EN  (1U << 0)
#define RCC_APB2ENR_TIM8EN  (1U << 1)
 
/* ===== CR1 bits ===== */
#define TIM_CR1_CEN         (1U << 0)   /* Counter enable          */
#define TIM_CR1_ARPE        (1U << 7)   /* Auto-reload preload     */
 
/* ===== CCMR1 bits (channel 1 et 2) ===== */
/* Channel 1 (OC1M) : bits [6:4] */
#define TIM_CCMR1_OC1M_PWM1 (0x6U << 4)  /* PWM mode 1 CH1        */
#define TIM_CCMR1_OC1PE     (1U << 2)    /* CH1 preload enable     */
/* Channel 2 (OC2M) : bits [14:12] */
#define TIM_CCMR1_OC2M_PWM1 (0x6U << 12) /* PWM mode 1 CH2        */
#define TIM_CCMR1_OC2PE     (1U << 10)   /* CH2 preload enable     */
 
/* ===== CCMR2 bits (channel 3 et 4) ===== */
/* Channel 3 (OC3M) : bits [6:4] */
#define TIM_CCMR2_OC3M_PWM1 (0x6U << 4)  /* PWM mode 1 CH3        */
#define TIM_CCMR2_OC3PE     (1U << 2)    /* CH3 preload enable     */
/* Channel 4 (OC4M) : bits [14:12] */
#define TIM_CCMR2_OC4M_PWM1 (0x6U << 12) /* PWM mode 1 CH4        */
#define TIM_CCMR2_OC4PE     (1U << 10)   /* CH4 preload enable     */
 
/* ===== CCER bits ===== */
#define TIM_CCER_CC1E       (1U << 0)   /* CH1 output enable       */
#define TIM_CCER_CC2E       (1U << 4)   /* CH2 output enable       */
#define TIM_CCER_CC3E       (1U << 8)   /* CH3 output enable       */
#define TIM_CCER_CC4E       (1U << 12)  /* CH4 output enable       */
 
/* ===== BDTR bits (TIM1 / TIM8 uniquement) ===== */
#define TIM_BDTR_MOE        (1U << 15)  /* Main output enable      */
 
/* ===== EGR bits ===== */
#define TIM_EGR_UG          (1U << 0)   /* Update generation       */
 
#endif /* STM32H725_PWM_H */
 