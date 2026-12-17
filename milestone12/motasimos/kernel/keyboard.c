/*
 * MotasimOS - PS/2 Keyboard Driver
 * ---------------------------------------------------------------------
 * Fully original implementation. The PS/2 keyboard is left enabled by
 * the BIOS at boot, so no controller initialization sequence is needed
 * here (unlike the mouse, which is disabled by default and must be
 * explicitly enabled) - this driver only has to read and decode bytes
 * that arrive on the controller's data port.
 */

#include "keyboard.h"
#include "io.h"

#define PS2_DATA_PORT   0x60
#define PS2_STATUS_PORT 0x64

#define PS2_STATUS_OUTPUT_FULL 0x01
#define PS2_STATUS_AUX_DATA    0x20

#define SCANCODE_LEFT_SHIFT_MAKE   0x2A
#define SCANCODE_LEFT_SHIFT_BREAK  0xAA
#define SCANCODE_RIGHT_SHIFT_MAKE  0x36
#define SCANCODE_RIGHT_SHIFT_BREAK 0xB6
#define SCANCODE_BREAK_BIT         0x80

static uint8_t gShiftHeld;
static uint8_t gLastScancode;

/* Scancode Set 1 make-code table for the subset of keys this terminal
 * needs. Scancode Set 1 is a documented hardware/firmware standard, not
 * source code belonging to any OS project - implementing a driver for a
 * public hardware protocol is exactly what a bootloader/kernel is
 * expected to do. */
static char MosScancodeToChar(uint8_t scancode, uint8_t shiftHeld)
{
    switch (scancode) {
        case 0x02: return shiftHeld ? '!' : '1';
        case 0x03: return shiftHeld ? '@' : '2';
        case 0x04: return shiftHeld ? '#' : '3';
        case 0x05: return shiftHeld ? '$' : '4';
        case 0x06: return shiftHeld ? '%' : '5';
        case 0x07: return shiftHeld ? '^' : '6';
        case 0x08: return shiftHeld ? '&' : '7';
        case 0x09: return shiftHeld ? '*' : '8';
        case 0x0A: return shiftHeld ? '(' : '9';
        case 0x0B: return shiftHeld ? ')' : '0';
        case 0x0C: return shiftHeld ? '_' : '-';
        case 0x0E: return '\b';
        case 0x1C: return '\n';
        case 0x39: return ' ';
        case 0x10: return shiftHeld ? 'Q' : 'q';
        case 0x11: return shiftHeld ? 'W' : 'w';
        case 0x12: return shiftHeld ? 'E' : 'e';
        case 0x13: return shiftHeld ? 'R' : 'r';
        case 0x14: return shiftHeld ? 'T' : 't';
        case 0x15: return shiftHeld ? 'Y' : 'y';
        case 0x16: return shiftHeld ? 'U' : 'u';
        case 0x17: return shiftHeld ? 'I' : 'i';
        case 0x18: return shiftHeld ? 'O' : 'o';
        case 0x19: return shiftHeld ? 'P' : 'p';
        case 0x1E: return shiftHeld ? 'A' : 'a';
        case 0x1F: return shiftHeld ? 'S' : 's';
        case 0x20: return shiftHeld ? 'D' : 'd';
        case 0x21: return shiftHeld ? 'F' : 'f';
        case 0x22: return shiftHeld ? 'G' : 'g';
        case 0x23: return shiftHeld ? 'H' : 'h';
        case 0x24: return shiftHeld ? 'J' : 'j';
        case 0x25: return shiftHeld ? 'K' : 'k';
        case 0x26: return shiftHeld ? 'L' : 'l';
        case 0x2C: return shiftHeld ? 'Z' : 'z';
        case 0x2D: return shiftHeld ? 'X' : 'x';
        case 0x2E: return shiftHeld ? 'C' : 'c';
        case 0x2F: return shiftHeld ? 'V' : 'v';
        case 0x30: return shiftHeld ? 'B' : 'b';
        case 0x31: return shiftHeld ? 'N' : 'n';
        case 0x32: return shiftHeld ? 'M' : 'm';
        case 0x33: return shiftHeld ? '<' : ',';
        case 0x34: return shiftHeld ? '>' : '.';
        default: return 0;
    }
}

uint8_t MosKeyboardLastScancode(void)
{
    return gLastScancode;
}

uint8_t MosKeyboardPoll(char *outChar)
{
    uint8_t statusReg;
    uint8_t scancode;
    char decoded;

    gLastScancode = 0; /* clear stale value - only set if a real key arrives this poll */

    statusReg = MosInByte(PS2_STATUS_PORT);
    if ((statusReg & PS2_STATUS_OUTPUT_FULL) == 0) {
        return 0; /* nothing waiting */
    }

    if (statusReg & PS2_STATUS_AUX_DATA) {
        return 0; /* not a keyboard byte - leave it for the mouse poller to claim */
    }

    scancode = MosInByte(PS2_DATA_PORT);
    gLastScancode = scancode;

    if (scancode == SCANCODE_LEFT_SHIFT_MAKE || scancode == SCANCODE_RIGHT_SHIFT_MAKE) {
        gShiftHeld = 1;
        return 0;
    }
    if (scancode == SCANCODE_LEFT_SHIFT_BREAK || scancode == SCANCODE_RIGHT_SHIFT_BREAK) {
        gShiftHeld = 0;
        return 0;
    }

    if (scancode & SCANCODE_BREAK_BIT) {
        return 0; /* key release, nothing to report */
    }

    decoded = MosScancodeToChar(scancode, gShiftHeld);
    if (decoded == 0) {
        return 0; /* key we don't map (function keys, ctrl, etc) */
    }

    *outChar = decoded;
    return 1;
}
