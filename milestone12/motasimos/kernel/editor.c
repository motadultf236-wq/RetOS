/*
 * MotasimOS - IDE Text Editor
 * ---------------------------------------------------------------------
 * Fully original implementation. No libc used.
 */

#include "editor.h"
#include "font.h"
#include "graphics.h"
#include "fs.h"

/* PS/2 Scancode Set 1 make codes for arrow keys (extended 0xE0 prefix
 * is not tracked here since polling reads one byte at a time - instead
 * we use the non-extended arrow key cluster codes that v86 emits for
 * the keypad with numlock off, which are single-byte and reliable). */
#define SCANCODE_UP    0x48
#define SCANCODE_DOWN  0x50
#define SCANCODE_LEFT  0x4B
#define SCANCODE_RIGHT 0x4D

#define MOS_EDITOR_CHAR_H  9   /* 7px glyph + 2px line spacing */
#define MOS_EDITOR_CHAR_W  6   /* 5px glyph + 1px letter spacing */
#define MOS_EDITOR_COLOR_TEXT     0x0A  /* green - classic terminal look */
#define MOS_EDITOR_COLOR_CURSOR   0x0F  /* white cursor bar */
#define MOS_EDITOR_COLOR_INACTIVE 0x08  /* dim when not focused */
#define MOS_EDITOR_COLOR_STATUS   0x0E  /* yellow status line */

void MosEditorInit(MosEditor *editor)
{
    uint8_t i;

    editor->lineCount  = 1;
    editor->cursorLine = 0;
    editor->cursorCol  = 0;
    editor->modified   = 0;
    editor->filename[0] = '\0';

    for (i = 0; i < MOS_EDITOR_MAX_LINES; i++) {
        editor->lines[i][0] = '\0';
    }
}

void MosEditorHandleChar(MosEditor *editor, char character)
{
    uint8_t col;
    uint8_t len;

    if (character == '\n') {
        if (editor->lineCount >= MOS_EDITOR_MAX_LINES) {
            return; /* at line limit - stated design limit */
        }
        /* Shift all lines below cursor down by one */
        {
            uint8_t i;
            for (i = editor->lineCount; i > editor->cursorLine + 1; i--) {
                uint8_t j = 0;
                while (editor->lines[i - 1][j] != '\0') {
                    editor->lines[i][j] = editor->lines[i - 1][j];
                    j++;
                }
                editor->lines[i][j] = '\0';
            }
        }
        editor->lineCount++;
        editor->cursorLine++;
        editor->lines[editor->cursorLine][0] = '\0';
        editor->cursorCol  = 0;
        editor->modified   = 1;
        return;
    }

    if (character == '\b') {
        if (editor->cursorCol > 0) {
            /* Delete char before cursor by shifting right part of line left */
            col = editor->cursorCol - 1;
            len = 0;
            while (editor->lines[editor->cursorLine][len] != '\0') { len++; }
            {
                uint8_t i;
                for (i = col; i < len; i++) {
                    editor->lines[editor->cursorLine][i] = editor->lines[editor->cursorLine][i + 1];
                }
            }
            editor->cursorCol--;
            editor->modified = 1;
        } else if (editor->cursorLine > 0) {
            /* Backspace at start of line - merge with previous line */
            uint8_t prevLen = 0;
            uint8_t curLen  = 0;
            uint8_t i;

            while (editor->lines[editor->cursorLine - 1][prevLen] != '\0') { prevLen++; }
            while (editor->lines[editor->cursorLine][curLen] != '\0') { curLen++; }

            if (prevLen + curLen <= MOS_EDITOR_LINE_LENGTH) {
                for (i = 0; i <= curLen; i++) {
                    editor->lines[editor->cursorLine - 1][prevLen + i] =
                        editor->lines[editor->cursorLine][i];
                }
                /* Shift remaining lines up */
                for (i = editor->cursorLine; i < editor->lineCount - 1; i++) {
                    uint8_t j = 0;
                    while (editor->lines[i + 1][j] != '\0') {
                        editor->lines[i][j] = editor->lines[i + 1][j];
                        j++;
                    }
                    editor->lines[i][j] = '\0';
                }
                editor->lineCount--;
                editor->cursorLine--;
                editor->cursorCol  = prevLen;
                editor->modified   = 1;
            }
        }
        return;
    }

    /* Regular printable character */
    len = 0;
    while (editor->lines[editor->cursorLine][len] != '\0') { len++; }
    if (len >= MOS_EDITOR_LINE_LENGTH) {
        return; /* line full - stated design limit */
    }
    /* Shift chars right to insert */
    {
        uint8_t i;
        for (i = len; i > editor->cursorCol; i--) {
            editor->lines[editor->cursorLine][i] = editor->lines[editor->cursorLine][i - 1];
        }
    }
    editor->lines[editor->cursorLine][editor->cursorCol] = character;
    len++;
    editor->lines[editor->cursorLine][len] = '\0';
    editor->cursorCol++;
    editor->modified = 1;
}

void MosEditorHandleScancode(MosEditor *editor, uint8_t scancode)
{
    uint8_t lineLen;

    switch (scancode) {
        case SCANCODE_UP:
            if (editor->cursorLine > 0) {
                editor->cursorLine--;
                lineLen = 0;
                while (editor->lines[editor->cursorLine][lineLen] != '\0') { lineLen++; }
                if (editor->cursorCol > lineLen) { editor->cursorCol = lineLen; }
            }
            break;

        case SCANCODE_DOWN:
            if (editor->cursorLine < editor->lineCount - 1) {
                editor->cursorLine++;
                lineLen = 0;
                while (editor->lines[editor->cursorLine][lineLen] != '\0') { lineLen++; }
                if (editor->cursorCol > lineLen) { editor->cursorCol = lineLen; }
            }
            break;

        case SCANCODE_LEFT:
            if (editor->cursorCol > 0) {
                editor->cursorCol--;
            } else if (editor->cursorLine > 0) {
                editor->cursorLine--;
                lineLen = 0;
                while (editor->lines[editor->cursorLine][lineLen] != '\0') { lineLen++; }
                editor->cursorCol = lineLen;
            }
            break;

        case SCANCODE_RIGHT: {
            lineLen = 0;
            while (editor->lines[editor->cursorLine][lineLen] != '\0') { lineLen++; }
            if (editor->cursorCol < lineLen) {
                editor->cursorCol++;
            } else if (editor->cursorLine < editor->lineCount - 1) {
                editor->cursorLine++;
                editor->cursorCol = 0;
            }
            break;
        }

        default:
            break;
    }
}

uint8_t MosEditorSave(MosEditor *editor, const char *filename)
{
    /* Flatten all lines into a single buffer separated by newlines */
    static uint8_t saveBuffer[MOS_EDITOR_MAX_LINES * (MOS_EDITOR_LINE_LENGTH + 1) + 1];
    uint32_t totalBytes = 0;
    uint8_t  lineIndex;
    uint8_t  i;

    for (lineIndex = 0; lineIndex < editor->lineCount; lineIndex++) {
        i = 0;
        while (editor->lines[lineIndex][i] != '\0') {
            saveBuffer[totalBytes++] = (uint8_t)editor->lines[lineIndex][i];
            i++;
        }
        saveBuffer[totalBytes++] = (uint8_t)'\n';
    }

    if (!MosFsCreateFile(filename, saveBuffer, totalBytes)) {
        return 0;
    }

    /* Store filename and clear modified flag */
    i = 0;
    while (filename[i] != '\0' && i < 19) {
        editor->filename[i] = filename[i];
        i++;
    }
    editor->filename[i] = '\0';
    editor->modified = 0;
    return 1;
}

void MosEditorDraw(const MosEditor *editor, int32_t x, int32_t y, uint8_t focused)
{
    uint8_t  lineIndex;
    uint8_t  textColor = focused ? MOS_EDITOR_COLOR_TEXT : MOS_EDITOR_COLOR_INACTIVE;
    int32_t  drawY     = y;

    for (lineIndex = 0; lineIndex < editor->lineCount; lineIndex++) {
        MosFontDrawString(x, drawY, editor->lines[lineIndex], textColor);

        /* Draw cursor bar on the active line if focused */
        if (focused && lineIndex == editor->cursorLine) {
            int32_t cursorX = x + (int32_t)editor->cursorCol * MOS_EDITOR_CHAR_W;
            MosGfxFillRect(cursorX, drawY, 1, MOS_EDITOR_CHAR_H - 1, MOS_EDITOR_COLOR_CURSOR);
        }

        drawY += MOS_EDITOR_CHAR_H;
    }

    /* Status line at bottom of editor area */
    {
        static const char kModified[]   = "*";
        static const char kUnmodified[] = " ";
        static const char kNoFile[]     = "unsaved";
        const char *modMark = editor->modified ? kModified : kUnmodified;
        const char *fname   = (editor->filename[0] != '\0') ? editor->filename : kNoFile;

        MosFontDrawString(x, y + (MOS_EDITOR_MAX_LINES * MOS_EDITOR_CHAR_H) + 2,
                          modMark, MOS_EDITOR_COLOR_STATUS);
        MosFontDrawString(x + MOS_EDITOR_CHAR_W + 2,
                          y + (MOS_EDITOR_MAX_LINES * MOS_EDITOR_CHAR_H) + 2,
                          fname, MOS_EDITOR_COLOR_STATUS);
    }
}
