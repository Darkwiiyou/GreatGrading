# GreatGrading · Custom Grade Profiles

Save up to nine grade offsets and recall them from Dirt Town’s own grade wheel. The slots follow you between machines and sites and survive restarts.

## Requirements

- Windows x64 and Dirt Town **27678834** (staging5), **27634278** or **27601761** (staging4), or **27535554** (public or staging3).
- [Dirt Town Mod Loader 4.1.6](https://github.com/veilednet/DirtTownModLoader/releases/tag/v4.1.6) by veilednet, or a compatible newer release. Install the loader’s player version once.

Extended Luau can stay off. No compiler or Python installation is needed to play.

## Install

**Upgrading from 1.1.1?** Replace the old mod ZIP with 1.2.0 and install Dirt Town Mod Loader 4.1.6 first. Remove any extra copies of the old mod, including renamed downloads or an extracted mod folder. Leave your presets and the game's own controls files in place.

1. Close Dirt Town. In Steam, choose **Manage → Browse local files**. Check that the loader’s `version.dll` is beside `dirttown.exe`.
2. Download [CustomGradeProfiles.zip](https://github.com/Darkwiiyou/GreatGrading/releases/latest/download/CustomGradeProfiles.zip) and place it **unextracted** in the `mods` folder beside `dirttown.exe`. Replace the old ZIP when upgrading.
3. Restart the game. Use only one copy of the mod. An extracted folder with the same name takes priority over the ZIP.

For automatic installation, download [GreatGrading-Installer.zip](https://github.com/Darkwiiyou/GreatGrading/releases/latest/download/GreatGrading-Installer.zip), extract it outside the game folder and run **Install.cmd**. To choose the game folder yourself, run `Install.cmd -GameDirectory "D:\SteamLibrary\steamapps\common\Dirt Town"`. Both methods install the same mod and keep your saved presets.

## Save and recall

1. Drive a machine with **Hold offset**. Use **comma** to lower the offset and **period** to raise it, or use your own grade controls.
2. Hold **Alt** and tap a number on the top row, **1** through **9**. A message confirms the slot and offset. Saving again replaces just that slot.
3. Press **V** to open the grade offset wheel and choose the saved value. Slot 1 is at the top. Count clockwise through slot 9. Reopen the wheel after saving to refresh the labels.

For example, set **−14 cm** and press **Alt+2**. Adjust away from that value, then choose the first position clockwise from the top to return to **−14 cm**.

The rear camera defaults to **Home**. Your saved controls take priority. If **V** does something else, check **Hold offset**, the rear camera and **Thumb** in Controls. The gamepad and joystick bindings stay unchanged. You can also select **Hold offset** from the Action Wheel.

Untouched slots use the original step counts. When a different machine has a coarser step or lower limit, the wheel shows the closest offset it can use. The saved value stays unchanged.

## Settings and removal

Close the game before editing `mod_configs\CustomGradeProfiles.ini`. Change a shortcut such as `save 2 = Alt+2` or set it to `none`. Use `slot 2 = stock` to restore one original preset, or enter a value in metres such as `slot 2 = -0.14`. A saved zero is different from a reset.

To disable the mod, close the game and move its ZIP out of mods. Leave the INI in place to keep your presets. For troubleshooting, check `mods\modloader.log` for **Nine global grade slots ready**. Future game builds require a layout check before this plugin can run.

## Building from source

See [Build and verification](https://github.com/Darkwiiyou/GreatGrading/blob/main/docs/VERIFICATION.md) for the SDK, compiler, build steps, native tests and remaining gameplay checks.
