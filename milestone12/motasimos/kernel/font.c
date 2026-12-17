/*
 * MotasimOS - Bitmap Font
 * ---------------------------------------------------------------------
 * Fully original implementation. Every glyph below was hand-designed
 * for this project as a 5-column by 7-row grid; ROW() packs each row's
 * five 0/1 pixel values into the low 5 bits of a byte (leftmost pixel
 * in bit 4, rightmost in bit 0).
 */

#include "font.h"
#include "graphics.h"

#define ROW(a, b, c, d, e) (uint8_t)(((a) << 4) | ((b) << 3) | ((c) << 2) | ((d) << 1) | (e))

static const uint8_t kGlyphSpace[7]      = { ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0) };

static const uint8_t kGlyphA[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1) };
static const uint8_t kGlyphB[7] = { ROW(1,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,0) };
static const uint8_t kGlyphC[7] = { ROW(0,1,1,1,1), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(0,1,1,1,1) };
static const uint8_t kGlyphD[7] = { ROW(1,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,0) };
static const uint8_t kGlyphE[7] = { ROW(1,1,1,1,1), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,1,1,1,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,1,1,1,1) };
static const uint8_t kGlyphF[7] = { ROW(1,1,1,1,1), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,1,1,1,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0) };
static const uint8_t kGlyphG[7] = { ROW(0,1,1,1,1), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,1,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,1) };
static const uint8_t kGlyphH[7] = { ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1) };
static const uint8_t kGlyphI[7] = { ROW(0,1,1,1,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,1,1,1,0) };
static const uint8_t kGlyphJ[7] = { ROW(0,0,1,1,1), ROW(0,0,0,1,0), ROW(0,0,0,1,0), ROW(0,0,0,1,0), ROW(0,0,0,1,0), ROW(1,0,0,1,0), ROW(0,1,1,0,0) };
static const uint8_t kGlyphK[7] = { ROW(1,0,0,0,1), ROW(1,0,0,1,0), ROW(1,0,1,0,0), ROW(1,1,0,0,0), ROW(1,0,1,0,0), ROW(1,0,0,1,0), ROW(1,0,0,0,1) };
static const uint8_t kGlyphL[7] = { ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,1,1,1,1) };
static const uint8_t kGlyphM[7] = { ROW(1,0,0,0,1), ROW(1,1,0,1,1), ROW(1,0,1,0,1), ROW(1,0,1,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1) };
static const uint8_t kGlyphN[7] = { ROW(1,0,0,0,1), ROW(1,1,0,0,1), ROW(1,0,1,0,1), ROW(1,0,1,0,1), ROW(1,0,0,1,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1) };
static const uint8_t kGlyphO[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0) };
static const uint8_t kGlyphP[7] = { ROW(1,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(1,0,0,0,0) };
static const uint8_t kGlyphQ[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,1,0,1), ROW(1,0,0,1,0), ROW(0,1,1,0,1) };
static const uint8_t kGlyphR[7] = { ROW(1,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,1,1,1,0), ROW(1,0,1,0,0), ROW(1,0,0,1,0), ROW(1,0,0,0,1) };
static const uint8_t kGlyphS[7] = { ROW(0,1,1,1,1), ROW(1,0,0,0,0), ROW(1,0,0,0,0), ROW(0,1,1,1,0), ROW(0,0,0,0,1), ROW(0,0,0,0,1), ROW(1,1,1,1,0) };
static const uint8_t kGlyphT[7] = { ROW(1,1,1,1,1), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0) };
static const uint8_t kGlyphU[7] = { ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0) };
static const uint8_t kGlyphV[7] = { ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,0,1,0), ROW(0,0,1,0,0) };
static const uint8_t kGlyphW[7] = { ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(1,0,1,0,1), ROW(1,0,1,0,1), ROW(1,0,1,0,1), ROW(0,1,0,1,0) };
static const uint8_t kGlyphX[7] = { ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,0,1,0), ROW(0,0,1,0,0), ROW(0,1,0,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1) };
static const uint8_t kGlyphY[7] = { ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,0,1,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0) };
static const uint8_t kGlyphZ[7] = { ROW(1,1,1,1,1), ROW(0,0,0,0,1), ROW(0,0,0,1,0), ROW(0,0,1,0,0), ROW(0,1,0,0,0), ROW(1,0,0,0,0), ROW(1,1,1,1,1) };

static const uint8_t kGlyph0[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,1,1), ROW(1,0,1,0,1), ROW(1,1,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0) };
static const uint8_t kGlyph1[7] = { ROW(0,0,1,0,0), ROW(0,1,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,1,1,1,0) };
static const uint8_t kGlyph2[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(0,0,0,0,1), ROW(0,0,0,1,0), ROW(0,0,1,0,0), ROW(0,1,0,0,0), ROW(1,1,1,1,1) };
static const uint8_t kGlyph3[7] = { ROW(1,1,1,1,0), ROW(0,0,0,0,1), ROW(0,0,0,0,1), ROW(0,0,1,1,0), ROW(0,0,0,0,1), ROW(0,0,0,0,1), ROW(1,1,1,1,0) };
static const uint8_t kGlyph4[7] = { ROW(0,0,0,1,0), ROW(0,0,1,1,0), ROW(0,1,0,1,0), ROW(1,0,0,1,0), ROW(1,1,1,1,1), ROW(0,0,0,1,0), ROW(0,0,0,1,0) };
static const uint8_t kGlyph5[7] = { ROW(1,1,1,1,1), ROW(1,0,0,0,0), ROW(1,1,1,1,0), ROW(0,0,0,0,1), ROW(0,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0) };
static const uint8_t kGlyph6[7] = { ROW(0,0,1,1,0), ROW(0,1,0,0,0), ROW(1,0,0,0,0), ROW(1,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0) };
static const uint8_t kGlyph7[7] = { ROW(1,1,1,1,1), ROW(0,0,0,0,1), ROW(0,0,0,1,0), ROW(0,0,1,0,0), ROW(0,1,0,0,0), ROW(0,1,0,0,0), ROW(0,1,0,0,0) };
static const uint8_t kGlyph8[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,0) };
static const uint8_t kGlyph9[7] = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(1,0,0,0,1), ROW(0,1,1,1,1), ROW(0,0,0,0,1), ROW(0,0,0,1,0), ROW(0,1,1,0,0) };

static const uint8_t kGlyphPeriod[7]      = { ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,1,1,0,0), ROW(0,1,1,0,0) };
static const uint8_t kGlyphComma[7]       = { ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,1,1,0,0), ROW(0,1,0,0,0) };
static const uint8_t kGlyphColon[7]       = { ROW(0,0,0,0,0), ROW(0,1,1,0,0), ROW(0,1,1,0,0), ROW(0,0,0,0,0), ROW(0,1,1,0,0), ROW(0,1,1,0,0), ROW(0,0,0,0,0) };
static const uint8_t kGlyphApostrophe[7]  = { ROW(0,1,0,0,0), ROW(0,1,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0) };
static const uint8_t kGlyphHyphen[7]      = { ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(1,1,1,1,1), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0) };
static const uint8_t kGlyphExclaim[7]     = { ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,1,0,0), ROW(0,0,0,0,0), ROW(0,0,1,0,0) };
static const uint8_t kGlyphQuestion[7]    = { ROW(0,1,1,1,0), ROW(1,0,0,0,1), ROW(0,0,0,0,1), ROW(0,0,0,1,0), ROW(0,0,1,0,0), ROW(0,0,0,0,0), ROW(0,0,1,0,0) };
static const uint8_t kGlyphGreater[7]     = { ROW(1,0,0,0,0), ROW(0,1,0,0,0), ROW(0,0,1,0,0), ROW(0,0,0,1,0), ROW(0,0,1,0,0), ROW(0,1,0,0,0), ROW(1,0,0,0,0) };
static const uint8_t kGlyphLess[7]        = { ROW(0,0,0,0,1), ROW(0,0,0,1,0), ROW(0,0,1,0,0), ROW(0,1,0,0,0), ROW(0,0,1,0,0), ROW(0,0,0,1,0), ROW(0,0,0,0,1) };
static const uint8_t kGlyphUnderscore[7]  = { ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(1,1,1,1,1) };
static const uint8_t kGlyphEquals[7]      = { ROW(0,0,0,0,0), ROW(0,0,0,0,0), ROW(1,1,1,1,1), ROW(0,0,0,0,0), ROW(1,1,1,1,1), ROW(0,0,0,0,0), ROW(0,0,0,0,0) };

static const uint8_t *MosFontGetGlyph(char character)
{
    char upper = character;

    if (upper >= 'a' && upper <= 'z') {
        upper = (char)(upper - 'a' + 'A');
    }

    switch (upper) {
        case 'A': return kGlyphA;
        case 'B': return kGlyphB;
        case 'C': return kGlyphC;
        case 'D': return kGlyphD;
        case 'E': return kGlyphE;
        case 'F': return kGlyphF;
        case 'G': return kGlyphG;
        case 'H': return kGlyphH;
        case 'I': return kGlyphI;
        case 'J': return kGlyphJ;
        case 'K': return kGlyphK;
        case 'L': return kGlyphL;
        case 'M': return kGlyphM;
        case 'N': return kGlyphN;
        case 'O': return kGlyphO;
        case 'P': return kGlyphP;
        case 'Q': return kGlyphQ;
        case 'R': return kGlyphR;
        case 'S': return kGlyphS;
        case 'T': return kGlyphT;
        case 'U': return kGlyphU;
        case 'V': return kGlyphV;
        case 'W': return kGlyphW;
        case 'X': return kGlyphX;
        case 'Y': return kGlyphY;
        case 'Z': return kGlyphZ;
        case '0': return kGlyph0;
        case '1': return kGlyph1;
        case '2': return kGlyph2;
        case '3': return kGlyph3;
        case '4': return kGlyph4;
        case '5': return kGlyph5;
        case '6': return kGlyph6;
        case '7': return kGlyph7;
        case '8': return kGlyph8;
        case '9': return kGlyph9;
        case '.': return kGlyphPeriod;
        case ',': return kGlyphComma;
        case ':': return kGlyphColon;
        case '\'': return kGlyphApostrophe;
        case '-': return kGlyphHyphen;
        case '!': return kGlyphExclaim;
        case '?': return kGlyphQuestion;
        case '>': return kGlyphGreater;
        case '<': return kGlyphLess;
        case '_': return kGlyphUnderscore;
        case '=': return kGlyphEquals;
        default:  return kGlyphSpace;
    }
}

void MosFontDrawChar(int32_t x, int32_t y, char character, uint8_t color)
{
    const uint8_t *glyph = MosFontGetGlyph(character);
    int32_t row;
    int32_t col;

    for (row = 0; row < MOS_FONT_HEIGHT; row++) {
        uint8_t bits = glyph[row];
        for (col = 0; col < MOS_FONT_WIDTH; col++) {
            if (bits & (uint8_t)(1 << (MOS_FONT_WIDTH - 1 - col))) {
                MosGfxPutPixel(x + col, y + row, color);
            }
        }
    }
}

void MosFontDrawString(int32_t x, int32_t y, const char *text, uint8_t color)
{
    int32_t cursorX = x;

    while (*text != '\0') {
        MosFontDrawChar(cursorX, y, *text, color);
        cursorX += MOS_FONT_WIDTH + 1;
        text++;
    }
}
