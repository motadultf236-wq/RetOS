/*
 * MotasimOS - PS/2 Mouse Driver
 * ---------------------------------------------------------------------
 * Fully original implementation of the standard PS/2 8042 controller
 * and mouse initialization sequence, and standard 3-byte packet
 * decoding. Polling-based: MosMousePoll() must be called regularly
 * from the kernel's main loop.
 */

#include "mouse.h"
#include "io.h"

#define PS2_DATA_PORT     0x60
#define PS2_STATUS_PORT   0x64
#define PS2_COMMAND_PORT  0x64

#define PS2_STATUS_OUTPUT_FULL 0x01
#define PS2_STATUS_INPUT_FULL  0x02
#define PS2_STATUS_AUX_DATA    0x20

#define PS2_CMD_ENABLE_AUX     0xA8
#define PS2_CMD_READ_CONFIG    0x20
#define PS2_CMD_WRITE_CONFIG   0x60
#define PS2_CMD_WRITE_TO_AUX   0xD4

#define MOUSE_CMD_SET_DEFAULTS  0xF6
#define MOUSE_CMD_ENABLE_REPORT 0xF4

static MosMouseState gMouseState;
static int32_t       gScreenWidth;
static int32_t       gScreenHeight;

static uint8_t gPacketBytes[3];
static uint8_t gPacketIndex;

static void MosMouseWaitInputReady(void)
{
    uint32_t timeout = 100000;

    while (timeout != 0) {
        if ((MosInByte(PS2_STATUS_PORT) & PS2_STATUS_INPUT_FULL) == 0) {
            return;
        }
        timeout--;
    }
}

static void MosMouseWaitOutputReady(void)
{
    uint32_t timeout = 100000;

    while (timeout != 0) {
        if (MosInByte(PS2_STATUS_PORT) & PS2_STATUS_OUTPUT_FULL) {
            return;
        }
        timeout--;
    }
}

static void MosMouseSendCommandByte(uint8_t command)
{
    MosMouseWaitInputReady();
    MosOutByte(PS2_COMMAND_PORT, command);
}

static void MosMouseWriteData(uint8_t data)
{
    MosMouseWaitInputReady();
    MosOutByte(PS2_DATA_PORT, data);
}

static uint8_t MosMouseReadData(void)
{
    MosMouseWaitOutputReady();
    return MosInByte(PS2_DATA_PORT);
}

static void MosMouseSendAuxCommand(uint8_t command)
{
    MosMouseSendCommandByte(PS2_CMD_WRITE_TO_AUX);
    MosMouseWriteData(command);
    (void)MosMouseReadData(); /* discard ACK byte (0xFA) */
}

void MosMouseInit(int32_t screenWidth, int32_t screenHeight)
{
    uint8_t configByte;

    gScreenWidth = screenWidth;
    gScreenHeight = screenHeight;

    gMouseState.x = screenWidth / 2;
    gMouseState.y = screenHeight / 2;
    gMouseState.leftButton = 0;
    gMouseState.rightButton = 0;
    gMouseState.middleButton = 0;

    gPacketIndex = 0;

    /* Enable the auxiliary (mouse) port on the 8042 controller. */
    MosMouseSendCommandByte(PS2_CMD_ENABLE_AUX);

    /* Read, patch, and rewrite the controller configuration byte:
     * set bit 1 (enable IRQ12 line, harmless while polling) and clear
     * bit 5 (un-mask the auxiliary device clock). */
    MosMouseSendCommandByte(PS2_CMD_READ_CONFIG);
    configByte = MosMouseReadData();
    configByte |= 0x02;
    configByte &= (uint8_t)~0x20;
    MosMouseSendCommandByte(PS2_CMD_WRITE_CONFIG);
    MosMouseWriteData(configByte);

    MosMouseSendAuxCommand(MOUSE_CMD_SET_DEFAULTS);
    MosMouseSendAuxCommand(MOUSE_CMD_ENABLE_REPORT);
}

static void MosMouseApplyPacket(void)
{
    uint8_t status = gPacketBytes[0];
    int32_t deltaX = (int32_t)gPacketBytes[1];
    int32_t deltaY = (int32_t)gPacketBytes[2];

    if (status & 0x10) {
        deltaX -= 256; /* sign-extend X */
    }
    if (status & 0x20) {
        deltaY -= 256; /* sign-extend Y */
    }

    gMouseState.x += deltaX;
    gMouseState.y -= deltaY; /* PS/2 reports +Y as up; screen +Y is down */

    if (gMouseState.x < 0) {
        gMouseState.x = 0;
    }
    if (gMouseState.y < 0) {
        gMouseState.y = 0;
    }
    if (gMouseState.x >= gScreenWidth) {
        gMouseState.x = gScreenWidth - 1;
    }
    if (gMouseState.y >= gScreenHeight) {
        gMouseState.y = gScreenHeight - 1;
    }

    gMouseState.leftButton   = (uint8_t)(status & 0x01);
    gMouseState.rightButton  = (uint8_t)((status & 0x02) >> 1);
    gMouseState.middleButton = (uint8_t)((status & 0x04) >> 2);
}

uint8_t MosMousePoll(void)
{
    uint8_t statusReg = MosInByte(PS2_STATUS_PORT);

    if ((statusReg & PS2_STATUS_OUTPUT_FULL) == 0) {
        return 0; /* nothing waiting */
    }

    if ((statusReg & PS2_STATUS_AUX_DATA) == 0) {
        return 0; /* not a mouse byte - leave it for the keyboard poller to claim */
    }

    gPacketBytes[gPacketIndex] = MosInByte(PS2_DATA_PORT);

    if (gPacketIndex == 0 && (gPacketBytes[0] & 0x08) == 0) {
        /* Byte 0 of every standard PS/2 mouse packet must have bit 3
         * set - it is a fixed sync marker. If it is not set here, the
         * byte stream has drifted out of packet-alignment (e.g. a
         * byte was dropped or read out of order). Discard this byte
         * and keep waiting rather than treating it as byte 0, so a
         * single glitch cannot permanently corrupt every packet that
         * follows it. */
        return 0;
    }

    gPacketIndex++;

    if (gPacketIndex >= 3) {
        gPacketIndex = 0;
        MosMouseApplyPacket();
        return 1;
    }

    return 0;
}

const MosMouseState *MosMouseGetState(void)
{
    return &gMouseState;
}
