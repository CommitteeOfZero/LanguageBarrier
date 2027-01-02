#include "Game64.h"
#include <chrono>
#include <filesystem>
#include <thread>
#include "Config.h"
#include "LanguageBarrier.h"
#include "SigScan.h"
#include "TextRendering.h"

struct DDSFile {
  uint32_t magic;
  DDS_HEADER dds;
  uint8_t dataStart;
};

typedef __int64(__fastcall* DrawSpriteInternal2Proc)(__int64 a1, Surface64** a2,
                                                     __int64 a3, __int64 a4,
                                                     CVector4* a5, CVector4* a6,
                                                     CVector4* a7, float a8,
                                                     char a9, ShaderInfo64* a10,
                                                     unsigned __int16 a11);
static DrawSpriteInternal2Proc gameExeDrawSpriteInternal2 = NULL;
static DrawSpriteInternal2Proc gameExeDrawSpriteInternal2Real = NULL;

typedef int(__cdecl* MountArchive64Proc)(int id, int unk01,
                                         const char* mountPoint, int unk03,
                                         const char* mountPoint2,
                                         uint32_t dummy, void* dummy2,
                                         void* dummy3, void* dummy4);
static MountArchive64Proc gameExeMountArchive64 = NULL;

typedef int(__cdecl* CpkFopenByIdProc)(void* pThis, CRIFileInfoData* mpk,
                                       int fileId);
static CpkFopenByIdProc gameExeCpkFopenById = NULL;
static CpkFopenByIdProc gameExeCpkFopenByIdReal = NULL;

typedef int(__cdecl* MgsFileOpenProc64)(void* pThis, void* unused, int a2);
static MgsFileOpenProc64 gameExeMgsFileOpen64 = NULL;
static MgsFileOpenProc64 gameExeMgsFileOpenReal64 = NULL;

typedef int(__fastcall* SystemFrameFlipProc)(void* a1);
static SystemFrameFlipProc gameExeSystemFrameFlip = NULL;
static SystemFrameFlipProc gameExeSystemFrameFlipReal = NULL;

typedef BOOL(WINAPI* ShowWindowProc)(HWND hWnd, int nCmdShow);
static ShowWindowProc ShowWindowReal = NULL;

static uintptr_t gameExeCreateDDSInfo = NULL;
static ShaderInfo64* pixelShaderArray = NULL;
static uint8_t* FlagWork = NULL;
static int* CostumeEnabled = NULL;

static CRIFileInfoData* criFileInfo = NULL;
static CRIFileInfoData* c0dataCpk = NULL;

uint32_t* gameExeD3D11DeferredContextIndex = NULL;
int* gameExeCurrentLanguage = NULL;

static std::chrono::time_point<std::chrono::high_resolution_clock> lastFlip;

static void preciseSleep(double seconds) {
  using namespace std;
  using namespace std::chrono;

  static double estimate = 5e-3;
  static double mean = 5e-3;
  static double m2 = 0;
  static int64_t count = 1;

  while (seconds > estimate) {
    auto start = high_resolution_clock::now();
    this_thread::sleep_for(milliseconds(1));
    auto end = high_resolution_clock::now();

    double observed = (end - start).count() / 1e9;
    seconds -= observed;

    ++count;
    double delta = observed - mean;
    mean += delta / count;
    m2 += delta * (observed - mean);
    double stddev = sqrt(m2 / (count - 1));
    estimate = mean + stddev;
  }

  // spin lock
  auto start = high_resolution_clock::now();
  while ((high_resolution_clock::now() - start).count() / 1e9 < seconds);
}

static int Framelimiter(void* a1) {
  using clock = std::chrono::high_resolution_clock;
  using fps_60 = std::chrono::duration<double, std::ratio<1, 60>>;

  double timeSpan = 1 - fps_60(clock::now() - lastFlip).count();
  if (timeSpan < 1 && timeSpan > 0) preciseSleep(timeSpan / 60.0f);
  lastFlip = clock::now();

  return gameExeSystemFrameFlipReal(a1);
}

static __int64 __fastcall DrawSpriteInternal2Hook(__int64 a1, Surface64** a2,
                                                  __int64 a3, __int64 a4,
                                                  CVector4* a5, CVector4* a6,
                                                  CVector4* a7, float a8,
                                                  char a9, ShaderInfo64* a10,
                                                  unsigned __int16 a11) {
  if ((*a2)->field_44 == 0xA1) {
    a10 = &pixelShaderArray[10];
  }

  return gameExeDrawSpriteInternal2Real(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10,
                                        a11);
}

static __int64 __fastcall CreateDDSInfo64(DDSFile* a1, __int64 a2,
                                          DDSInfo* a3) {
  uint32_t v4;  // eax

  if (a3) {
    *(uint64_t*)&a3->field_0 = -1i64;
    *(uint64_t*)&a3->field_8 = -1i64;
    *(uint64_t*)&a3->width = 0i64;
    a3->byte1C = 0;
  }
  if (a1->magic != ' SDD') return 0x80000000i64;
  if (!a3) return 0i64;
  a3->field_0 = 5;
  v4 = a1->dds.ddspf.dwFourCC;
  if (v4 > '3TXD') {
    if (v4 == '4TXD') goto LABEL_11;
    if (v4 == '5TXD') {
      a3->field_4 = 9;
      a3->field_8 = 9;
      goto LABEL_12;
    }
  } else {
    if (v4 == '3TXD') goto LABEL_11;
    if (v4) {
      if (v4 == '1TXD') {
        a3->field_4 = 7;
        a3->field_8 = 7;
        goto LABEL_12;
      }
      if (v4 == '2TXD') {
      LABEL_11:
        a3->field_4 = 8;
        a3->field_8 = 8;
      LABEL_12:
        a3->field_C = 0;
        a3->width = a1->dds.dwWidth;
        a3->height = a1->dds.dwHeight;
        a3->bytesSize = 4 * a1->dds.dwWidth;
        a3->byte1C = 0;
        return 0i64;
      }
    }
  }
  a3->field_4 = 4;
  a3->field_8 = 4;
  goto LABEL_12;
}

namespace lb {
BOOL GetFlag(unsigned int a1) {
  if (!FlagWork) {
    FlagWork = *(uint8_t**)sigScan("game", "FlagWork");
  }

  return ((unsigned __int8)(1 << (a1 - 8 * (a1 >> 3))) &
          *((uint8_t*)FlagWork + (a1 >> 3))) != 0;
}

void SetFlag(int flagId, BOOL value) {
  if (!FlagWork) {
    FlagWork = *(uint8_t**)sigScan("game", "FlagWork");
  }

  if (value)
    FlagWork[flagId >> 3] |= (1 << (flagId & 7));
  else
    FlagWork[flagId >> 3] ^= (1 << (flagId & 7));
}

static int __fastcall cpkFopenByIdHook(void* pThis, CRIFileInfoData* mpk,
                                       int fileId) {
  char* mpkFilename = (char*)&mpk->name;
  std::stringstream logstr;
  logstr << "cpkFopenById(" << mpkFilename << ", 0x" << std::hex << fileId
         << ")" << std::dec;
#ifdef _DEBUG
  LanguageBarrierLog(logstr.str());
#endif
  if (config["patch"].count("fileRedirection") == 1 &&
      config["patch"]["fileRedirection"].count(mpkFilename) > 0) {
    std::string key = std::to_string(fileId);

    if (config["patch"]["fileRedirection"][mpkFilename].count(key) == 1) {
      auto red = config["patch"]["fileRedirection"][mpkFilename][key];
      if (red.type() == json::value_t::number_integer ||
          red.type() == json::value_t::number_unsigned) {
        int newFileId = red.get<int>();
        logstr << " redirected to c0data.mpk, 0x" << std::hex << newFileId;
#ifdef _DEBUG
        LanguageBarrierLog(logstr.str());
#endif
        return gameExeCpkFopenByIdReal(pThis, c0dataCpk, newFileId);
      } else if (red.type() == json::value_t::array) {
        int archiveId = red[0].get<int>();
        int newFileId = red[1].get<int>();
        logstr << " redirected to " << criFileInfo[archiveId].name << ", 0x"
               << std::hex << newFileId;
#ifdef _DEBUG
        LanguageBarrierLog(logstr.str());
#endif
        return gameExeCpkFopenByIdReal(pThis, &criFileInfo[archiveId],
                                       newFileId);
      }
    }
  }

  return gameExeCpkFopenByIdReal(pThis, mpk, fileId);
}

static int __fastcall mgsFileOpenHook64(MgsFileLoader64* pThis, void* dummy,
                                        int unused) {
  char* fileName = pThis->fileName;

  int fileId = pThis->unsigned_int10;
  char* archiveName = pThis->qword140->name;
  auto file = std::filesystem::path(std::string(fileName));

  auto stem = file.stem();
  auto ext = file.extension();
  auto path = file.parent_path();

  if (config["patch"].count("archiveRedirection") == 1 &&
      config["patch"]["archiveRedirection"].count(stem) == 1) {
    std::filesystem::path newPath =
        path / "../languagebarrier" /
        config["patch"]["archiveRedirection"][stem.u8string()]
            .get<std::string>();
    newPath = newPath.lexically_normal();
    newPath.replace_extension(".cpk");
    strncpy(pThis->fileName, (const char*)newPath.u8string().c_str(), 264);

    std::stringstream logstr;
    logstr << "redirecting physical fopen " << stem << " to "
           << newPath.u8string();
    LanguageBarrierLog(logstr.str());
  }

  if (pThis->qword140 && (fileId >= 0 || (fileName && fileName[0] != '\0'))) {
    std::stringstream logstr;
    logstr << "mgsFileOpen(" << archiveName << ", 0x" << std::hex << fileId
           << ")" << std::dec;
#ifdef _DEBUG
    LanguageBarrierLog(logstr.str());
#endif
    if (config["patch"].count("fileRedirection") == 1 &&
        config["patch"]["fileRedirection"].count(archiveName) > 0) {
      std::string key;
      if (fileId == -1) {
        key = fileName;
      } else {
        key = std::to_string(fileId);
      }
      if (config["patch"]["fileRedirection"][archiveName].count(key) == 1) {
        auto red = config["patch"]["fileRedirection"][archiveName][key];
        if (red.type() == json::value_t::number_integer ||
            red.type() == json::value_t::number_unsigned) {
          int newFileId = red.get<int>();
          logstr << " redirected to c0data, 0x" << std::hex << newFileId;
#ifdef _DEBUG
          LanguageBarrierLog(logstr.str());
#endif
          pThis->unsigned_int10 = newFileId;
          pThis->qword140 = c0dataCpk;
          //        if (fileId == -1) pThis->loadMode = 2;
          return gameExeMgsFileOpenReal64(pThis, dummy, unused);
        } else if (red.type() == json::value_t::object) {
          int language = 2;
          auto newFileId = red["id"].get<int>();

          int lcsid = -1;
          if (red.count("lcsid") > 0) lcsid = red["lcsid"].get<int>();

          if (*CostumeEnabled && lcsid != -1) {
            newFileId = lcsid;
          }

          if (red["lang"].size() == 1) {
            language = red["lang"].get<int>();
          }
          if (language > 2) language = 2;
          if (language == 2 || language == *gameExeCurrentLanguage) {
            pThis->unsigned_int10 = newFileId;
            pThis->qword140 = c0dataCpk;
          }
        }
      }
    }
  }

  auto ret = gameExeMgsFileOpenReal64(pThis, dummy, unused);
  return ret;
}

static void focusWindow(HWND hWnd) {
  HWND hCurWnd = ::GetForegroundWindow();
  DWORD dwMyID = ::GetCurrentThreadId();
  DWORD dwCurID = ::GetWindowThreadProcessId(hCurWnd, NULL);
  ::AttachThreadInput(dwCurID, dwMyID, TRUE);
  ::SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
  ::SetWindowLong(hWnd, GWL_EXSTYLE,
                  GetWindowLong(hWnd, GWL_EXSTYLE) | WS_EX_APPWINDOW);
  ::SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_SHOWWINDOW | SWP_NOSIZE | SWP_NOMOVE);
  ::SetForegroundWindow(hWnd);
  ::SetFocus(hWnd);
  ::SetActiveWindow(hWnd);
  ::AttachThreadInput(dwCurID, dwMyID, FALSE);
  ShowWindowReal(hWnd, SW_RESTORE);
}

static BOOL WINAPI ShowWindowHook(HWND hWnd, int nCmdShow) {
  static MgsWindowInfo** windowInfo =
      (MgsWindowInfo**)sigScan("game", "MgsWindowInfo");
  static bool focused = false;

  BOOL retval = ShowWindowReal(hWnd, nCmdShow);
  if (focused || windowInfo == NULL || *windowInfo == NULL ||
      hWnd != (*windowInfo)->phwnd__78)
    return retval;
  focused = true;
  focusWindow(hWnd);

  for (int i = 0; i < 20; i++) {
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
    Sleep(10);
  }
  return retval;
}

void gameInit64() {
  createEnableApiHook(L"user32", "ShowWindow", (LPVOID)ShowWindowHook,
                      (LPVOID*)&ShowWindowReal);
  scanCreateEnableHook(
      "game", "mgsFileOpen64", (uintptr_t*)&gameExeMgsFileOpen64,
      (LPVOID)mgsFileOpenHook64, (LPVOID*)&gameExeMgsFileOpenReal64);

  gameExeMountArchive64 =
      (MountArchive64Proc)sigScan("game", "mountArchiveCHN");
  criFileInfo = (CRIFileInfoData*)sigScan("game", "CriFileInfo");
  pixelShaderArray = (ShaderInfo64*)sigScan("game", "pixelShaderArray");
  gameExeD3D11DeferredContextIndex =
      (uint32_t*)sigScan("game", "D3D11DeferredContextIndex");

  scanCreateEnableHook("game", "drawSpriteInternal",
                       (uintptr_t*)&gameExeDrawSpriteInternal2,
                       (LPVOID)DrawSpriteInternal2Hook,
                       (LPVOID*)&gameExeDrawSpriteInternal2Real);
  scanCreateEnableHook(
      "game", "SystemFrameFlip", (uintptr_t*)&gameExeSystemFrameFlip,
      (LPVOID)Framelimiter, (LPVOID*)&gameExeSystemFrameFlipReal);
  scanCreateEnableHook("game", "createDDSInfo",
                       (uintptr_t*)&gameExeCreateDDSInfo,
                       (LPVOID)CreateDDSInfo64, NULL);
}

void gameEarlyInit64() {
  uintptr_t state = sigScan("game", "useOfChnD3D11State");
  gameExePMgsD3D11State = (MgsD3D11State*)(*(uint32_t*)state + state + 8);
  scanCreateEnableHook(
      "game", "openCPKFileById", (uintptr_t*)&gameExeCpkFopenById,
      (LPVOID)cpkFopenByIdHook, (LPVOID*)&gameExeCpkFopenByIdReal);
  gameExeCurrentLanguage = (int*)sigScan("game", "currentLanguage");
  CostumeEnabled = (int*)sigScan("game", "CostumeToggle");
}

void mountC0data64() {
  gameExeMountArchive64(C0DATA_MOUNT_ID, 0, "c0data", 0, "c0data", 0x800000u, 0,
                        0, 0);
  c0dataCpk = &criFileInfo[C0DATA_MOUNT_ID];
}
}  // namespace lb
