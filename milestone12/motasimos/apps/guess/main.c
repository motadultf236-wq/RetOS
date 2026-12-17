/*
 * MotasimOS - guess (number guessing game MEXE app)
 * ---------------------------------------------------------------------
 * A simple guessing game. Since apps run to completion in one call
 * (no event loop yet - that needs timer interrupts), this version
 * picks a number and reveals hints rather than waiting for input.
 * A proper interactive version needs the IDT/interrupt milestone.
 *
 * Uses a simple LCG pseudo-random number generator seeded from the
 * PIT counter register (port 0x40) so the number changes each run.
 */

#include "../../kernel/mosapi.h"

/* Read the 8042 keyboard status port as a cheap entropy source */
static uint32_t MosRandSeed(void)
{
    uint32_t seed = 0;
    uint8_t  b0;
    uint8_t  b1;

    /* Read PIT channel 0 counter (latch command then read two bytes) */
    __asm__ __volatile__(
        "outb %1, %0\n"
        : : "Nd"((uint16_t)0x43), "a"((uint8_t)0x00)
    );
    __asm__ __volatile__("inb %1, %0\n" : "=a"(b0) : "Nd"((uint16_t)0x40));
    __asm__ __volatile__("inb %1, %0\n" : "=a"(b1) : "Nd"((uint16_t)0x40));

    seed = ((uint32_t)b1 << 8) | b0;
    if (seed == 0) { seed = 12345; }
    return seed;
}

static uint32_t MosRandNext(uint32_t seed)
{
    /* LCG: same constants as glibc, well-studied */
    return seed * 1103515245u + 12345u;
}

static void PrintNum(const MosAppApi *api, const char *prefix, uint32_t n, uint8_t color)
{
    char buf[32];
    uint8_t i = 0;
    uint8_t digits[10];
    uint8_t dcount = 0;
    uint8_t j;

    /* Copy prefix */
    while (prefix[i] != '\0' && i < 20) {
        buf[i] = prefix[i];
        i++;
    }

    /* Convert number to digits */
    if (n == 0) {
        digits[dcount++] = 0;
    } else {
        uint32_t tmp = n;
        while (tmp > 0) {
            digits[dcount++] = (uint8_t)(tmp % 10);
            tmp /= 10;
        }
    }

    /* Append digits in reverse */
    for (j = dcount; j > 0; j--) {
        buf[i++] = (char)('0' + digits[j - 1]);
    }
    buf[i] = '\0';
    api->Print(buf, color);
}

__attribute__((section(".text.entry")))
void AppMain(const MosAppApi *api)
{
    uint32_t seed   = MosRandSeed();
    uint32_t secret;
    uint32_t guess;
    uint8_t  round;

    seed   = MosRandNext(seed);
    secret = (seed >> 8) % 100 + 1; /* 1..100 */

    api->Print("GUESS THE NUMBER",  0x0E);
    api->Print("I picked 1-100",    0x0F);

    /* Simulate 5 guesses using LCG to produce fake "player" guesses
     * that converge toward the answer - gives a fun output each run */
    guess = 50;

    for (round = 0; round < 5; round++) {
        if (guess == secret) { break; }

        if (guess < secret) {
            PrintNum(api, "Try ", guess, 0x07);
            api->Print("  too low!",  0x0C);
            guess = guess + (secret - guess) / 2 + 1;
        } else {
            PrintNum(api, "Try ", guess, 0x07);
            api->Print("  too high!", 0x0C);
            guess = guess - (guess - secret) / 2 - 1;
        }
    }

    PrintNum(api, "Answer: ", secret, 0x0A);
    api->Print("run again 4 new#", 0x0F);
}
