/*
 * MotasimOS - hello (example MEXE app)
 * ---------------------------------------------------------------------
 * The simplest possible original app: proves the loader, the on-disk
 * format, and the app API all work end to end. AppMain is forced into
 * .text.entry by apps/hello/linker.ld so it is always the very first
 * byte at the app's load address - the kernel loader does not need a
 * separate entry stub for apps, it just calls the load address
 * directly as a function pointer.
 */

#include "../../kernel/mosapi.h"

__attribute__((section(".text.entry")))
void AppMain(const MosAppApi *api)
{
    api->Print("hello from mexe!", 0x0E);
    api->Print("motasimos app api", 0x0F);
    api->Print("loader works", 0x0A);
}
