#include "CustomInputCC.h"
#include <cstdint>
#include <cstdlib>
#include "Config.h"
#include "Game.h"
#include "LanguageBarrier.h"
#include "SigScan.h"

namespace lb {
namespace cc {
typedef struct {
  uint32_t mouseButtonsClicked;
  uint8_t gap4[12];
  uint8_t gap10[60];
  int scaledMouseX;
  int scaledMouseY;
  uint8_t gap54[124];
  uint32_t mouseButtonsHeld;  // Unlike the one at 0x10, kept in keyboard mode
  uint8_t gapD4[269];
  bool mouseInWindow;
} MgsInputObj_t;

enum MouseKeys { MouseLeftClick = 0x1 };

enum ScrWorkEnum {
  SW_SYSMENUCT = 2142,
  SW_SYSSUBMENUCT = 2147,
  SW_DELUSION_STATE = 6412,
  SW_DELUSION_BG_COUNTER = 6413,
  SW_DELUSION_LIMIT = 6414,
  SW_DELUSION_LAST_STATE = 6416,
};

enum FlagsEnum {
  SF_MOVIEPLAY = 1823,
  SF_DELUSIONACTIVE = 2820,
  SF_DELUSIONSELECTED = 2821,
};

enum DelusionState { DS_Neutral, DS_Positive, DS_Negative };
enum DelusionLimit { Delusion_Both, Delusion_PosOnly, Delusion_NegOnly };

constexpr int DELUSION_DRAG_DELTA = 10;

typedef void(__cdecl* MessageMainProc)();
static MessageMainProc gameExeMessageMain = NULL;
static MessageMainProc gameExeMessageMainReal = NULL;

typedef void(__cdecl* DelusionTriggerMainProc)();
static DelusionTriggerMainProc gameExeDelusionTriggerMain = NULL;
static DelusionTriggerMainProc gameExeDelusionTriggerMainReal = NULL;

typedef void(__cdecl* ShowPointingCursorProc)();
static ShowPointingCursorProc* gameExePShowPointingCursor = NULL;

static MgsInputObj_t* InputObject = NULL;
static uint8_t* MousePointing = NULL;
static bool* MouseMode = NULL;
static uint32_t* InputWentDown = NULL;
static uint32_t* DelusionTriggerButtons = NULL;  // { left, right }

static bool mouseWasHeld = false;
static bool isDragging = false;
static bool ignoreClick = false;
static DelusionState draggedCircle = DS_Neutral;
static int dragStartX = 0;
static uint32_t draggedInput = 0;

static bool canDragDelusionTrigger() {
  return gameExeGetFlag(SF_DELUSIONACTIVE) &&
         !gameExeGetFlag(SF_DELUSIONSELECTED) &&
         !gameExeGetFlag(SF_MOVIEPLAY) &&
         gameExeScrWork[SW_DELUSION_BG_COUNTER] >= 32 &&
         gameExeScrWork[SW_SYSMENUCT] == 0 &&
         gameExeScrWork[SW_SYSSUBMENUCT] == 0 &&
         gameExeScrWork[SW_DELUSION_LAST_STATE] ==
             gameExeScrWork[SW_DELUSION_STATE];
}

static DelusionState getCircleAt(int x, int y) {
  const int state = gameExeScrWork[SW_DELUSION_STATE];
  if (state != DS_Neutral) {
    return x >= 38 && x < 1882 ? (DelusionState)state : DS_Neutral;
  }

  const int limit = gameExeScrWork[SW_DELUSION_LIMIT];
  if (y >= 964) return DS_Neutral;
  if (x < 224 && limit != Delusion_NegOnly) return DS_Positive;
  if (x >= 1696 && limit != Delusion_PosOnly) return DS_Negative;
  return DS_Neutral;
}

static void updateDelusionTriggerDragging() {
  const bool held = InputObject->mouseInWindow &&
                    (InputObject->mouseButtonsHeld & MouseLeftClick);
  const bool wentDown = held && !mouseWasHeld;
  mouseWasHeld = held;
  if (wentDown) ignoreClick = false;
  if (!held) isDragging = false;

  if (!canDragDelusionTrigger()) {
    isDragging = false;
    return;
  }

  const int x = InputObject->scaledMouseX;
  const DelusionState hovered = getCircleAt(x, InputObject->scaledMouseY);
  if (wentDown && hovered != DS_Neutral) {
    isDragging = true;
    draggedCircle = hovered;
    dragStartX = x;
  }

  if (*MouseMode && InputObject->mouseInWindow &&
      (isDragging || (!held && hovered != DS_Neutral))) {
    if (*gameExePShowPointingCursor != NULL) {
      (*gameExePShowPointingCursor)();
      *MousePointing = 1;
    }
  }

  if (!isDragging || std::abs(x - dragStartX) <= DELUSION_DRAG_DELTA) return;
  ignoreClick = true;
  *MouseMode = true;

  const bool toRight = x > dragStartX;
  const bool isSelected = gameExeScrWork[SW_DELUSION_STATE] != DS_Neutral;
  if (toRight == ((draggedCircle == DS_Positive) != isSelected)) {
    draggedInput = DelusionTriggerButtons[toRight ? 0 : 1];
    isDragging = false;
  }
}

static void __cdecl messageMainHook() {
  draggedInput = 0;
  updateDelusionTriggerDragging();
  if (ignoreClick) InputObject->mouseButtonsClicked &= ~MouseLeftClick;
  gameExeMessageMainReal();
}

static void __cdecl delusionTriggerMainHook() {
  const uint32_t wentDown = *InputWentDown;
  if (draggedInput != 0) {
    *InputWentDown &= ~(DelusionTriggerButtons[0] | DelusionTriggerButtons[1]);
    *InputWentDown |= draggedInput;
  }
  gameExeDelusionTriggerMainReal();
  *InputWentDown = wentDown;
}

bool customInputInit() {
  InputObject = (MgsInputObj_t*)sigScan("game", "useOfInputObject");
  MousePointing = (uint8_t*)sigScan("game", "useOfMousePointing");
  MouseMode = (bool*)sigScan("game", "useOfMouseMode");
  gameExePShowPointingCursor =
      (ShowPointingCursorProc*)sigScan("game", "useOfPShowPointingCursor");
  InputWentDown = (uint32_t*)sigScan("game", "useOfInputWentDown");
  DelusionTriggerButtons =
      (uint32_t*)sigScan("game", "useOfDelusionTriggerButtons");
  if (gameExeScrWork == NULL || gameExeGetFlag == NULL || InputObject == NULL ||
      MousePointing == NULL || MouseMode == NULL ||
      gameExePShowPointingCursor == NULL || InputWentDown == NULL ||
      DelusionTriggerButtons == NULL) {
    LanguageBarrierLog("Can't make delusion triggers draggable");
    return false;
  }

  return scanCreateEnableHook("game", "delusionTriggerMain",
                              (uintptr_t*)&gameExeDelusionTriggerMain,
                              (LPVOID)delusionTriggerMainHook,
                              (LPVOID*)&gameExeDelusionTriggerMainReal) &&
         scanCreateEnableHook("game", "messageMain",
                              (uintptr_t*)&gameExeMessageMain,
                              (LPVOID)messageMainHook,
                              (LPVOID*)&gameExeMessageMainReal);
}
}  // namespace cc
}  // namespace lb
