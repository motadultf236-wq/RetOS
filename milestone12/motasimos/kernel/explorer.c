/*
 * MotasimOS - File Explorer
 * ---------------------------------------------------------------------
 * Fully original implementation. No libc used.
 */

#include "explorer.h"
#include "fs.h"
#include "font.h"
#include "graphics.h"

#define MOS_EXPLORER_ROW_H   9
#define MOS_EXPLORER_COLOR_BG       0x00
#define MOS_EXPLORER_COLOR_TEXT     0x0F
#define MOS_EXPLORER_COLOR_SELECTED 0x01
#define MOS_EXPLORER_COLOR_MEXE     0x0A  /* green for .mexe */
#define MOS_EXPLORER_COLOR_MPKG     0x0E  /* yellow for .mpkg */
#define MOS_EXPLORER_COLOR_TEXT_    0x07  /* dim for plain text */

static uint8_t MosExplorerStrEndsWith(const char *str, const char *suffix)
{
    uint8_t strLen  = 0;
    uint8_t sufLen  = 0;
    uint8_t i;

    while (str[strLen] != '\0')  { strLen++;  }
    while (suffix[sufLen] != '\0') { sufLen++; }

    if (sufLen > strLen) { return 0; }

    for (i = 0; i < sufLen; i++) {
        if (str[strLen - sufLen + i] != suffix[i]) {
            return 0;
        }
    }
    return 1;
}

static void MosExplorerCopyStr(char *dst, const char *src, uint8_t maxLen)
{
    uint8_t i = 0;

    while (src[i] != '\0' && i < maxLen) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

void MosExplorerInit(MosExplorer *explorer)
{
    explorer->count        = 0;
    explorer->selected     = 0xFF; /* nothing selected */
    explorer->scrollOffset = 0;
    MosExplorerRefresh(explorer);
}

void MosExplorerRefresh(MosExplorer *explorer)
{
    uint8_t     i;
    MosFsFileInfo info;

    explorer->count    = 0;
    explorer->selected = 0xFF;

    for (i = 0; i < MosFsGetFileCount() && explorer->count < MOS_EXPLORER_MAX_FILES; i++) {
        if (!MosFsGetFileInfo(i, &info)) { continue; }

        MosExplorerCopyStr(explorer->names[explorer->count], info.name, 19);

        if (MosExplorerStrEndsWith(info.name, ".mexe")) {
            explorer->types[explorer->count] = 1;
        } else if (MosExplorerStrEndsWith(info.name, ".mpkg")) {
            explorer->types[explorer->count] = 2;
        } else {
            explorer->types[explorer->count] = 0;
        }

        explorer->count++;
    }
}

void MosExplorerDraw(const MosExplorer *explorer, int32_t x, int32_t y,
                      int32_t width, int32_t height)
{
    uint8_t i;
    int32_t rowY = y;

    /* Fill background */
    MosGfxFillRect(x, y, width, height, MOS_EXPLORER_COLOR_BG);

    if (explorer->count == 0) {
        MosFontDrawString(x + 2, y + 2, "(empty)", 0x07);
        return;
    }

    for (i = 0; i < explorer->count; i++) {
        uint8_t selected = (uint8_t)(i == explorer->selected);
        uint8_t textColor;

        if (rowY + MOS_EXPLORER_ROW_H > y + height) { break; }

        if (selected) {
            MosGfxFillRect(x, rowY, width, MOS_EXPLORER_ROW_H,
                           MOS_EXPLORER_COLOR_SELECTED);
        }

        switch (explorer->types[i]) {
            case 1:  textColor = MOS_EXPLORER_COLOR_MEXE; break;
            case 2:  textColor = MOS_EXPLORER_COLOR_MPKG; break;
            default: textColor = selected ? 0x0F : MOS_EXPLORER_COLOR_TEXT_; break;
        }

        MosFontDrawString(x + 2, rowY + 1, explorer->names[i], textColor);
        rowY += MOS_EXPLORER_ROW_H;
    }
}

uint8_t MosExplorerHandleClick(MosExplorer *explorer, int32_t cx, int32_t cy,
                                const char **outName)
{
    uint8_t row = (uint8_t)(cy / MOS_EXPLORER_ROW_H);

    if (row >= explorer->count) {
        return MOS_EXPLORER_ACTION_NONE;
    }

    if (explorer->selected == row) {
        /* Second click on already-selected item: open or run */
        *outName = explorer->names[row];

        if (explorer->types[row] == 1) {
            return MOS_EXPLORER_ACTION_RUN;
        } else {
            return MOS_EXPLORER_ACTION_OPEN;
        }
    }

    explorer->selected = row;
    return MOS_EXPLORER_ACTION_NONE;
}
