/*
 * MotasimOS - File Explorer
 * ---------------------------------------------------------------------
 * Lists files currently in MOSFS. Click a file to open it in the
 * editor (text files) or run it (.mexe files). Refreshes its listing
 * from the filesystem each time it is opened or when MosExplorerRefresh
 * is called (e.g. after a save or delete from the terminal).
 */

#ifndef MOTASIMOS_EXPLORER_H
#define MOTASIMOS_EXPLORER_H

#include <stdint.h>

#define MOS_EXPLORER_MAX_FILES 16

/* Action returned by MosExplorerHandleClick */
#define MOS_EXPLORER_ACTION_NONE   0
#define MOS_EXPLORER_ACTION_OPEN   1  /* open in editor */
#define MOS_EXPLORER_ACTION_RUN    2  /* run as .mexe   */

typedef struct {
    char    names[MOS_EXPLORER_MAX_FILES][20];
    uint8_t types[MOS_EXPLORER_MAX_FILES]; /* 0=text, 1=mexe, 2=mpkg */
    uint8_t count;
    uint8_t selected;
    int32_t scrollOffset; /* future use - always 0 for now */
} MosExplorer;

void    MosExplorerInit(MosExplorer *explorer);
void    MosExplorerRefresh(MosExplorer *explorer);
void    MosExplorerDraw(const MosExplorer *explorer, int32_t x, int32_t y,
                         int32_t width, int32_t height);

/* Hit-tests a click at (cx,cy) relative to the top-left of the content
 * area (not the window itself). Returns the action to take and sets
 * *outName to the filename if an action is returned. */
uint8_t MosExplorerHandleClick(MosExplorer *explorer, int32_t cx, int32_t cy,
                                const char **outName);

#endif /* MOTASIMOS_EXPLORER_H */
