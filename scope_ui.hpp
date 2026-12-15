#pragma once
#include <UE4SSRuntime.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/UObject.hpp>
#include <Unreal/CoreUObject/UObject/Class.hpp>
#include <Unreal/FWeakObjectPtr.hpp>
#include <vector>

namespace scope {
using namespace RC;
using namespace RC::Unreal;

inline UObject* child(UObject* parent, const wchar_t* name) {
    if (!parent) return nullptr;
    auto ptr = parent->GetValuePtrByPropertyNameInChain<UObject*>(name);
    return ptr ? *ptr : nullptr;
}

inline Extent viewport(UObject* widget) {
    auto lib = UObjectGlobals::StaticFindObject<UObject*>(nullptr,nullptr,
        STR("/Script/UMG.Default__WidgetLayoutLibrary"));
    if (!lib) return {};
    auto size = lib->GetFunctionByNameInChain(STR("GetViewportSize"));
    auto scale = lib->GetFunctionByNameInChain(STR("GetViewportScale"));
    if (!size || !scale) return {};
    struct { UObject* context; float x,y; } pixels{widget};
    struct { UObject* context; float value; } dpi{widget};
    lib->ProcessEvent(size,&pixels);
    lib->ProcessEvent(scale,&dpi);
    return extent(pixels.x,pixels.y,dpi.value);
}

inline bool resize(UObject* widget) {
    constexpr const wchar_t* names[]{L"L_top",L"R_top",L"L_bottom",L"R_bottom"};
    UObject* slots[4]{};
    UFunction* setters[4]{};
    Rect current[4]{};
    // Validate the entire stock arrangement before changing any quadrant.
    for (unsigned i=0; i<4; ++i) {
        auto slot = child(child(widget,names[i]),L"Slot");
        if (!slot || slot->GetClassPrivate()->GetName() != L"CanvasPanelSlot") return false;
        auto get = slot->GetFunctionByNameInChain(STR("GetOffsets"));
        setters[i] = slot->GetFunctionByNameInChain(STR("SetOffsets"));
        if (!get || !setters[i]) return false;
        slot->ProcessEvent(get,&current[i]);
        if (!compatible(current[i],i)) return false;
        slots[i] = slot;
    }
    const auto size = viewport(widget);
    if (!size.w) return false;
    bool changed = false;
    for (unsigned i=0; i<4; ++i) {
        auto rect = quadrant(size,i);
        if (rect == current[i]) continue;
        slots[i]->ProcessEvent(setters[i],&rect);
        changed = true;
    }
    if (changed)
        Output::send<LogLevel::Normal>(STR("[UltrawideFix] Scope mask resized to {} x {} UI units.\n"),size.w*2,size.h*2);
    return true;
}

class Monitor {
    Hook::GlobalCallbackId callback{};
    FWeakObjectPtr active;
    ULONGLONG nextCheck{}, nextSearch{};
    void tick() {
        const auto now = GetTickCount64();
        if (now < nextCheck) return;
        nextCheck = now + 250;
        if (auto* widget = active.Get(); widget && now < nextSearch && resize(widget)) return;
        active.Reset();
        nextCheck = now + 1500;
        // Avoid searching the object list in menus where the HUD isn't loaded.
        if (!UObjectGlobals::StaticFindObject<UObject*>(nullptr,nullptr,
                STR("/Game/Product/UI/Widget/HUD/Parts/ADS/WBP_RifleScope.WBP_RifleScope_C"))) return;
        std::vector<UObject*> widgets;
        UObjectGlobals::FindAllOf(STR("WBP_RifleScope_C"),widgets);
        for (auto* widget : widgets) {
            if (!widget) continue;
            const auto path = widget->GetFullName();
            if (path.contains(L"WidgetArchetype") || path.contains(L"Default__") ||
                path.contains(L"_C:WidgetTree")) continue;
            if (resize(widget)) {
                active = widget;
                nextSearch = now + 15000;
                nextCheck = now + 250;
            }
        }
    }
public:
    void start() {
        if (UE4SSRuntime::IsEngineTickAvailable())
            callback = Hook::RegisterEngineTickPreCallback(
                [this](Hook::TCallbackIterationData<void>&,UEngine*,float,bool){ tick(); },
                {false,false,STR("UltrawideFix"),STR("ScopeMask")});
        if (!callback)
            Output::send<LogLevel::Warning>(STR("[UltrawideFix] Scope UI tick unavailable.\n"));
    }
    ~Monitor() { if (callback) Hook::UnregisterCallback(callback); }
};
}
