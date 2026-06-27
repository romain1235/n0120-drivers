#ifndef DRIVERS_LED_H
#define DRIVERS_LED_H
 
#include <stdint.h>
 
#ifdef __cplusplus
extern "C" {
#endif
 
void set_led_color(uint8_t r, uint8_t g, uint8_t b);
 
#ifdef __cplusplus
}
#endif
 
#endif /* DRIVERS_LED_H */
 