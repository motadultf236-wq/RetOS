/*
 * MotasimOS - App API (MEXE calling convention)
 * ---------------------------------------------------------------------
 * Shared between the kernel's app loader (kernel/exec.c) and any app
 * built against it (for example apps/hello/main.c). This is MotasimOS's own original
 * ABI, not an emulation of any other OS's calling convention.
 *
 * Scope of this milestone, stated plainly: there is no process
 * isolation yet - no paging, no ring 3, no separate address space or
 * stack. An app is a flat binary loaded at one fixed physical address
 * and called directly as a function from kernel context. It is closer
 * to a loadable plugin than an independent process. Process isolation
 * is real future work, not something this header pretends to offer.
 */

#ifndef MOTASIMOS_MOSAPI_H
#define MOTASIMOS_MOSAPI_H

#include <stdint.h>

/* Fixed physical load address for app code. Chosen well clear of the
 * kernel (which occupies 0x10000 upward, capped at 64KB) and of video
 * memory (0xA0000-0xAFFFF). One fixed slot - only one app loaded at a
 * time in this milestone. */
#define MOS_APP_LOAD_ADDRESS 0x300000u

typedef struct {
    /* Prints one line of text. Output is captured by the kernel and
     * redrawn persistently (see kernel/exec.h) rather than drawn
     * directly to the framebuffer - see exec.h for why. */
    void (*Print)(const char *text, uint8_t color);
} MosAppApi;

typedef void (*MosAppEntry)(const MosAppApi *api);

#endif /* MOTASIMOS_MOSAPI_H */
