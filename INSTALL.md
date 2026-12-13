# UltrawideFix

## Installation

Built for SAOFB Win64 (UE 4.17.2) with [UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) Game Shipping x64, revision 17e30d5c. Other executable builds may be skipped. The native version still needs in-game validation.

1. Close the game. If you have the BitFix version, move UltrawideFix.lua out of the bitfix folder or rename it to UltrawideFix.lua.disabled.
2. Extract UltrawideFix.zip into SAOFB/Binaries/Win64/ue4ss/Mods. Check that UltrawideFix/dlls/main.dll and UltrawideFix/enabled.txt exist.
3. Start the game and look for `[UltrawideFix] Projection hook active.` in UE4SS.log.

No Engine.ini edits are needed. Remove the UltrawideFix folder with the game closed to uninstall. Restore the Lua file if you want to switch back.

## Configuration

Edit UltrawideFix/config.ini and restart the game.

| Key | Default | Effect |
| --- | --- | --- |
| Enabled | true | Set to false to skip hook installation. |
| RemoveBlackBars | true | Release the camera aspect constraint for perspective views. If false, constrained views keep their original projection. |
| CorrectFOV | true | Preserve the horizontal FOV up to the reference ratio and expand the sides beyond it. If false, use the game's axis setting. |
| FOVMultiplier | 1.0 | Scale visible span from 0.5 to 2.0. Higher values show more of the scene. |
| ReferenceAspectRatio | 1.777778 | Baseline width divided by height, from 1.0 to 4.0. |

The hook adjusts the two focal lengths after UE computes the current projection, including camera zoom. Orthographic views pass through unchanged. This does not reformat the HUD or remove bars embedded in video.

## Build

Use Windows x64, Visual Studio with MSVC C++ tools and a Windows SDK, Git and PowerShell. Check out RE-UE4SS at 17e30d5c with its Unreal submodule initialized and generated headers available. Supply the matching Shipping DLL.

```powershell
.\build.ps1 -Ue4ssSource C:\src\RE-UE4SS -Ue4ssDll C:\path\to\UE4SS.dll
```

The script fetches missing dependencies, runs a native detour test with a simulated camera, and creates dist/UltrawideFix.zip. The package includes the [MinHook](https://github.com/TsudaKageyu/minhook) license.

For a gameplay check, compare 16:9 and ultrawide screenshots with the same camera position. The top and bottom should match while the sides expand. Repeat while aiming and during camera transitions.
