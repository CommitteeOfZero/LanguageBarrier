#ifndef __GAME64_H__
#define __GAME64_H__

// Game.h includes this in x64 builds

#include "Game.h"

#pragma pack(push, 1)
struct CRIFileInfoData {
  uint8_t gap_0[8];
  char name[10];
  uint8_t gap12[46030];
};

struct MgsFileLoader64 {
  void* gap0;
  int byte8;
  int intC;
  unsigned int unsigned_int10;
  uint32_t dword14;
  char fileName[264];
  __int64 int64120;
  uint64_t qword128;
  uint64_t qword130;
  uint8_t byte138;
  uint8_t byte139[7];
  CRIFileInfoData* qword140;
  uint8_t gap148[16];
  uint64_t qword158;
};

struct MgsD3D11State {
  D3D_FEATURE_LEVEL d3d_feature_level14;
  uint8_t gap4[12];
  void* ppFactory;
  uint8_t gap18[8];
  IDXGIAdapter* adapter;
  ID3D11Device* pid3d11deviceC;
  ID3D11DeviceContext* pid3d11devicecontext18;
  ID3D11DeviceContext* pid3d11devicecontext20[2];
};

struct __declspec(align(8)) ShaderInfo64 {
  uint64_t byte0;
  char qword8[16];
  uint64_t qword18;
  uint64_t qword20;
  uint8_t byte28;
  uint8_t byte29[3];
  uint64_t qword2C;
  uint32_t gap34;
  uint64_t qword38;
  uint32_t dword40;
  uint32_t dword44;

  uint64_t qword48;
  uint32_t dword50;
  uint32_t dword54;
  uint64_t qword58;
  uint8_t gap60[4];
  uint32_t dword64;
  uint64_t qword68;
  uint64_t qword70;
  uint8_t gap78[8];
  uint64_t qword80;
  uint64_t qword88;
  uint64_t qword90;
  uint64_t qword98;
  uint64_t qwordA0;
  uint64_t qwordA8;
  uint64_t qwordB0;
  uint64_t qwordB8;
  uint64_t qwordC0;
  ID3D11Resource* shaderPtr;
  uint64_t qwordD0;
  uint64_t qwordD8;
  uint64_t qwordE0;
};

struct Surface64 {
  uint64_t qword0;
  uint8_t byte8;
  __declspec(align(8)) char char10;
  __declspec(align(16)) uint64_t qword20;
  uint64_t qword28;
  uint8_t gap_30[2];
  uint8_t field_32;
  uint8_t gap_33;
  uint16_t word34;
  uint8_t byte36;
  uint8_t byte37;
  uint8_t byte38;
  uint8_t byte39;
  uint8_t byte3A;
  uint8_t byte3B;
  uint32_t dword3C;
  uint8_t field_40;
  uint8_t field_41;
  uint8_t byte42;
  uint8_t byte43;
  uint32_t field_44;
  uint8_t gap_48[4];
  uint32_t field_4C;
  uint32_t field_50;
  uint8_t gap_54;
  uint8_t field_55;
  uint8_t byte56;
  uint8_t byte57;
  uint32_t field_58;
  uint32_t field_5C;
  uint64_t qword60;
  uint16_t field_68;
  uint16_t field_6A;
  uint16_t field_6C;
  uint16_t field_6E;
  uint16_t field_70;
  uint16_t field_72;
  uint16_t field_74;
  uint16_t field_76;
  uint16_t word78;
  uint8_t gap7A[30];
  uint64_t qword98;
  uint8_t gap_A0[128];
  uint64_t field_120;
  ID3D11Texture2D* texPtr[4];
  ID3D11Texture2D* field_148[2];
  uint64_t field_158;
  uint64_t field_160;
  uint64_t field_168;
  uint64_t field_170;
  uint64_t field_178;
  uint64_t field_180;
  ID3D11ShaderResourceView* shaderRscView[4];
};

#pragma pack(pop)

struct DDSInfo {
  uint32_t field_0;
  uint32_t field_4;
  int field_8;
  uint32_t field_C;
  uint32_t width;
  uint32_t height;
  uint32_t bytesSize;
  uint8_t byte1C;
};

struct CVector4 {
  float x, y, z, w;
};

struct MouseInfo {
  uint8_t enabled;
  uint8_t gap_1[3];
  uint32_t field_4;
  uint64_t field_8;
  uint8_t gap_10[8];
  float position[4];
  uint8_t gap_28[32];
};

struct __declspec(align(1)) MgsWindowInfo {
  char gap0[12];
  int intC;
  int int10;
  int qword14;
  int qword18;
  uint8_t gap1C[8];
  uint8_t byte24;
  uint8_t gap25[3];
  unsigned int unsigned_int28;
  unsigned int unsigned_int2C;
  uint8_t gap30[8];
  const void* pvoid38;
  uint64_t qword40;
  uint8_t* pbyte48;
  const void* pvoid50;
  uint64_t qword58;
  uint8_t* pbyte60;
  HINSTANCE phinstance__68;
  uint8_t gap70[8];
  HWND phwnd__78;
  struct tagRECT tagrect80;
  const WCHAR* pwchar90;
  uint8_t gap98[16];
  uint64_t qwordA8;
  char charB0;
  uint8_t gapB1[23];
  uint64_t qwordC8;
  uint8_t gapD0[68];
  const char char114;
  uint8_t gap115[47];
  uint32_t dword144;
  uint32_t dword148;
  uint32_t dword14C;
  uint32_t dword150;
  uint8_t gap154[4];
  uint32_t dword158;
  uint8_t gap15C[40];
  char char184;
  char char185;
  char char186;
  char char187;
  char char188;
  char char189;
  char char18A;
  char char18B;
  char char18C;
  char char18D;
  char char18E;
};

extern uint32_t* gameExeD3D11DeferredContextIndex;
extern int* gameExeColors;

// shared with HooksCHN.asm
extern "C" {
extern uint8_t widths[];
extern int* gameExeCurrentLanguage;
}

namespace lb {
void gameInit64();
void gameEarlyInit64();
void mountC0data64();
void focusWindow64();
void gameInitCHN();

BOOL GetFlag(unsigned int flagId);
void SetFlag(int flagId, BOOL value);

int drawSpriteCHNHook(int textureId, float spriteX, float spriteY,
                      float spriteWidth, float spriteHeight, float displayX,
                      float displayY, int color, int opacity);

struct SurfaceWrapper {
  static GameID game;

  static Surface64* ptr(void* surfaceArray, int id) {
    return &((Surface64*)surfaceArray)[id];
  }
  static ID3D11Texture2D* getTexPtr(void* surfaceArray, int id, int subindex) {
    return ptr(surfaceArray, id)->texPtr[subindex];
  }
  static ID3D11ShaderResourceView* getResourceView(void* surfaceArray, int id,
                                                   int subindex) {
    return ptr(surfaceArray, id)->shaderRscView[subindex];
  }
  static int width(void* surfaceArray, int id) {
    return ptr(surfaceArray, id)->field_68;
  }
  static int height(void* surfaceArray, int id) {
    return ptr(surfaceArray, id)->field_6A;
  }
  static void setEnabled(void* surfaceArray, int id) {
    ptr(surfaceArray, id)->field_32 = 1;
    ptr(surfaceArray, id)->field_41 = 1;
  }
  static void setWidth(void* surfaceArray, int id, int width) {
    ptr(surfaceArray, id)->field_68 = width;
    ptr(surfaceArray, id)->field_72 = width;
  }
  static void setHeight(void* surfaceArray, int id, int height) {
    ptr(surfaceArray, id)->field_6A = height;
    ptr(surfaceArray, id)->field_74 = height;
    ptr(surfaceArray, id)->word78 = height;
  }
  static void setField_40(void* surfaceArray, int id, int field_40) {
    ptr(surfaceArray, id)->field_6C = field_40;
    ptr(surfaceArray, id)->field_72 = field_40;
    ptr(surfaceArray, id)->field_76 = field_40;
  }
  static void setField_44(void* surfaceArray, int id, int field_44) {
    ptr(surfaceArray, id)->field_6E = field_44;
  }
  static void setShaderRscView(void* surfaceArray, int id,
                               ID3D11ShaderResourceView* rscView) {
    ptr(surfaceArray, id)->shaderRscView[0] = rscView;
  }
  static void setTexPtr(void* surfaceArray, int id, int subIndex,
                        ID3D11Texture2D* texPtr) {
    ptr(surfaceArray, id)->texPtr[subIndex] = texPtr;
  }
};

}  // namespace lb

#endif  // !__GAME64_H__
