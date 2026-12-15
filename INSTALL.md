# UltrawideFix

## Installation

Built for SAOFB Win64 (UE 4.17.2) with [UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) Game Shipping x64, revision 17e30d5c. Other executable builds may be skipped. The scope change has been tested with simulated viewport sizes and still needs in-game validation.

1. Close the game. If you have the BitFix version, move UltrawideFix.lua out of the bitfix folder or rename it to UltrawideFix.lua.disabled.
2. Extract UltrawideFix.zip into SAOFB/Binaries/Win64/ue4ss/Mods. Check that UltrawideFix/dlls/main.dll and UltrawideFix/enabled.txt exist.
3. Start the game and look for `[UltrawideFix] Projection hook active.` in UE4SS.log.

No Engine.ini edits are needed. Remove the UltrawideFix folder with the game closed to uninstall. Restore the Lua file if you want to switch back.

## Camera behavior

The mod preserves the original 16:9 vertical framing on wider displays. At 16:9 and narrower it keeps the original horizontal field of view. There are no settings to edit. Upgrading from 1.0.0? You can delete the old config.ini. The mod ignores it.

The hook adjusts the two focal lengths after UE computes the current projection, including camera zoom. Orthographic views pass through unchanged. This does not reformat the HUD or remove bars embedded in video.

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
