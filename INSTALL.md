# Ultrawide and UI Scaling Fix

## Installation

Built for SAOFB Win64 (UE 4.17.2) with [UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) Game Shipping x64, revision 17e30d5c. Other executable builds may be skipped. Keep `HookUObjectProcessEvent = 1` enabled in UE4SS for shop, library and terminal layout fixes.

1. Close the game. If you have the BitFix version, move UltrawideFix.lua out of the bitfix folder or rename it to UltrawideFix.lua.disabled.
2. Extract the downloaded mod ZIP into SAOFB/Binaries/Win64/ue4ss/Mods. Check that UltrawideFix/dlls/main.dll and UltrawideFix/enabled.txt exist.
3. Start the game and look for `[UltrawideFix] Projection hook active.` in UE4SS.log.

No Engine.ini edits are needed. Remove the UltrawideFix folder with the game closed to uninstall. Restore the Lua file if you want to switch back.

## Camera behavior

The mod preserves the original 16:9 vertical framing on wider displays. At 16:9 and narrower it keeps the original horizontal field of view. There are no settings to edit. Upgrading from 1.0.0? You can delete the old config.ini. The mod ignores it.

The hook adjusts the two focal lengths after UE computes the current projection, including camera zoom. Orthographic views pass through unchanged. Bars embedded in videos remain unchanged.

## Loading screens, interactions and damage

The mod adjusts the title background, stock loading tips panel, interaction prompt and damage overlay. Artwork fills the screen with a proportional crop. The prompt keeps its original offset from the center. The damage groups follow the screen corners. No global UI setting is changed.

For testing, compare 1920x1080 and 3440x1440 at scales 1.0 and 0.7. Check the tip text and spinner during travel, Talk in the player room and all four corners during damage. Look for the UltrawideFix messages for each layout in UE4SS.log. Custom widgets with different layouts may be skipped.

## Rifle scope

The mod reads the current viewport size and effective UMG scale. It extends the black edges of the four original scope images while keeping their inner corners together. The game still controls the reticle size and animations. No global UI setting is changed.

When upgrading, close the game and replace UltrawideFix/dlls/main.dll. Check UE4SS.log for `[UltrawideFix] Scope mask resized` after the battle HUD loads. Custom HUDs that replace the original scope widget or rearrange its quadrants may be skipped.

To verify, compare 1920x1080 and 3440x1440 at global scales 1.0 and 0.7. Check all four edges, the circular opening, the minimap and the transition back to normal gameplay. Repeat after changing areas.

## Build

Use Windows x64, Visual Studio with MSVC C++ tools and a Windows SDK, Git and PowerShell. Check out RE-UE4SS at 17e30d5c with its Unreal submodule initialized and generated headers available. Supply the matching Shipping DLL.

```powershell
.\build.ps1 -Ue4ssSource C:\src\RE-UE4SS -Ue4ssDll C:\path\to\UE4SS.dll
```

The script fetches missing dependencies, tests the camera detour and scope layout, and creates dist/UltrawideFix.zip. The package includes the [MinHook](https://github.com/TsudaKageyu/minhook) license.

For a gameplay check, compare 16:9 and ultrawide screenshots with the same camera position. The top and bottom should match while the sides expand. Repeat while aiming and during camera transitions.
