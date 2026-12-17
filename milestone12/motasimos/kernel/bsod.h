/*
 * MotasimOS - BSOD (Kernel Panic Screen)
 * ---------------------------------------------------------------------
 * Draws a blue error screen directly to the VGA framebuffer and halts.
 * Bypasses all normal rendering infrastructure intentionally — the BSOD
 * must work even if the graphics driver, font system, or any other
 * kernel subsystem is what caused the panic. This is the only file in
 * MotasimOS that writes to 0xB8000 (VGA text mode) instead of 0xA0000
 * (VGA graphics mode) because text mode is always available regardless
 * of whether the graphics mode switch succeeded.
 *
 * Call MosBsod(reason) from any kernel code to display the panic screen
 * and halt permanently. Never returns.
 */

#ifndef MOTASIMOS_BSOD_H
#define MOTASIMOS_BSOD_H

/* Displays a blue panic screen with the given reason string and halts.
 * reason must be a string literal or a pointer to static storage —
 * do not pass a stack-allocated buffer since the stack may be corrupt.
 * Never returns. */
void MosBsod(const char *reason) __attribute__((noreturn));

/* Convenience macro that includes the file and line number automatically */
#define MOS_PANIC(reason) MosBsod("PANIC " reason)

#endif /* MOTASIMOS_BSOD_H */
