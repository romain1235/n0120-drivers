
#include "gpio.h"
#include "pwm.h"
#include "drivers/led.h"
#include <stdint.h>
 
/*
 * RGB LED driver - STM32H725
 * Red   : PB4 -> TIM3_CH1 AF2
 * Green : PB5 -> TIM3_CH2 AF2
 * Blue  : PC8 -> TIM8_CH3 AF3
 *
 * Common anode with MOSFETs: PWM mode 1, active high drives MOSFET on.
 * PSC=0, ARR=255 -> 8-bit resolution, ~250 kHz PWM at 64 MHz HSI.
 */
 
static int leds_initialized = 0;
 
static void pin_set_af(volatile GPIO_TypeDef *port, uint32_t pin, uint32_t af)
{
    /* Pre-drive low via ODR before switching to AF to avoid floating glitch */
    port->BSRR = (1U << (pin + 16));
 
    /* Briefly output low */
    port->MODER &= ~(0x3U << (pin * 2));
    port->MODER |=  (0x1U << (pin * 2));
    port->OTYPER &= ~(1U << pin);
    port->PUPDR  &= ~(0x3U << (pin * 2));
 
    /* Switch to AF */
    port->MODER &= ~(0x3U << (pin * 2));
    port->MODER |=  (0x2U << (pin * 2));
 
    if (pin < 8) {
        port->AFR[0] &= ~(0xFU << (pin * 4));
        port->AFR[0] |=  ((af & 0xFU) << (pin * 4));
    } else {
        uint32_t p = pin - 8;
        port->AFR[1] &= ~(0xFU << (p * 4));
        port->AFR[1] |=  ((af & 0xFU) << (p * 4));
    }
}
 
static void pin_force_low(volatile GPIO_TypeDef *port, uint32_t pin)
{
    port->MODER &= ~(0x3U << (pin * 2));
    port->MODER |=  (0x1U << (pin * 2));  /* output */
    port->OTYPER &= ~(1U << pin);
    port->PUPDR  &= ~(0x3U << (pin * 2));
    port->BSRR    = (1U << (pin + 16));   /* reset = 0 */
}
 
static void led_init(void)
{
    if (leds_initialized) return;
 
    /* Enable GPIOB and GPIOC clocks */
    RCC_AHB4ENR |= (RCC_AHB4ENR_GPIOBEN | RCC_AHB4ENR_GPIOCEN);
    volatile uint32_t tmp = RCC_AHB4ENR; (void)tmp;
 
    /* Force all three pins low before any AF config */
    pin_force_low(GPIOB, 4);
    pin_force_low(GPIOB, 5);
    pin_force_low(GPIOC, 8);
 
    /* Configure pins as AF */
    pin_set_af(GPIOB, 4, 2);  /* TIM3_CH1 */
    pin_set_af(GPIOB, 5, 2);  /* TIM3_CH2 */
    pin_set_af(GPIOC, 8, 3);  /* TIM8_CH3 */
 
    /* Enable timer clocks */
    RCC_APB1LENR |= RCC_APB1LENR_TIM3EN;
    RCC_APB2ENR  |= RCC_APB2ENR_TIM8EN;
    tmp = RCC_APB1LENR; (void)tmp;
    tmp = RCC_APB2ENR;  (void)tmp;
 
    /* TIM3: CH1 (red) and CH2 (green), PSC=0, ARR=255 */
    TIM3->PSC   = 0;
    TIM3->ARR   = 255;
    TIM3->CCR1  = 0;
    TIM3->CCR2  = 0;
    TIM3->CCMR1 = TIM_CCMR1_OC1M_PWM1 | TIM_CCMR1_OC1PE
                | TIM_CCMR1_OC2M_PWM1 | TIM_CCMR1_OC2PE;
    TIM3->CCER  = TIM_CCER_CC1E | TIM_CCER_CC2E;
    TIM3->CR1   = TIM_CR1_ARPE | TIM_CR1_CEN;
    TIM3->EGR   = TIM_EGR_UG;
 
    /* TIM8: CH3 (blue), PSC=0, ARR=255 */
    TIM8->PSC   = 0;
    TIM8->ARR   = 255;
    TIM8->RCR   = 0;
    TIM8->CCR3  = 0;
    TIM8->CCMR2 = TIM_CCMR2_OC3M_PWM1 | TIM_CCMR2_OC3PE;
    TIM8->CCER  = TIM_CCER_CC3E;
    TIM8->BDTR  = TIM_BDTR_MOE;
    TIM8->CR1   = TIM_CR1_ARPE | TIM_CR1_CEN;
    TIM8->EGR   = TIM_EGR_UG;
 
    leds_initialized = 1;
}
 
extern "C" void set_led_color(uint8_t r, uint8_t g, uint8_t b)
{
    led_init();
 
    TIM3->CCR1 = r;
    TIM3->CCR2 = g;
    TIM8->CCR3 = b;
}
 