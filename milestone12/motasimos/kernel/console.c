/*
 * MotasimOS - VGA Text Console
 * ---------------------------------------------------------------------
 * Fully original implementation. Writes directly to the VGA text-mode
 * framebuffer at 0xB8000, one 16-bit (character, attribute) cell per
 * column, 80 columns by 25 rows.
 */

#include "console.h"

#define VGA_MEMORY  ((volatile uint16_t *)0xB8000)
#define VGA_WIDTH   80
#define VGA_HEIGHT  25

static uint8_t  gConsoleColor;
static uint32_t gConsoleRow;
static uint32_t gConsoleColumn;

static uint16_t MosMakeVgaEntry(char character, uint8_t color)
{
    return (uint16_t)(unsigned char)character | ((uint16_t)color << 8);
}

static void MosConsoleScroll(void)
{
    uint32_t row;
    uint32_t col;

    for (row = 1; row < VGA_HEIGHT; row++) {
        for (col = 0; col < VGA_WIDTH; col++) {
            VGA_MEMORY[(row - 1) * VGA_WIDTH + col] = VGA_MEMORY[row * VGA_WIDTH + col];
        }
    }

    for (col = 0; col < VGA_WIDTH; col++) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = MosMakeVgaEntry(' ', gConsoleColor);
    }

    gConsoleRow = VGA_HEIGHT - 1;
}

void MosConsoleSetColor(uint8_t foreground, uint8_t background)
{
    gConsoleColor = (uint8_t)(foreground | (background << 4));
}

void MosConsoleClear(void)
{
    uint32_t row;
    uint32_t col;

    for (row = 0; row < VGA_HEIGHT; row++) {
        for (col = 0; col < VGA_WIDTH; col++) {
            VGA_MEMORY[row * VGA_WIDTH + col] = MosMakeVgaEntry(' ', gConsoleColor);
        }
    }

    gConsoleRow = 0;
    gConsoleColumn = 0;
}

void MosConsoleInit(void)
{
    gConsoleColor = (uint8_t)0x0F; /* white on black */
    gConsoleRow = 0;
    gConsoleColumn = 0;
    MosConsoleClear();
}

void MosConsoleWriteChar(char character)
{
    if (character == '\n') {
        gConsoleColumn = 0;
        gConsoleRow++;
    } else if (character == '\r') {
        gConsoleColumn = 0;
    } else {
        VGA_MEMORY[gConsoleRow * VGA_WIDTH + gConsoleColumn] = MosMakeVgaEntry(character, gConsoleColor);
        gConsoleColumn++;
        if (gConsoleColumn >= VGA_WIDTH) {
            gConsoleColumn = 0;
            gConsoleRow++;
        }
    }

    if (gConsoleRow >= VGA_HEIGHT) {
        MosConsoleScroll();
    }
}

void MosConsoleWriteString(const char *text)
{
    while (*text != '\0') {
        MosConsoleWriteChar(*text);
        text++;
    }
}
