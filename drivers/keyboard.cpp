#include "gpio.h"
#include "drivers/keyboard.h"
#include "drivers/led.h"
#include <stdint.h>

/* Keyboard matrix mapping (from reverse engineering)
   Rows (driven): PA1, PA0, PA2, PA3, PA6, PA7, PA8, PA10, PA15
   Cols (read):   PC1, PC9, PC11, PC4, PC5, PC6
*/

struct pin_t {
    GPIO_TypeDef *port;
    uint32_t pin;
};

static const pin_t rows[] = {
    { GPIOA, 1 }, { GPIOA, 0 }, { GPIOA, 2 }, { GPIOA, 3 }, { GPIOA, 6 },
    { GPIOA, 7 }, { GPIOA, 8 }, { GPIOA, 10 }, { GPIOA, 15 }
};

static const pin_t cols[] = {
    { GPIOC, 1 }, { GPIOC, 9 }, { GPIOC, 11 }, { GPIOC, 4 }, { GPIOC, 5 }, { GPIOC, 6 }
};

static const int NUM_ROWS = sizeof(rows) / sizeof(rows[0]);
static const int NUM_COLS = sizeof(cols) / sizeof(cols[0]);

static void pin_set_input_pullup(GPIO_TypeDef *port, uint32_t pin)
{
    port->MODER &= ~(0x3U << (pin * 2)); /* input */
    port->PUPDR &= ~(0x3U << (pin * 2));
    port->PUPDR |=  (0x1U << (pin * 2)); /* pull-up */
}

static void pin_set_input_floating(GPIO_TypeDef *port, uint32_t pin)
{
    port->MODER &= ~(0x3U << (pin * 2)); /* input */
    port->PUPDR &= ~(0x3U << (pin * 2)); /* no pull */
}

static void pin_drive_row_low(GPIO_TypeDef *port, uint32_t pin)
{
    port->BSRR   = (1U << (pin + 16));   /* ODR = 0 before switching mode */
    port->OTYPER |=  (1U << pin);         /* open-drain */
    port->MODER  &= ~(0x3U << (pin * 2));
    port->MODER  |=  (0x1U << (pin * 2)); /* output */
}

static void pin_release_row(GPIO_TypeDef *port, uint32_t pin)
{
    pin_set_input_floating(port, pin);
}

void keyboard_init(void)
{
    /* Enable GPIOA and GPIOC clocks */
    RCC_AHB4ENR |= (RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOCEN);
    volatile uint32_t tmp = RCC_AHB4ENR; (void)tmp;

    /* Columns: input with pull-up (active-low scanning) */
    for (int i = 0; i < NUM_COLS; ++i)
        pin_set_input_pullup(cols[i].port, cols[i].pin);

    /* Rows: floating input initially (released) */
    for (int i = 0; i < NUM_ROWS; ++i)
        pin_set_input_floating(rows[i].port, rows[i].pin);
}

/* Scan the keyboard matrix once.
   Returns a bitmask of pressed keys: bit = row * NUM_COLS + col.
   Active-low: drive each row low, read columns (0 = pressed). */
uint64_t keyboard_scan(void)
{
    uint64_t state = 0;

    for (int r = NUM_ROWS - 1; r >= 0; --r) {
        pin_drive_row_low(rows[r].port, rows[r].pin);
        for (volatile int d = 0; d < 500; ++d) __asm__("nop");

        uint32_t idr = GPIOC->IDR;
        uint8_t columns = (((idr >>  1) & 1) << 0)  /* PC1  -> bit 0 */
                        | (((idr >>  4) & 1) << 1)  /* PC4  -> bit 1 */
                        | (((idr >>  5) & 1) << 2)  /* PC5  -> bit 2 */
                        | (((idr >>  6) & 1) << 3)  /* PC6  -> bit 3 */
                        | (((idr >>  9) & 1) << 4)  /* PC9  -> bit 4 */
                        | (((idr >> 11) & 1) << 5); /* PC11 -> bit 5 */

        state = (state << 6) | ((~columns) & 0x3F);

        pin_release_row(rows[r].port, rows[r].pin);
    }

    return state;
}