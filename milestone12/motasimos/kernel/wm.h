/*
 * MotasimOS - Window Manager
 * ---------------------------------------------------------------------
 * Manages up to 3 windows (terminal, editor, file explorer) with
 * open/close, focus, and drag-by-title-bar. Windows can be hidden
 * (closed) and reshown without losing their state.
 */

#ifndef MOTASIMOS_WM_H
#define MOTASIMOS_WM_H

#include "window.h"
#include <stdint.h>

#define MOS_WM_WINDOW_TERMINAL 0
#define MOS_WM_WINDOW_EDITOR   1
#define MOS_WM_WINDOW_EXPLORER 2
#define MOS_WM_WINDOW_COUNT    3

typedef struct {
    MosWindow windows[MOS_WM_WINDOW_COUNT];
    uint8_t   visible[MOS_WM_WINDOW_COUNT];
    uint8_t   focusIndex;
    uint8_t   dragging;
    uint8_t   dragWindowIndex;
    int32_t   dragOffsetX;
    int32_t   dragOffsetY;
} MosWm;

void    MosWmInit(MosWm *wm);
void    MosWmOpen(MosWm *wm, uint8_t windowIndex);
void    MosWmClose(MosWm *wm, uint8_t windowIndex);
uint8_t MosWmIsOpen(const MosWm *wm, uint8_t windowIndex);
void    MosWmHandleMouseDown(MosWm *wm, int32_t x, int32_t y);
void    MosWmHandleMouseMove(MosWm *wm, int32_t x, int32_t y, uint8_t buttonHeld);
void    MosWmHandleMouseUp(MosWm *wm);
void    MosWmDrawWindows(const MosWm *wm);
uint8_t MosWmGetFocus(const MosWm *wm);

/* Returns window index hit by (x,y) in title bar, MOS_WM_WINDOW_COUNT if none */
uint8_t MosWmHitTestTitleBar(const MosWm *wm, int32_t x, int32_t y);

/* Returns window index whose content area contains (x,y),
 * MOS_WM_WINDOW_COUNT if none. Useful for routing clicks to content. */
uint8_t MosWmHitTestContent(const MosWm *wm, int32_t x, int32_t y,
                              int32_t *outLocalX, int32_t *outLocalY);

#endif /* MOTASIMOS_WM_H */
