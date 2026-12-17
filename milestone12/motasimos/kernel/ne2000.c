/*
 * MotasimOS - NE2000 NIC Driver (full TX/RX)
 * ---------------------------------------------------------------------
 * Fully original implementation of the documented NE2000/8390 register
 * protocol. All register offsets and bit values are from the public
 * DP8390 datasheet and NE2000 clone documentation.
 */

#include "ne2000.h"
#include "pci.h"
#include "io.h"
#include "bsod.h"

/* Register offsets (page 0 unless noted) */
#define CR      0x00  /* Command Register (all pages) */
#define PSTART  0x01  /* Page Start (init only)        */
#define PSTOP   0x02  /* Page Stop  (init only)        */
#define BNRY    0x03  /* Boundary Pointer              */
#define TPSR    0x04  /* TX Page Start                 */
#define TBCR0   0x05  /* TX Byte Count lo              */
#define TBCR1   0x06  /* TX Byte Count hi              */
#define ISR     0x07  /* Interrupt Status Register     */
#define RSAR0   0x08  /* Remote Start Address lo       */
#define RSAR1   0x09  /* Remote Start Address hi       */
#define RBCR0   0x0A  /* Remote Byte Count lo          */
#define RBCR1   0x0B  /* Remote Byte Count hi          */
#define RCR     0x0C  /* Receive Config Register       */
#define TCR     0x0D  /* Transmit Config Register      */
#define DCR     0x0E  /* Data Config Register          */
#define IMR     0x0F  /* Interrupt Mask Register       */
#define DATA    0x10  /* Remote DMA data port          */
#define RESET   0x1F  /* Reset port                    */

/* Page 1 registers (select with CR bits 7:6 = 01) */
#define PAR0    0x01  /* Physical Address Register 0   */
#define CURR    0x07  /* Current Page pointer          */
#define MAR0    0x08  /* Multicast Address Register 0  */

/* CR bits */
#define CR_STOP   0x01
#define CR_START  0x02
#define CR_TRANS  0x04
#define CR_RREAD  0x08
#define CR_RWRITE 0x10
#define CR_NODMA  0x20
#define CR_PG0    0x00
#define CR_PG1    0x40
#define CR_PG2    0x80

/* ISR bits */
#define ISR_PRX   0x01  /* Packet received    */
#define ISR_PTX   0x02  /* Packet transmitted */
#define ISR_RXE   0x04  /* RX error           */
#define ISR_TXE   0x08  /* TX error           */
#define ISR_RST   0x80  /* Reset done         */

/* Buffer page layout */
#define TX_START_PAGE  0x40
#define RX_START_PAGE  0x46
#define RX_STOP_PAGE   0x80

#define NE2000_VENDOR  0x10EC
#define NE2000_DEVICE  0x8029

static uint16_t gIoBase;
static uint8_t  gDetected;
static uint8_t  gMac[6];

/* ------------------------------------------------------------------ */
/* Internal helpers                                                     */
/* ------------------------------------------------------------------ */

static void wr(uint8_t reg, uint8_t val)
{
    MosOutByte((uint16_t)(gIoBase + reg), val);
}

static uint8_t rd(uint8_t reg)
{
    return MosInByte((uint16_t)(gIoBase + reg));
}

static uint8_t WaitReset(void)
{
    uint32_t t = 1000000;
    while (t--) { if (rd(ISR) & ISR_RST) { return 1; } }
    return 0;
}

/* Remote-DMA read: copy 'len' bytes from NIC RAM at 'src' into 'dst'.
 * len is rounded up to the next even number (NE2000 DMA is 16-bit). */
static void RemoteDmaRead(uint16_t src, void *dst, uint16_t len)
{
    uint16_t *p = (uint16_t *)dst;
    uint16_t  words;
    uint16_t  i;

    if (len & 1) { len++; }
    words = len >> 1;

    wr(RSAR0, (uint8_t)(src & 0xFF));
    wr(RSAR1, (uint8_t)(src >> 8));
    wr(RBCR0, (uint8_t)(len & 0xFF));
    wr(RBCR1, (uint8_t)(len >> 8));
    wr(CR, CR_START | CR_RREAD | CR_PG0);

    for (i = 0; i < words; i++) {
        p[i] = MosInWord((uint16_t)(gIoBase + DATA));
    }
}

/* Remote-DMA write: copy 'len' bytes from 'src' into NIC RAM at 'dst'. */
static void RemoteDmaWrite(uint16_t dst, const void *src, uint16_t len)
{
    const uint16_t *p = (const uint16_t *)src;
    uint8_t         padded[2];
    uint16_t        words;
    uint16_t        i;
    uint16_t        writeLen = len;

    if (writeLen & 1) { writeLen++; }
    words = writeLen >> 1;

    wr(RSAR0, (uint8_t)(dst & 0xFF));
    wr(RSAR1, (uint8_t)(dst >> 8));
    wr(RBCR0, (uint8_t)(writeLen & 0xFF));
    wr(RBCR1, (uint8_t)(writeLen >> 8));
    wr(CR, CR_START | CR_RWRITE | CR_PG0);

    for (i = 0; i < words - (len & 1 ? 1 : 0); i++) {
        MosOutWord((uint16_t)(gIoBase + DATA), p[i]);
    }

    /* Handle odd trailing byte: pad to 16 bits */
    if (len & 1) {
        padded[0] = ((const uint8_t *)src)[len - 1];
        padded[1] = 0;
        MosOutWord((uint16_t)(gIoBase + DATA), *(uint16_t *)padded);
    }
}

/* ------------------------------------------------------------------ */
/* Public API                                                           */
/* ------------------------------------------------------------------ */

void MosNe2000Init(void)
{
    MosPciAddress addr;
    uint32_t      bar0;
    uint32_t      cmd;
    uint8_t       reset;
    uint8_t       prom[32];
    uint8_t       i;

    gDetected = 0;

    if (!MosPciFindDevice(NE2000_VENDOR, NE2000_DEVICE, &addr)) { return; }

    /* Enable I/O + bus master */
    cmd  = MosPciConfigReadDword(addr.bus, addr.device, addr.function, 0x04);
    cmd |= 0x05;
    MosPciConfigWriteDword(addr.bus, addr.device, addr.function, 0x04, cmd);

    bar0 = MosPciConfigReadDword(addr.bus, addr.device, addr.function, 0x10);
    if (!(bar0 & 1)) { return; }
    gIoBase = (uint16_t)(bar0 & 0xFFFC);

    /* Reset */
    reset = rd(RESET);
    wr(RESET, reset);
    if (!WaitReset()) { return; }
    wr(ISR, 0xFF);

    /* Initialize: stop, configure, set page pointers */
    wr(CR,    CR_STOP | CR_NODMA | CR_PG0);
    wr(DCR,   0x49);   /* word-mode, normal threshold */
    wr(RBCR0, 0x00);
    wr(RBCR1, 0x00);
    wr(RCR,   0x20);   /* monitor mode during init */
    wr(TCR,   0x02);   /* internal loopback during init */
    wr(TPSR,  TX_START_PAGE);
    wr(PSTART, RX_START_PAGE);
    wr(PSTOP,  RX_STOP_PAGE);
    /* BNRY must be PSTOP-1 at start so the empty-ring check
     * (BNRY+1 == CURR) works correctly when CURR=PSTART.
     * This is the canonical NE2000 init sequence per the 8390 datasheet. */
    wr(BNRY,   RX_STOP_PAGE - 1);
    wr(IMR,   0x00);   /* no interrupts - polling model */

    /* Read address PROM (first 32 bytes of NIC RAM) */
    RemoteDmaRead(0x0000, prom, 32);
    for (i = 0; i < 6; i++) { gMac[i] = prom[i * 2]; }

    /* Switch to page 1, write physical address and CURR pointer */
    wr(CR,   CR_STOP | CR_NODMA | CR_PG1);
    for (i = 0; i < 6; i++) { wr((uint8_t)(PAR0 + i), gMac[i]); }
    /* Multicast: accept all (needed for broadcast ARP replies) */
    for (i = 0; i < 8; i++) { wr((uint8_t)(MAR0 + i), 0xFF); }
    /* CURR starts at PSTART so first packet lands at the right place */
    wr(CURR, RX_START_PAGE);

    /* Back to page 0, start the card, take NIC out of loopback */
    wr(CR,  CR_START | CR_NODMA | CR_PG0);
    wr(TCR, 0x00);     /* normal TX mode */
    /* RCR: accept broadcast (0x04) + multicast (0x08) + no errors (0x00)
     * The NE2000 always delivers unicast frames matching PAR0-5 regardless
     * of RCR, so 0x0C is sufficient to also get broadcasts and multicasts. */
    wr(RCR, 0x0C);
    wr(ISR, 0xFF);     /* clear any latched status */

    gDetected = 1;
}

uint8_t MosNe2000IsDetected(void) { return gDetected; }

void MosNe2000GetMac(uint8_t outMac[6])
{
    uint8_t i;
    for (i = 0; i < 6; i++) { outMac[i] = gMac[i]; }
}

uint8_t MosNe2000Send(const uint8_t *frame, uint16_t length)
{
    uint32_t timeout;

    if (!gDetected || length > MOS_NE2000_MAX_FRAME) { return 0; }

    /* Write frame into TX buffer via remote DMA */
    RemoteDmaWrite((uint16_t)(TX_START_PAGE * 256), frame, length);

    /* Issue transmit command */
    wr(CR,    CR_START | CR_NODMA | CR_PG0);
    wr(TPSR,  TX_START_PAGE);
    wr(TBCR0, (uint8_t)(length & 0xFF));
    wr(TBCR1, (uint8_t)(length >> 8));
    wr(CR,    CR_START | CR_TRANS | CR_PG0);

    /* Poll until TX completes or errors */
    timeout = 1000000;
    while (timeout--) {
        uint8_t isr = rd(ISR);

        if (isr & (ISR_PTX | ISR_TXE)) {
            wr(ISR, (uint8_t)(ISR_PTX | ISR_TXE));
            return (uint8_t)(isr & ISR_PTX ? 1 : 0);
        }
    }
    return 0;
}

uint8_t MosNe2000Receive(uint8_t *buf, uint16_t bufLen, uint16_t *outLength)
{
    uint8_t  bnry;
    uint8_t  curr;
    uint8_t  nextPage;
    uint16_t pktLen;
    uint8_t  header[4];

    if (!gDetected) { return 0; }

    /* Clear RX interrupt status */
    wr(ISR, ISR_PRX | ISR_RXE);

    /* Read CURR from page 1 */
    wr(CR, CR_START | CR_NODMA | CR_PG1);
    curr = rd(CURR);
    wr(CR, CR_START | CR_NODMA | CR_PG0);

    bnry = rd(BNRY);

    /* Ring is empty when the next page after BNRY == CURR */
    nextPage = (uint8_t)(bnry + 1);
    if (nextPage >= RX_STOP_PAGE) { nextPage = RX_START_PAGE; }
    if (nextPage == curr) { return 0; }

    /* Read the 4-byte packet header the NE2000 prepends */
    RemoteDmaRead((uint16_t)(nextPage * 256), header, 4);

    /* header[0] = receive status, header[1] = next page ptr,
     * header[2] = length lo, header[3] = length hi */
    pktLen = (uint16_t)(header[2] | ((uint16_t)header[3] << 8));

    /* Sanity: length includes the 4-byte header itself */
    if (pktLen < 4 || pktLen > 1518 + 4) {
        /* Bad packet - skip and advance BNRY */
        bnry = (uint8_t)(header[1] - 1);
        if (bnry < RX_START_PAGE) { bnry = (uint8_t)(RX_STOP_PAGE - 1); }
        wr(BNRY, bnry);
        return 0;
    }

    pktLen -= 4; /* strip header */

    if (pktLen > bufLen) { pktLen = bufLen; }

    /* Read packet data (starts at nextPage*256 + 4, wraps in ring) */
    {
        uint16_t dataOffset = (uint16_t)(nextPage * 256 + 4);
        uint16_t endOffset  = (uint16_t)(RX_STOP_PAGE * 256);

        if ((uint32_t)dataOffset + pktLen <= endOffset) {
            /* No ring wrap needed */
            RemoteDmaRead(dataOffset, buf, pktLen);
        } else {
            /* Packet wraps around the ring boundary */
            uint16_t firstPart = (uint16_t)(endOffset - dataOffset);
            uint16_t secondPart = (uint16_t)(pktLen - firstPart);

            RemoteDmaRead(dataOffset, buf, firstPart);
            RemoteDmaRead((uint16_t)(RX_START_PAGE * 256), buf + firstPart, secondPart);
        }
    }

    *outLength = pktLen;

    /* Advance BNRY to the page before next-packet page */
    bnry = (uint8_t)(header[1] - 1);
    if (bnry < RX_START_PAGE) { bnry = (uint8_t)(RX_STOP_PAGE - 1); }
    wr(BNRY, bnry);

    return 1;
}
