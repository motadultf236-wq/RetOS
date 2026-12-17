/*
 * MotasimOS - Window
 * ---------------------------------------------------------------------
 * A minimal single-window primitive: a bordered, titled rectangle that
 * can be drawn and hit-tested for dragging by its title bar. No
 * z-ordering or multi-window management yet - one window is enough to
 * prove the drawing and drag mechanics work.
 */

#ifndef MOTASIMOS_WINDOW_H
#define MOTASIMOS_WINDOW_H

#include <stdint.h>

#define MOS_WINDOW_TITLE_HEIGHT 12

typedef struct {
    int32_t     x;
    int32_t     y;
    int32_t     width;
    int32_t     height;
    const char *title;
} MosWindow;

void    MosWindowDraw(const MosWindow *window, uint8_t borderColor, uint8_t titleBarColor,
                       uint8_t titleTextColor, uint8_t bodyColor);
uint8_t MosWindowHitTestTitleBar(const MosWindow *window, int32_t x, int32_t y);

#endif /* MOTASIMOS_WINDOW_H */
