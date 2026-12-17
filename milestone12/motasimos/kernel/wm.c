/*
 * MotasimOS - Window Manager
 * ---------------------------------------------------------------------
 * Fully original implementation. Three fixed window slots; visibility
 * toggled by open/close. Focus follows clicks on title bars.
 */

#include "wm.h"
#include "graphics.h"
#include "font.h"
#include "window.h"

#define MOS_WM_TITLE_ACTIVE   0x01
#define MOS_WM_TITLE_INACTIVE 0x08
#define MOS_WM_TITLE_TEXT     0x0F
#define MOS_WM_BORDER_ACTIVE  0x0F
#define MOS_WM_BORDER_INACT   0x07
#define MOS_WM_BODY           0x00

void MosWmInit(MosWm *wm)
{
    uint8_t i;

    /* Terminal - left side */
    wm->windows[MOS_WM_WINDOW_TERMINAL].x      = 32;
    wm->windows[MOS_WM_WINDOW_TERMINAL].y      = 20;
    wm->windows[MOS_WM_WINDOW_TERMINAL].width  = 130;
    wm->windows[MOS_WM_WINDOW_TERMINAL].height = 130;
    wm->windows[MOS_WM_WINDOW_TERMINAL].title  = "terminal";

    /* Editor - right side */
    wm->windows[MOS_WM_WINDOW_EDITOR].x      = 168;
    wm->windows[MOS_WM_WINDOW_EDITOR].y      = 20;
    wm->windows[MOS_WM_WINDOW_EDITOR].width  = 148;
    wm->windows[MOS_WM_WINDOW_EDITOR].height = 130;
    wm->windows[MOS_WM_WINDOW_EDITOR].title  = "mexe++ ide";

    /* File explorer - centered, slightly lower */
    wm->windows[MOS_WM_WINDOW_EXPLORER].x      = 80;
    wm->windows[MOS_WM_WINDOW_EXPLORER].y      = 30;
    wm->windows[MOS_WM_WINDOW_EXPLORER].width  = 160;
    wm->windows[MOS_WM_WINDOW_EXPLORER].height = 120;
    wm->windows[MOS_WM_WINDOW_EXPLORER].title  = "files";

    for (i = 0; i < MOS_WM_WINDOW_COUNT; i++) {
        wm->visible[i] = 0;
    }

    wm->focusIndex      = MOS_WM_WINDOW_TERMINAL;
    wm->dragging        = 0;
    wm->dragWindowIndex = 0;
    wm->dragOffsetX     = 0;
    wm->dragOffsetY     = 0;
}

void MosWmOpen(MosWm *wm, uint8_t windowIndex)
{
    if (windowIndex < MOS_WM_WINDOW_COUNT) {
        wm->visible[windowIndex] = 1;
        wm->focusIndex = windowIndex;
    }
}

void MosWmClose(MosWm *wm, uint8_t windowIndex)
{
    uint8_t i;

    if (windowIndex < MOS_WM_WINDOW_COUNT) {
        wm->visible[windowIndex] = 0;

        /* Give focus to the first other open window */
        if (wm->focusIndex == windowIndex) {
            for (i = 0; i < MOS_WM_WINDOW_COUNT; i++) {
                if (wm->visible[i]) {
                    wm->focusIndex = i;
                    return;
                }
            }
        }
    }
}

uint8_t MosWmIsOpen(const MosWm *wm, uint8_t windowIndex)
{
    if (windowIndex < MOS_WM_WINDOW_COUNT) {
        return wm->visible[windowIndex];
    }
    return 0;
}

uint8_t MosWmHitTestTitleBar(const MosWm *wm, int32_t x, int32_t y)
{
    uint8_t i;

    for (i = 0; i < MOS_WM_WINDOW_COUNT; i++) {
        if (wm->visible[i] && MosWindowHitTestTitleBar(&wm->windows[i], x, y)) {
            return i;
        }
    }
    return MOS_WM_WINDOW_COUNT;
}

uint8_t MosWmHitTestContent(const MosWm *wm, int32_t x, int32_t y,
                              int32_t *outLocalX, int32_t *outLocalY)
{
    uint8_t i;

    for (i = 0; i < MOS_WM_WINDOW_COUNT; i++) {
        const MosWindow *w = &wm->windows[i];

        if (!wm->visible[i]) { continue; }

        if (x >= w->x + 1 && x < w->x + w->width - 1 &&
            y >= w->y + MOS_WINDOW_TITLE_HEIGHT &&
            y < w->y + w->height - 1) {
            *outLocalX = x - (w->x + 1);
            *outLocalY = y - (w->y + MOS_WINDOW_TITLE_HEIGHT);
            return i;
        }
    }
    return MOS_WM_WINDOW_COUNT;
}

void MosWmHandleMouseDown(MosWm *wm, int32_t x, int32_t y)
{
    uint8_t hit = MosWmHitTestTitleBar(wm, x, y);

    if (hit < MOS_WM_WINDOW_COUNT) {
        wm->focusIndex      = hit;
        wm->dragging        = 1;
        wm->dragWindowIndex = hit;
        wm->dragOffsetX     = x - wm->windows[hit].x;
        wm->dragOffsetY     = y - wm->windows[hit].y;
    }
}

void MosWmHandleMouseMove(MosWm *wm, int32_t x, int32_t y, uint8_t buttonHeld)
{
    MosWindow *w;
    int32_t    newX;
    int32_t    newY;

    if (!wm->dragging || !buttonHeld) {
        if (!buttonHeld) { wm->dragging = 0; }
        return;
    }

    w    = &wm->windows[wm->dragWindowIndex];
    newX = x - wm->dragOffsetX;
    newY = y - wm->dragOffsetY;

    if (newX < 0)                        { newX = 0; }
    if (newY < 0)                        { newY = 0; }
    if (newX + w->width  > 320)          { newX = 320 - w->width;  }
    if (newY + w->height > 188)          { newY = 188 - w->height; }

    w->x = newX;
    w->y = newY;
}

void MosWmHandleMouseUp(MosWm *wm)
{
    wm->dragging = 0;
}

void MosWmDrawWindows(const MosWm *wm)
{
    uint8_t i;

    for (i = 0; i < MOS_WM_WINDOW_COUNT; i++) {
        uint8_t active  = (uint8_t)(i == wm->focusIndex);
        uint8_t title   = active ? MOS_WM_TITLE_ACTIVE  : MOS_WM_TITLE_INACTIVE;
        uint8_t border  = active ? MOS_WM_BORDER_ACTIVE : MOS_WM_BORDER_INACT;

        if (!wm->visible[i]) { continue; }

        MosWindowDraw(&wm->windows[i], border, title, MOS_WM_TITLE_TEXT, MOS_WM_BODY);
    }
}

uint8_t MosWmGetFocus(const MosWm *wm)
{
    return wm->focusIndex;
}
