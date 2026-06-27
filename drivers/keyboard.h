#ifndef DRIVERS_KEYBOARD_H
#define DRIVERS_KEYBOARD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Matrix size - must match drivers/keyboard.cpp */
#define KEYBOARD_NUM_ROWS 9
#define KEYBOARD_NUM_COLS 6

/* Initialize keyboard GPIOs */
void keyboard_init(void);

/* Scan the keyboard matrix once and return a 64-bit bitmask of pressed keys.
	Bit index = row * KEYBOARD_NUM_COLS + col. LSB = row0,col0. */
uint64_t keyboard_scan(void);

#ifdef __cplusplus
}
#endif

#endif /* DRIVERS_KEYBOARD_H */
