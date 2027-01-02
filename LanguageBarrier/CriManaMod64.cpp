#include "CriManaMod.h"
#include <csri/csri.h>
#include <fstream>
#include <memory>
#include "Config.h"
#include "Game64.h"
#include "SigScan.h"

typedef struct {
  uint8_t* imageptr;
  uint32_t bufsize;
  uint32_t line_pitch;
  uint32_t line_size;
  uint32_t num_lines;
} CriManaImageBufferInfo;

typedef struct {
  int32_t frame_no;
  int32_t frame_no_per_file;
  uint32_t width;
  uint32_t height;
  uint32_t disp_width;
  uint32_t disp_height;
  uint32_t framerate;
  uint32_t framerate_n;
  uint32_t framerate_d;
  uint32_t total_frames_per_file;
  uint64_t time;
  uint64_t time_per_file;
  uint64_t tunit;
  uint32_t cnt_concatenated_movie;
  int32_t num_images;
  CriManaImageBufferInfo image_info[4];
  int32_t csc_flag;
  uint32_t alpha_type;
  uint32_t ref_result;
  void* details_ptr[2];
  uint32_t color_conv;
  uint32_t cnt_skipped_frames;
  uint32_t reserved[1];
} CriManaFrameInfo;

struct __declspec(align(8)) mgsMoviePlayerObj64 {
  uint8_t gap_0[8];
  char byte_8;
  uint8_t gap_9;
  char byte_a;
  char byte_b;
  uint8_t gap_C;
  char byte_d;
  char byte_e;
  char byte_f;
  char byte_10;
  uint8_t gap_11[3];
  uint8_t byte_14;
  uint8_t byte_15;
  char byte_16;
  uint8_t gap_17[5];
  __int16 word_1c;
  uint8_t gap_1E[2];
  uint16_t word_20;
  uint8_t gap_22[6];
  int dword_28;
  int dword_2c;
  __int64 dqword_30;
  __int64 dqword_38;
  __int64 qword_40;
  uint64_t qword_48;
  __int64 qword_50;
  uint8_t gap_58[3210];
  __int16 word_ce2;
  uint16_t word_ce4;
  uint16_t word_ce6;
  uint8_t gap_CE8[136];
  __int64 qword_d70;
  uint8_t gap_D78[88];
  uint32_t dword_dd0;
  uint8_t gap_DD4[4];
  uint64_t qword_dd8;
  int dword_de0;
  uint8_t gap_DE4[4];
  CriManaFrameInfo criManaFrameInfo;
  uint8_t gapEB8[8];
  __int64 qword_ec0;
  uint8_t gap_EC8[52];
  uint32_t dword_efc;
  int dword_f00;
  char gap_f04[852];
};

struct CriManaModState_t {
  uint32_t lastFrameNum = 0;
  bool keepLastFrame = false;
  double time = 0;
  bool copy = false;
  ID3D11Texture2D* stagingTexture = NULL;
  ID3D11Texture2D* subsTexture = NULL;
  ID3D11ShaderResourceView* subRscView = nullptr;
  csri_inst* csri = NULL;
};

static std::shared_ptr<CriManaModState_t> state = nullptr;

uint32_t RENDER_TARGET_SURF_ID = 203;
static const int SUBS_SURF_ID = 401;

typedef int(__cdecl* MgsMovieCPlayerPlayByIdProc)(void* pThis, int a1, int id,
                                                  int a3);
static MgsMovieCPlayerPlayByIdProc gameExeMgsMovieCPlayerPlayById = NULL;
static MgsMovieCPlayerPlayByIdProc gameExeMgsMovieCPlayerPlayByIdReal = NULL;

typedef int(__cdecl* MgsMovieCPlayerRenderProc)(void* pThis);
static MgsMovieCPlayerRenderProc gameExeMgsMovieCPlayerRender = NULL;
static MgsMovieCPlayerRenderProc gameExeMgsMovieCPlayerRenderReal = NULL;

typedef int(__cdecl* DrawMovieFrameProc)(int unk1, int tint, int opacity);
static DrawMovieFrameProc gameExeDrawMovieFrame = NULL;
static DrawMovieFrameProc gameExeDrawMovieFrameReal = NULL;

namespace lb {
static void drawSubs() {
  if (state->keepLastFrame) return;

  ID3D11DeviceContext* context = gameExePMgsD3D11State->pid3d11devicecontext18;
  ID3D11DeviceContext* deferred =
      gameExePMgsD3D11State
          ->pid3d11devicecontext20[*gameExeD3D11DeferredContextIndex];
  deferred->CopyResource(
      state->stagingTexture,
      lb::SurfaceWrapper::getTexPtr(surfaceArray, RENDER_TARGET_SURF_ID, 0));

  D3D11_MAPPED_SUBRESOURCE rsc;
  memset(&rsc, 0, sizeof(D3D11_MAPPED_SUBRESOURCE));
  HRESULT hr =
      context->Map(state->stagingTexture, 0, D3D11_MAP_READ_WRITE, 0, &rsc);

  uint8_t* imagePtr = (uint8_t*)rsc.pData;
  csri_frame frame;
  frame.planes[0] = imagePtr;
  frame.strides[0] = rsc.RowPitch;
  frame.pixfmt = CSRI_F_RGB_;
  csri_fmt format = {
      frame.pixfmt,
      lb::SurfaceWrapper::width(surfaceArray, RENDER_TARGET_SURF_ID),
      lb::SurfaceWrapper::height(surfaceArray, RENDER_TARGET_SURF_ID)};

  if (csri_request_fmt(state->csri, &format) == 0) {
    csri_render(state->csri, &frame, state->time);
  }

  context->Unmap(state->stagingTexture, 0);
  context->CopyResource(state->subsTexture, state->stagingTexture);

  SurfaceWrapper::setTexPtr(surfaceArray, SUBS_SURF_ID, 0, state->subsTexture);
  SurfaceWrapper::setShaderRscView(surfaceArray, SUBS_SURF_ID,
                                   state->subRscView);
  SurfaceWrapper::setField_40(surfaceArray, SUBS_SURF_ID, 1920);
  SurfaceWrapper::setField_44(surfaceArray, SUBS_SURF_ID, 1080);
  SurfaceWrapper::setWidth(surfaceArray, SUBS_SURF_ID, 1920);
  SurfaceWrapper::setHeight(surfaceArray, SUBS_SURF_ID, 1080);
  SurfaceWrapper::setEnabled(surfaceArray, SUBS_SURF_ID);

  lb::drawSpriteCHNHook(SUBS_SURF_ID, 0, 0, 1920, 1080, 0, 0, 16777215, 256);
}

static int __cdecl drawMovieFrameHook(int unk1, int tint, int opacity) {
  int ret = gameExeDrawMovieFrameReal(unk1, tint, opacity);
  if (state != nullptr) drawSubs();
  return ret;
}

static int __fastcall mgsMovieCPlayerPlayByIdHook(void* pThis, void* a1, int id,
                                                  int a3) {
  std::string subFileName;

  std::string movieFileName = std::to_string(id);
  // note: case sensitive
  if (config["patch"]["fmv"].count("subs") == 1 &&
      config["patch"]["fmv"]["subs"].count(movieFileName) == 1)
    subFileName =
        config["patch"]["fmv"]["subs"][movieFileName].get<std::string>();

  if (!subFileName.empty() && *gameExeCurrentLanguage == 1) {
    std::stringstream ssSubPath;
    ssSubPath << "languagebarrier\\subs\\" << subFileName;
    std::string subPath = ssSubPath.str();
    std::stringstream logstr;
    logstr << "Using sub track " << subPath << " if available.";
    LanguageBarrierLog(logstr.str());

    std::ifstream in(subPath, std::ios::in | std::ios::binary);
    if (in.good()) {
      in.seekg(0, std::ios::end);
      std::string sub(in.tellg(), 0);
      in.seekg(0, std::ios::beg);
      in.read(&sub[0], sub.size());

      if (state != nullptr) {
        if (state->csri) {
          csri_close(state->csri);
        }
        if (state->stagingTexture) {
          state->stagingTexture->Release();
        }
        if (state->subsTexture) {
          state->subsTexture->Release();
        }
      }

      state = std::make_shared<CriManaModState_t>();

      D3D11_TEXTURE2D_DESC desc;
      memset(&desc, 0, sizeof(D3D11_TEXTURE2D_DESC));
      lb::SurfaceWrapper::getTexPtr(surfaceArray, RENDER_TARGET_SURF_ID, 0)
          ->GetDesc(&desc);
      desc.Usage = D3D11_USAGE_STAGING;
      desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE;
      desc.BindFlags = 0;

      gameExePMgsD3D11State->pid3d11deviceC->CreateTexture2D(
          &desc, 0, &state->stagingTexture);

      desc.Usage = D3D11_USAGE_DYNAMIC;
      desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
      desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

      gameExePMgsD3D11State->pid3d11deviceC->CreateTexture2D(
          &desc, 0, &state->subsTexture);

      D3D11_SHADER_RESOURCE_VIEW_DESC rsc;
      lb::SurfaceWrapper::getResourceView(surfaceArray, RENDER_TARGET_SURF_ID,
                                          0)
          ->GetDesc(&rsc);
      gameExePMgsD3D11State->pid3d11deviceC->CreateShaderResourceView(
          state->subsTexture, &rsc, &state->subRscView);
      state->csri =
          csri_open_mem(csri_renderer_default(), &sub[0], sub.size(), NULL);
    }
    in.close();
  } else
    state = nullptr;
  return gameExeMgsMovieCPlayerPlayByIdReal(pThis, (int)a1, id, a3);
}

static int __fastcall mgsMovieCPlayerRenderHook(void* pThis) {
  CriManaFrameInfo* frameInfo =
      &((mgsMoviePlayerObj64*)pThis)->criManaFrameInfo;

  if (state == nullptr || state->csri == NULL)
    return gameExeMgsMovieCPlayerRenderReal(pThis);

  double time = ((double)frameInfo->framerate_d * (double)frameInfo->frame_no) /
                (double)frameInfo->framerate_n;

  state->keepLastFrame = frameInfo->frame_no == state->lastFrameNum;

  state->lastFrameNum = frameInfo->frame_no;
  state->time = time;

  return gameExeMgsMovieCPlayerRenderReal(pThis);
}

bool criManaModInit() {
  if (config["patch"].count("fmv") != 1) {
    LanguageBarrierLog(
        "No FMV mods in patch configuration, not hooking CriMana...");
    return true;
  }

  if (!scanCreateEnableHook("game", "mgsMovieCPlayerPlayById",
                            (uintptr_t*)&gameExeMgsMovieCPlayerPlayById,
                            (LPVOID)&mgsMovieCPlayerPlayByIdHook,
                            (LPVOID*)&gameExeMgsMovieCPlayerPlayByIdReal) ||
      !scanCreateEnableHook(
          "game", "drawMovieFrame", (uintptr_t*)&gameExeDrawMovieFrame,
          (LPVOID)&drawMovieFrameHook, (LPVOID*)&gameExeDrawMovieFrameReal) ||
      !scanCreateEnableHook("game", "mgsMovieCPlayerRender",
                            (uintptr_t*)&gameExeMgsMovieCPlayerRender,
                            (LPVOID)&mgsMovieCPlayerRenderHook,
                            (LPVOID*)&gameExeMgsMovieCPlayerRenderReal))
    return false;

  if (config["patch"]["fmv"].count("fonts") == 1) {
    for (auto font : config["patch"]["fmv"]["fonts"]) {
      std::stringstream ss;
      ss << "languagebarrier\\subs\\fonts\\" << font.get<std::string>();
      std::string path = ss.str();
      AddFontResourceExA(path.c_str(), FR_PRIVATE, NULL);
    }
  }

  return true;
}
}  // namespace lb
