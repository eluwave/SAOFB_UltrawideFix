# UltrawideFix changelog

## 1.1.1 - Area loading hotfix

- Fixed a crash introduced in 1.1.0 when the battle HUD appeared after entering an area.
- The scope fix now looks up the current HUD on each check. Camera framing and global UI scaling are unchanged.

## 1.1.0 - Rifle scope UI

- Fixed exposed scenery at the sides of the rifle scope on ultrawide displays.
- Extended the black mask on all four sides to cover gaps when using a smaller global UI scale, including 0.7 at 1920x1080.
- Kept the circular opening centered without stretching the reticle or changing the rest of the HUD.
- The mask adjusts automatically when the resolution or UI scale changes. No configuration is required.

Existing UE4SS users can close the game and replace the old UltrawideFix/dlls/main.dll.
