/*
 * MotasimOS - Window
 * ---------------------------------------------------------------------
 * Fully original implementation.
 */

#include "window.h"
#include "graphics.h"
#include "font.h"

void MosWindowDraw(const MosWindow *window, uint8_t borderColor, uint8_t titleBarColor,
                    uint8_t titleTextColor, uint8_t bodyColor)
{
    MosGfxFillRect(window->x, window->y, window->width, window->height, bodyColor);
    MosGfxFillRect(window->x, window->y, window->width, MOS_WINDOW_TITLE_HEIGHT, titleBarColor);
    MosFontDrawString(window->x + 3, window->y + 3, window->title, titleTextColor);

    /* 1px border around the whole window */
    MosGfxFillRect(window->x, window->y, window->width, 1, borderColor);
    MosGfxFillRect(window->x, window->y + window->height - 1, window->width, 1, borderColor);
    MosGfxFillRect(window->x, window->y, 1, window->height, borderColor);
    MosGfxFillRect(window->x + window->width - 1, window->y, 1, window->height, borderColor);
}

uint8_t MosWindowHitTestTitleBar(const MosWindow *window, int32_t x, int32_t y)
{
    if (x < window->x || x >= window->x + window->width) {
        return 0;
    }
    if (y < window->y || y >= window->y + MOS_WINDOW_TITLE_HEIGHT) {
        return 0;
    }
    return 1;
}
