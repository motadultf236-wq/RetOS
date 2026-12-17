/*
 * MotasimOS - Desktop
 * ---------------------------------------------------------------------
 * Fully original implementation.
 *
 * Background: a vertical dither gradient from dark blue (top) to
 * slightly lighter blue (bottom) using a 2x2 checkerboard pattern,
 * then "MotasimOS" drawn in the center in the bitmap font.
 *
 * Icons: 12x12 pixel hand-drawn bitmaps for terminal, editor, and
 * file explorer, each with a label beneath it.
 *
 * Taskbar: a strip at the bottom with one button per open window.
 */

#include "desktop.h"
#include "graphics.h"
#include "font.h"

/* VGA palette indices used throughout */
#define MOS_BG_DARK    0x01  /* blue */
#define MOS_BG_LIGHT   0x09  /* bright blue */
#define MOS_TASKBAR_BG 0x08  /* dark grey */
#define MOS_TASKBAR_FG 0x07  /* light grey */
#define MOS_TASKBAR_ACTIVE 0x0F /* white */
#define MOS_ICON_COLOR 0x0F  /* white */
#define MOS_ICON_LABEL 0x0F
#define MOS_ICON_OPEN  0x0A  /* green tint on open app icon */

/* Icon pixel bitmaps: 12 wide x 12 tall, 1=foreground 0=background */
static const uint8_t kIconTerminal[12][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1},
};

static const uint8_t kIconEditor[12][12] = {
    {0,0,0,1,1,1,1,1,0,0,0,0},
    {0,0,1,0,0,0,0,0,1,0,0,0},
    {0,0,1,0,1,0,0,0,1,0,0,0},
    {0,0,1,0,1,1,0,0,1,0,0,0},
    {0,0,1,0,1,0,0,0,1,0,0,0},
    {0,0,1,0,0,0,0,0,1,0,0,0},
    {0,0,1,0,0,0,0,0,1,0,0,0},
    {0,0,1,0,1,1,1,0,1,0,0,0},
    {0,0,1,0,0,0,0,0,1,0,0,0},
    {0,0,1,0,0,0,0,0,1,0,0,0},
    {0,0,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0},
};

static const uint8_t kIconExplorer[12][12] = {
    {0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,0,0,0,0,0,0,0},
    {1,1,1,1,1,1,1,1,1,1,1,0},
    {1,0,0,0,0,0,0,0,0,0,1,0},
    {1,0,1,1,0,1,1,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,1,0},
    {1,0,1,0,0,1,0,0,0,0,1,0},
    {1,0,1,0,0,1,0,0,0,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,1,0},
    {1,0,1,1,1,0,1,1,1,0,1,0},
    {1,0,0,0,0,0,0,0,0,0,1,0},
    {1,1,1,1,1,1,1,1,1,1,1,0},
};

/* Icon positions on the desktop (top-left corner of the 12x12 bitmap) */
static const int32_t kIconX[MOS_ICON_COUNT] = { 8,  8,  8 };
static const int32_t kIconY[MOS_ICON_COUNT] = { 8, 36, 64 };

static const char * const kIconLabel[MOS_ICON_COUNT] = {
    "term",
    "edit",
    "files",
};

/* Taskbar button width and positions */
#define MOS_TASKBAR_BTN_W  60
#define MOS_TASKBAR_BTN_H  (MOS_TASKBAR_HEIGHT - 2)

static void MosDrawIcon(int32_t x, int32_t y,
                         const uint8_t bitmap[12][12],
                         uint8_t color)
{
    int32_t row;
    int32_t col;

    for (row = 0; row < 12; row++) {
        for (col = 0; col < 12; col++) {
            if (bitmap[row][col]) {
                MosGfxPutPixel(x + col, y + row, color);
            }
        }
    }
}

void MosDesktopInit(MosDesktopState *state)
{
    uint8_t i;

    for (i = 0; i < MOS_ICON_COUNT; i++) {
        state->open[i] = 0;
    }
    state->startMenuOpen     = 0;
    state->startMenuCategory = MOS_MENU_NONE;
}

void MosDesktopDrawBackground(void)
{
    int32_t x;
    int32_t y;

    /* Sky gradient: bright cyan at horizon (y=MOS_DESKTOP_HEIGHT-1)
     * fading to deep blue at the top (y=0). Uses a 2-color dither
     * that shifts from all-deep-blue at top to all-cyan at horizon. */
    for (y = 0; y < MOS_DESKTOP_HEIGHT; y++) {
        for (x = 0; x < 320; x++) {
            uint8_t color;
            /* threshold: 0 at top (all dark blue), 8 at horizon (all cyan) */
            int32_t threshold = (y * 9) / MOS_DESKTOP_HEIGHT;

            if (threshold >= 7) {
                color = 0x0B; /* bright cyan near horizon */
            } else if (threshold >= 4 && ((x + y) & 1)) {
                color = 0x0B; /* mid-sky dither */
            } else if (threshold >= 2 && (((x + y) & 3) == 0)) {
                color = 0x09; /* upper-sky occasional bright blue */
            } else {
                color = 0x01; /* deep blue */
            }
            MosGfxPutPixel(x, y, color);
        }
    }

    /* Rolling hills: two overlapping sine-ish curves made of parabolic
     * arcs drawn as filled regions from the bottom up.
     * Far hill: lighter green, covers roughly y=100..MOS_DESKTOP_HEIGHT */
    {
        /* Hill shape stored as y-boundary per x column using a simple
         * piecewise curve. Far hill peaks near x=200. */
        int32_t peakY   = 108;
        int32_t peakX   = 200;
        int32_t leftX   = -40;
        int32_t rightX  = 360;

        for (x = 0; x < 320; x++) {
            int32_t hillY;
            int32_t dx;

            /* Parabola: hillY = peakY + (x - peakX)^2 / scale */
            dx    = x - peakX;
            hillY = peakY + (dx * dx) / 80;

            if (hillY < 0) { hillY = 0; }
            if (hillY >= MOS_DESKTOP_HEIGHT) { hillY = MOS_DESKTOP_HEIGHT; }
            (void)leftX; (void)rightX;

            for (y = hillY; y < MOS_DESKTOP_HEIGHT; y++) {
                /* Shade: lighter at crest, darker lower */
                uint8_t shade;

                if (y < hillY + 6) {
                    shade = 0x0A; /* bright green crest */
                } else if (y < hillY + 18) {
                    shade = 0x02; /* mid green */
                } else {
                    shade = 0x02;
                }
                MosGfxPutPixel(x, y, shade);
            }
        }
    }

    /* Near hill: darker green, covers roughly y=118..MOS_DESKTOP_HEIGHT,
     * peaks left of center at x=120. */
    {
        int32_t peakY = 118;
        int32_t peakX = 120;

        for (x = 0; x < 320; x++) {
            int32_t hillY;
            int32_t dx = x - peakX;

            hillY = peakY + (dx * dx) / 60;
            if (hillY < 0) { hillY = 0; }
            if (hillY >= MOS_DESKTOP_HEIGHT) { hillY = MOS_DESKTOP_HEIGHT; }

            for (y = hillY; y < MOS_DESKTOP_HEIGHT; y++) {
                uint8_t shade;

                if (y < hillY + 5) {
                    shade = 0x0A; /* bright green crest */
                } else {
                    shade = 0x02; /* darker green body */
                }
                MosGfxPutPixel(x, y, shade);
            }
        }
    }

    /* Clouds: three hand-positioned elliptical blobs drawn as filled
     * rectangles with rounded corners approximated by pixel patterns. */
    {
        /* cloud helper: draws a simple layered cloud blob at (cx, cy) */
        /* Cloud 1 */
        MosGfxFillRect(60,  22, 36, 5, 0x0F);
        MosGfxFillRect(56,  24, 44, 8, 0x0F);
        MosGfxFillRect(60,  28, 36, 5, 0x0F);

        /* Cloud 2 */
        MosGfxFillRect(160, 14, 28, 4, 0x0F);
        MosGfxFillRect(156, 16, 36, 7, 0x0F);
        MosGfxFillRect(160, 20, 28, 4, 0x0F);

        /* Cloud 3 */
        MosGfxFillRect(240, 30, 22, 4, 0x07);
        MosGfxFillRect(236, 32, 30, 6, 0x07);
        MosGfxFillRect(240, 36, 22, 3, 0x07);
    }

    /* MotasimOS watermark - bottom right, subtle */
    MosFontDrawString(246, MOS_DESKTOP_HEIGHT - 10, "MotasimOS", 0x07);
}

void MosDesktopDrawIcons(const MosDesktopState *state)
{
    uint8_t i;

    for (i = 0; i < MOS_ICON_COUNT; i++) {
        uint8_t color = state->open[i] ? MOS_ICON_OPEN : MOS_ICON_COLOR;
        const uint8_t (*bitmap)[12] = (i == MOS_ICON_TERMINAL) ? kIconTerminal :
                                       (i == MOS_ICON_EDITOR)   ? kIconEditor   :
                                                                   kIconExplorer;

        MosDrawIcon(kIconX[i], kIconY[i], bitmap, color);
        MosFontDrawString(kIconX[i], kIconY[i] + 13, kIconLabel[i],
                          state->open[i] ? MOS_ICON_OPEN : MOS_ICON_LABEL);
    }
}

void MosDesktopDrawTaskbar(const MosDesktopState *state, uint8_t focusIndex)
{
    uint8_t i;
    int32_t btnX = 68; /* window buttons start after the M button */

    /* Taskbar background */
    MosGfxFillRect(0, MOS_TASKBAR_Y, 320, MOS_TASKBAR_HEIGHT, 0x08);
    MosGfxFillRect(0, MOS_TASKBAR_Y, 320, 1, 0x07);

    /* M start button */
    MosGfxFillRect(2, MOS_TASKBAR_Y + 1, 62, MOS_TASKBAR_BTN_H,
                   state->startMenuOpen ? 0x01 : 0x07);
    MosFontDrawString(4, MOS_TASKBAR_Y + 3,
                      "M  Games Web Other",
                      state->startMenuOpen ? 0x0F : 0x00);

    /* Separator */
    MosGfxFillRect(66, MOS_TASKBAR_Y + 1, 1, MOS_TASKBAR_BTN_H, 0x07);

    /* Open window buttons */
    for (i = 0; i < MOS_ICON_COUNT; i++) {
        uint8_t active;
        uint8_t btnColor;
        uint8_t txtColor;

        if (!state->open[i]) { continue; }

        active   = (uint8_t)(i == focusIndex);
        btnColor = active ? 0x07 : 0x08;
        txtColor = active ? 0x00 : 0x0F;

        MosGfxFillRect(btnX, MOS_TASKBAR_Y + 1, MOS_TASKBAR_BTN_W,
                        MOS_TASKBAR_BTN_H, btnColor);
        MosFontDrawString(btnX + 3, MOS_TASKBAR_Y + 3,
                          kIconLabel[i], txtColor);

        btnX += MOS_TASKBAR_BTN_W + 2;
    }
}

/* Start menu: pops up above the taskbar, left-aligned */
#define MOS_MENU_X       2
#define MOS_MENU_Y       (MOS_TASKBAR_Y - 58)
#define MOS_MENU_W       90
#define MOS_MENU_H       56
#define MOS_MENU_ROW_H   10

static const char * const kMenuCategories[MOS_MENU_CAT_COUNT] = {
    "Games",
    "Web",
    "Other",
};

/* Sub-items per category */
static const char * const kGamesItems[] = { "guess", "react", 0 };
static const char * const kWebItems[]   = { "(use terminal: ping)", 0 };
static const char * const kOtherItems[] = { "sysinfo", "hello", 0 };

static const char * const * const kMenuItems[MOS_MENU_CAT_COUNT] = {
    kGamesItems,
    kWebItems,
    kOtherItems,
};

void MosDesktopDrawStartMenu(const MosDesktopState *state)
{
    uint8_t cat;
    int32_t y;

    if (!state->startMenuOpen) { return; }

    /* Menu background */
    MosGfxFillRect(MOS_MENU_X, MOS_MENU_Y, MOS_MENU_W, MOS_MENU_H, 0x07);
    MosGfxFillRect(MOS_MENU_X, MOS_MENU_Y, MOS_MENU_W, 1, 0x0F);
    MosGfxFillRect(MOS_MENU_X, MOS_MENU_Y, 1, MOS_MENU_H, 0x0F);
    MosGfxFillRect(MOS_MENU_X + MOS_MENU_W - 1, MOS_MENU_Y, 1, MOS_MENU_H, 0x08);
    MosGfxFillRect(MOS_MENU_X, MOS_MENU_Y + MOS_MENU_H - 1, MOS_MENU_W, 1, 0x08);

    y = MOS_MENU_Y + 2;

    for (cat = 0; cat < MOS_MENU_CAT_COUNT; cat++) {
        uint8_t catSelected = (uint8_t)(state->startMenuCategory == cat);
        uint8_t bgColor     = catSelected ? 0x01 : 0x07;
        uint8_t textColor   = catSelected ? 0x0F : 0x00;

        MosGfxFillRect(MOS_MENU_X + 1, y, MOS_MENU_W - 2, MOS_MENU_ROW_H, bgColor);
        MosFontDrawString(MOS_MENU_X + 4, y + 2, kMenuCategories[cat], textColor);
        y += MOS_MENU_ROW_H;

        /* If this category is selected, show its sub-items indented */
        if (catSelected) {
            uint8_t item = 0;

            while (kMenuItems[cat][item] != 0) {
                MosGfxFillRect(MOS_MENU_X + 1, y, MOS_MENU_W - 2, MOS_MENU_ROW_H, 0x08);
                MosFontDrawString(MOS_MENU_X + 12, y + 2,
                                  kMenuItems[cat][item], 0x0F);
                y += MOS_MENU_ROW_H;
                item++;
            }
        }
    }
}

uint8_t MosDesktopHitTestStartButton(int32_t x, int32_t y)
{
    if (x >= 2 && x < 66 && y >= MOS_TASKBAR_Y && y < 200) {
        return 1;
    }
    return 0;
}

const char *MosDesktopHitTestStartMenu(const MosDesktopState *state,
                                        int32_t x, int32_t y,
                                        uint8_t *outClose)
{
    int32_t menuY;
    uint8_t cat;

    *outClose = 0;

    if (!state->startMenuOpen) { return 0; }

    /* Click outside the menu closes it */
    if (x < MOS_MENU_X || x >= MOS_MENU_X + MOS_MENU_W ||
        y < MOS_MENU_Y || y >= MOS_MENU_Y + MOS_MENU_H) {
        *outClose = 1;
        return 0;
    }

    menuY = MOS_MENU_Y + 2;

    for (cat = 0; cat < MOS_MENU_CAT_COUNT; cat++) {
        /* Hit the category row */
        if (y >= menuY && y < menuY + MOS_MENU_ROW_H) {
            *outClose = 0; /* keep menu open to show sub-items */
            return 0;      /* caller sets the category */
        }
        menuY += MOS_MENU_ROW_H;

        /* Check sub-items if this category is expanded */
        if (state->startMenuCategory == cat) {
            uint8_t item = 0;

            while (kMenuItems[cat][item] != 0) {
                if (y >= menuY && y < menuY + MOS_MENU_ROW_H) {
                    *outClose = 1;
                    /* Web items are not runnable yet */
                    if (cat == MOS_MENU_WEB) { return 0; }
                    return kMenuItems[cat][item];
                }
                menuY += MOS_MENU_ROW_H;
                item++;
            }
        }
    }

    return 0;
}

/* Helper: which category row was clicked (returns MOS_MENU_NONE if none) */
uint8_t MosDesktopHitTestMenuCategory(const MosDesktopState *state,
                                       int32_t x, int32_t y)
{
    int32_t menuY = MOS_MENU_Y + 2;
    uint8_t cat;

    if (!state->startMenuOpen) { return MOS_MENU_NONE; }
    if (x < MOS_MENU_X || x >= MOS_MENU_X + MOS_MENU_W) { return MOS_MENU_NONE; }

    for (cat = 0; cat < MOS_MENU_CAT_COUNT; cat++) {
        if (y >= menuY && y < menuY + MOS_MENU_ROW_H) {
            return cat;
        }
        menuY += MOS_MENU_ROW_H;

        if (state->startMenuCategory == cat) {
            uint8_t item = 0;
            while (kMenuItems[cat][item] != 0) {
                menuY += MOS_MENU_ROW_H;
                item++;
            }
        }
    }
    return MOS_MENU_NONE;
}

uint8_t MosDesktopHitTestIcon(int32_t x, int32_t y)
{
    uint8_t i;

    for (i = 0; i < MOS_ICON_COUNT; i++) {
        if (x >= kIconX[i] && x < kIconX[i] + 12 &&
            y >= kIconY[i] && y < kIconY[i] + 20) {
            return i;
        }
    }
    return MOS_ICON_COUNT;
}

uint8_t MosDesktopHitTestTaskbar(int32_t x, int32_t y,
                                   const MosDesktopState *state)
{
    int32_t btnX = 2;
    uint8_t i;

    if (y < MOS_TASKBAR_Y) {
        return MOS_ICON_COUNT;
    }

    for (i = 0; i < MOS_ICON_COUNT; i++) {
        if (!state->open[i]) {
            continue;
        }
        if (x >= btnX && x < btnX + MOS_TASKBAR_BTN_W) {
            return i;
        }
        btnX += MOS_TASKBAR_BTN_W + 2;
    }
    return MOS_ICON_COUNT;
}
