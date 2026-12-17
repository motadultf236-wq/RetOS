/*
 * MotasimOS - PS/2 Mouse Driver
 * ---------------------------------------------------------------------
 * Polling-based driver (no IDT/PIC interrupt handling yet - that is a
 * separate milestone). Talks to the 8042 PS/2 controller directly via
 * ports 0x60/0x64 to enable the auxiliary (mouse) device and decode its
 * standard 3-byte movement/button packets.
 */

#ifndef MOTASIMOS_MOUSE_H
#define MOTASIMOS_MOUSE_H

#include <stdint.h>

typedef struct {
    int32_t x;
    int32_t y;
    uint8_t leftButton;
    uint8_t rightButton;
    uint8_t middleButton;
} MosMouseState;

void                   MosMouseInit(int32_t screenWidth, int32_t screenHeight);
uint8_t                MosMousePoll(void); /* returns 1 if a full packet was applied */
const MosMouseState   *MosMouseGetState(void);

#endif /* MOTASIMOS_MOUSE_H */
