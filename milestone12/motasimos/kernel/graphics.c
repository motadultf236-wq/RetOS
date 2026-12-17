/*
 * MotasimOS - VGA Mode 13h Graphics
 * ---------------------------------------------------------------------
 * Fully original implementation. Mode 13h maps the entire 320x200
 * framebuffer linearly at 0xA0000, one byte (palette index) per pixel,
 * with no bank switching required.
 */

#include "graphics.h"

#define VGA_FRAMEBUFFER ((volatile uint8_t *)0xA0000)

void MosGfxClear(uint8_t color)
{
    uint32_t i;
    uint32_t total = (uint32_t)MOS_GFX_WIDTH * (uint32_t)MOS_GFX_HEIGHT;

    for (i = 0; i < total; i++) {
        VGA_FRAMEBUFFER[i] = color;
    }
}

void MosGfxPutPixel(int32_t x, int32_t y, uint8_t color)
{
    if (x < 0 || y < 0 || x >= MOS_GFX_WIDTH || y >= MOS_GFX_HEIGHT) {
        return;
    }

    VGA_FRAMEBUFFER[(uint32_t)y * MOS_GFX_WIDTH + (uint32_t)x] = color;
}

uint8_t MosGfxGetPixel(int32_t x, int32_t y)
{
    if (x < 0 || y < 0 || x >= MOS_GFX_WIDTH || y >= MOS_GFX_HEIGHT) {
        return 0;
    }

    return VGA_FRAMEBUFFER[(uint32_t)y * MOS_GFX_WIDTH + (uint32_t)x];
}

void MosGfxFillRect(int32_t x, int32_t y, int32_t width, int32_t height, uint8_t color)
{
    int32_t row;
    int32_t col;

    for (row = 0; row < height; row++) {
        for (col = 0; col < width; col++) {
            MosGfxPutPixel(x + col, y + row, color);
        }
    }
}
