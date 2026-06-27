#include "display.h"
#include "gpio.h"
#include "fsmc.h"
#include "clock.h"
#include <stdint.h>

/* Driver ST7789V — aligné sur le bootloader N0120 (0x08000000.bin).
 * initPanel : chemin panel 0x4E4101 @ ~0x9418 (0x3A/0x55, pas 0x05). */

#define USE_DMA_FOR_PUSH_PIXELS 0
#define USE_DMA_FOR_PUSH_COLOR 0

static inline void delay_ms(uint32_t ms)
{
    volatile uint32_t n = ms * 16000U;
    while (n--) {
        __asm volatile("nop");
    }
}

static inline void gpio_moder(GPIO_TypeDef *G, int pin, uint32_t mode)
{
    G->MODER = (G->MODER & ~(3U << (pin * 2))) | (mode << (pin * 2));
}

static inline void gpio_af(GPIO_TypeDef *G, int pin, uint32_t af)
{
    const int reg = pin >> 3;
    const int shift = (pin & 7) * 4;
    G->AFR[reg] = (G->AFR[reg] & ~(0xFU << shift)) | (af << shift);
}

static inline void gpio_speed_vhigh(GPIO_TypeDef *G, int pin)
{
    G->OSPEEDR = (G->OSPEEDR & ~(3U << (pin * 2))) | (3U << (pin * 2));
}

static inline void gpio_speed_medium(GPIO_TypeDef *G, int pin)
{
    G->OSPEEDR = (G->OSPEEDR & ~(3U << (pin * 2))) | (1U << (pin * 2));
}

static inline void gpio_set(GPIO_TypeDef *G, int pin)   { G->BSRR = 1U << pin; }
static inline void gpio_clear(GPIO_TypeDef *G, int pin) { G->BSRR = 1U << (pin + 16); }

static inline void gpio_fmc(GPIO_TypeDef *G, int pin, uint32_t af)
{
    gpio_af(G, pin, af);
    gpio_moder(G, pin, 2);
    gpio_speed_medium(G, pin);
}

static volatile uint16_t * const CommandAddress =
    (volatile uint16_t *)0x60000000UL;
static volatile uint16_t * const DataAddress =
    (volatile uint16_t *)0x60020000UL;

enum class Command : uint8_t {
    Nop                         = 0x00,
    Reset                       = 0x01,
    ReadDisplayID               = 0x04,
    SleepIn                     = 0x10,
    SleepOut                    = 0x11,
    DisplayInversionOff         = 0x20,
    DisplayInversionOn          = 0x21,
    DisplayOff                  = 0x28,
    DisplayOn                   = 0x29,
    ColumnAddressSet            = 0x2A,
    PageAddressSet              = 0x2B,
    MemoryWrite                 = 0x2C,
    MemoryRead                  = 0x2E,
    TearingEffectLineOn         = 0x35,
    MemoryAccessControl         = 0x36,
    PixelFormatSet              = 0x3A,
    FrameRateControl            = 0xC6,
    PositiveVoltageGammaControl = 0xE0,
    NegativeVoltageGammaControl = 0xE1,
};

static inline void send_data(uint16_t d)
{
    *DataAddress = d;
}

static inline uint16_t receive_data()
{
    return *DataAddress;
}

template<typename... Args>
static inline void send_data(uint16_t d, Args... other)
{
    send_data(d);
    send_data(other...);
}

static inline void send_command(Command c)
{
    *CommandAddress = (uint16_t)c;
}

template<typename... Args>
static inline void send_command(Command c, Args... d)
{
    send_command(c);
    send_data(d...);
}

static void send_long_command(Command c, int length, const uint8_t * data)
{
    send_command(c);
    for (int i = 0; i < length; i++) {
        *DataAddress = (uint16_t)data[i];
    }
}

namespace Display {

void pushRect(KDRect r, const KDColor * pixels)
{
    setDrawingArea(r, Orientation::Landscape);
    pushPixels(pixels, r.width() * r.height());
}

void pushRectUniform(KDRect r, KDColor c)
{
    /* Bootloader : MADCTL 0xA0 (paysage). Portrait écrit hors zone visible sur N0120. */
    setDrawingArea(r, Orientation::Landscape);
    pushColor(c, r.width() * r.height());
}

void pullRect(KDRect r, KDColor * pixels)
{
    setDrawingArea(r, Orientation::Landscape);
    pullPixels(pixels, r.width() * r.height());
}

bool waitForVBlank()
{
    constexpr uint32_t timeoutDelta = 50;
    bool wasLow = false;

    for (uint32_t elapsed = 0; elapsed < timeoutDelta; elapsed++) {
        const bool te = (GPIOB->IDR >> 1) & 1U;
        if (!wasLow) {
            wasLow = !te;
        }
        if (wasLow && te) {
            return true;
        }
        delay_ms(1);
    }
    return false;
}


void initGPIO()
{
    RCC_AHB4ENR |= RCC_AHB4ENR_GPIOBEN
                 | RCC_AHB4ENR_GPIOCEN
                 | RCC_AHB4ENR_GPIODEN
                 | RCC_AHB4ENR_GPIOEEN;
    volatile uint32_t rcc_en = RCC_AHB4ENR;
    (void)rcc_en;
    __asm volatile("dsb");
    __asm volatile("isb");

    /* FMC d'abord (comme n0110), puis alim / reset / rétro. */
    static const uint8_t d_fmc[] = {0, 1, 4, 5, 8, 9, 10, 11, 14, 15};
    for (uint32_t i = 0; i < sizeof(d_fmc); i++) {
        gpio_fmc(GPIOD, d_fmc[i], 12);
    }
    for (int pin = 7; pin <= 15; pin++) {
        gpio_fmc(GPIOE, pin, 12);
    }
    gpio_fmc(GPIOC, 7, 9); /* NE1 / CSX (AF9 sur N0120) */

    gpio_moder(GPIOE, 4, 1);
    gpio_set(GPIOE, 4); /* LCD_POW_EN */

    gpio_moder(GPIOC, 13, 1);
    gpio_clear(GPIOC, 13);
    delay_ms(10);
    gpio_set(GPIOC, 13);

    gpio_moder(GPIOB, 1, 0);
    GPIOB->PUPDR = (GPIOB->PUPDR & ~(3U << (1 * 2)));

    delay_ms(120);
}

void shutdownGPIO()
{
    static const uint8_t d_fmc[] = {0, 1, 4, 5, 8, 9, 10, 11, 14, 15};
    for (uint32_t i = 0; i < sizeof(d_fmc); i++) {
        gpio_moder(GPIOD, d_fmc[i], 3);
        GPIOD->PUPDR &= ~(3U << (d_fmc[i] * 2));
    }
    for (int pin = 7; pin <= 15; pin++) {
        gpio_moder(GPIOE, pin, 3);
        GPIOE->PUPDR &= ~(3U << (pin * 2));
    }
    gpio_moder(GPIOC, 7, 3);
    GPIOC->PUPDR &= ~(3U << (7 * 2));

    gpio_moder(GPIOE, 4, 3);
    gpio_moder(GPIOC, 13, 3);
    gpio_moder(GPIOB, 1, 3);
}

void initFSMC()
{
    fmc_init_bootloader();
}

void shutdownFSMC()
{
    FMC_BCR1 &= ~FMC_BCR_MBKEN;
}

void initPanel()
{
    /* Bootloader 0x9418 : pas de reset logiciel 0x01. SleepOut requis après reset HW. */
    send_command(Command::SleepOut);
    delay_ms(120);

    send_command(Command::PixelFormatSet, 0x55);
    send_command(Command::TearingEffectLineOn, 0x00);
    send_command(Command::FrameRateControl, 0x1E);

    static const uint8_t calibration[] = {
        0xA2, 0x0A, 0x11, 0x0A, 0x0C, 0x1A, 0x34, 0x22,
        0x4D, 0x28, 0x15, 0x13, 0x29, 0x2D
    };
    send_long_command(Command::PositiveVoltageGammaControl, 14, calibration);
    send_long_command(Command::NegativeVoltageGammaControl, 14, calibration);

    send_command(Command::DisplayInversionOn);
    send_command(Command::DisplayOn);
}

void shutdownPanel()
{
    send_command(Command::DisplayOff);
    send_command(Command::SleepIn);
    delay_ms(5);
}

void init()
{
    clock_use_hsi64mhz();
    initGPIO();
    initFSMC();
    initPanel();

    /* Rétro après init LCD (bootloader allume après séquence panel). */
    gpio_moder(GPIOD, 3, 1);
    gpio_speed_vhigh(GPIOD, 3);
    gpio_set(GPIOD, 3);
}

void shutdown()
{
    gpio_clear(GPIOD, 3);
    shutdownPanel();
    shutdownFSMC();
    shutdownGPIO();
}

void setDrawingArea(KDRect r, Orientation o)
{
    uint16_t x_start;
    uint16_t x_end;
    uint16_t y_start;
    uint16_t y_end;

    if (o == Orientation::Landscape) {
        send_command(Command::MemoryAccessControl, 0xA0);
        x_start = r.x;
        x_end = r.x + r.width() - 1;
        y_start = r.y;
        y_end = r.y + r.height() - 1;
    } else {
        send_command(Command::MemoryAccessControl, 0x00);
        x_start = r.y;
        x_end = r.y + r.height() - 1;
        y_start = Width - (r.x + r.width());
        y_end = Width - r.x - 1;
    }

    send_command(
        Command::ColumnAddressSet,
        (x_start >> 8),
        (x_start & 0xFF),
        (x_end >> 8),
        (x_end & 0xFF)
    );

    send_command(
        Command::PageAddressSet,
        (y_start >> 8),
        (y_start & 0xFF),
        (y_end >> 8),
        (y_end & 0xFF)
    );
}

void pushPixels(const KDColor * pixels, size_t numberOfPixels)
{
    send_command(Command::MemoryWrite);
#if USE_DMA_FOR_PUSH_PIXELS
#else
    while (numberOfPixels > 8) {
        send_data(*pixels++);
        send_data(*pixels++);
        send_data(*pixels++);
        send_data(*pixels++);
        send_data(*pixels++);
        send_data(*pixels++);
        send_data(*pixels++);
        send_data(*pixels++);
        numberOfPixels -= 8;
    }
    while (numberOfPixels--) {
        send_data(*pixels++);
    }
#endif
}

void pushColor(KDColor color, size_t numberOfPixels)
{
    send_command(Command::MemoryWrite);
#if USE_DMA_FOR_PUSH_COLOR
#else
    while (numberOfPixels--) {
        send_data(color);
    }
#endif
}

void pullPixels(KDColor * pixels, size_t numberOfPixels)
{
    if (numberOfPixels == 0) {
        return;
    }
    send_command(Command::PixelFormatSet, 0x06);
    send_command(Command::MemoryRead);

    receive_data();
    while (true) {
        if (numberOfPixels == 0) {
            break;
        }
        const uint16_t one = receive_data();
        const uint16_t two = receive_data();
        const uint16_t firstPixel =
            (one & 0xF800) | (one & 0xFC) << 3 | (two & 0xF800) >> 11;
        *pixels++ = KDColor_::RGB16(firstPixel);
        numberOfPixels--;

        if (numberOfPixels == 0) {
            break;
        }
        const uint16_t three = receive_data();
        const uint16_t secondPixel =
            (two & 0xF8) << 8 | (three & 0xFC00) >> 5 | (three & 0xF8) >> 3;
        *pixels++ = KDColor_::RGB16(secondPixel);
        numberOfPixels--;
    }
    send_command(Command::PixelFormatSet, 0x05);
}

void pushFullScreenUniform(KDColor color)
{
    pushRectUniform(KDRect(0, 0, Width, Height), color);
}

void pushFrameBuffer(KDColor (*colorAt)(uint16_t col, uint16_t row))
{
    setDrawingArea(KDRect(0, 0, Width, Height), Orientation::Landscape);
    send_command(Command::MemoryWrite);

    for (uint16_t y = 0; y < Height; y++) {
        for (uint16_t x = 0; x < Width; x++) {
            send_data(colorAt(x, y));
        }
    }
}

uint32_t panelIdentifier()
{
    send_command(Command::ReadDisplayID);
    receive_data();
    const uint8_t id1 = (uint8_t)receive_data();
    const uint8_t id2 = (uint8_t)receive_data();
    const uint8_t id3 = (uint8_t)receive_data();
    return ((uint32_t)id1 << 16) | ((uint32_t)id2 << 8) | id3;
}

} // namespace Display
