/*
 * MotasimOS - VGA Text Console
 * ---------------------------------------------------------------------
 * Minimal original driver for the standard 80x25 VGA text-mode buffer at
 * physical address 0xB8000. Supports newline handling, scrolling, and
 * foreground/background color selection.
 */

#ifndef MOTASIMOS_CONSOLE_H
#define MOTASIMOS_CONSOLE_H

#include <stdint.h>

void MosConsoleInit(void);
void MosConsoleClear(void);
void MosConsoleWriteChar(char character);
void MosConsoleWriteString(const char *text);
void MosConsoleSetColor(uint8_t foreground, uint8_t background);

#endif /* MOTASIMOS_CONSOLE_H */
