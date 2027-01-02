#include "Game64.h"
#include <list>
#include "GameText.h"
#include "Config.h"
#include "Script.h"
#include "SigScan.h"
#include "TextRendering.h"

using namespace lb;

struct CHNDialoguePage_t {
  int field_0;
  int field_4;
  int drawNextPageNow;
  int pageLength;
  int field_10;
  char field_14;
  char field_15;
  char field_16;
  char field_17;
  int field_18;
  int field_1C;
  int field_20;
  int field_24;
  int field_28;
  int field_2C;
  int field_30;
  int field_34;
  int field_38;
  int field_40;
  int field_44;
  int fontNumber[2400];
  int charColor[2400];
  int charOutlineColor[2400];
  char glyphCol[2400];
  char glyphRow[2400];
  char glyphOrigWidth[2400];
  char glyphOrigHeight[2400];
  __int16 charDisplayX[2400];
  __int16 charDisplayY[2400];
  __int16 glyphDisplayWidth[2400];
  __int16 glyphDisplayHeight[2400];
  char field_BBBC[2400];
  int field_C38C[2400];
  char charDisplayOpacity[2400];
};

typedef void(__cdecl* DrawDialogueProc)(int fontNumber, int pageNumber,
                                        int opacity, int xOffset, int yOffset);
static DrawDialogueProc gameExeDrawDialogue = NULL;
static DrawDialogueProc gameExeDrawDialogueReal = NULL;

typedef void(__cdecl* DrawDialogue2Proc)(int fontNumber, int pageNumber,
                                         int opacity);
static DrawDialogue2Proc gameExeDrawDialogue2 = NULL;
static DrawDialogue2Proc gameExeDrawDialogue2Real = NULL;

typedef int(__cdecl* rnDrawTextHookProc)(signed int textureId, int a2,
                                         signed int startY, unsigned int a4,
                                         uint8_t* a5, signed int startX,
                                         int color, int height, int opacity);
static rnDrawTextHookProc chnDrawText = NULL;
static rnDrawTextHookProc chnDrawTextReal = NULL;

typedef int(__cdecl* drawTipMessageHookProc)(int textureId, int a2, int a3,
                                             char* a4, unsigned int a5,
                                             int color, unsigned int a7,
                                             uint32_t opacity);
static drawTipMessageHookProc chnDrawTipMessage = NULL;
static drawTipMessageHookProc chnDrawTipMessageReal = NULL;

typedef int(__cdecl* DialogueLayoutRelatedCHNProc)(char* a1, unsigned int a2,
                                                   int a3, char a4,
                                                   uint32_t* a5);
static DialogueLayoutRelatedCHNProc gameExeDialogueLayoutCHNRelated = NULL;
static DialogueLayoutRelatedCHNProc gameExeDialogueLayoutCHNRelatedReal = NULL;

typedef int(__cdecl* DrawSpriteCHNProc)(int textureId, float spriteX,
                                        float spriteY, float spriteWidth,
                                        float spriteHeight, float displayX,
                                        float displayY, int color, int opacity);
static DrawSpriteCHNProc gameExeDrawCHNSprite = NULL;
static DrawSpriteCHNProc gameExeDrawCHNSpriteReal = NULL;

typedef int(__cdecl* DrawSpriteMaskCHNProc)(__int64 a1, __int64 a2, float a3,
                                            float a4, float a5, float a6,
                                            float a7, float a8, float a9,
                                            float a10, float a11, float a12,
                                            int a13, int a14);
static DrawSpriteMaskCHNProc gameExeDrawMaskCHNSprite = NULL;
static DrawSpriteMaskCHNProc gameExeDrawMaskCHNSpriteReal = NULL;

typedef int(__cdecl* DrawSpriteMask2CHNProc)(__int64 a1, __int64 a2, float a3,
                                             float a4, float a5, float a6,
                                             float a7, float a8, float a9,
                                             float a10, int a11, float a12,
                                             int a13, int a14, int a15,
                                             int a16);
static DrawSpriteMask2CHNProc gameExeDrawMask2CHNSprite = NULL;
static DrawSpriteMask2CHNProc gameExeDrawMask2CHNSpriteReal = NULL;

typedef int(__cdecl* DrawSpriteMaskCHNInternalProc)(
    __int64 a1, Surface64** a2, __int64 a3, int a4, CVector4* arg20,
    CVector4* a9, CVector4* a7, float arg38, char arg40, ShaderInfo64* a5,
    __int16 arg50);
static DrawSpriteMaskCHNInternalProc gameExeDrawMaskCHNInternalSprite = NULL;
static DrawSpriteMaskCHNInternalProc gameExeDrawMaskCHNInternalSpriteReal =
    NULL;

typedef void(__cdecl* SetBacklogContentProc)();
static SetBacklogContentProc gameExeSetBacklogContent = NULL;
static SetBacklogContentProc gameExeSetBacklogContentReal = NULL;

static CHNDialoguePage_t* gameExeDialoguePages = NULL;
static int* gameExeNameTagOffset = NULL;
static char* tipContent = NULL;

static uint32_t* BacklogDispNamePosX = NULL;
static uint32_t* BacklogDispNamePosY = NULL;
static uint32_t* BacklogDispMax = NULL;
static uint32_t* dword_141BADF6C = NULL;
static uint64_t* qword_141BADF88 = NULL;
static uint32_t* dword_14020DB90 = NULL;
static uint32_t* dword_14020DB94 = NULL;
static uint8_t* byte_140719A10 = NULL;
static uint32_t* dword_1417ADF98 = NULL;

// HooksCHN.asm
extern "C" {
uintptr_t gameExeDialogueLayoutWidthLookup1Return = NULL;
uintptr_t gameExeDialogueLayoutWidthLookup2Return = NULL;
uintptr_t gameExeDialogueLayoutWidthLookup3Return = NULL;
int gameExeTipContentHeight = 0;
uintptr_t gameExeSetTipContentHeightReturn = NULL;
uintptr_t gameExeSetTipContentHeight2Return = NULL;
uintptr_t gameExeSetTipCountReturn = NULL;
uintptr_t gameExeSetTipCountReturn2 = NULL;
uintptr_t gameExeSetTipCountReturn3 = NULL;
uintptr_t BlueSkyPromptFixReturn = NULL;

void dialogueLayoutWidthLookup1Hook();
void dialogueLayoutWidthLookup2Hook();
void dialogueLayoutWidthLookup3Hook();
void setTipContentHeightHook();
void setTipContentHeightHook2();
void setTipCountHook();
void setTipCountHook2();
void setTipCountHook3();
void BlueSkyPromptFixHook();
}

namespace lb {
extern GameID currentGame;
extern bool UseNewTextSystem;

void semiTokeniseSc3String(char* sc3string, std::list<StringWord_t>& words,
                           int baseGlyphSize, int lineLength);
void processSc3TokenList(int xOffset, int yOffset, int lineLength,
                         std::list<StringWord_t>& words, int lineCount,
                         int color, int baseGlyphSize,
                         ProcessedSc3String_t* result, bool measureOnly,
                         float multiplier, int lastLinkNumber,
                         int curLinkNumber, int currentColor, int lineHeight,
                         const MultiplierData* mData);

static __int64 __fastcall ChatLayout2(char* a1, unsigned int a2,
                                      unsigned int a3);
static __int64 __fastcall drawSpriteMaskCHNHook(__int64 a1, __int64 a2,
                                                float a3, float a4, float a5,
                                                float a6, float a7, float a8,
                                                float a9, float a10, float a11,
                                                float a12, int a13, int a14);
static __int64 __fastcall drawSpriteMask2CHNHook(__int64 a1, __int64 a2,
                                                 float a3, float a4, float a5,
                                                 float a6, float a7, float a8,
                                                 float a9, float a10, int a11,
                                                 float a12, int a13, int a14,
                                                 int a15, int a16);

static MultiplierData multiplierCHN() {
  MultiplierData mData;
  mData.xOffset = 1.5f;
  mData.yOffset = 1.5f;
  return mData;
}

static void __cdecl chnDrawDialogueHook(int fontNumber, int pageNumber,
                                        uint32_t opacity, int xOffset,
                                        int yOffset) {
  CHNDialoguePage_t* page = &gameExeDialoguePages[pageNumber];

  float displayStartY = 0;
  for (int i = 0; i < page->pageLength; i++) {
    if (fontNumber == page->fontNumber[i]) {
      int glyphSize = page->glyphDisplayHeight[i];
      float displayStartX =
          (page->charDisplayX[i] + xOffset) * lb::COORDS_MULTIPLIER;
      uint32_t _opacity = (page->charDisplayOpacity[i] * opacity) >> 8;
      if (page->charOutlineColor[i] != -1) {
        {
          uint32_t currentChar =
              page->glyphCol[i] +
              page->glyphRow[i] * TextRendering::Get().GLYPHS_PER_ROW;
          const auto glyphInfo =
              TextRendering::Get()
                  .getFont(page->glyphDisplayHeight[i] * 1.5f, false)
                  ->getGlyphInfo(currentChar, FontType::Regular);
          displayStartY = (page->charDisplayY[i] + yOffset) * 1.5f;
          __int16 fontSize = page->glyphDisplayHeight[i] * 1.5f;
          float yOffset = -6.0f * fontSize / 48.0f;
          TextRendering::Get().replaceFontSurface(fontSize);

          if (displayStartY == 757.5f || displayStartY == 760.5f) {
            if (!GetFlag(801)) continue;
            displayStartX += *gameExeNameTagOffset * 0.75f;
          }
          if (glyphInfo->width && glyphInfo->rows)
            lb::drawSpriteCHNHook(
                TextRendering::Get().FONT_TEXTURE_ID, glyphInfo->x,
                glyphInfo->y, glyphInfo->width, glyphInfo->rows,
                round(displayStartX + glyphInfo->left + 2),
                round(yOffset + displayStartY + fontSize - glyphInfo->top + 2),
                page->charOutlineColor[i], _opacity);
        }
      }
      {
        auto glyphsPerRow = TextRendering::Get().GLYPHS_PER_ROW;
        wchar_t currentChar =
            page->glyphCol[i] + page->glyphRow[i] * glyphsPerRow;
        auto glyphInfo = TextRendering::Get()
                             .getFont(page->glyphDisplayHeight[i] * 1.5f, false)
                             ->getGlyphInfo(currentChar, FontType::Regular);
        displayStartY = (page->charDisplayY[i] + yOffset) * 1.5f;
        float xRatio = ((float)page->glyphDisplayWidth[i] /
                        (float)page->glyphOrigWidth[i]);
        TextRendering::Get().replaceFontSurface(page->glyphDisplayHeight[i] *
                                                1.5);
        __int16 fontSize = page->glyphDisplayHeight[i] * 1.5f;
        float yOffset = -6.0f * fontSize / 48.0f;
        if (glyphInfo->width && glyphInfo->rows)
          drawSpriteCHNHook(
              TextRendering::Get().FONT_TEXTURE_ID, glyphInfo->x, glyphInfo->y,
              glyphInfo->width, glyphInfo->rows,
              round(displayStartX + glyphInfo->left),
              round(yOffset + displayStartY + fontSize - glyphInfo->top),
              page->charColor[i], _opacity);
        page->field_20 = (displayStartX + glyphInfo->advance) / 1.5f;
      }
    }
  }
}

static void __cdecl chnDrawDialogueHook2(int fontNumber, int pageNumber,
                                         uint32_t opacity) {
  chnDrawDialogueHook(fontNumber, pageNumber, opacity, 0, 0);
}

static int __cdecl dialogueLayoutRelatedCHNHook(char* a1, unsigned int a2,
                                                int a3, char a4, uint32_t* a5) {
  tipContent = a1;
  if (a3 != 4) return gameExeDialogueLayoutCHNRelatedReal(a1, a2, a3, a4, a5);
  ProcessedSc3String_t str;

  std::list<StringWord_t> words;
  MultiplierData mData = multiplierCHN();

  semiTokeniseSc3String(tipContent, words, TIP_REIMPL_GLYPH_SIZE,
                        TIP_REIMPL_LINE_LENGTH);
  processSc3TokenList(0, 0, TIP_REIMPL_LINE_LENGTH, words, 255, 0,
                      TIP_REIMPL_GLYPH_SIZE, &str, false, COORDS_MULTIPLIER, -1,
                      NOT_A_LINK, 0, TIP_REIMPL_GLYPH_SIZE * 1.5f, &mData);

  gameExeTipContentHeight =
      (str.displayStartY[str.length - 1] + TIP_REIMPL_GLYPH_SIZE * 1.5f) /
      COORDS_MULTIPLIER;
  return 1;
}

static int __cdecl chnDrawTextHook(signed int textureId, int a2,
                                   signed int startY, unsigned int a4,
                                   uint8_t* sc3, signed int startX, int color,
                                   int height, int opacity) {
  if (a4 == 0x212 && color == 0x5C3AB4 && height == 0x14) {
    a2 += 26;
  }
  if (a4 == 0x10E && color == 0x5C3AB4 && height == 0x14) {
    a2 -= 17;
  }
  if (a2 == 0xC2 && a4 == 0x500 && color == 0x5C3AB4 && height == 0x14) {
    a2 += 17;
  }
  if (a2 == 0xC3 && a4 == 0x500 && color == 0x5C3AB4 && height == 0x14) {
    a2 += 17;
  }

  if (a4 == 0x500 && color == 0x5C3AB4 && height == 0x14) {
    a2 += 8;
  }

  if (a4 == 0x164 && color == 0x808080) {
    return 1;
  }

  if (a4 == 0x164) {
    if (startY == 0x96 || startY == 0x117 || startY == 0x198 ||
        startY == 0x21A) {
      char year[8];
      char month[4];
      char day[4];
      char date[20];
      auto sc31 = (char*)sc3;
      memcpy(year, sc31, 8);
      sc31 += 10;
      if (*(sc31 + 1) == 0x3F) *(sc31 + 1) = 0x01;
      memcpy(month, sc31, 4);
      sc31 += 6;
      if (*(sc31 + 1) == 0x3F) *(sc31 + 1) = 0x01;
      memcpy(day, sc31, 4);
      memcpy(date, month, 4);
      date[4] = 0x80;
      date[5] = 0x40;
      memcpy(date + 6, day, 4);
      date[10] = 0x80;
      date[11] = 0x40;
      memcpy(date + 12, year, 8);
      memcpy(sc3, date, 20);
    }
  }

  if (TextRendering::Get().enabled) {
    if (a4 == 0x104 && height == 0x18) {
      a4 *= 1.33;
      height *= 1.33;
    }
    int width = a4 * 1.5 + 1;
    while (a4 != 0 && width > a4 * 1.5 && height > 0) {
      width = ChatLayout2((char*)sc3, 0, height * 1.5);
      if (width > a4 * 1.5) height--;
    }
    std::list<StringWord_t> words;

    semiTokeniseSc3String((char*)sc3, words, height * 1.5, a4 * 1.5);
    const int glyphSize = height * 1.5;

    ProcessedSc3String_t str;
    MultiplierData mData = multiplierCHN();
    mData.displayYOffset = -6.0f * glyphSize / 48.0f;
    if (a4 == 0) a4 = 10000;

    processSc3TokenList(a2, startY, a4 * 2.5f, words, 1, color, glyphSize, &str,
                        false, COORDS_MULTIPLIER, 0, 0, color, glyphSize,
                        &mData);

    TextRendering::Get().replaceFontSurface(glyphSize);

    for (int i = 0; i < str.length; i++) {
      int curColor = str.color[i];
      auto glyphInfo = TextRendering::Get()
                           .getFont(glyphSize, false)
                           ->getGlyphInfo(str.glyph[i], Regular);
      if (str.textureWidth[i] > 0 && str.textureHeight[i] > 0) {
        drawSpriteCHNHook(TextRendering::Get().FONT_TEXTURE_ID,
                          str.textureStartX[i], str.textureStartY[i],
                          str.textureWidth[i], str.textureHeight[i],
                          str.displayStartX[i],
                          str.displayStartY[i] + glyphSize - glyphInfo->top,
                          curColor, opacity);
      }
    }
  } else {
    chnDrawTextReal(textureId, a2, startY, a4, sc3, startX, color, height,
                    opacity);
  }
  return 1;
}

static int __cdecl chnDrawTipMessageHook(int textureId, int a2, int a3,
                                         char* sc3String, int unused2,
                                         int color, int unused,
                                         uint32_t opacity) {
  if (!TextRendering::Get().enabled) {
    return chnDrawTipMessageReal(textureId, a2, a3, sc3String, unused2, color,
                                 35, opacity);
  } else {
    return chnDrawTextHook(TextRendering::Get().FONT_TEXTURE_ID, a2, a3, 0,
                           (uint8_t*)sc3String, a2, color, 21, opacity);
  }
}

static void __fastcall sub_140045C30(__int64 a1, float a2, float a3, float a4,
                                     char* a5, unsigned int a6, unsigned int a7,
                                     float a8, float a9, unsigned int a11) {
  ProcessedSc3String_t str;
  std::list<StringWord_t> words;
  MultiplierData mData = multiplierCHN();
  if (a7 == 0x808080 && a8 == 18) return;
  a11 *= 1.75;
  float glyphSize = a8 * 1.5;

  semiTokeniseSc3String(a5, words, glyphSize, a4 * 1.5);
  processSc3TokenList(a2, a3, a4 * 1.5, words, 255, a7, glyphSize, &str, false,
                      COORDS_MULTIPLIER, -1, NOT_A_LINK, a7, a9 * 1.25f,
                      &mData);

  TextRendering::Get().replaceFontSurface(glyphSize);

  for (int i = 0; i < str.length; i++) {
    int curColor = str.color[i];
    auto glyphInfo = TextRendering::Get()
                         .getFont(glyphSize, false)
                         ->getGlyphInfo(str.glyph[i], Regular);

    if (str.textureWidth[i] > 0 && str.textureHeight[i] > 0)

      drawSpriteCHNHook(
          TextRendering::Get().FONT_TEXTURE_ID, str.textureStartX[i],
          str.textureStartY[i], str.textureWidth[i], str.textureHeight[i],
          str.displayStartX[i],
          str.displayStartY[i] + glyphSize - glyphInfo->top, curColor, a11 / 2);
  }
}

static __int64 __fastcall ChatLayout(unsigned int a1, char* a2,
                                     unsigned int a3) {
  ProcessedSc3String_t str;
  std::list<StringWord_t> words;
  MultiplierData mData = multiplierCHN();
  float glyphSize = a3 * 1.5;

  semiTokeniseSc3String(a2, words, glyphSize, a1 * 1.5f);

  processSc3TokenList(0, 0, a1 * 1.5f, words, 255, 20, glyphSize, &str, false,
                      COORDS_MULTIPLIER, -1, NOT_A_LINK, glyphSize, 25, &mData);

  return str.lines == 0 ? 1 : str.lines;
}

static __int64 __fastcall ChatLayout2(char* a1, unsigned int a2,
                                      unsigned int a3) {
  unsigned int v3;        // ebp
  char* v5;               // r9
  unsigned int v6;        // ebx
  unsigned int v7;        // edi
  char v8;                // al
  char v9;                // cl
  int v10;                // eax
  __int64 v11;            // rcx
  ScriptThreadState v13;  // [rsp+20h] [rbp-188h] BYREF
  char v14[8];            // [rsp+180h] [rbp-28h] BYREF
  if (TextRendering::Get().fontData.find(a3) ==
      TextRendering::Get().fontData.end())
    TextRendering::Get().buildFont(a3, true);

  v3 = 0xFF;
  v5 = a1;
  if (a2) v3 = a2;
  v6 = 0;
  v7 = 0;
  if (*a1 == -1) {
    return 0i64;
  }
  while (v7 <= v3) {
    v8 = *v5;
    if (*v5 < 0) {
      v9 = *v5;
      v10 = (unsigned __int8)v5[1];
      v5 += 2;
      v11 = v10 + ((unsigned __int8)(v9 & 0x7F) << 8);

      v6 += TextRendering::Get().fontData[a3].glyphData.glyphMap[v11].advance;
      ++v7;

      goto LABEL_14;
    }
    if (v8 == 4) {
      v13.pc = reinterpret_cast<uint8_t*>(v5) + 1;
      gameExeSc3Eval(&v13, (int*)v14);
      v5 = (char*)v13.pc;
    LABEL_14:
      v8 = *v5;
    }
    if (v8 == -1) {
      return v6;
    }
  }
  return v6;
}

static void drawTipContentCHNHook(__int64 textureId, __int64 maskId,
                                  __int64 startX, int startY, int maskStartY,
                                  int maskHeight, int a7, int color,
                                  int shadowColor, int opacity) {
  ProcessedSc3String_t str;

  startX = 540;

  std::list<StringWord_t> words;
  MultiplierData mData = multiplierCHN();

  semiTokeniseSc3String(tipContent, words, TIP_REIMPL_GLYPH_SIZE,
                        TIP_REIMPL_LINE_LENGTH);
  processSc3TokenList(startX, startY, TIP_REIMPL_LINE_LENGTH, words, 255, color,
                      TIP_REIMPL_GLYPH_SIZE, &str, false, COORDS_MULTIPLIER, -1,
                      NOT_A_LINK, color, TIP_REIMPL_GLYPH_SIZE * 1.5f, &mData);
  TextRendering::Get().replaceFontSurface(TIP_REIMPL_GLYPH_SIZE);

  auto fontData = TextRendering::Get().getFont(TIP_REIMPL_GLYPH_SIZE, false);
  maskHeight *= 1.5f;
  for (int i = 0; i < str.length; i++) {
    auto glyphInfo = fontData->getGlyphInfo(str.glyph[i], FontType::Regular);

    drawSpriteMaskCHNHook(
        TextRendering::Get().OUTLINE_TEXTURE_ID, maskId, str.textureStartX[i],
        str.textureStartY[i], str.textureWidth[i], str.textureHeight[i],
        str.displayStartX[i],
        str.displayStartY[i] + TIP_REIMPL_GLYPH_SIZE - glyphInfo->top,
        str.displayStartX[i],
        ((float)str.displayStartY[i] + TIP_REIMPL_GLYPH_SIZE - glyphInfo->top +
         ((float)0 * COORDS_MULTIPLIER)),
        str.displayEndX[i],
        ((float)str.displayEndY[i] + TIP_REIMPL_GLYPH_SIZE - glyphInfo->top +
         ((float)0 * COORDS_MULTIPLIER)),
        0x0, opacity);
    drawSpriteMaskCHNHook(
        TextRendering::Get().FONT_TEXTURE_ID, maskId, str.textureStartX[i],
        str.textureStartY[i], str.textureWidth[i], str.textureHeight[i],
        str.displayStartX[i],
        str.displayStartY[i] + TIP_REIMPL_GLYPH_SIZE - glyphInfo->top,
        str.displayStartX[i],
        ((float)str.displayStartY[i] + TIP_REIMPL_GLYPH_SIZE - glyphInfo->top +
         ((float)0 * COORDS_MULTIPLIER)),
        str.displayEndX[i],
        ((float)str.displayEndY[i] + TIP_REIMPL_GLYPH_SIZE - glyphInfo->top +
         ((float)0 * COORDS_MULTIPLIER)),
        0xFFFFFFFF, opacity);
  }
}

int drawSpriteCHNHook(int textureId, float spriteX, float spriteY,
                      float spriteWidth, float spriteHeight, float displayX,
                      float displayY, int color, int opacity) {
  if (textureId == 157 && spriteY == 1272.0 && spriteX == 442.0) {
    displayX += 36;
  }
  const int promptOffset = 100;

  if (textureId == 80 && displayX == 1651 && displayY == 988 &&
      spriteHeight == 42 && spriteWidth == 42) {
    displayX += promptOffset;
  }

  else if (textureId == 80 && displayX == 1703 && displayY == 988 &&
           spriteHeight == 42 && spriteWidth == 42) {
    displayX += promptOffset;
  }

  else if (textureId == 80 && displayX == 1755 && displayY == 988 &&
           spriteHeight == 42 && spriteWidth == 42) {
    displayX += promptOffset;
  }
  if (textureId == 80 && (spriteY == 1640 || spriteY == 1936)) {
    return gameExeDrawCHNSpriteReal(textureId, spriteX, spriteY + 4,
                                    spriteWidth, spriteHeight - 9, displayX,
                                    displayY + 9, color, opacity);
  }

  auto ret = gameExeDrawCHNSpriteReal(textureId, spriteX, spriteY, spriteWidth,
                                      spriteHeight, displayX, displayY, color,
                                      opacity);

  return ret;
}

static void drawSpriteMaskCHNInternalHook(__int64 a1, Surface64** a2,
                                          __int64 a3, int a4, CVector4* a5,
                                          CVector4* a6, CVector4* a7, float a8,
                                          char a9, ShaderInfo64* a10,
                                          __int16 a11) {
  if (a2[0] == lb::SurfaceWrapper::ptr(surfaceArray, 91)) {
    a2[0] = (Surface64*)lb::SurfaceWrapper::ptr(surfaceArray, 400);
  }

  if (a2[0] == lb::SurfaceWrapper::ptr(surfaceArray, 0x99) && GetFlag(801)) {
    if (a5->x == 93.0f && a5->z == 42.0f && a5->w == 36.0f) {
      a5->y -= 65.0f;
    }
  }

  gameExeDrawMaskCHNInternalSpriteReal(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10,
                                       a11);
}

static __int64 __fastcall drawSpriteMask2CHNHook(__int64 a1, __int64 a2,
                                                 float a3, float a4, float a5,
                                                 float a6, float a7, float a8,
                                                 float a9, float a10, int a11,
                                                 float a12, int a13, int a14,
                                                 int a15, int a16) {
  auto ret = gameExeDrawMask2CHNSpriteReal(a1, a2, a3, a4, a5, a6, a7, a8, a9,
                                           a10, a11, a12, a13, a14, a15, a16);

  return ret;
}

static __int64 __fastcall drawSpriteMaskCHNHook(__int64 a1, __int64 a2,
                                                float a3, float a4, float a5,
                                                float a6, float a7, float a8,
                                                float a9, float a10, float a11,
                                                float a12, int a13, int a14) {
  auto ret = gameExeDrawMaskCHNSpriteReal(a1, a2, a3, a4, a5, a6, a7, a8, a9,
                                          a10, a11, a12, a13, a14);

  return ret;
}

static const uint16_t BACKLOG_NAME_START = 0x8001;
static const uint16_t BACKLOG_NAME_END = 0x8002;
static const uint16_t BACKLOG_RUBY_START = 0x800A;
static const uint16_t BACKLOG_RUBY_END = 0x800B;

static void setBacklogContentCHN() {
  gameExeSetBacklogContentReal();
  if (!GetFlag(801)) return;

  int voicedCount = 0;

  for (int i = 0; i < *BacklogLineBufUse; i++) {
    if (BacklogText[BacklogLineBufSize[BacklogDispLinePos[i]]] ==
        BACKLOG_NAME_START) {
      *BacklogDispMax += 45;
      voicedCount++;
    }

    BacklogDispLinePosY[i] += 45 * voicedCount;
  }

  *BacklogDispPos = std::max<uint32_t>(*BacklogDispMax, 506) - 506;
}

static void __fastcall sub_1400443B0(__int64 a1, __int64 a2, __int64 a3, int a4,
                                     int a5, int a6, int a7) {
  const int BACKLOG_START_X = 150;
  const int BACKLOG_START_Y = 94;
  const int LINE_HEIGHT_OFFSET = 31;
  const int SHADOW_OFFSET = 1;
  const int VERTICAL_OFFSET = -6;
  const float SCALE_FACTOR = 1.5f;
  const int MAX_TEXT_INDEX = 49999;

  uint32_t lineCount = *BacklogLineBufUse;
  int v53 = 0;  // Render state flag

  // Render name tags
  if (GetFlag(801)) {
    for (uint32_t i = 0; i < lineCount; i++) {
      int lineIndex = BacklogDispLinePos[i];
      int textStart = BacklogLineBufSize[lineIndex];

      if (BacklogText[textStart] == BACKLOG_NAME_START) {
        int baseY = BacklogDispLinePosY[i] + BACKLOG_START_Y - *BacklogDispPos -
                    LINE_HEIGHT_OFFSET;
        int xPos = BACKLOG_START_X;

        BacklogDispNamePosX[i] = BACKLOG_START_X;
        BacklogDispNamePosY[i] =
            baseY + BacklogTextPos[(textStart + 1) * 2 + 1];

        // Render each character in the line
        for (uint32_t charIndex = textStart + 1;
             (short)BacklogText[charIndex] > 0; charIndex++) {
          uint16_t charCode = BacklogText[charIndex];
          // The original Y position is only offset if there's ruby text under it
          int charY = baseY;

          // CORRECTED: Use charIndex for size calculation
          float fontSize =
              BacklogTextSize[4 * charIndex + 3] * SCALE_FACTOR * 1.2f;

          // Skip rendering if font size is invalid
          if (fontSize <= 0.0f) continue;

          TextRendering::Get().replaceFontSurface(fontSize);
          auto* glyph = TextRendering::Get()
                            .getFont(fontSize, true)
                            ->getGlyphInfo(charCode, Regular);

          // Shadow pass
          drawSpriteMask2CHNHook(
              glyph->x,
              4 * charIndex,  // CORRECTED: Consistent index
              glyph->x, glyph->y, (float)glyph->width, (float)glyph->rows,
              xPos + SHADOW_OFFSET * 2 + glyph->left,
              VERTICAL_OFFSET + charY * SCALE_FACTOR + SHADOW_OFFSET * 2 -
                  glyph->top + fontSize,
              xPos + SHADOW_OFFSET * 2 + glyph->left + glyph->width,
              VERTICAL_OFFSET + charY * SCALE_FACTOR + SHADOW_OFFSET * 2 -
                  glyph->top + glyph->rows + fontSize,
              1947.0f, 32.0f, 6.0f, v53, 0x808080, a7);

          // Main text pass
          drawSpriteMask2CHNHook(
              glyph->x,
              4 * charIndex,  // CORRECTED: Consistent index
              glyph->x, glyph->y, (float)glyph->width, (float)glyph->rows,
              xPos + glyph->left,
              VERTICAL_OFFSET + charY * SCALE_FACTOR - glyph->top + fontSize,
              xPos + glyph->left + glyph->width,
              VERTICAL_OFFSET + charY * SCALE_FACTOR - glyph->top +
                  glyph->rows + fontSize,
              1947.0f, 24.0f, 6.0f, v53, 0, a7);

          xPos += glyph->advance;
        }
      }
    }
  }

  // Main backlog rendering
  if (lineCount > 0) {
    int v57 = 0;  // Line iterator
    for (uint32_t lineIdx = 0; lineIdx < lineCount; lineIdx++) {
      int textStart = BacklogLineBufSize[BacklogDispLinePos[lineIdx]];
      int textEnd = BacklogLineBufEndp[BacklogDispLinePos[lineIdx]];
      int baseY =
          BacklogDispLinePosY[lineIdx] - *BacklogDispPos + BACKLOG_START_Y;
      int lineHeight = BacklogDispLineSize[lineIdx];

      int xPos = BACKLOG_START_X;

      if (baseY + lineHeight > 46 && baseY < 646) {
        xPos = BACKLOG_START_X;
        bool isNameTag = false;
        bool isRuby = false;
        int rubyOffsetX = 0;
        int charIndex = textStart;

        // Keep value between loops to detect newline
        int charY = -1;

        // Render line characters
        for (int charsProcessed = 0; charsProcessed < textEnd; charsProcessed++,
                 charIndex = (charIndex == MAX_TEXT_INDEX) ? 0
                                                           : charIndex + 1) {
          uint16_t charCode = BacklogText[charIndex];

          if (!isNameTag && (short)charCode >= 0) {
            // Calculate character position
            // CORRECTED: Use charIndex for size calculation
            float fontSize =
                BacklogTextSize[4 * charIndex + 3] * SCALE_FACTOR * 0.95f;

            // Skip rendering if font size is invalid
            if (fontSize <= 0.0f) continue;

            const int gameX = BacklogTextPos[charIndex * 2] * SCALE_FACTOR;
            const int glyphY = baseY + BacklogTextPos[charIndex * 2 + 1];
            if (!isRuby) {
              // Reset position
              if (charY != glyphY) xPos = BACKLOG_START_X;
              charY = glyphY;
              rubyOffsetX = xPos - gameX;
            }
            // Ruby keeps its original position relative to the text under it
            const int glyphX = isRuby ? gameX + rubyOffsetX : xPos;

            TextRendering::Get().replaceFontSurface(fontSize);
            auto* glyph = TextRendering::Get()
                              .getFont(fontSize, true)
                              ->getGlyphInfo(charCode, Regular);

            // Determine character color
            uint8_t colorIndex = byte_140719A10[charIndex + 52400];
            uint32_t shadowColor = dword_14020DB94[2 * colorIndex];
            uint32_t mainColor = dword_14020DB90[2 * colorIndex];

            // Shadow pass
            drawSpriteMask2CHNHook(
                glyph->x,
                4 * charIndex,  // CORRECTED: Consistent index
                glyph->x, glyph->y, (float)glyph->width, (float)glyph->rows,
                glyphX + SHADOW_OFFSET * 2 + glyph->left,
                VERTICAL_OFFSET + glyphY * SCALE_FACTOR + SHADOW_OFFSET * 2 -
                    glyph->top + fontSize,
                glyphX + SHADOW_OFFSET * 2 + glyph->left + glyph->width,
                VERTICAL_OFFSET + glyphY * SCALE_FACTOR + SHADOW_OFFSET * 2 -
                    glyph->top + glyph->rows + fontSize,
                1947.0f, 0.0f, 6.0f, v53, shadowColor, a7);

            // Main text pass
            drawSpriteMask2CHNHook(
                glyph->x,
                4 * charIndex,  // CORRECTED: Consistent index
                glyph->x, glyph->y, (float)glyph->width, (float)glyph->rows,
                glyphX + glyph->left,
                VERTICAL_OFFSET + glyphY * SCALE_FACTOR - glyph->top + fontSize,
                glyphX + glyph->left + glyph->width,
                VERTICAL_OFFSET + glyphY * SCALE_FACTOR - glyph->top +
                    glyph->rows + fontSize,
                1947.0f, 0.0f, 6.0f, v53, mainColor, a7);

            if (!isRuby) xPos += glyph->advance;
          } else {
            if (charCode == BACKLOG_NAME_START)
              isNameTag = true;
            else if (charCode == BACKLOG_NAME_END)
              isNameTag = false;
            else if (charCode == BACKLOG_RUBY_START)
              isRuby = true;
            else if (charCode == BACKLOG_RUBY_END)
              isRuby = false;
          }
        }
      }

      // Store rendering bounds
      BacklogDispCurPosSX[lineIdx] = BACKLOG_START_X;
      BacklogDispCurPosSY[lineIdx] = baseY * SCALE_FACTOR + 300;
      BacklogDispCurPosEX[lineIdx] = xPos;
      BacklogDispCurPosEY[lineIdx] = (baseY + lineHeight) * SCALE_FACTOR + 300;
    }

    // Create line selection indicators
    uint32_t selectorCount = *dword_141BADF6C;
    for (uint32_t lineIdx = 0; lineIdx < lineCount; lineIdx++) {
      int baseY =
          BacklogDispLinePosY[lineIdx] - *BacklogDispPos + BACKLOG_START_Y;
      int textStart = BacklogLineBufSize[BacklogDispLinePos[lineIdx]];

      if (baseY + BacklogDispLineSize[lineIdx] > 46 && baseY < 646) {
        if (BacklogText[textStart] == BACKLOG_NAME_START) {
          while (BacklogText[textStart++] != BACKLOG_NAME_END);
        }
        while ((short)BacklogText[textStart] < 0) textStart++;

        // CORRECTED: Use textStart for size calculation
        float fontSize = BacklogTextSize[4 * textStart + 3] * SCALE_FACTOR;
        int charY = baseY + BacklogTextPos[textStart * 2 + 1];

        if (charY > 78 && selectorCount < *dword_1417ADF98 && fontSize > 0) {
          CVector4 indicatorPos;
          indicatorPos.x = (BacklogTextPos[textStart * 2] + 100) * SCALE_FACTOR;
          indicatorPos.y = charY * SCALE_FACTOR;
          indicatorPos.z = 1500.0f;
          indicatorPos.w = fontSize;

          uint32_t idx = selectorCount++;
          *dword_141BADF6C = selectorCount;

          __int64 recordIndex = 9 * idx;
          *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 12) = 0;
          *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 8) = lineIdx;
          *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 4) = 20;
          *(uint8_t*)(*qword_141BADF88 + 8 * recordIndex) = 1;
          *(CVector4*)(*qword_141BADF88 + 72 * idx + 24) = indicatorPos;
        }
      }
    }
  }
}

static void HookBacklog() {
  auto baseAddress = (uintptr_t)GetModuleHandle(0);
  uintptr_t ptr = sigScan("game", "BacklogDispLinePos");
  BacklogDispLinePos = (int*)(ptr + baseAddress);
  BacklogLineBufSize = (int*)(sigScan("game", "BacklogLineBufp") + baseAddress);
  BacklogTextPos = (int16_t*)(sigScan("game", "BacklogTextPos") + baseAddress);
  BacklogLineBufUse =
      (int*)(sigScan("game", "BacklogLineBufUse") + baseAddress);
  BacklogText = (uint16_t*)(sigScan("game", "BacklogText") + baseAddress);
  BacklogDispCurPosSX =
      (int*)(sigScan("game", "BacklogDispCurPosSX") + baseAddress);
  BacklogDispCurPosEY =
      (int*)(sigScan("game", "BacklogDispCurPosEY") + baseAddress);
  BacklogLineBufStartp = (int*)sigScan("game", "BacklogLineBufStartp");
  BacklogTextSize =
      (unsigned char*)(sigScan("game", "BacklogTextSize") + baseAddress);
  BacklogLineBufEndp =
      (int*)(sigScan("game", "BacklogLineBufEndp") + baseAddress);
  BacklogBufStartp = (int*)sigScan("game", "BacklogBufStartp");
  MesFontColor = (int*)sigScan("game", "MesFontColor");
  BacklogBufUse = (int*)sigScan("game", "BacklogBufUse");
  BacklogDispCurPosEX =
      (int*)(sigScan("game", "BacklogDispCurPosEX") + baseAddress);
  BacklogDispLineSize =
      (int*)(sigScan("game", "BacklogDispLineSize") + baseAddress);
  BacklogDispPos = (int*)(sigScan("game", "BacklogDispPos") + baseAddress);
  dword_948628 = (int*)sigScan("game", "dword_948628");
  BacklogTextCo = (uint8_t*)sigScan("game", "BacklogTextCo");
  BacklogDispLinePosY =
      (int*)(sigScan("game", "BacklogDispLinePosY") + baseAddress);
  BacklogDispNamePosX =
      (uint32_t*)(sigScan("game", "BacklogUnknownPtr1") + baseAddress);
  BacklogDispNamePosY =
      (uint32_t*)(sigScan("game", "BacklogUnknownPtr2") + baseAddress);
  dword_141BADF6C =
      (uint32_t*)(sigScan("game", "BacklogUnknownPtr3") + baseAddress);
  qword_141BADF88 =
      (uint64_t*)(sigScan("game", "BacklogUnknownPtr4") + baseAddress);
  dword_14020DB90 =
      (uint32_t*)(sigScan("game", "BacklogUnknownPtr5") + baseAddress);
  byte_140719A10 =
      (uint8_t*)(sigScan("game", "BacklogUnknownPtr6") + baseAddress);
  dword_14020DB94 =
      (uint32_t*)(sigScan("game", "BacklogUnknownPtr7") + baseAddress);
  dword_1417ADF98 =
      (uint32_t*)(sigScan("game", "BacklogUnknownPtr8") + baseAddress);

  BacklogDispMax = (uint32_t*)(sigScan("game", "BacklogDispMax") + baseAddress);

  BacklogDispCurPosSY =
      (int*)(sigScan("game", "BacklogDispCurPosSY") + baseAddress);

  gameExeNameTagOffset = (int*)(sigScan("game", "NameTagOffset") + baseAddress);
}

void gameTextInit() {
  currentGame = CHN;
  SurfaceWrapper::game = CHN;
  if (config["patch"].count("useNewTextSystem") == 1)
    UseNewTextSystem = config["patch"]["useNewTextSystem"].get<bool>();

  uintptr_t baseAddress = (uintptr_t)GetModuleHandle(0);
  uint8_t* gameExeGlyphWidthsFont1 =
      (uint8_t*)sigScan("game", "useOfGlyphWidthsFont1");
  uint8_t* gameExeGlyphWidthsFont2 =
      (uint8_t*)sigScan("game", "useOfGlyphWidthsFont2");
  gameExeColors = (int*)(sigScan("game", "useOfColors") + baseAddress);

  uintptr_t dummy;
  scanCreateEnableHook("game", "rnDrawText", (uintptr_t*)&chnDrawText,
                       (LPVOID)chnDrawTextHook, (LPVOID*)&chnDrawTextReal);
  scanCreateEnableHook("game", "drawSprite", (uintptr_t*)&gameExeDrawCHNSprite,
                       (LPVOID)drawSpriteCHNHook,
                       (LPVOID*)&gameExeDrawCHNSpriteReal);
  scanCreateEnableHook("game", "chnDrawText4", (uintptr_t*)&dummy,
                       (LPVOID)sub_140045C30, NULL);
  scanCreateEnableHook(
      "game", "chnDrawText5", (uintptr_t*)&gameExeDrawMaskCHNSprite,
      (LPVOID)drawSpriteMaskCHNHook, (LPVOID*)&gameExeDrawMaskCHNSpriteReal);
  scanCreateEnableHook(
      "game", "chnDrawTextMask2", (uintptr_t*)&gameExeDrawMask2CHNSprite,
      (LPVOID)drawSpriteMask2CHNHook, (LPVOID*)&gameExeDrawMask2CHNSpriteReal);
  scanCreateEnableHook("game", "chnDrawMaskInternal",
                       (uintptr_t*)&gameExeDrawMaskCHNInternalSprite,
                       (LPVOID)drawSpriteMaskCHNInternalHook,
                       (LPVOID*)&gameExeDrawMaskCHNInternalSpriteReal);
  scanCreateEnableHook(
      "game", "drawObtainedTipMessage", (uintptr_t*)&chnDrawTipMessage,
      (LPVOID)chnDrawTipMessageHook, (LPVOID*)&chnDrawTipMessageReal);

  int* saveMenuGuideButtons =
      (int*)(sigScan("game", "SaveMenuGuideButton") + baseAddress);
  static const int buttonIds[] = {107, 10010, 109, 10020, 71,
                                  59,  10100, 105, 10000, 255};
  memcpy_perms(&saveMenuGuideButtons[19 * 20], buttonIds, sizeof(buttonIds));

  HookBacklog();

  gameExeDialoguePages =
      (CHNDialoguePage_t*)sigScan("game", "useOfDialoguePages");
  scanCreateEnableHook("game", "drawDialogue", (uintptr_t*)&gameExeDrawDialogue,
                       (LPVOID)chnDrawDialogueHook,
                       (LPVOID*)&gameExeDrawDialogueReal);
  scanCreateEnableHook(
      "game", "drawDialogue2", (uintptr_t*)&gameExeDrawDialogue2,
      (LPVOID)chnDrawDialogueHook2, (LPVOID*)&gameExeDrawDialogue2Real);
  scanCreateEnableHook("game", "drawBacklogContent", (uintptr_t*)&dummy,
                       (LPVOID)sub_1400443B0, NULL);
  scanCreateEnableHook(
      "game", "setBacklogContent", (uintptr_t*)&gameExeSetBacklogContent,
      (LPVOID)setBacklogContentCHN, (LPVOID*)&gameExeSetBacklogContentReal);
  scanCreateEnableHook("game", "dialogueLayoutRelated",
                       (uintptr_t*)&gameExeDialogueLayoutCHNRelated,
                       (LPVOID)dialogueLayoutRelatedCHNHook,
                       (LPVOID*)&gameExeDialogueLayoutCHNRelatedReal);
  scanCreateEnableHook("game", "drawTipContent", (uintptr_t*)&dummy,
                       (LPVOID)drawTipContentCHNHook, NULL);

  uintptr_t skipCHNFixOffset = sigScan("game", "SkipCHNFixOffset");
  uintptr_t skipCHNFixJump = sigScan("game", "SkipCHNFixJump");
  write_perms<int>((int*)(skipCHNFixJump + 1),
                   skipCHNFixOffset - skipCHNFixJump - 5);

  const json& signatures = config["gamedef"]["signatures"]["game"];
  uintptr_t lookup;
  scanCreateEnableHook("game", "dialogueLayoutWidthLookup1", &lookup,
                       dialogueLayoutWidthLookup1Hook, NULL);
  gameExeDialogueLayoutWidthLookup1Return =
      lookup + signatures["dialogueLayoutWidthLookup1"]["return"].get<int>();
  scanCreateEnableHook("game", "dialogueLayoutWidthLookup2", &lookup,
                       dialogueLayoutWidthLookup2Hook, NULL);
  gameExeDialogueLayoutWidthLookup2Return =
      lookup + signatures["dialogueLayoutWidthLookup2"]["return"].get<int>();
  scanCreateEnableHook("game", "dialogueLayoutWidthLookup3", &lookup,
                       dialogueLayoutWidthLookup3Hook, NULL);
  gameExeDialogueLayoutWidthLookup3Return =
      lookup + signatures["dialogueLayoutWidthLookup3"]["return"].get<int>();
  scanCreateEnableHook("game", "dialogueLayoutWidthLookup4", (uintptr_t*)&dummy,
                       (LPVOID)ChatLayout, NULL);
  scanCreateEnableHook("game", "dialogueLayoutWidthLookup5", (uintptr_t*)&dummy,
                       (LPVOID)ChatLayout2, NULL);

  scanCreateEnableHook("game", "setTipHeight", (uintptr_t*)&dummy,
                       (LPVOID)setTipContentHeightHook,
                       (LPVOID*)&gameExeSetTipContentHeightReturn);
  scanCreateEnableHook("game", "setTipHeight2", (uintptr_t*)&dummy,
                       (LPVOID)setTipContentHeightHook2,
                       (LPVOID*)&gameExeSetTipContentHeight2Return);
  scanCreateEnableHook("game", "TipsCountOffset3", (uintptr_t*)&dummy,
                       (LPVOID)setTipCountHook,
                       (LPVOID*)&gameExeSetTipCountReturn);
  scanCreateEnableHook("game", "TipsCountOffset4", (uintptr_t*)&dummy,
                       (LPVOID)setTipCountHook2,
                       (LPVOID*)&gameExeSetTipCountReturn2);
  scanCreateEnableHook("game", "TipsCountOffset5", (uintptr_t*)&dummy,
                       (LPVOID)setTipCountHook3,
                       (LPVOID*)&gameExeSetTipCountReturn3);
  scanCreateEnableHook("game", "BlueSkyPromptFix", (uintptr_t*)&dummy,
                       (LPVOID)BlueSkyPromptFixHook,
                       (LPVOID*)&BlueSkyPromptFixReturn);

  TextRendering::Get().Init(gameExeGlyphWidthsFont1, gameExeGlyphWidthsFont2,
                            EN);
}
}  // namespace lb
