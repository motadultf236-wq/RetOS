/*
 * MotasimOS - Desktop
 * ---------------------------------------------------------------------
 * Draws the desktop background (gradient-style dithered pattern with
 * the MotasimOS name), desktop icons for launching apps, and a taskbar
 * at the bottom showing which windows are open.
 *
 * Coordinate system: the usable desktop area is
 * x: 0..319, y: 0..(MOS_DESKTOP_HEIGHT-1), with the taskbar occupying
 * y: MOS_TASKBAR_Y..199 (bottom strip).
 */

#ifndef MOTASIMOS_DESKTOP_H
#define MOTASIMOS_DESKTOP_H

#include <stdint.h>

#define MOS_TASKBAR_HEIGHT 12
#define MOS_TASKBAR_Y      (200 - MOS_TASKBAR_HEIGHT)
#define MOS_DESKTOP_HEIGHT MOS_TASKBAR_Y

/* Icon indices */
#define MOS_ICON_TERMINAL   0
#define MOS_ICON_EDITOR     1
#define MOS_ICON_EXPLORER   2
#define MOS_ICON_COUNT      3

/* Window slot indices - matches icon order and wm.h slot order */
#define MOS_WIN_TERMINAL    0
#define MOS_WIN_EDITOR      1
#define MOS_WIN_EXPLORER    2

/* Start menu categories */
#define MOS_MENU_NONE    0xFF
#define MOS_MENU_GAMES   0
#define MOS_MENU_WEB     1
#define MOS_MENU_OTHER   2
#define MOS_MENU_CAT_COUNT 3

typedef struct {
    uint8_t open[MOS_ICON_COUNT]; /* which windows are currently open */
    uint8_t startMenuOpen;
    uint8_t startMenuCategory; /* MOS_MENU_* or MOS_MENU_NONE */
} MosDesktopState;

void    MosDesktopInit(MosDesktopState *state);
void    MosDesktopDrawBackground(void);
void    MosDesktopDrawIcons(const MosDesktopState *state);
void    MosDesktopDrawTaskbar(const MosDesktopState *state, uint8_t focusIndex);
void    MosDesktopDrawStartMenu(const MosDesktopState *state);

/* Returns icon index (0..MOS_ICON_COUNT-1) if (x,y) hit a desktop icon,
 * MOS_ICON_COUNT if no icon was hit. */
uint8_t MosDesktopHitTestIcon(int32_t x, int32_t y);

/* Returns taskbar button index if (x,y) hit a taskbar button for an
 * open window, MOS_ICON_COUNT otherwise. */
uint8_t MosDesktopHitTestTaskbar(int32_t x, int32_t y, const MosDesktopState *state);

/* Returns 1 if (x,y) hit the start button. */
uint8_t MosDesktopHitTestStartButton(int32_t x, int32_t y);

/* Hit-tests a click inside the start menu. Returns the app name string
 * to run (for Games/Other entries) or NULL if no runnable item was hit.
 * Sets *outClose=1 if the menu should close regardless. */
const char *MosDesktopHitTestStartMenu(const MosDesktopState *state,
                                        int32_t x, int32_t y,
                                        uint8_t *outClose);

uint8_t MosDesktopHitTestMenuCategory(const MosDesktopState *state,
                                       int32_t x, int32_t y);

#endif /* MOTASIMOS_DESKTOP_H */
