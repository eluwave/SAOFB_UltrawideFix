# Ultrawide and UI Scaling Fix changelog

## 1.2.6 - UI scaling and menu fixes

Changes since 1.1.1, including the intermediate test builds. The mod folder remains `UltrawideFix` so existing installations can be updated in place.

### HUD and performance

- Kept party commands such as Act Freely near the bottom center when reducing UI scale.
- Anchored interaction prompts such as Talk near the center and damage effects to all four corners.
- Adjusted title and loading artwork to fill the screen without stretching. Tips and the loading indicator retain their UI scale.
- Reduced visible movement as menus open by checking their positions earlier.
- Removed repeated game-wide searches from the rifle scope fix to prevent periodic stutter.

### Menus

- Vertically aligned Status and Equipment panels on opposite sides, with the character preview centered where space permits.
- Kept Skill Sets and Gadget Sets together on the left in both the character and terminal menus.
- Aligned Friend List, Change Memory Chip, Disguise Settings and Player Card menus. Card views keep the characters on the left and the card on the right.
- Adjusted accessory crafting, shops, storage, Item Box, terminal customization data, and the Voice, Music and Sub Event libraries.
- Vertically aligned Help, Options, title screen Graphics Settings and Load Data. The save preview pair moves toward the center where space permits.
- Kept character creation and costume color controls on the left with the original camera framing.

## 1.1.1 - Area loading hotfix

- Fixed a crash introduced in 1.1.0 when the battle HUD appeared after entering an area.
- The scope fix now looks up the current HUD on each check. Camera framing and global UI scaling are unchanged.

## 1.1.0 - Rifle scope UI

- Fixed exposed scenery at the sides of the rifle scope on ultrawide displays.
- Extended the black mask on all four sides to cover gaps when using a smaller global UI scale, including 0.7 at 1920x1080.
- Kept the circular opening centered without stretching the reticle or changing the rest of the HUD.
- The mask adjusts automatically when the resolution or UI scale changes. No configuration is required.

Existing UE4SS users can close the game and replace the old UltrawideFix/dlls/main.dll.
