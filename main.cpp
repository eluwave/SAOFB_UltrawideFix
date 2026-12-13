#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <MinHook.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <cassert>
#ifndef TEST
#include <Mod/CppUserModBase.hpp>
#include <DynamicOutput/DynamicOutput.hpp>
#endif

namespace {
using Byte = unsigned char;
struct Settings {
    bool enabled = true, removeBars = true, correct = true;
    float multiplier = 1.f, reference = 16.f / 9.f;
} config;

Settings readSettings(const wchar_t* path) {
    auto read = [path](const wchar_t* key, wchar_t (&buf)[64]) {
        return GetPrivateProfileStringW(L"UltrawideFix", key, L"", buf, 64, path);
    };
    auto flag = [&](const wchar_t* key) {
        wchar_t buf[64]{};
        read(key, buf);
        return _wcsicmp(buf, L"false") && wcscmp(buf, L"0");
    };
    auto number = [&](const wchar_t* key, float fallback, float low, float high) {
        wchar_t buf[64]{}, *end{};
        if (!read(key, buf)) return fallback;
        float value = wcstof(buf, &end);
        return !*end && value >= low && value <= high ? value : fallback;
    };
    return {flag(L"Enabled"), flag(L"RemoveBlackBars"), flag(L"CorrectFOV"),
            number(L"FOVMultiplier", 1.f, .5f, 2.f),
            number(L"ReferenceAspectRatio", 16.f/9.f, 1.f, 4.f)};
}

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
    if (!config.enabled || view->mode != 0 || width <= 0 || height <= 0 ||
        (!config.removeBars && (view->flags & 1))) {
        return original(view, axis, viewport, out);
    }
    alignas(16) View local;
    if (config.removeBars && (view->flags & 1)) {
        std::memcpy(&local, view, sizeof local);
        local.flags &= 0xfe;
        view = &local;
    }
    // Ask UE for its normal horizontal projection, retaining dynamic zoom,
    // near plane and off-center terms. Only scale the two focal lengths.
    const Byte maintainX = 1;
    original(view, config.correct ? &maintainX : axis, viewport, out);
    float scale = 1.f / config.multiplier;
    if (config.correct) {
        const float aspect = float(width) / float(height);
        if (aspect > config.reference) scale *= config.reference / aspect;
    }
    out->matrix[0][0] *= scale;
    out->matrix[1][1] *= scale;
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
public:
    UltrawideFix() { ModName=STR("UltrawideFix"); ModVersion=STR("1.0.0"); }
    ~UltrawideFix() override { detach(); }
    void on_unreal_init() override {
        using namespace RC;
        if (target) return;
        HMODULE module{};
        wchar_t path[32768]{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&target), &module) ||
                !GetModuleFileNameW(module, path, 32768)) {
            Output::send<LogLevel::Warning>(STR("[UltrawideFix] Cannot locate mod folder.\n"));
            return;
        }
        config = readSettings((std::filesystem::path(path).parent_path().parent_path()/L"config.ini").c_str());
        if (!config.enabled) {
            Output::send<LogLevel::Normal>(STR("[UltrawideFix] Disabled by config.ini.\n"));
            return;
        }
        auto* fn = findProjection();
        if (fn && attach(fn))
            Output::send<LogLevel::Normal>(STR("[UltrawideFix] Projection hook active.\n"));
        else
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
