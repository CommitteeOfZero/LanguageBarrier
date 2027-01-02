#include "CustomInputCHN.h"
#include <algorithm>
#include <cstdint>
#include "Game64.h"
#include "LanguageBarrier.h"
#include "SigScan.h"

namespace lb {
namespace chn {
typedef struct {
  uint32_t mouseButtonsClicked;  // Set on release
  uint8_t gap4[12];
  uint32_t mouseButtonsHeld;
  uint8_t gap14[56];
  int scaledMouseX;
  int scaledMouseY;
} MgsInputObj_t;

typedef struct {
  int hitboxId;
  int x, y;
  int thumbTravel;
} Scrollbar_t;

enum MouseKeys { MouseLeftClick = 0x1 };

constexpr int HITBOX_TIPS_SCROLLBAR = 23;
constexpr int SCROLLBAR_WIDTH = 23;
constexpr int SCROLLBAR_THUMB_HEIGHT = 122;
constexpr int TIPS_LIST_DISPLAYED_LINES = 14;
constexpr int TIPS_TEXT_DISPLAYED_HEIGHT = 460;

static const Scrollbar_t tipsListScrollbar = {0, 752, 256, 598};
static const Scrollbar_t tipsTextScrollbar = {1, 1799, 215, 639};

typedef void(__fastcall* TipsMainProc)();
static TipsMainProc gameExeTipsMain = NULL;
static TipsMainProc gameExeTipsMainReal = NULL;

typedef uint8_t(__fastcall* PollInputProc)(int type, int id, char showPointer);
static PollInputProc gameExePollInput = NULL;

static MgsInputObj_t* InputObject = NULL;
static int* TipsCurrentTab = NULL;
static int* TipsTabTipCount = NULL;
static int* TipsListScroll = NULL;
static int* TipsTextScroll = NULL;
static int* TipsTextHeight = NULL;

static bool mouseWasHeld = false;
static const Scrollbar_t* draggedScrollbar = NULL;
static int dragOffset = 0;

static void updateScrollbar(const Scrollbar_t& bar, int* scroll, int maxScroll,
                            bool wentDown) {
  if (maxScroll <= 0) return;
  gameExePollInput(HITBOX_TIPS_SCROLLBAR, bar.hitboxId, 1);  // Hand cursor

  const int x = InputObject->scaledMouseX - bar.x;
  const int y = InputObject->scaledMouseY - bar.y;
  if (wentDown && x >= 0 && x < SCROLLBAR_WIDTH && y >= 0 &&
      y < bar.thumbTravel + SCROLLBAR_THUMB_HEIGHT) {
    draggedScrollbar = &bar;
    dragOffset = y - *scroll * bar.thumbTravel / maxScroll;
    if (dragOffset < 0 || dragOffset >= SCROLLBAR_THUMB_HEIGHT)
      dragOffset = SCROLLBAR_THUMB_HEIGHT / 2;
  }

  if (draggedScrollbar == &bar) {
    const int thumbY = std::clamp(y - dragOffset, 0, bar.thumbTravel);
    *scroll = (thumbY * maxScroll + bar.thumbTravel / 2) / bar.thumbTravel;
  }
}

static void __fastcall tipsMainHook() {
  const bool held = InputObject->mouseButtonsHeld & MouseLeftClick;
  const bool wentDown = held && !mouseWasHeld;
  mouseWasHeld = held;

  // Don't open the tip under the cursor when a drag ends
  if (draggedScrollbar) InputObject->mouseButtonsClicked &= ~MouseLeftClick;
  if (!held) draggedScrollbar = NULL;

  updateScrollbar(tipsListScrollbar, TipsListScroll,
                  TipsTabTipCount[*TipsCurrentTab] - TIPS_LIST_DISPLAYED_LINES,
                  wentDown);
  updateScrollbar(tipsTextScrollbar, TipsTextScroll,
                  *TipsTextHeight - TIPS_TEXT_DISPLAYED_HEIGHT, wentDown);

  gameExeTipsMainReal();
}

bool customInputInit() {
  InputObject = (MgsInputObj_t*)sigScan("game", "MouseClick");
  gameExePollInput = (PollInputProc)sigScan("game", "PollInput");
  TipsCurrentTab = (int*)sigScan("game", "useOfTipsMenuCurrentTab");
  TipsTabTipCount = (int*)sigScan("game", "useOfTipsMenuTabTipCount");
  TipsListScroll = (int*)sigScan("game", "useOfTipsMenuStartIndex");
  TipsTextScroll = (int*)sigScan("game", "useOfTipsMenuTipTextStartOffset");
  TipsTextHeight = (int*)sigScan("game", "useOfTipMenuTipTextHeight");
  if (InputObject == NULL || gameExePollInput == NULL ||
      TipsCurrentTab == NULL || TipsTabTipCount == NULL ||
      TipsListScroll == NULL || TipsTextScroll == NULL ||
      TipsTextHeight == NULL) {
    LanguageBarrierLog("Can't make the tips menu scrollbars clickable");
    return false;
  }
  TipsTabTipCount =
      (int*)((uintptr_t)TipsTabTipCount + (uintptr_t)GetModuleHandle(NULL));

  return scanCreateEnableHook("game", "TipsMain", (uintptr_t*)&gameExeTipsMain,
                              (LPVOID)tipsMainHook,
                              (LPVOID*)&gameExeTipsMainReal);
}
}  // namespace chn
}  // namespace lb
