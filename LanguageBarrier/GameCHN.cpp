#include "Game64.h"
#include <optional>
#include "Config.h"
#include "CustomInputCHN.h"
#include "Script.h"
#include "SigScan.h"

typedef int(__cdecl* TipsDataInitProc)(int a1, unsigned __int8* a2,
                                       unsigned __int8* a3);
static TipsDataInitProc gameExeTipsDataInit = NULL;
static TipsDataInitProc gameExeTipsDataInitReal = NULL;

typedef int(__cdecl* MainMenuInputProc)();
static MainMenuInputProc gameExeMainMenuInput = NULL;
static MainMenuInputProc gameExeMainMenuInputReal = NULL;

typedef void(__cdecl* TitleScreenProc)();
static TitleScreenProc gameExeTitleScreenRender = NULL;
static TitleScreenProc gameExeTitleScreenRenderReal = NULL;

static int* gameExeMainMenuSelectedOption = NULL;
static int* gameExeEpList = NULL;
static uint32_t* gameExeEPMax = NULL;
static uint8_t* gameExeTipsCountOffset[2] = {0, 0};
static MouseInfo* gameExeMouseInfo = NULL;

typedef void(__fastcall* OptionMainProc)(void);
static OptionMainProc gameExeOptionMain = NULL;
static OptionMainProc gameExeOptionMainReal = NULL;

typedef void(__fastcall* SSEplayProc)(uint32_t index, int32_t unk);
static SSEplayProc gameExeSSEplay = NULL;

typedef uint8_t(__fastcall* PollInputProc)(int a1, int a2, char a3);
static PollInputProc gameExePollInput = NULL;

typedef void(__fastcall* OptionDispChip2Proc)(unsigned int a1);
static OptionDispChip2Proc gameExeOptionDispChip2 = NULL;
static OptionDispChip2Proc gameExeOptionDispChip2Real = NULL;

typedef void(__fastcall* OptionDefaultProc)(ScriptThreadState* a1);
static OptionDefaultProc gameExeOptionDefault = NULL;
static OptionDefaultProc gameExeOptionDefaultReal = NULL;

typedef void(__fastcall* TipsInitProc)(void);
static TipsInitProc gameExeTipsInit = NULL;
static TipsInitProc gameExeTipsInitReal = NULL;

typedef void(__fastcall* SaveMenuMainProc)(void);
static SaveMenuMainProc gameExeSaveMenuMain = NULL;
static SaveMenuMainProc gameExeSaveMenuMainReal = NULL;

typedef void(__fastcall* SCRcomAlbumProc)(ScriptThreadState* a1);
static SCRcomAlbumProc gameExeSCRcomAlbum = NULL;
static SCRcomAlbumProc gameExeSCRcomAlbumReal = NULL;

static uint32_t* OPTmenuMode = NULL;
static uint32_t* OPTmenuCur = NULL;
static uint32_t* OPTmenuPage = NULL;
static uint32_t* OPTmenuMaxCur = NULL;

static uint32_t* SYSSEvol = NULL;
static uint32_t* SNDsseVol = NULL;

static uint32_t* PADcustom = NULL;
static uint32_t* PADref = NULL;
static uint32_t* PADone = NULL;

static uint32_t* dword_141BADF6C = NULL;  //(uint32_t*)0x141BADF6C;
static uint64_t* qword_141BADF88 = NULL;  //(uint64_t*)0x141BADF88;
static uint32_t* dword_1417ADF98 = NULL;  //(uint32_t*)0x1417ADF98;

static uint8_t* MouseClick = NULL;
static int32_t* MouseWheel = NULL;

namespace lb {

static unsigned __int64 __fastcall TipsDataInitHook(int a1, unsigned __int8* a2,
                                                    unsigned __int8* a3) {
  memset(gameExeEpList, 0, 0xB0 * 28);
  auto val = gameExeTipsDataInitReal(a1, a2, a3);
  lb::write_perms(gameExeTipsCountOffset[0],
                  (uint8_t)(*gameExeEPMax - 0x30 - 0x5));
  lb::write_perms(gameExeTipsCountOffset[1],
                  (uint8_t)(*gameExeEPMax - 0x30 - 0x5));

  uint8_t* fix1 = (uint8_t*)sigScan("game", "FixAchievements");
  uint8_t* fix2 = (uint8_t*)sigScan("game", "FixAchievements2");

  lb::write_perms(fix1, (uint8_t)(*gameExeEPMax - 5));
  lb::write_perms(fix2, (uint8_t)(*gameExeEPMax - 5));

  return val;
}

static void TitleScreenRenderCHN() {
  if (!gameExeMouseInfo) {
    gameExeMouseInfo = *(MouseInfo**)sigScan("game", "MouseInfo");
  }

  gameExeTitleScreenRenderReal();

  BOOL flag1930 = GetFlag(1930);
  BOOL flag1931 = GetFlag(1931);
  if (flag1930 && flag1931 && *gameExeCurrentLanguage == 0) {
    gameExeMouseInfo[0].enabled = 0;

  }

  else if (GetFlag(1930) && !GetFlag(1931))
    gameExeMouseInfo[0].enabled = 1;
}

static int MainMenuInputHook() {
  auto oldInput = *gameExeMainMenuSelectedOption;
  auto res = gameExeMainMenuInputReal();
  auto newInput = *gameExeMainMenuSelectedOption;
  if ((oldInput == 1 && newInput == 4) || (oldInput == 4 && newInput == 1)) {
    BOOL flag1930 = GetFlag(1930);
    BOOL flag1931 = GetFlag(1931);

    if (!flag1930 && !flag1931) {
      return res;
    }

    if (flag1930 && flag1931 && *gameExeCurrentLanguage == 0) {
      return res;
    }
    *gameExeMainMenuSelectedOption = 0;
  }

  return res;
}

enum class ToggleSel : uint8_t {
  OFF,
  ON,
};

static auto NPToggleSel = std::optional<ToggleSel>();

static void SSEvolume(uint32_t volume) {
  *SNDsseVol = (volume * 70.0f) / 100.0f;
}

static void __fastcall OptionMainHook(void) {
  if (*OPTmenuMode != 2 || *OPTmenuPage != 1 || OPTmenuCur[*OPTmenuPage] != 3) {
    gameExeOptionMainReal();

    if (*OPTmenuMode == 2 && *OPTmenuPage == 1 && OPTmenuCur[*OPTmenuPage] == 3)
      NPToggleSel = ToggleSel(static_cast<uint8_t>(GetFlag(801)));

    return;
  }

  // Check if any mouse is over either checkbox
  uint32_t counter = 0;
  while (!gameExePollInput(22, counter, 1)) {
    if (++counter >= 2) break;
  }

  // Only register left click within the bounds
  if (counter < 2) *PADone |= PADcustom[5] * (int)((*MouseClick & 1) != 0);
  // Right click to go back works no matter what
  *PADone |= PADcustom[6] * (int)((*MouseClick & 2) != 0);

  // Hover selection
  if ((counter < 2 &&
       *NPToggleSel !=
           ToggleSel(counter)) || /* When mouse is hovering over a checkbox
                                     other than the currently hovered one */
      (((PADcustom[2] | PADcustom[3]) & *PADref) !=
       0)) { /* When left or right keys/buttons are pressed to cycle selection
              */
    SSEvolume(*SYSSEvol);
    gameExeSSEplay(1, 0xFFFFFFFF);
    NPToggleSel = ToggleSel(static_cast<uint8_t>(*NPToggleSel) ^ 1);
  } else if ((PADcustom[5] & *PADone) != 0) {
    SSEvolume(*SYSSEvol);
    gameExeSSEplay(2, 0xFFFFFFFF);
    SetFlag(801, static_cast<uint8_t>(*NPToggleSel));
    *OPTmenuMode = 1;
  } else if ((PADcustom[6] & *PADone) != 0) {
    SSEvolume(*SYSSEvol);
    gameExeSSEplay(3, 0xFFFFFFFF);
    *OPTmenuMode = 1;
  }
}

static void __fastcall OptionDispChip2Hook(unsigned int a1) {
  gameExeOptionDispChip2Real(a1);

  uint32_t selectorCount = *dword_141BADF6C;
  if (selectorCount < *dword_1417ADF98) {
    uint32_t idx = selectorCount++;
    *dword_141BADF6C = selectorCount;

    __int64 recordIndex = 9 * idx;
    *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 8) = 3;
    *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 4) = 20;
    *(uint8_t*)(*qword_141BADF88 + 8 * recordIndex) = 1;
    *(CVector4*)(*qword_141BADF88 + 8 * recordIndex + 24) = {238.0f, 590.0f,
                                                             1443.0f, 54.0f};
  }

  const bool selecting = *OPTmenuMode == 2 && OPTmenuCur[*OPTmenuPage] == 3;

  if (selecting) {
    selectorCount = *dword_141BADF6C;
    if (selectorCount < *dword_1417ADF98) {
      uint32_t idx = selectorCount++;
      *dword_141BADF6C = selectorCount;
      __int64 recordIndex = 9 * idx;
      *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 8) =
          static_cast<uint32_t>(ToggleSel::ON);
      *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 4) = 22;
      *(uint8_t*)(*qword_141BADF88 + 8 * recordIndex) = 1;
      *(CVector4*)(*qword_141BADF88 + 8 * recordIndex + 24) = {1414.0f, 596.0f,
                                                               42.0f, 42.0f};
    }
    selectorCount = *dword_141BADF6C;
    if (selectorCount < *dword_1417ADF98) {
      uint32_t idx = selectorCount++;
      *dword_141BADF6C = selectorCount;
      __int64 recordIndex = 9 * idx;
      *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 8) =
          static_cast<uint32_t>(ToggleSel::OFF);
      *(uint32_t*)(*qword_141BADF88 + 8 * recordIndex + 4) = 22;
      *(uint8_t*)(*qword_141BADF88 + 8 * recordIndex) = 1;
      *(CVector4*)(*qword_141BADF88 + 8 * recordIndex + 24) = {1540.0f, 596.0f,
                                                               42.0f, 42.0f};
    }
  }

  // Nametag option text
  drawSpriteCHNHook(152, (int)selecting * 577.0f, 2959.0f, 147.0f, 35.0f,
                    242.0f, 602.0f, 0xFFFFFF, a1);
  // Divider
  drawSpriteCHNHook(152, 0.0f, 1346.0f, 1443.0f, 6.0f, 238.0f, 643.0f, 0xFFFFFF,
                    a1);

  // On/Off checkboxes
  drawSpriteCHNHook(152, 1449.0f, 1086.0f, 115.0f, 40.0f, 1411.0f, 601.0f,
                    0xFFFFFF, a1);
  drawSpriteCHNHook(152, 1449.0f, 1126.0f, 115.0f, 40.0f, 1537.0f, 601.0f,
                    0xFFFFFF, a1);

  if (selecting) {
    // Hover marker while selecting
    drawSpriteCHNHook(152, 1517.0f, 1408.0f, 42.0f, 42.0f,
                      1414.0f + 126.0f * (int)(*NPToggleSel == ToggleSel::OFF),
                      596.0f, 0xFFFFFF, a1);
  }

  // Checkmark on currently toggled option
  drawSpriteCHNHook(152, 1565.0f, 1408.0f, 42.0f, 42.0f,
                    1413.0f + 126.0f * (int)(!GetFlag(801)), 596.0f, 0xFFFFFF,
                    a1);
}

static void __fastcall OptionDefaultHook(ScriptThreadState* a1) {
  a1->pc += 2;
  uint8_t sub = *(a1->pc);

  // Reset for real function
  a1->pc -= 2;
  gameExeOptionDefaultReal(a1);

  // Not OptionDefault, nothing to do
  if (sub != 4) return;

  // Not in text settings, nothing to do
  // (Resetting options to default only applies to the current page)
  if (*OPTmenuPage != 1) return;

  NPToggleSel = ToggleSel::OFF;
  SetFlag(801, FALSE);
}

// Prevent diagnosis TIPs/Achievements from triggering early
static void __fastcall TipsInitHook(void) {
  static const unsigned int DIAGNOSIS_CHART_FILLED = 3877;
  static const unsigned int ANY_ENDING_CLEARED = 873;

  BOOL backup = GetFlag(DIAGNOSIS_CHART_FILLED);

  if (backup && !GetFlag(ANY_ENDING_CLEARED))
    SetFlag(DIAGNOSIS_CHART_FILLED, FALSE);

  gameExeTipsInitReal();

  SetFlag(DIAGNOSIS_CHART_FILLED, backup);
}

static void __fastcall SaveMenuMainHook(void) {
  if ((*reinterpret_cast<uint64_t*>(MouseClick) & 1) == 0) {
    if (*MouseWheel < 0)
      *PADref |= PADcustom[8];
    else if (*MouseWheel > 0)
      *PADref |= PADcustom[7];
  }

  gameExeSaveMenuMainReal();
}

static void __fastcall SCRcomAlbumHook(ScriptThreadState* a1) {
  a1->pc += 2;

  uint8_t sub = *(a1->pc);
  a1->pc -= 2;

  if (sub == 1 && ((*reinterpret_cast<uint64_t*>(MouseClick) & 1) == 0)) {
    if (*MouseWheel < 0)
      *PADref |= PADcustom[8];
    else if (*MouseWheel > 0)
      *PADref |= PADcustom[7];
  }

  gameExeSCRcomAlbumReal(a1);
}

static void patchCHN(const char* sigName, int val, size_t size) {
  void* target = (void*)sigScan("game", sigName);
  if (target != NULL) memset_perms(target, val, size);
}

void gameInitCHN() {
  patchCHN("BGMVolumeReductionFlag", INST_JMP_SHORT, 1);   // jz -> jmp
  patchCHN("VerticalCharacterOffset", INST_JMP_SHORT, 1);  // jnb -> jmp
  patchCHN("ShortcutHoverFix", INST_NOP, INST_CALL_LEN);

  // The Deus Ex Machina shortcut checks the flag of another ending (881)
  uint8_t* shortcut = (uint8_t*)sigScan("game", "FixEarlyShortcut");
  if (shortcut != NULL) {
    // shr r8d, 1; nop; jae -> flag 880
    memcpy_perms(shortcut, "\x41\xD1\xE8\x90\x73", 5);
    // shr r8d, 1; jae -> flag 881
    memcpy_perms(shortcut + 0x2F, "\x41\xD1\xE8\x73", 4);
  }

  gameExeEPMax = (uint32_t*)sigScan("game", "EPMax");
  gameExeEpList = (int*)sigScan("game", "EPList");
  gameExeTipsCountOffset[0] = (uint8_t*)sigScan("game", "TipsCountOffset");
  gameExeTipsCountOffset[1] = (uint8_t*)sigScan("game", "TipsCountOffset2");
  scanCreateEnableHook("game", "TipsDataInit", (uintptr_t*)&gameExeTipsDataInit,
                       (LPVOID)TipsDataInitHook,
                       (LPVOID*)&gameExeTipsDataInitReal);

  scanCreateEnableHook(
      "game", "TitleScreenRender", (uintptr_t*)&gameExeTitleScreenRender,
      (LPVOID)TitleScreenRenderCHN, (LPVOID*)&gameExeTitleScreenRenderReal);

  gameExeMainMenuSelectedOption = (int*)sigScan("game", "FixBlueSkyKeyboard");
  scanCreateEnableHook(
      "game", "FixBlueSkyKeyboard2", (uintptr_t*)&gameExeMainMenuInput,
      (LPVOID)MainMenuInputHook, (LPVOID*)&gameExeMainMenuInputReal);

  if (config["patch"].count("CHNNametags") &&
      config["patch"]["CHNNametags"].get<bool>()) {
    scanCreateEnableHook("game", "OptionMain",
                         reinterpret_cast<uintptr_t*>(&gameExeOptionMain),
                         reinterpret_cast<LPVOID>(OptionMainHook),
                         reinterpret_cast<LPVOID*>(&gameExeOptionMainReal));

    scanCreateEnableHook(
        "game", "OptionDispChip2",
        reinterpret_cast<uintptr_t*>(&gameExeOptionDispChip2),
        reinterpret_cast<LPVOID>(OptionDispChip2Hook),
        reinterpret_cast<LPVOID*>(&gameExeOptionDispChip2Real));

    scanCreateEnableHook("game", "OptionDefault",
                         reinterpret_cast<uintptr_t*>(&gameExeOptionDefault),
                         reinterpret_cast<LPVOID>(OptionDefaultHook),
                         reinterpret_cast<LPVOID*>(&gameExeOptionDefaultReal));

    gameExeSSEplay = reinterpret_cast<SSEplayProc>(sigScan("game", "SSEplay"));
    gameExePollInput =
        reinterpret_cast<PollInputProc>(sigScan("game", "PollInput"));

    OPTmenuMode = reinterpret_cast<uint32_t*>(sigScan("game", "OPTmenuMode"));
    OPTmenuCur = reinterpret_cast<uint32_t*>(sigScan("game", "OPTmenuCur"));
    OPTmenuPage = reinterpret_cast<uint32_t*>(sigScan("game", "OPTmenuPage"));
    OPTmenuMaxCur =
        reinterpret_cast<uint32_t*>(sigScan("game", "OPTmenuMaxCur"));
    SYSSEvol = reinterpret_cast<uint32_t*>(sigScan("game", "SYSSEvol"));
    SNDsseVol = reinterpret_cast<uint32_t*>(sigScan("game", "SNDsseVol"));
    PADcustom = reinterpret_cast<uint32_t*>(sigScan("game", "PADcustom"));
    PADone = reinterpret_cast<uint32_t*>(sigScan("game", "PADone"));
    PADref = reinterpret_cast<uint32_t*>(sigScan("game", "PADref"));

    uintptr_t baseAddress = (uintptr_t)GetModuleHandle(0);
    dword_141BADF6C = reinterpret_cast<uint32_t*>(
        sigScan("game", "BacklogUnknownPtr3") + baseAddress);
    qword_141BADF88 = reinterpret_cast<uint64_t*>(
        sigScan("game", "BacklogUnknownPtr4") + baseAddress);
    dword_1417ADF98 = reinterpret_cast<uint32_t*>(
        sigScan("game", "BacklogUnknownPtr8") + baseAddress);

    // Inform game of extra option
    OPTmenuMaxCur[1] = 3 + 1;
  }

  MouseClick = (uint8_t*)sigScan("game", "MouseClick");
  MouseWheel = (int32_t*)sigScan("game", "MouseWheel");
  scanCreateEnableHook("game", "TipsInit", (uintptr_t*)&gameExeTipsInit,
                       (LPVOID)TipsInitHook, (LPVOID*)&gameExeTipsInitReal);
  scanCreateEnableHook("game", "SaveMenuMain", (uintptr_t*)&gameExeSaveMenuMain,
                       (LPVOID)SaveMenuMainHook,
                       (LPVOID*)&gameExeSaveMenuMainReal);
  scanCreateEnableHook("game", "SCRcomAlbum", (uintptr_t*)&gameExeSCRcomAlbum,
                       (LPVOID)SCRcomAlbumHook,
                       (LPVOID*)&gameExeSCRcomAlbumReal);

  chn::customInputInit();
}

}  // namespace lb
