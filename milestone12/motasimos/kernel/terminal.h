/*
 * MotasimOS - Terminal
 * ---------------------------------------------------------------------
 * A small scrollback + input-line terminal meant to live inside a
 * MosWindow's content area. Handles typed characters, Enter/Backspace,
 * and a few built-in commands.
 */

#ifndef MOTASIMOS_TERMINAL_H
#define MOTASIMOS_TERMINAL_H

#include <stdint.h>

#define MOS_TERMINAL_MAX_LINES   8
#define MOS_TERMINAL_LINE_LENGTH 36

typedef struct {
    char    lines[MOS_TERMINAL_MAX_LINES][MOS_TERMINAL_LINE_LENGTH + 1];
    uint8_t lineCount;
    char    inputBuffer[MOS_TERMINAL_LINE_LENGTH + 1];
    uint8_t inputLength;
    char    pendingEditFile[MOS_TERMINAL_LINE_LENGTH + 1];
    uint8_t hasPendingEdit;
} MosTerminal;

void MosTerminalInit(MosTerminal *terminal);
void MosTerminalHandleChar(MosTerminal *terminal, char character);
void MosTerminalDraw(const MosTerminal *terminal, int32_t x, int32_t y);

#endif /* MOTASIMOS_TERMINAL_H */
