#ifndef __GAMETEXT_H__
#define __GAMETEXT_H__

#include <cstdint>
#include "LanguageBarrier.h"

#ifndef GAMETEXT_H_IMPORT
#define GAMETEXT_H_IMPORT extern
#endif

namespace lb {
LB_GLOBAL uint8_t FIRST_FONT_ID;
LB_GLOBAL float COORDS_MULTIPLIER;
LB_GLOBAL float FONT_X_OFFSET;
LB_GLOBAL float FONT_Y_OFFSET;
LB_GLOBAL uint8_t FONT_CELL_WIDTH;
LB_GLOBAL uint8_t FONT_CELL_HEIGHT;

LB_GLOBAL uint8_t FONT_ROW_LENGTH;
static const uint16_t TOTAL_NUM_FONT_CELLS = 8000;
LB_GLOBAL uint16_t GLYPH_RANGE_FULLWIDTH_START;
// TODO: make this JSON-configurable in some manner
static const uint16_t MAX_PROCESSED_STRING_LENGTH = 4000;
LB_GLOBAL uint16_t DEFAULT_LINE_LENGTH;
LB_GLOBAL uint16_t DEFAULT_MAX_CHARACTERS;
LB_GLOBAL float SGHD_LINK_UNDERLINE_GLYPH_X;
LB_GLOBAL float SGHD_LINK_UNDERLINE_GLYPH_Y;
// Careful: this also messes with the speaker markers (for spoken lines) and
// highlight in the backlog
// Taken care of with ccBacklogNamePosAdjustHook
LB_GLOBAL int DIALOGUE_REDESIGN_YOFFSET_SHIFT;
LB_GLOBAL int DIALOGUE_REDESIGN_LINEHEIGHT_SHIFT;
LB_GLOBAL bool HAS_BACKLOG_UNDERLINE;
LB_GLOBAL int8_t BACKLOG_HIGHLIGHT_DEFAULT_HEIGHT;
LB_GLOBAL int8_t BACKLOG_HIGHLIGHT_HEIGHT_SHIFT;
LB_GLOBAL float OUTLINE_PADDING;
LB_GLOBAL uint8_t OUTLINE_CELL_WIDTH;
LB_GLOBAL uint8_t OUTLINE_CELL_HEIGHT;
// arbitrarily chosen; I hope the game doesn't try to use this
LB_GLOBAL uint16_t OUTLINE_TEXTURE_ID;
static const int LINECOUNT_DISABLE_OR_ERROR = 0xFF;
static const uint8_t NOT_A_LINK = 0xFF;
LB_GLOBAL int SGHD_PHONE_X_PADDING;
LB_GLOBAL uint16_t GLYPH_ID_FULLWIDTH_SPACE;
LB_GLOBAL uint16_t GLYPH_ID_HALFWIDTH_SPACE;
LB_GLOBAL uint16_t GLYPH_ID_DOT;

LB_GLOBAL bool HAS_DOUBLE_GET_SC3_STRING_DISPLAY_WIDTH;
LB_GLOBAL bool HAS_DRAW_PHONE_TEXT;
LB_GLOBAL bool HAS_SGHD_PHONE;
LB_GLOBAL bool HAS_GET_SC3_STRING_LINE_COUNT;
LB_GLOBAL bool HAS_RINE;
LB_GLOBAL bool RINE_BLACK_NAMES;
LB_GLOBAL bool NEEDS_CLEARLIST_TEXT_POSITION_ADJUST;
LB_GLOBAL bool NEEDS_CC_BACKLOG_NAME_POS_ADJUST;
LB_GLOBAL bool IMPROVE_DIALOGUE_OUTLINES;
LB_GLOBAL bool HAS_SPLIT_FONT;
LB_GLOBAL bool TIP_REIMPL;
LB_GLOBAL int TIP_REIMPL_GLYPH_SIZE;
LB_GLOBAL int TIP_REIMPL_LINE_LENGTH;
LB_GLOBAL bool CC_BACKLOG_HIGHLIGHT;
LB_GLOBAL float CC_BACKLOG_HIGHLIGHT_SPRITE_Y;
LB_GLOBAL float CC_BACKLOG_HIGHLIGHT_SPRITE_HEIGHT;
LB_GLOBAL float CC_BACKLOG_HIGHLIGHT_HEIGHT_SHIFT;
LB_GLOBAL float CC_BACKLOG_HIGHLIGHT_YOFFSET_SHIFT;

GAMETEXT_H_IMPORT int* BacklogLineSave;
GAMETEXT_H_IMPORT int* BacklogDispLinePos;
GAMETEXT_H_IMPORT int* BacklogLineBufSize;
GAMETEXT_H_IMPORT int16_t* BacklogTextPos;
GAMETEXT_H_IMPORT int* BacklogLineBufUse;
GAMETEXT_H_IMPORT uint16_t* BacklogText;
GAMETEXT_H_IMPORT int* BacklogDispCurPosSX;
GAMETEXT_H_IMPORT int* BacklogDispCurPosEY;
GAMETEXT_H_IMPORT int* BacklogLineBufStartp;
GAMETEXT_H_IMPORT unsigned char* BacklogTextSize;
GAMETEXT_H_IMPORT int* BacklogLineBufEndp;
GAMETEXT_H_IMPORT int* BacklogBufStartp;
GAMETEXT_H_IMPORT int* MesFontColor;
GAMETEXT_H_IMPORT int* BacklogBufUse;
GAMETEXT_H_IMPORT int* BacklogDispCurPosEX;
GAMETEXT_H_IMPORT int* BacklogDispLineSize;
GAMETEXT_H_IMPORT int* BacklogDispPos;
GAMETEXT_H_IMPORT int* dword_948628;
GAMETEXT_H_IMPORT uint8_t* BacklogTextCo;
GAMETEXT_H_IMPORT int* BacklogLineVoice;
GAMETEXT_H_IMPORT int* BacklogDispLinePosY;
GAMETEXT_H_IMPORT int* BacklogDispCurPosSY;

void gameTextInit();
void fixSkipRN();
void fixLeadingZeroes();
int __cdecl getSc3StringDisplayWidthHook(char* sc3string,
                                         unsigned int maxCharacters,
                                         int baseGlyphSize);
int __cdecl drawSpriteHook(int textureId, float spriteX, float spriteY,
                           float spriteWidth, float spriteHeight,
                           float displayX, float displayY, int color,
                           int opacity, int shaderId);

void __cdecl sgpDrawMailTextHook(int a1, int a2, char* sc3String, unsigned int a4,
                             int a12);
void __cdecl sgpDrawMailTextContentHook(int startX, int startY, char* sc3String,
                                        unsigned int lineLength, int opacity,
                                        int a6, int a7);

int __cdecl drawMdeHook(int a1, int a2, int a3, int a4, int a5, float a6,
                        float a7, float a8, float a9, int a10, int a11,
                        int a12);


int __cdecl sgmdeDrawTextAsciiHook(int textureId,               // a1
                                          int xOffset,                 // a2
                                          int yOffset,                 // a3
                                          char* sc3string,             // a4
                                          int color,                   // a5
                                          unsigned int baseGlyphSize,  // a6
                                          unsigned int charSpacing,    // a7
                                          unsigned int maxChars);
}  // namespace lb

// this is my own, not from the game
typedef struct {
  int lines;
  int length;
  int textureStartX[lb::MAX_PROCESSED_STRING_LENGTH];
  int textureStartY[lb::MAX_PROCESSED_STRING_LENGTH];
  int textureWidth[lb::MAX_PROCESSED_STRING_LENGTH];
  int textureHeight[lb::MAX_PROCESSED_STRING_LENGTH];
  int displayStartX[lb::MAX_PROCESSED_STRING_LENGTH];
  int displayStartY[lb::MAX_PROCESSED_STRING_LENGTH];
  int displayEndX[lb::MAX_PROCESSED_STRING_LENGTH];
  int displayEndY[lb::MAX_PROCESSED_STRING_LENGTH];
  int color[lb::MAX_PROCESSED_STRING_LENGTH];
  int glyph[lb::MAX_PROCESSED_STRING_LENGTH];
  uint8_t linkNumber[lb::MAX_PROCESSED_STRING_LENGTH];
  int linkCharCount;
  int linkCount;
  int curLinkNumber;
  int curColor;
  int usedLineLength;
  bool error;
  wchar_t text[lb::MAX_PROCESSED_STRING_LENGTH];
  wchar_t textutf16[lb::MAX_PROCESSED_STRING_LENGTH];
} ProcessedSc3String_t;

// also my own
typedef struct {
  char* start;
  char* end;
  uint16_t cost;
  bool startsWithSpace;
  bool endsWithLinebreak;
} StringWord_t;

struct MultiplierData {
  float xOffset = 1.0f;
  float yOffset = 1.0f;
  float textureHeight = 1.0f;
  float textureWidth = 1.0f;
  float displayYOffset = 0.0f;
};

#endif  // !__GAMETEXT_H__

void helpDispAlphaFixHook(int a1);
