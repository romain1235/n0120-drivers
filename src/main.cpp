/* Test affichage : plein écran vert 320×240, MADCTL paysage (0xA0). */

#include "gpio.h"
#include "drivers/led.h"
#include "drivers/display.h"

extern "C" int main(void)
{
    set_led_color(255, 0, 0);
    Display::init();
    set_led_color(0, 255, 0);

    Display::pushFullScreenUniform(KDColorGreen);

    while (1) {
    }
}
