#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <MinHook.h>
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cassert>
#include "scope.hpp"
#ifndef TEST
#include <Mod/CppUserModBase.hpp>
#include <DynamicOutput/DynamicOutput.hpp>
#include "scope_ui.hpp"
#endif

namespace {
using Byte = unsigned char;
constexpr float referenceAspect = 16.f / 9.f;

// SAOFB Win64 UE 4.17.2 only. The original function reads through +0x547.
// Copy the view as opaque bytes so the camera's stored settings never change.
struct View {
    Byte prefix[0x2c];
    Byte flags, padding[3], mode;
    Byte rest[0x548-0x31];
};
struct Projection {
    Byte prefix[0x50];
    float matrix[4][4];
    int left, top, right, bottom;
};
static_assert(sizeof(View) == 0x548 && offsetof(View, mode) == 0x30);
static_assert(offsetof(Projection, left) == 0x90 && offsetof(Projection, matrix) == 0x50);
using Calculate = void (*)(const View*, const Byte*, void*, Projection*);
Calculate original{};
void* target{};

void project(const View* view, const Byte* axis, void* viewport, Projection* out) {
    const auto width = int64_t(out->right) - out->left;
    const auto height = int64_t(out->bottom) - out->top;
    if (view->mode != 0 || width <= 0 || height <= 0) {
        return original(view, axis, viewport, out);
    }
    alignas(16) View local;
    if (view->flags & 1) {
        std::memcpy(&local, view, sizeof local);
        local.flags &= 0xfe;
        view = &local;
    }
    // Ask UE for its normal horizontal projection, retaining dynamic zoom,
    // near plane and off-center terms. Only scale the two focal lengths.
    const Byte maintainX = 1;
    original(view, &maintainX, viewport, out);
    const float aspect = float(width) / float(height);
    if (aspect > referenceAspect) {
        const float scale = referenceAspect / aspect;
        out->matrix[0][0] *= scale;
        out->matrix[1][1] *= scale;
    }
}

bool attach(void* address) {
    if (MH_Initialize() != MH_OK) return false;
    if (MH_CreateHook(address, reinterpret_cast<void*>(&project),
                      reinterpret_cast<void**>(&original)) == MH_OK &&
        MH_EnableHook(address) == MH_OK) {
        target = address;
        return true;
    }
    MH_Uninitialize();
    return false;
}
void detach() {
    if (target) {
        MH_Uninitialize();
        target = nullptr;
    }
}

#ifndef TEST
void* findProjection() {
    auto* base = reinterpret_cast<Byte*>(GetModuleHandleW(nullptr));
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* pe = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (pe->FileHeader.TimeDateStamp != 0x5e0517a6 ||
        pe->OptionalHeader.SizeOfImage != 0xfa65000) return nullptr;
    auto* fn = base + 0x1f58280;
    constexpr Byte entry[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x78,0x10,
        0x55,0x48,0x8d,0x68,0xa1,0x48,0x81,0xec,0xd0,0,0,0,0xf6,0x41,0x2c,1};
    constexpr Byte axes[]{0x3b,0xc1,0x7e,5,0x80,0x3a,2,0x74,0x2e,0x80,0x3a,1,0x74,0x29};
    if (memcmp(fn, entry, sizeof entry) || memcmp(fn+0x249, axes, sizeof axes)) return nullptr;
    return fn;
}
class UltrawideFix final : public RC::CppUserModBase {
    scope::Monitor mask;
public:
    UltrawideFix() { ModName=STR("UltrawideFix"); ModVersion=STR("1.1.1"); }
    ~UltrawideFix() override { detach(); }
    void on_unreal_init() override {
        using namespace RC;
        if (target) return;
        auto* fn = findProjection();
        if (fn && attach(fn)) {
            mask.start();
            Output::send<LogLevel::Normal>(STR("[UltrawideFix] Projection hook active.\n"));
        } else
            Output::send<LogLevel::Warning>(STR("[UltrawideFix] Unsupported build, conflicting patch or hook failure. Check BitFix.\n"));
    }
};
#endif
}
#ifndef TEST
extern "C" __declspec(dllexport) RC::CppUserModBase* start_mod() { return new UltrawideFix; }
extern "C" __declspec(dllexport) void uninstall_mod(RC::CppUserModBase* mod) { delete mod; }
#else
#include "tests.hpp"
#endif
