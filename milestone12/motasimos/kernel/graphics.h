/*
 * MotasimOS - VGA Mode 13h Graphics
 * ---------------------------------------------------------------------
 * Driver for the linear 320x200, 256-color VGA framebuffer at physical
 * address 0xA0000. The BIOS video mode switch (INT 10h, AX=0x0013)
 * happens earlier in stage2 while still in real mode; this driver just
 * writes pixels into the resulting framebuffer.
 */

#ifndef MOTASIMOS_GRAPHICS_H
#define MOTASIMOS_GRAPHICS_H

#include <stdint.h>

#define MOS_GFX_WIDTH  320
#define MOS_GFX_HEIGHT 200

void    MosGfxClear(uint8_t color);
void    MosGfxPutPixel(int32_t x, int32_t y, uint8_t color);
uint8_t MosGfxGetPixel(int32_t x, int32_t y);
void    MosGfxFillRect(int32_t x, int32_t y, int32_t width, int32_t height, uint8_t color);

#endif /* MOTASIMOS_GRAPHICS_H */
