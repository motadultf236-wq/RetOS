/*
 * MotasimOS - PS/2 Keyboard Driver
 * ---------------------------------------------------------------------
 * Polling-based driver (consistent with the mouse driver - no IDT/PIC
 * interrupt handling yet). Decodes standard PS/2 Scancode Set 1 make
 * codes into ASCII for the subset of keys a simple terminal needs:
 * letters, digits, space, enter, backspace, and shift.
 */

#ifndef MOTASIMOS_KEYBOARD_H
#define MOTASIMOS_KEYBOARD_H

#include <stdint.h>

/* Polls the keyboard controller. Returns 1 and writes an ASCII character
 * into *outChar if a key press decoded to a usable character ('\n' for
 * Enter, '\b' for Backspace). Returns 0 if there was nothing new to
 * report (no data waiting, a modifier key, or a key release). */
uint8_t MosKeyboardPoll(char *outChar);

/* Returns the last raw make-code scancode read (0 if nothing was read
 * this poll). Valid only immediately after MosKeyboardPoll returns 0 -
 * used by the editor to detect arrow keys and other non-ASCII keys. */
uint8_t MosKeyboardLastScancode(void);

#endif /* MOTASIMOS_KEYBOARD_H */
