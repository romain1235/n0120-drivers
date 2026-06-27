#ifndef DRIVERS_DISPLAY_H
#define DRIVERS_DISPLAY_H

#include <stddef.h>
#include <stdint.h>

typedef uint16_t KDColor;

struct KDRect {
    uint16_t x, y, w, h;

    constexpr KDRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
        : x(x), y(y), w(w), h(h) {}

    constexpr uint16_t width() const { return w; }
    constexpr uint16_t height() const { return h; }
};

namespace KDColor_ {
    static inline constexpr KDColor RGB888(uint8_t r, uint8_t g, uint8_t b)
    {
        return (KDColor)(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
    }

    static inline constexpr KDColor RGB16(uint16_t v)
    {
        return v;
    }
}

static constexpr KDColor KDColorBlack = 0x0000u;
static constexpr KDColor KDColorWhite = 0xFFFFu;
static constexpr KDColor KDColorRed = 0xF800u;
static constexpr KDColor KDColorGreen = 0x07E0u;
static constexpr KDColor KDColorBlue = 0x001Fu;
static constexpr KDColor KDColorYellow = 0xFFE0u;

namespace Display {

constexpr int Width = 320;
constexpr int Height = 240;

enum class Orientation { Landscape, Portrait };

void init();
void shutdown();

void pushRect(KDRect r, const KDColor * pixels);
void pushRectUniform(KDRect r, KDColor c);
void pullRect(KDRect r, KDColor * pixels);
bool waitForVBlank();

void setDrawingArea(KDRect r, Orientation o);
void pushPixels(const KDColor * pixels, size_t numberOfPixels);
void pushColor(KDColor color, size_t numberOfPixels);
void pullPixels(KDColor * pixels, size_t numberOfPixels);
void pushFrameBuffer(KDColor (*colorAt)(uint16_t col, uint16_t row));
void pushFullScreenUniform(KDColor color);
uint32_t panelIdentifier();

} // namespace Display

#endif /* DRIVERS_DISPLAY_H */
