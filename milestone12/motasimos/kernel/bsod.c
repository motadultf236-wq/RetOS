/*
 * MotasimOS - BSOD (Kernel Panic Screen)
 * ---------------------------------------------------------------------
 * Writes directly to the VGA graphics framebuffer (0xA0000, mode 13h)
 * AND the VGA text buffer (0xB8000) simultaneously. The graphics buffer
 * is what's actually displayed; the text buffer write is a safety net
 * in case mode 13h was never set up.
 * Uses no external dependencies - no libc, no other kernel headers,
 * no stdlib. Intentionally standalone so it works even when the
 * subsystem that caused the panic is what's broken.
 */

#include "bsod.h"

/* Own type aliases - no stdint.h dependency */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

#define VGA_TEXT    ((volatile u16 *)0xB8000)
#define VGA_GFX     ((volatile u8  *)0xA0000)
#define VGA_COLS    80
#define VGA_ROWS    25
#define GFX_W       320
#define GFX_H       200
#define BSOD_BLUE   0x01
#define BSOD_WHITE  0x0F
#define BSOD_RED    0x04
#define BSOD_GREY   0x07
#define TEXT_BLUE   0x1F   /* white on blue in text mode attr */
#define TEXT_RED    0x4F   /* white on red */
#define TEXT_GREY   0x70   /* black on grey */

/* ------------------------------------------------------------------ */
/* Graphics framebuffer helpers                                         */
/* ------------------------------------------------------------------ */

static void GfxFill(u32 x, u32 y, u32 w, u32 h, u8 color)
{
    u32 row, col;
    for (row = y; row < y + h && row < GFX_H; row++)
        for (col = x; col < x + w && col < GFX_W; col++)
            VGA_GFX[row * GFX_W + col] = color;
}

/* 3x5 micro-font: each glyph is 5 rows, each row is 3 bits in a byte
 * (bit2=left, bit1=mid, bit0=right). Covers A-Z, 0-9, space, colon,
 * underscore, period, slash, hyphen. Enough for panic messages. */
static const u8 kMicroFont[128][5] = {
    ['A'] = {0x07,0x05,0x07,0x05,0x05},
    ['B'] = {0x06,0x05,0x06,0x05,0x06},
    ['C'] = {0x07,0x04,0x04,0x04,0x07},
    ['D'] = {0x06,0x05,0x05,0x05,0x06},
    ['E'] = {0x07,0x04,0x06,0x04,0x07},
    ['F'] = {0x07,0x04,0x06,0x04,0x04},
    ['G'] = {0x07,0x04,0x05,0x05,0x07},
    ['H'] = {0x05,0x05,0x07,0x05,0x05},
    ['I'] = {0x07,0x02,0x02,0x02,0x07},
    ['J'] = {0x01,0x01,0x01,0x05,0x07},
    ['K'] = {0x05,0x05,0x06,0x05,0x05},
    ['L'] = {0x04,0x04,0x04,0x04,0x07},
    ['M'] = {0x05,0x07,0x05,0x05,0x05},
    ['N'] = {0x05,0x07,0x07,0x05,0x05},
    ['O'] = {0x07,0x05,0x05,0x05,0x07},
    ['P'] = {0x07,0x05,0x07,0x04,0x04},
    ['Q'] = {0x07,0x05,0x05,0x07,0x01},
    ['R'] = {0x07,0x05,0x07,0x06,0x05},
    ['S'] = {0x07,0x04,0x07,0x01,0x07},
    ['T'] = {0x07,0x02,0x02,0x02,0x02},
    ['U'] = {0x05,0x05,0x05,0x05,0x07},
    ['V'] = {0x05,0x05,0x05,0x05,0x02},
    ['W'] = {0x05,0x05,0x05,0x07,0x05},
    ['X'] = {0x05,0x05,0x02,0x05,0x05},
    ['Y'] = {0x05,0x05,0x02,0x02,0x02},
    ['Z'] = {0x07,0x01,0x02,0x04,0x07},
    ['0'] = {0x07,0x05,0x05,0x05,0x07},
    ['1'] = {0x02,0x06,0x02,0x02,0x07},
    ['2'] = {0x07,0x01,0x07,0x04,0x07},
    ['3'] = {0x07,0x01,0x07,0x01,0x07},
    ['4'] = {0x05,0x05,0x07,0x01,0x01},
    ['5'] = {0x07,0x04,0x07,0x01,0x07},
    ['6'] = {0x07,0x04,0x07,0x05,0x07},
    ['7'] = {0x07,0x01,0x01,0x01,0x01},
    ['8'] = {0x07,0x05,0x07,0x05,0x07},
    ['9'] = {0x07,0x05,0x07,0x01,0x07},
    [' '] = {0x00,0x00,0x00,0x00,0x00},
    [':'] = {0x00,0x02,0x00,0x02,0x00},
    ['_'] = {0x00,0x00,0x00,0x00,0x07},
    ['.'] = {0x00,0x00,0x00,0x00,0x02},
    ['/'] = {0x01,0x01,0x02,0x04,0x04},
    ['-'] = {0x00,0x00,0x07,0x00,0x00},
    ['('] = {0x03,0x04,0x04,0x04,0x03},
    [')'] = {0x06,0x01,0x01,0x01,0x06},
    ['!'] = {0x02,0x02,0x02,0x00,0x02},
};

static void GfxDrawChar(u32 x, u32 y, char c, u8 color)
{
    u8  row, col;
    u8  idx = (u8)c;
    const u8 *g;

    if (idx >= 'a' && idx <= 'z') idx = (u8)(idx - 'a' + 'A');
    if (idx >= 128) idx = ' ';
    g = kMicroFont[idx];

    for (row = 0; row < 5; row++) {
        for (col = 0; col < 3; col++) {
            if (g[row] & (u8)(4 >> col)) {
                if (y + row < GFX_H && x + col < GFX_W)
                    VGA_GFX[(y + row) * GFX_W + x + col] = color;
            }
        }
    }
}

static void GfxDrawStr(u32 x, u32 y, const char *s, u8 color)
{
    while (*s && x + 4 <= GFX_W) {
        GfxDrawChar(x, y, *s++, color);
        x += 4;
    }
}

/* ------------------------------------------------------------------ */
/* Text buffer helpers                                                  */
/* ------------------------------------------------------------------ */

static void TextFill(u8 row, u8 attr)
{
    u8 col;
    for (col = 0; col < VGA_COLS; col++)
        VGA_TEXT[(u16)(row * VGA_COLS + col)] = (u16)((attr << 8) | ' ');
}

static void TextWrite(u8 col, u8 row, const char *s, u8 attr)
{
    while (*s && col < VGA_COLS)
        VGA_TEXT[(u16)(row * VGA_COLS + col++)] = (u16)((attr << 8) | (u8)*s++);
}

/* ------------------------------------------------------------------ */
/* Public API                                                           */
/* ------------------------------------------------------------------ */

void MosBsod(const char *reason)
{
    u8 row;

    __asm__ __volatile__("cli");

    /* --- Graphics framebuffer (mode 13h, what's actually displayed) -- */
    GfxFill(0, 0, GFX_W, GFX_H, BSOD_BLUE);

    /* White title bar */
    GfxFill(0, 0, GFX_W, 12, BSOD_WHITE);
    GfxDrawStr(4, 3, "MOTASIMOS - KERNEL PANIC", BSOD_BLUE);

    /* Red error highlight bar */
    GfxFill(0, 70, GFX_W, 12, BSOD_RED);
    GfxDrawStr(4, 73, "STOP:", BSOD_WHITE);
    GfxDrawStr(28, 73, reason, BSOD_WHITE);

    /* Body text */
    GfxDrawStr(4, 90,  "A PROBLEM HAS BEEN DETECTED AND",     BSOD_WHITE);
    GfxDrawStr(4, 98,  "MOTASIMOS HAS BEEN SHUT DOWN.",        BSOD_WHITE);
    GfxDrawStr(4, 110, "IF THIS IS THE FIRST TIME YOU SAW",    BSOD_WHITE);
    GfxDrawStr(4, 118, "THIS SCREEN RESTART YOUR COMPUTER.",   BSOD_WHITE);
    GfxDrawStr(4, 130, "IF IT APPEARS AGAIN FILE A BUG AT",   BSOD_WHITE);
    GfxDrawStr(4, 138, "GITHUB.COM/MOTADULTF236-WQ",          BSOD_GREY);

    /* Grey footer */
    GfxFill(0, 188, GFX_W, 12, BSOD_GREY);
    GfxDrawStr(60, 191, "MOTASIMOS HAS BEEN HALTED", BSOD_BLUE);

    /* --- VGA text buffer (safety net if mode 13h not active) --- */
    for (row = 0; row < VGA_ROWS; row++) TextFill(row, TEXT_BLUE);
    TextFill(0,  TEXT_GREY);
    TextFill(24, TEXT_GREY);
    TextWrite(30, 0,  "MotasimOS",                 TEXT_GREY);
    TextFill(3, TEXT_RED);
    TextWrite(2,  3,  "KERNEL PANIC",              TEXT_RED);
    TextWrite(2,  6,  "A problem has been detected.", TEXT_BLUE);
    TextWrite(2,  7,  "MotasimOS has been halted.",  TEXT_BLUE);
    TextFill(14, TEXT_RED);
    TextWrite(2,  14, "STOP: ",                    TEXT_RED);
    TextWrite(8,  14, reason,                      TEXT_RED);
    TextWrite(2,  18, "github.com/motadultf236-wq/Motasim-OS-beta-one", TEXT_BLUE);
    TextWrite(15, 22, "* System Halted *",         TEXT_GREY);

    for (;;) { __asm__ __volatile__("hlt"); }
}
