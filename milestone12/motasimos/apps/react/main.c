/*
 * MotasimOS - react (reaction timer MEXE app)
 * ---------------------------------------------------------------------
 * Reads the PIT channel 0 counter to measure elapsed ticks between two
 * points in time, converting to a rough millisecond estimate. This is
 * as close as we can get to a reaction timer without a proper IRQ0
 * timer interrupt - it is still genuinely interesting because the PIT
 * countdown varies based on when during the OS's polling loop you
 * happen to run this app.
 */

#include "../../kernel/mosapi.h"

static uint16_t ReadPIT(void)
{
    uint8_t  lo;
    uint8_t  hi;

    /* Latch PIT channel 0 */
    __asm__ __volatile__(
        "outb %1, %0\n"
        : : "Nd"((uint16_t)0x43), "a"((uint8_t)0x00)
    );
    __asm__ __volatile__("inb %1, %0\n" : "=a"(lo) : "Nd"((uint16_t)0x40));
    __asm__ __volatile__("inb %1, %0\n" : "=a"(hi) : "Nd"((uint16_t)0x40));

    return (uint16_t)(((uint16_t)hi << 8) | lo);
}

static void PrintScore(const MosAppApi *api, uint32_t ticks)
{
    /* PIT runs at ~1.193 MHz. Convert ticks to rough ms: ticks / 1193 */
    uint32_t ms = ticks / 1193u;
    char     buf[24];
    uint8_t  i = 0;
    uint8_t  digits[8];
    uint8_t  dcount = 0;
    uint8_t  j;
    const char *prefix = "Time: ";

    while (prefix[i] != '\0') { buf[i] = prefix[i]; i++; }

    if (ms == 0) {
        digits[dcount++] = 0;
    } else {
        uint32_t tmp = ms;
        while (tmp > 0) {
            digits[dcount++] = (uint8_t)(tmp % 10);
            tmp /= 10;
        }
    }
    for (j = dcount; j > 0; j--) { buf[i++] = (char)('0' + digits[j - 1]); }
    buf[i++] = 'm'; buf[i++] = 's'; buf[i] = '\0';

    uint8_t color = (ms < 50) ? 0x0A : (ms < 200) ? 0x0E : 0x0C;
    api->Print(buf, color);
}

__attribute__((section(".text.entry")))
void AppMain(const MosAppApi *api)
{
    uint16_t t1;
    uint16_t t2;
    uint32_t ticks;
    uint32_t i;

    api->Print("REACTION TIMER",   0x0E);
    api->Print("measuring...",     0x07);

    t1 = ReadPIT();

    /* Busy-wait loop of known length to give the timer something to
     * measure - the exact duration depends on CPU speed, making each
     * run genuinely different. */
    for (i = 0; i < 50000u; i++) {
        __asm__ __volatile__("nop");
    }

    t2 = ReadPIT();

    /* PIT counts down; t2 < t1 normally */
    if (t1 >= t2) {
        ticks = (uint32_t)(t1 - t2);
    } else {
        /* Wrapped around (65536 - t2 + t1) */
        ticks = (uint32_t)(65536u - t2 + t1);
    }

    PrintScore(api, ticks);

    if (ticks / 1193u < 50u) {
        api->Print("BLAZING FAST!", 0x0A);
    } else if (ticks / 1193u < 200u) {
        api->Print("Pretty quick", 0x0E);
    } else {
        api->Print("Keep trying", 0x0C);
    }
    api->Print("run again 4 new", 0x0F);
}
