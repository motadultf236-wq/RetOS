/*
 * MotasimOS - IDE Text Editor
 * ---------------------------------------------------------------------
 * A simple multi-line text editor designed to live inside the IDE
 * window. Supports typing, backspace, enter (new line), and arrow
 * keys for cursor movement. Content can be saved to MOSFS as a plain
 * text file.
 *
 * Stated limits for this milestone (real design decisions, not
 * placeholders): max MOS_EDITOR_MAX_LINES lines, each max
 * MOS_EDITOR_LINE_LENGTH chars. No horizontal scrolling. No
 * clipboard. No undo. These are appropriate for a 320x200 screen
 * with a 5x7 font.
 */

#ifndef MOTASIMOS_EDITOR_H
#define MOTASIMOS_EDITOR_H

#include <stdint.h>

#define MOS_EDITOR_MAX_LINES   12
#define MOS_EDITOR_LINE_LENGTH 24

typedef struct {
    char    lines[MOS_EDITOR_MAX_LINES][MOS_EDITOR_LINE_LENGTH + 1];
    uint8_t lineCount;
    uint8_t cursorLine;
    uint8_t cursorCol;
    char    filename[20];
    uint8_t modified;
} MosEditor;

void    MosEditorInit(MosEditor *editor);
void    MosEditorHandleChar(MosEditor *editor, char character);
void    MosEditorHandleScancode(MosEditor *editor, uint8_t scancode);
uint8_t MosEditorSave(MosEditor *editor, const char *filename);
void    MosEditorDraw(const MosEditor *editor, int32_t x, int32_t y, uint8_t focused);

#endif /* MOTASIMOS_EDITOR_H */
