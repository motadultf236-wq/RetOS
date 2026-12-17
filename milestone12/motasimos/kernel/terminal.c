/*
 * MotasimOS - Terminal
 * ---------------------------------------------------------------------
 * Fully original implementation. No libc string functions are used
 * (freestanding kernel) - the small string helpers below are written
 * from scratch for exactly what this module needs.
 */

#include "terminal.h"
#include "font.h"
#include "fs.h"
#include "exec.h"
#include "mailpkg.h"
#include "mosapi.h"
#include "icmp.h"
#include "ne2000.h"

#define MOS_TERMINAL_CHAR_HEIGHT 9 /* 7px glyph + 2px line spacing */

static uint8_t MosStringEquals(const char *a, const char *b)
{
    uint8_t i = 0;

    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return (uint8_t)(a[i] == b[i]);
}

/* Matches "prefix" as a whole leading word of "text" - i.e. followed by
 * a space or the end of the string, so "ls" does not accidentally
 * match input like "lsfoo". On a match, *remainder points at whatever
 * follows the prefix and its separating space (or at the trailing
 * '\0' if there was nothing after it). */
static uint8_t MosStringStartsWith(const char *text, const char *prefix, const char **remainder)
{
    uint8_t i = 0;

    while (prefix[i] != '\0') {
        if (text[i] != prefix[i]) {
            return 0;
        }
        i++;
    }
    if (text[i] != '\0' && text[i] != ' ') {
        return 0;
    }
    if (remainder != 0) {
        *remainder = (text[i] == ' ') ? &text[i + 1] : &text[i];
    }
    return 1;
}

static void MosTerminalPushLine(MosTerminal *terminal, const char *text)
{
    uint8_t i;
    uint8_t j;

    if (terminal->lineCount < MOS_TERMINAL_MAX_LINES) {
        uint8_t index = terminal->lineCount;

        j = 0;
        while (text[j] != '\0' && j < MOS_TERMINAL_LINE_LENGTH) {
            terminal->lines[index][j] = text[j];
            j++;
        }
        terminal->lines[index][j] = '\0';
        terminal->lineCount++;
        return;
    }

    /* Scrollback is full: drop the oldest line and shift the rest up. */
    for (i = 0; i < MOS_TERMINAL_MAX_LINES - 1; i++) {
        j = 0;
        while (terminal->lines[i + 1][j] != '\0') {
            terminal->lines[i][j] = terminal->lines[i + 1][j];
            j++;
        }
        terminal->lines[i][j] = '\0';
    }

    {
        uint8_t lastIndex = MOS_TERMINAL_MAX_LINES - 1;

        j = 0;
        while (text[j] != '\0' && j < MOS_TERMINAL_LINE_LENGTH) {
            terminal->lines[lastIndex][j] = text[j];
            j++;
        }
        terminal->lines[lastIndex][j] = '\0';
    }
}

static void MosTerminalRunCommand(MosTerminal *terminal)
{
    char    echoLine[MOS_TERMINAL_LINE_LENGTH + 3];
    uint8_t i;

    echoLine[0] = '>';
    echoLine[1] = ' ';
    i = 0;
    while (terminal->inputBuffer[i] != '\0' && i < MOS_TERMINAL_LINE_LENGTH) {
        echoLine[2 + i] = terminal->inputBuffer[i];
        i++;
    }
    echoLine[2 + i] = '\0';
    MosTerminalPushLine(terminal, echoLine);

    if (MosStringEquals(terminal->inputBuffer, "clear")) {
        terminal->lineCount = 0;
    } else if (MosStringEquals(terminal->inputBuffer, "help")) {
        MosTerminalPushLine(terminal, "ls save cat run rm");
        MosTerminalPushLine(terminal, "compile edit ping <ip>");
        MosTerminalPushLine(terminal, "mailpkg info/install");
        MosTerminalPushLine(terminal, "netinfo");
        MosTerminalPushLine(terminal, "netinfo");
    } else if (MosStringEquals(terminal->inputBuffer, "netinfo")) {
        if (MosNe2000IsDetected()) {
            uint8_t mac[6];
            char    line[18]; /* "xx:xx:xx:xx:xx:xx" = 17 chars + null */
            uint8_t i;
            static const char kHexDigits[16] = {
                '0', '1', '2', '3', '4', '5', '6', '7',
                '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
            };

            MosNe2000GetMac(mac);
            for (i = 0; i < 6; i++) {
                line[i * 3]     = kHexDigits[(mac[i] >> 4) & 0x0F];
                line[i * 3 + 1] = kHexDigits[mac[i] & 0x0F];
                if (i < 5) {
                    line[i * 3 + 2] = ':';
                }
            }
            line[17] = '\0';
            MosTerminalPushLine(terminal, "nic: ne2000 found");
            MosTerminalPushLine(terminal, line);
        } else {
            MosTerminalPushLine(terminal, "nic: not found");
        }
    } else if (MosStringEquals(terminal->inputBuffer, "about")) {
        MosTerminalPushLine(terminal, "motasimos - milestone 4");
    } else if (MosStringEquals(terminal->inputBuffer, "ls")) {
        uint8_t fileCount = MosFsGetFileCount();

        if (fileCount == 0) {
            MosTerminalPushLine(terminal, "(no files)");
        } else {
            uint8_t fileIndex;

            for (fileIndex = 0; fileIndex < fileCount; fileIndex++) {
                MosFsFileInfo info;

                if (MosFsGetFileInfo(fileIndex, &info)) {
                    MosTerminalPushLine(terminal, info.name);
                }
            }
        }
    } else {
        const char *args;

        if (MosStringStartsWith(terminal->inputBuffer, "save", &args)) {
            char    fileName[MOS_FS_NAME_LENGTH + 1];
            uint8_t nameLength = 0;
            const char *content;

            while (args[nameLength] != '\0' && args[nameLength] != ' ' && nameLength < MOS_FS_NAME_LENGTH) {
                fileName[nameLength] = args[nameLength];
                nameLength++;
            }
            fileName[nameLength] = '\0';

            if (nameLength == 0) {
                MosTerminalPushLine(terminal, "usage: save <name> <text>");
            } else {
                uint8_t contentLength = 0;

                content = (args[nameLength] == ' ') ? &args[nameLength + 1] : &args[nameLength];
                while (content[contentLength] != '\0') {
                    contentLength++;
                }

                if (MosFsCreateFile(fileName, (const uint8_t *)content, contentLength)) {
                    MosTerminalPushLine(terminal, "saved");
                } else {
                    MosTerminalPushLine(terminal, "save failed");
                }
            }
        } else if (MosStringStartsWith(terminal->inputBuffer, "cat", &args)) {
            uint8_t  readBuffer[MOS_TERMINAL_LINE_LENGTH + 1];
            uint32_t readSize;

            if (args[0] == '\0') {
                MosTerminalPushLine(terminal, "usage: cat <name>");
            } else if (MosFsReadFile(args, readBuffer, MOS_TERMINAL_LINE_LENGTH, &readSize)) {
                readBuffer[readSize] = '\0';
                MosTerminalPushLine(terminal, (const char *)readBuffer);
            } else {
                MosTerminalPushLine(terminal, "file not found");
            }
        } else if (MosStringStartsWith(terminal->inputBuffer, "run", &args)) {
            if (args[0] == '\0') {
                MosTerminalPushLine(terminal, "usage: run <name>");
            } else if (MosExecRun(args)) {
                MosTerminalPushLine(terminal, "app finished");
            } else {
                MosTerminalPushLine(terminal, "run failed - bad file or not found");
            }
    } else if (MosStringStartsWith(terminal->inputBuffer, "edit", &args)) {
            if (args[0] == '\0') {
                MosTerminalPushLine(terminal, "usage: edit <name>");
            } else {
                uint8_t j = 0;
                while (args[j] != '\0' && j < MOS_TERMINAL_LINE_LENGTH) {
                    terminal->pendingEditFile[j] = args[j];
                    j++;
                }
                terminal->pendingEditFile[j] = '\0';
                terminal->hasPendingEdit = 1;
                MosTerminalPushLine(terminal, "opening in editor...");
            }
        } else if (MosStringStartsWith(terminal->inputBuffer, "rm", &args)) {
            if (args[0] == '\0') {
                MosTerminalPushLine(terminal, "usage: rm <name>");
            } else if (MosFsDeleteFile(args)) {
                MosTerminalPushLine(terminal, "removed");
            } else {
                MosTerminalPushLine(terminal, "not found");
            }
        } else if (MosStringStartsWith(terminal->inputBuffer, "compile", &args)) {
            if (args[0] == '\0') {
                MosTerminalPushLine(terminal, "usage: compile <name>");
            } else {
                /* Read the source file from MOSFS */
                static uint8_t  srcBuffer[MOS_TERMINAL_LINE_LENGTH * MOS_TERMINAL_MAX_LINES + 2];
                static uint8_t  outBuffer[16 + MOS_FS_MAX_FILE_BYTES];
                uint32_t        srcSize;
                uint32_t        i;
                char            outName[MOS_FS_NAME_LENGTH + 1];
                uint8_t         nameLen = 0;

                if (!MosFsReadFile(args, srcBuffer, sizeof(srcBuffer) - 1, &srcSize)) {
                    MosTerminalPushLine(terminal, "file not found");
                } else {
                    /* Build output filename: <name>.mexe */
                    while (args[nameLen] != '\0' && nameLen < MOS_FS_NAME_LENGTH - 5) {
                        outName[nameLen] = args[nameLen];
                        nameLen++;
                    }
                    outName[nameLen++] = '.';
                    outName[nameLen++] = 'm';
                    outName[nameLen++] = 'e';
                    outName[nameLen++] = 'x';
                    outName[nameLen++] = 'e';
                    outName[nameLen]   = '\0';

                    /* Write 16-byte MEXE header (magic, entry=0, size=srcSize, version=1) */
                    outBuffer[0]  = 0x4D; outBuffer[1]  = 0x45;
                    outBuffer[2]  = 0x58; outBuffer[3]  = 0x31; /* MEX1 */
                    outBuffer[4]  = 0;    outBuffer[5]  = 0;
                    outBuffer[6]  = 0;    outBuffer[7]  = 0;    /* entryOffset=0 */
                    outBuffer[8]  = (uint8_t)(srcSize & 0xFF);
                    outBuffer[9]  = (uint8_t)((srcSize >> 8) & 0xFF);
                    outBuffer[10] = (uint8_t)((srcSize >> 16) & 0xFF);
                    outBuffer[11] = (uint8_t)((srcSize >> 24) & 0xFF);
                    outBuffer[12] = 1; outBuffer[13] = 0;
                    outBuffer[14] = 0; outBuffer[15] = 0;       /* version=1 */

                    for (i = 0; i < srcSize; i++) {
                        outBuffer[16 + i] = srcBuffer[i];
                    }

                    if (MosFsCreateFile(outName, outBuffer, 16 + srcSize)) {
                        MosTerminalPushLine(terminal, "compiled ok");
                        MosTerminalPushLine(terminal, outName);
                    } else {
                        MosTerminalPushLine(terminal, "write failed");
                    }
                }
            }
    } else if (MosStringStartsWith(terminal->inputBuffer, "ping", &args)) {
            if (args[0] == '\0') {
                MosTerminalPushLine(terminal, "usage: ping <ip>");
            } else {
                uint8_t  ip[4];
                uint32_t rtt = 0;

                if (!MosIcmpParseIp(args, ip)) {
                    MosTerminalPushLine(terminal, "bad ip address");
                } else {
                    MosTerminalPushLine(terminal, "pinging...");
                    if (MosIcmpPing(ip, &rtt)) {
                        static char rttLine[MOS_TERMINAL_LINE_LENGTH + 1];
                        uint8_t i = 0;
                        uint32_t tmp;
                        uint8_t  digits[10];
                        uint8_t  dcount = 0;
                        uint8_t  j;
                        const char *prefix = "reply rtt~";

                        while (prefix[i] != '\0') { rttLine[i] = prefix[i]; i++; }
                        tmp = rtt;
                        if (tmp == 0) { digits[dcount++] = 0; }
                        else { while (tmp > 0) { digits[dcount++] = (uint8_t)(tmp % 10); tmp /= 10; } }
                        for (j = dcount; j > 0; j--) { rttLine[i++] = (char)('0' + digits[j-1]); }
                        rttLine[i++] = 'm'; rttLine[i++] = 's'; rttLine[i] = '\0';
                        MosTerminalPushLine(terminal, rttLine);
                    } else {
                        MosTerminalPushLine(terminal, "timeout / no reply");
                    }
                }
            }
        } else if (MosStringStartsWith(terminal->inputBuffer, "mailpkg", &args)) {
            const char *subArgs;

            if (MosStringStartsWith(args, "install", &subArgs)) {
                if (subArgs[0] == '\0') {
                    MosTerminalPushLine(terminal, "usage: mailpkg install <pkg>");
                } else if (MosMailpkgInstall(subArgs)) {
                    MosTerminalPushLine(terminal, "installed ok");
                } else {
                    MosTerminalPushLine(terminal, "install failed");
                }
            } else if (MosStringStartsWith(args, "info", &subArgs)) {
                if (subArgs[0] == '\0') {
                    MosTerminalPushLine(terminal, "usage: mailpkg info <pkg>");
                } else {
                    MosMailpkgInfo info;

                    if (MosMailpkgInspect(subArgs, &info)) {
                        MosTerminalPushLine(terminal, info.name);
                        MosTerminalPushLine(terminal, info.version);
                        MosTerminalPushLine(terminal, info.description);
                    } else {
                        MosTerminalPushLine(terminal, "not a valid .mpkg");
                    }
                }
            } else {
                MosTerminalPushLine(terminal, "mailpkg: install / info");
            }
        } else if (terminal->inputBuffer[0] != '\0') {
            MosTerminalPushLine(terminal, "unknown command");
        }
    }

    terminal->inputLength = 0;
    terminal->inputBuffer[0] = '\0';
}

void MosTerminalInit(MosTerminal *terminal)
{
    terminal->lineCount = 0;
    terminal->inputLength = 0;
    terminal->inputBuffer[0] = '\0';
    terminal->hasPendingEdit = 0;
    terminal->pendingEditFile[0] = '\0';
    MosTerminalPushLine(terminal, "motasimos terminal ready");
    MosTerminalPushLine(terminal, "type help for commands");
}

void MosTerminalHandleChar(MosTerminal *terminal, char character)
{
    if (character == '\n') {
        MosTerminalRunCommand(terminal);
        return;
    }

    if (character == '\b') {
        if (terminal->inputLength > 0) {
            terminal->inputLength--;
            terminal->inputBuffer[terminal->inputLength] = '\0';
        }
        return;
    }

    if (terminal->inputLength < MOS_TERMINAL_LINE_LENGTH) {
        terminal->inputBuffer[terminal->inputLength] = character;
        terminal->inputLength++;
        terminal->inputBuffer[terminal->inputLength] = '\0';
    }
}

void MosTerminalDraw(const MosTerminal *terminal, int32_t x, int32_t y)
{
    char    promptLine[MOS_TERMINAL_LINE_LENGTH + 4];
    uint8_t i;
    uint8_t j;

    for (i = 0; i < terminal->lineCount; i++) {
        MosFontDrawString(x, y + (int32_t)i * MOS_TERMINAL_CHAR_HEIGHT, terminal->lines[i], 0x0F);
    }

    promptLine[0] = '>';
    promptLine[1] = ' ';
    j = 0;
    while (terminal->inputBuffer[j] != '\0' && j < MOS_TERMINAL_LINE_LENGTH) {
        promptLine[2 + j] = terminal->inputBuffer[j];
        j++;
    }
    promptLine[2 + j] = '_'; /* static cursor glyph - no blink timer yet */
    promptLine[3 + j] = '\0';

    MosFontDrawString(x, y + (int32_t)terminal->lineCount * MOS_TERMINAL_CHAR_HEIGHT, promptLine, 0x0A);
}
