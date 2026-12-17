/*
 * MotasimOS - MEXE App Loader
 * ---------------------------------------------------------------------
 * Loads and runs .mexe files: this project's own original executable
 * format (see kernel/exec.c for the on-disk layout). Not related to
 * Windows PE .exe or Linux ELF in format or implementation - MEXE is
 * a from-scratch 16-byte header followed by a flat, position-
 * dependent code blob.
 */

#ifndef MOTASIMOS_EXEC_H
#define MOTASIMOS_EXEC_H

#include <stdint.h>

/* Loads the named file from MOSFS, validates it as a MEXE file, copies
 * its code to the fixed app load address, and calls its entry point.
 *
 * The kernel's rendering model redraws the entire scene from scratch
 * whenever the mouse or keyboard changes (see kernel.c) - anything an
 * app drew directly to the framebuffer would just be erased by the
 * very next redraw. So instead of drawing immediately, the API's
 * Print() calls are captured into a small persistent output buffer
 * here, which MosExecDrawOutput() redraws every frame, the same way
 * the terminal's own lines are redrawn every frame.
 *
 * Returns 1 if the app ran and returned normally, 0 if the file was
 * not found or failed MEXE header validation. */
uint8_t MosExecRun(const char *name);

/* Draws whatever the most recently run app printed, starting at
 * (x, y). Call this every time the scene is redrawn. */
void MosExecDrawOutput(int32_t x, int32_t y);

#endif /* MOTASIMOS_EXEC_H */
