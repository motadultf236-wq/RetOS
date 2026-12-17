/*
 * MotasimOS - sysinfo (MEXE app)
 * ---------------------------------------------------------------------
 * Prints basic system information via the app API. Demonstrates a
 * second working app, and is bundled into the example .mpkg to prove
 * multi-file package install works end to end.
 */

#include "../../kernel/mosapi.h"

__attribute__((section(".text.entry")))
void AppMain(const MosAppApi *api)
{
    api->Print("motasimos kernel",    0x0B);
    api->Print("arch: x86 protected", 0x0F);
    api->Print("gfx:  320x200x256",   0x0F);
    api->Print("fs:   mosfs v1",      0x0F);
    api->Print("net:  ne2000 (init)",  0x0F);
    api->Print("pkg:  mailpkg v1",    0x0A);
}
