/*
 * MotasimOS - Bitmap Font
 * ---------------------------------------------------------------------
 * Original hand-designed 5x7 monospace pixel font. Only the character
 * set actually used by the kernel (letters, digits, and a handful of
 * punctuation marks) is defined; anything outside that renders as a
 * blank cell.
 */

#ifndef MOTASIMOS_FONT_H
#define MOTASIMOS_FONT_H

#include <stdint.h>

#define MOS_FONT_WIDTH  5
#define MOS_FONT_HEIGHT 7

void MosFontDrawChar(int32_t x, int32_t y, char character, uint8_t color);
void MosFontDrawString(int32_t x, int32_t y, const char *text, uint8_t color);

#endif /* MOTASIMOS_FONT_H */
