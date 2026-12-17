/*
 * MotasimOS - Kernel Main
 * ---------------------------------------------------------------------
 * Desktop OS shell: background + icons + taskbar, three openable
 * windows (terminal, editor, file explorer), click-to-open via icons,
 * close/focus via taskbar, drag via title bars, keyboard routed to
 * focused window.
 */

#include "graphics.h"
#include "mouse.h"
#include "keyboard.h"
#include "font.h"
#include "wm.h"
#include "desktop.h"
#include "terminal.h"
#include "editor.h"
#include "explorer.h"
#include "fs.h"
#include "exec.h"
#include "ne2000.h"
#include "bsod.h"

#define MOS_CURSOR_SIZE 8

static const uint8_t kCursorShape[MOS_CURSOR_SIZE][MOS_CURSOR_SIZE] = {
    {1, 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 0, 0, 0, 0},
    {1, 1, 1, 1, 1, 0, 0, 0},
    {1, 1, 0, 0, 0, 0, 0, 0},
    {1, 0, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 1, 0, 0, 0},
};

static void MosDrawCursor(int32_t x, int32_t y, uint8_t color)
{
    int32_t row;
    int32_t col;

    for (row = 0; row < MOS_CURSOR_SIZE; row++) {
        for (col = 0; col < MOS_CURSOR_SIZE; col++) {
            if (kCursorShape[row][col]) {
                MosGfxPutPixel(x + col, y + row, color);
            }
        }
    }
}

static void MosEditorLoadFile(MosEditor *editor, const char *filename)
{
    static uint8_t loadBuf[MOS_EDITOR_MAX_LINES * (MOS_EDITOR_LINE_LENGTH + 2)];
    uint32_t       loadSize;
    uint8_t        lineIdx = 0;
    uint32_t       i = 0;

    MosEditorInit(editor);

    if (!MosFsReadFile(filename, loadBuf, sizeof(loadBuf) - 1, &loadSize)) {
        return;
    }

    {
        uint8_t col = 0;

        loadBuf[loadSize] = '\0';
        while (i < loadSize && lineIdx < MOS_EDITOR_MAX_LINES) {
            if (loadBuf[i] == '\n' || loadBuf[i] == '\r') {
                editor->lines[lineIdx][col] = '\0';
                lineIdx++;
                col = 0;
            } else if (col < MOS_EDITOR_LINE_LENGTH) {
                editor->lines[lineIdx][col++] = (char)loadBuf[i];
            }
            i++;
        }
        if (col > 0 && lineIdx < MOS_EDITOR_MAX_LINES) {
            editor->lines[lineIdx][col] = '\0';
            lineIdx++;
        }
        editor->lineCount = (lineIdx > 0) ? lineIdx : 1;
    }

    i = 0;
    while (filename[i] != '\0' && i < 19) {
        editor->filename[i] = filename[i];
        i++;
    }
    editor->filename[i] = '\0';
    editor->modified = 0;
}

static void MosRedrawScene(const MosWm *wm, const MosDesktopState *desktop,
                            const MosTerminal *terminal, const MosEditor *editor,
                            const MosExplorer *explorer, const MosMouseState *mouse)
{
    const MosWindow *termWin = &wm->windows[MOS_WM_WINDOW_TERMINAL];
    const MosWindow *edWin   = &wm->windows[MOS_WM_WINDOW_EDITOR];
    const MosWindow *exWin   = &wm->windows[MOS_WM_WINDOW_EXPLORER];
    uint8_t          focus   = MosWmGetFocus(wm);

    MosDesktopDrawBackground();
    MosDesktopDrawIcons(desktop);

    MosWmDrawWindows(wm);

    if (MosWmIsOpen(wm, MOS_WM_WINDOW_TERMINAL)) {
        MosTerminalDraw(terminal,
                        termWin->x + 4,
                        termWin->y + MOS_WINDOW_TITLE_HEIGHT + 3);
    }

    if (MosWmIsOpen(wm, MOS_WM_WINDOW_EDITOR)) {
        MosEditorDraw(editor,
                      edWin->x + 4,
                      edWin->y + MOS_WINDOW_TITLE_HEIGHT + 3,
                      (uint8_t)(focus == MOS_WM_WINDOW_EDITOR));
        MosExecDrawOutput(edWin->x + 4,
                          edWin->y + edWin->height - 18);
    }

    if (MosWmIsOpen(wm, MOS_WM_WINDOW_EXPLORER)) {
        MosExplorerDraw(explorer,
                        exWin->x + 2,
                        exWin->y + MOS_WINDOW_TITLE_HEIGHT + 2,
                        exWin->width - 4,
                        exWin->height - MOS_WINDOW_TITLE_HEIGHT - 4);
    }

    MosDesktopDrawTaskbar(desktop, focus);
    MosDesktopDrawStartMenu(desktop);
    MosDrawCursor(mouse->x, mouse->y, mouse->leftButton ? 0x0C : 0x0F);
}

void kmain(void);

void kmain(void)
{
    MosWm               wm;
    MosDesktopState     desktop;
    MosTerminal         terminal;
    MosEditor           editor;
    MosExplorer         explorer;
    const MosMouseState *mouse;
    char                typedChar;
    uint8_t             prevLeftButton;

    MosWmInit(&wm);
    MosDesktopInit(&desktop);
    MosTerminalInit(&terminal);
    MosEditorInit(&editor);
    MosMouseInit(MOS_GFX_WIDTH, MOS_GFX_HEIGHT);
    MosFsMount();
    MosExplorerInit(&explorer);
    MosNe2000Init();

    /* Start with terminal open */
    MosWmOpen(&wm, MOS_WM_WINDOW_TERMINAL);
    desktop.open[MOS_ICON_TERMINAL] = 1;

    mouse          = MosMouseGetState();
    prevLeftButton = 0;

    MosRedrawScene(&wm, &desktop, &terminal, &editor, &explorer, mouse);

    for (;;) {
        uint8_t mouseChanged = MosMousePoll();
        uint8_t keyChanged   = 0;
        uint8_t scancode;
        char    ch;

        /* Route keyboard to focused window */
        if (MosKeyboardPoll(&ch)) {
            uint8_t focus = MosWmGetFocus(&wm);

            if (focus == MOS_WM_WINDOW_TERMINAL && MosWmIsOpen(&wm, focus)) {
                MosTerminalHandleChar(&terminal, ch);
            } else if (focus == MOS_WM_WINDOW_EDITOR && MosWmIsOpen(&wm, focus)) {
                MosEditorHandleChar(&editor, ch);
            }
            keyChanged = 1;
        } else {
            scancode = MosKeyboardLastScancode();
            if (scancode != 0 && MosWmGetFocus(&wm) == MOS_WM_WINDOW_EDITOR
                && MosWmIsOpen(&wm, MOS_WM_WINDOW_EDITOR)) {
                MosEditorHandleScancode(&editor, scancode);
                keyChanged = 1;
            }
        }

        if (mouseChanged) {
            mouse = MosMouseGetState();

            if (mouse->leftButton && !prevLeftButton) {
                uint8_t iconHit;
                uint8_t taskHit;

                if (desktop.startMenuOpen) {
                    /* Route to start menu logic */
                    uint8_t     closeMenu = 0;
                    uint8_t     catHit;
                    const char *runName;

                    catHit  = MosDesktopHitTestMenuCategory(&desktop, mouse->x, mouse->y);
                    runName = MosDesktopHitTestStartMenu(&desktop, mouse->x, mouse->y, &closeMenu);

                    if (catHit != MOS_MENU_NONE) {
                        desktop.startMenuCategory = catHit;
                    } else if (runName != 0) {
                        MosExecRun(runName);
                        desktop.startMenuOpen = 0;
                    } else if (closeMenu) {
                        desktop.startMenuOpen = 0;
                    }
                } else if (MosDesktopHitTestStartButton(mouse->x, mouse->y)) {
                    desktop.startMenuOpen     = 1;
                    desktop.startMenuCategory = MOS_MENU_NONE;
                } else {
                    /* Not start menu — check taskbar */
                    taskHit = MosDesktopHitTestTaskbar(mouse->x, mouse->y, &desktop);

                    if (taskHit < MOS_ICON_COUNT) {
                        if (MosWmIsOpen(&wm, taskHit)) {
                            MosWmClose(&wm, taskHit);
                            desktop.open[taskHit] = 0;
                        } else {
                            MosWmOpen(&wm, taskHit);
                            desktop.open[taskHit] = 1;
                        }
                    } else {
                        /* Title bar drag/focus */
                        MosWmHandleMouseDown(&wm, mouse->x, mouse->y);

                        /* Desktop icon click */
                        iconHit = MosDesktopHitTestIcon(mouse->x, mouse->y);
                        if (iconHit < MOS_ICON_COUNT) {
                            if (!MosWmIsOpen(&wm, iconHit)) {
                                MosWmOpen(&wm, iconHit);
                                desktop.open[iconHit] = 1;
                                if (iconHit == MOS_WM_WINDOW_EXPLORER) {
                                    MosExplorerRefresh(&explorer);
                                }
                            } else {
                                wm.focusIndex = iconHit;
                            }
                        } else {
                            /* File explorer content click */
                            int32_t localX;
                            int32_t localY;
                            uint8_t winHit = MosWmHitTestContent(&wm, mouse->x, mouse->y,
                                                                  &localX, &localY);

                            if (winHit == MOS_WM_WINDOW_EXPLORER) {
                                const char *fname  = 0;
                                uint8_t     action = MosExplorerHandleClick(
                                                        &explorer, localX, localY, &fname);

                                if (action == MOS_EXPLORER_ACTION_OPEN && fname != 0) {
                                    MosEditorLoadFile(&editor, fname);
                                    MosWmOpen(&wm, MOS_WM_WINDOW_EDITOR);
                                    desktop.open[MOS_WM_WINDOW_EDITOR] = 1;
                                } else if (action == MOS_EXPLORER_ACTION_RUN && fname != 0) {
                                    MosExecRun(fname);
                                }
                            }
                        }
                    }
                }
            }

            MosWmHandleMouseMove(&wm, mouse->x, mouse->y, mouse->leftButton);

            if (!mouse->leftButton && prevLeftButton) {
                MosWmHandleMouseUp(&wm);
            }

            prevLeftButton = mouse->leftButton;
        }

        /* Handle terminal's pending edit request */
        if (terminal.hasPendingEdit) {
            terminal.hasPendingEdit = 0;
            MosEditorLoadFile(&editor, terminal.pendingEditFile);
            MosWmOpen(&wm, MOS_WM_WINDOW_EDITOR);
            desktop.open[MOS_WM_WINDOW_EDITOR] = 1;
            keyChanged = 1;
        }

        /* Refresh explorer after terminal file ops */
        if (keyChanged && MosWmIsOpen(&wm, MOS_WM_WINDOW_EXPLORER)) {
            MosExplorerRefresh(&explorer);
        }

        if (mouseChanged || keyChanged) {
            MosRedrawScene(&wm, &desktop, &terminal, &editor, &explorer, mouse);
        }
    }
    /* Never reached - loop is infinite. If somehow we get here,
     * entry.asm's .hang catches it. */
}
